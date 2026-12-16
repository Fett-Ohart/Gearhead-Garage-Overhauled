"""Builds the shipped semis, campers and RVs into an asset pack: each model (rigs_semis.py, rigs_campers.py,
rigs_rvs.py) goes through MAKE CAR (gh_remodel car), then into <assets>/cars/<folder>/ with its fixed save id
(semis 750-799, campers 800-849, RVs 850-899) and its "kind" row in cars/index.json. Enhanced only, like the bikes.
Run: python3 -I ship_rigs.py <assets out> <gh_remodel> [folder ...]  (folders: rebuild only those, keep the rest)"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rigs_semis  # noqa: E402
import rigs_campers  # noqa: E402
import rigs_rvs  # noqa: E402
import rigs_trailers  # noqa: E402
from rigkit import save_kind  # noqa: E402
from rig_upgrades import PERF  # noqa: E402


def part_name(p):
    return next((r["value"] for r in p.get("record", []) if r.get("tag") == 301), None)

# (folder, save id, min skill, kind, builder, inside parts). Ids never change once shipped: saves refer to them.
SHIPPED = [(stem, 750 + k, 2, "rig", fn, ()) for k, (stem, fn) in enumerate(rigs_semis.SEMIS)]
SHIPPED += [(stem, 800 + k, 0, "camper", fn, rigs_campers.INSIDE) for k, (stem, fn) in enumerate(rigs_campers.CAMPERS)]
SHIPPED += [(stem, 850 + k, 1, "rv", fn, rigs_rvs.INSIDE) for k, (stem, fn) in enumerate(rigs_rvs.RVS)]
# semi trailers (900-949) park in the Truck Yard; GH_SHIP_TRAILERS=0 leaves them out
if os.environ.get("GH_SHIP_TRAILERS", "1") != "0":
    SHIPPED += [(stem, 900 + k, 2, "semi_trailer", fn, ()) for k, (stem, fn) in enumerate(rigs_trailers.TRAILERS)]
RANGE = (750, 949)
# Who comes in when (Enhanced): campers from the start, RVs once 25 jobs are done, semis once Chapter 5 "Big Rigs"
# opens (it adds the "rigs" unlock); kinds "share" sets how often.
UNLOCK = {"rig": "rigs", "rv": "jobs25", "camper": "", "semi_trailer": "rigs"}
SECRET = {"airstream_clipper_1936", "gmc_motorhome_1973"}  # rare vehicles: only from their rare find
# factory colors (paint chart indexes, src/paint.cpp) by kind and era: what a customer may want back
FACTORY = {
    "rig": [(1969, [6, 3, 24, 26, 0, 15, 2, 9]), (1989, [26, 6, 0, 1, 13, 15, 17, 24]), (9999, [26, 0, 13, 1, 3, 17, 6])],
    "camper": [(1969, [25, 26, 22, 20, 23, 24, 10, 9]), (1989, [26, 25, 12, 9, 17, 13]), (9999, [26, 25, 13, 0])],
    "rv": [(1969, [26, 25, 22, 23, 24]), (1989, [26, 25, 12, 9, 6, 17, 13]), (9999, [26, 25, 13, 1])],
    "semi_trailer": [(1969, [26, 13, 6, 3, 15, 0]), (9999, [26, 13, 0, 6, 2, 15, 9, 24])],
}


def factory_colors(kind, name):
    import re
    yr = re.search(r"(19|20)\d\d", name)
    y = int(yr.group(0)) if yr else 1980
    return next(c for top, c in FACTORY[kind] if y <= top)


# standard-parts checklist exceptions (car.json "kit_skip": {label: reason})
KIT_SKIP = {"truck_camper": {"Axle": "sits in a pickup bed", "Wheels": "rides on the pickup", "Brakes": "the pickup brakes",
                             "Hitch": "tied down in the bed, no hitch"},
            "teardrop_1947": {"Windows": "porthole in the door"}}


def main(out, gh_remodel, only=()):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    todo = [b for b in SHIPPED if not only or b[0] in only]
    index = [r for r in index if not (RANGE[0] <= r.get("id", -1) <= RANGE[1] and (not only or r.get("folder") in only))]
    ids = {r["id"] for r in index}
    assert len({b[1] for b in SHIPPED}) == len(SHIPPED) and len({b[0] for b in SHIPPED}) == len(SHIPPED)
    with tempfile.TemporaryDirectory() as tmp:
        custom = os.path.join(tmp, "custom")
        for folder, vid, skill, kind, fn, inside in todo:
            assert vid not in ids, (folder, vid)
            m = fn()
            real_name = m.name
            m.name = folder
            path = os.path.join(tmp, folder + ".json")
            save_kind(m, path, kind, inside)
            r = subprocess.run([gh_remodel, "car", out, path, custom], capture_output=True, text=True)
            if r.returncode != 0:
                sys.exit(f"{folder}: {r.stderr.strip()}")
            src = os.path.join(custom, "cars", folder)
            cj = json.load(open(os.path.join(src, "car.json")))
            assert cj.get("kind") == kind, (folder, cj.get("kind"))
            cj.update({"id": vid, "name": real_name, "min_skill": skill})
            cj["factory_colors"] = factory_colors(kind, real_name)
            if kind == "rig":   # factory interior color (L3): black, gray, oxblood or cream cabs
                cj["interior_color"] = (0, 13, 3, 25)[sum(map(ord, folder)) % 4]
            # tire sizes (stance.h): Stock / Big on every wheel part; Huge only where it isn't silly (off-road teardrop)
            wheel_nodes = {w["node"].lstrip("^") for w in cj.get("wheels", [])}
            for p in cj.get("parts", []):
                if part_name(p) in wheel_nodes:
                    p["sizes"] = True
            cj["arch_room"] = 2 if folder in ("offroad_teardrop",) else 1
            caps = [n for n in ("Hubcaps", "Chrome Moon Caps", "Hub Caps", "Lug Nut Covers", "Chrome Wheel Liners")
                    if any(part_name(p) == n for p in cj.get("parts", []))]
            if caps:
                cj["with_wheel"] = caps
            if folder in KIT_SKIP:
                cj["kit_skip"] = KIT_SKIP[folder]
            mutex = {}
            for p in cj.get("parts", []):
                rv = {x["tag"]: x["value"] for x in p.get("record", [])}
                mutex[rv.get(300)] = rv.get(309, 0)
            for p in cj.get("parts", []):  # an attach on a part that has an upgrade is met by the upgrade (AMEA)
                rec = {x["tag"]: x for x in p.get("record", [])}
                deps = (rec.get(307, {}).get("value") or {}).get("ints", [])
                if 310 in rec and any(mutex.get(d) for d in deps):
                    rec[310]["value"] = 1
            for p in cj.get("parts", []):  # catalog upgrades: their HP / handling / looks (comfort inside)
                pf = PERF.get(part_name(p))
                if pf:
                    p["perf"] = {"hp": pf[0], "handling": pf[1], "looks": pf[2]}
            json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
            dst = os.path.join(out, "cars", folder)
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
            __import__('check_car').snap_made(dst)   # bolts onto the made meshes (rounded edges)
            row = {"folder": folder, "name": real_name, "id": vid, "min_skill": skill, "kind": kind}
            if folder in SECRET:
                row["unlock"] = "secret"
            elif UNLOCK[kind]:
                row["unlock"] = UNLOCK[kind]
            index.append(row)
            ids.add(vid)
            print(f"  {folder} ({vid}): {r.stdout.strip().split(': ', 1)[-1]}")
    json.dump(index, open(index_path, "w"), indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
