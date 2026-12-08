c_files := \
	main.c terminal.c buffer.c ui.c debug.c
h_files := \
	buffer.h terminal.h ui.h debug.h


CC = gcc
CFLAGS = -Wall -Wextra -Wstrict-prototypes -std=c11 -D_POSIX_C_SOURCE=200809L -fdiagnostics-color=auto -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer

txtr: $(c_files) $(h_files)
	$(CC) $(CFLAGS) -I/usr/local/include $(c_files) -o txtr
.PHONY: clean
clean:
	rm -f txtr

