#include "game.h"

/**
 * @brief Draws the game area or one of the screens
 * 
 * @param window The window to draw in
 * @param background Name of the background
 * @param closed_dens 1 for each den to close, NULL for a screen
 */
void draw_background(WINDOW* window, char *background, int closed_dens[5]){        
  
  int index=0, y=0, x=0;

  /* clear the window */
  for (y= 1; y <= Y_PLAYGROUND; y++)            
    for (x = 1; x <= X_PLAYGROUND; x++)
      mvwprintw(window,y, x, " ");            

  /* game area */
  if(strcmp(background, "playGround")==0){        
    for (y=1; y <= Y_PLAYGROUND; y++){
      for (x = 0; x <= X_PLAYGROUND; x++){
        mvwprintw(window,y, x, " ");

        if(y==1){
          wattron(window, COLOR_PAIR(7));
          if((x>=10 && x<22) || (x>=35 && x<47) || (x>=60 && x<72) || (x>=85 && x<97) || (x>=110 && x< 122))
            mvwprintw(window,y, x, "_");
          else 
            mvwprintw(window,y, x, " ");
          wattroff(window, COLOR_PAIR(7));
        }
        else if(y>1 && y<5){
          wattron(window, COLOR_PAIR(7));
          mvwprintw(window,y, x, " ");

          if((x==10 || x==21 || x==35 || x==46 || x==60 || x==71 || x==85 || x==96 || x==110 || x==121))
            mvwprintw(window,y, x, "|");
          else if((x>10 && x<21) || (x>35 && x<46) || (x>60 && x<71) || (x>85 && x<96) || (x>110 && x<121)){
            wattron(window, COLOR_PAIR(1) | A_REVERSE);
            mvwprintw(window,y, x, " ");
            wattroff(window, COLOR_PAIR(1) | A_REVERSE);
          }
          wattroff(window, COLOR_PAIR(7));
        }
        else if(y==4 && ((x<10) || (x>=22 && x<35) || (x>=47 && x<60) || (x>=72 && x<85) || (x>=97 && x<110) || (x>=122 && x<=130))){
          wattron(window, COLOR_PAIR(7));
          mvwprintw(window,y, x, "_");
          wattroff(window, COLOR_PAIR(7));
        }
        else if(y>4 && y<10){
          wattron(window, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(window,y, x, " ");
          wattroff(window, COLOR_PAIR(1) | A_REVERSE);
        }
        else if(y==10){
          wattron(window, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(window,y, x, "_");
          wattroff(window, COLOR_PAIR(1) | A_REVERSE);
        }
        else if(y==34){
          wattron(window, COLOR_PAIR(0));
          mvwprintw(window,y, x, "_");
          wattroff(window, COLOR_PAIR(0));
        }
        else if(y<35 && y>10){
          wattron(window, COLOR_PAIR(4));
        }
        else if(y>=35 && y <= Y_PLAYGROUND){
          wattron(window, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(window,y, x, " ");
          wattroff(window, COLOR_PAIR(1) | A_REVERSE);
        }
      }
      mvwprintw(window,y, X_PLAYGROUND, "\n");
    }

    /* close the dens already reached */
    for (x = 11, y=DEN_Y, index=0; index<5; x+=25, index++){
        if(closed_dens[index]==1){
            char *row="XXXXXXXXXX";

            mvwprintw(window, y, x,  "%s", row);
            mvwprintw(window, y+1, x,  "%s", row);
            mvwprintw(window, y+2, x,  "%s", row);
        }
    } 
  }
  /* welcome screen */
  else if(strcmp(background, "benvenuto")==0){
    y=10; x=38;

    do{
      mvwprintw(window,y, x, "%s", welcome_screen[index]);       
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                           
    } while (y<=Y_PLAYGROUND); 

    mvwprintw(window, 25, 49, "PRESS <SPACE> TO START A NEW GAME");  
    mvwprintw(window, 27, 57, "PRESS <Q> TO QUIT");

    box(window, 0, 0);
    wrefresh(window);

  }
  /* victory screen */
  else if(strcmp(background, "vittoria")==0){
    y=10; x=44;
    do{
      mvwprintw(window,y, x,  "%s", victory_screen[index]);   
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");     
      y++;   
      index++;                                         
    } while (y<=Y_PLAYGROUND);
    mvwprintw(window,25, 52, "WELL DONE! ALL DENS REACHED");
    box(window, 0, 0);
    wrefresh(window);

  }
  /* defeat screen */
  else if(strcmp(background, "sconfitta")==0){
    y=10; x=38;
    do{
      mvwprintw(window,y, x,  "%s", defeat_screen[index]);    
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");     
      y++; 
      index++;                                          
    } while (y<=Y_PLAYGROUND); 
    mvwprintw(window,25, 49, "LIFE POINTS FINISHED! TRY AGAIN");
    box(window, 0, 0);
    wrefresh(window);
  }  
  /* the frog is dead */
  else if(strcmp(background, "ranaMorta")==0){
    y=10; x=37;
    do{
      mvwprintw(window,y, x,  "%s", frog_dead_screen[index]);    
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                         
    } while (y<=Y_PLAYGROUND); 
    box(window, 0, 0);
    wrefresh(window);
  } 
  /* the time is over */
  else if(strcmp(background, "tempoScaduto")==0){
    y=10; x=35;
    do{
      mvwprintw(window,y, x,  "%s", time_over_screen[index]);    
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");     
      y++; 
      index++;                                           
    } while (y<=Y_PLAYGROUND); 
    box(window, 0, 0);
    wrefresh(window);
  } 
  /* a den has been reached */
  else if(strcmp(background, "tanaChiusa")==0){
    y=10; x=43;
    do{
      mvwprintw(window,y, x,  "%s", den_reached_screen[index]); 
      mvwprintw(window,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                          
    } while (y<=Y_PLAYGROUND); 
    box(window, 0, 0);
    wrefresh(window);
  }
}



/**
 * @brief Draws the info bar
 * 
 * @param window The window to draw in
 * @param player_info State of the player
 * @param notice Extra line of the bar, NULL for none
 */
void draw_info(WINDOW* window, struct game_info player_info, const struct notice *notice){

  /* clear the window */
  for (int y = 1; y <= 3; y++)                                
    for (int x = 1; x <= X_PLAYGROUND; x++) 
      mvwprintw(window, y, x, " ");
    
  /* time bar */
  mvwprintw(window, 3, 14, "[");
  int bar_length = (int)((player_info.time_left/ONE_SECOND) * 115 / ROUND_SECONDS);
  int color;
  for (int i = 0; i < bar_length; i++) {
    /* green, yellow from half of the time, red from a quarter */
    if(player_info.time_left/ONE_SECOND > ROUND_SECONDS/2) 
      color=1;
    if((player_info.time_left/ONE_SECOND <=  ROUND_SECONDS/2))
      color=2;
    if(player_info.time_left/ONE_SECOND <= ROUND_SECONDS/4)
      color=3;

    wattron(window, COLOR_PAIR(color));
      wattron(window, A_REVERSE);
        mvwprintw(window, 3, 15 + i, " ");
      wattroff(window, A_REVERSE);
    wattroff(window, COLOR_PAIR(color));
  }
  for (int i = bar_length; i < 115; i++)
    mvwprintw(window, 3, 15 + i, " ");
  mvwprintw(window, 3, 130, "]");

  /* lives left */
  if (player_info.lives != 0) {
    mvwprintw(window, 1, X_PLAYGROUND - ((LIFE_WIDTH + 1) * player_info.lives) - 2, "|");
    for (int index = 0, x = X_PLAYGROUND - ((LIFE_WIDTH + 1) * player_info.lives); index < player_info.lives; index++, x += LIFE_WIDTH + 1) {
        wattron(window,COLOR_PAIR(3));
          mvwprintw(window, 1, x,  "%s", life_sprite);
        wattroff(window,COLOR_PAIR(3));
    }
  }

  /* dens left after this one */
  if(player_info.dens_left-1!=1)
    mvwprintw(window, 1, 1, "[%d TANE RIMASTE]", player_info.dens_left - 1);
  else
    mvwprintw(window, 1, 1, "[%d TANA RIMASTA]", player_info.dens_left - 1);

  mvwprintw(window, 1, X_PLAYGROUND / 2 - 5, "[SCORE: %d]", player_info.score);

  mvwprintw(window, 3, 1, "[TIME: %ds]", player_info.time_left/ONE_SECOND);

  if(notice != NULL){
    wattron(window, COLOR_PAIR(notice->color));
      mvwprintw(window, 1, 23, "%s", notice->text);
    wattroff(window, COLOR_PAIR(notice->color));
  }
}



/**
 * @brief Draws the sprite of an entity
 * 
 * @param window The window to draw in
 * @param entity The entity
 */
void draw_sprite(WINDOW* window, struct entity entity){

  int y = entity.y, x = entity.x, color; 

  switch (entity.id) {

    case ID_FROG:
      if(y>=35 || y<=10)
        color=1;
      else 
        color=4;
      wattron(window,COLOR_PAIR(color));
      if(color==1)
        wattron(window, A_REVERSE);
            
      mvwprintw(window, y, x,   "\\o o/");
      mvwprintw(window, y+1, x, "(###)");
      mvwprintw(window, y+2, x, "^   ^");

      if(color==1)
        wattroff(window, A_REVERSE);
      wattroff(window,COLOR_PAIR(color));
      break;

    case ID_GOOD_RIGHT:
      wattron(window,COLOR_PAIR(4));
      mvwprintw(window, y, x,   " \\     \\       ");
      mvwprintw(window, y+1, x, "-(OOOOOO)=(0)::");
      mvwprintw(window, y+2, x, " /     /       ");
      wattroff(window,COLOR_PAIR(4));
      break;

    case ID_GOOD_LEFT:
      wattron(window,COLOR_PAIR(4));
      mvwprintw(window, y, x,   "       /     / ");
      mvwprintw(window, y+1, x, "::(0)=(OOOOOO)-");
      mvwprintw(window, y+2, x, "       \\     \\ ");
      wattroff(window,COLOR_PAIR(4));
      break;

    case ID_ENEMY_RIGHT:
      wattron(window,COLOR_PAIR(5));
      mvwprintw(window, y, x,   " \\     \\       ");
      mvwprintw(window, y+1, x, "-{XXXXXX}=[+]::");
      mvwprintw(window, y+2, x, " /     /       ");
      wattroff(window,COLOR_PAIR(5));
      break;

    case ID_ENEMY_LEFT:
      wattron(window,COLOR_PAIR(5));
      mvwprintw(window, y, x,   "       /     / ");
      mvwprintw(window, y+1, x, "::[+]={XXXXXX}-");
      mvwprintw(window, y+2, x, "       \\     \\");
      wattroff(window,COLOR_PAIR(5));
      break;

    case ID_FROG_PROJECTILE:
    case ID_PLANT_PROJECTILE_1:
    case ID_PLANT_PROJECTILE_2:
    case ID_PLANT_PROJECTILE_3:
      if(y>=35 || y<=10)
        color=1;
      else 
        color=4;
      wattron(window,COLOR_PAIR(color));
      if(color==1)
        wattron(window, A_REVERSE);
      mvwprintw(window, y, x, "o");
      if(color==1)
        wattroff(window, A_REVERSE);
      wattroff(window,COLOR_PAIR(color));
      break;

    case ID_PLANT_1:
    case ID_PLANT_2:
    case ID_PLANT_3:
      wattron(window,COLOR_PAIR(1));
      wattron(window,A_REVERSE);
      mvwprintw(window, y, x, "  $  ");
      wattroff(window,COLOR_PAIR(1));
      wattroff(window,A_REVERSE);
      break;

    /* a diving crocodile blinks between its sprite and this blank */
    case ID_BLANK:
      wattron(window, COLOR_PAIR(4));
      mvwprintw(window, y, x, "               ");
      mvwprintw(window, y+1, x, "               ");
      mvwprintw(window, y+2, x, "               ");
      wattroff(window, COLOR_PAIR(4));
      break;

    default:
      break;
  }
}



/**
 * @brief Restores the size of the windows when the terminal is large enough again
 * 
 * @param info_win The info bar
 * @param game_box The game area
 */
void restore_windows(WINDOW* info_win, WINDOW* game_box){

  if (LINES < MAXY || COLS < MAXX)
    return;
  if (getmaxy(info_win) == MAXY && getmaxx(info_win) == MAXX && getmaxy(game_box) == MAXY-4 && getmaxx(game_box) == MAXX)
    return;

  /* ncurses does not regrow game_box after a shrink; clear() wipes what a larger window left behind. */
  if (wresize(info_win, MAXY, MAXX) == OK && wresize(game_box, MAXY-4, MAXX) == OK) {
    clear();
    refresh();
  }
}



/**
 * @brief Draws the info bar, the game area and the entities
 * 
 * @param info_win The info bar
 * @param game_box The game area
 * @param entities The entities
 * @param player_info State of the player
 * @param notice Extra line of the info bar, NULL for none
 */
void draw_frame(WINDOW* info_win, WINDOW* game_box, struct entity entities[ENTITY_COUNT], struct game_info player_info, const struct notice *notice){
  restore_windows(info_win, game_box);
  
  draw_info(info_win, player_info, notice);
  box(info_win, 0, 0);
  wrefresh(info_win);
  draw_background(game_box, "playGround", player_info.closed_dens);
  
  for (int index = ENTITY_COUNT-1; index >= 0; index--)      
    draw_sprite(game_box, entities[index]);                   /* the frog is the last, so it is on top */

  box(game_box, 0, 0);
  wrefresh(game_box);
}
  


/**
 * @brief Shows why the round has ended
 * 
 * @param info_win The info bar
 * @param game_box The game area
 * @param player_info State of the player
 */
void draw_round_end(WINDOW* info_win, WINDOW* game_box, struct game_info player_info){
  
  clear();
  refresh();
  restore_windows(info_win, game_box);

  draw_info(info_win, player_info, NULL);
  if(player_info.round_end.frog_dead)
    draw_background(game_box, "ranaMorta", NULL);
  
  else if(player_info.round_end.time_over)
    draw_background(game_box, "tempoScaduto", NULL);
  
  else if(player_info.round_end.den_reached)
    draw_background(game_box, "tanaChiusa", NULL);
  
  napms(ROUND_END_DELAY);
}


/**
 * @brief Shows the victory or the defeat screen, with the score
 * 
 * @param window The window to draw in
 * @param player_info State of the player
 */
void draw_game_end(WINDOW* window, struct game_info player_info){

  clear();
  refresh();

  if(player_info.lives==0)
    draw_background(window, "sconfitta", NULL);
  else
    draw_background(window, "vittoria", NULL);

  mvwprintw(window,27, 56, "TOTAL SCORE: %d", player_info.score);
  wrefresh(window);
  napms(GAME_END_DELAY);
}
    


/**
 * @brief Defines the colors of the game
 */
void init_colors(){
  start_color();

  init_color(COLOR_BLACK, 0, 0, 0);
  init_color(CUSTOM_BROWN, 300, 150, 60);           /* red, green and blue, from 0 to 1000 */

  init_pair(1, COLOR_GREEN, COLOR_BLACK);
  init_pair(2, COLOR_YELLOW, COLOR_BLACK);
  init_pair(3, COLOR_RED, COLOR_BLACK);
  init_pair(4, COLOR_BLACK, COLOR_BLUE);
  init_pair(5, COLOR_RED, COLOR_BLUE);
  init_pair(6, COLOR_GREEN, COLOR_BLUE);
  init_pair(7, COLOR_BLACK, CUSTOM_BROWN);
}


/* ----- Sprites ----- */

/* LIFE_WIDTH is the on-screen width of the sprite. The array needs one
   extra byte for the string terminator: without it "%s" reads past the end. */
char life_sprite[LIFE_WIDTH + 1]= "<3";                                                 

char welcome_screen[Y_PLAYGROUND][X_PLAYGROUND]={    " _____   ____     ___     ____    ____   _____   ____",
                                                "|  ___| |  _ \\   / _ \\   / ___|  / ___| | ____| |  _ \\",
                                                "| |_    | |_) | | | | | | |  _  | |  _  |  _|   | |_) |",
                                                "|  _|   |  _ <  | |_| | | |_| | | |_| | | |___  |  _ <",
                                                "|_|     |_| \\_\\  \\___/   \\____|  \\____| |_____| |_| \\_\\",
                                                " ",
                                                "                        _   _",
                                                "                       (.)_(.)",                                               
                                                "                    _ (   _   ) _",
                                                "                   / \\/`-----'\\/ \\",
                                                "                 __\\ ( (     ) ) /__",
                                                "                 )   /\\ \\._./ /\\   (",
                                                "                  )_/ /|\\   /|\\ \\_(",
                                            };

char victory_screen[Y_PLAYGROUND][X_PLAYGROUND]={ 
                                                "__   _____  _   _  __        _____ _   _ _",
                                                "\\ \\ / / _ \\| | | | \\ \\      / /_ _| \\ | | |",
                                                " \\ V / | | | | | |  \\ \\ /\\ / / | ||  \\| | |",
                                                "  | || |_| | |_| |   \\ V  V /  | || |\\  |_|",
                                                "  |_| \\___/ \\___/     \\_/\\_/  |___|_| \\_(_)",
                                                " ",
                                                "                  _   _",
                                                "                 (.)_(.)",                                                
                                                "              _ (   _   ) _",
                                                "             / \\/`-----'\\/ \\",
                                                "           __\\ ( (     ) ) /__",
                                                "           )   /\\ \\._./ /\\   (",
                                                "            )_/ /|\\   /|\\ \\_(",
                                            };
       
char defeat_screen[Y_PLAYGROUND][X_PLAYGROUND]= {
                                                "  ____    _    __  __ _____    _____     _______ ____  ",
                                                " / ___|  / \\  |  \\/  | ____|  / _ \\ \\   / / ____|  _ \\ ",
                                                "| |  _  / _ \\ | |\\/| |  _|   | | | \\ \\ / /|  _| | |_) |",
                                                "| |_| |/ ___ \\| |  | | |___  | |_| |\\ V / | |___|  _ < ",
                                                " \\____/_/   \\_\\_|  |_|_____|  \\___/  \\_/  |_____|_| \\_\\",
                                                " ",
                                                "                        _   _",
                                                "                       (-)_(-)",                                                
                                                "                    _ ( .---. ) _",
                                                "                   / \\/`-----'\\/ \\",
                                                "                 __\\ ( (     ) ) /__",
                                                "                 )   /\\ \\._./ /\\   (",
                                                "                  )_/ /|\\   /|\\ \\_(",
                                            };

char time_over_screen[Y_PLAYGROUND][X_PLAYGROUND]={
                                                " _   _                                  _              _ _ ",
                                                "| |_(_)_ __ ___   ___    _____  ___ __ (_)_ __ ___  __| | |",
                                                "| __| | '_ ` _ \\ / _ \\  / _ \\ \\/ / '_ \\| | '__/ _ \\/ _` | |",
                                                "| |_| | | | | | |  __/ |  __/>  <| |_) | | | |  __/ (_| |_|",
                                                " \\__|_|_| |_| |_|\\___|  \\___/_/\\_\\ .__/|_|_|  \\___|\\__,_(_)",
                                                "                                 |_|                       ",
                                              };
                                            
char frog_dead_screen[Y_PLAYGROUND][X_PLAYGROUND]={   
                                                "         _     _ _  __                    _       _   ",
                                                "        / |   | (_)/ _| ___   _ __   ___ (_)_ __ | |_ ",
                                                " _____  | |   | | | |_ / _ \\ | '_ \\ / _ \\| | '_ \\| __|",
                                                "|_____| | |   | | |  _|  __/ | |_) | (_) | | | | | |_ ",
                                                "        |_|   |_|_|_|  \\___| |  __/ \\___/|_|_| |_|\\__|",
                                                "                             |_|                     "
                                            };

char den_reached_screen[Y_PLAYGROUND][X_PLAYGROUND]={   
                                                "              _ _       _                  _ ",
                                                "__      _____| | |   __| | ___  _ __   ___| |",
                                                "\\ \\ /\\ / / _ \\ | |  / _` |/ _ \\| '_ \\ / _ \\ |",
                                                " \\ V  V /  __/ | | | (_| | (_) | | | |  __/_|",
                                                "  \\_/\\_/ \\___|_|_|  \\__,_|\\___/|_| |_|\\___(_)",
                                              };