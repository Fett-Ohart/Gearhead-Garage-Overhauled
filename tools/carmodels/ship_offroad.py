"""Builds the shipped off-road vehicles into an asset pack: ATVs and side-by-sides (ids 650-699, "kind": "atv"),
go-karts (700-749, "kart"), minibikes (542-549, bikes) and dune buggies (470-479, cars). Each model
(offroad_batch*.py) gets the bikes' style pass, goes through MAKE CAR (gh_remodel car), then into
<assets>/cars/<folder>/ with its fixed save id and a row in cars/index.json. All of them are Enhanced only (the game
hides every type but car in Original mode, and the buggies by their "enhanced" flag).
Also writes the Model Creator starters for the new types into <assets>/kinds/ (data/kinds/*.model.json in the repo).
Run: python3 -I ship_offroad.py <assets out> <gh_remodel> [folder ...]  (folders: rebuild only those, keep the rest)
     python3 -I ship_offroad.py --starters <data/kinds dir>"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bikestyle  # noqa: E402
import offroad_batch1  # noqa: E402
import offroad_colors  # noqa: E402
import bikeart  # noqa: E402
import holiday_bike  # noqa: E402
import partlib_bike  # noqa: E402
import bike_upgrades  # noqa: E402
import offroad_extras  # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
import mounts  # noqa: E402
import bolt_standard  # noqa: E402

# makers' wordmarks for the off-road line-up (field, letters, edge, font, text), next to the bike makes
bikeart.MAKES.update({
    "Polaris": ((24, 24, 26), (236, 236, 232), (28, 64, 160), bikeart.FONT_BOLD, "POLARIS"),
    "John Deere": ((40, 110, 50), (250, 214, 30), (250, 214, 30), bikeart.FONT_BOLD, "JOHN DEERE"),
    "Manco": ((236, 236, 232), (196, 22, 30), (196, 22, 30), bikeart.FONT_BOLD, "MANCO"),
    "Carter": ((20, 20, 22), (250, 214, 30), (250, 214, 30), bikeart.FONT_BOLD, "CARTER"),
    "Yerf-Dog": ((24, 24, 26), (236, 122, 30), (236, 122, 30), bikeart.FONT_BOLD, "YERF-DOG"),
    "Rupp": ((236, 236, 232), (196, 22, 30), bikeart.CHROME_HI, bikeart.FONT_SERIF, "Rupp"),
    "Taco": ((196, 22, 30), (240, 240, 240), bikeart.CHROME_HI, bikeart.FONT_BOLD, "TACO"),
    "Volkswagen": ((28, 60, 140), (240, 240, 240), bikeart.CHROME_HI, bikeart.FONT_BOLD, "VW"),
    "Baja": ((20, 20, 22), (236, 236, 232), (196, 22, 30), bikeart.FONT_BOLD, "BAJA"),
    "Coleman": ((196, 22, 30), (240, 240, 240), (240, 240, 240), bikeart.FONT_BOLD, "COLEMAN"),
    "Meyers": ((236, 236, 232), (30, 30, 34), (236, 122, 30), bikeart.FONT_SERIF, "Meyers Manx"),
    "Empi": ((20, 20, 22), (220, 186, 70), (220, 186, 70), bikeart.FONT_BOLD, "EMPI"),
    "Sand Rail": ((20, 20, 22), bikeart.CHROME_HI, (196, 22, 30), bikeart.FONT_BOLD, "SAND RAIL"),
    "Sprint": ((236, 236, 232), (28, 64, 160), (196, 22, 30), bikeart.FONT_BOLD, "SPRINT"),
    "Fun Kart": ((24, 24, 26), (250, 214, 30), (250, 214, 30), bikeart.FONT_BOLD, "FUN KART"),
})


def offroad_art(m):
    bikeart.dress_bike(m)
    assert len(m.pieces) <= 1000, (m.name, len(m.pieces))  # Model Creator cap (kMaxPieces)

# (folder, save id, min skill (1 = Handy), builder). Ids never change once shipped: saves refer to them.
SHIPPED = list(offroad_batch1.VEHICLES)
for mod in ("offroad_batch2", "offroad_batch3", "offroad_batch4", "offroad_batch5", "offroad_holiday"):
    try:
        SHIPPED += __import__(mod).VEHICLES
    except ModuleNotFoundError:
        pass

RANGES = {"atv": (650, 699), "kart": (700, 749), "bike": (542, 549), "car": (470, 479)}


def kind_of(vid):
    for k, (a, b) in RANGES.items():
        if a <= vid <= b:
            return k
    raise ValueError(vid)


def main(out, gh_remodel, only=()):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    rebuilt = [v for v in SHIPPED if not only or v[0] in only]
    ours = {v[1] for v in SHIPPED}
    index = [r for r in index if not (r.get("id") in ours and (not only or r.get("folder") in only))]
    ids = {r["id"] for r in index}
    assert len({v[1] for v in SHIPPED}) == len(SHIPPED) and len({v[0] for v in SHIPPED}) == len(SHIPPED)
    with tempfile.TemporaryDirectory() as tmp:
        custom = os.path.join(tmp, "custom")
        for folder, vid, skill, fn in rebuilt:
            kind = kind_of(vid)
            assert vid not in ids, (folder, vid)
            m = fn()
            assert m.kind == kind, (folder, m.kind, kind)
            if kind == "bike":
                bike_upgrades.complete(m)  # minibikes: the bikes' full parts range (data/kinds/bike.json)
            offroad_extras.apply(m, kind)  # beadlocks, clutch kits, snorkels, disc brakes, spare tires, sun tops
            if os.environ.get("GH_BIKE_STYLE", "1") != "0":
                bikestyle.style(m)
            offroad_art(m)  # painted picture art: maker badges, lamp lenses, license plates (as the bikes)
            if os.environ.get("GH_BIKE_HOLIDAY", "1") != "0":   # holiday bolt-ons where it has the spot (as the bikes)
                holiday_bike.add_bike_holiday(m, {"Bunny Ears"} if folder == "bunny_buggy" else ())
            if os.environ.get("GH_PARTS_LIBRARY", "1") != "0":   # detailed parts in the new kit style (as the bikes)
                partlib_bike.detail_bike(m)
            mounts.attach_floating(m)   # a bracket for any part that would hang in the air
            if os.environ.get("GH_BOLT_STANDARD", "1") != "0":   # every part's bolts in range (data/parts/bolt_standard.json)
                bolt_standard.enforce(m, kind)
            real_name = m.name
            m.name = folder
            path = os.path.join(tmp, folder + ".json")
            m.save(path)
            r = subprocess.run([gh_remodel, "car", out, path, custom], capture_output=True, text=True)
            if r.returncode != 0:
                sys.exit(f"{folder}: {r.stderr.strip()}")
            src = os.path.join(custom, "cars", folder)
            cj = json.load(open(os.path.join(src, "car.json")))
            assert cj.get("kind", "car") == kind, (folder, cj.get("kind"))
            cj.update({"id": vid, "name": real_name, "min_skill": skill})
            if folder in offroad_colors.COLORS:
                cj["factory_colors"] = offroad_colors.COLORS[folder]  # factory paint
            if folder in getattr(offroad_colors, "MONTHS", {}):
                cj["months"] = offroad_colors.MONTHS[folder]  # a seasonal vehicle (the holiday buggies)
            if getattr(m, "kit_skip", None):
                cj["kit_skip"] = m.kit_skip  # standard items it can't sensibly have, with the reason
            if kind == "car":
                cj["enhanced"] = True  # buggies: Enhanced only, like the other new vehicles
            json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
            dst = os.path.join(out, "cars", folder)
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
            __import__('check_car').snap_made(dst)   # bolts onto the made meshes (rounded edges)
            row = {"folder": folder, "name": real_name, "id": vid, "min_skill": skill, "kind": kind}
            if kind == "car":
                row["enhanced"] = True
            if "months" in cj:
                row["months"] = cj["months"]
            index.append(row)
            ids.add(vid)
            print(f"  {folder} ({vid}): {r.stdout.strip().split(': ', 1)[-1]}")
    json.dump(index, open(index_path, "w"), indent=1)


def sync_kinds(out, data_kinds):
    """Copies data/kinds/*.json into <out>/kinds with index.json, as build_assets does."""
    kdir = os.path.join(out, "kinds")
    os.makedirs(kdir, exist_ok=True)
    kinds = []
    for f in sorted(os.listdir(data_kinds)):
        if f.endswith(".json"):
            shutil.copy(os.path.join(data_kinds, f), os.path.join(kdir, f))
            if not f.endswith(".model.json"):
                kinds.append(f[:-5])
    json.dump(kinds, open(os.path.join(kdir, "index.json"), "w"))


if __name__ == "__main__":
    if sys.argv[1] == "--starters":
        import offroad_starters
        offroad_starters.write_all(sys.argv[2])
    elif sys.argv[1] == "--sync-kinds":
        sync_kinds(sys.argv[2], sys.argv[3])
    else:
        main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
