#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

/* txtr: my very own text editor */
int main(void) {

  /* terminal settings - save->copy->change->restore */
  struct termios original;
  if (tcgetattr(STDIN_FILENO, &original) == -1) {
    perror("txtr: get terminal settings");
    return EXIT_FAILURE;
  }

  struct termios modified = original;

  modified.c_lflag &= ~(ICANON | ECHO);
  modified.c_cc[VMIN] = 1;
  modified.c_cc[VTIME] = 0;

  if (tcsetattr(STDIN_FILENO, TCSANOW, &modified) == -1) {
    perror("txtr: set terminal settings");
    return EXIT_FAILURE;
  }

  /* enter alternate screen */
  printf("\x1b[?1049h");            /* Enter the alternate screen */
  printf("\x1b[0m\x1b[2J\x1b[H");   /* Reset styling, clear, and move home */
  printf("\x1b[48;2;147;112;219m"); /* MediumPurple background */
  printf("\x1b[2K");                /* Fill the header row */
  printf("  \x1b[96m◆  ");          /* Cyan diamond */
  printf("\x1b[38;2;245;245;245m"); /* Soft white lettering */
  printf("\x1b[1;3mtxtr  \x1b[0m"); /* Bold italic title, then reset */
  printf("\x1b[2;1H");
  fflush(stdout);

  int c, cx = 1, cy = 1, maxcol = 20, movecursor = 0;

  while ((c = getchar()) != EOF) {
    if (c == 'q')
      break;
    if (c == 'l') {
      cy = cy < maxcol ? cy + 1 : cy;
      movecursor = 1;
    } else if (c == 'h') {
      cy = cy > 1 ? cy - 1 : cy;
      cx++;
    }
    if (movecursor) {
      printf("\x1b[2;%dH", cy);
      fflush(stdout);
      movecursor = 1;
    }
  }
  printf("\n");

  /* restore screen */
  printf("\x1b[?1049l");
  fflush(stdout);

  /* restore term settings */
  if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
    perror("txtr: restore terminal settings");
    return EXIT_FAILURE;
  }
}
