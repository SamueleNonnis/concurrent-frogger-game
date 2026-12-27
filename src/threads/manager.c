#include "threads.h"

/* described in threads.h */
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
 * @brief does nothing - the threads end with the process
 */
void stop_entities(void) {
}



/**
 * @brief blocks or unblocks SIGWINCH in the calling thread
 * 
 * @param how SIG_BLOCK or SIG_UNBLOCK
 */
void mask_sigwinch(int how) {

  sigset_t set;

  /* valid arguments - these calls cannot fail */
  (void)sigemptyset(&set);
  (void)sigaddset(&set, SIGWINCH);
  (void)pthread_sigmask(how, &set, NULL);
}



/**
 * @brief prints the error of a pthread function if any
 * 
 * @param error returned value - 0 for no error
 * @param message prefix of the message
 */
static void report_pthread_error(int error, const char *message) {

  /* pthread functions return the error code and do not set errno */
  if (error != 0) {
    errno = error;
    perror(message);
  }
}



/**
 * @brief prints the error of a pthread function if any and ends the program
 * 
 * @param error returned value - 0 for no error
 * @param message prefix of the message
 */
static void exit_on_pthread_error(int error, const char *message) {

  if (error != 0) {
    report_pthread_error(error, message);
    exit(1);
  }
}



/**
 * @brief locks a mutex - ends the program if the mutex is not valid
 * 
 * @param mutex the mutex
 */
void lock_mutex(pthread_mutex_t *mutex) {
  exit_on_pthread_error(pthread_mutex_lock(mutex), "pthread_mutex_lock");
}



/**
 * @brief unlocks a mutex - ends the program if the mutex is not valid
 * 
 * @param mutex the mutex
 */
void unlock_mutex(pthread_mutex_t *mutex) {
  exit_on_pthread_error(pthread_mutex_unlock(mutex), "pthread_mutex_unlock");
}



/**
 * @brief plays a round - creates the threads - waits for the control thread - stops the others
 * 
 * @param player_info state of the player
 * @param info_win the info bar
 * @param game_box the game area
 */
void run_round(struct game_info *player_info, WINDOW *info_win, WINDOW *game_box) {

  pthread_t threads[THREAD_COUNT];
  int plant_indexes[3];
  struct crocodile_args crocodiles[8];
  struct control_args control = { player_info, info_win, game_box };
  
  /* SIGWINCH only for run_control - inherited as blocked by the new threads */
  mask_sigwinch(SIG_BLOCK);

  srand(time(NULL));
  int even_direction=(rand()%2)+1;                        /* direction of the even lanes - 1 right - 2 left */

  init_thread_data();

  while (1) {
    
    for (int i = 0; i < THREAD_COUNT; i++) {

      switch (i) {

        /* frog */
        case 0:
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_frog, NULL), "pthread_create frog");
          break;

        /* crocodiles */
        case 1: case 2: case 3: case 4:
        case 5: case 6: case 7: case 8:
          crocodiles[i-1]=(struct crocodile_args){ i, even_direction };
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_crocodile, &crocodiles[i-1]), "pthread_create crocodile");
          break;

        /* plants */
        case 9: case 10: case 11:
          plant_indexes[i-9]=i;
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_plant, (void*)&plant_indexes[i-9]), "pthread_create plant");
          break;

        /* timer */
        case 12:
          exit_on_pthread_error(pthread_create(&threads[i], NULL, run_timer, NULL), "pthread_create timer");
          break;
          
        /* control */
        case 13:
            exit_on_pthread_error(pthread_create(&threads[i], NULL, run_control, &control), "pthread_create control");
          break;
      }
    }

    /* threads not joined yet - join and cancel cannot fail */
    (void)pthread_join(threads[THREAD_COUNT-1], NULL);  /* the control thread ends the round */
    for (int i = 0; i < THREAD_COUNT-1; i++) {
      (void)pthread_cancel(threads[i]);
    }

    /* deferred cancellation - join before destroying the shared data */
    for (int i = 0; i < THREAD_COUNT-1; i++) {
      report_pthread_error(pthread_join(threads[i], NULL), "pthread_join");
    }

    /* projectiles last - no thread can create new ones - some may wait on a full buffer */
    for (int i = 0; i < PROJECTILE_COUNT; i++) {
      if (projectile_joinable[i]) {
        (void)pthread_cancel(projectile_threads[i]);  /* not joined yet - cannot fail */
        report_pthread_error(pthread_join(projectile_threads[i], NULL), "pthread_join projectile");
        projectile_joinable[i]=false;
      }
    }

    /* round threads all ended - SIGWINCH back to this thread */
    mask_sigwinch(SIG_UNBLOCK);

    report_pthread_error(pthread_mutex_destroy(&mutex), "pthread_mutex_destroy");
    report_pthread_error(pthread_mutex_destroy(&frog_mutex), "pthread_mutex_destroy");
    report_pthread_error(pthread_mutex_destroy(&pause_mutex), "pthread_mutex_destroy");
    if (sem_destroy(&empty) < 0)
      perror("sem_destroy");
    if (sem_destroy(&full) < 0)
      perror("sem_destroy");

    break;
  }
}



