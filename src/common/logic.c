#include "game.h"

/**
 * @brief puts the frog at the start
 * 
 * @param frog the frog
 */
void init_frog(struct entity *frog){
  memset(frog, 0, sizeof(*frog));  /* every byte set - the process version sends the structure through a pipe */
  frog->id=ID_FROG;
  frog->x=FROG_START_X;
  frog->y=FROG_START_Y;
}


/**
 * @brief puts a projectile at the position of its shooter
 * 
 * @param projectile the projectile
 * @param shooter entity that fires
 */
void init_projectile(struct entity *projectile, struct entity shooter){
  memset(projectile, 0, sizeof(*projectile));  /* every byte set - the process version sends the structure through a pipe */

  if(shooter.id==ID_FROG)
    projectile->id=ID_FROG_PROJECTILE;
  /* projectile id = plant id + 10 */
  else if(shooter.id>=ID_PLANT_1 && shooter.id<=ID_PLANT_3)
    projectile->id=shooter.id+10;                                           
  /* unknown shooter - id not used by any entity */
  else
    projectile->id=INIT_VAL;
  
  /* middle column of the shooter */
  projectile->x=shooter.x+2;
  projectile->y=shooter.y;
}


/**
 * @brief initializes a crocodile - direction - type - starting point
 * 
 * @param crocodile the crocodile
 * @param lane lane from 1 to 8
 * @param even_direction direction of the even lanes
 */
void init_crocodile(struct entity *crocodile, int lane, int even_direction){
  memset(crocodile, 0, sizeof(*crocodile));  /* every byte set - the process version sends the structure through a pipe */

  /* odd lanes go in the opposite direction */
  int odd_direction = (even_direction == DIRECTION_RIGHT) ? DIRECTION_LEFT : DIRECTION_RIGHT;

  if (lane % 2 == 0)
    crocodile->direction = even_direction;
  else 
    crocodile->direction = odd_direction;

  set_crocodile_type(crocodile);
  
  /* row from the lane - starting column from the direction */
  for (int i = FIRST_LANE, y = FIRST_LANE_Y; i <= LAST_LANE; i++, y-=STEP_Y)
  {
    if(i == lane){
      crocodile->y=y;
      if(crocodile->direction==DIRECTION_RIGHT)
        crocodile->x=CROCODILE_START_GOING_RIGHT;
      else
        crocodile->x=CROCODILE_START_GOING_LEFT;
    }
  }
}


/**
 * @brief picks the random type of a crocodile - an enemy also gets a diving column
 * 
 * @param crocodile the crocodile
 */
void set_crocodile_type(struct entity *crocodile){

  crocodile->type = (rand() % 100 < ENEMY_PROBABILITY) ? ENEMY : GOOD;

  /* possible diving columns */
  int dive_columns[16];
  for (int i = 0, x=31; i < 16; i++, x+=5)
    dive_columns[i]=x;

  if(crocodile->type==GOOD){
    if(crocodile->direction==DIRECTION_RIGHT)
      crocodile->id=ID_GOOD_RIGHT;            /* id from type and direction */
    else
      crocodile->id=ID_GOOD_LEFT;
  }
  else{
    if(crocodile->direction==DIRECTION_RIGHT)
      crocodile->id=ID_ENEMY_RIGHT;
    else
      crocodile->id=ID_ENEMY_LEFT;
    do{
      crocodile->dive_x = dive_columns[(rand()%16)+0];
    }while(crocodile->dive_x%2==0);           /* odd columns only */
  }
}


/**
 * @brief turns an enemy crocodile hit by the frog into a good one
 * 
 * @param crocodile the crocodile
 * @param crocodile_id id restored after a dive
 */
void convert_crocodile(struct entity *crocodile, int *crocodile_id){
  crocodile->type=GOOD;
  if(crocodile->direction==DIRECTION_RIGHT)
    crocodile->id=ID_GOOD_RIGHT;
  else
    crocodile->id=ID_GOOD_LEFT;
  *crocodile_id=crocodile->id;
}


