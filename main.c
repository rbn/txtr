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
static Mode cmode; // current mode

size_t cline, coffset;            // cursor line and offset, origin: {0,0}
static const char *smessage = ""; // status message
static const char *path = "[unnamed]";

size_t translate_line_to_term(size_t line) { return line + 2; }

size_t translate_offset_to_term(size_t offset) { return offset + TEXT_COLUMN; }

size_t get_viewport_line(size_t line) { return line + 1; }

size_t get_viewport_offset(size_t offset) { return offset + 1; }
void set_cursor(size_t line, size_t offset) {
  cline = line;
  coffset = offset;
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
         get_viewport_line(cline), get_viewport_offset(coffset), cmode,
         buffer_length(cline), buffer_line_count());

  printf("\x1b[%zu;1H"
         "\x1b[48;2;0;0;245m"
         "\x1b[38;2;245;245;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 1);

  printf("start gap %zu  end gap %zu cursor_line %zu cursor_offset %zu \x1b[0m",
         buffer_start_gap(cline), buffer_end_gap(cline), cline, coffset);

  printf("\x1b[%zu;1H"
         "\x1b[48;2;10;10;245m"
         "\x1b[38;2;245;240;245m"
         "\x1b[2K",
         translate_line_to_term(VIEWPORT_ROWS) + 2);

  printf("%s\n\x1b[0m", smessage);
}

void draw_arrays(void) {

  size_t i = 0;
  size_t counter = 0;
  while (i < buffer_line_count()) {
    printf("\x1b[%zu;1H"
           "\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m"
           "\x1b[2K",
           translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS + counter++);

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
           translate_line_to_term(VIEWPORT_ROWS) + STATUS_BAR_ROWS + counter++);

    j = 0;
    while (j <= MAXCHARS) {
      // if (j == cursor_offset && i == cursor_line)
      //   printf("(c)");
      if (j == coffset && i == cline && j < buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_start_gap(i)) {
        printf("%03zu", buffer_start_gap(i));
      } else if (coffset >= buffer_start_gap(i) && i == cline &&
                 j == (coffset - buffer_start_gap(i) + buffer_end_gap(i)) &&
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

void draw_screen(void) {
  if (cline >= buffer_line_count() || coffset > buffer_length(cline))
    return;

  draw_header();
  draw_viewport();
  draw_statusbar();
  draw_arrays();
  set_term_cursor(translate_line_to_term(cline),
                  translate_offset_to_term(coffset));
  fflush(stdout);
}

void move_cursor_left(void) {
  if (coffset > 0)
    coffset--;
}

void move_cursor_right(void) {
  if (coffset < buffer_length(cline))
    coffset++;
}
void move_cursor_up(void) {
  if (cline == 0)
    return;
  cline--;

  // remember that cursor line has been decremented,
  // so we are now on the previous line
  size_t len = buffer_length(cline);
  if (coffset > len) {
    coffset = len;
  }
}

void move_cursor_down(void) {
  size_t count = buffer_line_count();
  if (cline + 1 >= count)
    return;
  cline++;

  // once again we have moved cursor line, so
  // these checks apply to the next line down
  size_t len = buffer_length(cline);
  if (coffset > len)
    coffset = len;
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

void set_editor_mode(Mode mode) {
  if (mode == 'n') {
    mode = mode;
  }
  if (mode == 'i') {
    mode = mode;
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

  cmode = NORMAL;
  create_window();
  insert_new_line_at(0);
  set_cursor(0, 0);
  set_term_cursor(translate_line_to_term(cline),
                  translate_offset_to_term(coffset));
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

  while (running && (c = getchar()) != EOF) {
    smessage = "";
    if (c == '\x03')
      break;
    if (cmode == INSERT) {
      if (c == '\x1b') {
        set_editor_mode(NORMAL);
      } else if (c == '\b' || c == '\x7f') { // local keyboard mapping issue
        if (coffset == 0 && cline > 0) {
          size_t len = buffer_length(cline - 1);
          if (join_line(cline - 1)) {
            cline--;
            coffset = len;
            draw_screen();
          }
        } else if (coffset > 0) {
          if (delete_char(coffset, cline) == EXIT_SUCCESS) {
            coffset--;
            draw_screen();
          }
        }
      } else if (c == '\n') {
        int next_line_no = split_line(coffset, cline);
        if (next_line_no >= 0) {
          move_cursor_xy(next_line_no, 0);
          draw_screen();
        }
      } else if (c >= ' ' && c <= '~') {
        if (insert_char(c, coffset, cline)) {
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
      if (delete_line(cline)) {
        size_t count = buffer_line_count();
        if (cline >= count)
          cline = count - 1;

        size_t len = buffer_length(cline);
        if (coffset > len)
          coffset = len;

        draw_screen();
      }
      break;
    case 'J': {
      size_t len = buffer_length(cline);
      if (join_line(cline)) {
        coffset = len;
        draw_screen();
      }
      break;
    }
    case 'S':
      const char *save_file = OUTPUT_FILE;
      if (!buffer_save(save_file))
        smessage = "Save failed";
      else {
        smessage = "Save succesful";
        path = save_file;
      }
      draw_screen();
      break;
    case 'R':
      const char *read_file = OUTPUT_FILE;
      if (buffer_load(read_file)) {
        set_cursor(0, 0);
        smessage = "Read successful\n";
        path = read_file;
        draw_screen();
      } else {
        smessage = "Read failed\n";
        draw_screen();
      }
      break;
    case 'l':
    case 'h':
    case 'j':
    case 'k':
      move_cursor(c);
      break;
    case INSERT:
    case NORMAL:
      set_editor_mode(c);
      break;
    }
  }

  if (teardown() != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return EXIT_SUCCESS;
}
