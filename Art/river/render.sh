#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$PWD/Art/river"
mkdir -p build/render
cd build/render
for i in still river koi; do
 format=rgb24
 if [[ $i == koi ]]; then format=rgba; fi
 ffmpeg -y -v error -i "$d/$i.png" -pix_fmt "$format" -f rawvideo "$i.$format"
 if [[ $format == rgb24 ]];then mv "$i.rgb24" "$i.rgb";fi
done
for name in Night Day;do
 pic=$(echo "$name"|tr A-Z a-z)
 clang++ -O3 -std=c++17 "$d/$pic.cpp" -o "$pic"
 ./$pic | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 1942x809 -r 24 -i - -i "$d/$pic.png" -filter_complex_threads 4 -filter_complex "[0:v]pad=1942:810,fillborders=bottom=1:mode=smear,scale=3884:1620:flags=bicubic,format=rgb24[hi];[hi][1:v]overlay=2172:1032:format=rgb,scale=3440:1434:flags=lanczos:out_color_matrix=bt709,setsar=1,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -threads 6 -preset veryfast -crf 13 -movflags +faststart "river$name.mp4"
done
