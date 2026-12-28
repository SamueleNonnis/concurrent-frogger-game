#include "game.h"

int main(){

    int key = ERR;                  /* no key pressed yet */
    struct game_info player_info;
    
    install_signal_handler();                                       /* before initscr takes the terminal */
    initscr();
    init_colors();
    noecho();
    curs_set(0);
    refresh();
    
    WINDOW *info_win=newwin(MAXY, MAXX, 0, 0);                      /* info bar */
    WINDOW *game_box=subwin(info_win, MAXY-4, MAXX, 4, 0);          /* game area */
    if (info_win == NULL || game_box == NULL) {
        endwin();
        perror("newwin");
        exit(1);
    }
    
    /* key is tested before the first getch */
    while (key != QUIT)
    {
        init_player_info(&player_info);
        
        restore_windows(info_win, game_box);
        draw_background(game_box, "welcome", NULL);
        
        /* drop the keys pressed during the end of game screen - cannot fail */
        (void)flushinp();
        key = getch();

        if(key == SPACE){

            while (!is_game_over(player_info)){

                init_round_end(&player_info.round_end);
                
                /* drop the keys pressed before the round - cannot fail */
                (void)flushinp();
                run_round(&player_info, info_win, game_box);        /* processes or threads depending on the version */

                update_lives_and_dens(&player_info);

                draw_round_end(info_win, game_box, player_info);
            }   

            /* no lives or no dens left - final score then welcome screen */
            draw_game_end(game_box, player_info);
        }                              
    }
    endwin();
    exit(0);
}
