#ifndef PROCESSES_H
#define PROCESSES_H

#include "game.h"
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/prctl.h>

#define NUMERO_PROCESSI 14          /*NUMERO DEI PROCESSI FIGLI AVVIATI DALLA PROCEDURA "GESTOREPROCESSI()"*/


/* ----------------- PROCEDURE E FUNZIONI -----------------*/

/* --- PROCESSI ENTITA' ---*/
void rana(int w_fd_coordinate, int r_fd_segnali, int r_fd_trasporto, WINDOW *tastiera);
void coccodrillo(int w_fd_coordinate, int w_fd_trasporto, int r_fd_segnali, int flusso, int direzioneFlussiPari);
void pianta(int w_fd_coordinate, int r_fd_segnali, int idPianta);
void proiettile(int w_fd_coordinate, int r_fd_segnali, struct posizione pos_oggettoPartenza, int intervalloProiettile);
void timerManche(int w_fd_timerManche);
void mancheControl(int w_fd_segnali, int r_fd_coordinate, int r_fd_timerManche, struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox);


/* --- GESTIONE DELLA MANCHE --- */
void gestoreProcessi(struct gameInfo *playerInfo, WINDOW *infoWin, WINDOW *gameBox, WINDOW *tastiera);
void salvaDatiFineManche(struct gameInfo *playerInfo, int statusFineManche);
void caricaDatiFineManche(struct gameInfo *playerInfo);


/* --- PIPE --- */
bool leggiDaPipe(int fd, void *buffer, size_t byte);
void scriviSuPipe(int fd, const void *buffer, size_t byte);

#endif
