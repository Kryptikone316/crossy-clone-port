#!/bin/bash
# Assembles package/ (what goes on the card: "Crossy Clone.sh" + crossy/). Needs build_sf3500.sh output and crossy.pak.
set -e
cd "$(dirname "$0")"
BIN=build-sf3500/crossy.stripped.mipsel
[ -f "$BIN" ] || { echo "build first: ./build_sf3500.sh"; exit 1; }
[ -f crossy.pak ] || { echo "missing crossy.pak: tools/build_assets.py crossy.pak"; exit 1; }
if grep -q CROSSY_MAXFRAMES "$BIN"; then echo "refusing to package a test build"; exit 1; fi
mkdir -p package/crossy/music
cp "package-src/Crossy Clone.sh" package/
cp package-src/run.sh package-src/README.txt package/crossy/
cp "$BIN" package/crossy/crossy.mipsel
cp crossy.pak boxart.png package/crossy/
cp music/*.ogg package/crossy/music/
mkdir -p package/crossy/lib package/crossy/licenses
cp package-src/lib/* package/crossy/lib/
cp package-src/licenses/* LICENSE package/crossy/licenses/
chmod +x "package/Crossy Clone.sh" package/crossy/run.sh package/crossy/crossy.mipsel
md5sum package/crossy/crossy.mipsel
du -sh package
echo "package ready: package/"
