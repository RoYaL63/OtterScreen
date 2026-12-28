#!/bin/sh
# Contrôle les médias, compile, assemble et signe build/OtterwiseLive.app.
set -eu
cd "$(dirname "$0")/.."
app=build/OtterwiseLive.app

python3 scripts/scene.py check
swift build -c release --product OtterwiseLive

rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources/Scenes"
cp Support/Info.plist "$app/Contents/Info.plist"
cp "$(swift build -c release --show-bin-path)/OtterwiseLive" "$app/Contents/MacOS/"
cp scenes.json "$app/Contents/Resources/"
for scene in Media/*/; do cp -Rc "${scene%/}" "$app/Contents/Resources/Scenes/"; done
codesign --force --sign "${SIGN_IDENTITY:--}" "$app"
codesign --verify --strict "$app"
echo "OK : $app"
