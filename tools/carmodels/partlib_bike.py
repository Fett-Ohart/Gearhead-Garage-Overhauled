"""Parts library, batch 4: bike parts. Replaces the bikes' plain stand-ins (a box carburetor, a can for the coil,
straight sticks for fork legs and stands) with detailed parts in the Enhanced kit style, each fitted to the stand-in's
own spot, turn and size, so rules and jobs stay the same. Run by ship_bikes.py after bikestyle.style() and
bikeart.dress_bike(); the bike's rules get the parts' real bolt spots (bolt standard: small parts at least 2,
covers 4-8 round their rim).

Pieces that carry painted art (badges, dials) or the bike's paint stay as they are (keep), so paint and art still
work. Bike space as the cars: +x forward, y up, z left."""
import math

import numpy as np

from partlib import Mat, put_part, pictures, CHROME, STEEL, DARK, BLACK, RUBBER, REDCABLE, COPPER, WHITE  # noqa: F401
from kitlib import cyl, lathe, torus, tube, obox, sphere
from parts import rotation

METAL, CAST, VINYL, GAUGE, RUBBERF = 5, 6, 7, 8, 9


# ---------------------------------------------------------------- frames and materials

def frame_of(p):
    R = np.array(rotation(p["rot"]), float)
    return R, np.array(p["pos"], float), np.array(p["size"], float)


def unit(v):
    v = np.asarray(v, float)
    return v / max(np.linalg.norm(v), 1e-9)


def mat_of(p):
    """The stand-in's look: chrome-ish grays wear the chrome picture, the rest keep color and finish."""
    c = tuple(p["color"])
    if max(c) - min(c) < 0.05 and min(c) >= 0.64:
        return CHROME
    return Mat(c, "", 0.08, p.get("finish", 0) or 0)


def darker(mt, k=0.7):
    return Mat(tuple(v * k for v in mt.color), mt.picture, mt.uv, mt.finish, getattr(mt, "material", ""))


ALUC = Mat((0.66, 0.67, 0.69), "", 0.08, CAST)
ALUM = Mat((0.70, 0.71, 0.73), "", 0.08, METAL)
RUB = Mat((0.11, 0.11, 0.11), "", 0.08, RUBBERF)


def helix(a, b, R, wire, turns, segs_per=14):
    """A coil spring from a to b, coil radius R."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    ax = unit(b - a)
    h = np.array([0, 1, 0]) if abs(ax[1]) < 0.9 else np.array([1, 0, 0])
    u = unit(np.cross(ax, h))
    v = np.cross(ax, u)
    n = int(turns * segs_per)
    pts = [a + (b - a) * (k / n) + (u * math.cos(2 * math.pi * turns * k / n) + v * math.sin(2 * math.pi * turns * k / n)) * R for k in range(n + 1)]
    return tube(pts, wire, segs=6, per=1, smooth=False)


def axes_by_size(R, s):
    """The piece's local axes in bike space, longest first, with their full lengths."""
    order = np.argsort(-s)
    return [(R[:, i], s[i]) for i in order]


def best_axis(R, s, world, exclude=()):
    """The local axis (vector, length) closest to a world direction."""
    best = None
    for i in range(3):
        if i in exclude:
            continue
        d = abs(float(np.dot(R[:, i], world)))
        if best is None or d > best[0]:
            best = (d, i)
    i = best[1]
    v = R[:, i] * (1 if np.dot(R[:, i], world) >= 0 else -1)
    return v, s[i], i


def ring_pts(c, a, r, n, start=0.4):
    h = np.array([0, 1, 0]) if abs(a[1]) < 0.9 else np.array([1, 0, 0])
    u = unit(np.cross(a, h))
    v = np.cross(a, u)
    return [c + (u * math.cos(start + 2 * math.pi * k / n) + v * math.sin(start + 2 * math.pi * k / n)) * r for k in range(n)]


def heads(pts, axis, r=0.42, h=0.35, mt=None):
    return [(cyl(tuple(p), tuple(axis), r, h, segs=6), mt or STEEL) for p in pts]


