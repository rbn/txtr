#ifndef UI_H
#define UI_H

#include <stddef.h>
#include <stdbool.h>

#ifdef TXTR_DEMO
#define VIEWPORT_ROWS 5
#else
#define VIEWPORT_ROWS 60
#endif
#define STATUS_BAR_ROWS 3
#define LINE_NUMBER_COLUMN 1
#define TEXT_COLUMN 8

size_t translate_line_to_term(size_t line);
size_t translate_offset_to_term(size_t offset);
size_t get_viewport_line(size_t line);
size_t get_viewport_offset(size_t offset);
void set_term_cursor(size_t term_line, size_t term_offset);

void ui_draw(size_t cursor_line, size_t cursor_offset, char mode,
             const char *path, const char *message, bool show_splash);

#endif
