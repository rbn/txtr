// ./txtr 2>| txtr.log
// tail -F txtr.log

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define MAXWIDTH 20
#define MAXHEIGHT 20
#define MINHEIGHT 2
#define MINWIDTH 1
#define MAXLINES 20
#define MAXLINECHARS 20

typedef enum {
  MODE_NORMAL = 110, // 'n'
  MODE_INSERT = 105, // 'i'

} Mode;

struct termios original;
struct termios modified;
int curs_row = 2, curs_col = 1;
Mode current_mode = MODE_NORMAL;
char buff[MAXLINECHARS] = "   helo  jkj";

int set_term() {

  /* terminal settings - save->copy->change->restore */
  if (tcgetattr(STDIN_FILENO, &original) == -1) {
    perror("txtr: get terminal settings");
    return EXIT_FAILURE;
  }

  modified = original;

  modified.c_lflag &= ~(ICANON | ECHO);
  modified.c_cc[VMIN] = 1;
  modified.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSANOW, &modified) == -1) {
    perror("txtr: set terminal settings");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

int unset_term() {

  /* restore term settings */
  if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
    perror("txtr: restore terminal settings");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
void draw_header() {
  // \x1b[ ==> escape sequence => interpret following bytes as a command
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;147;112;219m"); /* MediumPurple background */
  printf("\x1b[2K");                /* Fill the header row */
  printf("\x1b[96m◆  ");            /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
}

void draw_statusbar() {
  printf("\x1b[0m\x1b[21;1H");
  printf("\x1b[48;2;0;0;245m");
  printf("\x1b[2K");
  printf("\x1b[96m◆  ");
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("row %d  col %d  mode: %c\x1b[0m", curs_row, curs_col, current_mode);
}

void position_cursor(int row, int col) { printf("\x1b[%d;%dH", row, col); }

void draw_viewport() {
  position_cursor(2, 1);
  printf("\x1b[48;2;56;56;56m");    /* MediumPurple background */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("%s\x1b[2m◆\x1b[0m", buff);
  position_cursor(curs_row, curs_col);
  fflush(stdout);
}

void update_screen(int row, int col) {
  if (row > MAXHEIGHT || row < MINHEIGHT || col > MAXWIDTH || col < MINWIDTH)
    return;

  draw_header();
  draw_statusbar();
  draw_viewport();
  printf("\x1b[%d;%dH", curs_row, curs_col);
  fflush(stdout);
}

void move_cursor_left(int places) {
  curs_col = curs_col - places > 0 ? curs_col - places : curs_col;
}

void move_cursor_right(int places) {
  int next_col = curs_col + places;
  int last_col = (int)strlen(buff) + 1;

  if (next_col <= last_col)
    curs_col = next_col;
}
void move_cursor_up(int places) {
  curs_row = curs_row - places > 1 ? curs_row - places : curs_row;
}

void move_cursor_down(int places) {
  curs_row = curs_row + places <= MAXHEIGHT ? curs_row + places : curs_row;
}
void movecursor(char dir, int places) {
  if (!places)
    return;

  if (dir == 'l')
    move_cursor_right(places);
  if (dir == 'h')
    move_cursor_left(places);
  // if (dir == 'k')
  //   move_cursor_up(places);
  // if (dir == 'j')
  //   move_cursor_down(places);

  update_screen(curs_row, curs_col);
}

void set_mode(Mode mode) {
  if (mode == 'n') {
    current_mode = mode;
  }
  if (mode == 'i') {
    current_mode = mode;
  }
  update_screen(curs_row, curs_col);
}

/* enter alternate screen */
void set_screen() {
  printf("\x1b[?1049h"); /* Enter the alternate screen */
  update_screen(MINHEIGHT, MINWIDTH);
  fflush(stdout);
}
void unsetscreen() {
  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);
}

void insert_char(char c) {
  size_t index = curs_col - 1;
  // move everything to the right of the insert index over 1, if room
  // remember to include the null byte
  // insert new character into insert index
  // advance cursor
  // redraw
  size_t len = strlen(buff);
  size_t capacity = sizeof(buff);

  fprintf(stderr, "index = %zu, c = %c, cap = %zu, len = %zu\n", index, c,
          capacity, len);

  // is there enough room for a char?
  if (index > len || capacity - len < 2)
    return;

  // loop must account for \0
  for (size_t i = len + 1; i > index; --i) {
    buff[i] = buff[i - 1];
  }
  buff[index] = c;

  move_cursor_right(1);
  update_screen(curs_row, curs_col);
}

/* txtr: my very own text editor */
int main(void) {
  // during dev only - create log
  if (freopen("txtr.log", "w", stderr) == NULL)
    return EXIT_FAILURE;

  // unbuffer stderr so it immed prints to file - for logging during dev
  setvbuf(stderr, NULL, _IONBF, 0);

  if (set_term() != EXIT_SUCCESS)
    return EXIT_FAILURE;

  set_screen();

  // p => proposed
  int c, running = 1;

  while (running && (c = getchar()) != EOF) {
    if (current_mode == MODE_INSERT) {
      if (c == '\x1b')
        set_mode(MODE_NORMAL);
      else if (c >= ' ' && c <= '~')
        insert_char(c);
      continue;
    }
    switch (c) {
    case 'q':
      running = 0;
      break;
    case 'l':
    case 'h':
    case 'j':
    case 'k':
      movecursor(c, 1);
      break;
    case MODE_INSERT:
    case MODE_NORMAL:
      set_mode(c);
      break;
    default:
      break;
    }
  }

  if (unset_term() != EXIT_SUCCESS) {
    unsetscreen();
    return EXIT_FAILURE;
  }

  unsetscreen();
}
