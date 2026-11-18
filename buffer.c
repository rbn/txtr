#include "buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MAXLINES 5

static Line lines[MAXLINES];
static size_t line_count = 0;

// static char buff[MAXCHARS];
// static size_t start_gap;
// static size_t end_gap;

const char *buffer_text(size_t line_no) {
  if (line_no > line_count)
    return NULL;

  Line *line = &lines[line_no];
  static char text[MAXCHARS];
  memcpy(text, line->chrs, line->start_gap);
  memcpy(text + line->start_gap, line->chrs + line->end_gap,
         sizeof line->chrs - line->end_gap);
  text[buffer_length(line_no)] = '\0';
  return text;
}

size_t buffer_length(size_t line_no) {
  Line *line = &lines[line_no];
  return line->start_gap + (sizeof line->chrs - line->end_gap);
}
size_t buff_num_chars(size_t line_no) {
  Line *line = &lines[line_no];
  return line->start_gap;
}

size_t buffer_line_count() { return line_count; }

Line *insert_new_line_at(size_t line_no) {
  if (line_count >= MAXLINES)
    return NULL;

  lines[line_no] = (Line){"", 0, 20};
  line_count++;

  Line *curr_line = &lines[line_no];

  curr_line->start_gap = strlen(curr_line->chrs);
  curr_line->end_gap = sizeof curr_line->chrs;

  return &lines[line_no];
}

static void move_gap(size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  while (line->start_gap > pos) {
    --line->start_gap;
    --line->end_gap;
    line->chrs[line->end_gap] = line->chrs[line->start_gap];
  }

  while (line->start_gap < pos) {
    Line *line = &lines[line_no];
    line->chrs[line->start_gap] = line->chrs[line->end_gap];
    ++line->start_gap;
    ++line->end_gap;
  }
}

bool insert_char(char c, size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  size_t len = buffer_length(line_no);

  // pos == len is legal, means cursor is at end of text, but ..
  // still need to leave room for null byte, so subtract 1 from max
  if (pos > len || len >= MAXCHARS - 1)
    return false;

  move_gap(pos, line_no);
  line->chrs[line->start_gap] = c;
  ++line->start_gap;
  return true;
}

void delete_char(size_t pos, size_t line_no) {
  Line *curr_line = &lines[line_no];
  if (pos == 0 || pos > buffer_length(line_no))
    return;

  move_gap(pos, line_no);
  --curr_line->start_gap;
}

int split_line(size_t pos, size_t line_no) {
  Line *starting_line = &lines[line_no]; // line return issued from
  size_t curr_line_len = buffer_length(line_no);

  // guard
  if (curr_line_len > MAXCHARS - 1 || line_count >= MAXLINES ||
      pos > curr_line_len)
    return -1;

  // make sure gap is positioned
  move_gap(pos, line_no);

  // next line - insert moves current index to it
  Line *next_line = insert_new_line_at(line_no + 1);
  lines[line_no] = (Line){"", 0, 20};

  // size of right side
  size_t starting_len_right =
      sizeof starting_line->chrs - starting_line->end_gap;

  // copy right side down to next line
  for (size_t i = 0; i < starting_len_right; i++) {
    next_line->chrs[i] = starting_line->chrs[starting_line->end_gap + i];
    starting_line->chrs[starting_line->end_gap + i] = '\0';
  }

  // set gap indicies
  next_line->start_gap = starting_len_right;
  next_line->end_gap = MAXCHARS - 1;

  return line_no;
}
