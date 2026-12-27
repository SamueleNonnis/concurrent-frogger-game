#include "processes.h"

/**
 * @brief A crocodile. There are 8 of them, one for each lane
 * 
 * @param w_fd_coordinate Pipe of the positions, to write
 * @param w_fd_trasporto Pipe of the carried frog, to write
 * @param r_fd_segnali Pipe of the collision signals, to read
 * @param flusso The lane, 1 to 8
 * @param direzioneFlussiPari Direction of the even lanes
 */
void coccodrillo(int w_fd_coordinate, int w_fd_trasporto, int r_fd_segnali, int flusso, int direzioneFlussiPari){
    
    srand(getpid());                                                        /* a different seed in each process */
    struct posizione pos_coccodrillo, tmp_rana;                             /* the crocodile, and the frog it carries */
    struct segnali segnaliCollisioni;
    bool immersione=false;                                                  /* true while it dives */
    int i=0, timeout;                                                       /* step of the dive, and wait between two moves */

    initTimeoutCoccodrillo(&timeout, flusso);
    initCoccodrillo(&pos_coccodrillo, flusso, direzioneFlussiPari);
    initRana(&tmp_rana);
    initSegnaliCollisioni(&segnaliCollisioni);
        
    int idCoccodrillo=pos_coccodrillo.idOggetto;                            /* the id it takes back after a blink */
        
    scriviSuPipe(w_fd_coordinate,&pos_coccodrillo,sizeof(pos_coccodrillo));
    
    while(1) {
        if(!leggiDaPipe(r_fd_segnali,&segnaliCollisioni,sizeof(segnaliCollisioni)))
            exit(0);                                                        /* the pipe is closed: the round is over */
            
        if(segnaliCollisioni.nemicoColpito==flusso)
            convert_crocodile(&pos_coccodrillo, &idCoccodrillo);
            
        if(!immersione){
            muoviCoccodrillo(&pos_coccodrillo);                             /* a diving crocodile does not move */

            if(segnaliCollisioni.idCoccodrilloTrasportoRana ==flusso){      /* the frog is on this crocodile */
                if(pos_coccodrillo.direzione==VERSO_DESTRA)
                    tmp_rana.x=segnaliCollisioni.x_ranaSalita+PASSOX;  
                else
                    tmp_rana.x=segnaliCollisioni.x_ranaSalita-PASSOX;
                scriviSuPipe(w_fd_trasporto,&tmp_rana,sizeof(tmp_rana));
            } 
        }

        immersione = immersioneCoccodrillo(timeout, &i, &pos_coccodrillo, &idCoccodrillo);

        scriviSuPipe(w_fd_coordinate,&pos_coccodrillo,sizeof(pos_coccodrillo));
    }
}




/**
 * @brief Makes a projectile die with the process that created it
 * 
 * @param genitore Pid of the creator, read before the fork
 */
static void legaAlGenitore(pid_t genitore){

    /* The projectile is a grandchild of main: the signal handler kills the
       fourteen round processes it has registered and knows nothing about this
       one, which can sit in napms for up to four seconds before its first
       write. PR_SET_PDEATHSIG has the kernel send SIGKILL here the moment the
       process that forked it dies, so no projectile outlives the game.

       The getppid check covers the window between fork and prctl: a parent
       dying in there would leave the request set too late, and nobody would
       ever send that signal.

       prctl is a Linux system call with no POSIX equivalent, so from here on
       the game builds on Linux and nowhere else. */
    (void)prctl(PR_SET_PDEATHSIG, SIGKILL);  /* valid signal: cannot fail */
    if(getppid() != genitore)
        _exit(0);
}



/**
 * @brief The frog
 * 
 * @param w_fd_coordinate Pipe of the positions, to write
 * @param r_fd_segnali Pipe of the collision signals, to read
 * @param r_fd_trasporto Pipe of the carried frog, to read
 * @param tastiera The pad the keys are read from
 */
