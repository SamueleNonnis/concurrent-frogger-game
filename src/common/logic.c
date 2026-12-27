#include "game.h"

/**
 * @brief Puts the frog at the start
 * 
 * @param rana The frog
 */
void initRana(struct posizione *rana){
  memset(rana, 0, sizeof(*rana));  /* every byte is set: the process version writes the structure to a pipe */
  rana->idOggetto=ID_RANA;
  rana->x=START_X_RANA;
  rana->y=START_Y_RANA;
}


/**
 * @brief Puts a projectile where the entity that fires it is
 * 
 * @param proiettile The projectile
 * @param pos_oggettoPartenza The entity that fires
 */
void initProiettile(struct posizione *proiettile, struct posizione pos_oggettoPartenza){
  memset(proiettile, 0, sizeof(*proiettile));  /* every byte is set: the process version writes the structure to a pipe */

  if(pos_oggettoPartenza.idOggetto==ID_RANA)
    proiettile->idOggetto=ID_PROIETTILE_RANA;
  /* the projectile of a plant has the id of the plant + 10 */
  else if(pos_oggettoPartenza.idOggetto>=ID_PIANTA_1 && pos_oggettoPartenza.idOggetto<=ID_PIANTA_3)
    proiettile->idOggetto=pos_oggettoPartenza.idOggetto+10;                                           
  /* unknown shooter: no entity has this id */
  else
    proiettile->idOggetto=INIT_VAL;
  
  /* from the middle column of the shooter */
  proiettile->x=pos_oggettoPartenza.x+2;
  proiettile->y=pos_oggettoPartenza.y;
}


/**
 * @brief Sets the direction, the type and the starting point of a crocodile
 * 
 * @param coccodrillo The crocodile
 * @param flusso Its lane, 1 to 8
 * @param direzioneFlussiPari Direction of the even lanes
 */
void initCoccodrillo(struct posizione *coccodrillo, int flusso, int direzioneFlussiPari){
  memset(coccodrillo, 0, sizeof(*coccodrillo));  /* every byte is set: the process version writes the structure to a pipe */

  /* the odd lanes go the opposite way */
  int direzioneFlussiDispari = (direzioneFlussiPari == VERSO_DESTRA) ? VERSO_SINISTRA : VERSO_DESTRA;

  if (flusso % 2 == 0)
    coccodrillo->direzione = direzioneFlussiPari;
  else 
    coccodrillo->direzione = direzioneFlussiDispari;

  setTipoCoccodrillo(coccodrillo);
  
  /* the row depends on the lane, the starting column on the direction */
  for (int i = PRIMO_FLUSSO, y = Y_PRIMOFLUSSO; i <= OTTAVO_FLUSSO; i++, y-=PASSOY)
  {
    if(i == flusso){
      coccodrillo->y=y;
      if(coccodrillo->direzione==VERSO_DESTRA)
        coccodrillo->x=COCCODRILLO_START_DX;
      else
        coccodrillo->x=COCCODRILLO_START_SX;
    }
  }
}


/**
 * @brief Picks at random the type of a crocodile and, for an enemy, where it dives
 * 
 * @param coccodrillo The crocodile
 */
void setTipoCoccodrillo(struct posizione *coccodrillo){

  coccodrillo->tipo = (rand() % 100 < PROBABILITA_NEMICI) ? NEMICO : BUONO;

  /* the columns a crocodile can dive at */
  int coordinateImmersione[16];
  for (int i = 0, x=31; i < 16; i++, x+=5)
    coordinateImmersione[i]=x;

  if(coccodrillo->tipo==BUONO){
    if(coccodrillo->direzione==VERSO_DESTRA)
      coccodrillo->idOggetto=ID_BUONO_DX;     /* the id holds both the type and the direction */
    else
      coccodrillo->idOggetto=ID_BUONO_SX;
  }
  else{
    if(coccodrillo->direzione==VERSO_DESTRA)
      coccodrillo->idOggetto=ID_NEMICO_DX;
    else
      coccodrillo->idOggetto=ID_NEMICO_SX;
    do{
      coccodrillo->x_immersione = coordinateImmersione[(rand()%16)+0];
    }while(coccodrillo->x_immersione%2==0);   /* odd columns only */
  }
}


/**
 * @brief Turns an enemy crocodile into a good one, after the frog has hit it
 * 
 * @param coccodrillo   The crocodile
 * @param idCoccodrillo The id it takes back after a dive
 */