def generic(p):
    """Any other stand-in as a smoother mesh of the same shape (so the part can be one library part)."""
    R, c, s = frame_of(p)
    mt = mat_of(p)
    sh = p["shape"]
    if sh == "Tube":
        pts = [tuple(c + np.array(q, float)) for q in p["path"]]
        return [(tube(pts, p.get("thick", 2) / 2, segs=12), mt)]
    if sh == "Round":
        r = min(s[0], s[2]) / 2
        return [(cyl(tuple(c - R[:, 1] * s[1] / 2), tuple(R[:, 1]), r, s[1], fillet=min(r, s[1]) * 0.15, segs=20), mt)]
    if sh == "Ball":
        T = sphere((0, 0, 0), 0.5, segs=20).reshape(-1, 3) * s
        return [((T @ R.T + c).reshape(-1, 3, 3), mt)]
    if sh == "Box":
        return [(obox(tuple(c), tuple(s), R, min(s) * 0.18), mt)]
    return None


# ---------------------------------------------------------------- builders (each: piece -> [(tris, Mat)], bolts)

def carburetor(p):
    R, c, s = frame_of(p)
    if p["shape"] == "Round":
        a, L, ia = R[:, 1], s[1], 1
    else:
        a, L, ia = best_axis(R, s, (0, 0, 1))
    u, Hu, iu = best_axis(R, s, (0, 1, 0), exclude=(ia,))
    w = np.cross(a, u)
    Hw = s[3 - ia - iu]
    r = 0.34 * min(Hu, Hw)
    body = ALUC
    P = [(cyl(tuple(c - a * L * 0.42), tuple(a), r, L * 0.70, fillet=r * 0.2, segs=18), body),
         (cyl(tuple(c + a * L * 0.26), tuple(a), r * 1.05, L * 0.20, segs=18, r2=r * 1.45), ALUM),            # bell mouth
         (cyl(tuple(c + a * L * 0.44), tuple(a), r * 0.75, 0.15, segs=16), BLACK),                           # throat
         (cyl(tuple(c - a * L * 0.48), tuple(a), r * 1.3, L * 0.08, segs=18), DARK),                         # flange
         (cyl(tuple(c), tuple(u), r * 0.85, Hu * 0.46, fillet=r * 0.25, segs=16), body),                     # slide top
         (cyl(tuple(c + u * Hu * 0.44), tuple(u), r * 0.35, Hu * 0.06, segs=10), STEEL)]                     # cable adjuster
    Rb = np.column_stack([a, u, w])
    P.append((obox(tuple(c - u * Hu * 0.27), (L * 0.46, Hu * 0.42, Hw * 0.8), Rb, min(L, Hu, Hw) * 0.12), body))   # float bowl
    for k in (-1, 1):
        P += heads([c - u * Hu * 0.27 + a * k * L * 0.18 + w * Hw * 0.4], w, 0.3, 0.25)
    P.append((cyl(tuple(c - u * Hu * 0.12 + w * Hw * 0.3), tuple(w), r * 0.18, Hw * 0.25, segs=8), BRASSM))   # fuel inlet
    bolts = [c - a * L * 0.46 + u * r * 1.1, c - a * L * 0.46 - u * r * 1.1]
    return P, bolts


BRASSM = Mat((0.78, 0.62, 0.28), "", 0.08, METAL)


def ignition_coil(p):
    R, c, s = frame_of(p)
    (a, L), (b, B), (_, C) = axes_by_size(R, s)
    r = min(B, C) * 0.42
    base = c - a * L * 0.5
    P = [(lathe(_ribs(r, L * 0.78, 6), tuple(base + a * L * 0.08), tuple(a), 18), Mat((0.12, 0.12, 0.13))),
         (cyl(tuple(base + a * L * 0.86), tuple(a), r * 0.55, L * 0.12, fillet=r * 0.1, segs=14), Mat((0.75, 0.12, 0.08))),  # HT tower
         (cyl(tuple(base), tuple(a), r * 0.8, L * 0.08, segs=16), DARK)]
    for k in (-1, 1):   # low-tension terminals
        P.append((cyl(tuple(base + a * L * 0.86 + b * r * 0.75 * k), tuple(a), r * 0.14, L * 0.08, segs=6), COPPER))
    strap = [base + a * L * 0.3, base + a * L * 0.62]
    for q in strap:
        P.append((torus(tuple(q), tuple(a), r * 1.02, r * 0.07, segs=18, rsegs=5), STEEL))
    bolts = [q - b * r * 1.05 for q in strap]
    return P, bolts