void rana(int w_fd_coordinate, int r_fd_segnali, int r_fd_trasporto, WINDOW *tastiera){

    struct posizione pos_rana, ranaTrasportata;                             /* the frog, and where a crocodile has carried it */
    struct segnali segnaliCollisioni;
    
    int tastoPremuto;

    /* pid of the projectile child, or -1 when no projectile is in flight.
       The pid is the state, so no separate status flag is needed. */
    pid_t pid_proiettile = -1;
    pid_t pid_rana = getpid();                                              /* the projectile compares it with its parent */

    initRana(&pos_rana);
    initRana(&ranaTrasportata);
    initSegnaliCollisioni(&segnaliCollisioni);
    
    scriviSuPipe(w_fd_coordinate,&pos_rana,sizeof(pos_rana));

    while(1) {
        if(!leggiDaPipe(r_fd_segnali,&segnaliCollisioni,sizeof(segnaliCollisioni)))
            exit(0);                                                        /* the pipe is closed: the round is over */

        if(segnaliCollisioni.idCoccodrilloTrasportoRana>0){                 /* a crocodile carries the frog */
            if(leggiDaPipe(r_fd_trasporto,&ranaTrasportata,sizeof(ranaTrasportata)))
                pos_rana.x=ranaTrasportata.x;
        } 
        
        /* wgetch never refreshes a pad, so reading keys draws nothing on the screen. */
        wtimeout(tastiera, 1);
        tastoPremuto = wgetch(tastiera);
        muoviRana(&pos_rana, tastoPremuto);
        scriviSuPipe(w_fd_coordinate,&pos_rana,sizeof(pos_rana));

        /* Reap the projectile child once it has exited, then the frog can fire
           again. waitpid returns 0 while the child is still running, the pid
           when it is reaped, and -1 on error: both non-zero cases mean there is
           no child left to wait for. */
        if(pid_proiettile > 0 && waitpid(pid_proiettile, NULL, WNOHANG) != 0)
            pid_proiettile = -1;

        if(tastoPremuto==SPAZIO && pid_proiettile < 0){                     /* one projectile at a time */
            pid_proiettile=fork();
            /* the projectile */
            if(pid_proiettile == 0){
                legaAlGenitore(pid_rana);
                proiettile(w_fd_coordinate, r_fd_segnali, pos_rana, 0);     /* the frog fires at once */
            }

            else if(pid_proiettile < 0 ){
                perror("Errore nell'esecuzione della fork.");
                exit(1);
            }
        }
    }
}



/**
 * @brief A plant. There are 3 of them
 * 
 * @param w_fd_coordinate Pipe of the positions, to write
 * @param r_fd_segnali Pipe of the collision signals, to read
 * @param idPianta From ID_PIANTA_1 to ID_PIANTA_3
 */
void pianta(int w_fd_coordinate, int r_fd_segnali, int idPianta){

    srand(getpid());                                                        /* a different seed in each process */
    struct posizione pos_pianta;
    struct segnali segnaliCollisioni;
    /* pid of the projectile child, or -1 when no projectile is in flight.
       The pid is the state, so no separate status flag is needed. */
    pid_t pid_proiettile = -1;
    pid_t pid_pianta = getpid();                                            /* the projectile compares it with its parent */
    int intervalloProiettile=(rand()%MAX_INTERVALLO_P)+MIN_INTERVALLO_P;    /* wait before each shot, in milliseconds */
    

    initPianta(&pos_pianta, idPianta);
    initSegnaliCollisioni(&segnaliCollisioni);
    
    scriviSuPipe(w_fd_coordinate,&pos_pianta,sizeof(pos_pianta));
    
    while(1){
        if(!leggiDaPipe(r_fd_segnali,&segnaliCollisioni,sizeof(segnaliCollisioni)))
            exit(0);                                                        /* the pipe is closed: the round is over */
        
        if(segnaliCollisioni.idPiantaUccisa==idPianta){                     /* the frog has killed this plant */
            pos_pianta.x=HIDE;
            scriviSuPipe(w_fd_coordinate,&pos_pianta,sizeof(pos_pianta));
            initPianta(&pos_pianta, idPianta);                              /* the next plant, at another point */
            napms((rand()%MAX_INTERVALLO_PIANTA)+MIN_INTERVALLO_PIANTA);    /* random wait before it shows up */
        }

        /* Reap the projectile child once it has exited, then the plant can fire
           again. See the same block in rana() for why the test is != 0. */
        if(pid_proiettile > 0 && waitpid(pid_proiettile, NULL, WNOHANG) != 0)
            pid_proiettile = -1;

        if(pid_proiettile < 0){                                             /* one projectile at a time */
            pid_proiettile=fork();
            /* the projectile */
            if(pid_proiettile == 0){
                legaAlGenitore(pid_pianta);
                proiettile(w_fd_coordinate, r_fd_segnali, pos_pianta, intervalloProiettile);
            }

            else if(pid_proiettile < 0 ){
                perror("Errore nell'esecuzione della fork.");
                exit(1);
            }
        }
        scriviSuPipe(w_fd_coordinate,&pos_pianta,sizeof(pos_pianta));

        napms(PRINT_TIME_PIANTA);
    } 
}



