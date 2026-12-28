#!/bin/sh
# Remplace l'app installée par build/OtterScreen.app, y compris sous son ancien nom (Otterwise Live).
# L'ancienne version est gardée dans build/previous/ ; retour arrière automatique en cas d'échec.
set -eu
cd "$(dirname "$0")/.."
new=build/OtterScreen.app
apps="$HOME/Applications"
agents="$HOME/Library/LaunchAgents"
saved="build/previous/$(date +%Y%m%d-%H%M%S)"

codesign --verify --strict "$new"
"$new/Contents/MacOS/OtterScreen" --self-test

running() { # nom de l'app
  ps -Ao pid=,comm= | awk -v b="$apps/$1.app/Contents/MacOS/$1" '{ pid = $1; sub(/^ *[0-9]+ +/, ""); if ($0 == b) print pid }'
}
stop() {
  for name in OtterScreen OtterwiseLive; do
    for pid in $(running "$name"); do kill -TERM "$pid"; done
  done
  for _ in 1 2 3 4 5 6 7 8 9 10; do
    [ -z "$(running OtterScreen)$(running OtterwiseLive)" ] && return 0
    sleep 0.5
  done
  return 1
}
stop || { echo "L'app ne s'est pas fermée, rien n'a été remplacé." >&2; exit 1; }

mkdir -p "$saved" "$apps"
for name in OtterScreen OtterwiseLive; do
  if [ -e "$apps/$name.app" ]; then mv "$apps/$name.app" "$saved/"; fi
done
for plist in com.otterwise.otterscreen.plist local.otterwise.live.plist; do
  if [ -e "$agents/$plist" ]; then cp -p "$agents/$plist" "$saved/"; fi
done

if ditto "$new" "$apps/OtterScreen.app" && codesign --verify --strict "$apps/OtterScreen.app" \
  && open -g "$apps/OtterScreen.app" && sleep 3 && [ -n "$(running OtterScreen)" ]; then
  echo "Installé. Version précédente : $saved"
else
  echo "Échec, retour à la version précédente." >&2
  stop || true
  if [ -e "$apps/OtterScreen.app" ]; then mv "$apps/OtterScreen.app" "$saved/echec.app"; fi
  rm -f "$agents/com.otterwise.otterscreen.plist"
  for plist in "$saved"/*.plist; do if [ -e "$plist" ]; then cp -p "$plist" "$agents/"; fi; done
  for name in OtterScreen OtterwiseLive; do
    if [ -e "$saved/$name.app" ]; then mv "$saved/$name.app" "$apps/"; open -g "$apps/$name.app"; fi
  done
  exit 1
fi
