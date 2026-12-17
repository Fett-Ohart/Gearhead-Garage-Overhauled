#!/usr/bin/env python3
"""Make a Gearhead Garage: Overhauled update (patch) from an old release and a new release folder.

Writes, in --out:
  <name>-Windows.exe   the updater window for Windows with the patch inside
  <name>-Linux.sh      the same for Linux (a small shell script + the Linux updater + the patch)
  <name>.ghpatch       just the patch (gh_updater --payload <file> applies it; handy for tests)

Only files that changed (by sha256) are carried; files gone from the new release are removed; the version stamp
(VERSION.txt) is written last. The look, music and sounds come from a skin folder (tools/updater/skins/<name>).

  python3 -I tools/updater/make_patch.py --old-list 1.0.sha256 --new <new release folder> --from 1.0 --to 1.1 \
      --notes notes-1.1.md --skin tools/updater/skins/workbench --linux-bin <build>/gh_updater \
      --windows-bin <winbuild>/gh_updater.exe --out <dir>

  python3 -I tools/updater/make_patch.py --hash-list <release folder> > 1.0.sha256   (do this for every release)

--old-list is a sha256sum-style list ("<sha256>  <path>" per line) of the old release; --old <folder> hashes a folder
instead. Folders userdata/ and backups/ are never touched.
"""
import argparse, fnmatch, hashlib, json, os, shutil, stat, struct, sys, time, zlib

NEVER = ("userdata/", "backups/")
STORED = (".png", ".jpg", ".jpeg", ".ogg", ".mp3", ".mp4", ".gz", ".zst", ".xz", ".zip", ".webp", ".appimage")
TRAILER = b"GHPATCH1"


def sha_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def walk(root, exclude):
    out = {}
    for d, dirs, files in os.walk(root):
        dirs[:] = sorted(x for x in dirs if x != ".ghp-tmp")
        for fn in sorted(files):
            full = os.path.join(d, fn)
            rel = os.path.relpath(full, root).replace(os.sep, "/")
            if rel.startswith(NEVER) or any(fnmatch.fnmatch(rel, x) for x in exclude) or os.path.islink(full):
                continue
            out[rel] = full
    return out


def read_list(path):
    old = {}
    with open(path, encoding="utf-8") as f:
        for ln in f:
            ln = ln.rstrip("\n")
            if not ln or ln.startswith("#"):
                continue
            sha, rel = ln.split(None, 1)
            rel = rel.lstrip("*")  # sha256sum's binary-mode mark
            if rel.startswith("./"):
                rel = rel[2:]  # (only the "./" prefix: a hidden file like .gearhead.png keeps its dot)
            old[rel] = sha.lower()
    return old


def hash_list(root, exclude):
    for rel, full in walk(root, exclude).items():
        print(f"{sha_file(full)}  {rel}")


class Writer:
    """Payload body: blobs appended to a temp file; offsets count from the start of the body."""

    def __init__(self, path):
        self.f = open(path, "wb")
        self.pos = 0

    def add(self, data, name):
        sha = hashlib.sha256(data).hexdigest()
        if name.lower().endswith(STORED) or len(data) < 64:
            body, deflate = data, False
        else:
            c = zlib.compressobj(9, zlib.DEFLATED, -15)
            body = c.compress(data) + c.flush()
            deflate = len(body) < len(data) * 0.95
            if not deflate:
                body = data
        off = self.pos
        self.f.write(body)
        self.pos += len(body)
        return {"off": off, "csize": len(body), "size": len(data), "deflate": deflate, "sha": sha}


# added to every update's notes: why Windows shows a warning before the updater runs
WINDOWS_NOTE = ("## About the Windows warning\n"
                "Windows may say it protected your PC when you open Update.exe. That is because the file is not signed: "
                "signing needs a paid Microsoft developer certificate, which costs a lot of money for a free fan project. "
                "Click More info, then Run anyway. Linux does not show this.\n")


def vkey(v):
    return [int(x) if x.isdigit() else 0 for x in v.split(".")]


