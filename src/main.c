#include "buffer.h"
#include "editor.h"
#include "terminal.h"
#include "ui.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void draw_screen(const Editor *ed) {
  ui_draw(ed->cursor.line, ed->cursor.offset, ed->mode,
          ed->path != NULL ? ed->path : "[unnamed]", ed->message,
          ed->show_splash);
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
    if (ed->path == NULL) {
      ed->message = "No file path";
    } else if (!buffer_save(ed->path)) {
      ed->message = "Save failed";
    } else {
      ed->message = "Save successful";
    }
    return true;
  case 'R': {
    if (ed->path == NULL) {
      ed->message = "No file path";
      return true;
    }

    BufferLoadResult result = buffer_load(ed->path);
    switch (result) {
    case BUFFER_LOAD_OK:
      editor_set_cursor(ed, 0, 0);
      ed->message = "Read successful";
      break;
    case BUFFER_LOAD_NOT_FOUND:
      ed->message = "File not found";
      break;
    case BUFFER_LOAD_ERROR:
      ed->message = "Read failed";
      break;
    }
    return true;
  }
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

static int startup(Editor *ed, char *path_requested) {
  if (terminal_init() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  if (path_requested == NULL) {
    editor_set_path(ed, NULL);
    ed->show_splash = true;
    insert_new_line_at(0);
  } else {
    BufferLoadResult result = buffer_load(path_requested);
    switch (result) {
    case BUFFER_LOAD_OK:
      editor_set_path(ed, path_requested);
      editor_set_message(ed, "Successfully loaded file");
      break;

    case BUFFER_LOAD_NOT_FOUND:
      editor_set_path(ed, path_requested);
      insert_new_line_at(0);
      editor_set_message(ed, "New file");
      break;
    case BUFFER_LOAD_ERROR:
      editor_set_message(ed, "Error loading file");
      terminal_cleanup();
      return EXIT_FAILURE;
    }
  }

  draw_screen(ed);
  return EXIT_SUCCESS;
}

static void dispatch_key(Editor *ed, int c) {
  ed->message = "";
  if (c == '\x03') {
    ed->running = false;
    return;
  }

  bool dismissed_splash = ed->show_splash;
  ed->show_splash = false;
  bool redraw = ed->mode == INSERT ? handle_insert_key(ed, c)
                                   : handle_normal_key(ed, c);
  if (redraw || dismissed_splash)
    draw_screen(ed);
}

#ifdef TXTR_DEMO
// Browser callbacks must retain editor state between keystrokes.
static Editor demo;

int terminal_init(void) {
  fputs("\x1b[?1049h", stdout);
  return EXIT_SUCCESS;
}

int terminal_cleanup(void) {
  fputs("\x1b[?1049l", stdout);
  fflush(stdout);
  return EXIT_SUCCESS;
}

int web_start(void) {
  editor_init(&demo);
  return startup(&demo, "output.txt");
}

bool editor_key(int c) {
  dispatch_key(&demo, c);
  return demo.running;
}
#else
int main(int argc, char **argv) {
  Editor ed;
  char *path_requested = argc > 1 ? argv[1] : NULL;
  editor_init(&ed);

  if (startup(&ed, path_requested) != EXIT_SUCCESS)
    return EXIT_FAILURE;

  int c;
  while (ed.running && (c = getchar()) != EOF)
    dispatch_key(&ed, c);

  return terminal_cleanup();
}
#endif
