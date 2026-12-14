"""Bolt standard (data/parts/bolt_standard.json): how many bolts a part should have, by its name and vehicle kind.
Builders use target() to pick counts; the report checks a whole asset pack.

Usage: python3 -I tools/parts/bolt_standard.py <assets out> [--all]   (report: parts outside their range, by rule)"""
import json
import os
import re
import sys
from collections import Counter, defaultdict

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
_RULES = None


def rules():
    global _RULES
    if _RULES is None:
        _RULES = json.load(open(os.path.join(ROOT, 'data', 'parts', 'bolt_standard.json')))['rules']
    return _RULES


def words(name):
    return set(re.findall(r"[a-z0-9]+", name.lower()))


def rule_for(name):
    w = words(name)
    for r in rules():
        if r['words'] and not (w & set(r['words'])):
            continue
        if w & set(r.get('not', [])):
            continue
        if not set(r.get('all', [])) <= w:
            continue
        return r
    return rules()[-1]


def bounds(name, kind='car'):
    """(min, max, label) bolts for a part of this vehicle kind."""
    r = rule_for(name)
    lo, hi = r.get('kinds', {}).get(kind, [r['min'], r['max']])
    return lo, hi, r['label']


def target(name, kind='car', current=None):
    """The count a builder should use: the current count when it is in range, else the nearest end of the range."""
    lo, hi, _ = bounds(name, kind)
    if current is None:
        return lo if lo > 0 else 0
    return min(max(current, lo), hi)


def records(path):
    car = json.load(open(path))
    out = []
    for p in car.get('parts', []):
        rec = {e['tag']: e['value'] for e in p.get('record', [])}
        if 301 not in rec:
            continue
        n = sum(1 for e in p.get('record', []) if e['tag'] == 313)   # one 313 entry per bolt
        out.append((rec[301], n, bool(rec.get(302))))
    return car, out


def report(out_dir, show_all=False):
    idx = json.load(open(os.path.join(out_dir, 'cars', 'index.json')))
    bad = defaultdict(Counter)
    total = Counter()
    for r in idx:
        folder = r['folder']
        kind = r.get('kind', 'car')
        path = os.path.join(out_dir, 'remodel', 'cars', folder, 'car.json')
        if not os.path.exists(path):
            path = os.path.join(out_dir, 'cars', folder, 'car.json')
        kit = os.path.join(out_dir, 'parts', 'cars', folder, 'parts.json')   # Enhanced kit of an official car
        recs = []
        for f in (path, kit):
            if not os.path.exists(f):
                continue
            try:
                recs += records(f)[1]
            except (ValueError, KeyError):
                continue
        for name, n, custom in recs:
            lo, hi, label = bounds(name, kind)
            total[kind] += 1
            if not lo <= n <= hi:
                bad[kind][(label, 'few' if n < lo else 'many')] += 1
                if show_all:
                    print(f"{folder}: {name}: {n} bolts (want {lo}-{hi}, {label})")
    for kind in sorted(total):
        nbad = sum(bad[kind].values())
        print(f"{kind}: {total[kind]} parts, {nbad} outside the standard " + ', '.join(f"{l} {d} {c}" for (l, d), c in bad[kind].most_common()))
    return sum(sum(c.values()) for c in bad.values())


# Fett's floor (Dec 13-14): these must never be loosened by a rules edit
FLOOR = {'Left Front Wheel': 4, 'Left Front Fender': 4, 'Left Rear Quarter Panel': 4, 'Hood': 4, 'Left Door': 4,
         'Front Bumper': 4, 'Roof': 4, 'Front Seats': 4, 'Grille': 4, 'Headlights': 2, 'Tail Lights': 2, 'Battery': 2,
         'Alternator': 2, 'Engine Block': 4}


def floor_ok():
    bad = [(n, bounds(n)[0], want) for n, want in FLOOR.items() if bounds(n)[0] < want]
    for n, got, want in bad:
        print(f"rules too loose: {n} may have {got} bolts, at least {want} wanted")
    return not bad


if __name__ == '__main__':
    ok = floor_ok()
    sys.exit(1 if report(sys.argv[1], '--all' in sys.argv) or not ok else 0)


# ---------------------------------------------------------------- builders: bring a model's rules to the standard

