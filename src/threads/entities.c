#include "threads.h"

/**
 * @brief THREAD COCCODRILLO. 
 *        I THREAD COCCODRILLI SONO 8, IDENTIFICATI IN BASE AL NUMERO DEL LORO FLUSSO
 * 
 * @param arg struct crocodile_args: the lane and the direction of the even lanes
 */
void* coccodrillo(void* arg) {

    const struct crocodile_args *args = arg;
    int flusso = args->lane;                                                //ID DEL FLUSSO PASSATO PER ARGOMENTO
    
    srand((unsigned int)(uintptr_t)&arg);                                   //COME SEED SI E' SCELTO DI UTILIZZARE L'INDIRIZZO DEL PARAMETRO "ARG"
                                                 
    struct posizione pos_coccodrillo;                                       //CONTIENE TUTTE LE INFORMAZIONI DEL COCCODRILLO
    bool immersione=false;                                                  //SI RIFERISCE ALL'IMMERSIONE DEL COCCODRILLO CATTIVO
    int i=0, timeout;                                                       //i: UTILIZZATA PER CONTEGGIO ITERAZIONI
                                                                            //timeout: TEMPO ATTESO PRIMA DI GENERARE NUOVE COORDINATE

    initTimeoutCoccodrillo(&timeout, flusso);                               //TIMEOUT INIZIALIZZATO IN BASE AL FLUSSO (OPZIONE MODIFICABILE, VEDI DEFINIZIONE)
    initCoccodrillo(&pos_coccodrillo, flusso, args->even_direction);        //DATI DEL COCCODRILLO INIZIALIZZATI IN BASE AL FLUSSO (IDEM COME SOPRA)
        
    int idCoccodrillo=pos_coccodrillo.idOggetto;                            //SALVATAGGIO DELL'ID COCCODRILLO PER EVENTUALE TRASFORMAZIONE DA NEMICO A BUONO
    
    produciCoordinate(pos_coccodrillo);                                     //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO DAI THREAD
                
    while(1) {
        
        while (pause_flag) {
            sleep(1);                                                       //ATTENDE FINO A QUANDO PAUSA VIENE INTERROTTA
        }
                             
        if(published.nemicoColpito==flusso)                                 //SE IL COCCODRILLO NEMICO VIENE COLPITO SI TRASFORMA IN BUONO
            convert_crocodile(&pos_coccodrillo, &idCoccodrillo);

        if(!immersione){
            muoviCoccodrillo(&pos_coccodrillo);                             //MOVIMENTO DEL COCCODRILLO SOLO SE NON SI STA IMMERGENDO

            if(published.idCoccodrilloTrasportoRana==flusso){               //SE LA RANA SI TROVA SUL COCCODRILLO CORRISPONDENTE AL FLUSSO
                bloccaMutex(&mutex_rana);
                
                if(pos_coccodrillo.direzione==VERSO_DESTRA)                 //NECESSARIO SINCRONIZZARE SPOSTAMENTO RANA CON TIMEOUT DEL COCCODRILLO
                    muoviDestra(&pos_rana);
                else
                    muoviSinistra(&pos_rana);
                
                produciCoordinate(pos_rana);                                //SI CARICANO LE COORDINATE (DELLA RANA) SUL BUFFER CONDIVISO COME FAREBBE IL THREAD RANA
                sbloccaMutex(&mutex_rana);
            } 
        }

        immersione = immersioneCoccodrillo(timeout, &i, &pos_coccodrillo, &idCoccodrillo); //FUNZIONE PER ESEGUIRE L'IMMERSIONE DEL COCCODRILLO E TEMPORIZZARE IL MOVIMENTO

        produciCoordinate(pos_coccodrillo);                                 //SI CARICANO LE COORDINATE DEL COCCODRILLO SUL BUFFER CONDIVISO
    }
}



/**
 * @brief LEGGE UN TASTO DAL TERMINALE: UN BYTE, COME wgetch SENZA keypad
 *
 * @return IL BYTE LETTO, ERR SE NON SI PUO' LEGGERE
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
 * @brief THREAD RANA
 * 
 * @param arg PRESENTE PER DEFAULT MA NON VIENE PASSATO NESSUN PARAMETRO
 */
