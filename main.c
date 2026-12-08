#include "buffer.h"
#include "terminal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define VIEWPORT_ROWS 5
#define STATUS_BAR_ROWS 3
#define LINE_NUMBER_COLUMN 1
#define TEXT_COLUMN 8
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
static const char *path = "[unnamed]";
static size_t print_row_offset;

// Terminal rows are 1-based, and row 1 is reserved for the header.
size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + TEXT_COLUMN; }

size_t get_viewport_line(size_t line) { return line + 1; }

size_t get_viewport_offset(size_t offset) { return offset + 1; }
void set_cursor(size_t line, size_t offset) {
  cursor.line = line;
  cursor.offset = offset;
}

void set_term_cursor(size_t term_line, size_t term_offset) {
  printf("\x1b[%zu;%zuH", term_line, term_offset);
}

void draw_header(void) {
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;56;56;56m");    /* background color */
  printf("\x1b[2K");                /* Fill the header row */
  printf("\x1b[96m◆  ");            /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
}

void draw_viewport(void) {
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
void draw_statusbar(void) {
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
         get_viewport_line(cursor.line), get_viewport_offset(cursor.offset),
         mode, buffer_length(cursor.line), buffer_line_count());

  printf("\x1b[%zu;1H"
         "\x1b[48;2;0;0;245m"
         "\x1b[38;2;245;245;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 1);

  printf("start gap %zu  end gap %zu cursor_line %zu cursor_offset %zu \x1b[0m",
         buffer_start_gap(cursor.line), buffer_end_gap(cursor.line),
         cursor.line, cursor.offset);

  printf("\x1b[%zu;1H"
         "\x1b[48;2;10;10;245m"
         "\x1b[38;2;245;240;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 2);

  printf("%s\n\x1b[0m", message);
}

// Debug view below the status bar: prints each line's raw gap-buffer array
// ('.' for gap slots) and a second row marking gstart, gend, and cursor (c).
void draw_arrays(void) {

  size_t i = 0;
  while (i < buffer_line_count()) {
    printf("\x1b[%zu;1H"
           "\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m"
           "\x1b[2K",
           translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS +
               print_row_offset++);

    size_t j = 0;
    const char *buff = buffer_chrs(i);
    while (j < MAXCHARS) {
      if (j < buffer_start_gap(i))
        printf(" %c ", buff[j]);
      else if (j >= buffer_start_gap(i) && j < buffer_end_gap(i))
        printf(" . ");
      else if (j >= buffer_start_gap(i))
        printf(" %c ", buff[j]);
      j++;
    }
    printf("\\0");
    printf("\x1b[0m");

    printf("\x1b[%zu;1H"
           "\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m"
           "\x1b[2K",
           translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS +
               print_row_offset++);

    j = 0;
    while (j <= MAXCHARS) {
      // if (j == cursor_offset && i == cursor_line)
      //   printf("(c)");
      if (j == cursor.offset && i == cursor.line && j < buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_start_gap(i)) {
        printf("%03zu", buffer_start_gap(i));
      } else if (cursor.offset >= buffer_start_gap(i) && i == cursor.line &&
                 j == (cursor.offset - buffer_start_gap(i) +
                       buffer_end_gap(i)) &&
                 j > buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_end_gap(i))
        printf("%03zu", buffer_end_gap(i));
      else if (j == MAXCHARS) {
        printf("MAX");
      } else
        printf(" . ");
      j++;
    }
    i++;
    printf("\x1b[0m");
  }
}

// Extract up to max_len printable chars from line 0 of a snapshot's gap buffer.
static void snapshot_preview(const Snapshot *snp, char *out, size_t max_len) {
  size_t n = 0;
  if (snp->nlines > 0) {
    const Line *l = &snp->lines[0];
    for (size_t i = 0; i < l->gstart && n < max_len; i++)
      out[n++] = l->chrs[i];
    for (size_t i = l->gend; i < MAXCHARS && n < max_len; i++)
      out[n++] = l->chrs[i];
  }
  out[n] = '\0';
}

// Debug view below draw_arrays(): shows nsnaps/nundos and up to 10 snapshots
// around the current state (most recent on top) with --> and [undo]/[redo].
void draw_snapshots(void) {
  size_t total = snapshot_count();
  size_t undos = snapshot_undo_count();
  size_t base_row = translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS;

  printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
         base_row + print_row_offset++);
  printf("snapshots: %zu  nundos: %zu\x1b[0m", total, undos);

  if (total == 0)
    return;

  size_t cur = total - 1 - undos;
  const size_t max_shown = 10;
  size_t bottom = 0;
  size_t top = total;
  if (total > max_shown) {
    bottom = cur > 4 ? cur - 4 : 0;
    top = bottom + max_shown;
    if (top > total) {
      top = total;
      bottom = total - max_shown;
    }
  }

  for (size_t idx = top; idx > bottom; idx--) {
    size_t i = idx - 1;
    const Snapshot *snp = snapshot_at(i);
    if (!snp)
      continue;

    char preview[11];
    snapshot_preview(snp, preview, 10);

    const char *arrow = (i == cur) ? "-->" : "   ";
    const char *tag = "      ";
    if (cur > 0 && i == cur - 1)
      tag = "[undo]";
    else if (undos > 0 && i == cur + 1)
      tag = "[redo]";

    printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
           base_row + print_row_offset++);
    printf("%s [%zu] %-6s \"%-10s...\"  nlines:%zu  cur:(%zu,%zu)\x1b[0m",
           arrow, i, tag, preview, snp->nlines, snp->line, snp->offset);
  }
}

void draw_screen(void) {
  if (cursor.line >= buffer_line_count() ||
      cursor.offset > buffer_length(cursor.line))
    return;

  print_row_offset = 0;
  draw_header();
  draw_viewport();
  draw_statusbar();
  draw_arrays();
  draw_snapshots();
  set_term_cursor(translate_line_to_term(cursor.line),
                  translate_offset_to_term(cursor.offset));
  fflush(stdout);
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

int startup(void) {
  if (set_terminal() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  mode = NORMAL;
  create_window();
  insert_new_line_at(0);
  set_cursor(0, 0);
  set_term_cursor(translate_line_to_term(cursor.line),
                  translate_offset_to_term(cursor.offset));
  draw_screen();
  return EXIT_SUCCESS;
}

int teardown(void) {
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
  // Records one pre-edit snapshot per insert-mode session (cleared on Esc).
  bool dosnap = true;

  while (running && (c = getchar()) != EOF) {
    message = "";
    if (c == '\x03') // ctrl-c
      break;
    if (mode == INSERT) {
      if (c == '\x1b') { // Esc
        if (!dosnap)
          snapshot(cursor.line, cursor.offset);
        dosnap = true;
        set_editor_mode(NORMAL);
        continue;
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
      continue;
    }

    switch (c) {
    case 'q':
      running = 0;
      break;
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
        message = "Save succesful";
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
  }

  if (teardown() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}
