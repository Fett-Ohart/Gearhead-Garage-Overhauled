"""Builds the shipped farm tractors (tractor_lineup.py, kind "tractor", ids 950-999) into an asset pack: the bikes'
style pass, the makers' wordmarks on the hood sides, MAKE CAR (gh_remodel car), then <assets>/cars/<folder>/ with its
fixed save id, factory colors and a row in cars/index.json. Enhanced only (Original hides every type but car).
Run: python3 -I ship_tractors.py <assets out> <gh_remodel> [folder ...]
     python3 -I ship_tractors.py --starters <data/kinds dir>"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bikestyle  # noqa: E402
import bikeart  # noqa: E402
import tractor_lineup  # noqa: E402
import partlib_bike  # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
import mounts  # noqa: E402
import bolt_standard  # noqa: E402

# made-up makes (no real brand's look): field, letters, edge, font, text
bikeart.MAKES.update({
    "Ironwood": ((60, 66, 50), (226, 214, 180), (226, 214, 180), bikeart.FONT_SERIF, "IRONWOOD"),
    "Prairie": ((236, 232, 220), (170, 24, 18), (170, 24, 18), bikeart.FONT_BOLD, "PRAIRIE"),
    "Hayfield": ((236, 228, 200), (40, 100, 46), (40, 100, 46), bikeart.FONT_SERIF, "Hayfield"),
    "Granger": ((30, 30, 32), (236, 236, 232), (200, 40, 30), bikeart.FONT_BOLD, "GRANGER"),
    "Sunrise": ((24, 24, 26), (240, 140, 30), (240, 140, 30), bikeart.FONT_BOLD, "SUNRISE"),
    "Cornbelt": ((24, 24, 26), (246, 200, 40), (246, 200, 40), bikeart.FONT_BOLD, "CORNBELT"),
    "Homestead": ((40, 40, 44), (240, 240, 236), (246, 200, 40), bikeart.FONT_SERIF, "Homestead"),
    "Big Valley": ((236, 236, 232), (30, 70, 150), (30, 70, 150), bikeart.FONT_BOLD, "BIG VALLEY"),
    "Earl": ((24, 24, 26), (246, 200, 40), (200, 30, 30), bikeart.FONT_BOLD, "EARL'S"),
    "Mower Racer": ((24, 24, 26), (246, 200, 40), (246, 200, 40), bikeart.FONT_BOLD, "MOW-RACER"),
})


# Earl's own puller (farm job 302) and the Triple Threat (job 310 reward) only come from the story.
STORY_ONLY = {"earls_pulling_tractor", "supermod_puller"}


def tractor_art(m):
    """Wordmarks on both sides of the hood (the side panels when there are, else the hood itself)."""
    make = bikeart.make_of(m.name)
    if make == "Custom":
        return
    hosts = [p for p in m.pieces if p["name"] in ("Left Hood Panel", "Right Hood Panel")]
    if not hosts:
        hosts = [p for p in m.pieces if p["name"] in ("Hood Shell", "Hood Top")]
    new = []
    for h in hosts:
        new += bikeart._side_badges(m, h, make, 0.32, 0.5 if "Panel" in h["name"] else 0.34, 0.0)
    if len(hosts) == 2:  # a panel on each side: keep each panel's own outward badge only
        new = [b for b in new if (b["name"].startswith("Left") and b["pos"][2] > 0) or (b["name"].startswith("Right") and b["pos"][2] < 0)]
    names = {p["name"] for p in m.pieces}
    for b in new:
        while b["name"] in names:
            b["name"] += " 2"
        names.add(b["name"])
        m.pieces.append(b)
    if getattr(m, "pictures", None) is None:
        m.pictures = {}
    assert len(m.pieces) <= 1000, (m.name, len(m.pieces))


SHIPPED = list(tractor_lineup.VEHICLES)
RANGE = (950, 999)


def main(out, gh_remodel, only=()):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    rebuilt = [v for v in SHIPPED if not only or v[0] in only]
    ours = {v[1] for v in SHIPPED}
    index = [r for r in index if not (r.get("id") in ours and (not only or r.get("folder") in only))]
    ids = {r["id"] for r in index}
    assert len(ours) == len(SHIPPED) and len({v[0] for v in SHIPPED}) == len(SHIPPED)
    with tempfile.TemporaryDirectory() as tmp:
        custom = os.path.join(tmp, "custom")
        for folder, vid, skill, fn in rebuilt:
            assert RANGE[0] <= vid <= RANGE[1] and vid not in ids, (folder, vid)
            m = fn()
            assert m.kind == "tractor"
            bikestyle.style(m)
            tractor_art(m)
            if os.environ.get("GH_PARTS_LIBRARY", "1") != "0":   # detailed parts in the new kit style (as the bikes)
                partlib_bike.detail_bike(m)
            mounts.attach_floating(m)   # a bracket for any part that would hang in the air
            if os.environ.get("GH_BOLT_STANDARD", "1") != "0":   # every part's bolts in range (data/parts/bolt_standard.json)
                bolt_standard.enforce(m, "tractor")
            real_name = m.name
            m.name = folder
            path = os.path.join(tmp, folder + ".json")
            m.save(path)
            r = subprocess.run([gh_remodel, "car", out, path, custom], capture_output=True, text=True)
            if r.returncode != 0:
                sys.exit(f"{folder}: {r.stderr.strip()}")
            src = os.path.join(custom, "cars", folder)
            cj = json.load(open(os.path.join(src, "car.json")))
            assert cj.get("kind") == "tractor", (folder, cj.get("kind"))
            cj.update({"id": vid, "name": real_name, "min_skill": skill})
            cj["factory_colors"] = tractor_lineup.COLORS[folder]
            if folder in STORY_ONLY:
                cj["unlock"] = "secret"  # a story customer's own machine / a reward: never random
            if getattr(m, "kit_skip", None):
                cj["kit_skip"] = m.kit_skip  # standard items it can't sensibly have, with the reason
            json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
            dst = os.path.join(out, "cars", folder)
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
            __import__('check_car').snap_made(dst)   # bolts onto the made meshes (rounded edges)
            row = {"folder": folder, "name": real_name, "id": vid, "min_skill": skill, "kind": "tractor"}
            if folder in STORY_ONLY:
                row["unlock"] = "secret"
            index.append(row)
            ids.add(vid)
            print(f"  {folder} ({vid}): {r.stdout.strip().split(': ', 1)[-1]}")
    json.dump(index, open(index_path, "w"), indent=1)


if __name__ == "__main__":
    if sys.argv[1] == "--starters":
        import tractor_starters
        for f, m in tractor_starters.starters().items():
            m.save(os.path.join(sys.argv[2], f))
    else:
        main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
