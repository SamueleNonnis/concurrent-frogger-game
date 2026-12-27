/* Shared by the process version and the thread version. */
#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <curses.h>
#include <time.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <termios.h>

/* Return values not checked on purpose: ncurses calls whose failure only changes
   the drawing, memset, sleep in the pause loops, and initscr, which exits on error. */


/* --- Screen --- */
#define MAXY 43                     /* rows of the screen */
#define MAXX 132                    /* columns of the screen */
#define Y_PLAYGROUND 38             /* rows of the game area */
#define X_PLAYGROUND 131            /* columns of the game area */
#define ALTEZZA_OGGETTO 3           /* rows of a frog or crocodile sprite */
#define LUNGHEZZA_RANA 5            /* columns of the frog sprite */
#define LUNGHEZZA_COCCODRILLO 15    /* columns of a crocodile sprite */
#define LUNGHEZZA_VITA 2            /* columns of the sprite of a life */
#define MARRONE_CUSTOM_COLOR 10     /* number of the custom color */


/* --- Movement --- */
#define PASSOY 3                    /* vertical step */
#define PASSOX 5                    /* horizontal step */
#define PASSO_PROIETTILE_Y 1        /* vertical step of a projectile */
#define VERSO_DESTRA 1
#define VERSO_SINISTRA 2


/* --- Positions --- */
#define COORDINATA_TANE_Y 2         /* row of all the dens */
#define PRIMA_TANA_X1 11            /* the two columns of the frog inside each den */
#define PRIMA_TANA_X2 16
#define SECONDA_TANA_X1 36
#define SECONDA_TANA_X2 41
#define TERZA_TANA_X1 61
#define TERZA_TANA_X2 66
#define QUARTA_TANA_X1 86
#define QUARTA_TANA_X2 91
#define QUINTA_TANA_X1 111
#define QUINTA_TANA_X2 116
#define START_X_RANA 61             /* starting column of the frog */
#define START_Y_RANA 35             /* starting row of the frog */
#define COCCODRILLO_START_SX 116    /* starting column of a crocodile going left */
#define COCCODRILLO_START_DX 1      /* starting column of a crocodile going right */
#define Y_PRIMOFLUSSO 32            /* row of lane 1, the closest to the start */
#define Y_OTTAVOFLUSSO 11           /* row of lane 8, the closest to the dens */
#define BORDO_SINISTRO 0


/* --- Keys --- */
#define SU 65                       /* arrows: last byte of the escape sequence, from ESC [ A to ESC [ D */
#define GIU 66
#define SINISTRA 68
#define DESTRA 67
#define SPAZIO 32                   /* space bar */
#define QUIT 113                    /* 'q' */


/* --- Logic --- */
#define NUMERO_ENTITA 16            /* entities on the map: frog, 4 projectiles, 3 plants, 8 crocodiles */
#define PRIMO_FLUSSO 1
#define OTTAVO_FLUSSO 8
#define BUONO 1                     /* type of a good crocodile */
#define NEMICO 2                    /* type of an enemy crocodile */
#define INIT_VAL -100               /* a signal or a position not set yet */
#define HIDE -1                     /* coordinate of a hidden projectile or plant */
#define PROBABILITA_NEMICI 20       /* chance that a crocodile is an enemy, percent */

/* How a round ends. From 1 to 5 it is the den the frog has reached. */
#define ROUND_RUNNING -1
#define ROUND_TIME_OVER 0
#define ROUND_FROG_DEAD 6


/* --- Waits, in milliseconds --- */
#define TIMEOUT_IMMERSIONE 100      /* one blink of a diving crocodile */

#define MAX_VELOCITA_1 600          /* between two moves in lanes 1 and 8: width of the random range */
#define MIN_VELOCITA_1 450          /* between two moves in lanes 1 and 8: shortest wait */

#define MAX_VELOCITA_2 550          /* between two moves in lanes 2 and 7: width of the random range */
#define MIN_VELOCITA_2 350          /* between two moves in lanes 2 and 7: shortest wait */