/**
 * @brief picks the random delay between two moves of a crocodile
 * 
 * @param delay where the delay in ms is written
 * @param lane lane from 1 to 8
 */
void init_crocodile_delay(int *delay, int lane){

  switch (lane)
  {
  case 1:
  case 8:
    *delay = (rand() % (CROCODILE_DELAY_RANGE_1) + CROCODILE_DELAY_MIN_1);  /* outer lanes - slowest */
    break;
  
  case 2:
  case 7:
      *delay = (rand() % (CROCODILE_DELAY_RANGE_2) + CROCODILE_DELAY_MIN_2);
    break;

  case 3:
  case 6:
      *delay = (rand() % (CROCODILE_DELAY_RANGE_3) + CROCODILE_DELAY_MIN_3);
    break;

  case 4:
  case 5:
      *delay = (rand() % (CROCODILE_DELAY_RANGE_4) + CROCODILE_DELAY_MIN_4);    /* inner lanes - fastest */
    break;
  default:
    break;
  }
}


/**
 * @brief puts a plant at a random point of the upper lawn
 * 
 * @param plant the plant
 * @param id from ID_PLANT_1 to ID_PLANT_3
 */
void init_plant(struct entity *plant, int id){
  memset(plant, 0, sizeof(*plant));  /* every byte set - the process version sends the structure through a pipe */

  /* possible columns of a plant */
  int plant_columns[24];
  for (int i = 0, x=6; i < 24; i++, x+=5)
    plant_columns[i]=x;

  plant->id=id;
  /* row 6 or 7 or 9 */
  plant->y=(rand()%4)+6;
  if(plant->y==8)
    plant->y--;

  /* one third of the lawn for each plant */
  switch (id)
  {
    case ID_PLANT_1:
        plant->x=plant_columns[(rand()%8)+0];  
      break;

    case ID_PLANT_2:
        plant->x=plant_columns[(rand()%8)+8];
      break;
    
    case ID_PLANT_3:
        plant->x=plant_columns[(rand()%8)+16];  
      break;

    default:
      break;
  }

}


/**
 * @brief marks every entity as not on the map yet
 * 
 * @param entities the entities
 */
void init_entities(struct entity entities[ENTITY_COUNT]){

  memset(entities, 0, sizeof(struct entity)*ENTITY_COUNT);

  for (int i = 0; i < ENTITY_COUNT; i++)
  {
    entities[i].direction=INIT_VAL;
    entities[i].id=INIT_VAL;
    entities[i].type=INIT_VAL;
    entities[i].x=INIT_VAL;
    entities[i].y=INIT_VAL;
    entities[i].dive_x=INIT_VAL;
  }
  
}


/**
 * @brief clears the collision signals
 * 
 * @param signals the signals
 */
void init_collision_signals(struct collision_signals *signals){
  memset(signals, 0, sizeof(*signals));  /* every byte set - the process version sends the structure through a pipe */
  signals->carrier_lane=-1;
  signals->carried_frog_x=INIT_VAL;

  signals->stop_frog_projectile=false;

  signals->hit_enemy_lane=INIT_VAL;

  signals->collided_projectile_id=INIT_VAL;

  signals->killed_plant_id=INIT_VAL;

  signals->frog_dead=false;
  signals->den_id=INIT_VAL;

  for (int i = 0; i < 15; i++)
    signals->progress_awarded[i]=false;
  
}


/**
 * @brief sets the state of a new game
 * 
 * @param player_info state of the player
 */
void init_player_info(struct game_info *player_info){
  player_info->lives=INITIAL_LIVES;
  player_info->dens_left=DEN_COUNT;
  player_info->time_left=ROUND_SECONDS;
  player_info->score=INITIAL_SCORE;

  for (int i = 0; i < 5; i++)
    player_info->closed_dens[i]=0;
}



/**
 * @brief clears the outcome of the round
 * 
 * @param round_end the flags
 */
void init_round_end(struct round_end *round_end){
  round_end->frog_dead=false;
  round_end->time_over=false;
  round_end->den_reached=false;
  round_end->den_id=INIT_VAL;
}


