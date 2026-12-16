"""Builds the shipped bikes into an asset pack: each bike's model (bikes_batch*.py) goes through MAKE CAR (gh_remodel
car), then into <assets>/cars/<folder>/ with its fixed save id (500-599) and a "kind": "bike" row in cars/index.json.
Bikes are Enhanced only: the game hides them in Original mode.
Run: python3 -I ship_bikes.py <assets out> <gh_remodel> [folder ...]  (folders: rebuild only those, keep the rest)"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bikes_batch1  # noqa: E402
import bikes_batch2  # noqa: E402
import bikes_batch3  # noqa: E402
import bikes_batch4  # noqa: E402
import bikes_batch5  # noqa: E402
import bikes_batch6  # noqa: E402
import bikes_rare  # noqa: E402
import bikestyle  # noqa: E402
import bikeart  # noqa: E402
import holiday_bike  # noqa: E402
import partlib_bike  # noqa: E402
import bike_upgrades  # noqa: E402
import offroad_extras  # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
import mounts  # noqa: E402
import bolt_standard  # noqa: E402

# (folder, save id, min skill (1 = Handy), builder). Ids never change once shipped: saves refer to them.
SHIPPED = [
    ("hd_super_glide", 500, 1, bikes_batch1.shovelhead),
    ("honda_cb750", 501, 1, bikes_batch1.cb750),
    ("kawasaki_ninja_250r", 502, 1, bikes_batch1.ninja250r),
    ("yamaha_dt250", 503, 1, bikes_batch1.dt250),
] + bikes_batch2.BIKES + bikes_batch3.BIKES + bikes_batch4.BIKES + bikes_batch5.BIKES + bikes_batch6.BIKES \
    + bikes_rare.BIKES   # the rare vehicles' bikes (590-593): unlock "secret"
UPRIGHT = set(bikes_batch6.UPRIGHT)  # three-wheelers stand on their own wheels: no kickstand lean ("upright" in car.json)


def main(out, gh_remodel, only=()):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    rebuilt = {b for b in SHIPPED if not only or b[0] in only}
    index = [r for r in index if not (500 <= r.get("id", -1) <= 599 and (not only or r.get("folder") in only))]
    ids = {r["id"] for r in index}
    assert len({b[1] for b in SHIPPED}) == len(SHIPPED) and len({b[0] for b in SHIPPED}) == len(SHIPPED)
    with tempfile.TemporaryDirectory() as tmp:
        custom = os.path.join(tmp, "custom")
        for folder, bid, skill, fn in [b for b in SHIPPED if b in rebuilt]:
            assert 500 <= bid <= 599 and bid not in ids, (folder, bid)
            m = fn()
            bike_upgrades.complete(m)  # the full parts range: every standard upgrade the bike lacks (data/kinds/bike.json)
            offroad_extras.apply(m, "bike")  # LED headlight, braided lines, sprocket kit where it has the stock part
            if os.environ.get("GH_BIKE_STYLE", "1") != "0":
                bikestyle.style(m)
            if os.environ.get("GH_BIKE_ART", "1") != "0":
                bikeart.dress_bike(m)
            if os.environ.get("GH_BIKE_HOLIDAY", "1") != "0":   # holiday bolt-ons (antlers, streamers, pumpkin, bunny ears)
                holiday_bike.add_bike_holiday(m)
            if os.environ.get("GH_PARTS_LIBRARY", "1") != "0":
                partlib_bike.detail_bike(m)
            mounts.attach_floating(m)   # a bracket for any part that would hang in the air
            if os.environ.get("GH_BOLT_STANDARD", "1") != "0":   # every part's bolts in range (data/parts/bolt_standard.json)
                bolt_standard.enforce(m, "bike")
            real_name = m.name
            m.name = folder  # the folder MAKE CAR picks comes from the name; the real name goes back in car.json
            path = os.path.join(tmp, folder + ".json")
            m.save(path)
            r = subprocess.run([gh_remodel, "car", out, path, custom], capture_output=True, text=True)
            if r.returncode != 0:
                sys.exit(f"{folder}: {r.stderr.strip()}")
            src = os.path.join(custom, "cars", folder)
            cj = json.load(open(os.path.join(src, "car.json")))
            assert cj.get("kind") == "bike", folder
            cj.update({"id": bid, "name": real_name, "min_skill": skill})
            if folder in UPRIGHT:
                cj["upright"] = True
            if getattr(m, "kit_skip", None):
                cj["kit_skip"] = m.kit_skip  # standard items this bike can't sensibly have, with the reason
            if folder in bikes_rare.SECRET:   # story events and one-off characters bring them, never random
                cj["unlock"] = "secret"
            json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
            dst = os.path.join(out, "cars", folder)
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
            __import__('check_car').snap_made(dst)   # bolts onto the made meshes (rounded edges)
            index.append({"folder": folder, "name": real_name, "id": bid, "min_skill": skill, "kind": "bike",
                          **({"unlock": "secret"} if folder in bikes_rare.SECRET else {})})
            ids.add(bid)
            print(f"  {folder} ({bid}): {r.stdout.strip().split(': ', 1)[-1]}")
    json.dump(index, open(index_path, "w"), indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], set(sys.argv[3:]))
