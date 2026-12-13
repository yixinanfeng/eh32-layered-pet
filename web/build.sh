#!/bin/sh
set -eu
"${ZIG:-zig}" cc -target wasm32-wasi -mexec-model=reactor -O3 -Wl,--strip-all -Imain main/eh.c web/bridge.c -o web/engine.wasm
node tools/lab.js
