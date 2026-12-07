#include "buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXSNAPSHOTS 5

static Line lines[MAXLINES];
static size_t nlines = 0;
static Snapshot snapshots[MAXSNAPSHOTS];
static size_t nsnapshots = 0;

static bool valid_line(size_t line_no) { return line_no < nlines; }

const char *buffer_text(size_t line_no) {
  if (!valid_line(line_no))
    return NULL;

  static char text[MAXCHARS];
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

size_t snapshot_count(void) { return nsnapshots; }

size_t buffer_line_count(void) { return nlines; }

Line *insert_new_line_at(size_t line_no) {
  if (nlines >= MAXLINES || line_no > nlines)
    return NULL;

  for (size_t i = nlines; i > line_no; --i)
    lines[i] = lines[i - 1];

  lines[line_no] = (Line){.start_gap = 0, .end_gap = MAXCHARS};
  ++nlines;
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
  if (!valid_line(line_no) || nlines >= MAXLINES ||
      pos > buffer_length(line_no))
    return -1;

  move_gap(pos, line_no);
  Line *line = &lines[line_no];
  size_t right_len = MAXCHARS - line->end_gap;

  Line *next = insert_new_line_at(line_no + 1);
  if (next == NULL)
    return -1;

  memcpy(next->chrs, line->chrs + line->end_gap, right_len);
  next->start_gap = right_len;
  line->end_gap = MAXCHARS;
  return (int)(line_no + 1);
}

// 0: abc
// 1: def
// 2: ghi
// lc = 3

bool delete_line(size_t line_no) {
  if (!valid_line(line_no))
    return false;

  if (nlines == 1) {
    lines[0] = (Line){.start_gap = 0, .end_gap = MAXCHARS};
    return true;
  }

  for (size_t i = line_no; i + 1 < nlines; i++)
    lines[i] = lines[i + 1];

  nlines--;
  lines[nlines] = (Line){.end_gap = MAXCHARS};

  return true;
}

bool join_line(size_t line_no) {
  if (!valid_line(line_no))
    return false;

  if (!valid_line(line_no + 1))
    return false;

  size_t len = buffer_length(line_no);
  size_t len_next = buffer_length(line_no + 1);

  if (len + len_next >= MAXCHARS)
    return false;

  Line *line = &lines[line_no];
  memcpy(line->chrs, buffer_text(line_no), len);
  memcpy(line->chrs + len, buffer_text(line_no + 1), len_next);
  line->start_gap = len + len_next;
  line->end_gap = MAXCHARS;
  delete_line(line_no + 1);
  return true;
}

bool buffer_save(const char *path) {
  if (path == NULL || nlines == 0)
    return false;

  FILE *file = fopen(path, "wb");
  if (file == NULL)
    return false;

  bool ok = true;
  for (size_t i = 0; i < nlines && ok; i++) {
    const Line *line = &lines[i];
    size_t left = line->start_gap;
    size_t right = MAXCHARS - line->end_gap;
    if (fwrite(line->chrs, 1, left, file) != left ||
        fwrite(line->chrs + line->end_gap, 1, right, file) != right) {
      ok = false;
      break;
    }
    if (fputc('\n', file) == EOF)
      ok = false;
  }

  if (fclose(file) == EOF)
    ok = false;
  return ok;
}

bool buffer_load(const char *path) {
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    perror(path);
    return false;
  }

  Line pending[MAXLINES] = {0};
  size_t count = 1;

  pending[0].end_gap = MAXCHARS;

  bool ok = true;
  bool need_newline = false;
  int c;

  while ((c = fgetc(file)) != EOF) {
    if (need_newline) {
      if (count == MAXLINES) {
        ok = false;
        break;
      }
      pending[count].end_gap = MAXCHARS;
      ++count;
      need_newline = false;
    }

    if (c == '\n') {
      need_newline = true;
      continue;
    }

    Line *line = &pending[count - 1];
    if (c < ' ' || c > '~' || line->start_gap >= MAXCHARS - 1) {
      ok = false;
      break;
    }

    line->chrs[line->start_gap] = (char)c;
    ++line->start_gap;
  }

  if (ferror(file))
    ok = false;

  if (fclose(file) == EOF)
    ok = false;

  if (!ok)
    return false;

  memcpy(lines, pending, sizeof lines);
  nlines = count;
  return true;
}

void snapshot(size_t line, size_t offset) {
  if (nsnapshots >= MAXSNAPSHOTS)
    return;

  snapshots[nsnapshots] = (Snapshot){
      .nlines = nlines,
      .line = line,
      .offset = offset,
  };

  memcpy(snapshots[nsnapshots].lines, lines->chrs, sizeof(lines->chrs));

  nsnapshots++;
  return;
}

int push(Snapshot action) {
  if (nsnapshots >= MAXSNAPSHOTS)
    return -1;

  snapshots[nsnapshots++] = action;
  return 1;
}

int undo(void) {
  if (nsnapshots < 1)
    return -1;
  return -1;
}
