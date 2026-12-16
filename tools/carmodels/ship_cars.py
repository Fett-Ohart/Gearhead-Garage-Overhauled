"""Builds the shipped 2002-2010 cars into an asset pack: each car's model (cars_2000s.py, cars_batch1..15.py) goes through
MAKE CAR (gh_remodel car, the Model Creator's own steps: one car per trim, the parts library's tires and rims fitted as
the car's kit), then into <assets>/cars/<folder>/ (+ parts/cars/<folder>/, its kit) with its fixed save id (200-299) and
a "set": "2000s" row in cars/index.json. The set takes its share of the car picks (data/kinds/car.json "sets"), so the 14
official cars still come up in about 4 car jobs in 10. New cars are Enhanced only: the game hides them in Original mode.
Each car is checked with check_car.py (bolts on their parts, nothing floating, the workshop rules); a problem stops it.
Run: python3 -I ship_cars.py <assets out> <gh_remodel> [folder ...]  (folders: rebuild only those, keep the rest;
a car with trims is named by its model, e.g. crown_victoria). GH_SHIP_JOBS: cars built at once (default: CPUs)."""
import importlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import check_car  # noqa: E402

MODULES = ["cars_2000s"] + [f"cars_batch{i}" for i in range(1, 16)]
SET = "2000s"
FIRST_ID, LAST_ID = 200, 299
# Save ids by folder (a trim's folder is <model>_<trim>). Ids never change once shipped: saves refer to them.
IDS = {
    "scion_xb": 200,
    "crown_victoria_sedan": 201,
    "crown_victoria_police": 202,
    "crown_victoria_taxi": 203,
    "jeep_wrangler": 204,
    "ford_f150_2004": 205,
    "ford_e150_van": 206,
    "chrysler_300": 207,
    "chevrolet_impala": 208,
    "chevrolet_silverado": 209,
    "honda_civic": 210,
    "chevrolet_cobalt": 211,
    "ford_mustang_2005": 212,
    "toyota_camry_2007": 213,
    "chrysler_pt_cruiser": 214,
    "dodge_ram_2003": 215,
    "hummer_h2": 216,
    "dodge_charger_2006": 217,
    "dodge_challenger_2008": 218,
    "chevrolet_camaro_2010": 219,
    "toyota_prius_2004": 220,
    "ford_explorer_2002": 221,
    "dodge_grand_caravan_2008": 222,
    "chevrolet_hhr": 223,
    "toyota_tacoma_2005": 224,
    "vw_jetta_2002": 225,
    "subaru_wrx_2002": 226,
    "ford_f250_super_duty": 227,
    "chevrolet_tahoe_2007": 228,
    "honda_accord_2003": 229,
    "pontiac_gto_2004": 230,
    "chevrolet_ssr": 231,
    "toyota_fj_cruiser": 232,
    "dodge_sprinter_2006": 233,
    "mini_cooper_2002": 234,
    "ford_escape_2005": 235,
    "chevrolet_corvette_2005": 236,
    "ford_ranger_2004": 237,
    "honda_odyssey_2005": 238,
    "dodge_caliber_2007": 239,
    "ford_mustang_2003": 240,
    "ford_fusion_2006": 241,
    "toyota_tundra_2007": 242,
    "chevrolet_colorado_2004": 243,
    "dodge_dakota_2005": 244,
    "nissan_frontier_2005": 245,
    "chevrolet_avalanche_2002": 246,
    "chevy_trailblazer_2002": 247,
    "ford_expedition_2003": 248,
    "jeep_grand_cherokee_2005": 249,
    "jeep_liberty_2002": 250,
    "toyota_4runner_2003": 251,
    "dodge_durango_2004": 252,
    "honda_crv_2007": 253,
    "toyota_rav4_2006": 254,
    "chevrolet_equinox_2005": 255,
    "honda_pilot_2009": 256,
    "toyota_highlander_2008": 257,
    "ford_edge_2007": 258,
    "subaru_forester_2003": 259,
    "chevrolet_traverse_2009": 260,
    "jeep_patriot_2007": 261,
    "toyota_sienna_2004": 262,
    "ford_freestar_2004": 263,
    "chevrolet_uplander_2005": 264,
    "kia_sedona_2006": 265,
    "chevrolet_express_2003": 266,
    "chevrolet_malibu_2004": 267,
    "nissan_altima_2002": 268,
    "ford_taurus_2002": 269,
    "hyundai_sonata_2006": 270,
    "toyota_corolla_2003": 271,
    "ford_focus_2002": 272,
    "pontiac_sunfire_2003": 273,
    "mazda3_2004": 274,
    "nissan_sentra_2007": 275,
    "ford_thunderbird_2002": 276,
    "pontiac_firebird_2002": 277,
    "plymouth_prowler_2002": 278,
    "mazda_mx5_2006": 279,
    "ford_gt_2005": 280,
    "pontiac_firebird_ttop": 281,
}

# Shipped folders where the model's file name is longer than the 24 letters MAKE CAR keeps.
FOLDERS = {"chevrolet_trailblazer_2002": "chevy_trailblazer_2002"}


def models():
    """(shipped folder, builder) for every car in the batches, in batch order."""
    out = []
    for name in MODULES:
        out += [(FOLDERS.get(stem, stem), fn) for stem, fn in importlib.import_module(name).CARS]
    assert all(len(f) <= 24 for f, _ in out)
    return out


def min_skill(stock_bolts):
    """Skill level before it shows up (1 Handy .. 3 Expert): bigger jobs for better mechanics. Novices keep the
    originals to themselves."""
    return 1 if stock_bolts <= 64 else 2 if stock_bolts <= 71 else 3


