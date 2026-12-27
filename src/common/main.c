#include "game.h"

int main(){

    /* ERR is the ncurses "no key read" value. The loop below tests this
       variable before getch() ever assigns it, so it must start at something
       that is not QUIT, or the game can exit before drawing anything. */
    int key = ERR;
    struct game_info player_info;
    
    install_signal_handler();                                       /* before initscr, which takes the terminal */
    initscr();
    init_colors();
    noecho();
    curs_set(0);
    refresh();

    WINDOW *info_win=newwin(MAXY, MAXX, 0, 0);                      /* info bar */
    WINDOW *game_box=subwin(info_win, MAXY-4, MAXX, 4, 0);          /* game area */
    if (info_win == NULL || game_box == NULL) {
        endwin();
        perror("ERRORE CREAZIONE FINESTRE");
        exit(1);
    }

    while (key != QUIT)
    {
        init_player_info(&player_info);
        
        restore_windows(info_win, game_box);
        draw_background(game_box, "benvenuto", NULL);
        
        /* Drop keys pressed during the end of game screen. Cannot fail after initscr. */
        (void)flushinp();
        key = getch();

        if(key == SPACE){

            while (!is_game_over(player_info)){

                init_round_end(&player_info.round_end);
                
                /* Drop keys pressed while no frog was reading. Cannot fail after initscr. */
                (void)flushinp();
                run_round(&player_info, info_win, game_box);        /* each version has its own, with processes or with threads */

                update_lives_and_dens(&player_info);

                draw_round_end(info_win, game_box, player_info);
            }   

            /* no lives or no dens left: show the score, then the welcome screen again */
            draw_game_end(game_box, player_info);
        }                              
    }
    endwin();
    exit(0);
}