/**
 * @brief dives at a border or at the enemy column - otherwise waits for the next move
 * 
 * @param delay delay between two moves in ms
 * @param i step of the dive
 * @param crocodile the crocodile
 * @param crocodile_id id restored after a blink
 * @return true while it dives
 */
bool dive_crocodile(int delay, int *i, struct entity *crocodile, int *crocodile_id){

  bool diving = false;

  /* diving column or border */
  if((crocodile->type==ENEMY && crocodile->x == crocodile->dive_x) 
    ||(crocodile->x + CROCODILE_WIDTH >= X_PLAYGROUND) 
    ||(crocodile->x <= LEFT_BORDER+1))
  {
    diving=true;
            
    if(*i%2==0)
      crocodile->id=ID_BLANK;                           /* blink */
    if(*i%2!=0 && *i!= 9)
      crocodile->id=*crocodile_id;
    if(*i==9)
      crocodile->id=DROWN_FROG;                         /* under water - the frog on it drowns */
    if(*i>9){
      diving=false;                                     /* end of the dive - a new crocodile starts */
      *i=0;
      set_crocodile_type(crocodile);
      *crocodile_id=crocodile->id;

      if(crocodile->direction==1)
        crocodile->x = CROCODILE_START_GOING_RIGHT;
      else if(crocodile->direction==2)
        crocodile->x = CROCODILE_START_GOING_LEFT;

      napms((rand()%700)+300);                          /* random delay before the respawn */
    }
    
    (*i)++;
    napms(DIVE_DELAY);
  }
  else{
    *i=0;
    napms(delay);
  }

  return diving;
}


/**
 * @brief checks if the frog is on a crocodile
 * 
 * @param crocodile the crocodile
 * @param frog the frog
 * @return true if the whole frog is on it
 */
bool is_on_crocodile(struct entity crocodile, struct entity frog){

  /* a blinking crocodile still counts */
  if((crocodile.id>=ID_GOOD_RIGHT && crocodile.id<=ID_ENEMY_LEFT) || crocodile.id==ID_BLANK){
    if(crocodile.y==frog.y){

      if(frog.x>=crocodile.x && frog.x+4 <= crocodile.x+14)
        return true;
    }
  }

  return false;
}


/**
 * @brief finds the den of the frog
 * 
 * @param frog the frog
 * @return den from 1 to 5 or -1
 */
int find_den(struct entity frog){

  if (frog.y == DEN_Y){

    if (frog.x==DEN_1_X1 || frog.x==DEN_1_X2)
      return 1;

    else if (frog.x==DEN_2_X1 || frog.x==DEN_2_X2)
      return 2;
    
    else if (frog.x==DEN_3_X1 || frog.x==DEN_3_X2)
      return 3;
    
    else if (frog.x==DEN_4_X1 || frog.x==DEN_4_X2)
      return 4;
    
    else if (frog.x==DEN_5_X1 || frog.x==DEN_5_X2)
      return 5;
  }

  /* off the den row or between two dens */
  return -1;
}


/**
 * @brief checks if the game is over - no lives or no dens left
 * 
 * @param player_info state of the player
 * @return true if it is over
 */
bool is_game_over(struct game_info player_info){
  if(player_info.lives==0 || player_info.dens_left==0)
    return true;
  return false;
}


/**
 * @brief removes a life or a den after a round
 * 
 * @param player_info state of the player
 */
void update_lives_and_dens(struct game_info *player_info){
  if(player_info->round_end.frog_dead==true)
    player_info->lives--;
  else if(player_info->round_end.time_over==true)
    player_info->lives--;
  else if(player_info->round_end.den_reached==true){
    player_info->dens_left--;
    /* dens from 1 to 5 - closed_dens from 0 to 4 */
    if(player_info->round_end.den_id>=1 && player_info->round_end.den_id<=5)
      player_info->closed_dens[player_info->round_end.den_id-1]=1;
  }
}


/**
 * @brief checks if the round is over
 * 
 * @param player_info state of the player
 * @param signals the signals
 * @return ROUND_RUNNING or ROUND_TIME_OVER or ROUND_FROG_DEAD or the den reached from 1 to 5
 */
