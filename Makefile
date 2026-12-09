SRC_DIR := src
BUILD_DIR := build

c_files := \
	$(addprefix $(SRC_DIR)/, main.c terminal.c buffer.c ui.c debug.c editor.c)
h_files := \
	$(addprefix $(SRC_DIR)/, buffer.h terminal.h ui.h debug.h editor.h)

TARGET := $(BUILD_DIR)/txtr

CC = gcc
CFLAGS = -Wall -Wextra -Wstrict-prototypes -std=c11 -D_POSIX_C_SOURCE=200809L -fdiagnostics-color=auto -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(c_files) $(h_files)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(SRC_DIR) -I/usr/local/include $(c_files) -o $(TARGET)

clean:
	rm -rf $(BUILD_DIR)

