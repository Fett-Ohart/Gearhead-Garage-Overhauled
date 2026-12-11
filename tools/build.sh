#!/bin/sh
# Build the game. Usage: tools/build.sh [linux|windows|sanitize] [build-dir]
# Build folders default to /tmp (fast local disk). Set SDL3_SRC to a local SDL checkout to skip downloading.
set -e
cd "$(dirname "$0")/.."
kind=${1:-linux}
dir=${2:-/tmp/gearhead-build-$kind}
extra=""
[ -n "$SDL3_SRC" ] && extra="-DFETCHCONTENT_SOURCE_DIR_SDL3=$SDL3_SRC"
case "$kind" in
  linux)    cmake -S . -B "$dir" -G Ninja $extra ;;
  sanitize) cmake -S . -B "$dir" -G Ninja -DGH_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug $extra ;;
  windows)  cmake -S . -B "$dir" -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake -DGH_TESTS=OFF $extra ;;
  *) echo "unknown build kind $kind"; exit 2 ;;
esac
cmake --build "$dir"
if [ "$kind" != windows ]; then (cd "$dir" && ctest --output-on-failure); fi
echo "built in $dir"
