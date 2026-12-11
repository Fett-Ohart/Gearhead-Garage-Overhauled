#!/bin/sh
# The portable folder: Linux and Windows programs side by side, sharing one assets/ and one userdata/ (settings
# and mechanics), so it can live on a USB stick and be played on either system. Not a release.
# Usage: sh tools/package_portable.sh <name> <linux binary> <windows gearhead.exe or -> <asset pack> <out dir>
# If <out dir>/GearheadGarage-x86_64.AppImage exists (tools/make_appimage.sh), it goes in as well.
set -e
name=$1; bin=$2; exe=$3; pack=$4; out=$5
[ -n "$out" ] || { echo "usage: package_portable.sh name linux-binary windows-exe pack outdir"; exit 2; }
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
[ -f "$out/GearheadGarage-x86_64.AppImage" ] && cp "$out/GearheadGarage-x86_64.AppImage" "$dst/" && chmod +x "$dst/GearheadGarage-x86_64.AppImage"
( cd "$pack" && find gfx/Gfx24 sound/Sound16 ui cars jobs decals scenes/*/ scenes/clouds.jpg hd/gfx hd/cars hd/scenes hd/jobs hd/decals -type f 2>/dev/null ) |
  while read -r f; do mkdir -p "$dst/assets/$(dirname "$f")"; cp "$pack/$f" "$dst/assets/$f"; done
( cd "$dst/assets" && find . -type f ! -name MANIFEST.txt | sed 's|^\./||' | sort | while read -r f; do
    printf '%s  %s\n' "$(sha256sum "$f" | cut -c1-64)" "$f"; done > MANIFEST.txt )
cat > "$dst/README.txt" <<TXT
Gearhead Garage rebuild - $name (not a release)

Linux:    ./gearhead   (or the .AppImage, if there is one)
Windows:  gearhead.exe (needs a graphics driver with Vulkan)
Both use the same assets/ and userdata/ folders here, so mechanics and settings carry over between them.

Mouse: right button + drag in a 3D view   turn around the car
       wheel in a 3D view                 zoom
Keys:  arrow keys    turn the view
       F1 / F2 / F3  sharp / smooth / pixel scaling
       F4            upscaled / original art
       F11           fullscreen on/off
       Esc           put down the Air Ratchet (bolts back as they were), otherwise quit
Photos from the Camera tool are saved in userdata/SnapShots/<mechanic>/.

If something goes wrong, userdata/gearhead.log says what happened (the run before is in gearhead.old.log).
On Linux you can also run it from a terminal and copy what it prints:
       cd $name && ./gearhead
TXT
mkdir -p "$out"
tar czf "$out/$name.tar.gz" -C "$work" "$name"
rm -rf "$work"
ls -la "$out/$name.tar.gz"