def _ribs(r, L, n, depth=0.12):
    prof = [(0, 0), (r * 0.95, 0)]
    for k in range(n):
        h0 = L * (0.06 + 0.88 * k / n)
        h1 = h0 + L * 0.88 / n * 0.55
        prof += [(r * (1 - depth), h0), (r, h0 + 0.02), (r, h1), (r * (1 - depth), h1 + 0.02)]
    prof += [(r * 0.95, L), (0, L)]
    return prof


def oil_filter(p):
    R, c, s = frame_of(p)
    a = R[:, 1]
    r, L = min(s[0], s[2]) / 2, s[1]
    out = a
    mt = mat_of(p)
    base = c - out * L / 2
    prof = [(0, 0), (r * 0.95, 0), (r * 0.95, L * 0.12), (r, L * 0.16)]
    for k in range(10):   # grip flutes near the end
        h = L * (0.60 + 0.035 * k)
        prof += [(r, h), (r * 0.93, h + L * 0.017)]
    prof += [(r, L * 0.95), (r * 0.8, L), (0, L)]
    P = [(lathe(prof, tuple(base), tuple(out), 20), mt),
         (cyl(tuple(base - out * 0.25), tuple(out), r * 1.05, 0.4, segs=20), DARK)]
    bolts = [base + q for q in ring_pts(np.zeros(3), out, r * 1.0, 2)]
    return P, bolts


def starter_motor(p):
    R, c, s = frame_of(p)
    a = R[:, 1]
    r, L = min(s[0], s[2]) / 2, s[1]
    base = c - a * L / 2
    P = [(cyl(tuple(base + a * L * 0.22), tuple(a), r * 0.95, L * 0.62, fillet=r * 0.15, segs=20), Mat((0.15, 0.15, 0.16))),
         (cyl(tuple(base + a * L * 0.84), tuple(a), r * 0.85, L * 0.16, fillet=r * 0.3, segs=18), ALUC),
         (cyl(tuple(base + a * L * 0.06), tuple(a), r * 1.0, L * 0.16, segs=20), ALUC),
         (cyl(tuple(base), tuple(a), r * 0.45, L * 0.06, segs=12), STEEL)]
    up = unit(np.cross(a, (0, 0, 1))) if abs(a[2]) < 0.9 else np.array([0, 1, 0.0])
    for k in (-1, 1):   # through-bolts
        side = unit(np.cross(a, up)) * k
        P.append((tube([tuple(base + a * L * 0.18 + side * r * 0.93), tuple(base + a * L * 0.98 + side * r * 0.8)], 0.22, segs=6), STEEL))
    t = base + a * L * 0.6 + up * r * 0.9
    P.append((cyl(tuple(t), tuple(up), r * 0.18, r * 0.3, segs=8), COPPER))
    P.append((tube([tuple(t + up * r * 0.3), tuple(t + up * r * 0.6 + a * L * 0.2)], r * 0.12, segs=8), REDCABLE))
    ear = base + a * L * 0.14
    bolts = [ear + up * r * 1.05, ear - up * r * 1.05]
    for q in bolts:
        P.append((obox(tuple(q), (L * 0.1, r * 0.5, r * 0.5), np.column_stack([a, up, np.cross(a, up)]), 0.15), ALUC))
    return P, bolts


