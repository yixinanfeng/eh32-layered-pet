CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O3
build/test: main/eh.c main/eh.h main/assets.inc main/voices.inc main/rig.inc host/test.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/test.c -lm -o $@
test: build/hermes build/core_hermes build/test build/compose build/refresh build/voice
	./build/test
	./build/compose
	./build/refresh
	./build/voice
	./build/hermes
	./build/core_hermes
frames: build/test
	./build/test build
assets:
	node tools/pack.js
	node tools/rig-map.js
.PHONY: test frames assets

build/compose: main/eh.c main/eh.h main/assets.inc main/voices.inc main/rig.inc host/compose.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/compose.c -lm -o $@
mix: build/compose
	mkdir -p build/mix
	./build/compose build/mix
.PHONY: mix

build/refresh: main/eh.c main/eh.h main/director.h main/assets.inc main/voices.inc main/rig.inc host/refresh.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/refresh.c -lm -o $@
sequence: build/refresh
	sh tools/sequence.sh
.PHONY: sequence
build/voice: main/speech.h host/voice.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain host/voice.c -lm -o $@

build/hermes: main/hermes.h main/eh.h main/director.h host/hermes.c
	mkdir -p build
	$(CC) $(CFLAGS) -Imain host/hermes.c -o $@

build/core_hermes: main/eh.c main/eh.h main/assets.inc main/voices.inc main/rig.inc main/hermes.h main/director.h host/core_hermes.c host/fixtures/hermes_dd970d4.h
	mkdir -p build
	$(CC) $(CFLAGS) -Imain main/eh.c host/core_hermes.c -lm -o $@

.PHONY: test-core-platform
test-core-platform:
	sh host/step02_mock/run.sh
