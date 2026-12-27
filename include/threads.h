#ifndef THREADS_H
#define THREADS_H

#include "game.h"
#include <sys/time.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <semaphore.h>

#define PAUSE 112                   /* 'p' */
#define THREAD_COUNT 14             /* frog + 8 crocodiles + 3 plants + timer + control */
#define PROJECTILE_COUNT 4          /* 1 frog + 3 plants */


/* ----- data structures of the thread version ----- */

/* written by run_control once per update - read by the entity threads without lock */
struct published_signals {
    atomic_int carrier_lane;
    atomic_bool stop_frog_projectile;
    atomic_int hit_enemy_lane;
    atomic_int killed_plant_id;
    atomic_int collided_projectile_id;
};

/* argument of a crocodile thread */
struct crocodile_args {
    int lane;
    int even_direction;     /* direction of the even lanes */
};

/* argument of run_control */
struct control_args {
    struct game_info *player_info;
    WINDOW *info_win;
    WINDOW *game_box;
};

#define BUFFER_SIZE 150                                     /* size of the shared buffer */

extern struct entity entity_buffer[BUFFER_SIZE];            /* shared buffer */
extern int count;                                           /* elements in the buffer */
extern int in;                                              /* next slot to write */
extern int out;                                             /* next slot to read */

extern pthread_mutex_t mutex;                               /* guards the buffer */
extern pthread_mutex_t frog_mutex;                          /* guards the frog */
extern pthread_mutex_t pause_mutex;                         /* guards the update of pause_flag */

extern sem_t empty;                                         /* free slots of the buffer */
extern sem_t full;                                          /* used slots of the buffer */

/* atomic - read by all the threads without lock */
extern atomic_bool pause_flag;                              /* true while the game is paused */

/* atomic - set by the shooter - cleared by the projectile */
extern atomic_bool projectile_active[PROJECTILE_COUNT];     /* true while the projectile is in flight */
extern struct entity shooters[PROJECTILE_COUNT];            /* entity that fires for each slot */
/* atomic - written by run_control - read by the projectiles without lock */
extern atomic_bool round_over;                              /* round over - projectiles must stop */

/* projectile threads - slot 0 for the frog - slots 1 to 3 for the plants */
extern pthread_t projectile_threads[PROJECTILE_COUNT];      /* joined at the end of the round */
extern bool projectile_joinable[PROJECTILE_COUNT];          /* true if the slot has a thread to join */

extern struct entity frog;                                  /* moved by its thread and by the crocodile that carries it */

extern struct published_signals published;
/* atomic - ms left in the round - written by run_timer - read by run_control */
extern atomic_int time_left;

void buffer_put(struct entity entity);
void buffer_get(struct entity *entity);
void publish_signals(const struct collision_signals *signals);
void init_thread_data();
void toggle_pause(); 
void lock_mutex(pthread_mutex_t *mutex);
void unlock_mutex(pthread_mutex_t *mutex);
void mask_sigwinch(int how);

/* ----- functions ----- */
/* --- entity threads --- */
void* run_frog(void* arg);
void* run_crocodile(void* arg);
void* run_plant(void* arg);
void* run_projectile(void* arg);
void* run_timer(void* arg);
void* run_control(void* arg);

#endif