/**
 * @brief initializes the data shared by the threads
 */
void init_thread_data(){

  exit_on_pthread_error(pthread_mutex_init(&mutex, NULL), "pthread_mutex_init");
  exit_on_pthread_error(pthread_mutex_init(&frog_mutex, NULL), "pthread_mutex_init");
  exit_on_pthread_error(pthread_mutex_init(&pause_mutex, NULL), "pthread_mutex_init");
  pause_flag = false;

  /* no projectile to join yet */
  memset(projectile_joinable, 0, sizeof(projectile_joinable));

  /* set before pthread_create - visible to all the threads */
  struct collision_signals signals;
  init_collision_signals(&signals);
  publish_signals(&signals);
  time_left=ONE_SECOND*ROUND_SECONDS;
  
  if (sem_init(&empty, 0, BUFFER_SIZE) < 0 || sem_init(&full, 0, 0) < 0) {
    perror("sem_init");
    exit(1);
  }


  memset(entity_buffer, 0, sizeof(entity_buffer));
  count = 0;  
  in = 0;     
  out = 0;    

  round_over=false;
} 


/**
 * @brief waits on a semaphore - retries if interrupted by a signal
 * 
 * @param semaphore the semaphore
 */
static void wait_semaphore(sem_t *semaphore) {

  /* interrupted by a signal - wait again */
  while (sem_wait(semaphore) < 0) {
    if (errno != EINTR) {
      perror("sem_wait");
      exit(1);
    }
  }
}



/**
 * @brief increments a semaphore - ends the program if the semaphore is not valid
 * 
 * @param semaphore the semaphore
 */
static void post_semaphore(sem_t *semaphore) {

  if (sem_post(semaphore) < 0) {
    perror("sem_post");
    exit(1);
  }
}



/**
 * @brief puts an entity in the shared buffer - waits if the buffer is full
 * 
 * @param entity the entity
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
 * @brief takes an entity from the shared buffer - waits if the buffer is empty
 * 
 * @param entity where the entity is written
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
 * @brief publishes the signals read by the entity threads - one atomic write per field
 * 
 * @param signals private copy of run_control
 */
void publish_signals(const struct collision_signals *signals) {

  published.carrier_lane = signals->carrier_lane;
  published.stop_frog_projectile = signals->stop_frog_projectile;
  published.hit_enemy_lane = signals->hit_enemy_lane;
  published.killed_plant_id = signals->killed_plant_id;
  published.collided_projectile_id = signals->collided_projectile_id;
}



/**
 * @brief pauses or resumes the round
 */
void toggle_pause() {

  lock_mutex(&pause_mutex);
  pause_flag = !pause_flag;
  unlock_mutex(&pause_mutex);
}