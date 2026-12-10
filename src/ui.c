#include "ui.h"
#include "buffer.h"
#include "debug.h"
#include <stdio.h>

// Terminal rows are 1-based, and row 1 is reserved for the header.
size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + TEXT_COLUMN; }

size_t get_viewport_line(size_t line) { return line + 1; }

size_t get_viewport_offset(size_t offset) { return offset + 1; }

static void set_bg(int r, int g, int b) {
  printf("\x1b[48;2;%d;%d;%dm", r, g, b);
}

static void set_fg(int r, int g, int b) {
  printf("\x1b[38;2;%d;%d;%dm", r, g, b);
}

static void reset_style(void) { printf("\x1b[0m"); }

static void clear_line(void) { printf("\x1b[2K"); }

void set_term_cursor(size_t term_line, size_t term_offset) {
  printf("\x1b[%zu;%zuH", term_line, term_offset);
}

static void draw_header(void) {
  reset_style();
  printf("\x1b[2J\x1b[H"); /* Clear screen and move home */
  set_bg(56, 56, 56);
  clear_line();
  printf("\x1b[96m◆  "); /* Cyan diamond */
  set_fg(245, 245, 245);
  printf("\x1b[1;3mtxtr  "); /* Bold italic title */
  reset_style();
}

static void draw_viewport(void) {
  size_t count = buffer_line_count();

  for (size_t i = 0; i < VIEWPORT_ROWS; ++i) {
    set_term_cursor(translate_line_to_term(i), LINE_NUMBER_COLUMN);

    reset_style();
    set_bg(0, 0, 245);
    clear_line();

    /* Seven-column blue gutter. Text starts at column 8. */
    set_fg(245, 245, 245);
    printf(" %3zu   ", get_viewport_line(i));

    if (i < count)
      printf("%s", buffer_text(i));

    reset_style();
  }
}

static void draw_statusbar(size_t cursor_line, size_t cursor_offset, char mode,
                           const char *path, const char *message) {
  reset_style();
  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS), 1);
  set_bg(0, 0, 245);
  clear_line();
  printf("\x1b[96m◆  ");
  set_fg(245, 245, 245);
  printf("\x1b[44m txtr \x1b[34;100m\uE0B0"
         "\x1b[97m %s \x1b[90;48;2;0;0;245m\uE0B0",
         path);
  set_bg(0, 0, 245);
  set_fg(245, 245, 245);
  printf("  line %zu  offset %zu  mode: %c  buff len: %zu "
         "line count: %zu\x1b[34;100m\n",
         get_viewport_line(cursor_line), get_viewport_offset(cursor_offset),
         mode, buffer_length(cursor_line), buffer_line_count());

  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS) + 1, 1);
  set_bg(0, 0, 245);
  set_fg(245, 245, 245);
  clear_line();
  printf("start gap %zu  end gap %zu cursor_line %zu cursor_offset %zu ",
         buffer_start_gap(cursor_line), buffer_end_gap(cursor_line),
         cursor_line, cursor_offset);
  reset_style();

  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS) + 2, 1);
  set_bg(10, 10, 245);
  set_fg(245, 240, 245);
  clear_line();
  printf("%s\n", message);
  reset_style();
}

void ui_draw(size_t cursor_line, size_t cursor_offset, char mode,
             const char *buffer_display_name, const char *message) {
  if (cursor_line >= buffer_line_count() ||
      cursor_offset > buffer_length(cursor_line))
    return;

  draw_header();
  draw_viewport();
  draw_statusbar(cursor_line, cursor_offset, mode, buffer_display_name,
                 message);
  debug_draw(translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS,
             cursor_line, cursor_offset);
  set_term_cursor(translate_line_to_term(cursor_line),
                  translate_offset_to_term(cursor_offset));
  fflush(stdout);
}
