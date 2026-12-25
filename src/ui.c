#include "ui.h"
#include "buffer.h"
#include "debug.h"
#include "theme.h"
#include <stdio.h>

// Terminal rows are 1-based, and row 1 is reserved for the header.
size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + TEXT_COLUMN; }

size_t get_viewport_line(size_t line) { return line + 1; }

size_t get_viewport_offset(size_t offset) { return offset + 1; }

#ifdef TXTR_DEMO
unsigned web_background(void) { return THEME_BACKGROUND; }
unsigned web_foreground(void) { return THEME_TEXT; }
unsigned web_accent(void) { return THEME_ACCENT; }
#endif

static void reset_style(void) { printf("\x1b[0m"); }

static void clear_line(void) { printf("\x1b[2K"); }

void set_term_cursor(size_t term_line, size_t term_offset) {
  printf("\x1b[%zu;%zuH", term_line, term_offset);
}

static void draw_header(void) {
  reset_style();
  set_term_cursor(1, 1);
  set_bg(THEME_HEADER);
  clear_line();
  set_fg(THEME_ACCENT);
  printf("◆  "); /* Cyan diamond */
  set_fg(THEME_TEXT);
  printf("\x1b[1;3mtxtr  "); /* Bold italic title */
  reset_style();
}

static void draw_splash(void) {
  reset_style();
  set_bg(THEME_BACKGROUND);
  printf("\x1b[2J\x1b[H");

  set_term_cursor(8, 25);
  set_fg(THEME_TEXT);
  printf(" ttttt  x   x  ttttt  rrrr ");
  set_term_cursor(9, 25);
  printf("   t     x x     t    r   r");
  set_term_cursor(10, 25);
  printf("   t      x      t    rrrr ");
  set_term_cursor(11, 25);
  printf("   t     x x     t    r r  ");
  set_term_cursor(12, 25);
  printf("   t    x   x    t    r  rr");

  set_term_cursor(14, 30);
  set_fg(THEME_MUTED);
  printf("press any key to start");
  reset_style();
}

static void draw_viewport(void) {
  size_t count = buffer_line_count();

  for (size_t i = 0; i < VIEWPORT_ROWS; ++i) {
    set_term_cursor(translate_line_to_term(i), LINE_NUMBER_COLUMN);

    reset_style();
    set_bg(THEME_BACKGROUND);
    clear_line();

    /* Seven-column light-gray gutter. Text starts at column 8. */
    set_bg(THEME_GUTTER);
    set_fg(THEME_TEXT);
    if (i < count)
      printf(" %3zu   ", get_viewport_line(i));
    else
      printf("       ");

    set_bg(THEME_BACKGROUND);
    if (i < count)
      printf("%s", buffer_text(i));

    reset_style();
  }
}

static void draw_statusbar(size_t cursor_line, size_t cursor_offset, char mode,
                           const char *path, const char *message) {
  reset_style();
  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS), 1);
  set_bg(THEME_BACKGROUND);
  clear_line();
  set_fg(THEME_ACCENT);
  printf("◆  ");
  set_fg(THEME_TEXT);
  set_bg(THEME_GUTTER);
  printf(" txtr ");
  set_bg(THEME_HEADER);
  set_fg(THEME_GUTTER);
  printf("\uE0B0");
  set_fg(THEME_TEXT);
  printf(" %s ", path);
  set_bg(THEME_BACKGROUND);
  set_fg(THEME_HEADER);
  printf("\uE0B0");
  set_fg(THEME_TEXT);
  printf("  line %zu  offset %zu  mode: %c  buff len: %zu "
         "line count: %zu\n",
         get_viewport_line(cursor_line), get_viewport_offset(cursor_offset),
         mode, buffer_length(cursor_line), buffer_line_count());

  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS) + 1, 1);
  set_bg(THEME_BACKGROUND);
  set_fg(THEME_TEXT);
  clear_line();
  printf("start gap %zu  end gap %zu cursor_line %zu cursor_offset %zu ",
         buffer_start_gap(cursor_line), buffer_end_gap(cursor_line),
         cursor_line, cursor_offset);
  reset_style();

  set_term_cursor(translate_line_to_term(VIEWPORT_ROWS) + 2, 1);
  set_bg(THEME_BACKGROUND);
  set_fg(THEME_TEXT);
  clear_line();
  printf("%s\n", message);
  reset_style();
}

void ui_draw(size_t cursor_line, size_t cursor_offset, char mode,
             const char *buffer_display_name, const char *message,
             bool show_splash) {
  if (cursor_line >= buffer_line_count() ||
      cursor_offset > buffer_length(cursor_line))
    return;

  printf("\x1b[?25l");
  if (show_splash) {
    draw_splash();
    printf("\x1b[?25h");
    fflush(stdout);
    return;
  }

  draw_header();
  draw_viewport();
  draw_statusbar(cursor_line, cursor_offset, mode, buffer_display_name,
                 message);
#ifdef TXTR_DEMO
  debug_draw(translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS,
             cursor_line, cursor_offset);
#endif
  set_term_cursor(translate_line_to_term(cursor_line),
                  translate_offset_to_term(cursor_offset));
  printf("\x1b[?25h");
  fflush(stdout);
}
