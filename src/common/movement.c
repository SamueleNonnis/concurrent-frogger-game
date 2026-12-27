#include "game.h"

/**
 * @brief Moves a crocodile one step in its direction
 * 
 * @param coccodrillo The crocodile
 */
void muoviCoccodrillo(struct posizione *coccodrillo)
{
  if (coccodrillo->direzione == VERSO_DESTRA)
    muoviDestra(coccodrillo);                 
  else
    muoviSinistra(coccodrillo);
}



/**
 * @brief Moves the frog one step, if the key is an arrow
 * 
 * @param posizioneOggetto The frog
 * @param tastoPremuto The key pressed
 */
void muoviRana(struct posizione *posizioneOggetto, int tastoPremuto)
{
  switch (tastoPremuto)            
  {
    case SU: 
      muoviSopra(posizioneOggetto);
      break;

    case GIU: 
      muoviSotto(posizioneOggetto);
      break;

    case SINISTRA: 
      muoviSinistra(posizioneOggetto);
      break;

    case DESTRA:
      muoviDestra(posizioneOggetto);
      break;
  }
}



/**
 * @brief Moves the frog or its projectile one step up
 * 
 * @param posizioneOggetto The entity to move
 */
void muoviSopra(struct posizione *posizioneOggetto)
{

  /* the frog's projectile */
  if (posizioneOggetto->idOggetto == ID_PROIETTILE_RANA) {
    if (posizioneOggetto->y == 5)
      posizioneOggetto->y = HIDE;                             /* end of its flight */
    else if (posizioneOggetto->y > 5)
      posizioneOggetto->y -= PASSO_PROIETTILE_Y;
  } 
  /* the frog */
  else{
    
    /* a wall between two dens: cancel the step */
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 1 && posizioneOggetto->x <= 10) || (posizioneOggetto->x + 3 >= 1 && posizioneOggetto->x + 3 <= 10)))
      posizioneOggetto->y += PASSOY;
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 21 && posizioneOggetto->x <= 35) || (posizioneOggetto->x + 3 >= 21 && posizioneOggetto->x + 3 <= 35)))
      posizioneOggetto->y += PASSOY;
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 46 && posizioneOggetto->x <= 60) || (posizioneOggetto->x + 3 >= 46 && posizioneOggetto->x + 3 <= 60)))
      posizioneOggetto->y += PASSOY;
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 71 && posizioneOggetto->x <= 85) || (posizioneOggetto->x + 3 >= 71 && posizioneOggetto->x + 3 <= 85)))
      posizioneOggetto->y += PASSOY;
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 96 && posizioneOggetto->x <= 110) || (posizioneOggetto->x + 3 >= 96 && posizioneOggetto->x + 3 <= 110)))
      posizioneOggetto->y += PASSOY;
    if (posizioneOggetto->y - PASSOY < 5 && ((posizioneOggetto->x >= 121 && posizioneOggetto->x <= 130) || (posizioneOggetto->x + 3 >= 121 && posizioneOggetto->x + 3 <= 130)))
      posizioneOggetto->y += PASSOY;

    /* not past the top border */
    if (posizioneOggetto->y - ALTEZZA_OGGETTO - PASSOY < 0 || (posizioneOggetto->y > 0 && posizioneOggetto->y - 1 != 0)) {
      posizioneOggetto->y = (posizioneOggetto->y - PASSOY < 0) ? 2 : posizioneOggetto->y - PASSOY;
    }
  }
}



/**
 * @brief Moves the frog or a plant's projectile one step down
 * 
 * @param posizioneOggetto The entity to move
 */
void muoviSotto(struct posizione *posizioneOggetto)
{
  /* a plant's projectile */
  if (posizioneOggetto->idOggetto >= ID_PROIETTILE_PIANTA_1 && posizioneOggetto->idOggetto <= ID_PROIETTILE_PIANTA_3) {
    if (posizioneOggetto->y == Y_PLAYGROUND)
      posizioneOggetto->y = HIDE;                               /* end of its flight */
    else if (posizioneOggetto->y < Y_PLAYGROUND)
      posizioneOggetto->y += PASSO_PROIETTILE_Y;
  } 
  /* the frog */
  else {
    if (posizioneOggetto->y + ALTEZZA_OGGETTO > MAXY)
      posizioneOggetto->y = Y_PLAYGROUND - ALTEZZA_OGGETTO;     /* back inside the window */
    else if (posizioneOggetto->y < Y_PLAYGROUND - ALTEZZA_OGGETTO)
      posizioneOggetto->y += PASSOY;
  }
}



/**
 * @brief Moves an entity one step right
 * 
 * @param posizioneOggetto The entity to move
 */
void muoviDestra(struct posizione *posizioneOggetto)
{
  /* too far right: back inside the window */
  if (posizioneOggetto->x + LUNGHEZZA_RANA + PASSOX > X_PLAYGROUND-PASSOX){
    posizioneOggetto->x = X_PLAYGROUND - LUNGHEZZA_RANA;
  }
  else {
    if (posizioneOggetto->idOggetto == ID_RANA)
      posizioneOggetto->x += PASSOX;
    else if (posizioneOggetto->x < X_PLAYGROUND)
      posizioneOggetto->x += PASSOX;
  }
}



/**
 * @brief Moves an entity one step left
 * 
 * @param posizioneOggetto The entity to move
 */
void muoviSinistra(struct posizione *posizioneOggetto) {
    /* the frog, if it stays inside the window */
    if ((posizioneOggetto->idOggetto == ID_RANA && posizioneOggetto->x > 1 && posizioneOggetto->x - PASSOX != 2) || 
      /* any other entity, up to the border */
      (posizioneOggetto->idOggetto != ID_RANA && posizioneOggetto->x > BORDO_SINISTRO)) 
    {
      posizioneOggetto->x -= PASSOX;
    }
}