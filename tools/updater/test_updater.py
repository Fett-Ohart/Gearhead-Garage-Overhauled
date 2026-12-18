#!/usr/bin/env python3
"""Tests for the updater: make a fake 1.0 and 1.1 folder, build patches, apply / undo / fail / tamper, check the
results file by file. Uses the real gh_updater binary (Linux).

  python3 -I tools/updater/test_updater.py --bin <build>/gh_updater [--gui]   (--gui also runs the window under xvfb)
"""
import argparse, filecmp, hashlib, json, os, shutil, stat, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
MAKE = os.path.join(HERE, "make_patch.py")
SKIN = os.path.join(HERE, "skins", "classic_crest")
fails = 0
checks = 0


def check(cond, what):
    global fails, checks
    checks += 1
    if not cond:
        fails += 1
        print("FAIL:", what)


def tree(root, skip=("backups",)):
    out = {}
    for d, dirs, files in os.walk(root):
        dirs[:] = [x for x in dirs if os.path.relpath(os.path.join(d, x), root) not in skip]
        for f in files:
            p = os.path.join(d, f)
            rel = os.path.relpath(p, root)
            out[rel] = (hashlib.sha256(open(p, "rb").read()).hexdigest(), bool(os.stat(p).st_mode & stat.S_IXUSR))
    return out


def write(p, data, exe=False):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "wb") as f:
        f.write(data if isinstance(data, bytes) else data.encode())
    if exe:
        os.chmod(p, 0o755)


def make_release(root, ver, rnd):
    write(os.path.join(root, "VERSION.txt"), f"Gearhead Garage: Overhauled\nversion {ver}\ncommit abc{ver}\n")
    write(os.path.join(root, "gearhead"), rnd(200000), exe=True)
    write(os.path.join(root, "gearhead.exe"), rnd(150000))
    write(os.path.join(root, "Play.sh"), "#!/bin/sh\necho play\n", exe=True)
    os.makedirs(os.path.join(root, "userdata"), exist_ok=True)


