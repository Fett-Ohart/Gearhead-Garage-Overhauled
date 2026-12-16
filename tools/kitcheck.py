"""Full-parts-range check (Fett's rule, 2026-12-13: no vehicle ships missing a sensible part).

Every vehicle type's standard list lives in data/kinds/<kind>.json "standard":
  "stock":    [[label, regex], ...]  a stock (not custom) part whose name matches the regex (any case) must exist
  "upgrades": [[label, regex], ...]  an upgrade (custom) part whose name matches must exist
  "min_upgrades": n                  at least n different upgrade parts (left/right/front/rear pairs count once)
A vehicle may skip an item it can't sensibly have (an air-cooled engine has no radiator) with a reason:
  car.json "kit_skip": {label: reason}, or data/parts/kit_skip.json {folder: {label: reason}} for the 14 originals.
Parts are read from the pack: cars/<folder>/car.json plus its Enhanced kit parts/cars/<folder>/parts.json.

Run: python3 -I tools/kitcheck.py <assets> [--enforce kind,kind|all] [--kind k] [--json out.json] [folder ...]
Exit 1 when a vehicle of an enforced kind has a gap. ship_cars/ship_bikes/ship_rigs call check_folder()."""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIDES = re.compile(r"\b(left|right|front|rear|back|inner|outer|l|r|f|b)\b\.? ?", re.I)


def load_standards(kinds_dir=None):
    kinds_dir = kinds_dir or os.path.join(ROOT, "data", "kinds")
    out = {}
    for f in sorted(os.listdir(kinds_dir)):
        if f.endswith(".json") and f != "index.json":
            j = json.load(open(os.path.join(kinds_dir, f)))
            if "standard" in j:
                out[j.get("id", f[:-5])] = j["standard"]
    return out


def load_skips(path=None):
    path = path or os.path.join(ROOT, "data", "parts", "kit_skip.json")
    return json.load(open(path)) if os.path.exists(path) else {}


def _records(parts):
    out = []
    for p in parts:
        d = {f["tag"]: f["value"] for f in p.get("record", [])}
        if isinstance(d.get(301), str):
            out.append((d[301].strip(), d.get(302, 0) == 1))
    return out


def vehicle_parts(assets, folder):
    cj = json.load(open(os.path.join(assets, "cars", folder, "car.json")))
    parts = _records(cj.get("parts", []))
    kit = os.path.join(assets, "parts", "cars", folder, "parts.json")
    if os.path.exists(kit):
        parts += _records(json.load(open(kit)).get("parts", []))
    return cj, parts


def base_name(n):
    return re.sub(r"\s+", " ", SIDES.sub("", n)).strip().lower()


def check_parts(kind, parts, standard, skip=None):
    """parts: [(name, custom)]. Returns (missing [labels], upgrade count, skipped {label: reason})."""
    skip = dict(skip or {})
    stock = [n for n, c in parts if not c]
    ups = [n for n, c in parts if c]
    missing, used = [], {}
    for group, names in (("stock", stock), ("upgrades", ups)):
        for label, rx in standard.get(group, []):
            if label in skip:
                used[label] = skip[label]
                continue
            r = re.compile(rx, re.I)
            if not any(r.search(n) for n in names):
                missing.append(("upgrade: " if group == "upgrades" else "") + label)
    n_up = len({base_name(n) for n in ups})
    need = standard.get("min_upgrades", 0)
    if n_up < need and "min_upgrades" not in skip:
        missing.append(f"only {n_up} upgrades (at least {need})")
    return missing, n_up, used


def check_folder(assets, folder, standards=None, skips=None):
    standards = standards if standards is not None else load_standards()
    skips = skips if skips is not None else load_skips()
    cj, parts = vehicle_parts(assets, folder)
    kind = cj.get("kind", "car")
    std = standards.get(kind)
    if std is None:
        return kind, None, 0, {}
    skip = dict(skips.get(folder, {}))
    skip.update(cj.get("kit_skip", {}))
    missing, n_up, used = check_parts(kind, parts, std, skip)
    return kind, missing, n_up, used


def main(argv):
    assets = argv[0]
    enforce, only_kind, out_json, folders = set(), None, None, []
    it = iter(argv[1:])
    for a in it:
        if a == "--enforce":
            enforce = set(next(it).split(","))
        elif a == "--kind":
            only_kind = next(it)
        elif a == "--json":
            out_json = next(it)
        else:
            folders.append(a)
    index = json.load(open(os.path.join(assets, "cars", "index.json")))
    rows = [r for r in index if not folders or r["folder"] in folders]
    standards, skips = load_standards(), load_skips()
    report, bad = [], 0
    for r in rows:
        if not os.path.exists(os.path.join(assets, "cars", r["folder"], "car.json")):
            continue
        kind, missing, n_up, used = check_folder(assets, r["folder"], standards, skips)
        if only_kind and kind != only_kind:
            continue
        if missing is None:  # a shipped type with no standard list: nothing says what it must have
            missing = [f"no standard list for kind '{kind}' (data/kinds/{kind}.json)"]
        report.append({"folder": r["folder"], "name": r.get("name", ""), "kind": kind, "upgrades": n_up,
                       "missing": missing, "skipped": used})
        if missing:
            enforced = kind in enforce or "all" in enforce
            flag = "FAIL" if enforced else "gap "
            bad += enforced
            print(f"{flag} {kind:7} {r['folder']}: {', '.join(missing)}")
    full = sum(1 for x in report if x["missing"] == [])
    print(f"{full} of {len(report)} vehicles have the full range")
    if out_json:
        json.dump(report, open(out_json, "w"), indent=1)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
