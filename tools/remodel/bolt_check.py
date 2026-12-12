"""Bolt check: distance from each bolt (car.json tag 313, car space) to its part's visible surface.
Usage: python3 -I bolt_check.py <car.json> <model.json> [<model.json> ...]   (prints per part: worst distance)"""
import json, sys
import numpy as np

def tris(doc, node):
    T = [np.array(p['mesh']['pos']).reshape(-1, 3, 3) + np.array(p['pos']) for p in doc['pieces']
         if p.get('node') == node and not p.get('hidden')]
    return np.concatenate(T) if T else None

def ptri(q, T):
    a, b, c = T[:, 0], T[:, 1], T[:, 2]; n = np.cross(b - a, c - a); n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum('td,td->t', q - a, n); p = q - d[:, None] * n
    ins = (np.einsum('td,td->t', np.cross(b - a, p - a), n) >= 0) & (np.einsum('td,td->t', np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum('td,td->t', np.cross(a - c, p - c), n) >= 0)
    def seg(u, v):
        uv = v - u; t = np.clip(np.einsum('td,td->t', q - u, uv) / (np.einsum('td,td->t', uv, uv) + 1e-12), 0, 1)
        return np.linalg.norm(q - (u + t[:, None] * uv), axis=1)
    dist = np.where(ins, np.abs(d), np.minimum(np.minimum(seg(a, b), seg(b, c)), seg(c, a)))
    i = dist.argmin(); return dist[i]

def check(cj, doc):
    out = []
    for rec in cj['parts']:
        r = {e['tag']: e['value'] for e in rec['record'] if e['tag'] != 313}
        bolts = [e['value']['floats'] for e in rec['record'] if e['tag'] == 313]
        if not bolts: continue
        T = tris(doc, r.get(304))
        if T is None: out.append((r.get(301), r.get(304), len(bolts), None)); continue
        ds = [ptri(np.array(b, float), T) for b in bolts]
        out.append((r.get(301), r.get(304), len(bolts), ds))
    return out

if __name__ == '__main__':
    cj = json.load(open(sys.argv[1]))
    docs = [json.load(open(p)) for p in sys.argv[2:]]
    res = [check(cj, d) for d in docs]
    for i, row in enumerate(res[0]):
        cols = []
        for r in res:
            ds = r[i][3]
            cols.append('no mesh' if ds is None else f'max {max(ds):5.2f}')
        print(f'{row[0]:<24} {row[1]:<14} {row[2]:>2} bolts  ' + '  |  '.join(cols))