def run(args, env=None, cwd=None):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(args, capture_output=True, text=True, env=e, cwd=cwd)
    return r.returncode, r.stdout + r.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bin", required=True)
    ap.add_argument("--gui", action="store_true")
    a = ap.parse_args()
    import random
    rng = random.Random(5)
    rnd = lambda n: bytes(rng.getrandbits(8) for _ in range(n))
    tmp = tempfile.mkdtemp(prefix="ghupd-test-")
    try:
        old, new = os.path.join(tmp, "old"), os.path.join(tmp, "new")
        make_release(old, "1.0", rnd)
        for i in range(30):
            write(os.path.join(old, "assets", "gfx", f"p{i}.txt"), f"part {i}\n" * 50)
        write(os.path.join(old, "assets", "gone.txt"), "old only")
        write(os.path.join(old, ".gearhead.png"), "hidden, unchanged")  # a dot file keeps its dot in the hash list
        write(os.path.join(old, "assets", "ünïcode näme.txt"), "utf8 path")
        shutil.copytree(old, new)
        write(os.path.join(new, "VERSION.txt"), "Gearhead Garage: Overhauled\nversion 1.1\ncommit abc1.1\n")
        write(os.path.join(new, "gearhead"), rnd(220000), exe=True)
        write(os.path.join(new, "assets", "gfx", "p3.txt"), "part 3 fixed\n")
        write(os.path.join(new, "assets", "sound", "new.wav"), rnd(5000))
        write(os.path.join(new, "assets", "ünïcode näme.txt"), "utf8 path changed")
        os.remove(os.path.join(new, "assets", "gone.txt"))
        write(os.path.join(old, "userdata", "save.dat"), "my save")
        notes = os.path.join(tmp, "notes.md")
        write(notes, "# Fixes\n- One\n- Two\n")
        os.environ["GHP_HISTORY"] = os.path.join(tmp, "history.json")  # never the repo's own list
        lst = os.path.join(tmp, "1.0.sha256")
        r, out = run([sys.executable, "-I", MAKE, "--hash-list", old])
        write(lst, out)
        check("userdata" not in out, "hash list skips userdata")
        outdir = os.path.join(tmp, "out")
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst, "--new", new, "--from", "1.0", "--to", "1.1", "--notes", notes,
                      "--skin", SKIN, "--linux-bin", a.bin, "--out", outdir, "--name", "Upd", "--no-updater"])
        check(r == 0, "make_patch runs: " + out)
        patch = os.path.join(outdir, "Upd.ghpatch")
        sh = os.path.join(outdir, "Upd-Linux.sh")
        check("4 files" in out and "1 removed" in out, "patch carries only changed files (an unchanged dot file stays out): " + out)
        want = tree(new)
        before = tree(old)

        def fresh():
            g = os.path.join(tmp, "game")
            shutil.rmtree(g, ignore_errors=True)
            shutil.copytree(old, g)
            return g

        # 1) plain apply
        g = fresh()
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g])
        check(r == 0, "apply exit 0: " + out)
        got = tree(g)
        got_noud = {k: v for k, v in got.items() if not k.startswith("userdata")}
        want_noud = {k: v for k, v in want.items() if not k.startswith("userdata")}
        check(got_noud == want_noud, "game folder equals 1.1 after apply: " + str(set(got_noud.items()) ^ set(want_noud.items())))
        check(got.get("userdata/save.dat") == before["userdata/save.dat"], "save untouched")
        check(os.path.exists(os.path.join(g, "backups", "update-1.0-to-1.1", "undo.json")), "backup + undo list written")
        check(os.path.exists(os.path.join(g, "backups", "update-1.0-to-1.1", "update.log")), "log written")
        # 2) again: already up to date
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g])
        check(r == 0 and "Already up to date" in out, "second apply says up to date: " + out)
        # 3) undo
        r, out = run([a.bin, "--payload", patch, "--undo", "--dir", g])
        check(r == 0, "undo exit 0: " + out)
        check(tree(g) == before, "undo puts 1.0 back exactly")
        check(not os.path.exists(os.path.join(g, "backups", "update-1.0-to-1.1", "files")),
              "undo clears the old copies, so a re-apply takes fresh ones (not a resume)")
        # 4) apply again after undo
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g])
        check(r == 0 and {k: v for k, v in tree(g).items() if not k.startswith("userdata")} == want_noud, "re-apply after undo")
        # 5) failure part way: everything rolled back
        for at in ("assets/sound/new.wav", "gearhead", "VERSION.txt"):
            g = fresh()
            r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g], env={"GHP_TEST_FAIL_AT": at})
            check(r == 4, f"fail at {at} -> rolled back exit 4: {r} {out[-300:]}")
            check(tree(g) == before, f"fail at {at} leaves 1.0 exactly")
            check(not os.path.exists(os.path.join(g, "backups", "update-1.0-to-1.1", "files")),
                  f"fail at {at}: a clean rollback leaves no copies to resume from")
        # 6) wrong version
        g = fresh()
        write(os.path.join(g, "VERSION.txt"), "version 0.9\n")
        snap = tree(g)
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g])
        check(r == 2 and tree(g) == snap, "wrong version refused, nothing changed: " + out)
        # 7) no game
        e = os.path.join(tmp, "empty")
        os.makedirs(e, exist_ok=True)
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", e])
        check(r == 3, "no game -> exit 3")
        # 8) damaged patch: flip a byte inside the gearhead blob -> sha mismatch -> roll back
        bad = os.path.join(tmp, "bad.ghpatch")
        import json, struct
        data = bytearray(open(patch, "rb").read())
        base = struct.unpack("<Q", data[-24:-16])[0]
        jl = struct.unpack("<I", data[base:base + 4])[0]
        man = json.loads(data[base + 4:base + 4 + jl])
        blob = [f for f in man["files"] if f["path"] == "assets/sound/new.wav"][0]  # a late file: earlier ones get rolled back
        data[base + 4 + jl + blob["off"] + blob["csize"] // 2] ^= 0xFF
        open(bad, "wb").write(data)
        g = fresh()
        r, out = run([a.bin, "--payload", bad, "--apply", "--dir", g])
        check(r != 0 and tree(g) == before, "damaged patch changes nothing: " + out[-200:])
        # 9) cut short download
        cut = os.path.join(tmp, "cut.ghpatch")
        open(cut, "wb").write(open(patch, "rb").read()[:-1000])
        r, out = run([a.bin, "--payload", cut, "--info"])
        check(r == 1, "cut file refused")
        # 10) a modded file is still replaced (and backed up)
        g = fresh()
        write(os.path.join(g, "assets", "gfx", "p3.txt"), "my mod")
        r, out = run([a.bin, "--payload", patch, "--apply", "--dir", g])
        check(r == 0 and open(os.path.join(g, "assets", "gfx", "p3.txt")).read() == "part 3 fixed\n", "modded file replaced")
        check(open(os.path.join(g, "backups", "update-1.0-to-1.1", "files", "assets", "gfx", "p3.txt")).read() == "my mod", "mod backed up")
        # 11) the Linux .sh: from inside the game folder, no --dir
        g = fresh()
        shutil.copy(sh, os.path.join(g, "Upd-Linux.sh"))
        r, out = run(["sh", os.path.join(g, "Upd-Linux.sh"), "--apply"], cwd=tmp)
        t = {k: v for k, v in tree(g).items() if not k.startswith("userdata") and k != "Upd-Linux.sh"}
        check(r == 0 and t == want_noud, ".sh finds the game it sits in and applies: " + out[-300:])
        # 12) the .sh next to the game folder (one level down search)
        g = fresh()
        r, out = run(["sh", sh, "--apply"], cwd=tmp)  # outdir is not near the game: no game
        check(r == 3, ".sh far from the game -> no game")
        shutil.copy(sh, os.path.join(tmp, "Upd-Linux.sh"))
        r, out = run(["sh", os.path.join(tmp, "Upd-Linux.sh"), "--apply"])
        check(r == 0, ".sh beside the game folder finds it: " + out[-300:])
        # 13) the online updater in the game folder (Update.sh): 1.0 -> 1.1 -> 1.2 in two steps, from a fake GitHub
        import json as _json
        new2 = os.path.join(tmp, "new2")
        shutil.copytree(new, new2)
        write(os.path.join(new2, "VERSION.txt"), "Gearhead Garage: Overhauled\nversion 1.2\ncommit abc1.2\n")
        write(os.path.join(new2, "assets", "gfx", "p7.txt"), "part 7 fixed in 1.2\n")
        lst11 = os.path.join(tmp, "1.1.sha256")
        r, out = run([sys.executable, "-I", MAKE, "--hash-list", new])
        write(lst11, out)
        rel = os.path.join(tmp, "rel")
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst11, "--new", new2, "--from", "1.1", "--to", "1.2", "--notes", notes,
                      "--skin", SKIN, "--out", rel, "--name", "U12", "--no-updater"])
        check(r == 0, "1.2 patch builds: " + out)
        hist = json.load(open(os.environ["GHP_HISTORY"], encoding="utf-8"))
        check([h["to"] for h in hist] == ["1.1", "1.2"], "history lists every update, oldest first in the file")
        shutil.copy(patch, os.path.join(rel, "U11.ghpatch"))
        api = os.path.join(tmp, "releases.json")
        rels = [{"tag_name": f"v{v}", "draft": False, "prerelease": False, "body": "",
                 "assets": [{"name": n, "size": os.path.getsize(os.path.join(rel, n)), "browser_download_url": "file://" + os.path.join(rel, n)}]}
                for v, n in (("1.2", "U12.ghpatch"), ("1.1", "U11.ghpatch"))]
        rels.append({"tag_name": "v1.0", "assets": []})
        rels.append({"tag_name": "v1.3", "draft": True, "assets": [{"name": "x.ghpatch", "size": 1, "browser_download_url": "file:///nope"}]})
        write(api, _json.dumps(rels))
        g = fresh()
        r, out = run([sys.executable, "-I", MAKE, "--online-updater", g, "--linux-bin", a.bin, "--skin", SKIN])
        check(r == 0 and os.path.exists(os.path.join(g, "Update.sh")), "online updater written: " + out)
        env = {"GHP_TEST_API_URL": "file://" + api}
        r, out = run(["sh", os.path.join(g, "Update.sh"), "--apply"], env=env, cwd=tmp)
        want2 = {k: v for k, v in tree(new2).items() if not k.startswith("userdata")}
        got2 = {k: v for k, v in tree(g).items() if not k.startswith("userdata") and k != "Update.sh"}
        check(r == 0 and got2 == want2, f"online: 1.0 -> 1.1 -> 1.2 in order: {r} {out[-400:]}")
        check("# Version 1.2" in out and "# Version 1.1" in out and out.index("# Version 1.2") < out.index("# Version 1.1"),
              "online notes list every step, newest first")
        r, out = run(["sh", os.path.join(g, "Update.sh"), "--apply"], env=env, cwd=tmp)
        check(r == 0 and "newest version (1.2)" in out, "online: newest already: " + out[-200:])
        r, out = run(["sh", os.path.join(g, "Update.sh"), "--apply"], env={"GHP_TEST_API_URL": "file://" + tmp + "/missing.json"}, cwd=tmp)
        check(r == 5, "online: no connection -> exit 5")
        # one patch that covers both 1.0 and 1.1: a single step
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst, "--old-list", lst11, "--new", new2, "--from", "1.0", "--from", "1.1",
                      "--to", "1.2", "--notes", notes, "--skin", SKIN, "--out", rel, "--name", "U12", "--no-updater"])
        g = fresh()
        run([sys.executable, "-I", MAKE, "--online-updater", g, "--linux-bin", a.bin, "--skin", SKIN])
        rels[0]["assets"][0]["size"] = os.path.getsize(os.path.join(rel, "U12.ghpatch"))
        write(api, _json.dumps(rels))
        r, out = run(["sh", os.path.join(g, "Update.sh"), "--apply"], env=env, cwd=tmp)
        got2 = {k: v for k, v in tree(g).items() if not k.startswith("userdata") and k != "Update.sh"}
        check(r == 0 and got2 == want2 and out.count("# Version 1.2") == 1, f"online: one patch for 1.0 and 1.1 = one step: {r} {out[-300:]}")
        # a patch without notes is refused
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst, "--new", new, "--from", "1.0", "--to", "1.1", "--out", rel])
        check(r != 0, "make_patch refuses an update without notes")
        # every patch puts the in-folder updater (Update.sh + Update.exe) into the game folder
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst, "--new", new, "--from", "1.0", "--to", "1.1", "--notes", notes,
                      "--skin", SKIN, "--out", rel, "--name", "U11u"])
        check(r != 0, "make_patch refuses a patch without both updater builds (unless --no-updater)")
        newu = os.path.join(tmp, "newu")
        shutil.copytree(new, newu)
        r, out = run([sys.executable, "-I", MAKE, "--old-list", lst, "--new", newu, "--from", "1.0", "--to", "1.1", "--notes", notes,
                      "--skin", SKIN, "--linux-bin", a.bin, "--windows-bin", a.bin, "--out", rel, "--name", "U11u"])
        check(r == 0 and "6 files" in out, "patch carries Update.sh + Update.exe: " + out)
        r, out = run([a.bin, "--payload", os.path.join(rel, "U11u.ghpatch"), "--info"])
        check("About the Windows warning" in out and "More info" in out, "patch notes explain the Windows warning: " + out[-300:])
        g = fresh()
        r, out = run([a.bin, "--payload", os.path.join(rel, "U11u.ghpatch"), "--apply", "--dir", g])
        check(r == 0 and os.access(os.path.join(g, "Update.sh"), os.X_OK) and os.path.exists(os.path.join(g, "Update.exe")),
              "after a patch the game folder has Update.sh (runnable) + Update.exe: " + out[-200:])
        r, out = run(["sh", os.path.join(g, "Update.sh"), "--apply"], env=env, cwd=tmp)
        check(r == 0 and "version 1.2" in open(os.path.join(g, "VERSION.txt")).read(), "the Update.sh a patch brought updates on to 1.2: " + out[-300:])
        if a.gui:
            g = fresh()
            run([sys.executable, "-I", MAKE, "--online-updater", g, "--linux-bin", a.bin, "--skin", SKIN])
            r, out = run(["xvfb-run", "-a", "sh", os.path.join(g, "Update.sh")],
                         env={"GHP_TEST_AUTOCLICK": "1", "SDL_AUDIO_DRIVER": "dummy", "SDL_VIDEO_DRIVER": "x11", **env})
            got2 = {k: v for k, v in tree(g).items() if not k.startswith("userdata") and k != "Update.sh"}
            check(r == 0 and got2 == want2, f"online window updates to 1.2: {r} {out[-300:]}")
        # 14) the window: press UPDATE (test hook) under xvfb, dummy audio
        if a.gui:
            g = fresh()
            shutil.rmtree(os.path.join(tmp, "game2"), ignore_errors=True)
            r, out = run(["xvfb-run", "-a", a.bin, "--payload", patch, "--dir", g],
                         env={"GHP_TEST_AUTOCLICK": "1", "SDL_AUDIO_DRIVER": "dummy", "SDL_VIDEO_DRIVER": "x11"})
            check(r == 0 and {k: v for k, v in tree(g).items() if not k.startswith("userdata")} == want_noud, f"window update works: {r} {out[-300:]}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"updater tests: {checks} checks, {fails} failed")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
