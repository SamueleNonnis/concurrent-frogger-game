#include "game.h"

/**
 * @brief moves a crocodile one step in its direction
 * 
 * @param crocodile the crocodile
 */
void move_crocodile(struct entity *crocodile)
{
  if (crocodile->direction == DIRECTION_RIGHT)
    move_right(crocodile);                 
  else
    move_left(crocodile);
}



/**
 * @brief moves the frog one step if the key is an arrow
 * 
 * @param entity the frog
 * @param key the key pressed
 */
void move_frog(struct entity *entity, int key)
{
  switch (key)            
  {
    case ARROW_UP: 
      move_up(entity);
      break;

    case ARROW_DOWN: 
      move_down(entity);
      break;

    case ARROW_LEFT: 
      move_left(entity);
      break;

    case ARROW_RIGHT:
      move_right(entity);
      break;
  }
}



/**
 * @brief moves the frog or its projectile one step up
 * 
 * @param entity the entity to move
 */
void move_up(struct entity *entity)
{

  /* frog projectile */
  if (entity->id == ID_FROG_PROJECTILE) {
    if (entity->y == 5)
      entity->y = HIDE;                                       /* end of the flight */
    else if (entity->y > 5)
      entity->y -= PROJECTILE_STEP_Y;
  } 
  /* frog */
  else{
    
    /* wall between two dens - step is cancelled */
    if (entity->y - STEP_Y < 5 && ((entity->x >= 1 && entity->x <= 10) || (entity->x + 3 >= 1 && entity->x + 3 <= 10)))
      entity->y += STEP_Y;
    if (entity->y - STEP_Y < 5 && ((entity->x >= 21 && entity->x <= 35) || (entity->x + 3 >= 21 && entity->x + 3 <= 35)))
      entity->y += STEP_Y;
    if (entity->y - STEP_Y < 5 && ((entity->x >= 46 && entity->x <= 60) || (entity->x + 3 >= 46 && entity->x + 3 <= 60)))
      entity->y += STEP_Y;
    if (entity->y - STEP_Y < 5 && ((entity->x >= 71 && entity->x <= 85) || (entity->x + 3 >= 71 && entity->x + 3 <= 85)))
      entity->y += STEP_Y;
    if (entity->y - STEP_Y < 5 && ((entity->x >= 96 && entity->x <= 110) || (entity->x + 3 >= 96 && entity->x + 3 <= 110)))
      entity->y += STEP_Y;
    if (entity->y - STEP_Y < 5 && ((entity->x >= 121 && entity->x <= 130) || (entity->x + 3 >= 121 && entity->x + 3 <= 130)))
      entity->y += STEP_Y;

    /* stop at the top border */
    if (entity->y - SPRITE_HEIGHT - STEP_Y < 0 || (entity->y > 0 && entity->y - 1 != 0)) {
      entity->y = (entity->y - STEP_Y < 0) ? 2 : entity->y - STEP_Y;
    }
  }
}



/**
 * @brief moves the frog or a plant projectile one step down
 * 
 * @param entity the entity to move
 */
void move_down(struct entity *entity)
{
  /* plant projectile */
  if (entity->id >= ID_PLANT_PROJECTILE_1 && entity->id <= ID_PLANT_PROJECTILE_3) {
    if (entity->y == Y_PLAYGROUND)
      entity->y = HIDE;                                         /* end of the flight */
    else if (entity->y < Y_PLAYGROUND)
      entity->y += PROJECTILE_STEP_Y;
  } 
  /* frog */
  else {
    if (entity->y + SPRITE_HEIGHT > MAXY)
      entity->y = Y_PLAYGROUND - SPRITE_HEIGHT;                 /* back inside the window */
    else if (entity->y < Y_PLAYGROUND - SPRITE_HEIGHT)
      entity->y += STEP_Y;
  }
}



/**
 * @brief moves an entity one step right
 * 
 * @param entity the entity to move
 */
void move_right(struct entity *entity)
{
  /* too far right - back inside the window */
  if (entity->x + FROG_WIDTH + STEP_X > X_PLAYGROUND-STEP_X){
    entity->x = X_PLAYGROUND - FROG_WIDTH;
  }
  else {
    if (entity->id == ID_FROG)
      entity->x += STEP_X;
    else if (entity->x < X_PLAYGROUND)
      entity->x += STEP_X;
  }
}



/**
 * @brief moves an entity one step left
 * 
 * @param entity the entity to move
 */
void move_left(struct entity *entity) {
    /* frog if it stays inside the window */
    if ((entity->id == ID_FROG && entity->x > 1 && entity->x - STEP_X != 2) || 
      /* other entities up to the border */
      (entity->id != ID_FROG && entity->x > LEFT_BORDER)) 
    {
      entity->x -= STEP_X;
    }
}