#include "buffer.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MAXCHARS 20
char buff[MAXCHARS] = "   helo  jkj";

void insert_char(char c, size_t pos) {
  size_t len = strlen(buff);
  size_t capacity = sizeof(buff);

  // check for room
  if (pos > len || capacity - len < 2)
    return;

  // loop must account for \0
  for (size_t i = len + 1; i > pos; --i) {
    buff[i] = buff[i - 1];
  }
  buff[pos] = c;
}

void delete_char(size_t pos) {
  size_t len = strlen(buff);
  size_t capacity = sizeof(buff);

  (void)capacity;

  if (pos < 1 || pos > MAXCHARS)
    return;

  for (size_t i = pos; i < len + 1; i++) {
    fprintf(stderr, "i = %zu, pos %zu, len = %zu, len + 1 = %zu\n", i, pos, len,
            len + 1);
    buff[i - 1] = buff[i];
  }
}

const char *buffer_text(void) { return buff; }

size_t buffer_length() { return strlen(buff); }