void convert_crocodile(struct posizione *coccodrillo, int *idCoccodrillo){
  coccodrillo->tipo=BUONO;
  if(coccodrillo->direzione==VERSO_DESTRA)
    coccodrillo->idOggetto=ID_BUONO_DX;
  else
    coccodrillo->idOggetto=ID_BUONO_SX;
  *idCoccodrillo=coccodrillo->idOggetto;
}


/**
 * @brief Picks at random the wait between two moves of a crocodile
 * 
 * @param timeout Where the wait is written, in milliseconds
 * @param flusso The lane, 1 to 8
 */
void initTimeoutCoccodrillo(int *timeout, int flusso){

  switch (flusso)
  {
  case 1:
  case 8:
    *timeout = (rand() % (MAX_VELOCITA_1) + MIN_VELOCITA_1);      /* outer lanes, the slowest */
    break;
  
  case 2:
  case 7:
      *timeout = (rand() % (MAX_VELOCITA_2) + MIN_VELOCITA_2);
    break;

  case 3:
  case 6:
      *timeout = (rand() % (MAX_VELOCITA_3) + MIN_VELOCITA_3);
    break;

  case 4:
  case 5:
      *timeout = (rand() % (MAX_VELOCITA_4) + MIN_VELOCITA_4);      /* inner lanes, the fastest */
    break;
  default:
    break;
  }
}


/**
 * @brief Puts a plant at a random point of the upper lawn
 * 
 * @param pianta The plant
 * @param id From ID_PIANTA_1 to ID_PIANTA_3
 */
void initPianta(struct posizione *pianta, int id){
  memset(pianta, 0, sizeof(*pianta));  /* every byte is set: the process version writes the structure to a pipe */

  /* the columns a plant can be in */
  int coordinatePiante[24];
  for (int i = 0, x=6; i < 24; i++, x+=5)
    coordinatePiante[i]=x;

  pianta->idOggetto=id;
  /* row 6, 7 or 9 */
  pianta->y=(rand()%4)+6;
  if(pianta->y==8)
    pianta->y--;

  /* one third of the lawn for each plant */
  switch (id)
  {
    case ID_PIANTA_1:
        pianta->x=coordinatePiante[(rand()%8)+0];  
      break;

    case ID_PIANTA_2:
        pianta->x=coordinatePiante[(rand()%8)+8];
      break;
    
    case ID_PIANTA_3:
        pianta->x=coordinatePiante[(rand()%8)+16];  
      break;

    default:
      break;
  }

}


/**
 * @brief Marks every entity as not on the map yet
 * 
 * @param posizioni_entita The entities
 */
void initPosizioniEntita(struct posizione posizioni_entita[NUMERO_ENTITA]){

  memset(posizioni_entita, 0, sizeof(struct posizione)*NUMERO_ENTITA);

  for (int i = 0; i < NUMERO_ENTITA; i++)
  {
    posizioni_entita[i].direzione=INIT_VAL;
    posizioni_entita[i].idOggetto=INIT_VAL;
    posizioni_entita[i].tipo=INIT_VAL;
    posizioni_entita[i].x=INIT_VAL;
    posizioni_entita[i].y=INIT_VAL;
    posizioni_entita[i].x_immersione=INIT_VAL;
  }
  
}


/**
 * @brief Clears the collision signals
 * 
 * @param segnaliCollisioni The signals
 */
void initSegnaliCollisioni(struct segnali *segnaliCollisioni){
  memset(segnaliCollisioni, 0, sizeof(*segnaliCollisioni));  /* every byte is set: the process version writes the structure to a pipe */
  segnaliCollisioni->idCoccodrilloTrasportoRana=-1;
  segnaliCollisioni->x_ranaSalita=INIT_VAL;

  segnaliCollisioni->disattivaProiettileRana=false;

  segnaliCollisioni->nemicoColpito=INIT_VAL;

  segnaliCollisioni->idProiettilePiantaColliso=INIT_VAL;

  segnaliCollisioni->idPiantaUccisa=INIT_VAL;

  segnaliCollisioni->ranaAnnegata=false;
  segnaliCollisioni->idTanaChiusa=INIT_VAL;

  for (int i = 0; i < 15; i++)
    segnaliCollisioni->flagPuntiProgresso[i]=false;
  
}


