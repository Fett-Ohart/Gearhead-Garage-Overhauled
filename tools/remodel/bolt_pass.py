"""Bolt standard for the official cars' Enhanced copy (data/parts/bolt_standard.json): parts with too few bolts get
more on their own outward surface, spread away from the old ones; wheels get an even lug ring of the standard count.
The Original car.json (cars/<car>/car.json) is never touched, so Original mode keeps the 1999 counts.
Usage: python3 -I bolt_pass.py <remodel car.json to fix in place> <remodel model.json>"""
import json
import os
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'parts'))
import bolt_standard  # noqa: E402


def node_tris(doc, node):
    T = [np.array(p['mesh']['pos'], float).reshape(-1, 3, 3) + np.array(p['pos'], float) for p in doc['pieces']
         if p.get('node') == node and not p.get('hidden') and p.get('mesh')]
    return np.concatenate(T) if T else None


def entry(q):
    f = [round(float(x), 4) for x in q]
    return {'tag': 313, 'value': {'ints': [struct.unpack('<i', struct.pack('<f', x))[0] for x in f], 'floats': f}}


def lug_ring(T, mid, n):
    lo, hi = T.reshape(-1, 3).min(0), T.reshape(-1, 3).max(0)
    ext = hi - lo
    ax = int(np.argmin(ext))
    c = (lo + hi) / 2
    out = 1 if c[ax] >= mid[ax] else -1
    face = hi[ax] + 0.4 if out > 0 else lo[ax] - 0.4
    dia = min(ext[(ax + 1) % 3], ext[(ax + 2) % 3])
    u, v = (ax + 1) % 3, (ax + 2) % 3
    pts = []
    for k in range(n):
        q = c.copy()
        q[ax] = face
        q[u] += dia * 0.15 * np.cos(2 * np.pi * k / n + 0.3)
        q[v] += dia * 0.15 * np.sin(2 * np.pi * k / n + 0.3)
        pts.append(q)
    return pts


def fix(rec, tris, mid, kind='car'):
    """Brings one part record's bolts (313 entries) into the standard; tris() gives the part's triangles (or None).
    Returns the number of bolts added (negative when trimmed)."""
    r = rec['record']
    name = next((e['value'] for e in r if e['tag'] == 301), None)
    if not name:
        return 0
    old = [e for e in r if e['tag'] == 313]
    lo, hi, label = bolt_standard.bounds(name, kind)
    if lo <= len(old) <= hi:
        return 0
    T = tris()
    if T is None or not len(T):
        return 0
    if label == 'Wheels':
        want = min(max(len(old), lo), hi)
        new = [entry(q) for q in lug_ring(T, mid, want)]
    elif len(old) > hi:
        pts = np.array([e['value']['floats'][:3] for e in old])
        keep = sorted(bolt_standard._spread(pts, [], hi))
        new = [old[i] for i in keep]
    else:
        n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
        a = np.linalg.norm(n, axis=1)
        ok = a > 1e-6
        C, N, A = T[ok].mean(1), n[ok] / a[ok][:, None], a[ok] / 2
        out = np.einsum('ij,ij->i', N, C - mid) > 0
        big = A >= np.percentile(A, 30) if len(A) > 4 else np.ones(len(A), bool)
        sel = out & big
        if sel.sum() < lo:
            sel = big if big.sum() >= lo else np.ones(len(A), bool)
        have = [e['value']['floats'][:3] for e in old]
        idx = bolt_standard._spread(C[sel], have, lo - len(old))
        new = old + [entry(C[sel][i] + N[sel][i] * 0.4) for i in idx]
    rest = [e for e in r if e['tag'] != 313]
    at = next((i for i, e in enumerate(rest) if e['tag'] > 313), len(rest))   # tags stay in order
    rec['record'] = rest[:at] + new + rest[at:]
    return len(new) - len(old)


def main(path, model):
    cj = json.load(open(path))
    doc = json.load(open(model))
    allp = np.concatenate([np.array(p['mesh']['pos'], float).reshape(-1, 3) + np.array(p['pos'], float)
                           for p in doc['pieces'] if p.get('mesh') and not p.get('spare') and p.get('node') != 'model'])
    mid = (allp.min(0) + allp.max(0)) / 2
    added = 0
    for rec in cj['parts']:
        node = next((e['value'] for e in rec['record'] if e['tag'] == 304), None)
        if node:
            added += fix(rec, lambda: node_tris(doc, node), mid)
    json.dump(cj, open(path, 'w'), indent=1)
    print(f'{added:+d} bolts (bolt standard)')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
