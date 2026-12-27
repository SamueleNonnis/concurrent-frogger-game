#include "game.h"

/**
 * @brief Draws the game area or one of the screens
 * 
 * @param finestra The window to draw in
 * @param sfondo Name of the background
 * @param schemaTane 1 for each den to close, NULL for a screen
 */
void stampaSfondo(WINDOW* finestra, char *sfondo, int schemaTane[5]){        
  
  int index=0, y=0, x=0;

  /* clear the window */
  for (y= 1; y <= Y_PLAYGROUND; y++)            
    for (x = 1; x <= X_PLAYGROUND; x++)
      mvwprintw(finestra,y, x, " ");            

  /* game area */
  if(strcmp(sfondo, "playGround")==0){        
    for (y=1; y <= Y_PLAYGROUND; y++){
      for (x = 0; x <= X_PLAYGROUND; x++){
        mvwprintw(finestra,y, x, " ");

        if(y==1){
          wattron(finestra, COLOR_PAIR(7));
          if((x>=10 && x<22) || (x>=35 && x<47) || (x>=60 && x<72) || (x>=85 && x<97) || (x>=110 && x< 122))
            mvwprintw(finestra,y, x, "_");
          else 
            mvwprintw(finestra,y, x, " ");
          wattroff(finestra, COLOR_PAIR(7));
        }
        else if(y>1 && y<5){
          wattron(finestra, COLOR_PAIR(7));
          mvwprintw(finestra,y, x, " ");

          if((x==10 || x==21 || x==35 || x==46 || x==60 || x==71 || x==85 || x==96 || x==110 || x==121))
            mvwprintw(finestra,y, x, "|");
          else if((x>10 && x<21) || (x>35 && x<46) || (x>60 && x<71) || (x>85 && x<96) || (x>110 && x<121)){
            wattron(finestra, COLOR_PAIR(1) | A_REVERSE);
            mvwprintw(finestra,y, x, " ");
            wattroff(finestra, COLOR_PAIR(1) | A_REVERSE);
          }
          wattroff(finestra, COLOR_PAIR(7));
        }
        else if(y==4 && ((x<10) || (x>=22 && x<35) || (x>=47 && x<60) || (x>=72 && x<85) || (x>=97 && x<110) || (x>=122 && x<=130))){
          wattron(finestra, COLOR_PAIR(7));
          mvwprintw(finestra,y, x, "_");
          wattroff(finestra, COLOR_PAIR(7));
        }
        else if(y>4 && y<10){
          wattron(finestra, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(finestra,y, x, " ");
          wattroff(finestra, COLOR_PAIR(1) | A_REVERSE);
        }
        else if(y==10){
          wattron(finestra, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(finestra,y, x, "_");
          wattroff(finestra, COLOR_PAIR(1) | A_REVERSE);
        }
        else if(y==34){
          wattron(finestra, COLOR_PAIR(0));
          mvwprintw(finestra,y, x, "_");
          wattroff(finestra, COLOR_PAIR(0));
        }
        else if(y<35 && y>10){
          wattron(finestra, COLOR_PAIR(4));
        }
        else if(y>=35 && y <= Y_PLAYGROUND){
          wattron(finestra, COLOR_PAIR(1) | A_REVERSE);
          mvwprintw(finestra,y, x, " ");
          wattroff(finestra, COLOR_PAIR(1) | A_REVERSE);
        }
      }
      mvwprintw(finestra,y, X_PLAYGROUND, "\n");
    }

    /* close the dens already reached */
    for (x = 11, y=COORDINATA_TANE_Y, index=0; index<5; x+=25, index++){
        if(schemaTane[index]==1){
            char *riga="XXXXXXXXXX";

            mvwprintw(finestra, y, x,  "%s", riga);
            mvwprintw(finestra, y+1, x,  "%s", riga);
            mvwprintw(finestra, y+2, x,  "%s", riga);
        }
    } 
  }
  /* welcome screen */
  else if(strcmp(sfondo, "benvenuto")==0){
    y=10; x=38;

    do{
      mvwprintw(finestra,y, x, "%s", benvenuto[index]);       
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                           
    } while (y<=Y_PLAYGROUND); 

    mvwprintw(finestra, 25, 49, "PRESS <SPACE> TO START A NEW GAME");  
    mvwprintw(finestra, 27, 57, "PRESS <Q> TO QUIT");

    box(finestra, 0, 0);
    wrefresh(finestra);

  }
  /* victory screen */
  else if(strcmp(sfondo, "vittoria")==0){
    y=10; x=44;
    do{
      mvwprintw(finestra,y, x,  "%s", partitaVinta[index]);   
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");     
      y++;   
      index++;                                         
    } while (y<=Y_PLAYGROUND);
    mvwprintw(finestra,25, 52, "WELL DONE! ALL DENS REACHED");
    box(finestra, 0, 0);
    wrefresh(finestra);

  }
  /* defeat screen */
  else if(strcmp(sfondo, "sconfitta")==0){
    y=10; x=38;
    do{
      mvwprintw(finestra,y, x,  "%s", gameOver[index]);    
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");     
      y++; 
      index++;                                          
    } while (y<=Y_PLAYGROUND); 
    mvwprintw(finestra,25, 49, "LIFE POINTS FINISHED! TRY AGAIN");
    box(finestra, 0, 0);
    wrefresh(finestra);
  }  
  /* the frog is dead */
  else if(strcmp(sfondo, "ranaMorta")==0){
    y=10; x=37;
    do{
      mvwprintw(finestra,y, x,  "%s", ranaMorta[index]);    
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                         
    } while (y<=Y_PLAYGROUND); 
    box(finestra, 0, 0);
    wrefresh(finestra);
  } 
  /* the time is over */
  else if(strcmp(sfondo, "tempoScaduto")==0){
    y=10; x=35;
    do{
      mvwprintw(finestra,y, x,  "%s", tempoScaduto[index]);    
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");     
      y++; 
      index++;                                           
    } while (y<=Y_PLAYGROUND); 
    box(finestra, 0, 0);
    wrefresh(finestra);
  } 
  /* a den has been reached */
  else if(strcmp(sfondo, "tanaChiusa")==0){
    y=10; x=43;
    do{
      mvwprintw(finestra,y, x,  "%s", tanaChiusa[index]); 
      mvwprintw(finestra,y, x+X_PLAYGROUND,"\n");    
      y++; 
      index++;                                          
    } while (y<=Y_PLAYGROUND); 
    box(finestra, 0, 0);
    wrefresh(finestra);
  }
}



/**
 * @brief Draws the info bar
 * 
 * @param finestra The window to draw in
 * @param playerInfo State of the player
 * @param notice Extra line of the bar, NULL for none
 */
void stampaInfo(WINDOW* finestra, struct gameInfo playerInfo, const struct notice *notice){

  /* clear the window */
  for (int y = 1; y <= 3; y++)                                
    for (int x = 1; x <= X_PLAYGROUND; x++) 
      mvwprintw(finestra, y, x, " ");
    
  /* time bar */
  mvwprintw(finestra, 3, 14, "[");
  int num_caratteri = (int)((playerInfo.tempoResiduo/ISTANTE) * 115 / TEMPO_MANCHE);
  int colore;
  for (int i = 0; i < num_caratteri; i++) {
    /* green, yellow from half of the time, red from a quarter */
    if(playerInfo.tempoResiduo/ISTANTE > TEMPO_MANCHE/2) 
      colore=1;
    if((playerInfo.tempoResiduo/ISTANTE <=  TEMPO_MANCHE/2))
      colore=2;
    if(playerInfo.tempoResiduo/ISTANTE <= TEMPO_MANCHE/4)
      colore=3;

    wattron(finestra, COLOR_PAIR(colore));
      wattron(finestra, A_REVERSE);
        mvwprintw(finestra, 3, 15 + i, " ");
      wattroff(finestra, A_REVERSE);
    wattroff(finestra, COLOR_PAIR(colore));
  }
  for (int i = num_caratteri; i < 115; i++)
    mvwprintw(finestra, 3, 15 + i, " ");
  mvwprintw(finestra, 3, 130, "]");

  /* lives left */
  if (playerInfo.vite != 0) {
    mvwprintw(finestra, 1, X_PLAYGROUND - ((LUNGHEZZA_VITA + 1) * playerInfo.vite) - 2, "|");
    for (int index = 0, x = X_PLAYGROUND - ((LUNGHEZZA_VITA + 1) * playerInfo.vite); index < playerInfo.vite; index++, x += LUNGHEZZA_VITA + 1) {
        wattron(finestra,COLOR_PAIR(3));
          mvwprintw(finestra, 1, x,  "%s", vita);
        wattroff(finestra,COLOR_PAIR(3));
    }
  }

  /* dens left after this one */
  if(playerInfo.taneRimaste-1!=1)
    mvwprintw(finestra, 1, 1, "[%d TANE RIMASTE]", playerInfo.taneRimaste - 1);
  else
    mvwprintw(finestra, 1, 1, "[%d TANA RIMASTA]", playerInfo.taneRimaste - 1);

  mvwprintw(finestra, 1, X_PLAYGROUND / 2 - 5, "[SCORE: %d]", playerInfo.punteggio);

  mvwprintw(finestra, 3, 1, "[TIME: %ds]", playerInfo.tempoResiduo/ISTANTE);

  if(notice != NULL){
    wattron(finestra, COLOR_PAIR(notice->color));
      mvwprintw(finestra, 1, 23, "%s", notice->text);
    wattroff(finestra, COLOR_PAIR(notice->color));
  }
}



/**
 * @brief Draws the sprite of an entity
 * 
 * @param finestra The window to draw in
 * @param entita The entity
 */
void stampaSprite(WINDOW* finestra, struct posizione entita){

  int y = entita.y, x = entita.x, colore; 

  switch (entita.idOggetto) {

    case ID_RANA:
      if(y>=35 || y<=10)
        colore=1;
      else 
        colore=4;
      wattron(finestra,COLOR_PAIR(colore));
      if(colore==1)
        wattron(finestra, A_REVERSE);
            
      mvwprintw(finestra, y, x,   "\\o o/");
      mvwprintw(finestra, y+1, x, "(###)");
      mvwprintw(finestra, y+2, x, "^   ^");

      if(colore==1)
        wattroff(finestra, A_REVERSE);
      wattroff(finestra,COLOR_PAIR(colore));
      break;

    case ID_BUONO_DX:
      wattron(finestra,COLOR_PAIR(4));
      mvwprintw(finestra, y, x,   " \\     \\       ");
      mvwprintw(finestra, y+1, x, "-(OOOOOO)=(0)::");
      mvwprintw(finestra, y+2, x, " /     /       ");
      wattroff(finestra,COLOR_PAIR(4));
      break;

    case ID_BUONO_SX:
      wattron(finestra,COLOR_PAIR(4));
      mvwprintw(finestra, y, x,   "       /     / ");
      mvwprintw(finestra, y+1, x, "::(0)=(OOOOOO)-");
      mvwprintw(finestra, y+2, x, "       \\     \\ ");
      wattroff(finestra,COLOR_PAIR(4));
      break;

    case ID_NEMICO_DX:
      wattron(finestra,COLOR_PAIR(5));
      mvwprintw(finestra, y, x,   " \\     \\       ");
      mvwprintw(finestra, y+1, x, "-{XXXXXX}=[+]::");
      mvwprintw(finestra, y+2, x, " /     /       ");
      wattroff(finestra,COLOR_PAIR(5));
      break;

    case ID_NEMICO_SX:
      wattron(finestra,COLOR_PAIR(5));
      mvwprintw(finestra, y, x,   "       /     / ");
      mvwprintw(finestra, y+1, x, "::[+]={XXXXXX}-");
      mvwprintw(finestra, y+2, x, "       \\     \\");
      wattroff(finestra,COLOR_PAIR(5));
      break;

    case ID_PROIETTILE_RANA:
    case ID_PROIETTILE_PIANTA_1:
    case ID_PROIETTILE_PIANTA_2:
    case ID_PROIETTILE_PIANTA_3:
      if(y>=35 || y<=10)
        colore=1;
      else 
        colore=4;
      wattron(finestra,COLOR_PAIR(colore));
      if(colore==1)
        wattron(finestra, A_REVERSE);
      mvwprintw(finestra, y, x, "o");
      if(colore==1)
        wattroff(finestra, A_REVERSE);
      wattroff(finestra,COLOR_PAIR(colore));
      break;

    case ID_PIANTA_1:
    case ID_PIANTA_2:
    case ID_PIANTA_3:
      wattron(finestra,COLOR_PAIR(1));
      wattron(finestra,A_REVERSE);
      mvwprintw(finestra, y, x, "  $  ");
      wattroff(finestra,COLOR_PAIR(1));
      wattroff(finestra,A_REVERSE);
      break;

    /* a diving crocodile blinks between its sprite and this blank */
    case ID_SPAZIO_VUOTO:
      wattron(finestra, COLOR_PAIR(4));
      mvwprintw(finestra, y, x, "               ");
      mvwprintw(finestra, y+1, x, "               ");
      mvwprintw(finestra, y+2, x, "               ");
      wattroff(finestra, COLOR_PAIR(4));
      break;

    default:
      break;
  }
}



/**
 * @brief Restores the size of the windows when the terminal is large enough again
 * 
 * @param infoWin The info bar
 * @param gameBox The game area
 */
void ripristinaFinestre(WINDOW* infoWin, WINDOW* gameBox){

  if (LINES < MAXY || COLS < MAXX)
    return;
  if (getmaxy(infoWin) == MAXY && getmaxx(infoWin) == MAXX && getmaxy(gameBox) == MAXY-4 && getmaxx(gameBox) == MAXX)
    return;

  /* ncurses does not regrow gameBox after a shrink; clear() wipes what a larger window left behind. */
  if (wresize(infoWin, MAXY, MAXX) == OK && wresize(gameBox, MAXY-4, MAXX) == OK) {
    clear();
    refresh();
  }
}



/**
 * @brief Draws the info bar, the game area and the entities
 * 
 * @param infoWin The info bar
 * @param gameBox The game area
 * @param posizioni_entita The entities
 * @param playerInfo State of the player
 * @param notice Extra line of the info bar, NULL for none
 */
void aggiornaGrafica(WINDOW* infoWin, WINDOW* gameBox, struct posizione posizioni_entita[NUMERO_ENTITA], struct gameInfo playerInfo, const struct notice *notice){
  ripristinaFinestre(infoWin, gameBox);
  
  stampaInfo(infoWin, playerInfo, notice);
  box(infoWin, 0, 0);
  wrefresh(infoWin);
  stampaSfondo(gameBox, "playGround", playerInfo.schemaTane);
  
  for (int index = NUMERO_ENTITA-1; index >= 0; index--)      
    stampaSprite(gameBox, posizioni_entita[index]);           /* the frog is the last, so it is on top */

  box(gameBox, 0, 0);
  wrefresh(gameBox);
}
  


/**
 * @brief Shows why the round has ended
 * 
 * @param infoWin The info bar
 * @param gameBox The game area
 * @param playerInfo State of the player
 */
void graficaFineManche(WINDOW* infoWin, WINDOW* gameBox, struct gameInfo playerInfo){
  
  clear();
  refresh();
  ripristinaFinestre(infoWin, gameBox);

  stampaInfo(infoWin, playerInfo, NULL);
  if(playerInfo.segnaliManche.ranaMorta)
    stampaSfondo(gameBox, "ranaMorta", NULL);
  
  else if(playerInfo.segnaliManche.tempoScaduto)
    stampaSfondo(gameBox, "tempoScaduto", NULL);
  
  else if(playerInfo.segnaliManche.tanaChiusa)
    stampaSfondo(gameBox, "tanaChiusa", NULL);
  
  napms(INTERVALLO_FINE_MANCHE);
}


/**
 * @brief Shows the victory or the defeat screen, with the score
 * 
 * @param finestra The window to draw in
 * @param playerInfo State of the player
 */
void graficaFinePartita(WINDOW* finestra, struct gameInfo playerInfo){

  clear();
  refresh();

  if(playerInfo.vite==0)
    stampaSfondo(finestra, "sconfitta", NULL);
  else
    stampaSfondo(finestra, "vittoria", NULL);

  mvwprintw(finestra,27, 56, "TOTAL SCORE: %d", playerInfo.punteggio);
  wrefresh(finestra);
  napms(INTERVALLO_FINE_GIOCO);
}
    


/**
 * @brief Defines the colors of the game
 */
void gameColors(){
  start_color();

  init_color(COLOR_BLACK, 0, 0, 0);
  init_color(MARRONE_CUSTOM_COLOR, 300, 150, 60);   /* red, green and blue, from 0 to 1000 */

  init_pair(1, COLOR_GREEN, COLOR_BLACK);
  init_pair(2, COLOR_YELLOW, COLOR_BLACK);
  init_pair(3, COLOR_RED, COLOR_BLACK);
  init_pair(4, COLOR_BLACK, COLOR_BLUE);
  init_pair(5, COLOR_RED, COLOR_BLUE);
  init_pair(6, COLOR_GREEN, COLOR_BLUE);
  init_pair(7, COLOR_BLACK, MARRONE_CUSTOM_COLOR);
}


/* ----- Sprites ----- */

/* LUNGHEZZA_VITA is the on-screen width of the sprite. The array needs one
   extra byte for the string terminator: without it "%s" reads past the end. */
char vita[LUNGHEZZA_VITA + 1]= "<3";                                                 

char benvenuto[Y_PLAYGROUND][X_PLAYGROUND]={    " _____   ____     ___     ____    ____   _____   ____",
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

char partitaVinta[Y_PLAYGROUND][X_PLAYGROUND]={ 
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
       
char gameOver[Y_PLAYGROUND][X_PLAYGROUND]= {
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

char tempoScaduto[Y_PLAYGROUND][X_PLAYGROUND]={
                                                " _   _                                  _              _ _ ",
                                                "| |_(_)_ __ ___   ___    _____  ___ __ (_)_ __ ___  __| | |",
                                                "| __| | '_ ` _ \\ / _ \\  / _ \\ \\/ / '_ \\| | '__/ _ \\/ _` | |",
                                                "| |_| | | | | | |  __/ |  __/>  <| |_) | | | |  __/ (_| |_|",
                                                " \\__|_|_| |_| |_|\\___|  \\___/_/\\_\\ .__/|_|_|  \\___|\\__,_(_)",
                                                "                                 |_|                       ",
                                              };
                                            
char ranaMorta[Y_PLAYGROUND][X_PLAYGROUND]={   
                                                "         _     _ _  __                    _       _   ",
                                                "        / |   | (_)/ _| ___   _ __   ___ (_)_ __ | |_ ",
                                                " _____  | |   | | | |_ / _ \\ | '_ \\ / _ \\| | '_ \\| __|",
                                                "|_____| | |   | | |  _|  __/ | |_) | (_) | | | | | |_ ",
                                                "        |_|   |_|_|_|  \\___| |  __/ \\___/|_|_| |_|\\__|",
                                                "                             |_|                     "
                                            };

char tanaChiusa[Y_PLAYGROUND][X_PLAYGROUND]={   
                                                "              _ _       _                  _ ",
                                                "__      _____| | |   __| | ___  _ __   ___| |",
                                                "\\ \\ /\\ / / _ \\ | |  / _` |/ _ \\| '_ \\ / _ \\ |",
                                                " \\ V  V /  __/ | | | (_| | (_) | | | |  __/_|",
                                                "  \\_/\\_/ \\___|_|_|  \\__,_|\\___/|_| |_|\\___(_)",
                                              };