#!/bin/sh
set -eu
mkdir -p build/gifs
./build/refresh build/sequence.raw
node tools/rgb565.js build/sequence
ffmpeg -loglevel error -filter_complex_threads 1 -y -f rawvideo -s 240x240 -pix_fmt rgb24 -framerate 25 -i build/sequence.rgb -filter_complex '[0:v]split[a][b];[a]palettegen=max_colors=160[p];[b][p]paletteuse=dither=none' -loop 0 build/gifs/sequence.gif
node tools/compact-talk.js sequence
node tools/close.js sequence
node tools/verify.js sequence
cp build/sequence.gif sequence.gif
