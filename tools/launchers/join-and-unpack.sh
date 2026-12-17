#!/bin/sh
# Double-click: joins the downloaded parts, checks them and unpacks the game folder next to them.
cd "$(dirname "$0")" || exit 1
say() {
    if command -v zenity >/dev/null 2>&1; then zenity --info --title="Gearhead Garage: Overhauled" --width=420 --text="$1" 2>/dev/null
    elif command -v notify-send >/dev/null 2>&1; then notify-send "Gearhead Garage: Overhauled" "$1"
    else printf '%s\n' "$1"; fi
}
set -- *.tar.gz.part00
[ -f "$1" ] || { say "No parts found next to this script."; exit 1; }
name=${1%.part00}
[ -f SHA256SUMS ] || { say "SHA256SUMS is missing. Download it from the same release page into this folder, then run this again."; exit 1; }
cat "$name".part* > "$name" || { say "Couldn't join the parts (disk full?)."; exit 1; }
if ! sha256sum -c SHA256SUMS >/dev/null 2>&1; then
    rm -f "$name"
    say "The parts don't match the checksum. One of them is probably missing or didn't download fully."
    exit 1
fi
tar xzf "$name" || { say "Unpacking failed."; exit 1; }
rm -f "$name"
say "Done. The game is in the folder ${name%.tar.gz}. Open it and double-click Play.sh."
