#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

#define MAXWIDTH 20
#define MAXHEIGHT 20
#define MINHEIGHT 2
#define MINWIDTH 1

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105,

} Mode;

struct termios original;
struct termios modified;
int curs_row = 2, curs_col = 1;
Mode current_mode = MODE_NORMAL;

int set_term() {

  /* terminal settings - save->copy->change->restore */
  if (tcgetattr(STDIN_FILENO, &original) == -1) {
    perror("txtr: get terminal settings");
    return EXIT_FAILURE;
  }

  modified = original;

  modified.c_lflag &= ~(ICANON | ECHO);
  modified.c_cc[VMIN] = 1;
  modified.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSANOW, &modified) == -1) {
    perror("txtr: set terminal settings");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

int unset_term() {

  /* restore term settings */
  if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
    perror("txtr: restore terminal settings");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
void draw_header() {
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;147;112;219m"); /* MediumPurple background */
  printf("\x1b[2K");                /* Fill the header row */
  printf("\x1b[96m◆  ");            /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
}

void draw_statusbar() {
  printf("\x1b[0m\x1b[21;1H");
  printf("\x1b[48;2;0;0;245m"); // text color
  printf("\x1b[2K");
  printf("\x1b[96m◆  ");
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("row %d  col %d  mode: %c\x1b[0m", curs_row, curs_col, current_mode);
}

void set_cursor(int row, int col) {
  if (row > MAXHEIGHT || row < MINHEIGHT || col > MAXWIDTH || col < MINWIDTH)
    return;

  draw_statusbar();
  printf("\x1b[%d;%dH", curs_row, curs_col);
  fflush(stdout);
}

void movecursorleft(int places) {
  curs_col = curs_col - places > 0 ? curs_col - places : curs_col;
}

void movecursorright(int places) {
  curs_col = curs_col + places <= MAXWIDTH ? curs_col + places : curs_col;
}
void movecursorup(int places) {
  curs_row = curs_row - places > 1 ? curs_row - places : curs_row;
}

void movecursordown(int places) {
  curs_row = curs_row + places <= MAXHEIGHT ? curs_row + places : curs_row;
}
void movecursor(char dir, int places) {
  if (!places)
    return;

  if (dir == 'l')
    movecursorright(places);
  if (dir == 'h')
    movecursorleft(places);
  if (dir == 'k')
    movecursorup(places);
  if (dir == 'j')
    movecursordown(places);

  set_cursor(curs_row, curs_col);
}

void set_mode(Mode mode) {
  current_mode = mode;
  set_cursor(curs_row, curs_col);
}

/* enter alternate screen */
void setscreen() {
  printf("\x1b[?1049h"); /* Enter the alternate screen */
  draw_header();
  draw_statusbar();
  set_cursor(MINHEIGHT, MINWIDTH);
  fflush(stdout);
}
void unsetscreen() {
  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);
}
/* txtr: my very own text editor */
int main(void) {

  if (set_term() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  setscreen();

  // p => proposed
  int c, running = 1;

  while (running && (c = getchar()) != EOF) {
    switch (c) {
    case 'q':
      running = 0;
      break;
    case 'l':
    case 'h':
    case 'j':
    case 'k':
      movecursor(c, 1);
      break;
    case MODE_INSERT:
    case MODE_NORMAL:
      set_mode(c);
      break;
    default:
      break;
    }
  }

  if (unset_term() != EXIT_SUCCESS) {
    unsetscreen();
    return EXIT_FAILURE;
  }

  unsetscreen();
}
