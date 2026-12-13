#!/bin/sh
set -eu
make mix
mkdir -p build/gifs
for m in happy thinking neutral; do
 node tools/rgb565.js build/mix/$m
 ffmpeg -loglevel error -filter_complex_threads 1 -y -f rawvideo -s 240x240 -pix_fmt rgb24 -framerate 25 -i build/mix/$m.rgb -filter_complex '[0:v]split[a][b];[a]palettegen=max_colors=160[p];[b][p]paletteuse=dither=none' -loop 0 build/gifs/$m.gif
done
node tools/compact-talk.js happy thinking neutral
node tools/close.js happy thinking neutral
node tools/verify.js happy thinking neutral