void* rana(void* arg) {

    (void)arg;  /* unused: the signature is the one pthread_create wants */

    int tastoPremuto;                                                       //ID TASTO PREMUTO DALL'UTENTE

    proiettileAttivo[0]=false;                                              //SEGNALA CHE IL PROIETTILE DELLA RANA NON E' ATTIVO

    //NECESSARIO CONDIVIDERE POS_RANA TRA IL THREAD RANA E I THREAD COCCODRILLI
    //PER AGGIORNARE LA POSIZIONE DELLA RANA IN BASE AL MOVIMENTO DEI COCCODRILLI

    initRana(&pos_rana);                                                    //INIZIALIZZA LA STRUTTURA CHE CONTIENE I DATI DELLA RANA        

    produciCoordinate(pos_rana);                                            //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO

    while(1) {   
        
        /* The frog reads the terminal itself: only mancheControl draws with ncurses. */
        tastoPremuto = leggiTasto();                                        //UTENTE PREME UN TASTO

        if (tastoPremuto == PAUSA)                                          //PONE IN PAUSA LA MANCHE
            pausaManche();

        bloccaMutex(&mutex_rana);
        muoviRana(&pos_rana, tastoPremuto);                                 //SI EFFETTUA IL MOVIMENTO DELLA RANA                            
        
        produciCoordinate(pos_rana);                                        //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO
        sbloccaMutex(&mutex_rana);
        
        if(tastoPremuto==SPAZIO && proiettileAttivo[0]==false){             //SE UTENTE SPARA PROIETTILE E PROIETTILE NON E' GIA' STATO SPARATO
            //IL PROIETTILE PRECEDENTE DI QUESTO SLOT E' GIA' USCITO, PERCHE'
            //proiettileAttivo E' false, MA NON E' STATO ATTESO DA NESSUNO: SI
            //ATTENDE QUI, COSI' gestoreThread NE TROVA AL MASSIMO UNO PER SLOT
            if(proiettileCreato[0])
                (void)pthread_join(threadProiettile[0], NULL);              //JOINABLE E MAI ATTESO: NON PUO' FALLIRE

            //POSIZIONE DI PARTENZA E STATO DEL PROIETTILE SCRITTI PRIMA DELLA CREAZIONE
            bloccaMutex(&mutex_rana);
            posizioneSparo[0]=pos_rana;
            sbloccaMutex(&mutex_rana);
            proiettileAttivo[0]=true;

            //IL RITORNO VA CONTROLLATO: SEGNARE LO SLOT DOPO UNA CREAZIONE
            //FALLITA FAREBBE ATTENDERE A gestoreThread UN HANDLE NON VALIDO
            if(pthread_create(&threadProiettile[0], NULL, proiettile, &posizioneSparo[0]) == 0)
                proiettileCreato[0]=true;                                   //SLOT DA ATTENDERE A FINE MANCHE
            else{
                proiettileCreato[0]=false;
                proiettileAttivo[0]=false;
            }
        } 
    }
}



/**
 * @brief THREAD PIANTA. 
 *        I THREAD PIANTA SONO 3, IDENTIFICATI CON UN ID
 * 
 * @param arg PER PASSARE L'ID DELLA PIANTA
 */
void* pianta(void* arg) {
    
    srand((unsigned int)(uintptr_t)&arg);                                   //COME SEED SI E' SCELTO DI UTILIZZARE L'INDIRIZZO DEL PARAMETRO "ARG"

    struct posizione pos_pianta;                                            //CONTIENE TUTTE LE INFORMAZIONI DELLA PIANTA
    int idPianta = (*((int *) arg))+2;                                      //ID DELLA PIANTA PASSATO PER ARGOMENTO
    int intervalloProiettile=(rand()%MAX_INTERVALLO_P)+MIN_INTERVALLO_P;    //INTERVALLO PER GENERARE PROIETTILE PIANTA
    int waited=0;                                                           /* ms since the last projectile ended */
    
    proiettileAttivo[idPianta-10]=false;                                    //SEGNALA CHE IL PROIETTILE DELLA PIANTA NON E' ATTIVO
    
    initPianta(&pos_pianta, idPianta);                                      //INIZIALIZZA LA STRUTTURA DATI IN BASE ALL'ID DELLA PIANTA
    
    produciCoordinate(pos_pianta);                                          //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO

    while(1) {

        while (pause_flag) {
            sleep(1);                                                       //ATTENDE FINO A QUANDO PAUSA VIENE INTERROTTA
        }

        produciCoordinate(pos_pianta);                                  //SI CARICANO LE NUOVE COORDINATE SUL BUFFER CONDIVISO

        /* mancheControl clears the signal when it sees the plant hidden. */
        if(published.idPiantaUccisa==idPianta){
            
            pos_pianta.x=HIDE;                                              //SI NASCONDE LA PIANTA DALLA MAPPA
            
            produciCoordinate(pos_pianta);                                  //SI CARICANO LE NUOVE COORDINATE SUL BUFFER CONDIVISO
            
            initPianta(&pos_pianta, idPianta);                              //GENERATE NUOVE COORDINATE E REINIZIALIZZATA LA STRUTTURA DATI
            
            napms((rand()%MAX_INTERVALLO_PIANTA)+MIN_INTERVALLO_PIANTA);    //SI ATTENTE UN TEMPO CASUALE PRIMA CHE LA RANA RIAPPAIA
        }
        
        /* The plant waits its interval before every shot, counted from the end of the previous one. */
        if(proiettileAttivo[idPianta-10])
            waited=0;
        else if(waited < intervalloProiettile)
            waited+=PRINT_TIME_PIANTA;
        else{
            waited=0;
            //STESSO RAGIONAMENTO DEL THREAD RANA: SI ATTENDE IL PROIETTILE
            //PRECEDENTE DI QUESTO SLOT, GIA' USCITO E MAI ATTESO
            if(proiettileCreato[idPianta-10])
                (void)pthread_join(threadProiettile[idPianta-10], NULL);    //JOINABLE E MAI ATTESO: NON PUO' FALLIRE

            //POSIZIONE DI PARTENZA E STATO DEL PROIETTILE SCRITTI PRIMA DELLA CREAZIONE
            posizioneSparo[idPianta-10]=pos_pianta;
            proiettileAttivo[idPianta-10]=true;

            if(pthread_create(&threadProiettile[idPianta-10], NULL, proiettile, &posizioneSparo[idPianta-10]) == 0)
                proiettileCreato[idPianta-10]=true;                         //SLOT DA ATTENDERE A FINE MANCHE
            else{
                proiettileCreato[idPianta-10]=false;
                proiettileAttivo[idPianta-10]=false;
            }
        }    

        napms(PRINT_TIME_PIANTA);                                           //THREAD IN ATTESA PER TEMPORIZZARE L'ELABORAZIONE
    } 
}



