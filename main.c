#include <stdio.h>
#include <termios.h>
#include <unistd.h>

#define MAXLEN 1000
/* txtr: my very own text editor */
int main(void) {

  int result;
  struct termios term;
  result = tcgetattr(STDIN_FILENO, term);

  printf("term.cflag %d\n", term.c_cflag);

  int i = 0, c;
  char input[MAXLEN];

  while (i < MAXLEN - 1 && (c = getchar()) != EOF && c != '\n') {
    printf("c = %d\n", c);
    input[i++] = c;
  }
  if (c == '\n')
    input[i++] = c;
  input[i] = '\0';

  printf("%s", input);
}