/**
 * @brief A projectile, created by the frog or by a plant. It ends when it leaves the map or hits something
 * 
 * @param w_fd_coordinate Pipe of the positions, to write
 * @param r_fd_segnali Pipe of the collision signals, to read
 * @param pos_oggettoPartenza The entity that fires
 * @param intervalloProiettile Wait before the shot, in milliseconds
 */
void proiettile(int w_fd_coordinate, int r_fd_segnali, struct posizione pos_oggettoPartenza, int intervalloProiettile){

    srand(getpid());                                                        /* a different seed in each process */
    struct posizione pos_proiettile;
    struct segnali segnaliCollisioni;
  
    initProiettile(&pos_proiettile, pos_oggettoPartenza);
    initSegnaliCollisioni(&segnaliCollisioni);

    napms(intervalloProiettile);
    
    while(1) {
        if(!leggiDaPipe(r_fd_segnali,&segnaliCollisioni,sizeof(segnaliCollisioni)))
            exit(0);                                                        /* the pipe is closed: the round is over */

        /* out of the map, or it has hit something */
        if((pos_proiettile.y==HIDE) || (segnaliCollisioni.disattivaProiettileRana && pos_proiettile.idOggetto==ID_PROIETTILE_RANA) || (segnaliCollisioni.idProiettilePiantaColliso == pos_proiettile.idOggetto)){
            pos_proiettile.y=HIDE;
            scriviSuPipe(w_fd_coordinate,&pos_proiettile,sizeof(pos_proiettile));
            exit(0);
        }
        else if(pos_proiettile.idOggetto == ID_PROIETTILE_RANA)             /* the frog's goes up */
	        muoviSopra(&pos_proiettile);                                    
        else 
            muoviSotto(&pos_proiettile);                                    /* a plant's goes down */
        
        scriviSuPipe(w_fd_coordinate,&pos_proiettile,sizeof(pos_proiettile));
        napms(TIMEOUT_PROIETTILE);
    }
}



/**
 * @brief The timer of the round
 * 
 * @param w_fd_timerManche Pipe of the time left, to write
 */
void timerManche(int w_fd_timerManche){

    int tempoResiduo=ISTANTE*TEMPO_MANCHE;                                  /* milliseconds */

    while (tempoResiduo>0)
    {
        scriviSuPipe(w_fd_timerManche,&tempoResiduo,sizeof(int));
        napms(ISTANTE);
        tempoResiduo-=ISTANTE;
    }
    scriviSuPipe(w_fd_timerManche,&tempoResiduo,sizeof(int));               /* 0: the time is over */
    exit(0);
}



/**
 * @brief The control process: keeps the positions, finds the collisions, draws, and ends the round
 * 
 * @param w_fd_segnali Pipe of the collision signals, to write
 * @param r_fd_coordinate Pipe of the positions, to read
 * @param r_fd_timerManche Pipe of the time left, to read
 * @param playerInfo State of the player
 * @param infoWin The info bar
 * @param gameBox The game area
 */
void mancheControl(int w_fd_segnali, int r_fd_coordinate, int r_fd_timerManche, struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox){

    struct posizione posizioni_entita[NUMERO_ENTITA];
    struct segnali segnaliCollisioni;

    initPosizioniEntita(posizioni_entita);
    initSegnaliCollisioni(&segnaliCollisioni);

    struct posizione received;                                              /* the last position read from the pipe */
    int time_received;                                                      /* the last time read from the pipe */
    int outcome=ROUND_RUNNING;                                              /* how the round ended */

    while(outcome==ROUND_RUNNING){
            
        if(leggiDaPipe(r_fd_coordinate,&received,sizeof(received)))
            aggiornaPosizioni(received, posizioni_entita);

        if(leggiDaPipe(r_fd_timerManche,&time_received,sizeof(time_received)))
            playerInfo->tempoResiduo=time_received;

        gestoreCollisioni(posizioni_entita, &segnaliCollisioni, playerInfo);
           
        aggiornaGrafica(infoWin, gameBox, posizioni_entita, *playerInfo, NULL);

        outcome=controlloFineManche(*playerInfo, segnaliCollisioni);
        
        scriviSuPipe(w_fd_segnali,&segnaliCollisioni,sizeof(segnaliCollisioni));
    }
    
    salvaDatiFineManche(playerInfo, outcome);                               /* the parent reads them when this process has ended */
    
    exit(0);
}