#!/bin/sh
# Fabrique les vidéos légères et les images de la page : sh scripts/site-media.sh <id>…
set -eu
cd "$(dirname "$0")/.."
[ $# -gt 0 ] || { echo "usage : sh scripts/site-media.sh <id>…" >&2; exit 1; }
size="scale=1280:534:flags=lanczos,setsar=1"
for id in "$@"; do for phase in day night; do
  src=Media/$id/$phase.mp4; out=site/media/$id-$phase
  ffmpeg -nostdin -y -v error -i "$src" -an -vf "$size" -c:v libx264 -preset slow -crf 29 -g 48 -pix_fmt yuv420p -movflags +faststart "$out.mp4"
  ffmpeg -nostdin -y -v error -i "$src" -frames:v 1 -vf "$size" -q:v 4 "$out.jpg"
  echo "OK : $out"
done; done
