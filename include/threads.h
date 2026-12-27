#ifndef THREADS_H
#define THREADS_H

#include "game.h"
#include <sys/time.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <semaphore.h>

#define PAUSA 112                   /*TASTO 'P'- PAUSA*/
#define NUMERO_THREADS 14           /*NUMERO DEI PROCESSI FIGLI AVVIATI DALLA PROCEDURA "gestoreThread()"*/
#define NUMERO_PROIETTILI 4         /*PROIETTILI CONTEMPORANEI: 1 DELLA RANA E 1 PER OGNUNA DELLE 3 PIANTE*/


/* ----------------- STRUTTURE DATI SPECIFICHE PER LA VERSIONE THREAD -----------------*/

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

#define BUFFER_SIZE 150                                     //DIMENSIONE BUFFER COORDINATE CONDIVISO                              

extern struct posizione buffer_coordinate[BUFFER_SIZE];     //BUFFER COORDINATE CONDIVISO 
extern int count;                                           //NUMERO DI ELEMENTI NEL BUFFER
extern int in;                                              //INDICE PROSSIMO ELEMENTO DA INSERIRE
extern int out;                                             //INDICE PROSSIMO ELEMENTO DA PRELEVARE

extern pthread_mutex_t mutex;                               //SEMAFORO PER EVITARE RACE CONDITION SUL BUFFER
extern pthread_mutex_t mutex_rana;                          //SEMAFORO PER EVITARE RACE CONDITION SUL BUFFER
extern pthread_mutex_t pause_mutex;                         //SEMAFORO PER EVITARE RACE CONDITION SUL FLAG PAUSA    

extern sem_t empty;                                         //SEMAFORO PER TRACCIARE SPAZI VUOTI NEL BUFFER
extern sem_t full;                                          //SEMAFORO PER TRACCIARE ELEMENTI NEL BUFFER

/* Atomic: read without a lock by every entity thread and by the drawing code. */
extern atomic_bool pause_flag;                              //FLAG PER SEGNALARE LA PAUSA DI GIOCO

/* Atomic: set by the creator before pthread_create, cleared by the projectile, read by the creator. */
extern atomic_bool proiettileAttivo[NUMERO_PROIETTILI];     //ARRAY PER MEMORIZZARE LO STATO DEI PROIETTILI
extern struct posizione posizioneSparo[NUMERO_PROIETTILI];  //POSIZIONE DI PARTENZA DI OGNI PROIETTILE, SCRITTA DA CHI LO CREA
/* Atomic: written by mancheControl, read without a lock by the projectile threads. */
extern atomic_bool termineManche;                           //VARIABILE PER SEGNALARE IL TERMINE DELLA MANCHE AI THREAD PROIETTILE

/* I thread proiettile sono creati dai thread rana e pianta, non da
   gestoreThread, quindi non stanno in threads[] e prima non erano attesi da
   nessuno: erano detached. Qui si tiene il loro handle, per slot, cosi' che
   gestoreThread possa attenderli prima delle destroy. Lo slot e' lo stesso di
   proiettileAttivo: 0 la rana, 1-3 le piante. */
extern pthread_t threadProiettile[NUMERO_PROIETTILI];       //HANDLE DEI THREAD PROIETTILE, PER ATTENDERLI A FINE MANCHE
extern bool proiettileCreato[NUMERO_PROIETTILI];            //SLOT CON UN THREAD PROIETTILE ANCORA DA ATTENDERE

extern struct posizione pos_rana;                           //STRUTTURA DATI CHE CONTIENE TUTTE LE INFORMAZIONI DELLA RANA
                                                            //NECESSARIO CONDIVIDERE POS_RANA TRA IL THREAD RANA E I THREAD COCCODRILLI
                                                            //PER AGGIORNARE LA POSIZIONE DELLA RANA IN BASE AL MOVIMENTO DEI COCCODRILLI

extern struct published_signals published;
/* Atomic: milliseconds left in the manche, written by timerManche, read by mancheControl. */
extern atomic_int time_left;

void produciCoordinate(struct posizione oggetto);           //PROCEDURE SPECIFICHE DELLA VERSIONE THREAD (NON EREDITATE DALLA VERSIONE PROCESSI)
void consumaCoordinate(struct posizione *oggetto);
void publish_signals(const struct segnali *segnaliCollisioni);
void initDatiThread();
void pausaManche(); 
void bloccaMutex(pthread_mutex_t *mutex);
void sbloccaMutex(pthread_mutex_t *mutex);
void mascheraSigwinch(int come);

/* ----------------- PROCEDURE E FUNZIONI -----------------*/
/* --- THREAD ENTITA' ---*/
void* rana(void* arg);
void* coccodrillo(void* arg);
void* pianta(void* arg);
void* proiettile(void* arg);
void* timerManche(void* arg);
void* mancheControl(void* arg);


/* --- GESTIONE DELLA MANCHE --- */
void gestoreThread(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox);

#endif
