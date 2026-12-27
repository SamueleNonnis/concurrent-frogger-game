#include "processes.h"

/* Pids of the round children, or 0 for an empty slot. run_round writes
   this array and the signal handler only reads it: sig_atomic_t is the type the
   standard guarantees can be read without catching a half written value. */
static volatile sig_atomic_t round_children[PROCESS_COUNT];


/**
 * @brief Kills the children of the round. The signal handler calls it: async-signal-safe calls only
 */
void stop_entities(void) {

  /* Ctrl+C reaches all of them because they share the foreground process group,
     but a SIGTERM sent to the game alone reaches only this process, and without
     this loop fourteen orphans keep drawing on the terminal of whoever just
     closed the game. */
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
 * @brief Ignores SIGWINCH, in the frog process: its copy of the screen is the one of the fork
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

  /* initscr() installs a SIGWINCH handler without SA_RESTART, so resizing the
     terminal makes a blocking waitpid return -1 with errno set to EINTR. The
     wait for the round control process lasts the whole round, and taking
     that return as the end of the round started a new one on top of the one
     still running. Any other error means there is no such child to wait for. */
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
    perror("ERRORE close");
}



/**
 * @brief Saves the score and the outcome of the round in a temporary file
 * 
 * @param player_info State of the player
 * @param outcome How the round ended
 */
void save_round_data(struct game_info *player_info, int outcome) {
    
  /* This runs in the round control child, with ncurses owning the terminal:
     perror() would scribble on the game screen and exit(1) would take the
     round down for a file the parent can do without. The parent falls back
     when the data is not there, so failing here is silent by design. */
  FILE *file = fopen("punteggio.txt", "w");
  if (file == NULL)
    return;

  bool write_ok = (fprintf(file, "%d\n%d", player_info->score, outcome) >= 0);

  /* fclose is where the buffer actually reaches the disk, so it can fail even
     after fprintf reported success. A truncated file could still parse as a
     valid score with a missing status, so it is removed instead: no file is a
     state load_round_data already handles. */
  if (fclose(file) != 0 || !write_ok)
    (void)remove("punteggio.txt");  /* last resort: the parent checks what it reads */
}



/**
 * @brief Loads what the control process has saved in the temporary file
 * 
 * @param player_info State of the player
 */
void load_round_data(struct game_info *player_info){

  /* The round control process writes this file just before exiting, so a
     missing or truncated file means that process died first. That used to call
     exit(1) with ncurses still up: the message landed on a screen nobody reads,
     the game died mid-game and the terminal stayed in raw mode.

     The fallback is "frog dead". It is the conservative reading of a round
     that ended without reaching a den, and it keeps the game loop moving: a
     round that changes neither lives nor dens_left never satisfies
     is_game_over, so a silent fallback of "nothing happened" would spin
     forever. The score keeps its current value rather than an unread one. */
  int score = player_info->score;
  int outcome = ROUND_FROG_DEAD;

  FILE *file = fopen("punteggio.txt", "r");
  if (file != NULL) {

    /* Both fields are taken only if fscanf reports one conversion. On a
       matching failure fscanf leaves the offending text in the stream, so a
       malformed first field makes the second read fail too and both keep the
       fallback. Values outside 0..6 are rejected here because the mapping
       below covers exactly that range and would otherwise set no flag at all. */
    int value;
    if (fscanf(file, "%d", &value) == 1)
      score = value;
    if (fscanf(file, "%d", &value) == 1 && value >= 0 && value <= 6)
      outcome = value;

    /* The data is already read, and the next round rewrites the file. */
    (void)fclose(file);
    (void)remove("punteggio.txt");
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
    perror("ERRORE CREAZIONE FINESTRE");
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
    perror("ERRORE CREAZIONE PIPE");
    exit(1);
  }

  /* the timer and the carried frog are read without waiting */
  if (fcntl(fd_timer[0], F_SETFL, O_NONBLOCK) < 0 || fcntl(fd_carried[0], F_SETFL, O_NONBLOCK) < 0) {
    perror("ERRORE fcntl");
    exit(1);
  }

  while (1) {

    /* SIGINT and SIGTERM stay blocked for the whole creation loop. The handler
       kills the children by reading round_children[], so a signal landing between
       a fork and the assignment right after it would leave that child behind.
       Blocked does not mean lost: the signal stays pending and is delivered as
       soon as the mask comes off. */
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
        perror("ERRORE FORK PROCESSI MANCHE");
        exit(1);
      } 
      /* child */
      else if (pid == 0) {

        /* The child goes back to the default disposition and to the mask it
           would have had: the terminal is the parent's job, and a child running
           the handler would kill its brothers reading a copy of round_children[]
           frozen at its own fork. The mask has to come off too, or the child
           would ignore the Ctrl+C that reaches the whole process group. */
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

    /* A reaped pid is free, and the kernel can give it to any new process. The
       signal handler sends SIGKILL to every slot that is not 0, so a reaped pid
       left here would be a SIGKILL aimed at whoever gets that pid next. This
       slot cannot be cleared before the wait: during the round the handler
       has to be able to kill this child. */
    round_children[13] = 0;

    /* The other children stop on their own once the round control process is
       gone, but a child nobody waits for stays in the process table as a
       zombie: 13 per round, until the game exits. So each one is killed and
       then waited for, and the wait does not depend on how long a child takes
       to stop by itself. Its slot is cleared in between: a handler running
       there skips a child that is already dying, and once this process is gone
       the orphan is reaped by init. */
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