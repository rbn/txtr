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

static bool valid_line(size_t line_no) { return line_no < line_count; }

const char *buffer_text(size_t line_no) {
  static char text[MAXCHARS];
  if (!valid_line(line_no))
    return NULL;

  const Line *line = &lines[line_no];
  size_t right_len = MAXCHARS - line->end_gap;
  memcpy(text, line->chrs, line->start_gap);
  memcpy(text + line->start_gap, line->chrs + line->end_gap, right_len);
  text[line->start_gap + right_len] = '\0';
  return text;
}

size_t buffer_length(size_t line_no) {
  if (!valid_line(line_no))
    return 0;
  const Line *line = &lines[line_no];
  return line->start_gap + MAXCHARS - line->end_gap;
}

size_t buffer_line_count(void) { return line_count; }

Line *insert_new_line_at(size_t line_no) {
  if (line_count >= MAXLINES || line_no > line_count)
    return NULL;

  for (size_t i = line_count; i > line_no; --i)
    lines[i] = lines[i - 1];

  lines[line_no] = (Line){.start_gap = 0, .end_gap = MAXCHARS};
  ++line_count;
  return &lines[line_no];
}

const char *buffer_chrs(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].chrs : NULL;
}
size_t buffer_start_gap(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].start_gap : 0;
}

size_t buffer_end_gap(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].end_gap : 0;
}

static void move_gap(size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  while (line->start_gap > pos) {
    --line->start_gap;
    --line->end_gap;
    line->chrs[line->end_gap] = line->chrs[line->start_gap];
  }

  while (line->start_gap < pos) {
    line->chrs[line->start_gap] = line->chrs[line->end_gap];
    ++line->start_gap;
    ++line->end_gap;
  }
}

bool insert_char(char c, size_t pos, size_t line_no) {
  if (!valid_line(line_no))
    return false;
  size_t len = buffer_length(line_no);
  if (pos > len || len >= MAXCHARS - 1 || c < ' ' || c > '~')
    return false;

  Line *line = &lines[line_no];
  move_gap(pos, line_no);
  line->chrs[line->start_gap++] = c;
  return true;
}

int delete_char(size_t pos, size_t line_no) {
  if (!valid_line(line_no) || pos == 0 || pos > buffer_length(line_no))
    return EXIT_FAILURE;
  move_gap(pos, line_no);
  --lines[line_no].start_gap;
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
