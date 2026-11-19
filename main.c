#include "buffer.h"
#include "terminal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define VIEWPORT_COLUMNS 20
#define VIEWPORT_ROWS 20
#define START_VIEWPORT_LINE 2
#define START_VIEWPORT_OFFSET 1

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105, // 'i'
} Mode;

size_t cursor_line, cursor_offset; // origin: {0,0}
Mode current_mode;

size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + 1; }

size_t get_ui_cursor_line() { return cursor_line + 1; }

size_t get_ui_cursor_offset() { return cursor_offset + 1; }

void set_cursor(size_t line, size_t offset) {
  cursor_line = line;
  cursor_offset = offset;
}

void set_term_cursor(size_t term_line, size_t term_offset) {
  printf("\x1b[%zu;%zuH", term_line, term_offset);
}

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
         "line count: %zu\x1b[34;100m\n",
         get_ui_cursor_line(), get_ui_cursor_offset(), current_mode,
         buffer_length(cursor_line), buffer_line_count());
}

void draw_viewport() {
  set_term_cursor(START_VIEWPORT_LINE, START_VIEWPORT_OFFSET);
  printf("\x1b[48;2;56;56;56m");    /* background color */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */

  size_t i = 0;
  while (i < buffer_line_count()) {
    printf("%s\x1b[2m0\x1b[0m", buffer_text(i++));
    set_term_cursor(START_VIEWPORT_LINE + i, START_VIEWPORT_OFFSET);
  }
}

void draw_screen() {

  if (cursor_line > VIEWPORT_ROWS || cursor_offset > VIEWPORT_COLUMNS)
    return;

  draw_header();
  draw_statusbar();
  draw_viewport();
  set_term_cursor(translate_line_to_term(cursor_line),
                  translate_offset_to_term(cursor_offset));
  fflush(stdout);
}

void move_cursor_left() {
  if (cursor_offset < 1)
    return;

  cursor_offset -= 1;
}

void move_cursor_right() {
  size_t len = buffer_length(cursor_line);
  if (cursor_offset + 1 < VIEWPORT_COLUMNS && cursor_offset <= len + 1)
    cursor_offset += 1;
}
void move_cursor_up() {
  cursor_line = cursor_line >= 1 ? cursor_line - 1 : cursor_line;
}

void move_cursor_down() {
  if (cursor_line >= buffer_line_count())
    return;
  cursor_line =
      cursor_line + 1 <= VIEWPORT_ROWS ? cursor_line + 1 : cursor_line;
}
void move_cursor(char dir) {
  if (!places)
    return;

  if (dir == 'l')
    move_cursor_right();
  if (dir == 'h')
    move_cursor_left();
  if (dir == 'j')
    move_cursor_down();
  if (dir == 'k')
    move_cursor_up();
  draw_screen();
}

void move_cursor_xy(int line, int offset) {
  if (line > VIEWPORT_ROWS || line < 0 || offset > VIEWPORT_COLUMNS ||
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
  draw_screen();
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
  insert_new_line_at(0);
  set_cursor(0, 0);
  set_term_cursor(translate_line_to_term(cursor_offset),
                  translate_offset_to_term(cursor_line));
  draw_screen();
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
      if (c == '\x1b') {
        set_editor_mode(MODE_NORMAL);
      } else if (c == '\b' || c == '\x7f') { // local keyboard mapping issue
        delete_char(cursor_offset, cursor_line);
        move_cursor_left();
        draw_screen();
      } else if (c == '\n') {
        int next_row_index = split_line(cursor_offset, cursor_line);
        if (next_row_index >= 0) {
          move_cursor_xy(next_row_index, 0);
          draw_screen();
        }
      } else if (c >= ' ' && c <= '~') {
        if (insert_char(c, cursor_offset, cursor_line)) {
          move_cursor_right();
          draw_screen();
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
      move_cursor(c);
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
