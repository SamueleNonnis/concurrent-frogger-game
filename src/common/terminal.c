#include "game.h"

/* shell terminal settings - saved before initscr */
static struct termios shell_mode;
static bool shell_mode_saved;   /* written once before the handler is installed */

/* leave the alternate screen - reset the attributes - show the cursor */
static const char EXIT_SEQUENCES[] = "\033[?1049l\033[0m\033[?25h";


/**
 * @brief handles SIGINT and SIGTERM - stops the entities - restores the terminal - exits
 *
 * only async-signal-safe calls - endwin is not allowed here
 *
 * @param signum the signal received
 */
static void exit_on_signal(int signum) {

  /* results not checked - the handler exits anyway */
  stop_entities();
  if (shell_mode_saved)
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &shell_mode);
  /* gcc warns about an ignored write at -O2 even with a void cast */
  ssize_t written = write(STDOUT_FILENO, EXIT_SEQUENCES, sizeof(EXIT_SEQUENCES) - 1);
  (void)written;

  /* 128 + signum - shell convention for a program ended by a signal */
  _exit(128 + signum);
}



/**
 * @brief saves the terminal settings and installs the handler of SIGINT and SIGTERM
 *
 * called before initscr - ncurses changes the settings and installs its own handlers
 */
void install_signal_handler() {

  struct sigaction action;

  shell_mode_saved = (tcgetattr(STDIN_FILENO, &shell_mode) == 0);

  /* constant arguments - these calls cannot fail */
  action.sa_handler = exit_on_signal;
  action.sa_flags = 0;
  /* all signals blocked while the handler runs */
  (void)sigfillset(&action.sa_mask);

  (void)sigaction(SIGINT, &action, NULL);
  (void)sigaction(SIGTERM, &action, NULL);
}
