#include "buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MAXCHARS 20
#define NULL_BYTE 1
static char buff[MAXCHARS] = "abc def";
static size_t start_gap;
static size_t end_gap;

const char *buffer_text(void) {
  static char text[MAXCHARS];

  memcpy(text, buff, start_gap);
  memcpy(text + start_gap, buff + end_gap, sizeof buff - end_gap);
  text[buffer_length()] = '\0';
  return text;
}

size_t buffer_length() { return start_gap + (sizeof buff - end_gap); }

void init_buffer() {
  start_gap = strlen(buff);
  end_gap = sizeof buff;
}

static void move_gap(size_t pos) {
  while (start_gap > pos) {
    --start_gap;
    --end_gap;
    buff[end_gap] = buff[start_gap];
  }

  while (start_gap < pos) {
    buff[start_gap] = buff[end_gap];
    ++start_gap;
    ++end_gap;
  }
}

bool insert_char(char c, size_t pos) {
  size_t len = buffer_length();

  if (pos > len || len >= MAXCHARS - 1)
    return false;

  move_gap(pos);
  buff[start_gap] = c;
  ++start_gap;
  return true;
}

void delete_char(size_t pos) {
  if (pos == 0 || pos > buffer_length())
    return;

  move_gap(pos);
  --start_gap;
}

void DEPRECATED_insert_char(char c, size_t pos) {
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
