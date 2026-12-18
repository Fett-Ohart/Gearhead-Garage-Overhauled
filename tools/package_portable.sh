#!/bin/sh
# The portable folder: Linux and Windows programs side by side, sharing one assets/ and one userdata/ (settings
# and mechanics), so it can live on a USB stick and be played on either system. Not a release.
# Usage: sh tools/package_portable.sh <name> <linux binary> <windows gearhead.exe or -> <asset pack> <out dir>
# If <out dir>/GearheadGarage-Overhauled-x86_64.AppImage exists (tools/make_appimage.sh), it goes in as well.
# GH_TESTS_EXE=<gh_tests.exe> adds the Windows unit tests (run-tests.bat, TESTING-WINDOWS.txt).
# GH_ZIP=1 also makes <name>.zip (Windows opens zip files itself; .tar.gz needs Windows 10 or newer).
set -e
name=$1; bin=$2; exe=$3; pack=$4; out=$5
[ -n "$out" ] || { echo "usage: package_portable.sh name linux-binary windows-exe pack outdir"; exit 2; }
# The 4x upscaled art (tools/upscale_art.py, hd/gfx/...) is what keeps letters, pointers and screens sharp; every
# release through 1.3 went out without it and players saw blocky, pixelated text. GH_NO_HD=1 packs without it on purpose.
if [ -z "$GH_NO_HD" ]; then
    for f in hd/gfx/Gfx24/fonts/standard.png hd/gfx/Gfx24/fonts/tinywhite.png hd/gfx/Gfx24/pointers/wrench.png hd/gfx/Gfx24/workshop.png; do
        [ -f "$pack/$f" ] || { echo "package_portable.sh: $pack has no $f (the upscaled art is missing; see tools/upscale_art.py, or GH_NO_HD=1)"; exit 3; }
    done
fi
work=$(mktemp -d)
dst="$work/$name"
mkdir -p "$dst/userdata" "$dst/assets"
cp "$bin" "$dst/gearhead"
strip "$dst/gearhead" 2>/dev/null || true
chmod +x "$dst/gearhead"
if [ "$exe" != "-" ]; then
    cp "$exe" "$dst/gearhead.exe"
    x86_64-w64-mingw32-strip "$dst/gearhead.exe" 2>/dev/null || true
fi
if [ -n "$GH_TESTS_EXE" ]; then
    cp "$GH_TESTS_EXE" "$dst/gh_tests.exe"
    x86_64-w64-mingw32-strip "$dst/gh_tests.exe" 2>/dev/null || true
    printf '@echo off\r\ncd /d "%%~dp0"\r\necho Running the unit tests, this takes a minute...\r\ngh_tests.exe > gh_tests-result.txt 2>&1\r\ntype gh_tests-result.txt | findstr /c:"checks,"\r\necho The full result is in gh_tests-result.txt\r\npause\r\n' > "$dst/run-tests.bat"
    sed 's/$/\r/' "$(dirname "$0")/windows-testing.txt" > "$dst/TESTING-WINDOWS.txt"
    L="$(dirname "$0")/launchers"
    cp "$L/launchers.inc" "$dst/.launchers.inc"
    cp "$L"/Windows\ test\ *.sh "$L/Play (Direct3D 12).bat" "$dst/"
    chmod +x "$dst"/Windows\ test\ *.sh
fi
cp "$(dirname "$0")/launchers/Play.sh" "$dst/" && chmod +x "$dst/Play.sh"
cp "$(dirname "$0")/launchers/launchers.inc" "$dst/.launchers.inc"
cp "$(dirname "$0")/launchers/Make AppImage.sh" "$dst/" && chmod +x "$dst/Make AppImage.sh"
python3 -I "$(dirname "$0")/make_icon.py" "$pack" "$dst/.gearhead.png"
[ -f "$out/GearheadGarage-Overhauled-x86_64.AppImage" ] && cp "$out/GearheadGarage-Overhauled-x86_64.AppImage" "$dst/" && chmod +x "$dst/GearheadGarage-Overhauled-x86_64.AppImage"
# Everything in the pack the game reads (gap check P9: a fixed list here had fallen behind and left out vehicle
# types, UI styles, faces, people, talk, dyno data and scene textures). Left out: the original 8-bit art and sound,
# the raw update files, the original's sample mechanic and caches; MANIFEST.txt is made fresh below.
( cd "$pack" && find . -type f ! -path './updates/*' ! -path './mechanics/*' ! -path './sound/Sound8/*' ! -path './gfx/Gfx8/*' \
    ! -path './gfx/Pal.bmp' ! -path './cache/*' ! -path './hd/sound/Sound8/*' ! -name MANIFEST.txt | sed 's|^\./||' ) |
  while read -r f; do mkdir -p "$dst/assets/$(dirname "$f")"; cp "$pack/$f" "$dst/assets/$f"; done
( cd "$dst/assets" && find . -type f ! -name MANIFEST.txt | sed 's|^\./||' | sort | while read -r f; do
    printf '%s  %s\n' "$(sha256sum "$f" | cut -c1-64)" "$f"; done > MANIFEST.txt )
cat > "$dst/README.txt" <<TXT
Gearhead Garage: Overhauled - $name (not a release)

Linux:    double-click Play.sh (or gearhead, or the .AppImage if there is one);
          Make AppImage.sh turns the Linux program into GearheadGarage-Overhauled-x86_64.AppImage
Windows:  gearhead.exe (needs a graphics driver with Vulkan or Direct3D 12)
Both use the same assets/ and userdata/ folders here, so mechanics and settings carry over between them.

Mouse: right button + drag in a 3D view   turn around the car
       wheel in a 3D view                 zoom
Keys:  arrow keys    turn the view
       F1 / F2 / F3  sharp / smooth / pixel scaling
       F4            upscaled / original art
       F11           fullscreen on/off
       Esc           put down the Air Ratchet (bolts back as they were), otherwise the menu (Settings, Saves, Records, Quit)
Photos from the Camera tool are saved in userdata/SnapShots/<mechanic>/.
Car Editor (sign-in screen): your own cars are kept in userdata/custom/; cars to import (SpecEd .spec + .3ds,
.3ds, .gltf / .glb, .obj) go in userdata/import/.

If something goes wrong, userdata/gearhead.log says what happened (the run before is in gearhead.old.log).
On Linux you can also run it from a terminal and copy what it prints:
       cd $name && ./gearhead
TXT
mkdir -p "$out"
tar czf "$out/$name.tar.gz" -C "$work" "$name"
if [ -n "$GH_ZIP" ]; then (cd "$work" && rm -f "$out/$name.zip" && zip -qr -9 "$out/$name.zip" "$name"); ls -la "$out/$name.zip"; fi
rm -rf "$work"
ls -la "$out/$name.tar.gz"
