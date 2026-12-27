#include "game.h"

/* The terminal as the shell handed it over, taken before initscr(). */
static struct termios modoShell;
static bool modoShellSalvato;   /* written once, before the handler is installed */

/* Cursor back on, attributes cleared, alternate screen left: the visible part
   of what endwin() emits. They are written by hand because a handler may only
   call async-signal-safe functions, and terminfo goes through stdio. A terminal
   that does not know these sequences ignores them, and the part that decides
   whether the shell is usable again is tcsetattr, which is on the safe list. */
static const char SEQUENZE_USCITA[] = "\033[?1049l\033[0m\033[?25h";


/**
 * @brief Handles SIGINT and SIGTERM: stops the entities, restores the terminal and exits
 *
 * @param segnale The signal received
 */
static void terminaSuSegnale(int segnale) {

  /* No result is checked: the handler exits right after, whatever happens. */
  stop_entities();
  if (modoShellSalvato)
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &modoShell);
  /* At -O2 gcc warns about an ignored write even with a (void) cast. */
  ssize_t written = write(STDOUT_FILENO, SEQUENZE_USCITA, sizeof(SEQUENZE_USCITA) - 1);
  (void)written;

  /* 128 + segnale is the shell convention for "died because of this signal",
     and it says the exit was deliberate: the ncurses handler this one replaces
     exits with 1, which is what a failed run looks like. */
  _exit(128 + segnale);
}



/**
 * @brief Installs the handler of SIGINT and SIGTERM. To be called before initscr()
 */
void installaGestoreSegnali() {

  struct sigaction azione;

  /* Before initscr() for two reasons. The terminal has to be photographed while
     it still has the settings the shell will want back. And ncurses installs
     handlers for SIGINT and SIGTERM of its own, but only where it finds the
     default disposition, so whoever gets there first stays: those handlers do
     restore the terminal, but they know nothing about child processes, and they
     exit with 1, which reads as a failed run. */
  modoShellSalvato = (tcgetattr(STDIN_FILENO, &modoShell) == 0);

  /* Constant, valid arguments: these calls cannot fail. */
  azione.sa_handler = terminaSuSegnale;
  azione.sa_flags = 0;
  /* Every signal blocked while the handler runs: it never returns, so a second
     signal arriving in the middle would only interrupt the cleanup. */
  (void)sigfillset(&azione.sa_mask);

  (void)sigaction(SIGINT, &azione, NULL);
  (void)sigaction(SIGTERM, &azione, NULL);
}
