#include "debug.h"
#include "buffer.h"
#include <stdio.h>

// Debug view below the status bar: prints each line's raw gap-buffer array
// ('.' for gap slots) and a second row marking gstart, gend, and cursor (c).
static void draw_arrays(size_t base_row, size_t *row_offset, size_t cursor_line,
                        size_t cursor_offset) {
  size_t i = 0;
  while (i < buffer_line_count()) {
    printf("\x1b[%zu;1H"
           "\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m"
           "\x1b[2K",
           base_row + (*row_offset)++);

    size_t j = 0;
    const char *buff = buffer_chrs(i);
    while (j < MAXCHARS) {
      if (j < buffer_start_gap(i))
        printf(" %c ", buff[j]);
      else if (j >= buffer_start_gap(i) && j < buffer_end_gap(i))
        printf(" . ");
      else if (j >= buffer_start_gap(i))
        printf(" %c ", buff[j]);
      j++;
    }
    printf("\\0");
    printf("\x1b[0m");

    printf("\x1b[%zu;1H"
           "\x1b[48;2;0;0;245m"
           "\x1b[38;2;245;245;245m"
           "\x1b[2K",
           base_row + (*row_offset)++);

    j = 0;
    while (j <= MAXCHARS) {
      if (j == cursor_offset && i == cursor_line && j < buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_start_gap(i)) {
        printf("%03zu", buffer_start_gap(i));
      } else if (cursor_offset >= buffer_start_gap(i) && i == cursor_line &&
                 j == (cursor_offset - buffer_start_gap(i) +
                       buffer_end_gap(i)) &&
                 j > buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_end_gap(i))
        printf("%03zu", buffer_end_gap(i));
      else if (j == MAXCHARS) {
        printf("MAX");
      } else
        printf(" . ");
      j++;
    }
    i++;
    printf("\x1b[0m");
  }
}

// Extract up to max_len printable chars from line 0 of a snapshot's gap buffer.
static void snapshot_preview(const Snapshot *snp, char *out, size_t max_len) {
  size_t n = 0;
  if (snp->nlines > 0) {
    const Line *l = &snp->lines[0];
    for (size_t i = 0; i < l->gstart && n < max_len; i++)
      out[n++] = l->chrs[i];
    for (size_t i = l->gend; i < MAXCHARS && n < max_len; i++)
      out[n++] = l->chrs[i];
  }
  out[n] = '\0';
}

// Debug view below draw_arrays(): shows nsnaps/nundos and up to 10 snapshots
// around the current state (most recent on top) with --> and [undo]/[redo].
static void draw_snapshots(size_t base_row, size_t *row_offset) {
  size_t total = snapshot_count();
  size_t undos = snapshot_undo_count();

  printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
         base_row + (*row_offset)++);
  printf("snapshots: %zu  nundos: %zu\x1b[0m", total, undos);

  if (total == 0)
    return;

  size_t cur = total - 1 - undos;
  const size_t max_shown = 10;
  size_t bottom = 0;
  size_t top = total;
  if (total > max_shown) {
    bottom = cur > 4 ? cur - 4 : 0;
    top = bottom + max_shown;
    if (top > total) {
      top = total;
      bottom = total - max_shown;
    }
  }

  for (size_t idx = top; idx > bottom; idx--) {
    size_t i = idx - 1;
    const Snapshot *snp = snapshot_at(i);
    if (!snp)
      continue;

    char preview[11];
    snapshot_preview(snp, preview, 10);

    const char *arrow = (i == cur) ? "-->" : "   ";
    const char *tag = "      ";
    if (cur > 0 && i == cur - 1)
      tag = "[undo]";
    else if (undos > 0 && i == cur + 1)
      tag = "[redo]";

    printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
           base_row + (*row_offset)++);
    printf("%s [%zu] %-6s \"%-10s...\"  nlines:%zu  cur:(%zu,%zu)\x1b[0m",
           arrow, i, tag, preview, snp->nlines, snp->line, snp->offset);
  }
}

void debug_draw(size_t base_row, size_t cursor_line, size_t cursor_offset) {
  size_t row_offset = 0;
  draw_arrays(base_row, &row_offset, cursor_line, cursor_offset);
  draw_snapshots(base_row, &row_offset);
}
