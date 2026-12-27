#ifndef PROCESSES_H
#define PROCESSES_H

#include "game.h"
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/prctl.h>

#define NUMERO_PROCESSI 14          /*NUMERO DEI PROCESSI FIGLI AVVIATI DALLA PROCEDURA "GESTOREPROCESSI()"*/


/*UTILIZZATA PER RACCOGLIERE INFORMAZIONI DEL GIOCATORE*/ 
struct gameInfo {
    int vite;               /* VITE RIMASTE*/
    int taneRimaste;        /* TANE RIMASTE*/
    int tempoResiduo;       /* TEMPO RESIDUO*/
    int punteggio;          /* PUNTEGGIO ACCUMULATO*/

    int schemaTane[5];      /* INDICA SE E QUALI TANE SONO CHIUSE O ANCORA APERTE*/

    struct segnaliManche segnaliManche; /* PER SEGNALARE LA FINE DELLA MANCHE*/
};


/*UTILIZZATA PER CONTENERE I SENGALI SCAMBIATI TRA I PROCESSI*/ 
struct segnali {
    int idCoccodrilloTrasportoRana;	    /* ID COCCODRILLO CHE TRASPORTA LA RANA*/
    int direzioneTrasporto;             /* DIREZIONE DI TRASPORTO DEL COCCODRILLO*/
    int y_ranaSalita;                   /* COORDINATA Y NEL MOMENTO IN CUI LA RANA SALE SUL COCCODRILLO*/
    int x_ranaSalita;                   /* COORDINATA X NEL MOMENTO IN CUI LA RANA SALE SUL COCCODRILLO*/
    bool disattivaProiettileRana;       /* FLAG PER DISATTIVARE IL PROIETTILE DELLA RANA*/
    bool ranaAnnegata;                  /* FLAG PER SEGNALARE IN GENERALE LA MORTE DELLA RANA NELLE COLLISIONI*/

    int nemicoColpito;                  /* ID COCCODRILLO COLPITO DA RANA*/
    int idPiantaUccisa;                 /* ID PIANTA COLPITA DA RANA*/

    bool disattivaProiettilePianta;     /* FLAG PER DISATTIVARE IL PROIETTILE DELLA PIANTA*/
    int idProiettilePiantaColliso;      /* ID DEL PROIETTILE DELLA PIANTA INTERESSATO*/

    int idTanaChiusa;                   /* NUMERO DELLA TANA CHIUSA*/
    bool flagPuntiProgresso[15];        /* FLAG PER ATTRIBUZIONE DEI PUNTI BASATI SUL PROGRESSO DELLA RANA NEL GIOCO*/
};


/* ----------------- PROCEDURE E FUNZIONI -----------------*/

/* --- PROCESSI ENTITA' ---*/
void rana(int w_fd_coordinate, int r_fd_segnali, int r_fd_trasporto, WINDOW *tastiera);
void coccodrillo(int w_fd_coordinate, int w_fd_trasporto, int r_fd_segnali, int flusso, int direzioneFlussiPari);
void pianta(int w_fd_coordinate, int r_fd_segnali, int idPianta);
void proiettile(int w_fd_coordinate, int r_fd_segnali, struct posizione pos_oggettoPartenza, int intervalloProiettile);
void timerManche(int w_fd_timerManche);
void mancheControl(int w_fd_segnali, int r_fd_coordinate, int r_fd_timerManche, struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox);


/* --- GRAFICA ---*/
void graficaFinePartita(WINDOW* finestra, struct gameInfo playerInfo);
void graficaFineManche(WINDOW* infoWin, WINDOW* gameBox, struct gameInfo playerInfo);
void aggiornaGrafica(WINDOW* infoWin, WINDOW* gameBox, struct posizione posizioni_entita[NUMERO_ENTITA], struct gameInfo playerInfo);
void ripristinaFinestre(WINDOW* infoWin, WINDOW* gameBox);
void stampaSprite(WINDOW* finestra, struct posizione entita);
void stampaSfondo(WINDOW* finestra, char *sfondo, int schemaTane[5]);
void stampaInfo(WINDOW* finestra, struct gameInfo playerInfo);


/* --- DATI DEGLI OGGETTI --- */
void initCoccodrillo(struct posizione *coccodrillo, int flusso, int direzioneFlussiPari);


/* --- GESTIONE DELLA MANCHE --- */
void initSegnaliCollisioni(struct segnali *segnaliCollisioni);
void aggiornaPosizioni(int r_fd_coordinate, struct posizione posizioni_entita[NUMERO_ENTITA]);
void gestoreCollisioni(int r_fd_timerManche, struct posizione posizioni_entita[NUMERO_ENTITA], struct segnali *segnaliCollisioni, struct gameInfo *playerInfo);
bool controlloFineManche( struct gameInfo playerInfo, struct segnali segnaliCollisioni, int *status);
void salvaDatiFineManche(struct gameInfo *playerInfo, int statusFineManche);


/* --- GESTIONE DELLA PARTITA --- */
void initPlayerInfo(struct gameInfo *playerInfo);
bool checkFinePartita(struct gameInfo playerInfo);
void initSegnaliManche(struct segnaliManche *segnaliManche);
void gestoreProcessi(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox, WINDOW *tastiera);
bool leggiDaPipe(int fd, void *buffer, size_t byte);
void scriviSuPipe(int fd, const void *buffer, size_t byte);
void calcolaViteETane(struct gameInfo *playerInfo);
void caricaDatiFineManche(struct gameInfo *playerInfo);


void debug(WINDOW* finestra, int x);

#endif