#define MAX_VELOCITA_3 450          /* between two moves in lanes 3 and 6: width of the random range */
#define MIN_VELOCITA_3 250          /* between two moves in lanes 3 and 6: shortest wait */

#define MAX_VELOCITA_4 350          /* between two moves in lanes 4 and 5: width of the random range */
#define MIN_VELOCITA_4 150          /* between two moves in lanes 4 and 5: shortest wait */

#define TIMEOUT_PROIETTILE 100      /* between two moves of a projectile */
#define MAX_INTERVALLO_P 3501       /* before a plant fires: width of the random range */
#define MIN_INTERVALLO_P 500        /* before a plant fires: shortest wait */

#define PRINT_TIME_PIANTA 300       /* between two updates of a plant */
#define MAX_INTERVALLO_PIANTA 1001  /* before a killed plant is back: width of the random range */
#define MIN_INTERVALLO_PIANTA 200   /* before a killed plant is back: shortest wait */

#define INTERVALLO_FINE_MANCHE 700  /* end of round screen */
#define INTERVALLO_FINE_GIOCO 3000  /* end of game screen */


/* --- Player --- */
#define ISTANTE 1000                /* one second, in milliseconds */
#define NUMERO_VITE 5               /* lives at the start */
#define NUMERO_TANE 5               /* dens to reach */
#define TEMPO_MANCHE 50             /* length of a round, in seconds */
#define PUNTEGGIO_INIZIALE 0        /* score at the start */


/* --- Entity ids --- */
#define ID_RANA -1
#define ID_BUONO_DX 1
#define ID_BUONO_SX 2
#define ID_NEMICO_DX 3
#define ID_NEMICO_SX 4
#define ID_PIANTA_1 11
#define ID_PIANTA_2 12
#define ID_PIANTA_3 13
#define ID_PROIETTILE_RANA -21
#define ID_PROIETTILE_PIANTA_1 21
#define ID_PROIETTILE_PIANTA_2 22
#define ID_PROIETTILE_PIANTA_3 23
#define ID_SPAZIO_VUOTO 100
#define ANNEGA_RANA 200             /* a crocodile under water: the frog on it drowns */


/* --- Data structures --- */
/* An entity on the map: frog, crocodile, plant or projectile. */
struct posizione {
    int idOggetto;	        /* one of the ID_ constants */
    int x;
    int y;
    int direzione;          /* VERSO_DESTRA or VERSO_SINISTRA */
    int tipo;               /* BUONO or NEMICO, crocodiles only */
    int x_immersione;       /* column where an enemy crocodile dives, random */
};
 

/* Why the round ended. */
struct segnaliManche {
    bool tempoScaduto;  
    bool ranaMorta;
    bool tanaChiusa;
    int idTanaChiusa;
};


/* The state of the player. */
struct gameInfo {
    int vite;
    int taneRimaste;
    int tempoResiduo;       /* milliseconds left in the round */
    int punteggio;

    int schemaTane[5];      /* 1 for a den already reached */

    struct segnaliManche segnaliManche; /* why the last round ended */
};


/* The collision signals. mancheControl writes them, the entities get a copy. */
struct segnali {
    int idCoccodrilloTrasportoRana;	    /* lane of the crocodile carrying the frog, -1 for none */
    int x_ranaSalita;                   /* column of the frog while it is carried */
    bool disattivaProiettileRana;       /* the frog's projectile has hit something */
    bool ranaAnnegata;                  /* the frog is dead, for any reason */

    int nemicoColpito;                  /* lane of the enemy crocodile hit by the frog */
    int idPiantaUccisa;                 /* plant hit by the frog */

    int idProiettilePiantaColliso;      /* plant projectile that has hit something */

    int idTanaChiusa;                   /* den the frog is in, -1 for none */
    bool flagPuntiProgresso[15];        /* points already given: 0 to 7 for the lanes, 8 to 10 for the time */
};


