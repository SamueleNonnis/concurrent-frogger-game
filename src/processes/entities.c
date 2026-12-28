#include "processes.h"

/**
 * @brief crocodile process - one for each of the 8 lanes
 * 
 * @param w_fd_entities write end of the positions pipe
 * @param w_fd_carried write end of the carried frog pipe
 * @param r_fd_signals read end of the collision signals pipe
 * @param lane lane from 1 to 8
 * @param even_direction direction of the even lanes
 */
void run_crocodile(int w_fd_entities, int w_fd_carried, int r_fd_signals, int lane, int even_direction){
    
    srand(getpid());                                                        /* a different seed in each process */
    struct entity crocodile, carried_frog;                                  /* crocodile and carried frog */
    struct collision_signals signals;
    bool diving=false;                                                      /* true while it dives */
    int i=0, delay;                                                         /* dive step and delay between two moves */

    init_crocodile_delay(&delay, lane);
    init_crocodile(&crocodile, lane, even_direction);
    init_frog(&carried_frog);
    init_collision_signals(&signals);
        
    int crocodile_id=crocodile.id;                                          /* id restored after a blink */
        
    write_pipe(w_fd_entities,&crocodile,sizeof(crocodile));
    
    while(1) {
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                        /* pipe closed - end of the round */
            
        if(signals.hit_enemy_lane==lane)
            convert_crocodile(&crocodile, &crocodile_id);
            
        if(!diving){
            move_crocodile(&crocodile);                                     /* a diving crocodile does not move */

            if(signals.carrier_lane ==lane){                                /* the frog is on this crocodile */
                if(crocodile.direction==DIRECTION_RIGHT)
                    carried_frog.x=signals.carried_frog_x+STEP_X;  
                else
                    carried_frog.x=signals.carried_frog_x-STEP_X;
                write_pipe(w_fd_carried,&carried_frog,sizeof(carried_frog));
            } 
        }

        diving = dive_crocodile(delay, &i, &crocodile, &crocodile_id);

        write_pipe(w_fd_entities,&crocodile,sizeof(crocodile));
    }
}




/**
 * @brief kills the projectile when its creator dies
 * 
 * the signal handler kills only the children of run_round - prctl is linux only
 * 
 * @param parent pid of the creator read before the fork
 */
static void die_with_parent(pid_t parent){

    (void)prctl(PR_SET_PDEATHSIG, SIGKILL);  /* valid signal - cannot fail */
    /* the creator died before prctl - no signal will arrive */
    if(getppid() != parent)
        _exit(0);
}



/**
 * @brief frog process
 * 
 * @param w_fd_entities write end of the positions pipe
 * @param r_fd_signals read end of the collision signals pipe
 * @param r_fd_carried read end of the carried frog pipe
 * @param keyboard pad used to read the keys
 */
void run_frog(int w_fd_entities, int r_fd_signals, int r_fd_carried, WINDOW *keyboard){

    struct entity frog, carried_frog;                                       /* frog and its position when carried */
    struct collision_signals signals;
    
    int key;

    pid_t projectile_pid = -1;                                              /* -1 if no projectile is in flight */
    pid_t frog_pid = getpid();                                              /* used by the projectile to check its parent */

    init_frog(&frog);
    init_frog(&carried_frog);
    init_collision_signals(&signals);
    
    write_pipe(w_fd_entities,&frog,sizeof(frog));

    while(1) {
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                        /* pipe closed - end of the round */

        if(signals.carrier_lane>0){                                         /* a crocodile carries the frog */
            if(read_pipe(r_fd_carried,&carried_frog,sizeof(carried_frog)))
                frog.x=carried_frog.x;
        } 
        
        /* wgetch on a pad does not refresh the screen */
        wtimeout(keyboard, 1);
        key = wgetch(keyboard);
        move_frog(&frog, key);
        write_pipe(w_fd_entities,&frog,sizeof(frog));

        /* reap the projectile if it has ended - waitpid returns 0 while it runs */
        if(projectile_pid > 0 && waitpid(projectile_pid, NULL, WNOHANG) != 0)
            projectile_pid = -1;

        if(key==SPACE && projectile_pid < 0){                               /* one projectile at a time */
            projectile_pid=fork();
            /* projectile */
            if(projectile_pid == 0){
                die_with_parent(frog_pid);
                run_projectile(w_fd_entities, r_fd_signals, frog, 0);       /* no delay for the frog */
            }

            else if(projectile_pid < 0 ){
                perror("fork");
                exit(1);
            }
        }
    }
}



/**
 * @brief plant process - one for each of the 3 plants
 * 
 * @param w_fd_entities write end of the positions pipe
 * @param r_fd_signals read end of the collision signals pipe
 * @param plant_id from ID_PLANT_1 to ID_PLANT_3
 */
