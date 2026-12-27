#ifndef THREADS_H
#define THREADS_H

#include "game.h"
#include <sys/time.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <semaphore.h>

#define PAUSA 112                   /* 'p' */
#define NUMERO_THREADS 14           /* threads started by run_round: frog, 8 crocodiles, 3 plants, timer, control */
#define NUMERO_PROIETTILI 4         /* one for the frog and one for each of the 3 plants */


/* ----- Data structures of the thread version ----- */

/* The signals the entity threads read, without a lock. Written by mancheControl once per update. */
struct published_signals {
    atomic_int idCoccodrilloTrasportoRana;
    atomic_bool disattivaProiettileRana;
    atomic_int nemicoColpito;
    atomic_int idPiantaUccisa;
    atomic_int idProiettilePiantaColliso;
};

/* Argument of a crocodile thread. */
struct crocodile_args {
    int lane;
    int even_direction;     /* direction of the even lanes */
};

/* Argument of mancheControl. */
struct control_args {
    struct gameInfo *playerInfo;
    WINDOW *infoWin;
    WINDOW *gameBox;
};

#define BUFFER_SIZE 150                                     /* size of the shared buffer */

extern struct posizione buffer_coordinate[BUFFER_SIZE];     /* the shared buffer */
extern int count;                                           /* elements in the buffer */
extern int in;                                              /* next slot to write */
extern int out;                                             /* next slot to read */

extern pthread_mutex_t mutex;                               /* guards the buffer */
extern pthread_mutex_t mutex_rana;                          /* guards pos_rana */
extern pthread_mutex_t pause_mutex;                         /* guards the change of pause_flag */

extern sem_t empty;                                         /* free slots of the buffer */
extern sem_t full;                                          /* used slots of the buffer */

/* Atomic: read without a lock by every entity thread and by the drawing code. */
extern atomic_bool pause_flag;                              /* true while the game is paused */

/* Atomic: set by the creator before pthread_create, cleared by the projectile, read by the creator. */
extern atomic_bool proiettileAttivo[NUMERO_PROIETTILI];     /* true while the projectile of the slot is flying */
extern struct posizione posizioneSparo[NUMERO_PROIETTILI];  /* the entity that fires, for each slot */
/* Atomic: written by mancheControl, read without a lock by the projectile threads. */
extern atomic_bool termineManche;                           /* the round is over: the projectiles must stop */

/* The projectile threads are created by the frog and by the plants. Slot 0 is the frog, 1 to 3 the plants. */
extern pthread_t threadProiettile[NUMERO_PROIETTILI];       /* joined at the end of the round */
extern bool proiettileCreato[NUMERO_PROIETTILI];            /* true while the slot has a thread to join */

extern struct posizione pos_rana;                           /* the frog: its thread moves it, and so does the crocodile that carries it */

extern struct published_signals published;
/* Atomic: milliseconds left in the round, written by timerManche, read by mancheControl. */
extern atomic_int time_left;

void produciCoordinate(struct posizione oggetto);
void consumaCoordinate(struct posizione *oggetto);
void publish_signals(const struct segnali *segnaliCollisioni);
void initDatiThread();
void pausaManche(); 
void bloccaMutex(pthread_mutex_t *mutex);
void sbloccaMutex(pthread_mutex_t *mutex);
void mascheraSigwinch(int come);

/* ----- Functions ----- */
/* --- Entity threads --- */
void* rana(void* arg);
void* coccodrillo(void* arg);
void* pianta(void* arg);
void* proiettile(void* arg);
void* timerManche(void* arg);
void* mancheControl(void* arg);

#endif
