#include "ui.h"
#include "buffer.h"
#include "debug.h"
#include <stdio.h>

// Terminal rows are 1-based, and row 1 is reserved for the header.
size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + TEXT_COLUMN; }

size_t get_viewport_line(size_t line) { return line + 1; }

size_t get_viewport_offset(size_t offset) { return offset + 1; }

void set_term_cursor(size_t term_line, size_t term_offset) {
  printf("\x1b[%zu;%zuH", term_line, term_offset);
}

static void draw_header(void) {
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;56;56;56m");    /* background color */
  printf("\x1b[2K");                /* Fill the header row */
  printf("\x1b[96m◆  ");            /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
}

static void draw_viewport(void) {
  size_t count = buffer_line_count();

  for (size_t i = 0; i < VIEWPORT_ROWS; ++i) {
    set_term_cursor(translate_line_to_term(i), LINE_NUMBER_COLUMN);

    /* Clear the row using the default background. */
    printf("\x1b[0m\x1b[48;2;0;0;245m\x1b[2K");
    /* Seven-column blue gutter. Text starts at column 8. */
    printf("\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m");
    printf(" %3zu   ", get_viewport_line(i));

    printf("\x1b[0m\x1b[38;2;245;245;245m");
    printf("\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m");
    if (i < count)
      printf("%s\x1b[0m", buffer_text(i));

    printf("\x1b[0m");
  }
}

static void draw_statusbar(size_t cursor_line, size_t cursor_offset, char mode,
                           const char *path, const char *message) {
  printf("\x1b[0m\x1b[%zu;1H", translate_line_to_term(VIEWPORT_ROWS));
  printf("\x1b[48;2;0;0;245m");
  printf("\x1b[2K");
  printf("\x1b[96m◆  ");
  printf("\x1b[38;2;245;245;245m");
  printf("\x1b[44m txtr \x1b[34;100m\uE0B0"
         "\x1b[97m %s \x1b[90;48;2;0;0;245m\uE0B0",
         path);
  printf("\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m"
         "  line %zu  offset %zu  mode: %c  buff len: %zu "
         "line count: %zu\x1b[34;100m\n",
         get_viewport_line(cursor_line), get_viewport_offset(cursor_offset),
         mode, buffer_length(cursor_line), buffer_line_count());

  printf("\x1b[%zu;1H"
         "\x1b[48;2;0;0;245m"
         "\x1b[38;2;245;245;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 1);

  printf("start gap %zu  end gap %zu cursor_line %zu cursor_offset %zu \x1b[0m",
         buffer_start_gap(cursor_line), buffer_end_gap(cursor_line),
         cursor_line, cursor_offset);

  printf("\x1b[%zu;1H"
         "\x1b[48;2;10;10;245m"
         "\x1b[38;2;245;240;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 2);

  printf("%s\n\x1b[0m", message);
}

void ui_draw(size_t cursor_line, size_t cursor_offset, char mode,
             const char *path, const char *message) {
  if (cursor_line >= buffer_line_count() ||
      cursor_offset > buffer_length(cursor_line))
    return;

  draw_header();
  draw_viewport();
  draw_statusbar(cursor_line, cursor_offset, mode, path, message);
  debug_draw(translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS,
             cursor_line, cursor_offset);
  set_term_cursor(translate_line_to_term(cursor_line),
                  translate_offset_to_term(cursor_offset));
  fflush(stdout);
}
