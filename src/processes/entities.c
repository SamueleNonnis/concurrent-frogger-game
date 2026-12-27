#include "processes.h"

/**
 * @brief A crocodile. There are 8 of them, one for each lane
 * 
 * @param w_fd_entities Pipe of the positions, to write
 * @param w_fd_carried Pipe of the carried frog, to write
 * @param r_fd_signals Pipe of the collision signals, to read
 * @param lane The lane, 1 to 8
 * @param even_direction Direction of the even lanes
 */
void run_crocodile(int w_fd_entities, int w_fd_carried, int r_fd_signals, int lane, int even_direction){
    
    srand(getpid());                                                        /* a different seed in each process */
    struct entity crocodile, carried_frog;                                  /* the crocodile, and the frog it carries */
    struct collision_signals signals;
    bool diving=false;                                                      /* true while it dives */
    int i=0, delay;                                                         /* step of the dive, and wait between two moves */

    init_crocodile_delay(&delay, lane);
    init_crocodile(&crocodile, lane, even_direction);
    init_frog(&carried_frog);
    init_collision_signals(&signals);
        
    int crocodile_id=crocodile.id;                                          /* the id it takes back after a blink */
        
    write_pipe(w_fd_entities,&crocodile,sizeof(crocodile));
    
    while(1) {
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                        /* the pipe is closed: the round is over */
            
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
 * @brief Makes a projectile die with the process that created it
 * 
 * @param parent Pid of the creator, read before the fork
 */
static void die_with_parent(pid_t parent){

    /* The projectile is a grandchild of main: the signal handler kills the
       fourteen round processes it has registered and knows nothing about this
       one, which can sit in napms for up to four seconds before its first
       write. PR_SET_PDEATHSIG has the kernel send SIGKILL here the moment the
       process that forked it dies, so no projectile outlives the game.

       The getppid check covers the window between fork and prctl: a parent
       dying in there would leave the request set too late, and nobody would
       ever send that signal.

       prctl is a Linux system call with no POSIX equivalent, so from here on
       the game builds on Linux and nowhere else. */
    (void)prctl(PR_SET_PDEATHSIG, SIGKILL);  /* valid signal: cannot fail */
    if(getppid() != parent)
        _exit(0);
}



/**
 * @brief The frog
 * 
 * @param w_fd_entities Pipe of the positions, to write
 * @param r_fd_signals Pipe of the collision signals, to read
 * @param r_fd_carried Pipe of the carried frog, to read
 * @param keyboard The pad the keys are read from
 */
void run_frog(int w_fd_entities, int r_fd_signals, int r_fd_carried, WINDOW *keyboard){

    struct entity frog, carried_frog;                                       /* the frog, and where a crocodile has carried it */
    struct collision_signals signals;
    
    int key;

    /* pid of the projectile child, or -1 when no projectile is in flight.
       The pid is the state, so no separate status flag is needed. */
    pid_t projectile_pid = -1;
    pid_t frog_pid = getpid();                                              /* the projectile compares it with its parent */

    init_frog(&frog);
    init_frog(&carried_frog);
    init_collision_signals(&signals);
    
    write_pipe(w_fd_entities,&frog,sizeof(frog));

    while(1) {
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                        /* the pipe is closed: the round is over */

        if(signals.carrier_lane>0){                                         /* a crocodile carries the frog */
            if(read_pipe(r_fd_carried,&carried_frog,sizeof(carried_frog)))
                frog.x=carried_frog.x;
        } 
        
        /* wgetch never refreshes a pad, so reading keys draws nothing on the screen. */
        wtimeout(keyboard, 1);
        key = wgetch(keyboard);
        move_frog(&frog, key);
        write_pipe(w_fd_entities,&frog,sizeof(frog));

        /* Reap the projectile child once it has exited, then the frog can fire
           again. waitpid returns 0 while the child is still running, the pid
           when it is reaped, and -1 on error: both non-zero cases mean there is
           no child left to wait for. */
        if(projectile_pid > 0 && waitpid(projectile_pid, NULL, WNOHANG) != 0)
            projectile_pid = -1;

        if(key==SPACE && projectile_pid < 0){                               /* one projectile at a time */
            projectile_pid=fork();
            /* the projectile */
            if(projectile_pid == 0){
                die_with_parent(frog_pid);
                run_projectile(w_fd_entities, r_fd_signals, frog, 0);       /* the frog fires at once */
            }

            else if(projectile_pid < 0 ){
                perror("Errore nell'esecuzione della fork.");
                exit(1);
            }
        }
    }
}



/**
 * @brief A plant. There are 3 of them
 * 
 * @param w_fd_entities Pipe of the positions, to write
 * @param r_fd_signals Pipe of the collision signals, to read
 * @param plant_id From ID_PLANT_1 to ID_PLANT_3
 */
void run_plant(int w_fd_entities, int r_fd_signals, int plant_id){

    srand(getpid());                                                        /* a different seed in each process */
    struct entity plant;
    struct collision_signals signals;
    /* pid of the projectile child, or -1 when no projectile is in flight.
       The pid is the state, so no separate status flag is needed. */
    pid_t projectile_pid = -1;
    pid_t plant_pid = getpid();                                             /* the projectile compares it with its parent */
    int shot_delay=(rand()%PLANT_SHOT_DELAY_RANGE)+PLANT_SHOT_DELAY_MIN;    /* wait before each shot, in milliseconds */
    

    init_plant(&plant, plant_id);
    init_collision_signals(&signals);
    
    write_pipe(w_fd_entities,&plant,sizeof(plant));
    
    while(1){
        if(!read_pipe(r_fd_signals,&signals,sizeof(signals)))
            exit(0);                                                            /* the pipe is closed: the round is over */
        
        if(signals.killed_plant_id==plant_id){                                  /* the frog has killed this plant */
            plant.x=HIDE;
            write_pipe(w_fd_entities,&plant,sizeof(plant));
            init_plant(&plant, plant_id);                                       /* the next plant, at another point */
            napms((rand()%PLANT_RESPAWN_DELAY_RANGE)+PLANT_RESPAWN_DELAY_MIN);  /* random wait before it shows up */
        }

        /* Reap the projectile child once it has exited, then the plant can fire
           again. See the same block in run_frog() for why the test is != 0. */
        if(projectile_pid > 0 && waitpid(projectile_pid, NULL, WNOHANG) != 0)
            projectile_pid = -1;

        if(projectile_pid < 0){                                             /* one projectile at a time */
            projectile_pid=fork();
            /* the projectile */
            if(projectile_pid == 0){
                die_with_parent(plant_pid);
                run_projectile(w_fd_entities, r_fd_signals, plant, shot_delay);
            }

            else if(projectile_pid < 0 ){
                perror("Errore nell'esecuzione della fork.");
                exit(1);
            }
        }
        write_pipe(w_fd_entities,&plant,sizeof(plant));

        napms(PLANT_UPDATE_DELAY);
    } 
}



/**
 * @brief A projectile, created by the frog or by a plant. It ends when it leaves the map or hits something
 * 
 * @param w_fd_entities Pipe of the positions, to write
 * @param r_fd_signals Pipe of the collision signals, to read
 * @param shooter The entity that fires
 * @param shot_delay Wait before the shot, in milliseconds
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
            exit(0);                                                        /* the pipe is closed: the round is over */

        /* out of the map, or it has hit something */
        if((projectile.y==HIDE) || (signals.stop_frog_projectile && projectile.id==ID_FROG_PROJECTILE) || (signals.collided_projectile_id == projectile.id)){
            projectile.y=HIDE;
            write_pipe(w_fd_entities,&projectile,sizeof(projectile));
            exit(0);
        }
        else if(projectile.id == ID_FROG_PROJECTILE)                        /* the frog's goes up */
	        move_up(&projectile);                                    
        else 
            move_down(&projectile);                                         /* a plant's goes down */
        
        write_pipe(w_fd_entities,&projectile,sizeof(projectile));
        napms(PROJECTILE_DELAY);
    }
}



