#include "threads.h"

/* Described in threads.h. */
struct entity entity_buffer[BUFFER_SIZE];
int count;
int in;
int out;
pthread_mutex_t mutex;
pthread_mutex_t frog_mutex;
pthread_mutex_t pause_mutex;
sem_t empty;
sem_t full;
atomic_bool pause_flag;
atomic_bool projectile_active[PROJECTILE_COUNT];
struct entity shooters[PROJECTILE_COUNT];
pthread_t projectile_threads[PROJECTILE_COUNT];
bool projectile_joinable[PROJECTILE_COUNT];
atomic_bool round_over;
struct entity frog;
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
 * @param how SIG_BLOCK or SIG_UNBLOCK
 */
void mask_sigwinch(int how) {

  sigset_t set;

  /* Valid set and how: these calls cannot fail. */
  (void)sigemptyset(&set);
  (void)sigaddset(&set, SIGWINCH);
  (void)pthread_sigmask(how, &set, NULL);
}



/**
 * @brief Prints the error returned by a pthread function, if any
 * 
 * @param error The value returned, 0 for no error
 * @param message Prefix of the message
 */
static void report_pthread_error(int error, const char *message) {

  /* pthread functions return the error code instead of setting errno. */
  if (error != 0) {
    errno = error;
    perror(message);
  }
}



/**
 * @brief Prints the error returned by a pthread function, if any, and ends the program
 * 
 * @param error The value returned, 0 for no error
 * @param message Prefix of the message
 */
static void exit_on_pthread_error(int error, const char *message) {

  if (error != 0) {
    report_pthread_error(error, message);
    exit(1);
  }
}



/**
 * @brief Locks a mutex. Ends the program if the mutex is not valid
 * 
 * @param mutex The mutex
 */
void lock_mutex(pthread_mutex_t *mutex) {
  exit_on_pthread_error(pthread_mutex_lock(mutex), "ERRORE pthread_mutex_lock");
}



/**
 * @brief Unlocks a mutex. Ends the program if the mutex is not valid
 * 
 * @param mutex The mutex
 */
void unlock_mutex(pthread_mutex_t *mutex) {
  exit_on_pthread_error(pthread_mutex_unlock(mutex), "ERRORE pthread_mutex_unlock");
}



/**
 * @brief Plays a round: creates the threads, waits for the control thread and stops the others
 * 
 * @param player_info State of the player
 * @param info_win The info bar
 * @param game_box The game area
 */
