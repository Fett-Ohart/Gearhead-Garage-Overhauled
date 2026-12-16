# Overhauled felt customer faces: one rigged felt bust per person in data/people/people.json -> <out>/faces3d/<id>.gltf
# (+ .bin), drawn live by the game (src/feltportraits.h, src/feltface.h). Built with Blender's Python module (pip bpy)
# by felt_person.py, ~30 s a person. Cached by content (recipe + these tools) in the faces cache (GH_FACES_CACHE,
# shared by tools/sharedpack.py), so only changed people are rebuilt. Without bpy the step is skipped and the game
# keeps the painted faces.
# usage: python3 -I tools/felt/make_felt.py <out> [--only id,id] [--jobs N] [--seed DIR]
# GH_FELT_CACHE_ONLY=1: build nobody, ship only the people already in the cache (quick test packs).
import argparse, hashlib, json, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TOOLS = ("felt_person.py", "fix_gltf.py")


def tools_hash():
    h = hashlib.sha256()
    for t in TOOLS:
        h.update(open(os.path.join(HERE, t), "rb").read())
    return h.hexdigest()


def key_of(entry, th):
    return hashlib.sha256((json.dumps(entry, sort_keys=True) + th).encode()).hexdigest()[:24]


def build(pid, people, d):
    tmp = d + ".tmp"
    shutil.rmtree(tmp, ignore_errors=True)
    os.makedirs(tmp)
    gl = os.path.join(tmp, pid + ".gltf")
    r = subprocess.run([sys.executable, os.path.join(HERE, "felt_person.py"), people, pid, gl], capture_output=True, text=True)
    if r.returncode or not os.path.exists(gl):
        shutil.rmtree(tmp, ignore_errors=True)
        return f"{pid}: {(r.stderr or r.stdout).strip().splitlines()[-1:] }"
    subprocess.run([sys.executable, os.path.join(HERE, "fix_gltf.py"), gl], check=True)
    os.replace(tmp, d)
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--people", default=os.path.join(ROOT, "data", "people", "people.json"))
    ap.add_argument("--cache", default=os.environ.get("GH_FACES_CACHE", os.path.join(ROOT, "assets", "cache", "faces")))
    ap.add_argument("--only", default="")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    ap.add_argument("--seed", default="", help="a folder of already built <id>.gltf/.bin made by these same tools")
    a = ap.parse_args()
    try:
        import bpy, skimage  # noqa: F401
    except ImportError as e:
        print(f"skipped, missing {e.name} (pip install bpy scikit-image); the game keeps the painted faces")
        return
    people = json.load(open(a.people))
    if a.only:
        people = [e for e in people if e["id"] in a.only.split(",")]
    th = tools_hash()
    todo, built, failed = [], 0, []
    dirs = {}
    for e in people:
        d = os.path.join(a.cache, "felt-" + key_of(e, th))
        dirs[e["id"]] = d
        if os.path.exists(os.path.join(d, e["id"] + ".gltf")):
            continue
        s = os.path.join(a.seed, e["id"] + ".gltf") if a.seed else ""
        if s and os.path.exists(s) and os.path.exists(s[:-5] + ".bin"):
            os.makedirs(d, exist_ok=True)
            shutil.copy(s, d)
            shutil.copy(s[:-5] + ".bin", d)
            continue
        if os.environ.get("GH_FELT_CACHE_ONLY") != "1":  # set: never build, use cached people only
            todo.append(e["id"])
    with ThreadPoolExecutor(a.jobs) as ex:
        for err in ex.map(lambda pid: build(pid, a.people, dirs[pid]), todo):
            if err:
                failed.append(err)
            else:
                built += 1
    dst = os.path.join(a.out, "faces3d")
    os.makedirs(dst, exist_ok=True)
    n = 0
    for e in people:
        d = dirs[e["id"]]
        if os.path.exists(os.path.join(d, e["id"] + ".gltf")):
            for ext in (".gltf", ".bin"):
                shutil.copy(os.path.join(d, e["id"] + ext), dst)
            n += 1
    for f in failed:
        print("FAILED", f, file=sys.stderr)
    print(f"{n} of {len(people)} people in felt ({built} built, {n - built} from cache, {len(failed)} failed)")


if __name__ == "__main__":
    main()