# Stock parts every new car got in the full-range pass (2026-12-13, kit.transmission_oilpan + shocks on every car):
# they're the same on all of them, so the skill step leaves their bolts out and the cars keep their levels.
EVERY_CAR = ("Transmission", "Oil Pan", "Front Shocks", "Rear Shocks", "Oil Filter", "Engine Oil", "Coolant", "Spark Plugs",
             "Front Brake Pads", "Rear Brake Pads", "Wiper Blades")   # every car has these: not part of the skill tier


def level_bolts(cj, stock_bolts):
    n = 0
    for p in cj.get("parts", []):
        r = {}
        for f in p["record"]:
            r.setdefault(f["tag"], []).append(f["value"])
        if str(r.get(301, [""])[0]).strip() in EVERY_CAR and not r.get(302, [0])[0]:
            n += len(r.get(313, []))
    return stock_bolts - n


def inside_bolts(cj):
    """Bolts of the stock INTERIOR tab parts added in 12.34 (cabin.STOCK): left out of the skill tier."""
    import cabin
    n = 0
    for p in cj["parts"]:
        r = {}
        for e in p["record"]:
            r.setdefault(e["tag"], []).append(e["value"])
        if not r[302][0] and str(r[301][0]).strip() in cabin.STOCK:
            n += len(r.get(313, []))
    return n


def build_one(args):
    """MAKE CAR for one model into its own temp folder; returns [(folder, real name, car dir, kit dir, report)]."""
    stem, fn_name, module, gh_remodel, out, tmp = args
    fn = getattr(importlib.import_module(module), fn_name)
    m = fn()
    real_name = m.name
    trims = list(m.trims)
    m.name = stem  # the folder MAKE CAR picks comes from the name; the real name goes back in car.json
    work = os.path.join(tmp, stem)
    os.makedirs(work, exist_ok=True)
    path = os.path.join(work, stem + ".json")
    m.save(path)
    custom = os.path.join(work, "custom")
    r = subprocess.run([gh_remodel, "car", out, path, custom], capture_output=True, text=True)
    if r.returncode != 0:
        return stem, None, r.stderr.strip()
    made = []
    for row in json.load(open(os.path.join(custom, "cars", "index.json"))):
        folder = row["folder"]
        trim = row["name"][len(stem):].strip() if trims else ""
        report = next((ln.split(": ", 1)[1] for ln in r.stdout.splitlines() if ln.startswith(folder + ": ")), "")
        made.append((folder, real_name + (" " + trim if trim else ""), os.path.join(custom, "cars", folder),
                     os.path.join(custom, "parts", "cars", folder), report))
    return stem, made, ""


def main(out, gh_remodel, only=()):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    todo = [(s, fn) for s, fn in models() if not only or s in only]
    assert len(set(IDS.values())) == len(IDS) and all(FIRST_ID <= i <= LAST_ID for i in IDS.values())
    gone = {f for f in IDS if not only or any(f == s or f.startswith(s + "_") for s in only)}
    index = [r for r in index if not (r.get("folder") in gone and FIRST_ID <= r.get("id", -1) <= LAST_ID)]
    ids = {r["id"] for r in index}
    jobs = int(os.environ.get("GH_SHIP_JOBS", "0")) or os.cpu_count() or 1
    rows, problems = [], []
    with tempfile.TemporaryDirectory() as tmp:
        args = [(s, fn.__name__, fn.__module__, gh_remodel, out, tmp) for s, fn in todo]
        with ProcessPoolExecutor(jobs) as ex:
            results = list(ex.map(build_one, args))
        for stem, made, err in results:
            if made is None:
                sys.exit(f"{stem}: {err}")
            for folder, real_name, src, kit, report in made:
                bid = IDS.get(folder)
                assert bid is not None, f"{folder}: no save id in ship_cars.IDS (add the next free one)"
                assert bid not in ids, (folder, bid)
                check_car.snap_made(src)   # bolts onto the made meshes (rounded edges, smooth tubes)
                chk = check_car.check(src, quiet=True)
                problems += [f"{folder}: {p}" for p in chk["problems"]]
                cj = json.load(open(os.path.join(src, "car.json")))
                assert cj.get("kind", "car") == "car", folder
                year = int(real_name[:4]) if re.match(r"\d{4} ", real_name) else 0
                skill = min_skill(level_bolts(cj, chk["sbolts"]) - inside_bolts(cj))  # new stock systems and INTERIOR tab parts keep the tier
                cj.update({"id": bid, "name": real_name, "min_skill": skill, "set": SET})
                # factory interior color (L3): the 2000s' black, gray or tan-ish cream, the same for a model every time
                cj["interior_color"] = (0, 13, 25)[sum(map(ord, folder)) % 3]
                if year:
                    cj["year"] = year
                json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
                dst = os.path.join(out, "cars", folder)
                shutil.rmtree(dst, ignore_errors=True)
                shutil.copytree(src, dst)
                kdst = os.path.join(out, "parts", "cars", folder)
                shutil.rmtree(kdst, ignore_errors=True)
                if os.path.isdir(kit):  # its kit: the library's tires and rims, merged in Enhanced like the official kits
                    pj = os.path.join(kit, "parts.json")
                    k = json.load(open(pj))
                    k["about"] = "Tires and rims from the parts library for this shipped car (Enhanced)"
                    json.dump(k, open(pj, "w"), indent=1)
                    shutil.copytree(kit, kdst)
                row = {"folder": folder, "name": real_name, "id": bid, "min_skill": skill, "set": SET}
                if year:
                    row["year"] = year
                rows.append(row)
                ids.add(bid)
                print(f"  {folder} ({bid}, skill {skill}): {report}")
    index += sorted(rows, key=lambda r: r["id"])
    json.dump(index, open(index_path, "w"), indent=1)
    if problems:
        sys.exit("check_car problems:\n  " + "\n  ".join(problems))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