/**
 * @brief Sets the state of a new game
 * 
 * @param playerInfo State of the player
 */
void initPlayerInfo(struct gameInfo *playerInfo){
  playerInfo->vite=NUMERO_VITE;
  playerInfo->taneRimaste=NUMERO_TANE;
  playerInfo->tempoResiduo=TEMPO_MANCHE;
  playerInfo->punteggio=PUNTEGGIO_INIZIALE;

  for (int i = 0; i < 5; i++)
    playerInfo->schemaTane[i]=0;
}



/**
 * @brief Clears the reason why a round ended
 * 
 * @param segnaliManche The flags
 */
void initSegnaliManche(struct segnaliManche *segnaliManche){
  segnaliManche->ranaMorta=false;
  segnaliManche->tempoScaduto=false;
  segnaliManche->tanaChiusa=false;
  segnaliManche->idTanaChiusa=INIT_VAL;
}


/**
 * @brief Makes a crocodile dive, at a border or at the column of an enemy, or wait for its next move
 * 
 * @param timeout Wait between two moves, in milliseconds
 * @param i Step of the dive
 * @param pos_coccodrillo The crocodile
 * @param idCoccodrillo The id it takes back after a blink
 * @return true while it dives
 */
bool immersioneCoccodrillo(int timeout, int *i, struct posizione *pos_coccodrillo, int *idCoccodrillo){

  bool immersione = false;

  /* at its diving column, or at a border */
  if((pos_coccodrillo->tipo==NEMICO && pos_coccodrillo->x == pos_coccodrillo->x_immersione) 
    ||(pos_coccodrillo->x + LUNGHEZZA_COCCODRILLO >= X_PLAYGROUND) 
    ||(pos_coccodrillo->x <= BORDO_SINISTRO+1))
  {
    immersione=true;
            
    if(*i%2==0)
      pos_coccodrillo->idOggetto=ID_SPAZIO_VUOTO;       /* it blinks */
    if(*i%2!=0 && *i!= 9)
      pos_coccodrillo->idOggetto=*idCoccodrillo;
    if(*i==9)
      pos_coccodrillo->idOggetto=ANNEGA_RANA;           /* under water: the frog on it drowns */
    if(*i>9){
      immersione=false;                                 /* the dive is over: a new crocodile starts */
      *i=0;
      setTipoCoccodrillo(pos_coccodrillo);
      *idCoccodrillo=pos_coccodrillo->idOggetto;

      if(pos_coccodrillo->direzione==1)
        pos_coccodrillo->x = COCCODRILLO_START_DX;
      else if(pos_coccodrillo->direzione==2)
        pos_coccodrillo->x = COCCODRILLO_START_SX;

      napms((rand()%700)+300);                          /* random wait before it shows up */
    }
    
    (*i)++;
    napms(TIMEOUT_IMMERSIONE);
  }
  else{
    *i=0;
    napms(timeout);
  }

  return immersione;
}


/**
 * @brief Tells whether the frog is on a crocodile
 * 
 * @param coccodrillo The crocodile
 * @param rana The frog
 * @return true if the whole frog is on it
 */
bool isSopraCoccodrillo(struct posizione coccodrillo, struct posizione rana){

  /* the blank of a dive is still a crocodile */
  if((coccodrillo.idOggetto>=ID_BUONO_DX && coccodrillo.idOggetto<=ID_NEMICO_SX) || coccodrillo.idOggetto==ID_SPAZIO_VUOTO){
    if(coccodrillo.y==rana.y){

      if(rana.x>=coccodrillo.x && rana.x+4 <= coccodrillo.x+14)
        return true;
    }
  }

  return false;
}


/**
 * @brief Finds the den the frog is in
 * 
 * @param rana The frog
 * @return The den, 1 to 5, or -1 for none
 */
int rilevaTana(struct posizione rana){

  if (rana.y == COORDINATA_TANE_Y){

    if (rana.x==PRIMA_TANA_X1 || rana.x==PRIMA_TANA_X2)
      return 1;

    else if (rana.x==SECONDA_TANA_X1 || rana.x==SECONDA_TANA_X2)
      return 2;
    
    else if (rana.x==TERZA_TANA_X1 || rana.x==TERZA_TANA_X2)
      return 3;
    
    else if (rana.x==QUARTA_TANA_X1 || rana.x==QUARTA_TANA_X2)
      return 4;
    
    else if (rana.x==QUINTA_TANA_X1 || rana.x==QUINTA_TANA_X2)
      return 5;
  }

  /* Reached when the frog is off the den row, and also when it is on the den
     row but between two dens. Without this the function could end without
     returning a value and the caller would read whatever was in the register. */
  return -1;
}


