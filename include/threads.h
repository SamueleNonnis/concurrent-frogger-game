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


/*UTILIZZATA PER RACCOGLIERE INFORMAZIONI DEL GIOCATORE*/ 
struct gameInfo {
    int vite;               /* VITE RIMASTE*/
    int taneRimaste;        /* TANE RIMASTE*/
    /* Atomic: written by timerManche, read by mancheControl. */
    atomic_int tempoResiduo; /* TEMPO RESIDUO*/
    int punteggio;          /* PUNTEGGIO ACCUMULATO*/

    int schemaTane[5];      /* INDICA SE E QUALI TANE SONO CHIUSE O ANCORA APERTE*/

    struct segnaliManche segnaliManche; /* PER SEGNALARE LA FINE DELLA MANCHE*/
};


/*UTILIZZATA PER CONTENERE I SENGALI SCAMBIATI TRA I PROCESSI*/ 
struct segnali {
    /* The atomic fields are read by other threads during the manche, without a lock. */
    atomic_int idCoccodrilloTrasportoRana;	    /* ID COCCODRILLO CHE TRASPORTA LA RANA*/
    int direzioneTrasporto;             /* DIREZIONE DI TRASPORTO DEL COCCODRILLO*/
    atomic_bool disattivaProiettileRana; /* FLAG PER DISATTIVARE IL PROIETTILE DELLA RANA*/
    bool ranaAnnegata;                  /* FLAG PER SEGNALARE IN GENERALE LA MORTE DELLA RANA NELLE COLLISIONI*/

    atomic_int nemicoColpito;           /* ID COCCODRILLO COLPITO DA RANA*/
    atomic_int idPiantaUccisa;          /* ID PIANTA COLPITA DA RANA*/

    bool disattivaProiettilePianta;     /* FLAG PER DISATTIVARE IL PROIETTILE DELLA PIANTA*/
    atomic_int idProiettilePiantaColliso; /* ID DEL PROIETTILE DELLA PIANTA CHE HA COLLISO*/

    int idTanaChiusa;                   /* NUMERO DELLA TANA CHIUSA*/
    bool flagPuntiProgresso[15];        /* FLAG PER ATTRIBUZIONE DEI PUNTI BASATI SUL PROGRESSO DELLA RANA NEL GIOCO*/
};


/* ----------------- STRUTTURE DATI SPECIFICHE PER LA VERSIONE THREAD -----------------*/


#define BUFFER_SIZE 150                                     //DIMENSIONE BUFFER COORDINATE CONDIVISO                              

extern int direzioneFlussiPari;                             //VALORE CHE DETERMINA LA DIREZIONE DEI FLUSSI PARI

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

extern WINDOW *infoWin;                                     //FINESTRA PER STAMPA INFORMAZIONI DI GIOCO
extern WINDOW *gameBox;                                     //FINESTRA PER STAMPA AREA DI GIOCO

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

extern struct gameInfo playerInfo;                          //INFORMAZIONI SUL PROGRESSO DEL GIOCATORE
extern struct segnali segnaliCollisioni;                    //STRUTTURA DATI CHE CONTIENE INFORMAZIONI SULLE COLLISIONI

void produciCoordinate(struct posizione oggetto);           //PROCEDURE SPECIFICHE DELLA VERSIONE THREAD (NON EREDITATE DALLA VERSIONE PROCESSI)
void consumaCoordinate(struct posizione *oggetto);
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


/* --- GRAFICA ---*/
void graficaFinePartita();
void graficaFineManche();
void aggiornaGrafica(struct posizione posizioni_entita[NUMERO_ENTITA]);
void ripristinaFinestre();
void stampaSprite(struct posizione entita);
void stampaSfondo(char *sfondo, int schemaTane[5]);
void stampaInfo();


/* --- DATI DEGLI OGGETTI --- */
void initCoccodrillo(struct posizione *coccodrillo, int flusso);


/* --- GESTIONE DELLA MANCHE --- */
void initSegnaliCollisioni();
void aggiornaPosizioni(struct posizione posizioni_entita[NUMERO_ENTITA]);
void gestoreCollisioni(struct posizione posizioni_entita[NUMERO_ENTITA]);
bool controlloFineManche();


/* --- GESTIONE DELLA PARTITA --- */
void initPlayerInfo();
bool checkFinePartita();
void initSegnaliManche();
void gestoreThread();
void calcolaViteETane();


void debug(int x);

#endif
