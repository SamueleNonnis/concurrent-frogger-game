#include "threads.h"

/* Described in threads.h. */
struct posizione buffer_coordinate[BUFFER_SIZE];
int count;
int in;
int out;
pthread_mutex_t mutex;
pthread_mutex_t mutex_rana;
pthread_mutex_t pause_mutex;
sem_t empty;
sem_t full;
atomic_bool pause_flag;
atomic_bool proiettileAttivo[NUMERO_PROIETTILI];
struct posizione posizioneSparo[NUMERO_PROIETTILI];
pthread_t threadProiettile[NUMERO_PROIETTILI];
bool proiettileCreato[NUMERO_PROIETTILI];
atomic_bool termineManche;
struct posizione pos_rana;
struct published_signals published;
atomic_int time_left;


/**
 * @brief Empty: the threads live inside this process and go with it when the signal handler exits
 */
void stop_entities(void) {
}



/**
 * @brief Blocks or unblocks SIGWINCH in the calling thread
 * 
 * @param come SIG_BLOCK or SIG_UNBLOCK
 */
void mascheraSigwinch(int come) {

  sigset_t insieme;

  /* Valid set and how: these calls cannot fail. */
  (void)sigemptyset(&insieme);
  (void)sigaddset(&insieme, SIGWINCH);
  (void)pthread_sigmask(come, &insieme, NULL);
}



/**
 * @brief Prints the error returned by a pthread function, if any
 * 
 * @param esito The value returned, 0 for no error
 * @param messaggio Prefix of the message
 */
static void segnalaErrorePthread(int esito, const char *messaggio) {

  /* pthread functions return the error code instead of setting errno. */
  if (esito != 0) {
    errno = esito;
    perror(messaggio);
  }
}



/**
 * @brief Prints the error returned by a pthread function, if any, and ends the program
 * 
 * @param esito The value returned, 0 for no error
 * @param messaggio Prefix of the message
 */
static void terminaSeErrorePthread(int esito, const char *messaggio) {

  if (esito != 0) {
    segnalaErrorePthread(esito, messaggio);
    exit(1);
  }
}



/**
 * @brief Locks a mutex. Ends the program if the mutex is not valid
 * 
 * @param mutex The mutex
 */
void bloccaMutex(pthread_mutex_t *mutex) {
  terminaSeErrorePthread(pthread_mutex_lock(mutex), "ERRORE pthread_mutex_lock");
}



/**
 * @brief Unlocks a mutex. Ends the program if the mutex is not valid
 * 
 * @param mutex The mutex
 */
void sbloccaMutex(pthread_mutex_t *mutex) {
  terminaSeErrorePthread(pthread_mutex_unlock(mutex), "ERRORE pthread_mutex_unlock");
}



/**
 * @brief Plays a round: creates the threads, waits for the control thread and stops the others
 * 
 * @param playerInfo State of the player
 * @param infoWin The info bar
 * @param gameBox The game area
 */
void run_round(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox) {

  pthread_t threads[NUMERO_THREADS];
  int idPianta[3];
  struct crocodile_args crocodiles[8];
  struct control_args control = { playerInfo, infoWin, gameBox };
  
  /* SIGWINCH only for mancheControl, the thread inside ncurses: the threads below inherit it blocked. */
  mascheraSigwinch(SIG_BLOCK);

  srand(time(NULL));
  int direzioneFlussiPari=(rand()%2)+1;                   /* VERSO_DESTRA is 1, VERSO_SINISTRA is 2 */

  initDatiThread();

  while (1) {
    
    for (int i = 0; i < NUMERO_THREADS; i++) {

      switch (i) {

        /* frog */
        case 0:
          terminaSeErrorePthread(pthread_create(&threads[i], NULL, rana, NULL), "ERRORE THREAD 'rana'");
          break;

        /* crocodiles */
        case 1: case 2: case 3: case 4:
        case 5: case 6: case 7: case 8:
          crocodiles[i-1]=(struct crocodile_args){ i, direzioneFlussiPari };
          terminaSeErrorePthread(pthread_create(&threads[i], NULL, coccodrillo, &crocodiles[i-1]), "ERRORE THREAD 'coccodrillo'");
          break;

        /* plants */
        case 9: case 10: case 11:
          idPianta[i-9]=i;
          terminaSeErrorePthread(pthread_create(&threads[i], NULL, pianta, (void*)&idPianta[i-9]), "ERRORE THREAD 'pianta'");
          break;

        /* timer */
        case 12:
          terminaSeErrorePthread(pthread_create(&threads[i], NULL, timerManche, NULL), "ERRORE THREAD 'timerManche'");
          break;
          
        /* control */
        case 13:
            terminaSeErrorePthread(pthread_create(&threads[i], NULL, mancheControl, &control), "ERRORE THREAD 'mancheControl'");
          break;
      }
    }

    /* Joinable threads, not joined yet: join and cancel cannot fail. */
    (void)pthread_join(threads[NUMERO_THREADS-1], NULL);  /* the round lasts as long as the control thread */
    for (int i = 0; i < NUMERO_THREADS-1; i++) {
      (void)pthread_cancel(threads[i]);
    }

    /* Cancellation is deferred: wait for the threads before destroying what they use. */
    for (int i = 0; i < NUMERO_THREADS-1; i++) {
      segnalaErrorePthread(pthread_join(threads[i], NULL), "ERRORE pthread_join");
    }

    /* Projectiles last, when no thread can create them. Cancel first: one could wait forever on a full buffer. */
    for (int i = 0; i < NUMERO_PROIETTILI; i++) {
      if (proiettileCreato[i]) {
        (void)pthread_cancel(threadProiettile[i]);  /* not joined yet: cannot fail */
        segnalaErrorePthread(pthread_join(threadProiettile[i], NULL), "ERRORE pthread_join proiettile");
        proiettileCreato[i]=false;
      }
    }

    /* No thread of the round is left: SIGWINCH comes back to this thread. */
    mascheraSigwinch(SIG_UNBLOCK);

    segnalaErrorePthread(pthread_mutex_destroy(&mutex), "ERRORE pthread_mutex_destroy");
    segnalaErrorePthread(pthread_mutex_destroy(&mutex_rana), "ERRORE pthread_mutex_destroy");
    segnalaErrorePthread(pthread_mutex_destroy(&pause_mutex), "ERRORE pthread_mutex_destroy");
    if (sem_destroy(&empty) < 0)
      perror("ERRORE sem_destroy");
    if (sem_destroy(&full) < 0)
      perror("ERRORE sem_destroy");

    break;
  }
}