/**
 * @brief Tells whether the game is over: no lives or no dens left
 * 
 * @param playerInfo State of the player
 * @return true if it is over
 */
bool checkFinePartita(struct gameInfo playerInfo){
  if(playerInfo.vite==0 || playerInfo.taneRimaste==0)
    return true;
  return false;
}


/**
 * @brief Takes away a life or a den after a round
 * 
 * @param playerInfo State of the player
 */
void calcolaViteETane(struct gameInfo *playerInfo){
  if(playerInfo->segnaliManche.ranaMorta==true)
    playerInfo->vite--;
  else if(playerInfo->segnaliManche.tempoScaduto==true)
    playerInfo->vite--;
  else if(playerInfo->segnaliManche.tanaChiusa==true){
    playerInfo->taneRimaste--;
    /* Dens are numbered 1 to 5, schemaTane is indexed 0 to 4. Only the flag was
       checked here, never the value used as the index. */
    if(playerInfo->segnaliManche.idTanaChiusa>=1 && playerInfo->segnaliManche.idTanaChiusa<=5)
      playerInfo->schemaTane[playerInfo->segnaliManche.idTanaChiusa-1]=1;
  }
}


/**
 * @brief Checks whether the round is over
 * 
 * @param playerInfo State of the player
 * @param segnaliCollisioni The signals
 * @return ROUND_RUNNING, ROUND_TIME_OVER, ROUND_FROG_DEAD, or the number of the den reached, 1 to 5
 */
int controlloFineManche(struct gameInfo playerInfo, struct segnali segnaliCollisioni){

  if(segnaliCollisioni.ranaAnnegata)
    return ROUND_FROG_DEAD;
  else if(segnaliCollisioni.idTanaChiusa>0)
    return segnaliCollisioni.idTanaChiusa;
  else if(playerInfo.tempoResiduo==0)
    return ROUND_TIME_OVER;

  return ROUND_RUNNING;
}


/**
 * @brief Records how the round ended
 * 
 * @param segnaliManche Where the flags are set
 * @param outcome       The value controlloFineManche returned
 */
void set_round_outcome(struct segnaliManche *segnaliManche, int outcome){
  if(outcome==ROUND_TIME_OVER)
    segnaliManche->tempoScaduto=true;
  else if(outcome>=1 && outcome<=NUMERO_TANE){
    segnaliManche->tanaChiusa=true;
    segnaliManche->idTanaChiusa=outcome;
  }
  else if(outcome==ROUND_FROG_DEAD)
    segnaliManche->ranaMorta=true;
}


/**
 * @brief Stores an entity in its slot
 * 
 * @param valore_letto The entity that has just moved
 * @param posizioni_entita Slot 0 the frog, 1 its projectile, 2-4 plant projectiles, 5-7 plants, 8-15 crocodiles
 */
void aggiornaPosizioni(struct posizione valore_letto, struct posizione posizioni_entita[NUMERO_ENTITA]){

  if(valore_letto.idOggetto==ID_RANA){         
    posizioni_entita[0]=valore_letto;
  }
  else if(valore_letto.idOggetto==ID_PROIETTILE_RANA){
    posizioni_entita[1]=valore_letto;
  }
  /* plant projectiles, from the last plant to the first */
  else if(valore_letto.idOggetto>=ID_PROIETTILE_PIANTA_1 && valore_letto.idOggetto<=ID_PROIETTILE_PIANTA_3){
    for (int id=ID_PROIETTILE_PIANTA_3, indice=2; id >= ID_PROIETTILE_PIANTA_1; id--, indice++){
      if (valore_letto.idOggetto==id){
        posizioni_entita[indice]=valore_letto;
      }
    }
  }
  else if(valore_letto.idOggetto>=ID_PIANTA_1 && valore_letto.idOggetto<=ID_PIANTA_3){
    for (int id=ID_PIANTA_1, indice=5; id <= ID_PIANTA_3; id++, indice++){
      if (valore_letto.idOggetto==id){
        posizioni_entita[indice]=valore_letto;
      }
    }
  }
  /* the slot of a crocodile depends on its lane */
  else if(valore_letto.idOggetto==ID_SPAZIO_VUOTO || (valore_letto.idOggetto>=ID_BUONO_DX && valore_letto.idOggetto<=ID_NEMICO_SX)){
    for (int y=Y_PRIMOFLUSSO, indice=8; y >= Y_OTTAVOFLUSSO; y-=3, indice++){
      if (valore_letto.y==y){
        posizioni_entita[indice]=valore_letto;
      }
    }
  }
}


