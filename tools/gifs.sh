#!/bin/sh
set -eu
make frames
mkdir -p build/gifs
node tools/preview.js
for m in talk think laugh surprised all;do
 size=240
 if [ "$m" = all ];then size=720;fi
 ffmpeg -loglevel error -filter_complex_threads 1 -y -f rawvideo -s ${size}x${size} -pix_fmt rgb24 -framerate 25 -i build/$m.rgb -filter_complex '[0:v]split[a][b];[a]palettegen=max_colors=160[p];[b][p]paletteuse=dither=none' -loop 0 build/gifs/$m.gif
done
node tools/compact-talk.js
node tools/close.js
node tools/verify.js
