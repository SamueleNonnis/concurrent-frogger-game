#include "processes.h"

/* Pids of the round children, 0 for an empty slot. The signal handler reads them. */
static volatile sig_atomic_t round_children[PROCESS_COUNT];


/**
 * @brief Kills the children of the round. The signal handler calls it: async-signal-safe calls only
 */
void stop_entities(void) {

  /* Ctrl+C reaches the children too, a SIGTERM sent to the game does not. */
  for (int i = 0; i < PROCESS_COUNT; i++)
    if (round_children[i] > 0)
      (void)kill((pid_t)round_children[i], SIGKILL);
}



/**
 * @brief Gives SIGINT and SIGTERM their default action back, in the children
 */
static void restore_default_signals() {

  struct sigaction action;

  /* Constant, valid arguments: these calls cannot fail. */
  action.sa_handler = SIG_DFL;
  (void)sigemptyset(&action.sa_mask);
  action.sa_flags = 0;

  (void)sigaction(SIGINT, &action, NULL);
  (void)sigaction(SIGTERM, &action, NULL);
}



/**
 * @brief Ignores SIGWINCH, in the frog process
 */
static void ignore_resize() {

  struct sigaction action;

  /* Constant, valid arguments: these calls cannot fail. */
  action.sa_handler = SIG_IGN;
  (void)sigemptyset(&action.sa_mask);
  action.sa_flags = 0;

  (void)sigaction(SIGWINCH, &action, NULL);
}



/**
 * @brief Waits for a child, also when a signal interrupts the wait
 * 
 * @param pid The child
 * @param status Where the exit status is written, or NULL
 */
static void wait_for_child(pid_t pid, int *status) {

  /* Interrupted by a signal, e.g. a terminal resize: wait again. */
  while (waitpid(pid, status, 0) < 0 && errno == EINTR)
    ;
}



/**
 * @brief Reads from a pipe, again if a signal interrupts it
 * 
 * @param fd The reading end
 * @param buffer Where the data is written
 * @param size Bytes to read
 * @return true only if all the bytes have been read
 */
bool read_pipe(int fd, void *buffer, size_t size) {

  ssize_t bytes_read;

  /* Interrupted by a signal, e.g. a terminal resize: read again. */
  while ((bytes_read = read(fd, buffer, size)) < 0 && errno == EINTR)
    ;
  return bytes_read == (ssize_t)size;
}



/**
 * @brief Writes to a pipe, again if a signal interrupts it. Ends the process if the write fails
 * 
 * @param fd The writing end
 * @param buffer The data
 * @param size Bytes to write
 */
void write_pipe(int fd, const void *buffer, size_t size) {

  ssize_t bytes_written;

  /* Interrupted by a signal: write again. */
  while ((bytes_written = write(fd, buffer, size)) < 0 && errno == EINTR)
    ;
  if (bytes_written != (ssize_t)size)
    exit(1);
}



/**
 * @brief Closes one end of a pipe, and reports a failure
 * 
 * @param fd The descriptor to close
 */
static void close_pipe(int fd) {

  /* A failed close is a bug, such as a descriptor closed twice. */
  if (close(fd) < 0)
    perror("close");
}



/**
 * @brief Saves the score and the outcome of the round in a temporary file
 * 
 * @param player_info State of the player
 * @param outcome How the round ended
 */
void save_round_data(struct game_info *player_info, int outcome) {
    
  /* No error message: ncurses owns the terminal, and the parent handles a missing file. */
  FILE *file = fopen("score.txt", "w");
  if (file == NULL)
    return;

  bool write_ok = (fprintf(file, "%d\n%d", player_info->score, outcome) >= 0);

  /* fclose writes the data, so it can fail too. An incomplete file is removed. */
  if (fclose(file) != 0 || !write_ok)
    (void)remove("score.txt");  /* last resort: the parent checks what it reads */
}



/**
 * @brief Loads what the control process has saved in the temporary file
 * 
 * @param player_info State of the player
 */
void load_round_data(struct game_info *player_info){

  /* No file means that the control process ended early: the round counts as lost. */
  int score = player_info->score;
  int outcome = ROUND_FROG_DEAD;

  FILE *file = fopen("score.txt", "r");
  if (file != NULL) {

    /* A field that is missing or out of range keeps its default. */
    int value;
    if (fscanf(file, "%d", &value) == 1)
      score = value;
    if (fscanf(file, "%d", &value) == 1 && value >= 0 && value <= 6)
      outcome = value;

    /* The data is already read, and the next round rewrites the file. */
    (void)fclose(file);
    (void)remove("score.txt");
  }

  player_info->score=score;

  set_round_outcome(&player_info->round_end, outcome);
}



 /**
 * @brief Plays a round: creates the processes, waits for the control process and stops the others
 * 
 * @param player_info State of the player
 * @param info_win The info bar
 * @param game_box The game area
 */
