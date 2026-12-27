#include "processes.h"

/* Pids of the round children, or 0 for an empty slot. run_round writes
   this array and the signal handler only reads it: sig_atomic_t is the type the
   standard guarantees can be read without catching a half written value. */
static volatile sig_atomic_t figliManche[NUMERO_PROCESSI];


/**
 * @brief Kills the children of the round. The signal handler calls it: async-signal-safe calls only
 */
void stop_entities(void) {

  /* Ctrl+C reaches all of them because they share the foreground process group,
     but a SIGTERM sent to the game alone reaches only this process, and without
     this loop fourteen orphans keep drawing on the terminal of whoever just
     closed the game. */
  for (int i = 0; i < NUMERO_PROCESSI; i++)
    if (figliManche[i] > 0)
      (void)kill((pid_t)figliManche[i], SIGKILL);
}



/**
 * @brief Gives SIGINT and SIGTERM their default action back, in the children
 */
static void segnaliDefaultFiglio() {

  struct sigaction azione;

  /* Constant, valid arguments: these calls cannot fail. */
  azione.sa_handler = SIG_DFL;
  (void)sigemptyset(&azione.sa_mask);
  azione.sa_flags = 0;

  (void)sigaction(SIGINT, &azione, NULL);
  (void)sigaction(SIGTERM, &azione, NULL);
}



/**
 * @brief Ignores SIGWINCH, in the frog process: its copy of the screen is the one of the fork
 */
static void ignoraRidimensionamento() {

  struct sigaction azione;

  /* Constant, valid arguments: these calls cannot fail. */
  azione.sa_handler = SIG_IGN;
  (void)sigemptyset(&azione.sa_mask);
  azione.sa_flags = 0;

  (void)sigaction(SIGWINCH, &azione, NULL);
}



/**
 * @brief Waits for a child, also when a signal interrupts the wait
 * 
 * @param pid The child
 * @param stato Where the exit status is written, or NULL
 */
static void attendiFiglio(pid_t pid, int *stato) {

  /* initscr() installs a SIGWINCH handler without SA_RESTART, so resizing the
     terminal makes a blocking waitpid return -1 with errno set to EINTR. The
     wait for the round control process lasts the whole round, and taking
     that return as the end of the round started a new one on top of the one
     still running. Any other error means there is no such child to wait for. */
  while (waitpid(pid, stato, 0) < 0 && errno == EINTR)
    ;
}



/**
 * @brief Reads from a pipe, again if a signal interrupts it
 * 
 * @param fd The reading end
 * @param buffer Where the data is written
 * @param byte Bytes to read
 * @return true only if all the bytes have been read
 */
bool leggiDaPipe(int fd, void *buffer, size_t byte) {

  ssize_t letti;

  /* Interrupted by a signal, e.g. a terminal resize: read again. */
  while ((letti = read(fd, buffer, byte)) < 0 && errno == EINTR)
    ;
  return letti == (ssize_t)byte;
}



/**
 * @brief Writes to a pipe, again if a signal interrupts it. Ends the process if the write fails
 * 
 * @param fd The writing end
 * @param buffer The data
 * @param byte Bytes to write
 */
void scriviSuPipe(int fd, const void *buffer, size_t byte) {

  ssize_t scritti;

  /* Interrupted by a signal: write again. */
  while ((scritti = write(fd, buffer, byte)) < 0 && errno == EINTR)
    ;
  if (scritti != (ssize_t)byte)
    exit(1);
}



/**
 * @brief Closes one end of a pipe, and reports a failure
 * 
 * @param fd The descriptor to close
 */
static void chiudiPipe(int fd) {

  /* A failed close is a bug, such as a descriptor closed twice. */
  if (close(fd) < 0)
    perror("ERRORE close");
}



/**
 * @brief Saves the score and the outcome of the round in a temporary file
 * 
 * @param playerInfo State of the player
 * @param statusFineManche How the round ended
 */
void salvaDatiFineManche(struct gameInfo *playerInfo, int statusFineManche) {
    
  /* This runs in the round control child, with ncurses owning the terminal:
     perror() would scribble on the game screen and exit(1) would take the
     round down for a file the parent can do without. The parent falls back
     when the data is not there, so failing here is silent by design. */
  FILE *file = fopen("punteggio.txt", "w");
  if (file == NULL)
    return;

  bool scritturaRiuscita = (fprintf(file, "%d\n%d", playerInfo->punteggio, statusFineManche) >= 0);

  /* fclose is where the buffer actually reaches the disk, so it can fail even
     after fprintf reported success. A truncated file could still parse as a
     valid score with a missing status, so it is removed instead: no file is a
     state caricaDatiFineManche already handles. */
  if (fclose(file) != 0 || !scritturaRiuscita)
    (void)remove("punteggio.txt");  /* last resort: the parent checks what it reads */
}



