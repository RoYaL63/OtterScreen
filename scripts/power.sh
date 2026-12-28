#!/bin/sh
# Mesure ce que l'animation coûte en énergie : sh scripts/power.sh [séries] [décor]
# Ne pas toucher au Mac pendant la mesure. Les chiffres vont dans site/power.json.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
swiftc -O -swift-version 5 scripts/power.swift -o build/power
build/power "$@"
