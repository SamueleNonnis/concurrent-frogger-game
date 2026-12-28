#include "threads.h"

/**
 * @brief unlocks frog_mutex - runs also if the thread is cancelled while it holds it
 * 
 * @param arg not used
 */
static void unlock_frog(void *arg) {

    (void)arg;  /* unused - required by pthread_cleanup_push */

    unlock_mutex(&frog_mutex);
}



/**
 * @brief crocodile thread - one for each of the 8 lanes
 * 
 * @param arg struct crocodile_args - lane and direction of the even lanes
 */
void* run_crocodile(void* arg) {

    const struct crocodile_args *args = arg;
    int lane = args->lane;
    
    srand((unsigned int)(uintptr_t)&arg);                                   /* seed from the address of the parameter */
                                                 
    struct entity crocodile;
    bool diving=false;                                                      /* true while it dives */
    int i=0, delay;                                                         /* dive step and delay between two moves */

    init_crocodile_delay(&delay, lane);
    init_crocodile(&crocodile, lane, args->even_direction);
        
    int crocodile_id=crocodile.id;                                          /* id restored after a blink */
    
    buffer_put(crocodile);
                
    while(1) {
        
        while (pause_flag) {
            sleep(1);
        }
                             
        if(published.hit_enemy_lane==lane)
            convert_crocodile(&crocodile, &crocodile_id);

        if(!diving){
            move_crocodile(&crocodile);                                     /* a diving crocodile does not move */

            if(published.carrier_lane==lane){                               /* the frog is on this crocodile */
                lock_mutex(&frog_mutex);
                pthread_cleanup_push(unlock_frog, NULL);                    /* buffer_put can be cancelled */
                
                if(crocodile.direction==DIRECTION_RIGHT)                    /* the frog moves with the crocodile */
                    move_right(&frog);
                else
                    move_left(&frog);
                
                buffer_put(frog);
                pthread_cleanup_pop(1);                                     /* unlocks frog_mutex */
            } 
        }

        diving = dive_crocodile(delay, &i, &crocodile, &crocodile_id);

        buffer_put(crocodile);
    }
}



/**
 * @brief reads a key from the terminal - one byte like wgetch without keypad
 * 
 * @return byte read or ERR
 */
static int read_key(void) {

    unsigned char key;
    ssize_t bytes_read;

    /* interrupted by a signal - read again */
    do {
        bytes_read = read(STDIN_FILENO, &key, 1);
    } while (bytes_read < 0 && errno == EINTR);

    return bytes_read == 1 ? key : ERR;
}



/**
 * @brief frog thread
 * 
 * @param arg not used
 */
void* run_frog(void* arg) {

    (void)arg;  /* unused - required by pthread_create */

    int key;

    projectile_active[0]=false;

    init_frog(&frog);

    buffer_put(frog);

    while(1) {   
        
        /* read from the terminal - only run_control uses ncurses */
        key = read_key();

        if (key == PAUSE)
            toggle_pause();

        lock_mutex(&frog_mutex);
        pthread_cleanup_push(unlock_frog, NULL);                            /* buffer_put can be cancelled */
        move_frog(&frog, key);
        
        buffer_put(frog);
        pthread_cleanup_pop(1);                                             /* unlocks frog_mutex */
        
        if(key==SPACE && projectile_active[0]==false){                      /* one projectile at a time */
            /* last projectile of the slot ended but not joined yet */
            if(projectile_joinable[0])
                (void)pthread_join(projectile_threads[0], NULL);            /* never joined before - cannot fail */

            /* written before pthread_create - visible to the new thread */
            lock_mutex(&frog_mutex);
            shooters[0]=frog;
            unlock_mutex(&frog_mutex);
            projectile_active[0]=true;

            /* creation failed - no thread to join */
            if(pthread_create(&projectile_threads[0], NULL, run_projectile, &shooters[0]) == 0)
                projectile_joinable[0]=true;
            else{
                projectile_joinable[0]=false;
                projectile_active[0]=false;
            }
        } 
    }
}



/**
 * @brief plant thread - one for each of the 3 plants
 * 
 * @param arg thread index from 9 to 11 - plant id is index + 2
 */
