#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d=Art/$1
m=$2
dest=build/render/$1$m
mkdir -p build/render
clang++ -O3 -ffast-math -std=c++17 "$d/$m.cpp" -o "$dest"
ffmpeg -loglevel error -y -i "$d/$m.png" -pix_fmt rgb24 -f rawvideo "$dest.rgb"
if [[ $1$m == rooftopDay ]]; then
 ffmpeg -loglevel error -y -i "$d/Night.png" -pix_fmt rgb24 -f rawvideo "$dest.logo.rgb"
fi
"$dest" "$dest.rgb" 1 "$dest.logo.rgb" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1942x809 -r 24 -i - -vf 'pad=1942:810,fillborders=bottom=1:mode=smear,scale=out_color_matrix=bt709,format=yuv420p' -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -threads 4 -preset veryfast -crf 15 -movflags +faststart "$dest.mp4"
