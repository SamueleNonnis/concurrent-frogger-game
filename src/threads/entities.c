#include "threads.h"

/**
 * @brief A crocodile. There are 8 of them, one for each lane
 * 
 * @param arg struct crocodile_args: the lane and the direction of the even lanes
 */
void* coccodrillo(void* arg) {

    const struct crocodile_args *args = arg;
    int flusso = args->lane;
    
    srand((unsigned int)(uintptr_t)&arg);                                   /* the seed is the address of the parameter */
                                                 
    struct posizione pos_coccodrillo;
    bool immersione=false;                                                  /* true while it dives */
    int i=0, timeout;                                                       /* step of the dive, and wait between two moves */

    initTimeoutCoccodrillo(&timeout, flusso);
    initCoccodrillo(&pos_coccodrillo, flusso, args->even_direction);
        
    int idCoccodrillo=pos_coccodrillo.idOggetto;                            /* the id it takes back after a blink */
    
    produciCoordinate(pos_coccodrillo);
                
    while(1) {
        
        while (pause_flag) {
            sleep(1);
        }
                             
        if(published.nemicoColpito==flusso)
            convert_crocodile(&pos_coccodrillo, &idCoccodrillo);

        if(!immersione){
            muoviCoccodrillo(&pos_coccodrillo);                             /* a diving crocodile does not move */

            if(published.idCoccodrilloTrasportoRana==flusso){               /* the frog is on this crocodile */
                bloccaMutex(&mutex_rana);
                
                if(pos_coccodrillo.direzione==VERSO_DESTRA)                 /* the frog moves with it */
                    muoviDestra(&pos_rana);
                else
                    muoviSinistra(&pos_rana);
                
                produciCoordinate(pos_rana);
                sbloccaMutex(&mutex_rana);
            } 
        }

        immersione = immersioneCoccodrillo(timeout, &i, &pos_coccodrillo, &idCoccodrillo);

        produciCoordinate(pos_coccodrillo);
    }
}



/**
 * @brief Reads a key from the terminal: one byte, like wgetch without keypad
 * 
 * @return The byte read, or ERR
 */
static int leggiTasto(void) {

    unsigned char tasto;
    ssize_t letti;

    /* A signal arriving during the read is not an error: read again. */
    do {
        letti = read(STDIN_FILENO, &tasto, 1);
    } while (letti < 0 && errno == EINTR);

    return letti == 1 ? tasto : ERR;
}



/**
 * @brief The frog
 * 
 * @param arg Not used
 */
void* rana(void* arg) {

    (void)arg;  /* unused: the signature is the one pthread_create wants */

    int tastoPremuto;

    proiettileAttivo[0]=false;

    initRana(&pos_rana);

    produciCoordinate(pos_rana);

    while(1) {   
        
        /* The frog reads the terminal itself: only mancheControl draws with ncurses. */
        tastoPremuto = leggiTasto();

        if (tastoPremuto == PAUSA)
            pausaManche();

        bloccaMutex(&mutex_rana);
        muoviRana(&pos_rana, tastoPremuto);
        
        produciCoordinate(pos_rana);
        sbloccaMutex(&mutex_rana);
        
        if(tastoPremuto==SPAZIO && proiettileAttivo[0]==false){             /* one projectile at a time */
            /* the last projectile of the slot has ended, but nobody has joined it */
            if(proiettileCreato[0])
                (void)pthread_join(threadProiettile[0], NULL);              /* never joined before: cannot fail */

            /* written before pthread_create, so the new thread sees them */
            bloccaMutex(&mutex_rana);
            posizioneSparo[0]=pos_rana;
            sbloccaMutex(&mutex_rana);
            proiettileAttivo[0]=true;

            /* a failed creation leaves no thread to join */
            if(pthread_create(&threadProiettile[0], NULL, proiettile, &posizioneSparo[0]) == 0)
                proiettileCreato[0]=true;
            else{
                proiettileCreato[0]=false;
                proiettileAttivo[0]=false;
            }
        } 
    }
}



/**
 * @brief A plant. There are 3 of them
 * 
 * @param arg Index of the thread, 9 to 11: the id of the plant is 2 more
 */
void* pianta(void* arg) {
    
    srand((unsigned int)(uintptr_t)&arg);                                   /* the seed is the address of the parameter */

    struct posizione pos_pianta;
    int idPianta = (*((int *) arg))+2;
    int intervalloProiettile=(rand()%MAX_INTERVALLO_P)+MIN_INTERVALLO_P;    /* wait before each shot, in milliseconds */
    int waited=0;                                                           /* ms since the last projectile ended */
    
    proiettileAttivo[idPianta-10]=false;
    
    initPianta(&pos_pianta, idPianta);
    
    produciCoordinate(pos_pianta);

    while(1) {

        while (pause_flag) {
            sleep(1);
        }

        produciCoordinate(pos_pianta);

        /* mancheControl clears the signal when it sees the plant hidden. */
        if(published.idPiantaUccisa==idPianta){
            
            pos_pianta.x=HIDE;
            
            produciCoordinate(pos_pianta);
            
            initPianta(&pos_pianta, idPianta);                              /* the next plant, at another point */
            
            napms((rand()%MAX_INTERVALLO_PIANTA)+MIN_INTERVALLO_PIANTA);    /* random wait before it shows up */
        }
        
        /* The plant waits its interval before every shot, counted from the end of the previous one. */
        if(proiettileAttivo[idPianta-10])
            waited=0;
        else if(waited < intervalloProiettile)
            waited+=PRINT_TIME_PIANTA;
        else{
            waited=0;
            /* as for the frog: join the last projectile of the slot */
            if(proiettileCreato[idPianta-10])
                (void)pthread_join(threadProiettile[idPianta-10], NULL);    /* never joined before: cannot fail */

            /* written before pthread_create, so the new thread sees them */
            posizioneSparo[idPianta-10]=pos_pianta;
            proiettileAttivo[idPianta-10]=true;

            if(pthread_create(&threadProiettile[idPianta-10], NULL, proiettile, &posizioneSparo[idPianta-10]) == 0)
                proiettileCreato[idPianta-10]=true;
            else{
                proiettileCreato[idPianta-10]=false;
                proiettileAttivo[idPianta-10]=false;
            }
        }    

        napms(PRINT_TIME_PIANTA);
    } 
}