/**
 * @brief Sets the data the threads share
 */
void initDatiThread(){

  terminaSeErrorePthread(pthread_mutex_init(&mutex, NULL), "ERRORE pthread_mutex_init");
  terminaSeErrorePthread(pthread_mutex_init(&mutex_rana, NULL), "ERRORE pthread_mutex_init");
  terminaSeErrorePthread(pthread_mutex_init(&pause_mutex, NULL), "ERRORE pthread_mutex_init");
  pause_flag = false;

  /* no projectile to join yet */
  memset(proiettileCreato, 0, sizeof(proiettileCreato));

  /* set before the threads exist: pthread_create makes it visible to all of them */
  struct segnali segnaliCollisioni;
  initSegnaliCollisioni(&segnaliCollisioni);
  publish_signals(&segnaliCollisioni);
  time_left=ISTANTE*TEMPO_MANCHE;
  
  if (sem_init(&empty, 0, BUFFER_SIZE) < 0 || sem_init(&full, 0, 0) < 0) {
    perror("ERRORE sem_init");
    exit(1);
  }


  memset(buffer_coordinate, 0, sizeof(buffer_coordinate));
  count = 0;  
  in = 0;     
  out = 0;    

  termineManche=false;
} 


/**
 * @brief Waits on a semaphore, also when a signal interrupts the wait
 * 
 * @param semaforo The semaphore
 */
static void attendiSemaforo(sem_t *semaforo) {

  /* Interrupted by a signal: wait again. */
  while (sem_wait(semaforo) < 0) {
    if (errno != EINTR) {
      perror("ERRORE sem_wait");
      exit(1);
    }
  }
}



/**
 * @brief Increments a semaphore. Ends the program if the semaphore is not valid
 * 
 * @param semaforo The semaphore
 */
static void segnalaSemaforo(sem_t *semaforo) {

  if (sem_post(semaforo) < 0) {
    perror("ERRORE sem_post");
    exit(1);
  }
}



/**
 * @brief Puts an entity in the shared buffer. Waits if the buffer is full
 * 
 * @param oggetto The entity
 */
void produciCoordinate(struct posizione oggetto){
  
  attendiSemaforo(&empty);
  bloccaMutex(&mutex);

  buffer_coordinate[in] = oggetto;
  in = (in + 1) % BUFFER_SIZE;
  count++;

  sbloccaMutex(&mutex);
  segnalaSemaforo(&full);
}



/**
 * @brief Takes an entity from the shared buffer. Waits if the buffer is empty
 * 
 * @param oggetto Where the entity is written
 */
void consumaCoordinate(struct posizione *oggetto){
  
  attendiSemaforo(&full);
  bloccaMutex(&mutex);

  *oggetto = buffer_coordinate[out];
  out = (out + 1) % BUFFER_SIZE;
  count--;

  sbloccaMutex(&mutex);
  segnalaSemaforo(&empty);
}



/**
 * @brief Publishes the signals the entity threads read, one atomic write per field
 * 
 * @param segnaliCollisioni The copy mancheControl works on
 */
void publish_signals(const struct segnali *segnaliCollisioni) {

  published.idCoccodrilloTrasportoRana = segnaliCollisioni->idCoccodrilloTrasportoRana;
  published.disattivaProiettileRana = segnaliCollisioni->disattivaProiettileRana;
  published.nemicoColpito = segnaliCollisioni->nemicoColpito;
  published.idPiantaUccisa = segnaliCollisioni->idPiantaUccisa;
  published.idProiettilePiantaColliso = segnaliCollisioni->idProiettilePiantaColliso;
}



/**
 * @brief Pauses the round, or starts it again
 */
void pausaManche() {

  bloccaMutex(&pause_mutex);
  pause_flag = !pause_flag;
  sbloccaMutex(&pause_mutex);
}