/**
 * @brief THREAD PROIETTILE. 
 *        I THREAD PROIETTILE SONO 4, IDENTIFICATI CON UN ID E VENGONO CREATI DAI THRED RANA E PIANTA.
 *        SI AUTODISTRUGGONO QUANDO IL PROIETTILE RAGGIUNGE IL BORDO DELLA MAPPA
 * 
 * @param arg PER PASSARE L'ID DELL PROIETTILE, E LE COORDINATE DELL'OGGETTO CHE LO SPARA
 */
void* proiettile(void* arg) {

    struct posizione pos_oggettoPartenza = *(struct posizione*)arg;         //STRUTTURA CHE CONTIENE LE COORDINATE E L'ID DELL'OGGETTO CHE SPARA IL PROIETTILE
    struct posizione pos_proiettile;                                        //CONTIENE TUTTE LE INFORMAZIONI DEL PROIETTILE
    int indexProiettile;                                                    //UTILIZZATO PER L'ARRAY CHE SEGNALA LO STATO DEL PROIETTILE

    initProiettile(&pos_proiettile, pos_oggettoPartenza);                   //INIZIALIZZA LA STRUTTURA DATI IN BASE ALL'OGGETTO CHE SPARA IL PROIETTILE

    if(pos_oggettoPartenza.idOggetto==ID_RANA)                              //ID ARRAY PER SEGNALARE STATO PROIETTILE RANA
        indexProiettile=0;
    else if(pos_oggettoPartenza.idOggetto >= ID_PIANTA_1 && pos_oggettoPartenza.idOggetto<= ID_PIANTA_3)
        indexProiettile=pos_oggettoPartenza.idOggetto-10;                   //ID ARRAY PER SEGNALARE STATO PROIETTILI PIANTE
    //ID SCONOSCIUTO: IL THREAD NON HA NIENTE DA FARE, E DEVE USCIRE PRIMA DELLA
    //RIGA QUI SOTTO, CHE ALTRIMENTI INDICIZZEREBBE proiettileAttivo[] CON UN
    //VALORE CHE NESSUNO HA SCRITTO. SAREBBE UNA SCRITTURA FUORI DAI LIMITI SU UN
    //ARRAY GLOBALE DI QUATTRO ELEMENTI
    else
        return NULL;


    while(1) {
        
        while (pause_flag) {
            sleep(1);                                                       //ATTENDE FINO A QUANDO PAUSA VIENE INTERROTTA
        }

        //SE PROIETTILE E' ARRIVATO AL BORDO, HA COLLISO O MANCHE TERMINATA
        if((pos_proiettile.y==HIDE) || (termineManche==true) || (published.disattivaProiettileRana && pos_proiettile.idOggetto==ID_PROIETTILE_RANA) || (published.idProiettilePiantaColliso == pos_proiettile.idOggetto)){
            
            pos_proiettile.y=HIDE;                                          //PROIETTILE NASCOSTO DALLA MAPPA
            produciCoordinate(pos_proiettile);                              //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO
            proiettileAttivo[indexProiettile]=false;                        //VIENE SEGNALATO CHE IL PROIETTILE NON E' PIU' ATTIVO
            pthread_exit(NULL);                                             //IL THREAD VIENE FATTO TERMINARE
        }
        //ALTRIMENTI SI ESEGUE IL MOVIMENTO
        else if(pos_proiettile.idOggetto == ID_PROIETTILE_RANA)
	        muoviSopra(&pos_proiettile);                                    //SE IL PROIETTILE E' DELLA RANA SI MUOVE VERSO L'ALTO
        else 
            muoviSotto(&pos_proiettile);                                    //SE E' DELLA PIANTA SI MUOVE VERSO IL BASSO
        
        produciCoordinate(pos_proiettile);                                  //SI CARICANO LE COORDINATE SUL BUFFER CONDIVISO

        napms(TIMEOUT_PROIETTILE);                                          //THREAD IN ATTESA PER TEMPORIZZARE L'ELABORAZIONE
    }
}