/**
 * @brief Loads what the control process has saved in the temporary file
 * 
 * @param playerInfo State of the player
 */
void caricaDatiFineManche(struct gameInfo *playerInfo){

  /* The round control process writes this file just before exiting, so a
     missing or truncated file means that process died first. That used to call
     exit(1) with ncurses still up: the message landed on a screen nobody reads,
     the game died mid-game and the terminal stayed in raw mode.

     The fallback is "frog dead". It is the conservative reading of a round
     that ended without reaching a den, and it keeps the game loop moving: a
     round that changes neither vite nor taneRimaste never satisfies
     checkFinePartita, so a silent fallback of "nothing happened" would spin
     forever. The score keeps its current value rather than an unread one. */
  int punteggio = playerInfo->punteggio;
  int segnaleFineManche = ROUND_FROG_DEAD;

  FILE *file = fopen("punteggio.txt", "r");
  if (file != NULL) {

    /* Both fields are taken only if fscanf reports one conversion. On a
       matching failure fscanf leaves the offending text in the stream, so a
       malformed first field makes the second read fail too and both keep the
       fallback. Values outside 0..6 are rejected here because the mapping
       below covers exactly that range and would otherwise set no flag at all. */
    int valoreLetto;
    if (fscanf(file, "%d", &valoreLetto) == 1)
      punteggio = valoreLetto;
    if (fscanf(file, "%d", &valoreLetto) == 1 && valoreLetto >= 0 && valoreLetto <= 6)
      segnaleFineManche = valoreLetto;

    /* The data is already read, and the next round rewrites the file. */
    (void)fclose(file);
    (void)remove("punteggio.txt");
  }

  playerInfo->punteggio=punteggio;

  set_round_outcome(&playerInfo->segnaliManche, segnaleFineManche);
}



 /**
 * @brief Plays a round: creates the processes, waits for the control process and stops the others
 * 
 * @param playerInfo State of the player
 * @param infoWin The info bar
 * @param gameBox The game area
 */