int check_round_end(struct game_info player_info, struct collision_signals signals){

  if(signals.frog_dead)
    return ROUND_FROG_DEAD;
  else if(signals.den_id>0)
    return signals.den_id;
  else if(player_info.time_left==0)
    return ROUND_TIME_OVER;

  return ROUND_RUNNING;
}


/**
 * @brief saves how the round ended
 * 
 * @param round_end where the flags are set
 * @param outcome value returned by check_round_end
 */
void set_round_outcome(struct round_end *round_end, int outcome){
  if(outcome==ROUND_TIME_OVER)
    round_end->time_over=true;
  else if(outcome>=1 && outcome<=DEN_COUNT){
    round_end->den_reached=true;
    round_end->den_id=outcome;
  }
  else if(outcome==ROUND_FROG_DEAD)
    round_end->frog_dead=true;
}


/**
 * @brief stores an entity in its slot
 * 
 * @param moved entity that has just moved
 * @param entities 0 frog - 1 frog projectile - 2 to 4 plant projectiles - 5 to 7 plants - 8 to 15 crocodiles
 */
void update_entities(struct entity moved, struct entity entities[ENTITY_COUNT]){

  if(moved.id==ID_FROG){         
    entities[0]=moved;
  }
  else if(moved.id==ID_FROG_PROJECTILE){
    entities[1]=moved;
  }
  /* plant projectiles - from the last plant to the first */
  else if(moved.id>=ID_PLANT_PROJECTILE_1 && moved.id<=ID_PLANT_PROJECTILE_3){
    for (int id=ID_PLANT_PROJECTILE_3, slot=2; id >= ID_PLANT_PROJECTILE_1; id--, slot++){
      if (moved.id==id){
        entities[slot]=moved;
      }
    }
  }
  else if(moved.id>=ID_PLANT_1 && moved.id<=ID_PLANT_3){
    for (int id=ID_PLANT_1, slot=5; id <= ID_PLANT_3; id++, slot++){
      if (moved.id==id){
        entities[slot]=moved;
      }
    }
  }
  /* crocodile slot from its lane */
  else if(moved.id==ID_BLANK || (moved.id>=ID_GOOD_RIGHT && moved.id<=ID_ENEMY_LEFT)){
    for (int y=FIRST_LANE_Y, slot=8; y >= LAST_LANE_Y; y-=3, slot++){
      if (moved.y==y){
        entities[slot]=moved;
      }
    }
  }
}


/**
 * @brief finds the collisions - sets the signals - updates the score
 * 
 * @param entities the entities
 * @param signals the signals
 * @param player_info state of the player
 */