void* run_plant(void* arg) {
    
    srand((unsigned int)(uintptr_t)&arg);                                   /* seed from the address of the parameter */

    struct entity plant;
    int plant_id = (*((int *) arg))+2;
    int shot_delay=(rand()%PLANT_SHOT_DELAY_RANGE)+PLANT_SHOT_DELAY_MIN;    /* delay before each shot in ms */
    int waited=0;                                                           /* ms since the last projectile ended */
    
    projectile_active[plant_id-10]=false;
    
    init_plant(&plant, plant_id);
    
    buffer_put(plant);

    while(1) {

        while (pause_flag) {
            sleep(1);
        }

        buffer_put(plant);

        /* signal cleared by run_control when the plant is hidden */
        if(published.killed_plant_id==plant_id){
            
            plant.x=HIDE;
            
            buffer_put(plant);
            
            init_plant(&plant, plant_id);                                       /* new plant at another point */
            
            napms((rand()%PLANT_RESPAWN_DELAY_RANGE)+PLANT_RESPAWN_DELAY_MIN);  /* random delay before the respawn */
        }
        
        /* delay before every shot - counted from the end of the previous projectile */
        if(projectile_active[plant_id-10])
            waited=0;
        else if(waited < shot_delay)
            waited+=PLANT_UPDATE_DELAY;
        else{
            waited=0;
            /* join the last projectile of the slot */
            if(projectile_joinable[plant_id-10])
                (void)pthread_join(projectile_threads[plant_id-10], NULL);  /* never joined before - cannot fail */

            /* written before pthread_create - visible to the new thread */
            shooters[plant_id-10]=plant;
            projectile_active[plant_id-10]=true;

            if(pthread_create(&projectile_threads[plant_id-10], NULL, run_projectile, &shooters[plant_id-10]) == 0)
                projectile_joinable[plant_id-10]=true;
            else{
                projectile_joinable[plant_id-10]=false;
                projectile_active[plant_id-10]=false;
            }
        }    

        napms(PLANT_UPDATE_DELAY);
    } 
}



/**
 * @brief projectile thread - created by the frog or by a plant - ends out of the map or after a hit
 * 
 * @param arg struct entity - entity that fires
 */
void* run_projectile(void* arg) {

    struct entity shooter = *(struct entity*)arg;
    struct entity projectile;
    int projectile_slot;

    init_projectile(&projectile, shooter);

    if(shooter.id==ID_FROG)
        projectile_slot=0;
    else if(shooter.id >= ID_PLANT_1 && shooter.id<= ID_PLANT_3)
        projectile_slot=shooter.id-10;
    /* unknown shooter - no slot to use */
    else
        return NULL;


    while(1) {
        
        while (pause_flag) {
            sleep(1);
        }

        /* out of the map or something hit or round over */
        if((projectile.y==HIDE) || (round_over==true) || (published.stop_frog_projectile && projectile.id==ID_FROG_PROJECTILE) || (published.collided_projectile_id == projectile.id)){
            
            projectile.y=HIDE;
            buffer_put(projectile);
            projectile_active[projectile_slot]=false;                       /* the shooter can fire again */
            pthread_exit(NULL);
        }
        else if(projectile.id == ID_FROG_PROJECTILE)
	        move_up(&projectile);                                           /* the frog projectile goes up */
        else 
            move_down(&projectile);                                         /* a plant projectile goes down */
        
        buffer_put(projectile);

        napms(PROJECTILE_DELAY);
    }
}



/**
 * @brief timer thread
 * 
 * @param arg not used
 */
void* run_timer(void* arg) {

    (void)arg;  /* unused - required by pthread_create */

    while (time_left>0)
    {

        while (pause_flag) {
            sleep(1);
        }

        napms(ONE_SECOND);
        time_left-=ONE_SECOND;
    }

    /* return value required by pthread_create */
    return NULL;
}



/**
 * @brief control thread - updates positions and collisions - draws the game - ends the round
 * 
 * @param arg struct control_args - player state and windows
 */
void* run_control(void* arg) {

    const struct control_args *args = arg;
    struct game_info *player_info = args->player_info;
    struct entity entities[ENTITY_COUNT];
    struct entity received;                                                 /* last position read from the buffer */
    struct collision_signals signals;                                       /* private copy - the entity threads read published */

    /* pause line of the info bar - yellow while playing - green while paused */
    static const struct notice pause_notice = { "[PRESS <P> TO PAUSE   THE GAME]", 2 };
    static const struct notice restart_notice = { "[PRESS <P> TO RESTART THE GAME]", 1 };

    /* SIGWINCH only for the thread that draws */
    mask_sigwinch(SIG_UNBLOCK);

    init_entities(entities);
    init_collision_signals(&signals);

    while(1){

        while (pause_flag) {
            sleep(1);
        }

        buffer_get(&received);
        update_entities(received, entities);

        player_info->time_left=time_left;                                   /* read once per update */

        handle_collisions(entities, &signals, player_info);

        publish_signals(&signals);                                          /* once per update before drawing */
         
        draw_frame(args->info_win, args->game_box, entities, *player_info, pause_flag ? &restart_notice : &pause_notice);

        int outcome=check_round_end(*player_info, signals);
        if(outcome!=ROUND_RUNNING){
            set_round_outcome(&player_info->round_end, outcome);
            round_over=true;                                                /* stops the projectiles too */
            pthread_exit(NULL);
        }
    }
}