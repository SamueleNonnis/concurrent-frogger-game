/* Shared by the process version and the thread version. */
#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <curses.h>
#include <time.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <termios.h>

/* Return values not checked on purpose: ncurses calls whose failure only changes
   the drawing, memset, sleep in the pause loops, and initscr, which exits on error. */


/* --- Screen --- */
#define MAXY 43                     /* rows of the screen */
#define MAXX 132                    /* columns of the screen */
#define Y_PLAYGROUND 38             /* rows of the game area */
#define X_PLAYGROUND 131            /* columns of the game area */
#define SPRITE_HEIGHT 3             /* rows of a frog or crocodile sprite */
#define FROG_WIDTH 5                /* columns of the frog sprite */
#define CROCODILE_WIDTH 15          /* columns of a crocodile sprite */
#define LIFE_WIDTH 2                /* columns of the sprite of a life */
#define CUSTOM_BROWN 10             /* number of the custom color */


/* --- Movement --- */
#define STEP_Y 3                    /* vertical step */
#define STEP_X 5                    /* horizontal step */
#define PROJECTILE_STEP_Y 1         /* vertical step of a projectile */
#define DIRECTION_RIGHT 1
#define DIRECTION_LEFT 2


/* --- Positions --- */
#define DEN_Y 2                     /* row of all the dens */
#define DEN_1_X1 11                 /* the two columns of the frog inside each den */
#define DEN_1_X2 16
#define DEN_2_X1 36
#define DEN_2_X2 41
#define DEN_3_X1 61
#define DEN_3_X2 66
#define DEN_4_X1 86
#define DEN_4_X2 91
#define DEN_5_X1 111
#define DEN_5_X2 116
#define FROG_START_X 61                 /* starting column of the frog */
#define FROG_START_Y 35                 /* starting row of the frog */
#define CROCODILE_START_GOING_LEFT 116  /* starting column of a crocodile going left */
#define CROCODILE_START_GOING_RIGHT 1   /* starting column of a crocodile going right */
#define FIRST_LANE_Y 32                 /* row of lane 1, the closest to the start */
#define LAST_LANE_Y 11                  /* row of lane 8, the closest to the dens */
#define LEFT_BORDER 0


/* --- Keys --- */
#define ARROW_UP 65                     /* arrows: last byte of the escape sequence, from ESC [ A to ESC [ D */
#define ARROW_DOWN 66
#define ARROW_LEFT 68
#define ARROW_RIGHT 67
#define SPACE 32                        /* space bar */
#define QUIT 113                        /* 'q' */


/* --- Logic --- */
#define ENTITY_COUNT 16                 /* entities on the map: frog, 4 projectiles, 3 plants, 8 crocodiles */
#define FIRST_LANE 1
#define LAST_LANE 8
#define GOOD 1                          /* type of a good crocodile */
#define ENEMY 2                         /* type of an enemy crocodile */
#define INIT_VAL -100                   /* a signal or a position not set yet */
#define HIDE -1                         /* coordinate of a hidden projectile or plant */
#define ENEMY_PROBABILITY 20            /* chance that a crocodile is an enemy, percent */

/* How a round ends. From 1 to 5 it is the den the frog has reached. */
#define ROUND_RUNNING -1
#define ROUND_TIME_OVER 0
#define ROUND_FROG_DEAD 6


/* --- Waits, in milliseconds --- */
#define DIVE_DELAY 100                  /* one blink of a diving crocodile */

#define CROCODILE_DELAY_RANGE_1 600     /* between two moves in lanes 1 and 8: width of the random range */
#define CROCODILE_DELAY_MIN_1 450       /* between two moves in lanes 1 and 8: shortest wait */

#define CROCODILE_DELAY_RANGE_2 550     /* between two moves in lanes 2 and 7: width of the random range */
#define CROCODILE_DELAY_MIN_2 350       /* between two moves in lanes 2 and 7: shortest wait */

#define CROCODILE_DELAY_RANGE_3 450     /* between two moves in lanes 3 and 6: width of the random range */
#define CROCODILE_DELAY_MIN_3 250       /* between two moves in lanes 3 and 6: shortest wait */

#define CROCODILE_DELAY_RANGE_4 350     /* between two moves in lanes 4 and 5: width of the random range */
#define CROCODILE_DELAY_MIN_4 150       /* between two moves in lanes 4 and 5: shortest wait */

#define PROJECTILE_DELAY 100            /* between two moves of a projectile */
#define PLANT_SHOT_DELAY_RANGE 3501     /* before a plant fires: width of the random range */
#define PLANT_SHOT_DELAY_MIN 500        /* before a plant fires: shortest wait */

#define PLANT_UPDATE_DELAY 300          /* between two updates of a plant */
#define PLANT_RESPAWN_DELAY_RANGE 1001  /* before a killed plant is back: width of the random range */
#define PLANT_RESPAWN_DELAY_MIN 200     /* before a killed plant is back: shortest wait */

#define ROUND_END_DELAY 700             /* end of round screen */
#define GAME_END_DELAY 3000             /* end of game screen */


/* --- Player --- */
#define ONE_SECOND 1000                 /* one second, in milliseconds */
#define INITIAL_LIVES 5                 /* lives at the start */
#define DEN_COUNT 5                     /* dens to reach */
#define ROUND_SECONDS 50                /* length of a round, in seconds */
#define INITIAL_SCORE 0                 /* score at the start */


