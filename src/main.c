#include "buffer.h"
#include "editor.h"
#include "terminal.h"
#include "ui.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define OUTPUT_FILE "output.txt"

static void draw_screen(const Editor *ed) {
  ui_draw(ed->cursor.line, ed->cursor.offset, ed->mode, ed->path, ed->message);
}

static bool handle_insert_key(Editor *ed, int c) {
  if (c == '\x1b') {        // Esc
    if (!ed->edit_starting) // will not take snap in case of {i, Esc} sequence
      snapshot(ed->cursor.line, ed->cursor.offset);
    ed->edit_starting = true;
    editor_set_mode(ed, NORMAL);
    return true;
  }

  // take snapshot first time entering insert mode
  if (ed->edit_starting)
    snapshot(ed->cursor.line, ed->cursor.offset);

  if (c == '\b' || c == '\x7f') { // Backspace / DEL
    if (ed->cursor.offset == 0 && ed->cursor.line > 0) {
      ed->edit_starting = false;
      size_t len = buffer_length(ed->cursor.line - 1);
      if (join_line(ed->cursor.line - 1)) {
        ed->cursor.line--;
        ed->cursor.offset = len;
        return true;
      }
    } else if (ed->cursor.offset > 0) {
      ed->edit_starting = false;
      if (delete_char(ed->cursor.offset, ed->cursor.line) == EXIT_SUCCESS) {
        ed->cursor.offset--;
        return true;
      }
    }
  } else if (c == '\n') {
    ed->edit_starting = false;
    int next_line_no = split_line(ed->cursor.offset, ed->cursor.line);
    if (next_line_no >= 0) {
      editor_move_cursor_xy(ed, (size_t)next_line_no, 0);
      return true;
    }
  } else if (c >= ' ' && c <= '~') {
    ed->edit_starting = false;
    if (insert_char((char)c, ed->cursor.offset, ed->cursor.line)) {
      editor_move_cursor(ed, 'l');
      return true;
    }
  }
  return false;
}

static bool handle_normal_key(Editor *ed, int c) {
  switch (c) {
  case 'q':
    ed->running = false;
    return false;
  case 'D':
    if (delete_line(ed->cursor.line)) {
      size_t count = buffer_line_count();
      if (ed->cursor.line >= count)
        ed->cursor.line = count - 1;

      size_t len = buffer_length(ed->cursor.line);
      if (ed->cursor.offset > len)
        ed->cursor.offset = len;
      return true;
    }
    return false;
  case 'J': {
    size_t len = buffer_length(ed->cursor.line);
    if (join_line(ed->cursor.line)) {
      ed->cursor.offset = len;
      return true;
    }
    return false;
  }
  case 'S':
    if (!buffer_save(OUTPUT_FILE)) {
      ed->message = "Save failed";
    } else {
      ed->message = "Save succesful";
      ed->path = OUTPUT_FILE;
    }
    return true;
  case 'R':
    if (buffer_load(OUTPUT_FILE)) {
      editor_set_cursor(ed, 0, 0);
      ed->message = "Read successful";
      ed->path = OUTPUT_FILE;
    } else {
      ed->message = "Read failed";
    }
    return true;
  case 'l':
  case 'h':
  case 'j':
  case 'k':
    editor_move_cursor(ed, (char)c);
    return true;
  case 'u':
    if (undo(&ed->cursor.line, &ed->cursor.offset)) {
      editor_set_cursor(ed, ed->cursor.line, ed->cursor.offset);
      return true;
    }
    return false;
  case 'r':
    if (redo(&ed->cursor.line, &ed->cursor.offset)) {
      editor_set_cursor(ed, ed->cursor.line, ed->cursor.offset);
      return true;
    }
    return false;
  case INSERT:
  case NORMAL:
    editor_set_mode(ed, (Mode)c);
    return true;
  default:
    return false;
  }
}

static int startup(Editor *ed) {
  if (terminal_init() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  insert_new_line_at(0);
  editor_init(ed);
  draw_screen(ed);
  return EXIT_SUCCESS;
}

/* txtr: my very own text editor */
int main(void) {
  Editor ed;
  if (startup(&ed) != EXIT_SUCCESS)
    return EXIT_FAILURE;

  int c;
  while (ed.running && (c = getchar()) != EOF) {
    ed.message = "";
    if (c == '\x03') // ctrl-c
      break;

    bool redraw = (ed.mode == INSERT) ? handle_insert_key(&ed, c)
                                      : handle_normal_key(&ed, c);
    if (redraw)
      draw_screen(&ed);
  }

  if (terminal_cleanup() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}
