c_files := \
	buffer.c main.c
h_files := \
	buffer.h


CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -fdiagnostics-color=always

subosc: $(c_files) $(h_files)
	$(CC) $(CFLAGS) -I/usr/local/include $(c_files) -o txtr
.PHONY: clean
clean:
	rm -f txtr