/* --- Entity ids --- */
#define ID_FROG -1
#define ID_GOOD_RIGHT 1
#define ID_GOOD_LEFT 2
#define ID_ENEMY_RIGHT 3
#define ID_ENEMY_LEFT 4
#define ID_PLANT_1 11
#define ID_PLANT_2 12
#define ID_PLANT_3 13
#define ID_FROG_PROJECTILE -21
#define ID_PLANT_PROJECTILE_1 21
#define ID_PLANT_PROJECTILE_2 22
#define ID_PLANT_PROJECTILE_3 23
#define ID_BLANK 100
#define DROWN_FROG 200              /* a crocodile under water: the frog on it drowns */


/* --- Data structures --- */
/* An entity on the map: frog, crocodile, plant or projectile. */
struct entity {
    int id;                 /* one of the ID_ constants */
    int x;
    int y;
    int direction;          /* DIRECTION_RIGHT or DIRECTION_LEFT */
    int type;               /* GOOD or ENEMY, crocodiles only */
    int dive_x;             /* column where an enemy crocodile dives, random */
};
 

/* Why the round ended. */
struct round_end {
    bool time_over;  
    bool frog_dead;
    bool den_reached;
    int den_id;
};


/* The state of the player. */
struct game_info {
    int lives;
    int dens_left;
    int time_left;          /* milliseconds left in the round */
    int score;

    int closed_dens[5];     /* 1 for a den already reached */

    struct round_end round_end; /* why the last round ended */
};


/* The collision signals. run_control writes them, the entities get a copy. */
struct collision_signals {
    int carrier_lane;                   /* lane of the crocodile carrying the frog, -1 for none */
    int carried_frog_x;                 /* column of the frog while it is carried */
    bool stop_frog_projectile;          /* the frog's projectile has hit something */
    bool frog_dead;                     /* the frog is dead, for any reason */

    int hit_enemy_lane;                 /* lane of the enemy crocodile hit by the frog */
    int killed_plant_id;                /* plant hit by the frog */

    int collided_projectile_id;         /* plant projectile that has hit something */

    int den_id;                         /* den the frog is in, -1 for none */
    bool progress_awarded[15];          /* points already given: 0 to 7 for the lanes, 8 to 10 for the time */
};


/* An optional line of the info bar: its text and its color pair. */
struct notice {
    const char *text;
    int color;
};


/* --- Sprites --- */
extern char welcome_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char defeat_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char victory_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char frog_dead_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char time_over_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char den_reached_screen[Y_PLAYGROUND][X_PLAYGROUND];
extern char life_sprite[LIFE_WIDTH + 1];


/* ----- Functions ----- */

/* --- Drawing --- */
void draw_game_end(WINDOW* window, struct game_info player_info);
void draw_round_end(WINDOW* info_win, WINDOW* game_box, struct game_info player_info);
void draw_frame(WINDOW* info_win, WINDOW* game_box, struct entity entities[ENTITY_COUNT], struct game_info player_info, const struct notice *notice);
void restore_windows(WINDOW* info_win, WINDOW* game_box);
void draw_sprite(WINDOW* window, struct entity entity);
void draw_background(WINDOW* window, char *background, int closed_dens[5]);
void draw_info(WINDOW* window, struct game_info player_info, const struct notice *notice);
void init_colors();


/* --- Movement --- */
void move_up(struct entity *entity);
void move_down(struct entity *entity);
void move_right(struct entity *entity);
void move_left(struct entity *entity);
void move_frog(struct entity *entity, int key);
void move_crocodile(struct entity *crocodile);


/* --- Entities --- */
void init_frog(struct entity *frog);
void init_projectile(struct entity *projectile, struct entity shooter);
void init_plant(struct entity *plant, int id);
void init_crocodile(struct entity *crocodile, int lane, int even_direction);
void init_crocodile_delay(int *delay, int lane);
void set_crocodile_type(struct entity *crocodile);
void convert_crocodile(struct entity *crocodile, int *crocodile_id);
bool dive_crocodile(int delay, int *i, struct entity *crocodile, int *crocodile_id);


/* --- Collisions --- */
bool is_on_crocodile(struct entity crocodile, struct entity frog);
int find_den(struct entity frog);


/* --- Round --- */
void init_entities(struct entity entities[ENTITY_COUNT]);
void init_collision_signals(struct collision_signals *signals);
void update_entities(struct entity moved, struct entity entities[ENTITY_COUNT]);
void handle_collisions(struct entity entities[ENTITY_COUNT], struct collision_signals *signals, struct game_info *player_info);
int check_round_end(struct game_info player_info, struct collision_signals signals);
void set_round_outcome(struct round_end *round_end, int outcome);


/* --- Game --- */
void install_signal_handler();
void init_player_info(struct game_info *player_info);
void init_round_end(struct round_end *round_end);
bool is_game_over(struct game_info player_info);
void update_lives_and_dens(struct game_info *player_info);


/* --- Written by each version --- */
void run_round(struct game_info *player_info, WINDOW *info_win, WINDOW *game_box);
void stop_entities(void);

#endif