/**
 * @brief A projectile, created by the frog or by a plant. It ends when it leaves the map or hits something
 * 
 * @param arg struct posizione: the entity that fires
 */
void* proiettile(void* arg) {

    struct posizione pos_oggettoPartenza = *(struct posizione*)arg;
    struct posizione pos_proiettile;
    int indexProiettile;                                                    /* slot of the projectile */

    initProiettile(&pos_proiettile, pos_oggettoPartenza);

    if(pos_oggettoPartenza.idOggetto==ID_RANA)
        indexProiettile=0;
    else if(pos_oggettoPartenza.idOggetto >= ID_PIANTA_1 && pos_oggettoPartenza.idOggetto<= ID_PIANTA_3)
        indexProiettile=pos_oggettoPartenza.idOggetto-10;
    /* unknown shooter: no slot to use */
    else
        return NULL;


    while(1) {
        
        while (pause_flag) {
            sleep(1);
        }

        /* out of the map, it has hit something, or the round is over */
        if((pos_proiettile.y==HIDE) || (termineManche==true) || (published.disattivaProiettileRana && pos_proiettile.idOggetto==ID_PROIETTILE_RANA) || (published.idProiettilePiantaColliso == pos_proiettile.idOggetto)){
            
            pos_proiettile.y=HIDE;
            produciCoordinate(pos_proiettile);
            proiettileAttivo[indexProiettile]=false;                        /* the shooter can fire again */
            pthread_exit(NULL);
        }
        else if(pos_proiettile.idOggetto == ID_PROIETTILE_RANA)
	        muoviSopra(&pos_proiettile);                                    /* the frog's goes up */
        else 
            muoviSotto(&pos_proiettile);                                    /* a plant's goes down */
        
        produciCoordinate(pos_proiettile);

        napms(TIMEOUT_PROIETTILE);
    }
}



/**
 * @brief The timer of the round
 * 
 * @param arg Not used
 */
void* timerManche(void* arg) {

    (void)arg;  /* unused: the signature is the one pthread_create wants */

    while (time_left>0)
    {

        while (pause_flag) {
            sleep(1);
        }

        napms(ISTANTE);
        time_left-=ISTANTE;
    }

    /* A thread entry function must return a value on every path. */
    return NULL;
}



/**
 * @brief The control thread: keeps the positions, finds the collisions, draws, and ends the round
 * 
 * @param arg struct control_args: the state of the player and the windows
 */
void* mancheControl(void* arg) {

    const struct control_args *args = arg;
    struct gameInfo *playerInfo = args->playerInfo;
    struct posizione posizioni_entita[NUMERO_ENTITA];
    struct posizione received;                                              /* the last position taken from the buffer */
    struct segnali segnaliCollisioni;                                       /* own copy: the entity threads read published */

    /* The line of the info bar about the pause key: yellow while playing, green while paused. */
    static const struct notice pause_notice = { "[PRESS <P> TO PAUSE   THE GAME]", 2 };
    static const struct notice restart_notice = { "[PRESS <P> TO RESTART THE GAME]", 1 };

    /* The thread that draws with ncurses is the only one that takes SIGWINCH. */
    mascheraSigwinch(SIG_UNBLOCK);

    initPosizioniEntita(posizioni_entita);
    initSegnaliCollisioni(&segnaliCollisioni);

    while(1){

        while (pause_flag) {
            sleep(1);
        }

        consumaCoordinate(&received);
        aggiornaPosizioni(received, posizioni_entita);

        playerInfo->tempoResiduo=time_left;                                 /* read once per update */

        gestoreCollisioni(posizioni_entita, &segnaliCollisioni, playerInfo);

        publish_signals(&segnaliCollisioni);                                /* once per update, before drawing */
         
        aggiornaGrafica(args->infoWin, args->gameBox, posizioni_entita, *playerInfo, pause_flag ? &restart_notice : &pause_notice);

        int outcome=controlloFineManche(*playerInfo, segnaliCollisioni);
        if(outcome!=ROUND_RUNNING){
            set_round_outcome(&playerInfo->segnaliManche, outcome);
            termineManche=true;                                             /* the projectiles stop too */
            pthread_exit(NULL);
        }
    }
}