/**
 * @brief THREAD TIMER
 *        UTILIZZATO PER CRONOMETRARE LA MANCHE
 * 
 * @param arg PRESENTE PER DEFAULT MA NON VIENE PASSATO NESSUN PARAMETRO
 */
void* timerManche(void* arg) {

    (void)arg;  /* unused: the signature is the one pthread_create wants */

    while (time_left>0)                                                     //CICLO FINO A QUANDO IL TEMPO E' MAGGIORE DI 0
    {

        while (pause_flag) {
            sleep(1);                                                       //ATTENDE FINO A QUANDO PAUSA VIENE INTERROTTA
        }

        napms(ISTANTE);                                                     //1 SECONDO DI ATTESA
        time_left-=ISTANTE;                                                 //SI SOTTRAE 1 UNITA' AL TEMPO RESIDUO
    }

    /* A thread entry function must return a value on every path. */
    return NULL;
}



/**
 * @brief THREAD MANCHE CONTROL
 * 
 * @param arg struct control_args: the player state and the windows
 */
void* mancheControl(void* arg) {

    const struct control_args *args = arg;
    struct gameInfo *playerInfo = args->playerInfo;
    struct posizione posizioni_entita[NUMERO_ENTITA];                       //STRUTTURA DATI PER MEMORIZZARE LE POSIZIONI DELLE ENTITA
    struct posizione received;                                              /* the last position taken from the buffer */
    struct segnali segnaliCollisioni;                                       /* own copy: the entity threads read published */

    /* The line of the info bar about the pause key: yellow while playing, green while paused. */
    static const struct notice pause_notice = { "[PRESS <P> TO PAUSE   THE GAME]", 2 };
    static const struct notice restart_notice = { "[PRESS <P> TO RESTART THE GAME]", 1 };

    /* The thread that draws with ncurses is the only one that takes SIGWINCH. */
    mascheraSigwinch(SIG_UNBLOCK);

    initPosizioniEntita(posizioni_entita);                                  //INIZIALIZZA LA STRUTTURA DATI PER LE POSIZIONI DELLE ENTITA
    initSegnaliCollisioni(&segnaliCollisioni);                              //INIZIALIZZA LA STRUTTURA DATI UTILIZZATA PER SEGNALARE COLLISIONI

    while(1){

        while (pause_flag) {
            sleep(1);                                                       //ATTENDE FINO A QUANDO PAUSA VIENE INTERROTTA
        }

        consumaCoordinate(&received);                                       //CONSUMA UN OGGETTO DAL BUFFER COORDINATE
        aggiornaPosizioni(received, posizioni_entita);                      //AGGIORNA LA STRUTTURA DATI CHE TIENE TRACCIA DELLE POSIZIONI DELLE ENTITA'

        playerInfo->tempoResiduo=time_left;                                 /* read once per update */

        gestoreCollisioni(posizioni_entita, &segnaliCollisioni, playerInfo);//AGGIORNA LA STRUTTURA DATI CHE TIENE TRACCIA DELLE COLLISIONI TRA ENTITA'

        publish_signals(&segnaliCollisioni);                                /* once per update, before drawing */
         
        aggiornaGrafica(args->infoWin, args->gameBox, posizioni_entita, *playerInfo, pause_flag ? &restart_notice : &pause_notice); //STAMPA A VIDEO INFORMAZIONI DI GIOCO E OGGETTI

        int outcome=controlloFineManche(*playerInfo, segnaliCollisioni);    //CHECK DELLO STATO DELLA MANCHE
        if(outcome!=ROUND_RUNNING){
            set_round_outcome(&playerInfo->segnaliManche, outcome);
            termineManche=true;                                             //SEGNALE DI TERMINAZIONE MANCHE PER I THREAD PROIETTILI
            pthread_exit(NULL);                                             //TERMINAZIONE DEL THREAD
        }
    }
}