void run_round(struct game_info *player_info, WINDOW *info_win, WINDOW *game_box) {

  pthread_t threads[THREAD_COUNT];
  int plant_indexes[3];
  struct crocodile_args crocodiles[8];
  struct control_args control = { player_info, info_win, game_box };
  
  /* SIGWINCH only for run_control, the thread inside ncurses: the threads below inherit it blocked. */
  mask_sigwinch(SIG_BLOCK);

  srand(time(NULL));
  int even_direction=(rand()%2)+1;                        /* DIRECTION_RIGHT is 1, DIRECTION_LEFT is 2 */

  init_thread_data();

  while (1) {
    
    for (int i = 0; i < THREAD_COUNT; i++) {

      switch (i) {

        /* frog */
        case 0:
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_frog, NULL), "ERRORE THREAD 'rana'");
          break;

        /* crocodiles */
        case 1: case 2: case 3: case 4:
        case 5: case 6: case 7: case 8:
          crocodiles[i-1]=(struct crocodile_args){ i, even_direction };
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_crocodile, &crocodiles[i-1]), "ERRORE THREAD 'coccodrillo'");
          break;

        /* plants */
        case 9: case 10: case 11:
          plant_indexes[i-9]=i;
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_plant, (void*)&plant_indexes[i-9]), "ERRORE THREAD 'pianta'");
          break;

        /* timer */
        case 12:
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_timer, NULL), "ERRORE THREAD 'timerManche'");
          break;
          
        /* control */
        case 13:
            exit_on_pthread_error(pthread_create(&threads[i], NULL, run_control, &control), "ERRORE THREAD 'mancheControl'");
          break;
      }
    }

    /* Joinable threads, not joined yet: join and cancel cannot fail. */
    (void)pthread_join(threads[THREAD_COUNT-1], NULL);  /* the round lasts as long as the control thread */
    for (int i = 0; i < THREAD_COUNT-1; i++) {
      (void)pthread_cancel(threads[i]);
    }

    /* Cancellation is deferred: wait for the threads before destroying what they use. */
    for (int i = 0; i < THREAD_COUNT-1; i++) {
      report_pthread_error(pthread_join(threads[i], NULL), "ERRORE pthread_join");
    }

    /* Projectiles last, when no thread can create them. Cancel first: one could wait forever on a full buffer. */
    for (int i = 0; i < PROJECTILE_COUNT; i++) {
      if (projectile_joinable[i]) {
        (void)pthread_cancel(projectile_threads[i]);  /* not joined yet: cannot fail */
        report_pthread_error(pthread_join(projectile_threads[i], NULL), "ERRORE pthread_join proiettile");
        projectile_joinable[i]=false;
      }
    }

    /* No thread of the round is left: SIGWINCH comes back to this thread. */
    mask_sigwinch(SIG_UNBLOCK);

    report_pthread_error(pthread_mutex_destroy(&mutex), "ERRORE pthread_mutex_destroy");
    report_pthread_error(pthread_mutex_destroy(&frog_mutex), "ERRORE pthread_mutex_destroy");
    report_pthread_error(pthread_mutex_destroy(&pause_mutex), "ERRORE pthread_mutex_destroy");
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
void init_thread_data(){

  exit_on_pthread_error(pthread_mutex_init(&mutex, NULL), "ERRORE pthread_mutex_init");
  exit_on_pthread_error(pthread_mutex_init(&frog_mutex, NULL), "ERRORE pthread_mutex_init");
  exit_on_pthread_error(pthread_mutex_init(&pause_mutex, NULL), "ERRORE pthread_mutex_init");
  pause_flag = false;

  /* no projectile to join yet */
  memset(projectile_joinable, 0, sizeof(projectile_joinable));

  /* set before the threads exist: pthread_create makes it visible to all of them */
  struct collision_signals signals;
  init_collision_signals(&signals);
  publish_signals(&signals);
  time_left=ONE_SECOND*ROUND_SECONDS;
  
  if (sem_init(&empty, 0, BUFFER_SIZE) < 0 || sem_init(&full, 0, 0) < 0) {
    perror("ERRORE sem_init");
    exit(1);
  }


  memset(entity_buffer, 0, sizeof(entity_buffer));
  count = 0;  
  in = 0;     
  out = 0;    

  round_over=false;
} 


/**
 * @brief Waits on a semaphore, also when a signal interrupts the wait
 * 
 * @param semaphore The semaphore
 */
static void wait_semaphore(sem_t *semaphore) {

  /* Interrupted by a signal: wait again. */
  while (sem_wait(semaphore) < 0) {
    if (errno != EINTR) {
      perror("ERRORE sem_wait");
      exit(1);
    }
  }
}



/**
 * @brief Increments a semaphore. Ends the program if the semaphore is not valid
 * 
 * @param semaphore The semaphore
 */
static void post_semaphore(sem_t *semaphore) {

  if (sem_post(semaphore) < 0) {
    perror("ERRORE sem_post");
    exit(1);
  }
}



/**
 * @brief Puts an entity in the shared buffer. Waits if the buffer is full
 * 
 * @param entity The entity
 */
void buffer_put(struct entity entity){
  
  wait_semaphore(&empty);
  lock_mutex(&mutex);

  entity_buffer[in] = entity;
  in = (in + 1) % BUFFER_SIZE;
  count++;

  unlock_mutex(&mutex);
  post_semaphore(&full);
}



/**
 * @brief Takes an entity from the shared buffer. Waits if the buffer is empty
 * 
 * @param entity Where the entity is written
 */
void buffer_get(struct entity *entity){
  
  wait_semaphore(&full);
  lock_mutex(&mutex);

  *entity = entity_buffer[out];
  out = (out + 1) % BUFFER_SIZE;
  count--;

  unlock_mutex(&mutex);
  post_semaphore(&empty);
}



/**
 * @brief Publishes the signals the entity threads read, one atomic write per field
 * 
 * @param signals The copy run_control works on
 */
void publish_signals(const struct collision_signals *signals) {

  published.carrier_lane = signals->carrier_lane;
  published.stop_frog_projectile = signals->stop_frog_projectile;
  published.hit_enemy_lane = signals->hit_enemy_lane;
  published.killed_plant_id = signals->killed_plant_id;
  published.collided_projectile_id = signals->collided_projectile_id;
}



/**
 * @brief Pauses the round, or starts it again
 */
void toggle_pause() {

  lock_mutex(&pause_mutex);
  pause_flag = !pause_flag;
  unlock_mutex(&pause_mutex);
}