/**
 * @brief The timer of the round
 * 
 * @param w_fd_timer Pipe of the time left, to write
 */
void run_timer(int w_fd_timer){

    int time_left=ONE_SECOND*ROUND_SECONDS;                                 /* milliseconds */

    while (time_left>0)
    {
        write_pipe(w_fd_timer,&time_left,sizeof(int));
        napms(ONE_SECOND);
        time_left-=ONE_SECOND;
    }
    write_pipe(w_fd_timer,&time_left,sizeof(int));                          /* 0: the time is over */
    exit(0);
}



/**
 * @brief The control process: keeps the positions, finds the collisions, draws, and ends the round
 * 
 * @param w_fd_signals Pipe of the collision signals, to write
 * @param r_fd_entities Pipe of the positions, to read
 * @param r_fd_timer Pipe of the time left, to read
 * @param player_info State of the player
 * @param info_win The info bar
 * @param game_box The game area
 */
void run_control(int w_fd_signals, int r_fd_entities, int r_fd_timer, struct game_info *player_info, WINDOW *info_win, WINDOW *game_box){

    struct entity entities[ENTITY_COUNT];
    struct collision_signals signals;

    init_entities(entities);
    init_collision_signals(&signals);

    struct entity received;                                                 /* the last position read from the pipe */
    int time_received;                                                      /* the last time read from the pipe */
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
    
    save_round_data(player_info, outcome);                                  /* the parent reads them when this process has ended */
    
    exit(0);
}