void run_round(struct game_info *player_info, WINDOW *info_win, WINDOW *game_box) {

  static WINDOW *keyboard;                /* the pad the frog reads the keys from, created at the first round and kept */
  if (keyboard == NULL && (keyboard = newpad(1, 1)) == NULL) {
    endwin();
    perror("newpad");
    exit(1);
  }

  srand(time(NULL));
  int even_direction=(rand()%2)+1;        /* direction of the even lanes: 1 is right, 2 is left */

  int fd_entities[2];                     /* positions, from every entity to the control process */
  int fd_signals[2];                      /* collision signals, from the control process to every entity */
  int fd_carried[2];                      /* carried frog, from the crocodiles to the frog */
  int fd_timer[2];                        /* time left, from the timer to the control process */

  pid_t round_pids[PROCESS_COUNT];
  int i;

  sigset_t exit_signals, previous_mask;

  if (pipe(fd_entities) < 0 || pipe(fd_signals) < 0 || pipe(fd_carried) < 0 || pipe(fd_timer) < 0) {
    perror("pipe");
    exit(1);
  }

  /* the timer and the carried frog are read without waiting */
  if (fcntl(fd_timer[0], F_SETFL, O_NONBLOCK) < 0 || fcntl(fd_carried[0], F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl");
    exit(1);
  }

  while (1) {

    /* SIGINT and SIGTERM wait until every child is in round_children. */
    /* Constant, valid arguments: these calls cannot fail. */
    (void)sigemptyset(&exit_signals);
    (void)sigaddset(&exit_signals, SIGINT);
    (void)sigaddset(&exit_signals, SIGTERM);
    (void)sigprocmask(SIG_BLOCK, &exit_signals, &previous_mask);

    for (i = 0; i < PROCESS_COUNT; i++)
      round_children[i] = 0;

    for (i = 0; i < PROCESS_COUNT; i++) {
      pid_t pid = fork();

      if (pid < 0) {
        perror("fork");
        exit(1);
      } 
      /* child */
      else if (pid == 0) {

        /* The handler is for the parent only: default signals and previous mask here. */
        restore_default_signals();
        (void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);  /* cannot fail */

        switch (i) {
          /* frog */
		      case 0: 
            ignore_resize();               /* after a resize only the control process draws */
            close_pipe(fd_entities[0]);    /* each child closes the ends it does not use */
            close_pipe(fd_signals[1]);
            close_pipe(fd_carried[1]);
            close_pipe(fd_timer[0]);
            close_pipe(fd_timer[1]);

            run_frog(fd_entities[1], fd_signals[0], fd_carried[0], keyboard);
			      break;

          /* crocodiles */
		      case 1: case 2: case 3: case 4:
		      case 5: case 6: case 7: case 8:
            close_pipe(fd_entities[0]);
            close_pipe(fd_carried[0]);
            close_pipe(fd_signals[1]);
            close_pipe(fd_timer[0]);
            close_pipe(fd_timer[1]);

            run_crocodile(fd_entities[1], fd_carried[1], fd_signals[0], i, even_direction);
			      break;  

          /* plants */
		      case 9: case 10: case 11:
            close_pipe(fd_entities[0]);
            close_pipe(fd_signals[1]);
            close_pipe(fd_carried[0]);
            close_pipe(fd_carried[1]);
            close_pipe(fd_timer[0]);
            close_pipe(fd_timer[1]);

            run_plant(fd_entities[1], fd_signals[0], i+2);
			      break;  

          /* timer */
		      case 12:
            close_pipe(fd_entities[0]);
            close_pipe(fd_entities[1]);
            close_pipe(fd_signals[0]);
            close_pipe(fd_signals[1]);
            close_pipe(fd_carried[0]);
            close_pipe(fd_carried[1]);
            close_pipe(fd_timer[0]);

            run_timer(fd_timer[1]);
			      break;  

          /* control */
          case 13:
            close_pipe(fd_signals[0]);
            close_pipe(fd_entities[1]);
            close_pipe(fd_timer[1]);
            close_pipe(fd_carried[0]);
            close_pipe(fd_carried[1]);

            run_control(fd_signals[1], fd_entities[0], fd_timer[0], player_info, info_win, game_box);
			      break; 
    
		      default: 
			      break; 
		    } 

      }
      /* parent */
      else {
        round_pids[i] = pid;
        round_children[i] = pid;  /* the signal handler reads it */
      }
    }

    /* the children are all registered: the signals can arrive */
    (void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);  /* cannot fail */

    close_pipe(fd_entities[0]);      /* the parent uses no pipe */
    close_pipe(fd_entities[1]);
    close_pipe(fd_signals[0]);
    close_pipe(fd_signals[1]);
    close_pipe(fd_carried[0]);
    close_pipe(fd_carried[1]);
    close_pipe(fd_timer[0]);
    close_pipe(fd_timer[1]);

    int control_status=INIT_VAL;   

    wait_for_child(round_pids[13], &control_status);

    /* The pid is free and can be reused: the signal handler must not kill it. */
    round_children[13] = 0;

    /* Kill the other children and wait for them, or they stay as zombies. */
    for (i = 0; i < PROCESS_COUNT-1; i++)
      (void)kill(round_pids[i], SIGKILL);  /* not reaped yet: cannot fail */
    for (i = 0; i < PROCESS_COUNT-1; i++) {
      round_children[i] = 0;
      wait_for_child(round_pids[i], NULL);
    }

    load_round_data(player_info);

    break;
  }
}