void run_plant(int w_fd_entities, int r_fd_signals, int plant_id){

    srand(getpid());                                                        /* a different seed in each process */
    struct entity plant;
    struct collision_signals signals;
    pid_t projectile_pid = -1;                                              /* -1 if no projectile is in flight */
    pid_t plant_pid = getpid();                                             /* used by the projectile to check its parent */
    int shot_delay=(rand()%PLANT_SHOT_DELAY_RANGE)+PLANT_SHOT_DELAY_MIN;    /* delay before each shot in ms */
    

    init_plant(&plant, plant_id);
    init_collision_signals(&signals);
    
    write_pipe(w_fd_entities,&plant,sizeof(plant));
    
    while(1){
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                            /* pipe closed - end of the round */
        
        if(signals.killed_plant_id==plant_id){                                  /* plant killed by the frog */
            plant.x=HIDE;
            write_pipe(w_fd_entities,&plant,sizeof(plant));
            init_plant(&plant, plant_id);                                       /* new plant at another point */
            napms((rand()%PLANT_RESPAWN_DELAY_RANGE)+PLANT_RESPAWN_DELAY_MIN);  /* random delay before the respawn */
        }

        /* reap the projectile if it has ended */
        if(projectile_pid > 0 && waitpid(projectile_pid, NULL, WNOHANG) != 0)
            projectile_pid = -1;

        if(projectile_pid < 0){                                             /* one projectile at a time */
            projectile_pid=fork();
            /* projectile */
            if(projectile_pid == 0){
                die_with_parent(plant_pid);
                run_projectile(w_fd_entities, r_fd_signals, plant, shot_delay);
            }

            else if(projectile_pid < 0 ){
                perror("fork");
                exit(1);
            }
        }
        write_pipe(w_fd_entities,&plant,sizeof(plant));

        napms(PLANT_UPDATE_DELAY);
    } 
}



/**
 * @brief projectile process - created by the frog or by a plant - ends out of the map or after a hit
 * 
 * @param w_fd_entities write end of the positions pipe
 * @param r_fd_signals read end of the collision signals pipe
 * @param shooter entity that fires
 * @param shot_delay delay before the shot in ms
 */
void run_projectile(int w_fd_entities, int r_fd_signals, struct entity shooter, int shot_delay){

    srand(getpid());                                                        /* a different seed in each process */
    struct entity projectile;
    struct collision_signals signals;
  
    init_projectile(&projectile, shooter);
    init_collision_signals(&signals);

    napms(shot_delay);
    
    while(1) {
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                        /* pipe closed - end of the round */

        /* out of the map or something hit */
        if((projectile.y==HIDE) || (signals.stop_frog_projectile && projectile.id==ID_FROG_PROJECTILE) || (signals.collided_projectile_id == projectile.id)){
            projectile.y=HIDE;
            write_pipe(w_fd_entities,&projectile,sizeof(projectile));
            exit(0);
        }
        else if(projectile.id == ID_FROG_PROJECTILE)                        /* the frog projectile goes up */
	        move_up(&projectile);                                    
        else 
            move_down(&projectile);                                         /* a plant projectile goes down */
        
        write_pipe(w_fd_entities,&projectile,sizeof(projectile));
        napms(PROJECTILE_DELAY);
    }
}



/**
 * @brief timer process
 * 
 * @param w_fd_timer write end of the timer pipe
 */
void run_timer(int w_fd_timer){

    int time_left=ONE_SECOND*ROUND_SECONDS;                                 /* in ms */

    while (time_left>0)
    {
        write_pipe(w_fd_timer,&time_left,sizeof(int));
        napms(ONE_SECOND);
        time_left-=ONE_SECOND;
    }
    write_pipe(w_fd_timer,&time_left,sizeof(int));                          /* 0 - time over */
    exit(0);
}



/**
 * @brief control process - updates positions and collisions - draws the game - ends the round
 * 
 * @param w_fd_signals write end of the collision signals pipe
 * @param w_fd_result write end of the round result pipe
 * @param r_fd_entities read end of the positions pipe
 * @param r_fd_timer read end of the timer pipe
 * @param player_info state of the player
 * @param info_win the info bar
 * @param game_box the game area
 */
void run_control(int w_fd_signals, int w_fd_result, int r_fd_entities, int r_fd_timer, struct game_info *player_info, WINDOW *info_win, WINDOW *game_box){

    struct entity entities[ENTITY_COUNT];
    struct collision_signals signals;

    init_entities(entities);
    init_collision_signals(&signals);

    struct entity received;                                                 /* last position read from the pipe */
    int time_received;                                                      /* last time read from the pipe */
    int outcome=ROUND_RUNNING;                                              /* how the round ended */

    while(outcome==ROUND_RUNNING){
            
        if(read_pipe(r_fd_entities,&received,sizeof(received)))
            update_entities(received, entities);

        if(read_pipe(r_fd_timer,&time_received,sizeof(time_received)))
            player_info->time_left=time_received;

        handle_collisions(entities, &signals, player_info);
           
        draw_frame(info_win, game_box, entities, *player_info, NULL);

        outcome=check_round_end(*player_info, signals);
        
        write_pipe(w_fd_signals,&signals,sizeof(signals));
    }
    
    struct round_result result = { player_info->score, outcome };           /* read by the parent at the end of the round */
    write_pipe(w_fd_result,&result,sizeof(result));
    
    exit(0);
}