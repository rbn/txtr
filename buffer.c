#include "buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MAXCHARS 20
#define MAXLINES 5

typedef struct {
  char buff[MAXCHARS];
  size_t start_gap;
  size_t end_gap;
} Line;

static Line lines[MAXLINES];
static int current_line_index = 0;
static int line_count = 0;

// static char buff[MAXCHARS];
// static size_t start_gap;
// static size_t end_gap;

const char *buffer_text(size_t line_index) {
  Line *line = &lines[line_index];
  static char text[MAXCHARS];
  memcpy(text, line->buff, line->start_gap);
  memcpy(text + line->start_gap, line->buff + line->end_gap,
         sizeof line->buff - line->end_gap);
  text[buffer_length()] = '\0';
  return text;
}

size_t buffer_length() {
  Line *line = &lines[current_line_index];
  return line->start_gap + (sizeof line->buff - line->end_gap);
}
size_t buffer_line_count() { return line_count; }

Line *insert_new_line_at(size_t line_no) {
  if (line_count >= MAXLINES)
    return NULL;

  lines[line_no] = (Line){"", 0, 20};
  line_count++;

  return &lines[line_no];
}

void init_buffer() {
  Line *line = &lines[current_line_index];
  insert_new_line_at(0);
  line->start_gap = strlen(line->buff);
  line->end_gap = sizeof line->buff;
}

static void move_gap(size_t pos) {
  Line *line = &lines[current_line_index];
  while (line->start_gap > pos) {
    --line->start_gap;
    --line->end_gap;
    line->buff[line->end_gap] = line->buff[line->start_gap];
  }

  while (line->start_gap < pos) {
    Line *line = &lines[current_line_index];
    line->buff[line->start_gap] = line->buff[line->end_gap];
    ++line->start_gap;
    ++line->end_gap;
  }
}

bool insert_char(char c, size_t pos) {
  Line *line = &lines[current_line_index];
  size_t len = buffer_length();

  // pos == len is legal, means cursor is at end of text, but ..
  // still need to leave room for null byte, so subtract 1 from max
  if (pos > len || len >= MAXCHARS - 1)
    return false;

  move_gap(pos);
  line->buff[line->start_gap] = c;
  ++line->start_gap;
  return true;
}

void delete_char(size_t pos) {
  Line *line = &lines[current_line_index];
  if (pos == 0 || pos > buffer_length())
    return;

  move_gap(pos);
  --line->start_gap;
}

void split_line(size_t pos) {
  Line *line = &lines[current_line_index];
  size_t curr_len = buffer_length();

  if (curr_len >= MAXCHARS - 1 || line_count >= MAXLINES)
    return;

  move_gap(pos);
  Line *next_line = insert_new_line_at(current_line_index + 1);
  size_t curr_len_right = sizeof line->buff - line->end_gap;
  lines[current_line_index + 1] = (Line){"", 0, 20};

  for (size_t i = 0; i < curr_len_right; i++) {
    next_line->buff[i] = line->buff[line->end_gap + i];
    line->buff[line->end_gap + i] = '\0';
  }
}
