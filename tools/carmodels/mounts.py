"""Mounts for parts that touch nothing (check_car "floats"): a part hanging in the air gets a short dark bracket from
its nearest point to the nearest surface of the vehicle (another part or the body), the way it would really be held
on. The bracket is one more piece of the same part (same tab, node and bolts), so the job does not change.

Run on a finished model just before it is saved (after the side swap of rigkit.left_hand_drive): attach_floating(m).
GH_MOUNTS=0 leaves the models as they are."""
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "parts"))

TOUCH = 0.8     # closer than this touches (check_car allows 2; rounded edges come out up to ~1 smaller in the made mesh)
REACH = 40.0    # farther than this is a placement bug, not a missing bracket: left for check_car to report
DARK = (0.16, 0.16, 0.17)


def _part(p):
    return p.get("part") or p["name"]


def _tris(p):
    import bolt_standard
    try:
        T = bolt_standard._piece_tris(p)
    except Exception:   # noqa: BLE001  (an odd piece: no surface to measure)
        return np.zeros((0, 3, 3))
    return np.asarray(T, float).reshape(-1, 3, 3)


def _samples(T):
    """Vertices, edge midpoints and triangle centers: enough points to measure a gap on big flat faces too."""
    if not len(T):
        return np.zeros((0, 3))
    mids = (T + np.roll(T, -1, axis=1)) / 2
    return np.concatenate([T.reshape(-1, 3), mids.reshape(-1, 3), T.mean(1)])


def attach_floating(m, reach=REACH):
    """Adds a bracket piece to every part that touches nothing. Returns {part: gap} for the parts given one."""
    if os.environ.get("GH_MOUNTS", "1") == "0":
        return {}
    from scipy.spatial import cKDTree
    import check_car
    pieces = [p for p in m.pieces if not p.get("hidden") and not p.get("spare")]
    by = {}
    for p in pieces:
        by.setdefault(_part(p), []).append(p)
    tris = {id(p): _tris(p) for p in pieces}
    names = sorted(by)
    ids = {n: k for k, n in enumerate(names)}
    wheelish = {n for n, ps in by.items() if any(p["shape"] in ("Wheel", "Spin") for p in ps)}
    S, L, TT, TL = [], [], [], []
    for p in pieces:
        T = tris[id(p)]
        if len(T) and _part(p) not in wheelish:   # a wheel turns: nothing is held on by touching it
            smp = _samples(T)
            S.append(smp); L.append(np.full(len(smp), ids[_part(p)]))
            TT.append(T); TL.append(np.full(len(T), ids[_part(p)]))
    if not S:
        return {}
    S, L, TT, TL = np.concatenate(S), np.concatenate(L), np.concatenate(TT), np.concatenate(TL)
    tree = cKDTree(S)
    added = {}
    for part, ps in by.items():
        if part in wheelish:
            continue   # wheels sit on their hubs (lug rings), measured by the wheel code
        own = L == ids[part]
        if not own.any() or own.all():
            continue
        mine = TT[TL == ids[part]]
        Sm = S[own]
        d, j = tree.query(Sm, k=min(48, len(S)))
        other = L[j] != ids[part]
        d = np.where(other, d, np.inf)
        best = d.min(1)
        if not np.isfinite(best).any():   # crowded by its own samples: measure against the rest alone
            rest = ~own
            d2, j2 = cKDTree(S[rest]).query(Sm)
            best, nearest = d2, np.flatnonzero(rest)[j2]
        else:
            nearest = j[np.arange(len(j)), np.argmin(d, 1)]
        i = int(np.argmin(best))
        if best[i] <= TOUCH or best[i] > reach:
            continue
        R = TT[TL != ids[part]]
        a = Sm[i]
        # exact nearest point on the other surfaces (triangles near the sampled one)
        near = R[(np.abs(R.mean(1) - S[nearest[i]]) < max(4.0, best[i] * 2)).all(1)]
        b, _ = check_car.nearest_on_tris(a, near if len(near) else R)
        gap = float(np.linalg.norm(b - a))
        if gap <= TOUCH:
            continue
        thick = float(np.clip(min(np.ptp(mine.reshape(-1, 3), axis=0)) * 0.35, 0.6, 2.0))
        u = (b - a) / max(gap, 1e-6)
        pts = [a - u * thick * 0.4, b + u * thick * 0.4]   # into both surfaces a little
        lo = np.minimum(*pts)
        hi = np.maximum(*pts)
        c = (lo + hi) / 2
        first = ps[0]
        name = f"{part} Mount"
        k = 2
        while any(q["name"] == name for q in m.pieces):
            name = f"{part} Mount {k}"
            k += 1
        piece = {"name": name, "shape": "Tube", "region": first.get("region", 1),
                 "pos": [round(float(v), 3) for v in c], "rot": [0, 0, 0],
                 "size": [round(max(0.25, float(hi[t] - lo[t] + thick)), 3) for t in range(3)],
                 "color": list(DARK), "paint": False, "finish": 0, "special": first.get("special", 0),
                 "path": [[round(float(q[t] - c[t]), 3) for t in range(3)] for q in pts], "thick": round(thick, 3),
                 "smooth": True, "part": part, "_dress": True}
        if first.get("node"):
            piece["node"] = first["node"]
        if first.get("interior"):
            piece["interior"] = True
        m.pieces.append(piece)
        added[part] = round(gap, 1)
    return added
