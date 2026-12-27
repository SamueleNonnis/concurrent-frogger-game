#include "game.h"

int main(){

    /* ERR is the ncurses "no key read" value. The loop below tests this
       variable before getch() ever assigns it, so it must start at something
       that is not QUIT, or the game can exit before drawing anything. */
    int tastoPremuto = ERR;
    struct gameInfo playerInfo;
    
    installaGestoreSegnali();                                       /* before initscr, which takes the terminal */
    initscr();
    gameColors();
    noecho();
    curs_set(0);
    refresh();

    WINDOW *infoWin=newwin(MAXY, MAXX, 0, 0);                       /* info bar */
    WINDOW *gameBox=subwin(infoWin, MAXY-4, MAXX, 4, 0);            /* game area */
    if (infoWin == NULL || gameBox == NULL) {
        endwin();
        perror("ERRORE CREAZIONE FINESTRE");
        exit(1);
    }

    while (tastoPremuto != QUIT)
    {
        initPlayerInfo(&playerInfo);
        
        ripristinaFinestre(infoWin, gameBox);
        stampaSfondo(gameBox, "benvenuto", NULL);
        
        /* Drop keys pressed during the end of game screen. Cannot fail after initscr. */
        (void)flushinp();
        tastoPremuto = getch();

        if(tastoPremuto == SPAZIO){

            while (!checkFinePartita(playerInfo)){

                initSegnaliManche(&playerInfo.segnaliManche);
                
                /* Drop keys pressed while no frog was reading. Cannot fail after initscr. */
                (void)flushinp();
                run_round(&playerInfo, infoWin, gameBox);           /* each version has its own, with processes or with threads */

                calcolaViteETane(&playerInfo);

                graficaFineManche(infoWin, gameBox, playerInfo);
            }   

            /* no lives or no dens left: show the score, then the welcome screen again */
            graficaFinePartita(gameBox, playerInfo);
        }                              
    }
    endwin();
    exit(0);
}
