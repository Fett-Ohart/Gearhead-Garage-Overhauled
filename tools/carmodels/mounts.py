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
MAX_PIECES = 995   # the Model Creator holds 1000 pieces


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
    import re
    wheelish = {n for n, ps in by.items() if "steering" not in n.lower() and (any(p["shape"] == "Wheel" for p in ps)
                or (any(p["shape"] == "Spin" for p in ps) and re.search(r"\b(tires?|wheels?|rims?|tracks?)\b", n, re.I)))}
    S, L, TT, TL, TP = [], [], [], [], []
    for p in pieces:
        T = tris[id(p)]
        if len(T) and _part(p) not in wheelish:   # a wheel turns: nothing is held on by touching it
            smp = _samples(T)
            S.append(smp); L.append(np.full(len(smp), ids[_part(p)]))
            TT.append(T); TL.append(np.full(len(T), ids[_part(p)])); TP.append(np.full(len(T), pieces.index(p)))
    if not S:
        return {}
    S, L, TT, TL, TP = np.concatenate(S), np.concatenate(L), np.concatenate(TT), np.concatenate(TL), np.concatenate(TP)
    tree = cKDTree(S)
    rules = getattr(m, "rules", None) or {}
    added = {}
    for part, ps in by.items():
        if part in wheelish or (re.search(r"\b(wheels?|tires?|rims?|hubs?|hubcaps?|lugs?)\b", part, re.I)
                                and not re.search(r"steering", part, re.I)):
            continue   # held by a wheel (weights, covers, caps): the wheel turns, not measured here   # wheels sit on their hubs (lug rings), measured by the wheel code
        own = L == ids[part]
        if not own.any() or own.all():
            continue
        mx = int((rules.get(part) or {}).get("mutex", 0) or 0)
        swaps = [ids[n] for n in by if n != part and mx & int((rules.get(n) or {}).get("mutex", 0) or 0)]
        own_or_swap = own | np.isin(L, swaps)   # a swap partner is never on at the same time: it holds nothing up
        mine = TT[TL == ids[part]]
        Sm = S[own]
        d, j = tree.query(Sm, k=min(48, len(S)))
        other = ~own_or_swap[j]
        d = np.where(other, d, np.inf)
        best = d.min(1)
        if not np.isfinite(best).any():   # crowded by its own samples: measure against the rest alone
            rest = ~own_or_swap
            d2, j2 = cKDTree(S[rest]).query(Sm)
            best, nearest = d2, np.flatnonzero(rest)[j2]
        else:
            nearest = j[np.arange(len(j)), np.argmin(d, 1)]
        i = int(np.argmin(best))
        if best[i] <= TOUCH or best[i] > reach:
            continue
        keep = ~np.isin(TL, [ids[part]] + swaps)
        R, RP = TT[keep], TP[keep]
        a = Sm[i]
        # exact nearest point on the other surfaces (triangles near the sampled one)
        sel = (np.abs(R.mean(1) - S[nearest[i]]) < max(4.0, best[i] * 2)).all(1)
        if not sel.any():
            sel = np.ones(len(R), bool)
        b, _ = check_car.nearest_on_tris(a, R[sel])
        host = pieces[int(RP[sel][int(np.argmin(np.linalg.norm(R[sel].mean(1) - b, axis=1)))])]
        gap = float(np.linalg.norm(b - a))
        if gap <= TOUCH:
            continue
        thick = float(np.clip(min(np.ptp(mine.reshape(-1, 3), axis=0)) * 0.35, 0.6, 2.0))
        u = (b - a) / max(gap, 1e-6)
        into = np.array(host["pos"], float) - b   # end inside the host piece, toward its middle (its edges round off)
        n_in = float(np.linalg.norm(into))
        end = b + (into / n_in * min(3.0, n_in * 0.5) if n_in > 1e-3 else u * 1.5)
        pts = [a - u * 1.5, end]
        lo = np.minimum(*pts)
        hi = np.maximum(*pts)
        c = (lo + hi) / 2
        first = ps[0]
        # an L bracket of square bars along the axes (a body-tab Tube would be drawn as a shut line, not a bar)
        corner = [np.array(pts[0], float)]
        for ax in np.argsort(-np.abs(pts[1] - pts[0])):
            q = corner[-1].copy()
            q[ax] = pts[1][ax]
            corner.append(q)
        for q0, q1 in zip(corner, corner[1:]):
            if np.linalg.norm(q1 - q0) < max(1.0, thick):   # a short jog: the bars' own thickness covers it
                continue
            if len(m.pieces) >= MAX_PIECES:
                break
            c = (q0 + q1) / 2
            size = np.abs(q1 - q0) + thick
            name = f"{part} Mount"
            k = 2
            while any(q["name"] == name for q in m.pieces):
                name = f"{part} Mount {k}"
                k += 1
            piece = {"name": name, "shape": "Box", "region": first.get("region", 1),
                     "pos": [round(float(v), 3) for v in c], "rot": [0, 0, 0],
                     "size": [round(max(0.25, float(v)), 3) for v in size],
                     "color": list(DARK), "paint": False, "finish": 0, "special": first.get("special", 0),
                     "part": part, "_dress": True}
            if first.get("node"):
                piece["node"] = first["node"]
            if first.get("interior"):
                piece["interior"] = True
            m.pieces.append(piece)
        added[part] = round(gap, 1)
    return added
