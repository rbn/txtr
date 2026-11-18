#include "buffer.h"
#include "terminal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TERMINAL_COLUMNS 20
#define TERMINAL_ROWS 20
#define START_VIEWPORT_LINE 2
#define START_VIEWPORT_OFFSET 1

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105, // 'i'

} Mode;

size_t cursor_line, cursor_offset; // 0-index
Mode current_mode;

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
         "  line %zu  offset %zu  mode: %c  buff len: %zu "
         "num chrs: %zu line count: %zu\x1b[34;100m\n",
         cursor_line - 1, cursor_offset, current_mode,
         buffer_length(cursor_line - 1), buff_num_chars(cursor_line - 1),
         buffer_line_count());
}

void set_cursor(size_t line, size_t offset) {
  cursor_line = line;
  cursor_offset = offset;
  printf("\x1b[%zu;%zuH", line, offset);
}

void draw_viewport() {
  size_t orig_line = cursor_line;
  size_t orig_offset = cursor_offset;
  set_cursor(START_VIEWPORT_LINE, START_VIEWPORT_OFFSET);
  printf("\x1b[48;2;56;56;56m");    /* background color */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */

  size_t i = 0;
  while (i < buffer_line_count()) {
    printf("%s\x1b[2m0\x1b[0m", buffer_text(i++));

    set_cursor(START_VIEWPORT_LINE + i, START_VIEWPORT_OFFSET);
  }

  set_cursor(orig_line, orig_offset);
  fflush(stdout);
}

void update_screen() {

  if (cursor_line > TERMINAL_ROWS || cursor_offset > TERMINAL_COLUMNS)
    return;

  draw_header();
  draw_statusbar();
  draw_viewport();
  fflush(stdout);
}

void move_cursor_left(int places) {
  if (cursor_offset < 1 || places < 1)
    return;

  cursor_offset = cursor_offset - places;
}

void move_cursor_right(int places) {
  size_t num_chrs = buff_num_chars(cursor_line);
  if (cursor_offset + places <= TERMINAL_COLUMNS &&
      cursor_offset <= num_chrs + 1)
    cursor_offset = cursor_offset + places;
}
void move_cursor_up(int places) {
  cursor_line = cursor_line - places > 1 ? cursor_line - places : cursor_line;
}

void move_cursor_down(int places) {
  if (cursor_line >= buffer_line_count() + 1)
    return;
  cursor_line = cursor_line + places <= TERMINAL_ROWS ? cursor_line + places
                                                      : cursor_line;
}
void move_cursor(char dir, int places) {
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

void move_cursor_xy(int line, int offset) {
  if (line > TERMINAL_ROWS || line < 0 || offset > TERMINAL_COLUMNS ||
      offset < 0)
    return;

  cursor_line = line;
  cursor_offset = offset;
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
void create_window() {
  fputs("\x1b[?1049h", stdout); /* Enter the alternate screen */
}

void close_window() {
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

  if (set_terminal() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  current_mode = MODE_NORMAL;
  create_window();
  set_cursor(1, 1);
  insert_new_line_at(0);
  update_screen();
  set_cursor(2, 1);
  fflush(stdout);
  return EXIT_SUCCESS;
}

int teardown() {
  if (unset_terminal() != EXIT_SUCCESS) {
    close_window();
    return EXIT_FAILURE;
  }

  close_window();
  return EXIT_SUCCESS;
}

/* txtr: my very own text editor */
int main(void) {

  if (startup() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  int c, running = 1;

  while (running && (c = getchar()) != EOF) {
    if (current_mode == MODE_INSERT) {
      if (c == '\x1b')
        set_editor_mode(MODE_NORMAL);
      else if (c == '\b' || c == '\x7f') { // local keyboard mapping issue
        delete_char(cursor_offset - 1, cursor_line - 2);
        move_cursor_left(1);
        update_screen();
      } else if (c == '\n') {
        int next_row_index = split_line(cursor_offset, cursor_line - 2);
        if (next_row_index >= 0) {
          move_cursor_xy(next_row_index, 1); // hdr + idx offset == 2
          update_screen();
        }
      } else if (c >= ' ' && c <= '~') {
        if (insert_char(c, cursor_offset - 1, cursor_line - 2)) {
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
      move_cursor(c, 1);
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
