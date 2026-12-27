#include "game.h"

/* Terminal settings of the shell, saved before initscr. */
static struct termios shell_mode;
static bool shell_mode_saved;   /* written once, before the handler is installed */

/* Leave the alternate screen, reset the attributes, show the cursor. */
static const char EXIT_SEQUENCES[] = "\033[?1049l\033[0m\033[?25h";


/**
 * @brief Handles SIGINT and SIGTERM: stops the entities, restores the terminal and exits
 *
 * Async-signal-safe calls only: it writes the escape sequences itself, without endwin
 *
 * @param signum The signal received
 */
static void exit_on_signal(int signum) {

  /* Results not checked: the handler exits anyway. */
  stop_entities();
  if (shell_mode_saved)
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &shell_mode);
  /* At -O2 gcc warns about an ignored write even with a (void) cast. */
  ssize_t written = write(STDOUT_FILENO, EXIT_SEQUENCES, sizeof(EXIT_SEQUENCES) - 1);
  (void)written;

  /* 128 + signum: the shell convention for a program ended by a signal. */
  _exit(128 + signum);
}



/**
 * @brief Saves the terminal settings and installs the handler of SIGINT and SIGTERM
 *
 * To be called before initscr, which changes the settings and installs its own handlers
 * for the signals that have none
 */
void install_signal_handler() {

  struct sigaction action;

  shell_mode_saved = (tcgetattr(STDIN_FILENO, &shell_mode) == 0);

  /* Constant, valid arguments: these calls cannot fail. */
  action.sa_handler = exit_on_signal;
  action.sa_flags = 0;
  /* Every signal is blocked while the handler runs. */
  (void)sigfillset(&action.sa_mask);

  (void)sigaction(SIGINT, &action, NULL);
  (void)sigaction(SIGTERM, &action, NULL);
}
