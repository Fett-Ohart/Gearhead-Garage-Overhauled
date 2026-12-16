#!/bin/sh
# Make a play-test build: a portable folder with the game, its player folder and the parts of the
# asset pack the game uses so far. Not a release.
# Usage: sh tools/package_test.sh <name> <built gearhead binary> <asset pack> <out dir>
set -e
name=$1; bin=$2; pack=$3; out=$4
[ -n "$out" ] || { echo "usage: package_test.sh name binary pack outdir"; exit 2; }
work=$(mktemp -d)
dst="$work/$name"
mkdir -p "$dst/userdata" "$dst/assets"
cp "$bin" "$dst/gearhead"
strip "$dst/gearhead" 2>/dev/null || true
# Parts of the pack in use: screens, sounds, screen layouts, cars, converted scenes, upscaled art for those.
( cd "$pack" && find gfx/Gfx24 sound/Sound16 ui cars jobs story manual scenes/*/ scenes/clouds.jpg remodel parts hd/gfx hd/cars hd/scenes hd/jobs hd/manual -type f 2>/dev/null ) |
  while read -r f; do mkdir -p "$dst/assets/$(dirname "$f")"; cp "$pack/$f" "$dst/assets/$f"; done
( cd "$dst/assets" && find . -type f ! -name MANIFEST.txt | sed 's|^\./||' | sort | while read -r f; do
    printf '%s  %s\n' "$(sha256sum "$f" | cut -c1-64)" "$f"; done > MANIFEST.txt )
cat > "$dst/README.txt" <<TXT
Gearhead Garage: Overhauled - $name (test build, not a release)

Run:   ./gearhead
Mouse: right button + drag in a 3D view   turn around the car
       wheel in a 3D view                 zoom
Keys:  F1 / F2 / F3  sharp / smooth / pixel scaling
       F4            upscaled / original art
       F11           fullscreen on/off
       Esc           quit

Settings and mechanics are kept in userdata/ (this folder is portable).
If something goes wrong, run it from a terminal and copy what it prints:
       cd $name && ./gearhead
TXT
mkdir -p "$out"
tar czf "$out/$name-linux.tar.gz" -C "$work" "$name"
rm -rf "$work"
ls -la "$out/$name-linux.tar.gz"
