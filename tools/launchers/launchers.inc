# Shared by the double-click launchers: run from the folder the script is in, and show messages in a window
# (zenity on Mint/Ubuntu, else kdialog, else notify-send) since there's no terminal when double-clicked.
cd "$(dirname "$0")" || exit 1
say() {
    if command -v zenity >/dev/null 2>&1; then zenity --info --title="Gearhead Garage: Overhauled" --width=420 --text="$1" 2>/dev/null
    elif command -v kdialog >/dev/null 2>&1; then kdialog --title "Gearhead Garage: Overhauled" --msgbox "$1"
    elif command -v notify-send >/dev/null 2>&1; then notify-send "Gearhead Garage: Overhauled" "$1"
    else printf '%s\n' "$1"; fi
}
need_wine() {
    command -v wine >/dev/null 2>&1 && return 0
    say "Wine isn't installed. Install it from the Software Manager (search for wine), then try again."
    exit 1
}
