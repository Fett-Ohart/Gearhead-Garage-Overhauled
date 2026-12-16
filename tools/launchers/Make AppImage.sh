#!/bin/sh
# Makes GearheadGarage-Overhauled-x86_64.AppImage from the Linux program in this folder (the last packaging step, which
# needs appimagetool and can't be done in the cloud). The AppImage uses the assets/ and userdata/ folders beside it.
. "$(dirname "$0")/.launchers.inc"
[ -f ./gearhead ] || { say "The Linux program (gearhead) isn't in this folder."; exit 1; }
tool=./.appimagetool-x86_64.AppImage
url=https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
if [ ! -s "$tool" ]; then
    say "Downloading appimagetool (about 10 MB) from github.com/AppImage. Another message shows when the AppImage is made."
    if command -v curl >/dev/null 2>&1; then curl -fsSL -o "$tool.part" "$url"
    elif command -v wget >/dev/null 2>&1; then wget -q -O "$tool.part" "$url"
    else say "Neither curl nor wget is installed, so appimagetool can't be downloaded."; exit 1; fi
    [ -s "$tool.part" ] || { say "The appimagetool download failed. Check the internet connection and try again."; exit 1; }
    mv "$tool.part" "$tool"
fi
chmod +x "$tool"
app=$(mktemp -d)/GearheadGarageOverhauled.AppDir
mkdir -p "$app/usr/bin"
cp ./gearhead "$app/usr/bin/gearhead"
cp ./.gearhead.png "$app/gearhead.png"
printf '[Desktop Entry]\nType=Application\nName=Gearhead Garage: Overhauled\nComment=Fan rebuild of the 1999 car repair game\nExec=gearhead\nIcon=gearhead\nCategories=Game;Simulation;\nTerminal=false\n' > "$app/gearhead.desktop"
printf '#!/bin/sh\nhere=$(dirname "$(readlink -f "$0")")\nexec "$here/usr/bin/gearhead" "$@"\n' > "$app/AppRun"
chmod +x "$app/AppRun" "$app/usr/bin/gearhead"
# --appimage-extract-and-run: works without FUSE installed.
if ARCH=x86_64 "$tool" --appimage-extract-and-run --no-appstream "$app" GearheadGarage-Overhauled-x86_64.AppImage > appimage-log.txt 2>&1 &&
   [ -s GearheadGarage-Overhauled-x86_64.AppImage ]; then
    chmod +x GearheadGarage-Overhauled-x86_64.AppImage
    say "Made GearheadGarage-Overhauled-x86_64.AppImage in this folder. Double-click it to play; it uses the assets and userdata folders beside it."
else
    say "Making the AppImage failed. What went wrong is in appimage-log.txt in this folder."
fi
