"""Snap bolts that float off their part (car.json tag 313, car space) back onto the part's surface.
Usage: python3 -I fix_bolts.py <car.json to fix in place> <model.json> [limit=2.0] [gap=1.0] [original model.json]
A bolt farther than <limit> from its part's visible surface moves along the line to the nearest
surface point until it sits <gap> above it (normal lug bolts sit 0.9-1.3 off the rim).
With the original model (gh_remodel export) too: a bolt that the rebuilt part now swallows (it sat higher over the
old surface than over the new one, and is now under or nearly flush with it) moves out along the new surface's
normal to the height it had over the old one."""
import json, struct, sys
import numpy as np

def tris(doc, node):
    T = [np.array(p['mesh']['pos']).reshape(-1, 3, 3) + np.array(p['pos']) for p in doc['pieces']
         if p.get('node') == node and not p.get('hidden')]
    return np.concatenate(T) if T else None

def nearest(q, T):
    a, b, c = T[:, 0], T[:, 1], T[:, 2]; n = np.cross(b - a, c - a); n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum('td,td->t', q - a, n); p = q - d[:, None] * n
    ins = (np.einsum('td,td->t', np.cross(b - a, p - a), n) >= 0) & (np.einsum('td,td->t', np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum('td,td->t', np.cross(a - c, p - c), n) >= 0)
    best = np.where(ins[:, None], p, np.inf)
    for u, v in ((a, b), (b, c), (c, a)):
        uv = v - u; t = np.clip(np.einsum('td,td->t', q - u, uv) / (np.einsum('td,td->t', uv, uv) + 1e-12), 0, 1)
        s = u + t[:, None] * uv
        use = ~ins & (np.linalg.norm(q - s, axis=1) < np.linalg.norm(q - np.where(np.isfinite(best), best, 1e9), axis=1))
        best[use] = s[use]
    dist = np.linalg.norm(q - best, axis=1); i = dist.argmin(); return best[i], dist[i]

def signed(q, T):
    """Height of q over the nearest surface (negative under it), the nearest point and the surface normal there
    (the mean of the faces touching that point that face q; two-sided sheets count their side towards q)."""
    a, b, c = T[:, 0], T[:, 1], T[:, 2]; n = np.cross(b - a, c - a); n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    p, d = nearest(q, T)
    near = np.array([np.linalg.norm(nearest(p, T[i:i + 1])[0] - p) < 1e-4 for i in range(len(T))])
    facing = near & ((q - p) @ n.T >= 0)
    m = n[facing].sum(0) if facing.any() else n[near].sum(0)
    m = m / (np.linalg.norm(m) + 1e-12)
    return d * (1 if (q - p) @ m >= 0 else -1), p, m

def ray_hits(o, v, T):
    """Distances along the ray o + t v (v unit) where it crosses the triangles T."""
    a, b, c = T[:, 0], T[:, 1], T[:, 2]; e1, e2 = b - a, c - a
    h = np.cross(v, e2); det = np.einsum('td,td->t', e1, h); ok = np.abs(det) > 1e-9
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0); s = o - a
    u = np.einsum('td,td->t', s, h) * inv; qv = np.cross(s, e1)
    w = (qv @ v) * inv; t = np.einsum('td,td->t', e2, qv) * inv
    hit = ok & (u >= -1e-6) & (w >= -1e-6) & (u + w <= 1 + 1e-6)
    return t[hit]

if __name__ == '__main__':
    path, model = sys.argv[1], sys.argv[2]
    limit = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0
    gap = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0
    orig = json.load(open(sys.argv[5])) if len(sys.argv) > 5 else None
    cj = json.load(open(path)); doc = json.load(open(model)); moved = 0
    for rec in cj['parts']:
        node = next((e['value'] for e in rec['record'] if e['tag'] == 304), None)
        name = next((e['value'] for e in rec['record'] if e['tag'] == 301), '?')
        T = None; T0 = None
        for e in rec['record']:
            if e['tag'] != 313: continue
            if T is None: T = tris(doc, node); T0 = tris(orig, node) if orig else None
            if T is None: break
            q = np.array(e['value']['floats'][:3], float); p, d = nearest(q, T)
            if d <= limit:
                if T0 is None: continue
                h1 = signed(q, T)[0]; h0, p0, n0 = signed(q, T0)
                if not (h1 < h0 - 0.3 and h1 < 0.5): continue
                # the new surface where the old surface's normal through the bolt crosses it; same height over it
                t = ray_hits(p0 - 3 * n0, n0, T)
                if not len(t): continue
                t = t[np.argmin(np.abs(t - 3))]
                nq = p0 - 3 * n0 + n0 * (t + max(h0, 0.0))
                print(f'{name}: bolt {h1:.2f} over the part -> {signed(nq, T)[0]:.2f} (was {h0:.2f} over the old part)')
            else:
                nq = p + (q - p) / d * gap
                print(f'{name}: bolt {d:.2f} -> {gap:.2f} off')
            e['value']['floats'][:3] = [round(float(x), 4) for x in nq]
            if 'ints' in e['value']:   # same numbers as raw float bits (converter output)
                e['value']['ints'][:3] = [struct.unpack('<i', struct.pack('<f', x))[0] for x in e['value']['floats'][:3]]
            moved += 1
    json.dump(cj, open(path, 'w'), indent=1)
    print(f'{moved} bolts moved')
