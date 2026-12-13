CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O3
build/test: main/eh.c main/eh.h main/assets.inc main/voices.inc host/test.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/test.c -lm -o $@
test: build/test build/compose
	./build/test
	./build/compose
frames: build/test
	./build/test build
assets:
	node tools/pack.js
.PHONY: test frames assets

build/compose: main/eh.c main/eh.h main/assets.inc main/voices.inc host/compose.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/compose.c -lm -o $@
mix: build/compose
	mkdir -p build/mix
	./build/compose build/mix
.PHONY: mix
