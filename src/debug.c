#include "debug.h"
#include "buffer.h"
#include <stdio.h>

static void draw_arrays(size_t base_row, size_t *row_offset, size_t cursor_line,
                        size_t cursor_offset) {
  const size_t max_lines_shown = 5;
  size_t line_count = buffer_line_count();

  for (size_t i = 0; i < max_lines_shown; ++i) {
    bool present = i < line_count;
    printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
           base_row + (*row_offset)++);

    const char *buff = present ? buffer_chrs(i) : NULL;
    for (size_t j = 0; j < MAXCHARS; ++j) {
      if (!present)
        printf(" . ");
      else if (j < buffer_start_gap(i))
        printf(" %c ", buff[j]);
      else if (j < buffer_end_gap(i))
        printf(" . ");
      else
        printf(" %c ", buff[j]);
    }
    printf("\\0\x1b[0m");

    printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
           base_row + (*row_offset)++);
    for (size_t j = 0; j <= MAXCHARS; ++j) {
      if (!present) {
        printf(" . ");
      } else if (j == cursor_offset && i == cursor_line &&
                 j < buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_start_gap(i)) {
        printf("%03zu", buffer_start_gap(i));
      } else if (cursor_offset >= buffer_start_gap(i) && i == cursor_line &&
                 j == cursor_offset - buffer_start_gap(i) + buffer_end_gap(i) &&
                 j > buffer_start_gap(i)) {
        printf("(c)");
      } else if (j == buffer_end_gap(i)) {
        printf("%03zu", buffer_end_gap(i));
      } else if (j == MAXCHARS) {
        printf("MAX");
      } else {
        printf(" . ");
      }
    }
    printf("\x1b[0m");
  }
}

static void snapshot_preview(const Snapshot *snp, char *out, size_t max_len) {
  size_t n = 0;
  if (snp->nlines > 0) {
    const Line *l = &snp->lines[0];
    for (size_t i = 0; i < l->gstart && n < max_len; ++i)
      out[n++] = l->chrs[i];
    for (size_t i = l->gend; i < MAXCHARS && n < max_len; ++i)
      out[n++] = l->chrs[i];
  }
  out[n] = '\0';
}

static void draw_snapshots(size_t base_row, size_t *row_offset) {
  size_t total = snapshot_count();
  size_t undos = snapshot_undo_count();
  const size_t max_shown = 10;

  printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
         base_row + (*row_offset)++);
  printf("snapshots: %zu  nundos: %zu\x1b[0m", total, undos);

  size_t cur = total > 0 ? total - 1 - undos : 0;
  for (size_t row = 0; row < max_shown; ++row) {
    bool present = row < total;
    size_t i = present ? total - 1 - row : 0;
    const Snapshot *snp = present ? snapshot_at(i) : NULL;
    char preview[11] = "";

    printf("\x1b[%zu;1H\x1b[48;2;0;0;245m\x1b[38;2;245;245;245m\x1b[2K",
           base_row + (*row_offset)++);
    if (!present) {
      printf("    [empty]\x1b[0m");
      continue;
    }

    snapshot_preview(snp, preview, 10);
    const char *arrow = (i == cur) ? "-->" : "   ";
    const char *tag = "      ";
    if (cur > 0 && i == cur - 1)
      tag = "[undo]";
    else if (undos > 0 && i == cur + 1)
      tag = "[redo]";

    printf("%s [%zu] %-6s \"%-10s...\"  nlines:%zu  cur:(%zu,%zu)\x1b[0m",
           arrow, i, tag, preview, snp->nlines, snp->line, snp->offset);
  }
}

void debug_draw(size_t base_row, size_t cursor_line, size_t cursor_offset) {
  size_t row_offset = 0;
  draw_arrays(base_row, &row_offset, cursor_line, cursor_offset);
  draw_snapshots(base_row, &row_offset);
}
