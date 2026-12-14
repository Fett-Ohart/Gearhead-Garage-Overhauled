#!/usr/bin/env python3
"""Paints every customer portrait in data/people/people.json, in every mood, into the asset pack (Enhanced):
  faces/people/<id>/<mood>.jpg      201 px (the game's face size)
  hd/faces/people/<id>/<mood>.jpg   402 px
Renders are cached by recipe + kit source, so only changed people are painted again.

  python3 tools/faces/make_faces.py OUT [--people FILE] [--cache DIR] [--only id,id] [--jobs N]
"""
import argparse, hashlib, io, json, os, shutil, sys
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
MOODS = ["neutral", "happy", "angry", "worried", "embarrassed", "excited", "sad", "crying", "smug", "panicked",
         "shocked", "shifty", "tears", "starstruck", "exhausted", "unimpressed"]
SRC = ("kit.py", "cast.py", "parts2.py", "gen.py", "roles.py", "paint.py")  # what the pictures depend on

def kit_hash():
    h = hashlib.sha1()
    for f in SRC: h.update(open(os.path.join(HERE, f), "rb").read())
    return h.hexdigest()[:12]

def paint_one(job):
    entry, cache, khash = job
    import roster, paint  # roster imports holiday.py (Santa, elves)
    from PIL import Image
    import holiday
    parts = [entry.get("portrait"), entry.get("sex"), entry.get("age"), khash]
    if holiday.uses_holiday(entry):  # only the people drawn with holiday.py repaint when it changes
        parts.append(hashlib.sha1(open(os.path.join(HERE, "holiday.py"), "rb").read()).hexdigest()[:12])
    import staff_people
    if staff_people.uses_staff(entry):  # likewise staff_people.py (crew, managers, drivers, rival, yard man...)
        parts.append(hashlib.sha1(open(os.path.join(HERE, "staff_people.py"), "rb").read()).hexdigest()[:12])
    import more_people
    if more_people.uses_more(entry):  # and more_people.py (Fett's 2026-12-14 picks)
        parts.append(hashlib.sha1(open(os.path.join(HERE, "more_people.py"), "rb").read()).hexdigest()[:12])
    key = hashlib.sha1(json.dumps(parts, sort_keys=True).encode()).hexdigest()[:16]
    d = os.path.join(cache, key)
    if all(os.path.exists(os.path.join(d, f"{m}.jpg")) and os.path.exists(os.path.join(d, f"{m}-hd.jpg")) for m in MOODS):
        return entry["id"], d, 0
    person = roster.recipe_of(entry)
    os.makedirs(d, exist_ok=True)
    seed = int(key[:6], 16)
    for m in MOODS:
        im = paint.painted(person["recipe"], m, seed).convert("RGB")
        im.resize((402, 402), Image.LANCZOS).save(os.path.join(d, f"{m}-hd.jpg"), quality=78, optimize=True)
        im.resize((201, 201), Image.LANCZOS).save(os.path.join(d, f"{m}.jpg"), quality=84, optimize=True)
    return entry["id"], d, 1

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--people", default=os.path.join(ROOT, "data", "people", "people.json"))
    ap.add_argument("--cache", default=os.environ.get("GH_FACES_CACHE", os.path.join(ROOT, "assets", "cache", "faces")))
    ap.add_argument("--only", default="")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    a = ap.parse_args()
    try:
        import cairosvg, numpy, scipy, PIL  # noqa: F401
    except ImportError as e:
        print(f"skipped, missing {e.name} (pip install cairosvg numpy scipy pillow); the game keeps the original faces")
        return
    people = [e for e in json.load(open(a.people)) if e.get("portrait")]
    if a.only: people = [e for e in people if e["id"] in a.only.split(",")]
    khash = kit_hash()
    jobs = [(e, a.cache, khash) for e in people]
    painted = 0
    with Pool(a.jobs) as pool:
        for pid, d, new in pool.imap_unordered(paint_one, jobs):
            painted += new
            for m in MOODS:
                for src, dst in ((f"{m}.jpg", os.path.join(a.out, "faces", "people", pid)),
                                 (f"{m}-hd.jpg", os.path.join(a.out, "hd", "faces", "people", pid))):
                    os.makedirs(dst, exist_ok=True)
                    shutil.copy(os.path.join(d, src), os.path.join(dst, f"{m}.jpg"))
    print(f"{len(people)} people x {len(MOODS)} moods ({painted} painted, {len(people) - painted} from cache)")

if __name__ == "__main__":
    main()
