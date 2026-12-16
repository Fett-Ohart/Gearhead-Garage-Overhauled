#!/bin/sh
# Build the Enhanced look of every official car into the asset pack (<assets>/remodel/cars/<car>/).
# Usage: tools/remodel/remodel_all.sh <assets/out> <gh_remodel binary> [car ...]   (needs python3 + numpy)
# Per car: export the official model as a Model Creator remodel file, remodel it (remodel_car.py: outer panels,
# tires and rims, spare panels, and every other piece incl. the Model in Photo figure via smooth_parts.py), write the
# glTF + car.json copy (gh_remodel make), then snap bolts that float off or sink into their parts (fix_bolts.py).
# About 15 s a car; the pack is about 125 MB (all 14 cars).
# The game loads these in Enhanced only; a player's own remodel in userdata/custom/hd/cars wins over them.
set -e
assets=$(cd "$1" && pwd); tool=$2; shift 2
here=$(cd "$(dirname "$0")" && pwd)
cars="$*"   # default: the official cars (bikes and other kinds are left out)
[ -n "$cars" ] || cars=$(python3 -c "import json,sys;print(' '.join(c['folder'] for c in json.load(open(sys.argv[1])) if c.get('kind', 'car') == 'car'))" "$assets/cars/index.json")
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/custom" "$assets/remodel/cars"
for c in $cars; do
  "$tool" export "$assets" "$c" "$work/$c.json" >/dev/null
  python3 -I "$here/remodel_car.py" "$work/$c.json" "$work/$c-r.json" "$c" >"$work/$c.log"
  "$tool" make "$assets" "$work/$c-r.json" "$work/custom" | sed "s/^/$c: /"
  python3 -I "$here/fix_bolts.py" "$work/custom/hd/cars/$c/car.json" "$work/$c-r.json" 2.0 1.0 "$work/$c.json" | tail -1 | sed "s/^/$c: /"
  python3 -I "$here/bolt_pass.py" "$work/custom/hd/cars/$c/car.json" "$work/$c-r.json" | sed "s/^/$c: /"
  rm -rf "$assets/remodel/cars/$c"
  mv "$work/custom/hd/cars/$c" "$assets/remodel/cars/$c"
  # bolts a little off the smoothed meshes (rounded edges, lifted bolts) onto the made mesh
  python3 -I -c "import sys; sys.path.insert(0, '$here/../carmodels'); import check_car; check_car.snap_made(sys.argv[1], reach=40)" "$assets/remodel/cars/$c"
done
