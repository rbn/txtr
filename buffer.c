#include "buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

size_t buffer_line_count() { return line_count; }

Line *insert_new_line_at(size_t line_no) {
  if (line_count > MAXLINES)
    return NULL;

  lines[line_no] = (Line){"", 0, MAXCHARS};
  line_count++;

  return &lines[line_no];
}

char *buffer_chrs(size_t line_no) { return lines[line_no].chrs; }
size_t buffer_start_gap(size_t line_no) { return lines[line_no].start_gap; }
size_t buffer_end_gap(size_t line_no) { return lines[line_no].end_gap; }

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

void buffer_move_gap_erase_this(size_t pos, size_t line_no) {
  move_gap(pos, line_no);
}

bool insert_char(char c, size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  size_t len = buffer_length(line_no);

  // pos == len is legal, means cursor is at end of text, but ..
  if (pos > len || len >= MAXCHARS - 1)
    return false;

  move_gap(pos, line_no);
  line->chrs[line->start_gap] = c;
  ++line->start_gap;
  return true;
}

int delete_char(size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  if (pos < 1 || pos > buffer_length(line_no))
    return EXIT_FAILURE;

  move_gap(pos, line_no);
  --line->start_gap;
  return EXIT_SUCCESS;
}

int split_line(size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  size_t len = buffer_length(line_no);

  // guard
  if (len > MAXCHARS || line_count >= MAXLINES || pos > len)
    return -1;

  // make sure gap is positioned
  move_gap(pos, line_no);

  Line *line2 = insert_new_line_at(line_no + 1);

  // copy right side down to next line
  size_t len_right = sizeof line->chrs - line->end_gap;
  size_t starting_end_gap = line->end_gap;

  for (size_t i = 0; i < len_right; i++) {
    line2->chrs[i] = line->chrs[starting_end_gap + i];
    ++line2->start_gap;
    ++line->end_gap;
  }

  return line_no + 1;
}
