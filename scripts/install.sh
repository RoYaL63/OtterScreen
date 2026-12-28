#!/bin/sh
# Remplace l'app installée par build/OtterwiseLive.app.
# L'ancienne version est gardée dans build/previous/ ; retour arrière automatique en cas d'échec.
set -eu
cd "$(dirname "$0")/.."
new=build/OtterwiseLive.app
dest="$HOME/Applications/OtterwiseLive.app"
binary="$dest/Contents/MacOS/OtterwiseLive"
backup="build/previous/$(date +%Y%m%d-%H%M%S).app"

codesign --verify --strict "$new"
"$new/Contents/MacOS/OtterwiseLive" --self-test

running() { ps -Ao pid=,comm= | awk -v b="$binary" '{ pid = $1; sub(/^ *[0-9]+ +/, ""); if ($0 == b) print pid }'; }
for pid in $(running); do kill -TERM "$pid"; done
for _ in 1 2 3 4 5 6 7 8 9 10; do [ -z "$(running)" ] && break; sleep 0.5; done
[ -z "$(running)" ] || { echo "L'app ne s'est pas fermée, rien n'a été remplacé." >&2; exit 1; }

mkdir -p build/previous "$HOME/Applications"
if [ -e "$dest" ]; then mv "$dest" "$backup"; fi
if ditto "$new" "$dest" && codesign --verify --strict "$dest" && open -g "$dest" && sleep 3 && [ -n "$(running)" ]; then
  echo "Installé. Version précédente : $backup"
else
  echo "Échec, retour à la version précédente." >&2
  if [ -e "$dest" ]; then mv "$dest" "build/failed-$(date +%s).app"; fi
  if [ -e "$backup" ]; then mv "$backup" "$dest"; open -g "$dest"; fi
  exit 1
fi
