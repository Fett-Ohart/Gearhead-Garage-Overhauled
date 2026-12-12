"""Builds the shipped bikes into an asset pack: each bike's model (bikes_batch*.py) goes through MAKE CAR (gh_remodel
car), then into <assets>/cars/<folder>/ with its fixed save id (500-599) and a "kind": "bike" row in cars/index.json.
Bikes are Enhanced only: the game hides them in Original mode.
Run: python3 -I ship_bikes.py <assets out> <gh_remodel>"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bikes_batch1  # noqa: E402

# (folder, save id, min skill (1 = Handy), builder). Ids never change once shipped: saves refer to them.
SHIPPED = [
    ("hd_super_glide", 500, 1, bikes_batch1.shovelhead),
    ("honda_cb750", 501, 1, bikes_batch1.cb750),
    ("kawasaki_ninja_250r", 502, 1, bikes_batch1.ninja250r),
    ("yamaha_dt250", 503, 1, bikes_batch1.dt250),
]


def main(out, gh_remodel):
    index_path = os.path.join(out, "cars", "index.json")
    index = json.load(open(index_path))
    index = [r for r in index if not (500 <= r.get("id", -1) <= 599)]  # built again from scratch
    ids = {r["id"] for r in index}
    with tempfile.TemporaryDirectory() as tmp:
        custom = os.path.join(tmp, "custom")
        for folder, bid, skill, fn in SHIPPED:
            assert 500 <= bid <= 599 and bid not in ids, (folder, bid)
            m = fn()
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
            json.dump(cj, open(os.path.join(src, "car.json"), "w"), indent=1)
            dst = os.path.join(out, "cars", folder)
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
            index.append({"folder": folder, "name": real_name, "id": bid, "min_skill": skill, "kind": "bike"})
            ids.add(bid)
            print(f"  {folder} ({bid}): {r.stdout.strip().split(': ', 1)[-1]}")
    json.dump(index, open(index_path, "w"), indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
