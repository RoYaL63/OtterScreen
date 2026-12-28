#!/bin/sh
# Construit l'app puis build/OtterScreen.dmg, le fichier proposé au téléchargement.
# À lancer sur un Mac qui a Media/ : les vidéos ne sont pas dans git, donc GitHub ne peut pas le faire.
set -eu
cd "$(dirname "$0")/.."
dmg=build/OtterScreen.dmg

sh scripts/build.sh

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -Rc build/OtterScreen.app "$work/"
ln -s /Applications "$work/Applications"

rm -f "$dmg"
hdiutil create -quiet -srcfolder "$work" -volname OtterScreen -fs HFS+ -format UDZO "$dmg"
hdiutil verify -quiet "$dmg"
echo "OK : $dmg, $(($(stat -f %z "$dmg") / 1000000)) Mo (à reporter dans DOWNLOAD_MB de site/build.py)"
