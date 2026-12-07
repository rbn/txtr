#include <stdbool.h>
#include <stddef.h>

#ifndef BUFFER_H
#define BUFFER_H

#define MAXCHARS 20
#define MAXLINES 5

typedef struct {
  char chrs[MAXCHARS];
  size_t start_gap;
  size_t end_gap;
} Line;

typedef struct {
  Line lines[MAXLINES];
  size_t nlines;
  size_t line;
  size_t offset;
} Action;

Line *insert_new_line_at(size_t line_no);
bool insert_char(char c, size_t pos, size_t line_no);
int delete_char(size_t pos, size_t line_no);
const char *buffer_text(size_t line_index);
size_t buffer_length(size_t line_no);
size_t buffer_line_count(void);
int split_line(size_t pos, size_t line_no);
size_t buffer_start_gap(size_t line_no);
size_t buffer_end_gap(size_t line_no);
const char *buffer_chrs(size_t line_no);
bool delete_line(size_t line_no);
bool join_line(size_t line_no);
bool buffer_save(const char *path);
bool buffer_load(const char *path);
void snapshot(size_t line, size_t offset);
void dbg_draw_snapshots(void);
int undo(void);
#endif