def side_cover(p, n=None):
    """Primary / clutch / stator / cam covers: a domed cover with a bolt ring and an inspection cap."""
    R, c, s = frame_of(p)
    k = int(np.argmin(s))
    a = R[:, k] * (1 if np.dot(R[:, k], (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -1)   # outward
    t = s[k]
    i, j = [q for q in range(3) if q != k]
    if np.linalg.det(np.column_stack([R[:, i], a, R[:, j]])) < 0:   # keep the lathe's faces pointing out
        i, j = j, i
    ri, rj = s[i] / 2, s[j] / 2
    mt = mat_of(p)
    base = c - a * t / 2
    prof = [(0, 0), (1.0, 0), (1.0, 0.30), (0.96, 0.55), (0.82, 0.82), (0.55, 0.97), (0.0, 1.0)]
    T = lathe(prof, (0, 0, 0), (0, 1, 0), 32).reshape(-1, 3)
    # unit lathe (radius 1, height 1 along y) -> ellipse ri x rj, height t, outward a
    M = np.column_stack([R[:, i] * ri, a * t, R[:, j] * rj])
    P = [((T @ M.T + base).reshape(-1, 3, 3), mt),
         (lathe([(0, 0), (1.04, 0), (1.04, 0.12), (0, 0.12)], (0, 0, 0), (0, 1, 0), 32).reshape(-1, 3) @ M.T + base, DARK)]
    P[1] = (P[1][0].reshape(-1, 3, 3), DARK)
    n = n or (8 if max(ri, rj) > 9 else 6 if max(ri, rj) > 5 else 4)
    bolts = []
    for q in range(n):
        ang = 0.3 + 2 * math.pi * q / n
        e = R[:, i] * ri * 0.86 * math.cos(ang) + R[:, j] * rj * 0.86 * math.sin(ang)
        bp = base + e + a * t * 0.36
        bolts.append(bp)
    P += heads(bolts, a, min(ri, rj) * 0.07 + 0.2, 0.3)
    cap_r = min(ri, rj) * 0.28
    P.append((cyl(tuple(base + a * t * 0.92 + R[:, i] * ri * 0.25), tuple(a), cap_r, t * 0.18, fillet=cap_r * 0.2, segs=18), mt))
    return P, bolts


def oil_tank(p):
    R, c, s = frame_of(p)
    a = R[:, 1]
    r, L = min(s[0], s[2]) / 2, s[1]
    mt = mat_of(p)
    base = c - a * L / 2
    up = a if np.dot(a, (0, 1, 0)) >= 0 else -a
    if np.dot(a, up) < 0:
        base = c + a * L / 2
    P = [(cyl(tuple(base), tuple(up), r, L, fillet=r * 0.35, segs=24), mt)]
    for h in (0.25, 0.75):
        P.append((torus(tuple(base + up * L * h), tuple(up), r * 1.0, 0.35, segs=24, rsegs=5), CHROME))
    top = base + up * L
    side = unit(np.cross(up, (1, 0, 0))) if abs(up[0]) < 0.9 else np.array([0, 0, 1.0])
    cap = top - up * 0.2 + side * r * 0.35
    P.append((cyl(tuple(cap), tuple(up), r * 0.28, 1.0, fillet=0.2, segs=14), CHROME))
    P.append((tube([tuple(cap + up * 1.1 - side * r * 0.2), tuple(cap + up * 1.1 + side * r * 0.2)], 0.3, segs=6), CHROME))
    for hgt in (0.12, 0.2):
        q = base + up * L * hgt
        P.append((tube([tuple(q - side * r * 0.9), tuple(q - side * r * 1.4)], 0.55, segs=8), RUB))   # oil lines
    bolts = [base + up * L * 0.25 + side * r * 1.0, base + up * L * 0.75 + side * r * 1.0]
    return P, bolts


def muffler_can(p):
    R, c, s = frame_of(p)
    if p["shape"] == "Round":
        a, L = R[:, 1], s[1]
        r = min(s[0], s[2]) / 2
    else:
        (a, L), (_, B), (_, C) = axes_by_size(R, s)
        r = min(B, C) / 2
    if np.dot(a, (1, 0, 0)) > 0:   # outlet at the back
        a = -a
    mt = mat_of(p)
    base = c - a * L / 2
    prof = [(0, 0), (r * 0.45, 0), (r * 0.98, L * 0.16), (r, L * 0.2), (r, L * 0.9), (r * 0.94, L * 0.97), (r * 0.9, L), (0, L)]
    P = [(lathe(prof, tuple(base), tuple(a), 24), mt),
         (torus(tuple(base + a * L * 0.22), tuple(a), r * 1.0, max(r * 0.05, 0.25), segs=24, rsegs=5), STEEL),
         (cyl(tuple(base + a * L * 0.995), tuple(a), r * 0.82, 0.25, segs=22), DARK),
         (cyl(tuple(base + a * L * 0.95), tuple(a), r * 0.36, L * 0.07, segs=16), CHROME),
         (cyl(tuple(base + a * L * 1.015), tuple(a), r * 0.27, 0.1, segs=14), BLACK)]
    hang = base + a * L * 0.55 + np.array([0, r * 0.95, 0])
    P.append((obox(tuple(hang), (L * 0.12, r * 0.5, 0.6), np.eye(3), 0.2), STEEL))
    bolts = [base + a * L * 0.22 + np.array([0, r * 1.05, 0]), hang + np.array([0, r * 0.25, 0])]
    return P, bolts


def fork_leg(p):
    """Fork slider (lower leg, axle lug at the bottom, dust seal on top) or fork tube (chrome stanchion, cap nut)."""
    _, c, _ = frame_of(p)
    pts = [c + np.array(q, float) for q in p["path"]]
    lo, hi = (pts[0], pts[-1]) if pts[0][1] < pts[-1][1] else (pts[-1], pts[0])
    r = p.get("thick", 3) / 2
    ax = unit(hi - lo)
    L = float(np.linalg.norm(hi - lo))
    mt = mat_of(p)
    if "Slider" in p["name"]:
        P = [(cyl(tuple(lo), tuple(ax), r, L * 0.95, fillet=r * 0.3, segs=20), mt),
             (cyl(tuple(hi - ax * L * 0.07), tuple(ax), r * 1.02, L * 0.07, fillet=r * 0.15, segs=20), RUB),   # dust seal
             (obox(tuple(lo + ax * r * 0.6), (r * 2.4, r * 1.6, r * 2.1), np.column_stack([unit(np.cross(ax, (0, 0, 1))), ax, (0, 0, 1)]), r * 0.3), mt)]
        bolts = [lo + ax * r * 0.4 + np.array([0, 0, r * 1.1 * (1 if c[2] > 0 else -1)]), lo + ax * r * 1.2 + np.array([0, 0, r * 1.1 * (1 if c[2] > 0 else -1)])]
        P += heads(bolts, (0, 0, 1 if c[2] > 0 else -1), r * 0.22, 0.3)
        return P, bolts
    P = [(cyl(tuple(lo), tuple(ax), r * 0.92, L, segs=20), CHROME),
         (cyl(tuple(hi), tuple(ax), r * 0.75, r * 0.5, segs=6), STEEL)]   # cap nut
    bolts = [hi + ax * r * 0.5, hi - ax * r * 1.0 + np.array([0, 0, r])]
    return P, bolts


def shock_part(p):
    _, c, _ = frame_of(p)
    pts = [c + np.array(q, float) for q in p["path"]]
    a, b = pts[0], pts[-1]
    ax = unit(b - a)
    L = float(np.linalg.norm(b - a))
    r = p.get("thick", 3) / 2
    mt = mat_of(p)
    if "Spring" in p["name"]:
        return [(helix(a, b, r * 0.82, max(r * 0.16, 0.3), max(5, int(L / (r * 0.9)))), mt)], []
    P = [(cyl(tuple(a + ax * L * 0.06), tuple(ax), r * 0.95, L * 0.48, fillet=r * 0.2, segs=16), mt),
         (cyl(tuple(a + ax * L * 0.50), tuple(ax), r * 0.35, L * 0.36, segs=10), CHROME),
         (cyl(tuple(b - ax * L * 0.16), tuple(ax), r * 0.9, L * 0.12, fillet=r * 0.2, segs=16), mt)]
    side = (0, 0, 1)
    for e in (a, b):
        P.append((torus(tuple(e), side, r * 0.62, r * 0.28, segs=14, rsegs=6), STEEL))
        P.append((cyl(tuple(e - np.array(side) * r * 0.5), side, r * 0.3, r, segs=8), RUB))
    out = np.array([0, 0, 1.0 if c[2] >= 0 else -1.0])
    bolts = [a + out * r * 0.6, b + out * r * 0.6]
    return P, bolts


def kickstand_leg(p):
    _, c, _ = frame_of(p)
    pts = [c + np.array(q, float) for q in p["path"]]
    top, foot = (pts[0], pts[-1]) if pts[0][1] > pts[-1][1] else (pts[-1], pts[0])
    r = p.get("thick", 2) / 2
    ax = unit(foot - top)
    P = [(tube([tuple(top), tuple(foot)], lambda t: r * (1.15 - 0.35 * t), segs=10), Mat((0.17, 0.17, 0.18))),
         (cyl(tuple(top - np.array([0, 0, r * 1.2])), (0, 0, 1), r * 1.3, r * 2.4, fillet=r * 0.3, segs=14), DARK),   # pivot boss
         (obox(tuple(foot + np.array([0, -r * 0.3, 0])), (r * 3.4, r * 0.7, r * 2.4), np.eye(3), r * 0.25), DARK)]  # foot pad
    sp0 = top + ax * r * 2.0 + np.array([r * 1.5, 0, 0])
    P.append((helix(sp0, sp0 + np.array([r * 5, r * 0.6, -r * 0.4]), r * 0.35, r * 0.1, 7), STEEL))
    bolts = [top + np.array([0, 0, r * 1.25]), sp0 + np.array([0, 0, r * 0.4])]
    P += heads([bolts[0]], (0, 0, 1), r * 0.55, 0.3)
    return P, bolts


def footpeg(p):
    _, c, _ = frame_of(p)
    pts = [c + np.array(q, float) for q in p["path"]]
    inner, outer = (pts[0], pts[-1]) if abs(pts[0][2]) < abs(pts[-1][2]) else (pts[-1], pts[0])
    r = p.get("thick", 2) / 2
    ax = unit(outer - inner)
    L = float(np.linalg.norm(outer - inner))
    P = [(cyl(tuple(inner), tuple(ax), r * 0.5, L, segs=10), STEEL),
         (lathe(_ribs(r * 1.05, L * 0.62, 6, 0.18), tuple(inner + ax * L * 0.36), tuple(ax), 14), RUB),
         (obox(tuple(inner + ax * r * 0.6), (r * 2.2, r * 2.6, r * 1.4), np.eye(3), r * 0.3), ALUC)]
    bolts = [inner + np.array([0, r * 0.6, 0]) + ax * r * 0.6, inner - np.array([0, r * 0.6, 0]) + ax * r * 0.6]
    P += heads([inner + ax * r * 1.3], ax, r * 0.35, 0.25)
    return P, bolts


def plate(p):
    R, c, s = frame_of(p)
    k = int(np.argmin(s))
    a = R[:, k] * (1 if np.dot(R[:, k], (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -1)
    mt = mat_of(p)
    P = [(obox(tuple(c), tuple(s), R, min(s) * 0.4), mt)]
    i, j = [q for q in range(3) if q != k]
    bolts = [c + a * s[k] / 2 + R[:, i] * s[i] * 0.3 * t + R[:, j] * s[j] * 0.3 * t for t in (-1, 1)]
    P += heads(bolts, a, min(s[i], s[j]) * 0.08 + 0.2, 0.25)
    return P, bolts


def master_cyl(p):
    R, c, s = frame_of(p)
    P = [(obox(tuple(c), tuple(s * np.array([1, 0.8, 1])), R, min(s) * 0.25), Mat((0.15, 0.15, 0.16)))]
    top = c + R[:, 1] * s[1] * 0.42
    P.append((obox(tuple(top), (s[0] * 0.9, 0.35, s[2] * 0.9), R, 0.15), ALUM))   # lid
    for t in (-1, 1):
        P += heads([top + R[:, 0] * s[0] * 0.3 * t + R[:, 2] * s[2] * 0.3 * t], R[:, 1], 0.25, 0.2)
    P.append((cyl(tuple(c - R[:, 1] * s[1] * 0.3 - R[:, 2] * s[2] * 0.3), tuple(R[:, 2]), min(s[1] * 0.3, 1.2), s[2] * 0.6, segs=14), ALUC))   # bar clamp
    bolts = [c - R[:, 1] * s[1] * 0.4 - R[:, 0] * s[1] * 0.45, c - R[:, 1] * s[1] * 0.4 + R[:, 0] * s[1] * 0.45]
    return P, bolts


def lever(p):
    _, c, _ = frame_of(p)
    pts = [c + np.array(q, float) for q in p["path"]]
    r = min(p.get("thick", 1) / 2, 0.4)   # the style pass thickens tubes; a lever stays slim
    P = [(tube([tuple(q) for q in pts], lambda t: r * (1.2 - 0.4 * t), segs=8), ALUM),
         (sphere(tuple(pts[-1]), r * 0.95, segs=10), ALUM)]
    return P, []


def caliper(p):
    R, c, s = frame_of(p)
    k = int(np.argmin(s))
    out = R[:, k] * (1 if np.dot(R[:, k], (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -1)
    i, j = [q for q in range(3) if q != k]
    mt = Mat((0.68, 0.10, 0.08), "", 0.08, METAL)
    P = [(obox(tuple(c), tuple(s), R, min(s) * 0.3), DARK),
         (obox(tuple(c + out * s[k] * 0.25), tuple(s * 0.9), R, min(s) * 0.3), mt)]
    for t in (-1, 1):   # piston bulges
        P.append((cyl(tuple(c + out * s[k] * 0.45 + R[:, i] * s[i] * 0.22 * t), tuple(out), min(s[i], s[j]) * 0.22, s[k] * 0.2, fillet=0.2, segs=16), mt))
    P.append((cyl(tuple(c + R[:, j] * s[j] * 0.5), tuple(R[:, j]), 0.25, 0.8, segs=6), BRASSM))   # bleed nipple
    bolts = [c + R[:, i] * s[i] * 0.42 * t - out * s[k] * 0.1 + R[:, j] * s[j] * 0.3 for t in (-1, 1)]
    P += heads([b + out * s[k] * 0.4 for b in bolts], out, 0.4, 0.3)
    return P, bolts


def drum(p):
    R, c, s = frame_of(p)
    a = R[:, 1]
    r, L = min(s[0], s[2]) / 2, s[1]
    out = a if np.dot(a, (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -a
    base = c - out * L / 2
    prof = [(0, 0), (r, 0)]
    for k in range(5):   # cooling fins round the shoe ring
        h = L * (0.1 + 0.15 * k)
        prof += [(r, h), (r * 0.9, h + L * 0.05), (r * 0.9, h + L * 0.08), (r, h + L * 0.1)]
    prof += [(r * 0.95, L * 0.88), (r * 0.6, L), (0, L)]
    P = [(lathe(prof, tuple(base), tuple(out), 28), ALUC),
         (cyl(tuple(base + out * L), tuple(out), r * 0.22, L * 0.2, segs=12), STEEL)]
    bolts = [base + out * L + q for q in ring_pts(np.zeros(3), out, r * 0.4, 3)]
    P += heads(bolts, out, 0.35, 0.3)
    return P, bolts


def oil_pan(p):
    R, c, s = frame_of(p)
    mt = mat_of(p)
    dn = -R[:, 1]
    P = [(obox(tuple(c), tuple(s), R, min(s) * 0.25), mt)]
    for t in np.linspace(-0.35, 0.35, 5):   # cooling fins underneath
        P.append((obox(tuple(c + dn * s[1] * 0.5 + R[:, 0] * s[0] * t), (0.5, s[1] * 0.35, s[2] * 0.8), R, 0.15), mt))
    P.append((cyl(tuple(c + dn * s[1] * 0.5 + R[:, 2] * s[2] * 0.3), tuple(dn), 0.7, 0.8, segs=6), STEEL))   # drain plug
    P.append((obox(tuple(c - dn * s[1] * 0.38), (s[0] * 1.08, s[1] * 0.22, s[2] * 1.08), R, min(s) * 0.08), mt))   # flange
    bolts = [c + R[:, 0] * s[0] * 0.5 * x + R[:, 2] * s[2] * 0.5 * z - dn * s[1] * 0.27 for x, z in ((-1, -1), (1, -1), (1, 1), (-1, 1), (0, -1), (0, 1))]
    P += heads(bolts, dn, 0.4, 0.3)
    return P, bolts


# ---------------------------------------------------------------- per part

COVERS = {"Primary Cover", "Chrome Primary Cover", "Clutch Cover", "Stator Cover", "Cam Cover"}
MUFFLERS = {"Mufflers", "Muffler", "Slip-on Exhaust", "Megaphone Mufflers", "Fishtail Mufflers"}


def build_piece(part, p):
    """-> (subs, bolts) for one stand-in piece, or None to keep it as it is."""
    n, sh = p["name"], p["shape"]
    if p.get("picture") or p.get("paint") or sh in ("Wheel", "Shell", "Outline", "Original"):
        return None
    if part == "Carburetor" and sh in ("Round", "Box"):
        return carburetor(p)
    if part == "Ignition Coil" and sh in ("Round", "Box"):
        return ignition_coil(p)
    if part == "Oil Filter" and sh == "Round":
        return oil_filter(p)
    if part == "Starter Motor" and sh == "Round":
        return starter_motor(p)
    if part in COVERS and sh in ("Round", "Ball"):
        return side_cover(p)
    if part == "Oil Tank" and sh == "Round":
        return oil_tank(p)
    if part in MUFFLERS and sh in ("Round", "Box") and "Crossover" not in n and "Tip" not in n:
        return muffler_can(p)
    if part == "Fork Legs" and sh == "Tube" and ("Fork Slider" in n or "Fork Tube" in n) and len(p["path"]) == 2:
        return fork_leg(p)
    if part in ("Rear Shocks", "Lowered Shocks") and sh == "Tube" and ("Shock Body" in n or "Shock Spring" in n):
        return shock_part(p)
    if part == "Kickstand" and sh == "Tube":
        return kickstand_leg(p)
    if part == "Footpegs" and sh == "Tube" and len(p["path"]) == 2:
        return footpeg(p)
    if part == "Footpegs" and sh == "Box":
        return plate(p)
    if part == "Master Cylinder":
        return master_cyl(p) if sh == "Box" else lever(p) if sh == "Tube" else None
    if part in ("Front Brake", "Rear Brake"):
        if sh == "Box" and "Caliper" in n:
            return caliper(p)
        if sh == "Round" and "Drum" in n:
            return drum(p)
    if part == "Oil Pan" and sh == "Box":
        return oil_pan(p)
    g = generic(p)
    return (g, []) if g else None


PARTS = {"Carburetor", "Ignition Coil", "Oil Filter", "Starter Motor", "Oil Tank", "Fork Legs", "Rear Shocks", "Lowered Shocks",
         "Kickstand", "Footpegs", "Master Cylinder", "Front Brake", "Rear Brake", "Oil Pan"} | COVERS | MUFFLERS


def detail_bike(m):
    """Upgrades the bike's plain parts in place; returns the parts done. Their bolts go into m.rules."""
    groups = {}
    for p in m.pieces:
        part = p.get("part") or p["name"]
        if part in PARTS:
            groups.setdefault(part, []).append(p)
    done = []
    rules = getattr(m, "rules", None) or {}
    for part, pcs in groups.items():
        subs, bolts, keep, built = [], [], [], 0
        for p in pcs:
            r = build_piece(part, p)
            if r is None:
                keep.append(p["name"])
                continue
            P, b = r
            subs += [x for x in P if x is not None]
            bolts += [tuple(float(v) for v in q) for q in b]
            built += 1
        if not built:
            continue
        region = pcs[0].get("region", 1)
        special = max(int(p.get("special", 0) or 0) for p in pcs)
        put_part(m, part, region, special, subs, keep_names=tuple(keep))
        if part in rules and len(bolts) >= 2:
            rules[part]["bolts"] = [[round(v, 2) for v in q] for q in bolts]
        done.append(part)
    return done