/* An optional line of the info bar: its text and its color pair. */
struct notice {
    const char *text;
    int color;
};


/* --- Sprites --- */
extern char benvenuto[Y_PLAYGROUND][X_PLAYGROUND];
extern char gameOver[Y_PLAYGROUND][X_PLAYGROUND];
extern char partitaVinta[Y_PLAYGROUND][X_PLAYGROUND];
extern char ranaMorta[Y_PLAYGROUND][X_PLAYGROUND];
extern char tempoScaduto[Y_PLAYGROUND][X_PLAYGROUND];
extern char tanaChiusa[Y_PLAYGROUND][X_PLAYGROUND];
extern char vita[LUNGHEZZA_VITA + 1];


/* ----- Functions ----- */

/* --- Drawing --- */
void graficaFinePartita(WINDOW* finestra, struct gameInfo playerInfo);
void graficaFineManche(WINDOW* infoWin, WINDOW* gameBox, struct gameInfo playerInfo);
void aggiornaGrafica(WINDOW* infoWin, WINDOW* gameBox, struct posizione posizioni_entita[NUMERO_ENTITA], struct gameInfo playerInfo, const struct notice *notice);
void ripristinaFinestre(WINDOW* infoWin, WINDOW* gameBox);
void stampaSprite(WINDOW* finestra, struct posizione entita);
void stampaSfondo(WINDOW* finestra, char *sfondo, int schemaTane[5]);
void stampaInfo(WINDOW* finestra, struct gameInfo playerInfo, const struct notice *notice);
void gameColors();


/* --- Movement --- */
void muoviSopra(struct posizione *posizioneOggetto);
void muoviSotto(struct posizione *posizioneOggetto);
void muoviDestra(struct posizione *posizioneOggetto);
void muoviSinistra(struct posizione *posizioneOggetto);
void muoviRana(struct posizione *posizioneOggetto, int tastoPremuto);
void muoviCoccodrillo(struct posizione *coccodrillo);


/* --- Entities --- */
void initRana(struct posizione *rana);
void initProiettile(struct posizione *proiettile, struct posizione pos_oggettoPartenza);
void initPianta(struct posizione *pianta, int id);
void initCoccodrillo(struct posizione *coccodrillo, int flusso, int direzioneFlussiPari);
void initTimeoutCoccodrillo(int *timeout, int flusso);
void setTipoCoccodrillo(struct posizione *coccodrillo);
void convert_crocodile(struct posizione *coccodrillo, int *idCoccodrillo);
bool immersioneCoccodrillo(int timeout, int *i, struct posizione *pos_coccodrillo, int *idCoccodrillo);


/* --- Collisions --- */
bool isSopraCoccodrillo(struct posizione coccodrillo, struct posizione rana);
int rilevaTana(struct posizione rana);


/* --- Round --- */
void initPosizioniEntita(struct posizione posizioni_entita[NUMERO_ENTITA]);
void initSegnaliCollisioni(struct segnali *segnaliCollisioni);
void aggiornaPosizioni(struct posizione valore_letto, struct posizione posizioni_entita[NUMERO_ENTITA]);
void gestoreCollisioni(struct posizione posizioni_entita[NUMERO_ENTITA], struct segnali *segnaliCollisioni, struct gameInfo *playerInfo);
int controlloFineManche(struct gameInfo playerInfo, struct segnali segnaliCollisioni);
void set_round_outcome(struct segnaliManche *segnaliManche, int outcome);


/* --- Game --- */
void installaGestoreSegnali();
void initPlayerInfo(struct gameInfo *playerInfo);
void initSegnaliManche(struct segnaliManche *segnaliManche);
bool checkFinePartita(struct gameInfo playerInfo);
void calcolaViteETane(struct gameInfo *playerInfo);


/* --- Written by each version --- */
void run_round(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox);
void stop_entities(void);

#endif
