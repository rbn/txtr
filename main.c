// ./txtr 2>| txtr.log
// tail -F txtr.log

#include "buffer.h"
#include "terminal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAXWIDTH 40
#define MAXHEIGHT 40
#define MINHEIGHT 2
#define MINWIDTH 1
#define START_ROW 2
#define START_COL 1

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105, // 'i'

} Mode;

size_t curs_row = 2, curs_col = 1;
Mode current_mode = MODE_NORMAL;

void draw_header() {
  // \x1b[ ==> escape sequence
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;147;112;219m"); /* background */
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
         "\x1b[97m [unnamed] \x1b[90;48;2;0;0;245m\uE0B0");
  printf("\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m"
         "  row %zu  col %zu  mode: %c  \x1b[34;100m\n",
         curs_row, curs_col, current_mode);
}

void position_cursor(int row, int col) { printf("\x1b[%d;%dH", row, col); }

void draw_viewport() {
  position_cursor(START_ROW, START_COL);
  printf("\x1b[48;2;56;56;56m");    /* background color */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */

  size_t i = 0;
  while (i < buffer_line_count()) {
    printf("%s\x1b[2m◆\x1b[0m", buffer_text(i++));
    position_cursor(START_ROW + i, START_COL);
  }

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
  printf("\x1b[%zu;%zuH", curs_row, curs_col);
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
  if (curs_row >= buffer_line_count() + 1)
    return;
  curs_row = curs_row + places <= MAXHEIGHT ? curs_row + places : curs_row;
}
void movecursor(char dir, int places) {
  if (!places)
    return;

  if (dir == 'l')
    move_cursor_right(places);
  if (dir == 'h')
    move_cursor_left(places);
  if (dir == 'j')
    move_cursor_down(places);
  if (dir == 'k')
    move_cursor_up(places);
  update_screen();
}

void move_cursor_xy(int row, int col) {
  if (row > MAXHEIGHT || row < MINHEIGHT || col > MAXWIDTH || col < MINWIDTH)
    return;

  curs_row = row;
  curs_col = col;
}
void set_editor_mode(Mode mode) {
  if (mode == 'n') {
    current_mode = mode;
  }
  if (mode == 'i') {
    current_mode = mode;
  }
  update_screen();
}

/* enter alternate screen */
void enter_interface() {
  fputs("\x1b[?1049h", stdout); /* Enter the alternate screen */
}

void exit_interface() {
  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);
}

int startup() {
  // during dev only - create log
  if (freopen("txtr.log", "w", stderr) == NULL)
    return EXIT_FAILURE;

  // unbuffer stderr so it immed prints to file - for logging during dev
  setvbuf(stderr, NULL, _IONBF, 0);

  enter_interface();
  insert_new_line_at(0);
  update_screen();
  fflush(stdout);
  return EXIT_SUCCESS;
}

int teardown() {
  if (unset_terminal() != EXIT_SUCCESS) {
    exit_interface();
    return EXIT_FAILURE;
  }

  exit_interface();
  return EXIT_SUCCESS;
}

/* txtr: my very own text editor */
int main(void) {

  if (set_terminal() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  if (startup() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  // p => proposed
  int c, running = 1;

  while (running && (c = getchar()) != EOF) {
    size_t pos = curs_col - 1;

    if (current_mode == MODE_INSERT) {
      if (c == '\x1b')
        set_editor_mode(MODE_NORMAL);
      else if (c == '\b' || c == '\x7f') { // local keyboard mapping issue
        delete_char(pos);
        move_cursor_left(1);
        update_screen();
      } else if (c == '\n') {
        size_t next_row_index = split_line(pos);
        move_cursor_xy(next_row_index + 2, 1); // hdr + idx offset == 2
        update_screen();
      } else if (c >= ' ' && c <= '~') {
        if (insert_char(c, pos)) {
          move_cursor_right(1);
          update_screen();
        }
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
      set_editor_mode(c);
      break;
    }
  }

  if (teardown() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}
