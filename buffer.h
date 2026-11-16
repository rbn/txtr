#include <stdbool.h>
#include <stddef.h>

#ifndef BUFFER_H
#define BUFFER_H

void init_buffer();
bool insert_char(char c, size_t pos);
void delete_char(size_t pos);
const char *buffer_text(size_t line_index);
size_t buffer_length();
size_t buffer_line_count();
void split_line(size_t pos);

#endif