/**
 * @brief Finds the collisions, sets the signals and updates the score
 * 
 * @param posizioni_entita The entities
 * @param segnaliCollisioni The signals
 * @param playerInfo State of the player
 */
void gestoreCollisioni(struct posizione posizioni_entita[NUMERO_ENTITA], struct segnali *segnaliCollisioni, struct gameInfo *playerInfo){

  /* is a crocodile carrying the frog? */
  segnaliCollisioni->idCoccodrilloTrasportoRana=-1;
  for (int i = 8; i <= 15; i++)
  {
    if(isSopraCoccodrillo(posizioni_entita[i], posizioni_entita[0])){

      /* the crocodile is under water */
      if(posizioni_entita[i].idOggetto==ANNEGA_RANA){
        segnaliCollisioni->ranaAnnegata=true;
      }
      else{
        segnaliCollisioni->idCoccodrilloTrasportoRana=i-7;
        segnaliCollisioni->x_ranaSalita=posizioni_entita[0].x;

        /* points for a lane, once for each lane */
        for (int y = START_Y_RANA-PASSOY, index=0; index < 8; y-=PASSOY, index++)
        {
          if(posizioni_entita[0].y == y && !segnaliCollisioni->flagPuntiProgresso[index]){
            segnaliCollisioni->flagPuntiProgresso[index]=true;
            playerInfo->punteggio+=1000;
          }
        }
      }
    }
  }
  /* the frog is in the water */
  if(segnaliCollisioni->idCoccodrilloTrasportoRana==-1 && posizioni_entita[0].y <= 32 && posizioni_entita[0].y >= 11){
    segnaliCollisioni->ranaAnnegata=true;
  }
  /* the frog's projectile is hidden: clear its signal */
  if(posizioni_entita[1].y==-1){
    segnaliCollisioni->disattivaProiettileRana=false;
  }
  
  /* a good crocodile stops the frog's projectile */
  for (int i = 8; i <= 15; i++)
  {
    if(posizioni_entita[i].idOggetto==ID_BUONO_DX || posizioni_entita[i].idOggetto==ID_BUONO_SX)
      if(posizioni_entita[1].y >= posizioni_entita[i].y && posizioni_entita[1].y <= posizioni_entita[i].y)
        if(posizioni_entita[1].x+2 >= posizioni_entita[i].x && posizioni_entita[1].x+2 <= posizioni_entita[i].x+14)
          segnaliCollisioni->disattivaProiettileRana=true;
  }
  /* the enemy hit has turned good: clear the signal. The crocodile of lane n is in slot n+7 */
  if(segnaliCollisioni->nemicoColpito>=1 && segnaliCollisioni->nemicoColpito<=8 && posizioni_entita[segnaliCollisioni->nemicoColpito+7].tipo==1){
    segnaliCollisioni->nemicoColpito=INIT_VAL;
  }
  /* the frog's projectile turns an enemy into a good crocodile */
  for (int i = 8; i <= 15; i++)
  {
    if(posizioni_entita[i].idOggetto==ID_NEMICO_DX || posizioni_entita[i].idOggetto==ID_NEMICO_SX)
      if(posizioni_entita[1].y >= posizioni_entita[i].y && posizioni_entita[1].y <= posizioni_entita[i].y)
        if(posizioni_entita[1].x+2 >= posizioni_entita[i].x && posizioni_entita[1].x+2 <= posizioni_entita[i].x+14){
          segnaliCollisioni->disattivaProiettileRana=true;
          segnaliCollisioni->nemicoColpito=i-7;
        }
  }
  /* the plant projectile that was hit is hidden: clear the signal */
  for (int i = 2; i < 5; i++)
  {
    if(posizioni_entita[i].idOggetto==segnaliCollisioni->idProiettilePiantaColliso && posizioni_entita[i].y==-1){
      segnaliCollisioni->idProiettilePiantaColliso=INIT_VAL;
    }
  }
  /* the frog's projectile and a plant's destroy each other. A hidden one, y<0, hits nothing */
  for (int indice=2; indice<5; indice++){
      
      if(posizioni_entita[1].y >= 0 && posizioni_entita[1].y == posizioni_entita[indice].y){
        if(posizioni_entita[1].x == posizioni_entita[indice].x){
          segnaliCollisioni->disattivaProiettileRana=true;
          segnaliCollisioni->idProiettilePiantaColliso=posizioni_entita[indice].idOggetto;
        }
      }
  } 
  /* a plant's projectile kills the frog */
  for (int id=ID_PROIETTILE_PIANTA_3, indice=2; id >= ID_PROIETTILE_PIANTA_1; id--, indice++){
      if(posizioni_entita[0].y == posizioni_entita[indice].y){
        if(posizioni_entita[0].x+2 == posizioni_entita[indice].x){
          segnaliCollisioni->idProiettilePiantaColliso=id;
          segnaliCollisioni->ranaAnnegata=true;
        }
      }
  } 
  /* touching a plant kills the frog */
  for (int indice=5; indice < 8; indice++){
      if(posizioni_entita[indice].y > posizioni_entita[0].y && posizioni_entita[indice].y <= posizioni_entita[0].y+2){
        if(posizioni_entita[indice].x==posizioni_entita[0].x){
          segnaliCollisioni->ranaAnnegata=true;
        }
      }
  } 
  /* the frog's projectile kills a plant */
  for (int indice=5; indice < 8; indice++){
      if(posizioni_entita[indice].y == posizioni_entita[1].y){
        if(posizioni_entita[indice].x+2==posizioni_entita[1].x){
          segnaliCollisioni->idPiantaUccisa=posizioni_entita[indice].idOggetto;
          segnaliCollisioni->disattivaProiettileRana=true;
        }
      }
  } 
  /* the plant killed is hidden: clear the signal and give the points */
  /* idPiantaUccisa holds a plant object id, or INIT_VAL (-100) when no plant
     was hit. With INIT_VAL the index below evaluated to -106. */
  if(segnaliCollisioni->idPiantaUccisa>=ID_PIANTA_1 && segnaliCollisioni->idPiantaUccisa<=ID_PIANTA_3
     && posizioni_entita[segnaliCollisioni->idPiantaUccisa-6].x == -1){
    segnaliCollisioni->idPiantaUccisa=INIT_VAL;
    playerInfo->punteggio+=2000;
  }
  /* a den already closed kills the frog, an open one gives points */
  segnaliCollisioni->idTanaChiusa=rilevaTana(posizioni_entita[0]);
  /* rilevaTana returns -1 whenever the frog is not in a den, which is most of
     the time, so schemaTane was read two elements before its start on almost
     every call. Dens are numbered 1 to 5, schemaTane is indexed 0 to 4. */
  if(segnaliCollisioni->idTanaChiusa>=1 && segnaliCollisioni->idTanaChiusa<=5){
    if(playerInfo->schemaTane[segnaliCollisioni->idTanaChiusa-1]==1)
      segnaliCollisioni->ranaAnnegata=true;
    else
      playerInfo->punteggio+=2000;
  }

  /* points for the time alive away from the start, once each */
  if(posizioni_entita[0].y<START_Y_RANA){
    /* 10 seconds */
    if(playerInfo->tempoResiduo/ISTANTE==TEMPO_MANCHE-10 && !segnaliCollisioni->flagPuntiProgresso[8]){
      segnaliCollisioni->flagPuntiProgresso[8]=true;
      playerInfo->punteggio+=500;
    }
    /* 20 seconds */
    else if(playerInfo->tempoResiduo/ISTANTE==TEMPO_MANCHE-20 && !segnaliCollisioni->flagPuntiProgresso[9]){
      segnaliCollisioni->flagPuntiProgresso[9]=true;
      playerInfo->punteggio+=500;
    }
    /* half of the time */
    else if(playerInfo->tempoResiduo/ISTANTE==TEMPO_MANCHE/2 && !segnaliCollisioni->flagPuntiProgresso[10]){
      segnaliCollisioni->flagPuntiProgresso[10]=true;
      playerInfo->punteggio+=1000;
    }
  }
}