#ifndef PROCESSES_H
#define PROCESSES_H

#include "game.h"
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/prctl.h>

#define PROCESS_COUNT 14            /* frog + 8 crocodiles + 3 plants + timer + control */


/* result of a round - from the control process to the parent */
struct round_result {
    int score;
    int outcome;                    /* one of the ROUND_ constants or the den reached */
};


/* ----- functions ----- */

/* --- entity processes --- */
void run_frog(int w_fd_entities, int r_fd_signals, int r_fd_carried, WINDOW *keyboard);
void run_crocodile(int w_fd_entities, int w_fd_carried, int r_fd_signals, int lane, int even_direction);
void run_plant(int w_fd_entities, int r_fd_signals, int plant_id);
void run_projectile(int w_fd_entities, int r_fd_signals, struct entity shooter, int shot_delay);
void run_timer(int w_fd_timer);
void run_control(int w_fd_signals, int w_fd_result, int r_fd_entities, int r_fd_timer, struct game_info *player_info, WINDOW *info_win, WINDOW *game_box);


/* --- pipes --- */
bool read_pipe(int fd, void *buffer, size_t size);
void write_pipe(int fd, const void *buffer, size_t size);

#endif
