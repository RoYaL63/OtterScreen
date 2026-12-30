#!/bin/sh
# Contrôle les médias, compile, assemble et signe build/OtterScreen.app.
set -eu
cd "$(dirname "$0")/.."
app=build/OtterScreen.app

python3 scripts/scene.py check
swift build -c release --product OtterScreen
bin=$(swift build -c release --show-bin-path)

rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources/Scenes"
cp Support/Info.plist "$app/Contents/Info.plist"
cp "$bin/OtterScreen" "$app/Contents/MacOS/"
# Comme dans OtterIsland, garder les illustrations jour et nuit avec le moteur.
cp -R "$bin/OtterScreen_OtterScreenKit.bundle" "$app/Contents/Resources/"
cp scenes.json "$app/Contents/Resources/"
for scene in Media/*/; do cp -Rc "${scene%/}" "$app/Contents/Resources/Scenes/"; done
codesign --force --sign "${SIGN_IDENTITY:--}" "$app"
codesign --verify --strict "$app"
echo "OK : $app"
