#!/bin/sh
# Tests de la logique, puis vérification du bundle assemblé (aucune fenêtre affichée).
set -eu
cd "$(dirname "$0")/.."

# Sans Xcode, SwiftPM ne trouve pas seul le plugin de macros de Swift Testing.
plugin="$(xcode-select -p)/usr/lib/swift/host/plugins/testing/libTestingMacros.dylib"
if [ -f "$plugin" ]; then
  swift test -Xswiftc -load-plugin-library -Xswiftc "$plugin"
else
  swift test
fi
build/OtterwiseLive.app/Contents/MacOS/OtterwiseLive --self-test
