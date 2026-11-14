// ./txtr 2>| txtr.log
// tail -F txtr.log

#include "buffer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MAXWIDTH 20
#define MAXHEIGHT 20
#define MINHEIGHT 2
#define MINWIDTH 1
#define MAXLINES 20

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105, // 'i'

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
  // \x1b[ ==> escape sequence
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;147;112;219m"); /* MediumPurple background */
  printf("\x1b[2K");                /* Fill the header row */
  printf("\x1b[96m◆  ");            /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
}

void draw_statusbar() {
  printf("\x1b[0m\x1b[21;1H");
  printf("\x1b[48;2;0;0;245m");
  printf("\x1b[2K");
  printf("\x1b[96m◆  ");
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[44m txtr \x1b[34;100m\uE0B0"
         "\x1b[97m [unnamed] \x1b[90;44m\uE0B0");
  printf("\x1b[97m  row %d  col %d  mode: %c  \x1b[90\n", curs_row, curs_col,
         current_mode);
}

void position_cursor(int row, int col) { printf("\x1b[%d;%dH", row, col); }

void draw_viewport() {
  position_cursor(2, 1);
  printf("\x1b[48;2;56;56;56m");    /* MediumPurple background */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("%s\x1b[2m◆\x1b[0m", buffer_text());
  position_cursor(curs_row, curs_col);
  fflush(stdout);
}

void update_screen() {

  if (curs_row > MAXHEIGHT || curs_row < MINHEIGHT || curs_col > MAXWIDTH ||
      curs_col < MINWIDTH)
    return;

  draw_header();
  draw_statusbar();
  draw_viewport();
  position_cursor(curs_row, curs_col);
  printf("\x1b[%d;%dH", curs_row, curs_col);
  fflush(stdout);
}

void move_cursor_left(int places) {
  curs_col = curs_col - places > 0 ? curs_col - places : curs_col;
}

void move_cursor_right(int places) {
  int next_col = curs_col + places;
  int last_col = (int)buffer_length() + 1;

  if (next_col <= last_col)
    curs_col = next_col;
}
void move_cursor_up(int places) {
  curs_row = curs_row - places > 1 ? curs_row - places : curs_row;
}

void move_cursor_down(int places) {
  curs_row = curs_row + places <= MAXHEIGHT ? curs_row + places : curs_row;
}
void movecursor(char dir, int places) {
  if (!places)
    return;

  if (dir == 'l')
    move_cursor_right(places);
  if (dir == 'h')
    move_cursor_left(places);

  update_screen();
}

void set_mode(Mode mode) {
  if (mode == 'n') {
    current_mode = mode;
  }
  if (mode == 'i') {
    current_mode = mode;
  }
  update_screen();
}

/* enter alternate screen */
void set_screen() {
  fputs("\x1b[?1049h", stdout); /* Enter the alternate screen */
}
void unset_screen() {
  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);
}

void startup() {
  set_screen();
  update_screen();
  fflush(stdout);
}

int teardown() {
  if (unset_term() != EXIT_SUCCESS) {
    unset_screen();
    return EXIT_FAILURE;
  }

  unset_screen();
  return EXIT_SUCCESS;
}

/* txtr: my very own text editor */
int main(void) {
  // during dev only - create log
  if (freopen("txtr.log", "w", stderr) == NULL)
    return EXIT_FAILURE;

  // unbuffer stderr so it immed prints to file - for logging during dev
  setvbuf(stderr, NULL, _IONBF, 0);

  if (set_term() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  startup();

  // p => proposed
  int c, running = 1;

  while (running && (c = getchar()) != EOF) {

    if (current_mode == MODE_INSERT) {
      if (c == '\x1b')
        set_mode(MODE_NORMAL);
      else if (c == '\b' || c == '\x7f') { // local keyboard mapping issue
        {
          size_t pos = curs_col - 1;
          delete_char(pos);
          move_cursor_left(1);
          update_screen();
        }
      } else if (c >= ' ' && c <= '~') {
        size_t pos = curs_col - 1;
        insert_char(c, pos);
        move_cursor_right(1);
        update_screen();
      }
      continue;
    }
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
    case '\b':
      delete_char();
      break;
    }
  }

  if (teardown() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}
