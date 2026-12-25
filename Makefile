SRC_DIR := src
BUILD_DIR := build

c_files := \
	$(addprefix $(SRC_DIR)/, main.c terminal.c buffer.c ui.c debug.c editor.c)
h_files := \
	$(addprefix $(SRC_DIR)/, buffer.h terminal.h ui.h debug.h editor.h theme.h)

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
	rm -rf $(dist)

common := $(filter-out src/terminal.c,$(c_files))
EMCC ?= emcc
dist := web/dist
xterm := web/node_modules/@xterm/xterm

.PHONY: web clean
web: $(xterm)/lib/xterm.js
	mkdir -p $(dist)
	$(EMCC) $(common) -DTXTR_DEMO -std=c11 -Wall -Wextra -O2 --no-entry \
		-sMODULARIZE -sEXPORT_NAME=createTxtr -sENVIRONMENT=web \
		-sEXPORTED_FUNCTIONS=_web_start,_editor_key,_terminal_cleanup,_web_background,_web_foreground,_web_accent \
		-sEXPORTED_RUNTIME_METHODS=FS -o $(dist)/txtr.js
	cp web/index.html web/demo.js web/demo.css $(dist)/
	cp $(xterm)/lib/xterm.js $(xterm)/css/xterm.css $(dist)/
	cp $(xterm)/LICENSE $(dist)/xterm-LICENSE.txt

$(xterm)/lib/xterm.js: web/package.json web/package-lock.json
	npm ci --prefix web --ignore-scripts --no-audit --no-fund
