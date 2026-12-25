#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
  NORMAL = 110, // 'n'
  INSERT = 105, // 'i'
} Mode;

typedef struct {
  size_t line;
  size_t offset;
} Cursor;

typedef struct {
  Cursor cursor;
  Mode mode;
  const char *path;
  const char *message;
  bool running;
  bool edit_starting;
  bool show_splash;
} Editor;

void editor_init(Editor *ed);
void editor_set_path(Editor *ed, char *path_string);
void editor_set_message(Editor *ed, char *message_string);
void editor_set_cursor(Editor *ed, size_t line, size_t offset);
void editor_move_cursor(Editor *ed, char dir);
void editor_move_cursor_xy(Editor *ed, size_t line, size_t offset);
void editor_set_mode(Editor *ed, Mode new_mode);

#endif
