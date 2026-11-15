c_files := \
	main.c terminal.c buffer.c
h_files := \
	buffer.h terminal.h


CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -fdiagnostics-color=always -g -O0

subosc: $(c_files) $(h_files)
	$(CC) $(CFLAGS) -I/usr/local/include $(c_files) -o txtr
.PHONY: clean
clean:
	rm -f txtr

