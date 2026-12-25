#include "buffer.h"
#include "terminal.h"
#include "ui.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define OUTPUT_FILE "output.txt"
#define MAXACTIONS 100

typedef enum {
  NORMAL = 110, // 'n'
  INSERT = 105, // 'i'
} Mode;
static Mode mode; // current mode

struct cursor {
  size_t line;
  size_t offset;
};

struct cursor cursor;

static const char *message = ""; // status message
static const char *path;

void set_cursor(size_t line, size_t offset) {
  cursor.line = line;
  cursor.offset = offset;
}

void draw_screen(void) {
  ui_draw(cursor.line, cursor.offset, mode, path, message);
}

void move_cursor_left(void) {
  if (cursor.offset > 0)
    cursor.offset--;
}

void move_cursor_right(void) {
  if (cursor.offset < buffer_length(cursor.line))
    cursor.offset++;
}
void move_cursor_up(void) {
  if (cursor.line == 0)
    return;
  cursor.line--;

  // remember that cursor line has been decremented,
  // so we are now on the previous line
  size_t len = buffer_length(cursor.line);
  if (cursor.offset > len) {
    cursor.offset = len;
  }
}

void move_cursor_down(void) {
  size_t count = buffer_line_count();
  if (cursor.line + 1 >= count)
    return;
  cursor.line++;

  // once again we have moved cursor line, so
  // these checks apply to the next line down
  size_t len = buffer_length(cursor.line);
  if (cursor.offset > len)
    cursor.offset = len;
}

void move_cursor(char dir) {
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

void move_cursor_xy(size_t line, size_t offset) {
  if (line >= buffer_line_count())
    return;
  if (offset > buffer_length(line))
    return;
  set_cursor(line, offset);
}

void set_editor_mode(Mode new_mode) {
  if (new_mode == 'n') {
    mode = new_mode;
  }
  if (new_mode == 'i') {
    mode = new_mode;
  }
  draw_screen();
}

/* enter alternate screen */
void create_window(void) {
  fputs("\x1b[?1049h", stdout); /* Enter the alternate screen */
}

void close_window(void) {
  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);
}

// Both hosts dispatch one input byte at a time. False requests shutdown.
bool editor_key(int c) {
  static bool dosnap = true; // one pre-edit snapshot per insert session
  message = "";
  if (c == '\x03') // ctrl-c
    return false;
  if (mode == INSERT) {
    if (c == '\x1b') { // Esc
      if (!dosnap)
        snapshot(cursor.line, cursor.offset);
      dosnap = true;
      set_editor_mode(NORMAL);
      return true;
    }

    // take snapshot first time entering insert mode
    if (dosnap)
      snapshot(cursor.line, cursor.offset);

    if (c == '\b' || c == '\x7f') { // Backspace / DEL
      if (cursor.offset == 0 && cursor.line > 0) {
        dosnap = false;
        size_t len = buffer_length(cursor.line - 1);
        if (join_line(cursor.line - 1)) {
          cursor.line--;
          cursor.offset = len;
          draw_screen();
        }
      } else if (cursor.offset > 0) {
        dosnap = false;
        if (delete_char(cursor.offset, cursor.line) == EXIT_SUCCESS) {
          cursor.offset--;
          draw_screen();
        }
      }
    } else if (c == '\n') {
      dosnap = false;
      int next_line_no = split_line(cursor.offset, cursor.line);
      if (next_line_no >= 0) {
        move_cursor_xy(next_line_no, 0);
        draw_screen();
      }
    } else if (c >= ' ' && c <= '~') {
      dosnap = false;
      if (insert_char(c, cursor.offset, cursor.line)) {
        move_cursor_right();
        draw_screen();
      }
    }
    return true;
  }

  switch (c) {
  case 'q':
    return false;
  case 'D':
    if (delete_line(cursor.line)) {
      size_t count = buffer_line_count();
      if (cursor.line >= count)
        cursor.line = count - 1;

      size_t len = buffer_length(cursor.line);
      if (cursor.offset > len)
        cursor.offset = len;

      draw_screen();
    }
    break;
  case 'J': {
    size_t len = buffer_length(cursor.line);
    if (join_line(cursor.line)) {
      cursor.offset = len;
      draw_screen();
    }
    break;
  }
  case 'S': {
    const char *save_file = OUTPUT_FILE;
    if (!buffer_save(save_file))
      message = "Save failed";
    else {
      message = "Save successful";
      path = save_file;
    }
    draw_screen();
    break;
  }
  case 'R': {
    const char *read_file = OUTPUT_FILE;
    if (buffer_load(read_file)) {
      set_cursor(0, 0);
      message = "Read successful";
      path = read_file;
      draw_screen();
    } else {
      message = "Read failed";
      draw_screen();
    }
    break;
  }
  case 'l':
  case 'h':
  case 'j':
  case 'k':
    move_cursor(c);
    break;
  case 'u':
    if (undo(&cursor.line, &cursor.offset)) {
      set_cursor(cursor.line, cursor.offset);
      draw_screen();
    }
    break;
  case 'r':
    if (redo(&cursor.line, &cursor.offset)) {
      set_cursor(cursor.line, cursor.offset);
      draw_screen();
    }
    break;
  case INSERT:
    set_editor_mode(c);
    break;
  case NORMAL:
    set_editor_mode(c);
    break;
  }
  return true;
}

#ifndef __EMSCRIPTEN__
int main(int argc, char *argv[]) {
  path = argc > 1 ? argv[1] : "[unnamed]";
  if (set_terminal() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  create_window();
  mode = NORMAL;
  insert_new_line_at(0);
  draw_screen();
  int c;
  while ((c = getchar()) != EOF && editor_key(c)) {
    // getchar blocks until the next key.
  }
  int result = unset_terminal();
  close_window();
  return result;
}
#else
// The browser supplies a fresh in-memory output.txt before startup.
void web_start(void) {
  path = OUTPUT_FILE;
  create_window();
  if (!buffer_load(path))
    insert_new_line_at(0);
  mode = NORMAL;
  draw_screen();
}
#endif
