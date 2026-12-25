common := src/main.c src/buffer.c src/ui.c src/debug.c
c_files := $(common) src/terminal.c
h_files := $(wildcard src/*.h)

CC = gcc
CFLAGS = -Wall -Wextra -Wstrict-prototypes -std=c11 -D_POSIX_C_SOURCE=200809L -fdiagnostics-color=auto -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer

txtr: $(c_files) $(h_files)
	$(CC) $(CFLAGS) -I/usr/local/include $(c_files) -o txtr

EMCC ?= emcc
dist := web/dist
xterm := web/node_modules/@xterm/xterm

.PHONY: web clean
web: $(xterm)/lib/xterm.js
	mkdir -p $(dist)
	$(EMCC) $(common) -std=c11 -Wall -Wextra -O2 --no-entry \
		-sMODULARIZE -sEXPORT_NAME=createTxtr -sENVIRONMENT=web \
		-sEXPORTED_FUNCTIONS=_web_start,_editor_key,_close_window \
		-sEXPORTED_RUNTIME_METHODS=FS -o $(dist)/txtr.js
	cp web/index.html web/demo.js web/demo.css $(dist)/
	cp $(xterm)/lib/xterm.js $(xterm)/css/xterm.css $(dist)/
	cp $(xterm)/LICENSE $(dist)/xterm-LICENSE.txt

$(xterm)/lib/xterm.js: web/package.json web/package-lock.json
	npm ci --prefix web --ignore-scripts --no-audit --no-fund

clean:
	rm -f txtr
	rm -rf $(dist)