void run_round(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox) {

  static WINDOW *tastiera;                /* the pad the frog reads the keys from, created at the first round and kept */
  if (tastiera == NULL && (tastiera = newpad(1, 1)) == NULL) {
    endwin();
    perror("ERRORE CREAZIONE FINESTRE");
    exit(1);
  }

  srand(time(NULL));
  int direzioneFlussiPari=(rand()%2)+1;   /* direction of the even lanes: 1 is right, 2 is left */

  int fd_coordinate[2];                   /* positions, from every entity to the control process */
  int fd_segnali[2];                      /* collision signals, from the control process to every entity */
  int fd_trasporto[2];                    /* carried frog, from the crocodiles to the frog */
  int fd_timerManche[2];                  /* time left, from the timer to the control process */

  pid_t processiManche[NUMERO_PROCESSI];
  int i;

  sigset_t segnaliChiusura, mascheraPrecedente;

  if (pipe(fd_coordinate) < 0 || pipe(fd_segnali) < 0 || pipe(fd_trasporto) < 0 || pipe(fd_timerManche) < 0) {
    perror("ERRORE CREAZIONE PIPE");
    exit(1);
  }

  /* the timer and the carried frog are read without waiting */
  if (fcntl(fd_timerManche[0], F_SETFL, O_NONBLOCK) < 0 || fcntl(fd_trasporto[0], F_SETFL, O_NONBLOCK) < 0) {
    perror("ERRORE fcntl");
    exit(1);
  }

  while (1) {

    /* SIGINT and SIGTERM stay blocked for the whole creation loop. The handler
       kills the children by reading figliManche[], so a signal landing between
       a fork and the assignment right after it would leave that child behind.
       Blocked does not mean lost: the signal stays pending and is delivered as
       soon as the mask comes off. */
    /* Constant, valid arguments: these calls cannot fail. */
    (void)sigemptyset(&segnaliChiusura);
    (void)sigaddset(&segnaliChiusura, SIGINT);
    (void)sigaddset(&segnaliChiusura, SIGTERM);
    (void)sigprocmask(SIG_BLOCK, &segnaliChiusura, &mascheraPrecedente);

    for (i = 0; i < NUMERO_PROCESSI; i++)
      figliManche[i] = 0;

    for (i = 0; i < NUMERO_PROCESSI; i++) {
      pid_t pid = fork();

      if (pid < 0) {
        perror("ERRORE FORK PROCESSI MANCHE");
        exit(1);
      } 
      /* child */
      else if (pid == 0) {

        /* The child goes back to the default disposition and to the mask it
           would have had: the terminal is the parent's job, and a child running
           the handler would kill its brothers reading a copy of figliManche[]
           frozen at its own fork. The mask has to come off too, or the child
           would ignore the Ctrl+C that reaches the whole process group. */
        segnaliDefaultFiglio();
        (void)sigprocmask(SIG_SETMASK, &mascheraPrecedente, NULL);  /* cannot fail */

        switch (i) {
          /* frog */
		      case 0: 
            ignoraRidimensionamento();     /* after a resize only the control process draws */
            chiudiPipe(fd_coordinate[0]);  /* each child closes the ends it does not use */
            chiudiPipe(fd_segnali[1]);
            chiudiPipe(fd_trasporto[1]);
            chiudiPipe(fd_timerManche[0]);
            chiudiPipe(fd_timerManche[1]);

            rana(fd_coordinate[1], fd_segnali[0], fd_trasporto[0], tastiera);
			      break;

          /* crocodiles */
		      case 1: case 2: case 3: case 4:
		      case 5: case 6: case 7: case 8:
            chiudiPipe(fd_coordinate[0]);
            chiudiPipe(fd_trasporto[0]);
            chiudiPipe(fd_segnali[1]);
            chiudiPipe(fd_timerManche[0]);
            chiudiPipe(fd_timerManche[1]);

            coccodrillo(fd_coordinate[1], fd_trasporto[1], fd_segnali[0], i, direzioneFlussiPari);
			      break;  

          /* plants */
		      case 9: case 10: case 11:
            chiudiPipe(fd_coordinate[0]);
            chiudiPipe(fd_segnali[1]);
            chiudiPipe(fd_trasporto[0]);
            chiudiPipe(fd_trasporto[1]);
            chiudiPipe(fd_timerManche[0]);
            chiudiPipe(fd_timerManche[1]);

            pianta(fd_coordinate[1], fd_segnali[0], i+2);
			      break;  

          /* timer */
		      case 12:
            chiudiPipe(fd_coordinate[0]);
            chiudiPipe(fd_coordinate[1]);
            chiudiPipe(fd_segnali[0]);
            chiudiPipe(fd_segnali[1]);
            chiudiPipe(fd_trasporto[0]);
            chiudiPipe(fd_trasporto[1]);
            chiudiPipe(fd_timerManche[0]);

            timerManche(fd_timerManche[1]);
			      break;  

          /* control */
          case 13:
            chiudiPipe(fd_segnali[0]);
            chiudiPipe(fd_coordinate[1]);
            chiudiPipe(fd_timerManche[1]);
            chiudiPipe(fd_trasporto[0]);
            chiudiPipe(fd_trasporto[1]);

            mancheControl(fd_segnali[1], fd_coordinate[0], fd_timerManche[0], playerInfo, infoWin, gameBox);
			      break; 
    
		      default: 
			      break; 
		    } 

      }
      /* parent */
      else {
        processiManche[i] = pid;
        figliManche[i] = pid;     /* the signal handler reads it */
      }
    }

    /* the children are all registered: the signals can arrive */
    (void)sigprocmask(SIG_SETMASK, &mascheraPrecedente, NULL);  /* cannot fail */

    chiudiPipe(fd_coordinate[0]);    /* the parent uses no pipe */
    chiudiPipe(fd_coordinate[1]);
    chiudiPipe(fd_segnali[0]);
    chiudiPipe(fd_segnali[1]);
    chiudiPipe(fd_trasporto[0]);
    chiudiPipe(fd_trasporto[1]);
    chiudiPipe(fd_timerManche[0]);
    chiudiPipe(fd_timerManche[1]);

    int datiFineManche=INIT_VAL;   

    attendiFiglio(processiManche[13], &datiFineManche);

    /* A reaped pid is free, and the kernel can give it to any new process. The
       signal handler sends SIGKILL to every slot that is not 0, so a reaped pid
       left here would be a SIGKILL aimed at whoever gets that pid next. This
       slot cannot be cleared before the wait: during the round the handler
       has to be able to kill this child. */
    figliManche[13] = 0;

    /* The other children stop on their own once the round control process is
       gone, but a child nobody waits for stays in the process table as a
       zombie: 13 per round, until the game exits. So each one is killed and
       then waited for, and the wait does not depend on how long a child takes
       to stop by itself. Its slot is cleared in between: a handler running
       there skips a child that is already dying, and once this process is gone
       the orphan is reaped by init. */
    for (i = 0; i < NUMERO_PROCESSI-1; i++)
      (void)kill(processiManche[i], SIGKILL);  /* not reaped yet: cannot fail */
    for (i = 0; i < NUMERO_PROCESSI-1; i++) {
      figliManche[i] = 0;
      attendiFiglio(processiManche[i], NULL);
    }

    caricaDatiFineManche(playerInfo);

    break;
  }
}