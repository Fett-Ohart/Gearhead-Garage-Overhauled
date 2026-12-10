#!/usr/bin/env bash
# Exports every decompiled function of ghg.exe from Ghidra, with addresses.
# Close Ghidra first if you use --project (the project can't be open twice).
#
#   ./export-ghidra.sh --project <project folder> <project name> <program name>
#       uses your existing Ghidra project, so your renamed functions are kept (recommended)
#   ./export-ghidra.sh /path/to/unpacked/ghg.exe
#       fresh analysis in a throwaway project (slower, no renames)
#
# Output goes to ~/Downloads/gearhead/_ghidra-export (change with GHG_EXPORT_DIR=...).
# If Ghidra isn't found, run with GHIDRA_HOME=/path/to/ghidra_12.2_PUBLIC
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${GHG_EXPORT_DIR:-$HOME/Downloads/gearhead/_ghidra-export}"
if [ -n "${GHIDRA_HOME:-}" ]; then
  AH="$GHIDRA_HOME/support/analyzeHeadless"
else
  AH="$(find "$HOME" /opt /usr/local /usr/share -maxdepth 8 -type f -name analyzeHeadless -path '*support*' 2>/dev/null | sort | tail -n1)"
fi
[ -n "$AH" ] && [ -x "$AH" ] || { echo "Can't find Ghidra. Run again with GHIDRA_HOME=/path/to/ghidra_12.2_PUBLIC"; exit 1; }
mkdir -p "$OUT"
LOG="$OUT/export.log"
if [ "${1:-}" = "--project" ]; then
  [ $# -eq 4 ] || { echo "Usage: $0 --project <project folder> <project name> <program name>"; exit 1; }
  "$AH" "$2" "$3" -process "$4" -noanalysis -readOnly -scriptPath "$HERE" -postScript ExportDecompiled.java "$OUT" 2>&1 | tee "$LOG"
else
  EXE="${1:-}"
  [ -f "$EXE" ] || { echo "Usage: $0 /path/to/unpacked/ghg.exe   (or --project, see the top of this file)"; exit 1; }
  TMP="$(mktemp -d)"
  "$AH" "$TMP" ghg_export -import "$EXE" -scriptPath "$HERE" -postScript ExportDecompiled.java "$OUT" -deleteProject 2>&1 | tee "$LOG"
  rm -rf "$TMP"
fi
echo
echo "Finished. Files are in $OUT:"
ls -lh "$OUT"
