"""Snap bolts that float off their part (car.json tag 313, car space) back onto the part's surface.
Usage: python3 -I fix_bolts.py <car.json to fix in place> <model.json> [limit=2.0] [gap=1.0]
A bolt farther than <limit> from its part's visible surface moves along the line to the nearest
surface point until it sits <gap> above it (normal lug bolts sit 0.9-1.3 off the rim)."""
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

if __name__ == '__main__':
    path, model = sys.argv[1], sys.argv[2]
    limit = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0
    gap = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0
    cj = json.load(open(path)); doc = json.load(open(model)); moved = 0
    for rec in cj['parts']:
        node = next((e['value'] for e in rec['record'] if e['tag'] == 304), None)
        name = next((e['value'] for e in rec['record'] if e['tag'] == 301), '?')
        T = None
        for e in rec['record']:
            if e['tag'] != 313: continue
            if T is None: T = tris(doc, node)
            if T is None: break
            q = np.array(e['value']['floats'][:3], float); p, d = nearest(q, T)
            if d <= limit: continue
            nq = p + (q - p) / d * gap
            e['value']['floats'][:3] = [round(float(x), 4) for x in nq]
            if 'ints' in e['value']:   # same numbers as raw float bits (converter output)
                e['value']['ints'][:3] = [struct.unpack('<i', struct.pack('<f', x))[0] for x in e['value']['floats'][:3]]
            print(f'{name}: bolt {d:.2f} -> {gap:.2f} off'); moved += 1
    json.dump(cj, open(path, 'w'), indent=1)
    print(f'{moved} bolts moved')
