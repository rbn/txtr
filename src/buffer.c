#include "buffer.h"
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXSNAP 20

static Line lines[MAXLINES];
static size_t nlines = 0;

// undo/redo history: snap_index is the 0-based index of the active snapshot
static Snapshot snapshots[MAXSNAP];
static size_t nsnaps = 0;
static size_t snap_index = 0;

static bool valid_line(size_t line_no) { return line_no < nlines; }

const char *buffer_text(size_t line_no) {
  if (!valid_line(line_no))
    return NULL;

  // Static buffer: overwritten on each call.
  static char text[MAXCHARS];
  const Line *line = &lines[line_no];
  size_t right_len = MAXCHARS - line->gend;
  memcpy(text, line->chrs, line->gstart);
  memcpy(text + line->gstart, line->chrs + line->gend, right_len);
  text[line->gstart + right_len] = '\0';
  return text;
}

size_t buffer_length(size_t line_no) {
  if (!valid_line(line_no))
    return 0;
  const Line *line = &lines[line_no];
  return line->gstart + MAXCHARS - line->gend;
}

size_t snapshot_count(void) { return nsnaps; }

size_t snapshot_undo_count(void) {
  return nsnaps > 0 ? nsnaps - 1 - snap_index : 0;
}

const Snapshot *snapshot_at(size_t index) {
  return index < nsnaps ? &snapshots[index] : NULL;
}

size_t buffer_line_count(void) { return nlines; }

Line *insert_new_line_at(size_t line_no) {
  if (nlines >= MAXLINES || line_no > nlines)
    return NULL;

  for (size_t i = nlines; i > line_no; --i)
    lines[i] = lines[i - 1];

  lines[line_no] = (Line){.gstart = 0, .gend = MAXCHARS};
  ++nlines;
  return &lines[line_no];
}

const char *buffer_chrs(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].chrs : NULL;
}
size_t buffer_start_gap(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].gstart : 0;
}

size_t buffer_end_gap(size_t line_no) {
  return valid_line(line_no) ? lines[line_no].gend : 0;
}

static void move_gap(size_t pos, size_t line_no) {
  Line *line = &lines[line_no];
  while (line->gstart > pos) {
    --line->gstart;
    --line->gend;
    line->chrs[line->gend] = line->chrs[line->gstart];
  }

  while (line->gstart < pos) {
    line->chrs[line->gstart] = line->chrs[line->gend];
    ++line->gstart;
    ++line->gend;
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
  line->chrs[line->gstart++] = c;
  return true;
}

int delete_char(size_t pos, size_t line_no) {
  if (!valid_line(line_no) || pos == 0 || pos > buffer_length(line_no))
    return EXIT_FAILURE;
  move_gap(pos, line_no);
  --lines[line_no].gstart;
  return EXIT_SUCCESS;
}

int split_line(size_t pos, size_t line_no) {
  if (!valid_line(line_no) || nlines >= MAXLINES ||
      pos > buffer_length(line_no))
    return -1;

  move_gap(pos, line_no);
  Line *line = &lines[line_no];
  size_t right_len = MAXCHARS - line->gend;

  Line *next = insert_new_line_at(line_no + 1);
  if (next == NULL)
    return -1;

  memcpy(next->chrs, line->chrs + line->gend, right_len);
  next->gstart = right_len;
  line->gend = MAXCHARS;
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
    lines[0] = (Line){.gstart = 0, .gend = MAXCHARS};
    return true;
  }

  for (size_t i = line_no; i + 1 < nlines; i++)
    lines[i] = lines[i + 1];

  nlines--;
  lines[nlines] = (Line){.gend = MAXCHARS};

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
  line->gstart = len + len_next;
  line->gend = MAXCHARS;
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
    size_t left = line->gstart;
    size_t right = MAXCHARS - line->gend;
    if (fwrite(line->chrs, 1, left, file) != left ||
        fwrite(line->chrs + line->gend, 1, right, file) != right) {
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

BufferLoadResult buffer_load(const char *path) {
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    if (errno == ENOENT)
      return BUFFER_LOAD_NOT_FOUND;
    return BUFFER_LOAD_ERROR;
  }

  Line pending[MAXLINES] = {0};
  size_t count = 1;

  pending[0].gend = MAXCHARS;

  bool ok = true;
  bool need_newline = false;
  int c;

  while ((c = fgetc(file)) != EOF) {
    if (need_newline) {
      if (count == MAXLINES) {
        ok = false;
        break;
      }
      pending[count].gend = MAXCHARS;
      ++count;
      need_newline = false;
    }

    if (c == '\n') {
      need_newline = true;
      continue;
    }

    Line *line = &pending[count - 1];
    if (c < ' ' || c > '~' || line->gstart >= MAXCHARS - 1) {
      ok = false;
      break;
    }

    line->chrs[line->gstart] = (char)c;
    ++line->gstart;
  }

  if (ferror(file))
    ok = false;

  if (fclose(file) == EOF)
    ok = false;

  if (!ok)
    return BUFFER_LOAD_ERROR;

  memcpy(lines, pending, sizeof lines);
  nlines = count;
  return BUFFER_LOAD_OK;
}

static Snapshot capture_snapshot(size_t line, size_t offset) {
  Snapshot captured = {
      .nlines = nlines,
      .line = line,
      .offset = offset,
  };

  memcpy(captured.lines, lines, sizeof captured.lines);
  return captured;
}

void snapshot(size_t line, size_t offset) {
  // Guard 1: skip if buffer matches the active snapshot (e.g., start-of-edit
  // already matches previous Esc snapshot, or typing then backspacing all).
  if (nsnaps > 0) {
    Snapshot *cur = &snapshots[snap_index];
    if (cur->nlines == nlines && memcmp(cur->lines, lines, sizeof(lines)) == 0)
      return;
  }

  // Guard 2: if history is full, evict the oldest snapshot to make room.
  size_t index = nsnaps > 0 ? snap_index + 1 : 0;
  if (index >= MAXSNAP) {
    memmove(snapshots, snapshots + 1, sizeof(Snapshot) * (MAXSNAP - 1));
    index = MAXSNAP - 1;
  }

  snapshots[index] = capture_snapshot(line, offset);
  snap_index = index;
  nsnaps = index + 1;
}

static void restore_snapshot(size_t index, size_t *line, size_t *offset) {
  Snapshot snp = snapshots[index];
  memcpy(lines, snp.lines, sizeof(snp.lines));
  nlines = snp.nlines;
  *line = snp.line;
  *offset = snp.offset;
  snap_index = index;
}

bool undo(size_t *line, size_t *offset) {
  if (nsnaps < 2 || snap_index == 0)
    return false;

  restore_snapshot(snap_index - 1, line, offset);
  return true;
}

bool redo(size_t *line, size_t *offset) {
  if (nsnaps < 2 || snap_index + 1 >= nsnaps)
    return false;

  restore_snapshot(snap_index + 1, line, offset);
  return true;
}