def _surface(m, part):
    """(centroids, normals, areas) of the part's visible surface; Tube pieces add points along their path."""
    import numpy as np
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'carmodels'))
    from parts import piece_tris
    C, N, A = [], [], []
    for p in m.pieces:
        if (p.get('part') or p['name']) != part or p.get('hidden') or p.get('node') == '$0Body':
            continue   # ($0Body = parts.FRAME: drawn with the body, not with the part)
        if p['shape'] == 'Tube':
            c = np.array(p['pos'], float)
            pts = [c + np.array(q, float) for q in p.get('path', [])]
            r = p.get('thick', 1) / 2
            for a, b in zip(pts, pts[1:]):
                for t in (0.25, 0.5, 0.75):
                    q = a + (b - a) * t
                    C.append(q + np.array([0, r, 0])); N.append(np.array([0, 1.0, 0])); A.append(r * np.linalg.norm(b - a) / 3)
            continue
        if p['shape'] == 'Shell' and not len(piece_tris(p)):   # no mesh here: bolts along its bottom edges
            c = np.array(p['pos'], float)
            for s in p.get('sections', []):
                w = min(s[3], s[4])
                for side in (-1, 1):
                    C.append(c + np.array([s[0], s[1], side * w])); N.append(np.array([0, -1.0, 0])); A.append(w)
            continue
        T = piece_tris(p)
        if not len(T):
            continue
        n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
        a = np.linalg.norm(n, axis=1)
        ok = a > 1e-6
        C += list(T[ok].mean(1)); N += list(n[ok] / a[ok][:, None]); A += list(a[ok] / 2)
    if not C:
        return None
    return np.array(C), np.array(N), np.array(A)


def _spread(pts, keep, n):
    """Farthest-point pick of n points (indexes into pts), starting from the points in keep."""
    import numpy as np
    chosen = []
    d = np.full(len(pts), np.inf)
    for q in keep:
        d = np.minimum(d, np.linalg.norm(pts - np.asarray(q, float), axis=1))
    for _ in range(n):
        i = int(np.argmax(d)) if np.isfinite(d).any() else 0
        chosen.append(i)
        d = np.minimum(d, np.linalg.norm(pts - pts[i], axis=1))
    return chosen


def enforce(m, kind='car', rules_=None):
    """Brings every part's bolt list in m.rules into its standard range: too few get more spots on the part's own
    outward surface, spread away from the existing ones (0.4 above it); too many keep an even spread. Wheels get a
    lug ring of the right count. Returns {part: (old, new)} for the parts changed."""
    import numpy as np
    rules_ = rules_ if rules_ is not None else getattr(m, 'rules', {}) or {}
    allc = np.array([p['pos'] for p in m.pieces], float)
    mid = (allc.min(0) + allc.max(0)) / 2 if len(allc) else np.zeros(3)
    changed = {}
    for part, r in rules_.items():
        bolts = [list(map(float, b)) for b in r.get('bolts', [])]
        lo, hi, label = bounds(part, kind)
        n = len(bolts)
        if lo <= n <= hi:
            continue
        want = min(max(n, lo), hi)
        if label == 'Wheels':
            wheel = next((p for p in m.pieces if (p.get('part') or p['name']) == part and p['shape'] == 'Wheel'), None)
            if wheel is not None:
                sys.path.insert(0, os.path.join(ROOT, 'tools', 'carmodels'))
                import kit
                try:
                    r['bolts'] = kit.lug_ring(m, wheel['name'], want)
                    changed[part] = (n, want)
                    continue
                except Exception:   # noqa: BLE001  (an odd wheel: fall through to the surface spread)
                    pass
        if n > hi:
            idx = _spread(np.array(bolts), [], hi)
            r['bolts'] = [bolts[i] for i in sorted(idx)]
            changed[part] = (n, hi)
            continue
        S = _surface(m, part)
        if S is None:
            continue
        C, N, A = S
        out = np.einsum('ij,ij->i', N, C - mid) > 0
        big = A >= np.percentile(A, 30) if len(A) > 4 else np.ones(len(A), bool)
        # not on the far ends of the part's long axis: rounded ends and end caps come out smaller in the made car
        lo_, hi_ = C.min(0), C.max(0)
        ax = int(np.argmax(hi_ - lo_))
        span = hi_[ax] - lo_[ax]
        inner = (C[:, ax] > lo_[ax] + 0.12 * span) & (C[:, ax] < hi_[ax] - 0.12 * span)
        sel = out & big & inner
        if sel.sum() < want - n:
            sel = out & big
        if sel.sum() < want - n:
            sel = big if big.sum() >= want else np.ones(len(A), bool)
        pts, nrm = C[sel], N[sel]
        idx = _spread(pts, bolts, want - n)
        bolts += [[round(float(v), 2) for v in pts[i] + nrm[i] * 0.4] for i in idx]
        r['bolts'] = bolts
        changed[part] = (n, len(bolts))
    return changed