void handle_collisions(struct entity entities[ENTITY_COUNT], struct collision_signals *signals, struct game_info *player_info){

  /* crocodile carrying the frog */
  signals->carrier_lane=-1;
  for (int i = 8; i <= 15; i++)
  {
    if(is_on_crocodile(entities[i], entities[0])){

      /* crocodile under water */
      if(entities[i].id==DROWN_FROG){
        signals->frog_dead=true;
      }
      else{
        signals->carrier_lane=i-7;
        signals->carried_frog_x=entities[0].x;

        /* lane points - only once per lane */
        for (int y = FROG_START_Y-STEP_Y, index=0; index < 8; y-=STEP_Y, index++)
        {
          if(entities[0].y == y && !signals->progress_awarded[index]){
            signals->progress_awarded[index]=true;
            player_info->score+=1000;
          }
        }
      }
    }
  }
  /* frog in the water */
  if(signals->carrier_lane==-1 && entities[0].y <= 32 && entities[0].y >= 11){
    signals->frog_dead=true;
  }
  /* the frog projectile is hidden - signal is cleared */
  if(entities[1].y==-1){
    signals->stop_frog_projectile=false;
  }
  
  /* a good crocodile stops the frog projectile */
  for (int i = 8; i <= 15; i++)
  {
    if(entities[i].id==ID_GOOD_RIGHT || entities[i].id==ID_GOOD_LEFT)
      if(entities[1].y >= entities[i].y && entities[1].y <= entities[i].y)
        if(entities[1].x+2 >= entities[i].x && entities[1].x+2 <= entities[i].x+14)
          signals->stop_frog_projectile=true;
  }
  /* the enemy hit is now good - signal is cleared - crocodile of lane n is in slot n+7 */
  if(signals->hit_enemy_lane>=1 && signals->hit_enemy_lane<=8 && entities[signals->hit_enemy_lane+7].type==1){
    signals->hit_enemy_lane=INIT_VAL;
  }
  /* an enemy hit by the frog projectile becomes good */
  for (int i = 8; i <= 15; i++)
  {
    if(entities[i].id==ID_ENEMY_RIGHT || entities[i].id==ID_ENEMY_LEFT)
      if(entities[1].y >= entities[i].y && entities[1].y <= entities[i].y)
        if(entities[1].x+2 >= entities[i].x && entities[1].x+2 <= entities[i].x+14){
          signals->stop_frog_projectile=true;
          signals->hit_enemy_lane=i-7;
        }
  }
  /* the plant projectile hit is hidden - signal is cleared */
  for (int i = 2; i < 5; i++)
  {
    if(entities[i].id==signals->collided_projectile_id && entities[i].y==-1){
      signals->collided_projectile_id=INIT_VAL;
    }
  }
  /* frog projectile against plant projectile - both destroyed - hidden ones have y<0 */
  for (int slot=2; slot<5; slot++){
      
      if(entities[1].y >= 0 && entities[1].y == entities[slot].y){
        if(entities[1].x == entities[slot].x){
          signals->stop_frog_projectile=true;
          signals->collided_projectile_id=entities[slot].id;
        }
      }
  } 
  /* a plant projectile kills the frog */
  for (int id=ID_PLANT_PROJECTILE_3, slot=2; id >= ID_PLANT_PROJECTILE_1; id--, slot++){
      if(entities[0].y == entities[slot].y){
        if(entities[0].x+2 == entities[slot].x){
          signals->collided_projectile_id=id;
          signals->frog_dead=true;
        }
      }
  } 
  /* touching a plant kills the frog */
  for (int slot=5; slot < 8; slot++){
      if(entities[slot].y > entities[0].y && entities[slot].y <= entities[0].y+2){
        if(entities[slot].x==entities[0].x){
          signals->frog_dead=true;
        }
      }
  } 
  /* the frog projectile kills a plant */
  for (int slot=5; slot < 8; slot++){
      if(entities[slot].y == entities[1].y){
        if(entities[slot].x+2==entities[1].x){
          signals->killed_plant_id=entities[slot].id;
          signals->stop_frog_projectile=true;
        }
      }
  } 
  /* the plant killed is hidden - signal is cleared - calculate points - plant n is in slot n-6 */
  if(signals->killed_plant_id>=ID_PLANT_1 && signals->killed_plant_id<=ID_PLANT_3
     && entities[signals->killed_plant_id-6].x == -1){
    signals->killed_plant_id=INIT_VAL;
    player_info->score+=2000;
  }
  /* closed den kills the frog - open den gives points */
  signals->den_id=find_den(entities[0]);
  if(signals->den_id>=1 && signals->den_id<=5){
    if(player_info->closed_dens[signals->den_id-1]==1)
      signals->frog_dead=true;
    else
      player_info->score+=2000;
  }

  /* time points away from the start - only once each */
  if(entities[0].y<FROG_START_Y){
    /* 10 seconds */
    if(player_info->time_left/ONE_SECOND==ROUND_SECONDS-10 && !signals->progress_awarded[8]){
      signals->progress_awarded[8]=true;
      player_info->score+=500;
    }
    /* 20 seconds */
    else if(player_info->time_left/ONE_SECOND==ROUND_SECONDS-20 && !signals->progress_awarded[9]){
      signals->progress_awarded[9]=true;
      player_info->score+=500;
    }
    /* half of the time */
    else if(player_info->time_left/ONE_SECOND==ROUND_SECONDS/2 && !signals->progress_awarded[10]){
      signals->progress_awarded[10]=true;
      player_info->score+=1000;
    }
  }
}