def build_payload(args, tmpdir):
    exclude = args.exclude or []
    new = walk(args.new, exclude)
    if args.online_updater:
        old = {}
    elif args.old_list:
        # several old releases (one patch for 1.0 and 1.1 players): a file is left out only if every one has it as-is
        lists = [read_list(p) for p in args.old_list]
        old = dict(lists[0])
        for l in lists[1:]:
            for rel, sha in l.items():
                if rel not in old:
                    old[rel] = sha
                elif old[rel] != sha:
                    old[rel] = "mixed:" + old[rel]
        for l in lists:
            for rel in list(old):
                if rel not in l and not old[rel].startswith("missing:"):
                    old[rel] = "missing:" + old[rel]
    elif args.old:
        old = {rel: sha_file(full) for rel, full in walk(args.old, exclude).items()}
    else:
        sys.exit("need --old-list or --old")
    stamp = args.stamp
    body_path = os.path.join(tmpdir, "body.bin")
    w = Writer(body_path)
    files, deletes = [], []
    if args.online_updater:
        new = {}
    for rel, full in new.items():
        if rel == stamp:
            continue
        sha = sha_file(full)
        if old.get(rel) == sha:
            continue
        with open(full, "rb") as f:
            data = f.read()
        o = old.get(rel, "")
        e = {"path": rel, "old": "" if ":" in o else o}  # "" when the old releases differ: no "changed by hand" note
        e.update(w.add(data, rel))
        base = os.path.basename(rel)
        if os.stat(full).st_mode & stat.S_IXUSR or base in ("gearhead", "Update") or base.endswith((".sh", ".AppImage")):
            e["exec"] = True  # the shared folder drops run bits: the game's programs are marked by name too
        files.append(e)
    for rel, sha in sorted(old.items()):
        if rel not in new and rel != stamp and not rel.startswith(NEVER):
            deletes.append({"path": rel, "old": sha.split(":")[-1]})
    stamp_path = os.path.join(args.new, stamp)
    stamp_text = open(stamp_path, encoding="utf-8").read() if os.path.exists(stamp_path) else f"version {args.to}\n"
    ui = {}
    skin = json.load(open(os.path.join(args.skin, "skin.json"), encoding="utf-8"))
    if args.music:
        skin.setdefault("music", {})["file"] = os.path.basename(args.music)
    if args.no_music:
        skin["music"] = {}
    # every file name the skin mentions, looked up in the skin folder, then the shared fonts / music / sound folders
    here = os.path.dirname(os.path.abspath(__file__))
    look = [args.skin, os.path.join(here, "fonts"), os.path.join(here, "..", "skins", "fonts"), os.path.join(here, "music"),
            os.path.join(here, "sfx")]
    if args.music:
        look.insert(0, os.path.dirname(os.path.abspath(args.music)))
    wanted = set()

    def scan(v):
        if isinstance(v, dict):
            for x in v.values():
                scan(x)
        elif isinstance(v, list):
            for x in v:
                scan(x)
        elif isinstance(v, str) and "." in v and "/" not in v and v.rsplit(".", 1)[1].lower() in ("png", "jpg", "ttf", "otf", "ogg", "wav"):
            wanted.add(v)
    scan(skin)
    wanted.add("icon.png")
    ui["skin.json"] = w.add(json.dumps(skin, indent=1).encode(), "skin.json")
    for name in sorted(wanted):
        src = next((os.path.join(d, name) for d in look if os.path.isfile(os.path.join(d, name))), None)
        if not src:
            sys.exit(f"skin file not found: {name}")
        ui[name] = w.add(open(src, "rb").read(), name)
    w.f.close()
    notes = open(args.notes, encoding="utf-8").read() if args.notes else ""
    if not args.online_updater and not notes.strip():
        sys.exit("--notes is empty: every update must say what's new")
    history = None
    if not args.online_updater and args.history:
        # What's New lists every update since the last major version, newest at the top (Fett, Dec 17):
        # this update's notes first, then the earlier ones from the history file; a new major version starts over.
        history = json.load(open(args.history, encoding="utf-8")) if os.path.exists(args.history) else []
        major = args.to.split(".")[0]
        date = args.date or time.strftime("%Y-%m-%d")
        history = [h for h in history if h["to"] != args.to]
        older = sorted((h for h in history if h["to"].split(".")[0] == major and vkey(h["to"]) < vkey(args.to)),
                       key=lambda h: vkey(h["to"]), reverse=True)
        parts = [f"# Version {args.to}  ({date})\n" + notes.strip()]
        parts += [f"# Version {h['to']}  ({h['date']})\n" + h["notes"].strip() for h in older]
        history.append({"to": args.to, "date": date, "notes": notes.strip()})
        notes = "\n\n".join(parts)
    if not args.online_updater and not args.no_windows_note:
        notes = notes.rstrip() + "\n\n" + WINDOWS_NOTE
    man = {
        "format": 1, "game": args.game, "from": args.from_, "to": args.to,
        "title": args.title or f"{args.game} Update {args.to}", "notes": notes,
        "date": args.date or time.strftime("%Y-%m-%d"), "stamp": stamp, "stamp_text": stamp_text,
        "files": files, "deletes": deletes, "ui": ui,
    }
    if history is not None:
        man["cumulative"] = True  # the notes already hold every earlier update: show them as they are
        with open(args.history, "w", encoding="utf-8") as f:
            json.dump(sorted(history, key=lambda h: vkey(h["to"])), f, indent=1)
            f.write("\n")
    if args.online_updater:
        man.update({"from": [], "to": "", "title": f"{args.game} Updater", "online": {"repo": args.repo}})
    # blob offsets count from the end of the manifest (the "body")
    mj = json.dumps(man, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    payload = os.path.join(tmpdir, "payload.bin")
    with open(payload, "wb") as o, open(body_path, "rb") as b:
        o.write(struct.pack("<I", len(mj)))
        o.write(mj)
        while True:
            c = b.read(1 << 20)
            if not c:
                break
            o.write(c)
    os.remove(body_path)
    return payload, man


def append_payload(out_path, head, payload):
    with open(out_path, "wb") as o:
        if isinstance(head, (bytes, bytearray)):
            o.write(head)
        elif head:
            with open(head, "rb") as h:
                while c := h.read(1 << 20):
                    o.write(c)
        base = o.tell()
        size = 0
        with open(payload, "rb") as p:
            while c := p.read(1 << 20):
                o.write(c)
                size += len(c)
        o.write(TRAILER + struct.pack("<QQ", base, size) + b"GHPEND\0\0")


SH = """#!/bin/sh
# {title}
# Double-click this file (choose Run), or run:  sh "{fname}"
# Keep it inside or next to the game folder. Add --apply to install without a window, --help for more.
S="$(cd "$(dirname "$0")" && pwd)/$(basename "$0")"
for D in "${{TMPDIR:-/tmp}}" "${{XDG_CACHE_HOME:-$HOME/.cache}}" "$(dirname "$S")"; do
  T="$(mktemp -d "$D/ghupdate.XXXXXX" 2>/dev/null)" || continue
  tail -c +{off:012d} "$S" | head -c {size:012d} > "$T/gh_updater" && chmod +x "$T/gh_updater" && "$T/gh_updater" --help >/dev/null 2>&1 && break
  rm -rf "$T"; T=""
done
[ -n "$T" ] || {{ echo "Couldn't unpack the updater (is the disk full?)"; exit 1; }}
"$T/gh_updater" --payload "$S" "$@"
R=$?
rm -rf "$T"
exit $R
"""


def make_sh(out_path, linux_bin, payload, title):
    fname = os.path.basename(out_path)
    size = os.path.getsize(linux_bin)
    head = SH.format(title=title, fname=fname, off=0, size=size).encode()
    head = SH.format(title=title, fname=fname, off=len(head) + 1, size=size).encode()  # same length (fixed width)
    with open(linux_bin, "rb") as f:
        head += f.read()
    append_payload(out_path, head, payload)
    os.chmod(out_path, 0o755)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--hash-list", metavar="FOLDER")
    ap.add_argument("--online-updater", metavar="FOLDER",
                    help="write Update.exe / Update.sh (checks GitHub Releases for .ghpatch files) into FOLDER, e.g. a release folder")
    ap.add_argument("--repo", default="Fett-Ohart/Gearhead-Garage-Overhauled")
    ap.add_argument("--old")
    ap.add_argument("--old-list", action="append", help="hash list of an old release (give one per --from version)")
    ap.add_argument("--new")
    ap.add_argument("--from", dest="from_", action="append", default=[])
    ap.add_argument("--to")
    ap.add_argument("--notes")
    ap.add_argument("--history", default=os.environ.get("GHP_HISTORY") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "history.json"),
                    help="every update's notes since the last major version (read, and this update added); '' for none")
    ap.add_argument("--title")
    ap.add_argument("--date")
    ap.add_argument("--game", default="Gearhead Garage: Overhauled")
    ap.add_argument("--stamp", default="VERSION.txt")
    ap.add_argument("--skin", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "skins", "classic_crest"))
    ap.add_argument("--music", help="use this .ogg instead of the skin's tune")
    ap.add_argument("--no-music", action="store_true")
    ap.add_argument("--exclude", action="append", help="glob of paths to leave out")
    ap.add_argument("--linux-bin")
    ap.add_argument("--windows-bin")
    ap.add_argument("--out", default=".")
    ap.add_argument("--name")
    ap.add_argument("--no-windows-note", action="store_true", help="leave out the 'About the Windows warning' section")
    ap.add_argument("--no-updater", action="store_true",
                    help="don't put Update.sh / Update.exe into the game folder (every patch should, so the next update works)")
    a = ap.parse_args()
    if a.hash_list:
        hash_list(a.hash_list, a.exclude or [])
        return
    if a.online_updater:
        if not (a.linux_bin or a.windows_bin):
            ap.error("--online-updater needs --linux-bin and/or --windows-bin")
        os.makedirs(a.online_updater, exist_ok=True)
        tmp = os.path.join(a.online_updater, ".ghp-tmp")
        os.makedirs(tmp, exist_ok=True)
        a.new = tmp
        payload, man = build_payload(a, tmp)
        if a.linux_bin:
            make_sh(os.path.join(a.online_updater, "Update.sh"), a.linux_bin, payload, man["title"])
        if a.windows_bin:
            append_payload(os.path.join(a.online_updater, "Update.exe"), a.windows_bin, payload)
        shutil.rmtree(tmp)
        print("online updater written to", a.online_updater)
        return
    if not (a.new and a.to and a.from_):
        ap.error("--new, --from and --to are needed")
    if not a.notes:
        ap.error("--notes is needed: every update must say what's new")
    if not a.no_updater:
        # every patch drops the in-folder updater (Update.sh + Update.exe) into the game folder, so the next
        # update can be run from there; built fresh into the new release folder so it ships as normal files
        if not (a.linux_bin and a.windows_bin):
            ap.error("--linux-bin and --windows-bin are needed to put the updater in the game folder (or --no-updater)")
        import copy
        u = copy.copy(a)
        u.online_updater, u.notes = a.new, None
        tmpu = os.path.join(a.new, ".ghp-tmp")
        os.makedirs(tmpu, exist_ok=True)
        u.new = tmpu
        payload_u, man_u = build_payload(u, tmpu)
        make_sh(os.path.join(a.new, "Update.sh"), a.linux_bin, payload_u, man_u["title"])
        append_payload(os.path.join(a.new, "Update.exe"), a.windows_bin, payload_u)
        shutil.rmtree(tmpu)
        print("in-folder updater written to", a.new, "(Update.sh, Update.exe)")
    os.makedirs(a.out, exist_ok=True)
    name = a.name or f"Gearhead-Garage-Overhauled-Update-{a.to}"
    tmp = os.path.join(a.out, ".ghp-tmp")
    os.makedirs(tmp, exist_ok=True)
    payload, man = build_payload(a, tmp)
    title = man["title"]
    outs = []
    p = os.path.join(a.out, name + ".ghpatch")
    append_payload(p, None, payload)
    outs.append(p)
    if a.linux_bin:
        p = os.path.join(a.out, name + "-Linux.sh")
        make_sh(p, a.linux_bin, payload, title)
        outs.append(p)
    if a.windows_bin:
        p = os.path.join(a.out, name + "-Windows.exe")
        append_payload(p, a.windows_bin, payload)
        outs.append(p)
    os.remove(payload)
    os.rmdir(tmp)
    total = sum(f["size"] for f in man["files"])
    print(f"{title}: {len(man['files'])} files ({total / 1e6:.1f} MB unpacked), {len(man['deletes'])} removed")
    for o in outs:
        print(f"  {o}  {os.path.getsize(o) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
