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

def _piece_tris(p):
    """piece_tris, but Round and Ball pieces as the cylinder / ball the made car draws (not their boxes)."""
    import numpy as np
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'carmodels'))
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'parts'))
    from parts import piece_tris, rotation
    if p['shape'] == 'Tube':   # the bar along its path (piece_tris leaves thin lines out)
        import kitlib
        c = np.array(p['pos'], float)
        pts = [tuple(c + np.array(q, float)) for q in p.get('path', [])]
        return np.asarray(kitlib.tube(pts, p.get('thick', 2) / 2, segs=10), float).reshape(-1, 3, 3) if len(pts) > 1 \
            else np.zeros((0, 3, 3))
    if p['shape'] in ('Round', 'Ball'):
        import kitlib
        T = (kitlib.cyl((0, -0.5, 0), (0, 1, 0), 0.5, 1.0, segs=24) if p['shape'] == 'Round'
             else kitlib.sphere((0, 0, 0), 0.5, segs=20))
        V = np.asarray(T, float).reshape(-1, 3) * np.array(p['size'], float)
        R = np.array(rotation(p.get('rot', [0, 0, 0])), float)
        return (V @ R.T + np.array(p['pos'], float)).reshape(-1, 3, 3)
    return piece_tris(p)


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
        if p['shape'] == 'Shell' and not len(_piece_tris(p)):   # no mesh here: bolts along its bottom edges
            c = np.array(p['pos'], float)
            for s in p.get('sections', []):
                w = min(s[3], s[4])
                for side in (-1, 1):
                    C.append(c + np.array([s[0], s[1], side * w])); N.append(np.array([0, -1.0, 0])); A.append(w)
            continue
        T = _piece_tris(p)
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


def _part_tris(m, part):
    """The part's own triangles (model space), for how far a bolt sits from it; None if it has no mesh here."""
    import numpy as np
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'carmodels'))
    from parts import piece_tris
    out = []
    for p in m.pieces:
        if (p.get('part') or p['name']) != part or p.get('hidden') or p.get('node') == '$0Body':
            continue
        if p['shape'] == 'Wheel':
            return None   # wheels: their lug rings
        T = _piece_tris(p)
        if p['shape'] == 'Shell' and not len(T):
            return None   # a shell with no mesh here: its spots come from its sections
        if len(T):
            out.append(np.asarray(T, float))
    return np.concatenate(out) if out else None


def _dist(q, T):
    """Distance from point q to the nearest of the triangles T (n, 3, 3)."""
    import numpy as np
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    n = np.cross(b - a, c - a)
    n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum('td,td->t', q - a, n)
    p = q - d[:, None] * n
    ins = (np.einsum('td,td->t', np.cross(b - a, p - a), n) >= 0) & (np.einsum('td,td->t', np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum('td,td->t', np.cross(a - c, p - c), n) >= 0)

    def seg(u, v):
        uv = v - u
        t = np.clip(np.einsum('td,td->t', q - u, uv) / (np.einsum('td,td->t', uv, uv) + 1e-12), 0, 1)
        return np.linalg.norm(q - (u + t[:, None] * uv), axis=1)
    return float(np.where(ins, np.abs(d), np.minimum(np.minimum(seg(a, b), seg(b, c)), seg(c, a))).min())


SNAP = 0.7   # a bolt farther than this from its own part's surface is moved onto it (check_car allows 1.2)


def snap(m, part, bolts, mid):
    """Bolts that sit off the part (a spot on its box face, a guess at a light's middle) move to spots on its own
    outward surface, spread away from the bolts that were already on it. Returns (bolts, moved)."""
    import numpy as np
    T = _part_tris(m, part)
    if T is None or not bolts:
        return bolts, 0
    keep = [b for b in bolts if _dist(np.array(b, float), T) <= SNAP]
    k = len(bolts) - len(keep)
    if not k:
        return bolts, 0
    S = _surface(m, part)
    if S is None:
        return bolts, 0
    pts, nrm = _spots(S, mid, k)
    idx = _spread(pts, keep, k)
    return keep + [[round(float(v), 2) for v in pts[i] + nrm[i] * 0.4] for i in idx], k


def _spots(S, mid, want):
    """Candidate bolt spots (points, normals) on a part's surface: outward, not tiny, off the long axis ends."""
    import numpy as np
    C, N, A = S
    out = np.einsum('ij,ij->i', N, C - mid) > 0
    big = A >= np.percentile(A, 30) if len(A) > 4 else np.ones(len(A), bool)
    lo_, hi_ = C.min(0), C.max(0)
    ax = int(np.argmax(hi_ - lo_))
    span = hi_[ax] - lo_[ax]
    inner = (C[:, ax] > lo_[ax] + 0.12 * span) & (C[:, ax] < hi_[ax] - 0.12 * span)
    sel = out & big & inner
    if sel.sum() < want:
        sel = out & big
    if sel.sum() < want:
        sel = big if big.sum() >= want else np.ones(len(A), bool)
    return C[sel], N[sel]


def resnap(m, rules=None):
    """Moves every part's off-part bolts back onto it (see snap); wheels keep their lug rings. Returns parts moved."""
    import numpy as np
    rules = rules if rules is not None else getattr(m, 'rules', {}) or {}
    allc = np.array([p['pos'] for p in m.pieces], float)
    mid = (allc.min(0) + allc.max(0)) / 2 if len(allc) else np.zeros(3)
    moved = {}
    for part, r in rules.items():
        if bounds(part)[2] == 'Wheels' or not r.get('bolts'):
            continue
        b, k = snap(m, part, [list(map(float, q)) for q in r['bolts']], mid)
        if k:
            r['bolts'] = b
            moved[part] = k
    return moved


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
        if label != 'Wheels':
            bolts, moved = snap(m, part, bolts, mid)
            if moved:
                r['bolts'] = bolts
                changed[part] = (len(bolts), len(bolts))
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
        # not on the far ends of the part's long axis: rounded ends and end caps come out smaller in the made car
        pts, nrm = _spots(S, mid, want - n)
        idx = _spread(pts, bolts, want - n)
        bolts += [[round(float(v), 2) for v in pts[i] + nrm[i] * 0.4] for i in idx]
        r['bolts'] = bolts
        changed[part] = (n, len(bolts))
    return changed
