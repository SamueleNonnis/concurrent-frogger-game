#include "processes.h"

/* pids of the round children - 0 for an empty slot - read by the signal handler */
static volatile sig_atomic_t round_children[PROCESS_COUNT];


/**
 * @brief kills the children of the round - only async-signal-safe calls
 */
void stop_entities(void) {

  /* ctrl+c reaches the children too - a SIGTERM sent to the game does not */
  for (int i = 0; i < PROCESS_COUNT; i++)
    if (round_children[i] > 0)
      (void)kill((pid_t)round_children[i], SIGKILL);
}



/**
 * @brief restores the default action of SIGINT and SIGTERM in the children
 */
static void restore_default_signals() {

  struct sigaction action;

  /* constant arguments - these calls cannot fail */
  action.sa_handler = SIG_DFL;
  (void)sigemptyset(&action.sa_mask);
  action.sa_flags = 0;

  (void)sigaction(SIGINT, &action, NULL);
  (void)sigaction(SIGTERM, &action, NULL);
}



/**
 * @brief ignores SIGWINCH in the frog process
 */
static void ignore_resize() {

  struct sigaction action;

  /* constant arguments - these calls cannot fail */
  action.sa_handler = SIG_IGN;
  (void)sigemptyset(&action.sa_mask);
  action.sa_flags = 0;

  (void)sigaction(SIGWINCH, &action, NULL);
}



/**
 * @brief waits for a child - retries if interrupted by a signal
 * 
 * @param pid pid of the child
 * @param status where the exit status is written or NULL
 */
static void wait_for_child(pid_t pid, int *status) {

  /* interrupted by a signal like a terminal resize - wait again */
  while (waitpid(pid, status, 0) < 0 && errno == EINTR)
    ;
}



/**
 * @brief reads from a pipe - retries if interrupted by a signal
 * 
 * @param fd read end of the pipe
 * @param buffer where the data is written
 * @param size bytes to read
 * @return true only if all the bytes are read
 */
bool read_pipe(int fd, void *buffer, size_t size) {

  ssize_t bytes_read;

  /* interrupted by a signal like a terminal resize - read again */
  while ((bytes_read = read(fd, buffer, size)) < 0 && errno == EINTR)
    ;
  return bytes_read == (ssize_t)size;
}



/**
 * @brief writes to a pipe - retries if interrupted by a signal - ends the process on failure
 * 
 * @param fd write end of the pipe
 * @param buffer data to write
 * @param size bytes to write
 */
void write_pipe(int fd, const void *buffer, size_t size) {

  ssize_t bytes_written;

  /* interrupted by a signal - write again */
  while ((bytes_written = write(fd, buffer, size)) < 0 && errno == EINTR)
    ;
  if (bytes_written != (ssize_t)size)
    exit(1);
}



/**
 * @brief closes one end of a pipe and reports a failure
 * 
 * @param fd descriptor to close
 */
static void close_pipe(int fd) {

  /* failure means a bug like a descriptor closed twice */
  if (close(fd) < 0)
    perror("close");
}



/**
 * @brief saves the score and the outcome of the round in a temporary file
 * 
 * @param player_info state of the player
 * @param outcome how the round ended
 */
void save_round_data(struct game_info *player_info, int outcome) {
    
  /* no error message on the ncurses screen - missing file handled by the parent */
  FILE *file = fopen("score.txt", "w");
  if (file == NULL)
    return;

  bool write_ok = (fprintf(file, "%d\n%d", player_info->score, outcome) >= 0);

  /* fclose writes the data and can fail too - incomplete file is removed */
  if (fclose(file) != 0 || !write_ok)
    (void)remove("score.txt");  /* last resort - the parent checks the content */
}



/**
 * @brief loads the data saved by the control process
 * 
 * @param player_info state of the player
 */
void load_round_data(struct game_info *player_info){

  /* no file if the control process ended early - the round counts as lost */
  int score = player_info->score;
  int outcome = ROUND_FROG_DEAD;

  FILE *file = fopen("score.txt", "r");
  if (file != NULL) {

    /* missing or invalid fields keep the default */
    int value;
    if (fscanf(file, "%d", &value) == 1)
      score = value;
    if (fscanf(file, "%d", &value) == 1 && value >= 0 && value <= 6)
      outcome = value;

    /* data already read - the next round rewrites the file */
    (void)fclose(file);
    (void)remove("score.txt");
  }

  player_info->score=score;

  set_round_outcome(&player_info->round_end, outcome);
}



 /**
 * @brief plays a round - creates the processes - waits for the control process - stops the others
 * 
 * @param player_info state of the player
 * @param info_win the info bar
 * @param game_box the game area
 */
void run_round(struct game_info *player_info, WINDOW *info_win, WINDOW *game_box) {

  static WINDOW *keyboard;                /* pad used by the frog to read the keys - created only once */
  if (keyboard == NULL && (keyboard = newpad(1, 1)) == NULL) {
    endwin();
    perror("newpad");
    exit(1);
  }

  srand(time(NULL));
  int even_direction=(rand()%2)+1;        /* direction of the even lanes - 1 right - 2 left */

  int fd_entities[2];                     /* positions - from the entities to the control process */
  int fd_signals[2];                      /* collision signals - from the control process to the entities */
  int fd_carried[2];                      /* carried frog - from the crocodiles to the frog */
  int fd_timer[2];                        /* time left - from the timer to the control process */

  pid_t round_pids[PROCESS_COUNT];
  int i;

  sigset_t exit_signals, previous_mask;

  if (pipe(fd_entities) < 0 || pipe(fd_signals) < 0 || pipe(fd_carried) < 0 || pipe(fd_timer) < 0) {
    perror("pipe");
    exit(1);
  }

  /* timer and carried frog are read without blocking */
  if (fcntl(fd_timer[0], F_SETFL, O_NONBLOCK) < 0 || fcntl(fd_carried[0], F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl");
    exit(1);
  }

  while (1) {

    /* SIGINT and SIGTERM blocked until every child is in round_children */
    /* constant arguments - these calls cannot fail */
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

        /* default signals and previous mask in the child - handler only for the parent */
        restore_default_signals();
        (void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);  /* cannot fail */

        switch (i) {
          /* frog */
		      case 0: 
            ignore_resize();               /* only the control process draws after a resize */
            close_pipe(fd_entities[0]);    /* close the unused pipe ends */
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
        round_children[i] = pid;  /* read by the signal handler */
      }
    }

    /* all children registered - signals unblocked */
    (void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);  /* cannot fail */

    close_pipe(fd_entities[0]);      /* pipes not used by the parent */
    close_pipe(fd_entities[1]);
    close_pipe(fd_signals[0]);
    close_pipe(fd_signals[1]);
    close_pipe(fd_carried[0]);
    close_pipe(fd_carried[1]);
    close_pipe(fd_timer[0]);
    close_pipe(fd_timer[1]);

    int control_status=INIT_VAL;   

    wait_for_child(round_pids[13], &control_status);

    /* the pid can be reused - the signal handler must not kill it */
    round_children[13] = 0;

    /* kill and reap the other children - no zombies left */
    for (i = 0; i < PROCESS_COUNT-1; i++)
      (void)kill(round_pids[i], SIGKILL);  /* not reaped yet - cannot fail */
    for (i = 0; i < PROCESS_COUNT-1; i++) {
      round_children[i] = 0;
      wait_for_child(round_pids[i], NULL);
    }

    load_round_data(player_info);

    break;
  }
}