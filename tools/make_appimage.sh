#!/bin/sh
# Linux AppImage of the game program. The AppImage holds only the program; like the plain build it looks for
# assets/ and userdata/ beside itself (beside the .AppImage file), so it drops into the portable folder.
# Usage: sh tools/make_appimage.sh <built gearhead binary> <asset pack> <out dir>
# Needs appimagetool (https://github.com/AppImage/appimagetool) on PATH or in $APPIMAGETOOL for the last step;
# without it the AppDir is left in <out dir>/GearheadGarageOverhauled.AppDir ready for it.
set -e
bin=$1; pack=$2; out=$3
[ -n "$out" ] || { echo "usage: make_appimage.sh binary pack outdir"; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
app="$out/GearheadGarageOverhauled.AppDir"
rm -rf "$app"
mkdir -p "$app/usr/bin"
cp "$bin" "$app/usr/bin/gearhead"
strip "$app/usr/bin/gearhead" 2>/dev/null || true
python3 -I "$here/make_icon.py" "$pack" "$app/gearhead.png"
cat > "$app/gearhead.desktop" <<TXT
[Desktop Entry]
Type=Application
Name=Gearhead Garage: Overhauled
Comment=Fan rebuild of the 1999 car repair game
Exec=gearhead
Icon=gearhead
Categories=Game;Simulation;
Terminal=false
TXT
cat > "$app/AppRun" <<'TXT'
#!/bin/sh
here=$(dirname "$(readlink -f "$0")")
exec "$here/usr/bin/gearhead" "$@"
TXT
chmod +x "$app/AppRun" "$app/usr/bin/gearhead"
tool=${APPIMAGETOOL:-$(command -v appimagetool || true)}
if [ -n "$tool" ]; then
    ARCH=x86_64 "$tool" --no-appstream "$app" "$out/GearheadGarage-Overhauled-x86_64.AppImage"
    ls -la "$out/GearheadGarage-Overhauled-x86_64.AppImage"
else
    echo "appimagetool not found: AppDir left at $app"
fi
