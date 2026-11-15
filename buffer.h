#include <stdbool.h>
#include <stddef.h>

#ifndef BUFFER_H
#define BUFFER_H

#define MAXCHARS 20

void init_buffer();
bool insert_char(char c, size_t pos);
void delete_char(size_t pos);
const char *buffer_text(void);
size_t buffer_length();

#endif
