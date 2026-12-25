#include <stdbool.h>
#include <stddef.h>

#ifndef BUFFER_H
#define BUFFER_H

#ifdef TXTR_DEMO
// Fit the live gap arrays below the editor in a 92-column terminal.
#define MAXCHARS 20
#define MAXLINES 5
#else
#define MAXCHARS 60
#define MAXLINES 80
#endif

// Gap buffer for a single line: text lives in [0, gstart) and [gend, MAXCHARS).
typedef struct {
  char chrs[MAXCHARS];
  size_t gstart;
  size_t gend;
} Line;

typedef struct {
  Line lines[MAXLINES];
  size_t nlines;
  size_t line;
  size_t offset;
} Snapshot;

typedef enum {
  BUFFER_LOAD_OK,
  BUFFER_LOAD_NOT_FOUND,
  BUFFER_LOAD_ERROR,
} BufferLoadResult;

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
BufferLoadResult buffer_load(const char *path);
void snapshot(size_t line, size_t offset);
bool undo(size_t *line, size_t *offset);
bool redo(size_t *line, size_t *offset);
size_t snapshot_count(void);
size_t snapshot_undo_count(void);
const Snapshot *snapshot_at(size_t index);
#endif
