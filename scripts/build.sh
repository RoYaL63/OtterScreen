#!/bin/sh
# Compile, assemble et signe build/OtterwiseLive.app.
# MEDIA=/chemin sh scripts/build.sh pour utiliser un autre jeu de vidéos.
set -eu
cd "$(dirname "$0")/.."
media=${MEDIA:-Media}
app=build/OtterwiseLive.app

for place in "" Refuge Library Roof; do
  for file in Day.mp4 DayEco.mp4 Day.png Night.mp4 NightEco.mp4 Night.png Thumb.png; do
    [ -f "$media/$place$file" ] || { echo "Média manquant : $media/$place$file" >&2; exit 1; }
  done
done
if [ -z "${MEDIA:-}" ]; then (cd Media && shasum -a 256 -c --quiet ../MEDIA.sha256); fi

swift build -c release --product OtterwiseLive
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp Support/Info.plist "$app/Contents/Info.plist"
cp "$(swift build -c release --show-bin-path)/OtterwiseLive" "$app/Contents/MacOS/"
cp -c "$media"/*.mp4 "$media"/*.png "$app/Contents/Resources/"
codesign --force --sign "${SIGN_IDENTITY:--}" "$app"
codesign --verify --strict "$app"
echo "OK : $app"
