#include "editor.h"
#include "buffer.h"

void editor_init(Editor *ed) {
  ed->cursor.line = 0;
  ed->cursor.offset = 0;
  ed->mode = NORMAL;
  ed->path = "";
  ed->message = "";
  ed->running = true;
  ed->edit_starting = true;
  ed->show_splash = false;
}

void editor_set_path(Editor *ed, char *path_string) { ed->path = path_string; }
void editor_set_message(Editor *ed, char *message_string) {
  ed->message = message_string;
}

void editor_set_cursor(Editor *ed, size_t line, size_t offset) {
  ed->cursor.line = line;
  ed->cursor.offset = offset;
}

static void move_cursor_left(Editor *ed) {
  if (ed->cursor.offset > 0)
    ed->cursor.offset--;
}

static void move_cursor_right(Editor *ed) {
  if (ed->cursor.offset < buffer_length(ed->cursor.line))
    ed->cursor.offset++;
}

static void move_cursor_up(Editor *ed) {
  if (ed->cursor.line == 0)
    return;
  ed->cursor.line--;

  size_t len = buffer_length(ed->cursor.line);
  if (ed->cursor.offset > len)
    ed->cursor.offset = len;
}

static void move_cursor_down(Editor *ed) {
  size_t count = buffer_line_count();
  if (ed->cursor.line + 1 >= count)
    return;
  ed->cursor.line++;

  size_t len = buffer_length(ed->cursor.line);
  if (ed->cursor.offset > len)
    ed->cursor.offset = len;
}

void editor_move_cursor(Editor *ed, char dir) {
  if (dir == 'l')
    move_cursor_right(ed);
  else if (dir == 'h')
    move_cursor_left(ed);
  else if (dir == 'j')
    move_cursor_down(ed);
  else if (dir == 'k')
    move_cursor_up(ed);
}

void editor_move_cursor_xy(Editor *ed, size_t line, size_t offset) {
  if (line >= buffer_line_count())
    return;
  if (offset > buffer_length(line))
    return;
  editor_set_cursor(ed, line, offset);
}

void editor_set_mode(Editor *ed, Mode new_mode) {
  if (new_mode == NORMAL || new_mode == INSERT)
    ed->mode = new_mode;
}
