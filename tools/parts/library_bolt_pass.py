"""Bolt standard (data/parts/bolt_standard.json) for the official parts library (data/parts/library/<id>/part.json):
a part with too few bolts gets more on its own outward surface, spread away from the old ones; too many are trimmed.
Fitting a library part onto a vehicle (game fit_part, fitlib.py, gh_remodel accessories) carries its bolts along.
Run by make_library.py and make_accessories.py after they write the library; can be run on its own.
Usage: python3 -I tools/parts/library_bolt_pass.py [library dir]"""
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from carmesh import CarMesh  # noqa: E402
import bolt_standard         # noqa: E402

KINDS = {'bike': 'bike', 'rig': 'rig', 'semi': 'rig', 'atv': 'atv', 'kart': 'kart'}


def spots(T, have, n):
    """n new bolt spots on the triangles T, facing out from the part's center, away from the bolts it has."""
    mid = (T.reshape(-1, 3).min(0) + T.reshape(-1, 3).max(0)) / 2
    nrm = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    a = np.linalg.norm(nrm, axis=1)
    ok = a > 1e-6
    C, N, A = T[ok].mean(1), nrm[ok] / a[ok][:, None], a[ok] / 2
    out = np.einsum('ij,ij->i', N, C - mid) > 0
    big = A >= np.percentile(A, 30) if len(A) > 4 else np.ones(len(A), bool)
    sel = out & big
    if sel.sum() < n:
        sel = big if big.sum() >= n else np.ones(len(A), bool)
    idx = bolt_standard._spread(C[sel], list(have), n)
    return [[round(float(x), 3) for x in C[sel][i] + N[sel][i] * 0.2] for i in idx]


def run(lib):
    changed = 0
    for pid in sorted(os.listdir(lib)):
        pj = os.path.join(lib, pid, 'part.json')
        if not os.path.exists(pj):
            continue
        d = json.load(open(pj))
        kind = KINDS.get(d.get('fits') if isinstance(d.get('fits'), str) else 'car', 'car')
        lo, hi, _ = bolt_standard.bounds(d['name'], kind)
        bolts = d.get('bolts', [])
        if lo <= len(bolts) <= hi:
            continue
        if len(bolts) > hi:
            keep = sorted(bolt_standard._spread(np.array(bolts), [], hi))
            d['bolts'] = [bolts[i] for i in keep]
        else:
            g = os.path.join(lib, pid, 'part.gltf')
            if not os.path.exists(g):
                continue
            nodes = CarMesh(g).nodes
            T = np.concatenate(list(nodes.values())) if nodes else None
            if T is None or not len(T):
                continue
            d['bolts'] = bolts + spots(T, bolts, lo - len(bolts))
        json.dump(d, open(pj, 'w'), indent=1)
        changed += 1
        print(f'  {pid}: {len(bolts)} -> {len(d["bolts"])} bolts')
    print(f'library bolt standard: {changed} parts changed')


if __name__ == '__main__':
    run(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..', 'data', 'parts', 'library'))
