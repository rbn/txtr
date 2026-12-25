#include "terminal.h"
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

struct termios original;
struct termios modified;

int set_terminal(void) {

  /* terminal settings - save->copy->change->restore */
  if (tcgetattr(STDIN_FILENO, &original) == -1) {
    perror("txtr: get terminal settings");
    return EXIT_FAILURE;
  }

  modified = original;
  modified.c_lflag &= ~(ICANON | ECHO | ISIG);
  modified.c_cc[VMIN] = 1;
  modified.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSANOW, &modified) == -1) {
    perror("txtr: set terminal settings");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

/* enter alternate screen */
static void create_window(void) { fputs("\x1b[?1049h\x1b[2J\x1b[H", stdout); }

static void close_window(void) {
  printf("x1b[?25h");
  printf("\x1b[?1049l");
  fflush(stdout);
}

int terminal_init(void) {
  if (set_terminal() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  create_window();
  return EXIT_SUCCESS;
}

int terminal_cleanup(void) {
  if (unset_terminal() != EXIT_SUCCESS) {
    close_window();
    return EXIT_FAILURE;
  }
  close_window();
  return EXIT_SUCCESS;
}

int unset_terminal(void) {

  /* restore term settings */
  if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
    perror("txtr: restore terminal settings");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
