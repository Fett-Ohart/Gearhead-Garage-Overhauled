"""Parts library, batch 5: semis, campers and RVs. Run by rigkit.rules_with (every rig, camper and RV goes through it)
before the rules, so the parts' own bolt spots (m.lib_bolts) are used.

- RVs are built on the car drivetrain (parts.Model.drivetrain): their engine, running gear and seats go through the
  car library (partlib.detail_engine / detail_running / detail_interior).
- Semis and campers have their own stand-ins (rigs_semis.py, camperkit.py): each piece is matched by its name to a
  builder below, fitted to the piece's own spot, turn and size, so the part, its tab and the job stay the same.

Pieces carrying paint or painted art stay as they are."""
import math

import numpy as np

import partlib
from partlib import Mat, put_part, STYLE, metal, CHROME, STEEL, DARK, BLACK, RUBBER, REDCABLE, COPPER, ALU, IRON  # noqa: F401
from partlib_bike import (frame_of, unit, mat_of, heads, generic, helix, ring_pts, axes_by_size, starter_motor, oil_filter,
                          drum, muffler_can, oil_pan, side_cover, ALUC, ALUM, RUB, CAST, METAL)
from kitlib import cyl, lathe, torus, tube, obox, sphere

PAINTED_BLACK = Mat((0.12, 0.12, 0.13))
YELLOWBRASS = Mat((0.80, 0.64, 0.26), "", 0.08, METAL)


def round_axis(p):
    """Round piece: (center, axis, radius, length)."""
    R, c, s = frame_of(p)
    return c, R[:, 1], min(s[0], s[2]) / 2, s[1]


def ends(c, a, L):
    return c - a * L / 2, c + a * L / 2


# ---------------------------------------------------------------- engine (semi diesels)

def alternator_r(p):
    c, a, r, L = round_axis(p)
    b0, _ = ends(c, a, L)
    P = [(partlib.ribbed_cyl(tuple(b0), tuple(a), r * 0.92, L * 0.70, 5), ALUC),
         (cyl(tuple(b0 + a * L * 0.70), tuple(a), r * 0.45, L * 0.12, segs=16), DARK),
         (cyl(tuple(b0 + a * L * 0.82), tuple(a), r * 0.6, L * 0.16, segs=20), STEEL)]
    up = unit(np.cross(a, (0, 0, 1))) if abs(a[2]) < 0.9 else np.array([0, 1.0, 0])
    bolts = [b0 + a * L * 0.2 + up * r * 1.08, b0 + a * L * 0.2 - up * r * 1.08]
    for q in bolts:
        P.append((obox(tuple(q), (L * 0.14, r * 0.4, r * 0.35), np.column_stack([a, up, np.cross(a, up)]), 0.2), ALUC))
    P.append((cyl(tuple(b0 + up * r * 0.3), tuple(-a), r * 0.12, L * 0.08, segs=8), COPPER))
    return P, bolts


def pump_r(p):
    c, a, r, L = round_axis(p)
    b0, _ = ends(c, a, L)
    P = [(cyl(tuple(b0), tuple(a), r * 0.95, L * 0.25, fillet=r * 0.2, segs=22), IRON),
         (lathe([(r * 0.7, 0), (r * 0.6, L * 0.35), (r * 0.3, L * 0.55), (0, L * 0.55)], tuple(b0 + a * L * 0.25), tuple(a), 20), IRON),
         (lathe([(r * 0.3, 0), (r * 0.62, 0), (r * 0.62, L * 0.06), (r * 0.5, L * 0.1), (r * 0.62, L * 0.14), (r * 0.62, L * 0.2), (r * 0.3, L * 0.2)],
                tuple(b0 + a * L * 0.8), tuple(a), 22), STEEL)]
    bolts = [b0 + a * L * 0.26 + q for q in ring_pts(np.zeros(3), a, r * 0.78, 4)]
    P += heads(bolts, a, max(0.4, r * 0.09), 0.3)
    return P, bolts


def compressor_r(p):
    """Air compressor: crank body with a finned cylinder and head on top, outlet line."""
    c, a, r, L = round_axis(p)
    b0, _ = ends(c, a, L)
    up = np.array([0, 1.0, 0]) if abs(a[1]) < 0.9 else np.array([1.0, 0, 0])
    P = [(cyl(tuple(b0), tuple(a), r * 0.9, L, fillet=r * 0.15, segs=20), ALUC)]
    top = c + up * r * 0.6
    P.append((partlib.ribbed_cyl(tuple(top), tuple(up), r * 0.55, r * 0.9, 4, depth=r * 0.12), ALUC))
    P.append((obox(tuple(top + up * r * 0.98), (r * 1.2, r * 0.3, r * 1.2), np.column_stack([a, up, np.cross(a, up)]), 0.2), DARK))
    P.append((tube([tuple(top + up * r * 1.0 + a * r * 0.5), tuple(top + up * r * 1.4 + a * r * 1.2)], r * 0.12, segs=8), STEEL))
    bolts = [b0 + a * L * 0.05 + q for q in ring_pts(np.zeros(3), a, r * 0.8, 3)]
    P += heads(bolts, -a, 0.4, 0.3)
    return P, bolts


def can_r(p, dome=True, color=None):
    """Spin-on filter / air dryer can: a ribbed can on a base plate (base at the top for hanging cans)."""
    c, a, r, L = round_axis(p)
    up = a if np.dot(a, (0, 1, 0)) >= 0 else -a
    base = c + up * L / 2   # hanging from its head
    mt = Mat(color) if color else mat_of(p)
    prof = [(0, 0), (r * 0.95, 0), (r, L * 0.08)]
    for k in range(6):
        h = L * (0.62 + 0.05 * k)
        prof += [(r, h), (r * 0.93, h + L * 0.025)]
    prof += [(r, L * 0.95), (r * (0.75 if dome else 0.95), L), (0, L)]
    P = [(lathe(prof, tuple(base), tuple(-up), 20), mt),
         (cyl(tuple(base), tuple(up), r * 1.1, L * 0.12, segs=20), ALUC)]
    bolts = [base + up * L * 0.12 + q for q in ring_pts(np.zeros(3), up, r * 0.85, 2)]
    P += heads(bolts, up, 0.4, 0.3)
    return P, bolts


def turbo_ball(p):
    """Turbocharger: exhaust snail (iron), compressor housing (aluminum), center section, outlet."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (_, C) = axes_by_size(R, s)
    shaft = R[:, int(np.argmin(s))]
    rr = min(A, B) / 2
    P = [(torus(tuple(c - shaft * C * 0.2), tuple(shaft), rr * 0.55, rr * 0.38, segs=24, rsegs=10), IRON),
         (cyl(tuple(c - shaft * C * 0.45), tuple(shaft), rr * 0.5, C * 0.3, segs=20), IRON),
         (torus(tuple(c + shaft * C * 0.25), tuple(shaft), rr * 0.5, rr * 0.34, segs=24, rsegs=10), ALUC),
         (cyl(tuple(c + shaft * C * 0.25), tuple(shaft), rr * 0.42, C * 0.3, fillet=0.3, segs=20), ALUC),
         (cyl(tuple(c), tuple(shaft), rr * 0.3, C * 0.15, segs=14), STEEL)]
    P.append((torus(tuple(c - shaft * C * 0.2), tuple(shaft), rr * 0.95, rr * 0.06, segs=24, rsegs=5), STEEL))
    bolts = [c - shaft * C * 0.45 + b * rr * 0.5, c - shaft * C * 0.45 - b * rr * 0.5]
    return P, bolts


def iron_box(p, mat=None, ribs=0):
    """A casting (head, engine brake housing, transmission case): rounded box with ribs and a bolt flange."""
    R, c, s = frame_of(p)
    mt = mat or mat_of(p)
    P = [(obox(tuple(c), tuple(s * 0.96), R, min(s) * 0.15), mt)]
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    Rb = np.column_stack([a, b, np.cross(a, b)])
    for t in np.linspace(-0.35, 0.35, ribs):
        P.append((obox(tuple(c + a * A * t), (A * 0.04, B * 1.0, W * 1.0), Rb, min(s) * 0.05), mt))
    bolts = [c + a * A * 0.46 * x + b * B * 0.46 * y + np.cross(a, b) * W * 0.5 for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    P += heads(bolts, np.cross(a, b), max(0.4, min(s) * 0.05), 0.3)
    return P, bolts


def bell_r(p):
    c, a, r, L = round_axis(p)
    b0, _ = ends(c, a, L)
    P = [(cyl(tuple(b0), tuple(a), r * 0.62, L, segs=24, r2=r), ALUC),
         (cyl(tuple(b0 + a * L * 0.94), tuple(a), r * 1.04, L * 0.08, segs=24), ALUC)]
    bolts = [b0 + a * L * 1.02 + q for q in ring_pts(np.zeros(3), a, r * 0.92, 6)]
    P += heads(bolts, a, 0.45, 0.3)
    return P, bolts


# ---------------------------------------------------------------- running gear

def chamber_r(p):
    """Air brake chamber: two pressed domes clamped by a band, pushrod out the front."""
    c, a, r, L = round_axis(p)
    b0, b1 = ends(c, a, L)
    P = [(lathe([(0, 0), (r * 0.7, 0), (r, L * 0.3), (r, L * 0.5), (0, L * 0.5)], tuple(b0), tuple(a), 22), PAINTED_BLACK),
         (lathe([(0, 0), (r, 0), (r, L * 0.2), (r * 0.7, L * 0.5), (0, L * 0.5)], tuple(c), tuple(a), 22), PAINTED_BLACK),
         (torus(tuple(c), tuple(a), r * 1.0, max(r * 0.07, 0.3), segs=22, rsegs=5), STEEL),
         (cyl(tuple(b1), tuple(a), r * 0.12, L * 0.4, segs=8), STEEL)]
    up = unit(np.cross(a, (1, 0, 0))) if abs(a[0]) < 0.9 else np.array([0, 1.0, 0])
    P.append((tube([tuple(b0 + a * L * 0.2 + up * r * 0.8), tuple(b0 + a * L * 0.2 + up * r * 1.6)], r * 0.12, segs=8), RUB))
    bolts = [c + up * r * 1.05, c - up * r * 1.05]
    return P, bolts


def tank_r(p, mt=None, bands=2):
    """Air tank / fuel tank: domed ends, straps, drain valve."""
    c, a, r, L = round_axis(p)
    b0, _ = ends(c, a, L)
    mt = mt or mat_of(p)
    P = [(cyl(tuple(b0), tuple(a), r, L, fillet=r * 0.45, segs=28), mt)]
    for k in range(bands):
        P.append((torus(tuple(b0 + a * L * (0.25 + 0.5 * k / max(1, bands - 1))), tuple(a), r * 1.0, max(r * 0.04, 0.3), segs=28, rsegs=5), STEEL))
    dn = np.array([0, -1.0, 0])
    P.append((cyl(tuple(c + dn * r * 0.95), tuple(dn), r * 0.08, r * 0.2, segs=6), YELLOWBRASS))
    bolts = [b0 + a * L * 0.25 + dn * r * 1.0, b0 + a * L * 0.75 + dn * r * 1.0]
    return P, bolts


def propane_r(p):
    c, a, r, L = round_axis(p)
    up = a if np.dot(a, (0, 1, 0)) >= 0 else -a
    if abs(up[1]) < 0.7:   # lying down: a horizontal tank
        return tank_r(p, Mat((0.88, 0.88, 0.86)), bands=2)
    b0 = c - up * L / 2
    white = Mat((0.88, 0.88, 0.86))
    P = [(cyl(tuple(b0 + up * L * 0.05), tuple(up), r, L * 0.8, fillet=r * 0.5, segs=24), white),
         (cyl(tuple(b0), tuple(up), r * 0.85, L * 0.08, segs=20), white),
         (cyl(tuple(b0 + up * L * 0.8), tuple(up), r * 0.55, L * 0.18, segs=20, r2=r * 0.6), white),   # collar
         (cyl(tuple(b0 + up * L * 0.86), tuple(up), r * 0.15, L * 0.1, segs=10), YELLOWBRASS)]
    bolts = [b0 + up * L * 0.05 + q for q in ring_pts(np.zeros(3), up, r * 0.9, 2)]
    return P, bolts


def shock_r(p):
    c, a, r, L = round_axis(p)
    b0, b1 = ends(c, a, L)
    P = [(cyl(tuple(b0 + a * L * 0.08), tuple(a), r, L * 0.5, fillet=r * 0.2, segs=14), PAINTED_BLACK),
         (cyl(tuple(b0 + a * L * 0.58), tuple(a), r * 0.35, L * 0.3, segs=10), CHROME),
         (cyl(tuple(b1 - a * L * 0.14), tuple(a), r * 0.85, L * 0.08, segs=14), PAINTED_BLACK)]
    side = np.array([0, 0, 1.0])
    for e in (b0 + a * L * 0.04, b1 - a * L * 0.04):
        P.append((torus(tuple(e), tuple(side), r * 0.6, r * 0.25, segs=14, rsegs=6), STEEL))
    bolts = [b0 + a * L * 0.04 + side * r * 0.5, b1 - a * L * 0.04 + side * r * 0.5]
    return P, bolts


def shaft_r(p):
    c, a, r, L = round_axis(p)
    b0, b1 = ends(c, a, L)
    P = [(cyl(tuple(b0 + a * r * 2), tuple(a), r, L - r * 4, segs=18), PAINTED_BLACK)]
    for e, d in ((b0, a), (b1, -a)):   # U-joints and yokes
        P.append((cyl(tuple(e + d * r * 1.2), tuple(d), r * 1.2, r * 0.9, segs=16), STEEL))
        side = unit(np.cross(a, (0, 1, 0))) if abs(a[1]) < 0.9 else np.array([1.0, 0, 0])
        P.append((cyl(tuple(e + d * r * 0.6 - side * r * 1.1), tuple(side), r * 0.35, r * 2.2, segs=10), STEEL))
    bolts = [b0 + a * r * 0.6, b1 - a * r * 0.6]
    return P, bolts


def axle_r(p):
    """Axle housing tube: tapered tubes, spring seats, brake flanges at the ends."""
    c, a, r, L = round_axis(p)
    b0, b1 = ends(c, a, L)
    mt = PAINTED_BLACK
    P = [(cyl(tuple(b0), tuple(a), r * 0.75, L / 2, segs=20, r2=r), mt),
         (cyl(tuple(c), tuple(a), r, L / 2, segs=20, r2=r * 0.75), mt)]
    for e, d in ((b0, a), (b1, -a)):
        P.append((cyl(tuple(e + d * L * 0.04), tuple(d), r * 1.5, L * 0.025, segs=20), DARK))   # brake flange
        P.append((obox(tuple(e + d * L * 0.2 + np.array([0, r * 0.9, 0])), (r * 2.4, r * 0.4, r * 2.0), np.eye(3), 0.2), DARK))  # spring seat
    bolts = [b0 + a * L * 0.2 + np.array([0, r * 1.15, r * 0.8]), b1 - a * L * 0.2 + np.array([0, r * 1.15, r * 0.8])]
    return P, bolts


def diff_ball(p):
    """Differential housing: a pumpkin with a bolted rear cover and a pinion snout forward."""
    R, c, s = frame_of(p)
    T = sphere((0, 0, 0), 0.5, segs=24).reshape(-1, 3) * s
    P = [((T @ R.T + c).reshape(-1, 3, 3), PAINTED_BLACK)]
    back = c - np.array([s[0] * 0.38, 0, 0])
    rr = min(s[1], s[2]) * 0.36
    P.append((cyl(tuple(back), (-1, 0, 0), rr, s[0] * 0.1, fillet=rr * 0.2, segs=24), DARK))
    bolts = [back + np.array([-s[0] * 0.1, 0, 0]) + q for q in ring_pts(np.zeros(3), np.array([-1.0, 0, 0]), rr * 0.85, 8)]
    P += heads(bolts, (-1, 0, 0), 0.4, 0.25)
    P.append((cyl(tuple(c + np.array([s[0] * 0.3, 0, 0])), (1, 0, 0), rr * 0.45, s[0] * 0.35, segs=16), PAINTED_BLACK))
    return P, bolts


def leaf_spring(p):
    """Leaf spring pack: stacked leaves, an eye at each end, U-bolts in the middle."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    up = np.array([0, 1.0, 0])
    if abs(np.dot(b, up)) < abs(np.dot(w, up)):
        b, B, w, W = w, W, b, B
    b = b * (1 if np.dot(b, up) >= 0 else -1)
    side = np.cross(a, b)
    Rb = np.column_stack([a, b, side])
    n = max(3, min(7, int(B / 0.6)))
    th = B / (n + 1)
    P = []
    for k in range(n):
        length = A * (1.0 - 0.13 * k)
        P.append((obox(tuple(c + b * (B / 2 - th * (k + 0.5) - th * 0.3)), (length, th * 0.85, W * 0.9), Rb, th * 0.3), DARK))
    for e in (c + a * A * 0.48, c - a * A * 0.48):
        P.append((cyl(tuple(e + b * B * 0.3 - side * W * 0.5), tuple(side), th * 0.9, W, segs=12), DARK))
    for t in (-1, 1):   # U-bolts
        q = c + side * W * 0.6 * t
        P.append((tube([tuple(q + b * B * 0.6 - a * W * 0.3), tuple(q - b * B * 0.6 - a * W * 0.3)], 0.3, segs=6), STEEL))
        P.append((tube([tuple(q + b * B * 0.6 + a * W * 0.3), tuple(q - b * B * 0.6 + a * W * 0.3)], 0.3, segs=6), STEEL))
    bolts = [c + a * A * 0.48 + side * W * 0.55, c - a * A * 0.48 + side * W * 0.55,
             c - b * B * 0.6 + side * W * 0.6 - a * W * 0.3, c - b * B * 0.6 - side * W * 0.6 - a * W * 0.3]
    return P, bolts


def ibeam(p):
    """Steer axle beam: an I-section bent down in the middle."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    up = np.array([0, 1.0, 0])
    if abs(np.dot(b, up)) < abs(np.dot(w, up)):
        b, B, w, W = w, W, b, B
    side = np.cross(a, b)
    Rb = np.column_stack([a, b, side])
    P = [(obox(tuple(c), (A, B * 0.18, W), Rb, 0.15), PAINTED_BLACK),
         (obox(tuple(c + b * B * 0.41), (A, B * 0.18, W), Rb, 0.15), PAINTED_BLACK),
         (obox(tuple(c - b * B * 0.41), (A, B * 0.18, W), Rb, 0.15), PAINTED_BLACK),
         (obox(tuple(c), (A, B, W * 0.3), Rb, 0.15), PAINTED_BLACK)]
    bolts = [c + a * A * 0.3 + b * B * 0.5, c - a * A * 0.3 + b * B * 0.5]
    for q in bolts:
        P.append((obox(tuple(q + b * B * 0.08), (W * 1.4, B * 0.15, W * 1.4), Rb, 0.15), DARK))   # spring pads
    return P, bolts


def hub_r(p, studs=10):
    c, a, r, L = round_axis(p)
    out = a if np.dot(a, (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -a
    b0 = c - out * L / 2
    P = [(cyl(tuple(b0), tuple(out), r, L * 0.5, fillet=r * 0.1, segs=24), ALUM),
         (cyl(tuple(b0 + out * L * 0.5), tuple(out), r * 0.55, L * 0.5, fillet=r * 0.15, segs=20), ALUM)]
    bolts = [b0 + out * L * 0.5 + q for q in ring_pts(np.zeros(3), out, r * 0.78, studs)]
    P += heads(bolts, out, max(0.35, r * 0.07), 0.35, STEEL)
    return P, bolts


def gladhand_r(p):
    c, a, r, L = round_axis(p)
    mt = mat_of(p)
    P = [(cyl(tuple(c - a * L / 2), tuple(a), r, L * 0.4, fillet=r * 0.2, segs=18), mt),
         (obox(tuple(c + a * L * 0.1), (r * 2.2, L * 0.3, r * 0.7), np.column_stack([unit(np.cross(a, (0, 0, 1))) if abs(a[2]) < 0.9 else np.array([1.0, 0, 0]), a, np.cross(unit(np.cross(a, (0, 0, 1))) if abs(a[2]) < 0.9 else np.array([1.0, 0, 0]), a)]), 0.2), ALUC),
         (tube([tuple(c + a * L * 0.3), tuple(c + a * L * 0.8 + np.array([-r, -r, 0]))], r * 0.3, segs=8), RUB)]
    return P, [c - a * L * 0.3 + np.array([0, r * 0.9, 0]), c - a * L * 0.3 - np.array([0, r * 0.9, 0])]


def battery_box(p):
    """One or a row of batteries in their box (the car library's battery, side by side)."""
    lo, hi = partlib.piece_world_box(p)
    ext = hi - lo
    n = max(1, min(4, int(round(ext[2] / max(ext[0] * 0.9, 1)))))
    P, bolts = [], []
    for k in range(n):
        z0 = lo[2] + ext[2] * k / n
        z1 = lo[2] + ext[2] * (k + 1) / n - 0.4
        q, b = partlib.battery((lo[0], lo[1], z0), (hi[0], hi[1] - 2.0, z1), {})
        P += q
        bolts += b[:1] if n > 1 else b
    if len(bolts) < 2:
        bolts.append(bolts[0] + np.array([0, 0, ext[2] * 0.4]))
    return P, bolts


# ---------------------------------------------------------------- camper and RV systems

def appliance(p, kind):
    """Furnace, water heater, generator, fridge, stove, water tank: a cased box with its own face (vents, door,
    burners, fill cap)."""
    R, c, s = frame_of(p)
    mt = mat_of(p)
    P = [(obox(tuple(c), tuple(s), R, min(s) * 0.12), mt)]
    # the face that looks out of the vehicle: the box side with the largest |z| or the top for tanks
    k = 2
    face_n = R[:, k] * (1 if np.dot(R[:, k], (0, 0, 1 if c[2] >= 0 else -1)) >= 0 else -1)
    i, j = 0, 1
    f = c + face_n * s[k] / 2
    Rb = np.column_stack([R[:, i], R[:, j], face_n])
    if kind in ("furnace", "generator", "heater"):
        for sgn in (1, -1):   # vent louvers on the outside face, a service panel on the inside one
            ff = c + face_n * sgn * s[k] / 2
            for t in np.linspace(-0.3, 0.3, 6 if sgn > 0 else 3):
                P.append((obox(tuple(ff + R[:, j] * s[j] * t), (s[i] * 0.7, s[j] * 0.05, 0.25), Rb, 0.08), DARK))
        P.append((cyl(tuple(f + R[:, i] * s[i] * 0.3 + R[:, j] * s[j] * 0.3), tuple(face_n), min(s[i], s[j]) * 0.08, 0.4, segs=12), STEEL))
    elif kind == "fridge":
        P.append((obox(tuple(f + R[:, j] * s[j] * 0.25), (s[i] * 0.92, s[j] * 0.02, 0.2), Rb, 0.05), DARK))   # door split
        P.append((obox(tuple(f + R[:, i] * s[i] * 0.4), (s[i] * 0.05, s[j] * 0.5, 0.5), Rb, 0.1), STEEL))     # handle
    elif kind == "stove":
        top = c + R[:, 1] * s[1] / 2
        for x, z in ((-0.25, -0.25), (0.25, -0.25), (-0.25, 0.25), (0.25, 0.25)):
            P.append((torus(tuple(top + R[:, 0] * s[0] * x + R[:, 2] * s[2] * z), tuple(R[:, 1]), min(s[0], s[2]) * 0.12, 0.2, segs=16, rsegs=4), BLACK))
    elif kind == "tank":
        top = c + R[:, 1] * s[1] / 2
        P.append((cyl(tuple(top), tuple(R[:, 1]), min(s[0], s[2]) * 0.08, 0.6, segs=12), BLACK))
        for t in (-0.3, 0.3):
            P.append((obox(tuple(c + R[:, 0] * s[0] * t), (0.8, s[1] * 1.04, s[2] * 1.04), R, 0.2), STEEL))
    bolts = [f + R[:, i] * s[i] * 0.42 * x + R[:, j] * s[j] * 0.42 * y for x, y in ((-1, -1), (1, 1))]
    if kind not in ("stove", "tank"):
        bolts = [f + R[:, i] * s[i] * 0.42 * x + R[:, j] * s[j] * 0.42 * y for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    P += heads(bolts, face_n, max(0.3, min(s) * 0.04), 0.25)
    return P, bolts


def jack_r(p):
    """Leveling / tongue jack: outer tube, inner leg, foot pad and crank housing."""
    c, a, r, L = round_axis(p)
    up = a if np.dot(a, (0, 1, 0)) >= 0 else -a
    b0 = c - up * L / 2
    P = [(cyl(tuple(b0 + up * L * 0.45), tuple(up), r, L * 0.55, fillet=r * 0.1, segs=16), PAINTED_BLACK),
         (cyl(tuple(b0 + up * L * 0.06), tuple(up), r * 0.72, L * 0.42, segs=14), STEEL),
         (cyl(tuple(b0), tuple(up), r * 1.8, L * 0.06, fillet=0.2, segs=18), PAINTED_BLACK),
         (cyl(tuple(b0 + up * L * 0.96), tuple(up), r * 1.15, L * 0.04, segs=16), DARK)]
    bolts = [b0 + up * L * 0.9 + np.array([r * 1.1, 0, 0]), b0 + up * L * 0.9 - np.array([r * 1.1, 0, 0])]
    P += heads(bolts, (1, 0, 0), 0.35, 0.25)
    return P, bolts


def chain_box(p):
    """Safety chains: real links along the box's long axis, a hook at the end."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    rl = max(min(B, W) * 0.45, 0.6)
    n = max(3, int(A / (rl * 1.6)))
    P = []
    for k in range(n):
        q = c - a * A / 2 + a * (k + 0.5) * A / n
        ax = b if k % 2 else w
        T = torus((0, 0, 0), (0, 0, 1), rl * 0.7, rl * 0.18, segs=12, rsegs=5).reshape(-1, 3)
        T[:, 0] *= 1.5
        M = np.column_stack([a, np.cross(ax, a), ax])
        P.append(((T @ M.T + q).reshape(-1, 3, 3), STEEL))
    end = c + a * A / 2
    P.append((tube([tuple(end), tuple(end + a * rl * 1.2), tuple(end + a * rl * 1.6 - b * rl), tuple(end + a * rl * 0.9 - b * rl * 1.4)], rl * 0.25, segs=8), STEEL))
    bolts = [c - a * A / 2 + a * A / (2 * n), c - a * A / 2 + a * A / (2 * n) + b * rl]
    return P, bolts


# ---------------------------------------------------------------- dispatch

# ---------------------------------------------------------------- semi trailers (rigs_trailers.py)

def trailer_axle_r(p):
    """Trailer axle: a straight round tube with spring or air-ride seats (U-bolted), brake spiders at the ends and
    S-cam brackets."""
    c, a, r, L = round_axis(p)
    b0, b1 = ends(c, a, L)
    up = np.array([0, 1.0, 0])
    fw = unit(np.cross(up, a))
    Rb = np.column_stack([a, up, fw])
    P = [(cyl(tuple(b0), tuple(a), r * 0.9, L, segs=22), PAINTED_BLACK)]
    bolts = []
    for e, d in ((b0, a), (b1, -a)):
        P.append((cyl(tuple(e), tuple(d), r * 1.55, L * 0.03, fillet=r * 0.1, segs=22), DARK))          # brake spider
        P.append((cyl(tuple(e + d * L * 0.03), tuple(d), r * 1.05, L * 0.05, segs=18), DARK))           # spider boss
        P.append((obox(tuple(e + d * L * 0.13 - fw * r * 1.3), (L * 0.05, r * 0.8, r * 1.4), Rb, 0.2), DARK))  # S-cam bracket
        P.append((cyl(tuple(e + d * L * 0.03 - fw * r * 1.6), tuple(d), r * 0.28, L * 0.16, segs=10), STEEL))  # cam tube
        seat = e + d * L * 0.105
        P.append((obox(tuple(seat + up * r * 0.85), (r * 2.6, r * 0.5, r * 2.4), Rb, 0.15), DARK))       # seat
        for k in (-1, 1):
            q = seat + a * k * r * 0.95
            P.append((tube([tuple(q + up * r * 1.1 + fw * r * 1.0), tuple(q - up * r * 1.0 + fw * r * 0.6),
                            tuple(q - up * r * 1.0 - fw * r * 0.6), tuple(q + up * r * 1.1 - fw * r * 1.0)],
                           r * 0.12, segs=6), STEEL))                                                    # U-bolt
            bolts += [q + up * r * 1.15 + fw * r * 1.0, q + up * r * 1.15 - fw * r * 1.0]
    P += heads(bolts, up, max(0.4, r * 0.12), 0.3)
    return P, bolts


def kingpin_r(p):
    """Kingpin: a turned 2-inch pin with its locking groove and a flange under the coupler plate."""
    c, a, r, L = round_axis(p)
    if a[1] > 0:
        a = -a
    top = c - a * L / 2
    prof = [(0, 0), (r * 1.25, 0), (r * 1.25, L * 0.10), (r, L * 0.14), (r, L * 0.55), (r * 0.78, L * 0.62),
            (r * 0.78, L * 0.72), (r, L * 0.78), (r, L * 0.92), (r * 0.8, L), (0, L)]
    P = [(lathe(prof, tuple(top), tuple(a), 24), STEEL)]
    bolts = [top + q for q in ring_pts(np.zeros(3), a, r * 1.1, 4)]
    P += heads(bolts, -a, max(0.4, r * 0.12), 0.25)
    return P, bolts


def coupler_plate(p):
    """Upper coupler plate: a heavy plate with a welded edge lip and a row of bolts along each side."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    up = np.array([0, 1.0, 0])
    if abs(np.dot(b, up)) > abs(np.dot(w, up)):
        b, B, w, W = w, W, b, B
    Rb = np.column_stack([a, b, w])
    P = [(obox(tuple(c), (A, B, W), Rb, 0.12), DARK)]
    for k in (-1, 1):
        P.append((obox(tuple(c + b * k * B * 0.46 - w * W * 0.2), (A, B * 0.08, W * 1.3), Rb, 0.1), DARK))  # side lip
    P.append((obox(tuple(c + a * A * 0.47 - w * W * 0.2), (A * 0.06, B, W * 1.3), Rb, 0.1), DARK))           # front lip
    bolts = [c + a * A * t + b * k * B * 0.38 - w * W * 0.5 for k in (-1, 1) for t in (-0.38, -0.13, 0.13, 0.38)]
    P += heads(bolts, -w, max(0.5, W * 0.18), 0.35)
    return P, bolts


def light_plug_box(p):
    """Seven-way light plug: a cast box with a round socket and a spring lid, cable out the back."""
    R, c, s = frame_of(p)
    (a, A), (b, B), (w, W) = axes_by_size(R, s)
    out = np.array([1.0, 0, 0])
    Rb = np.column_stack([a, b, w])
    P = [(obox(tuple(c), (A, B, W), Rb, min(s) * 0.2), Mat((0.15, 0.45, 0.20), "", 0.3))]
    face = c + out * s[0] / 2
    rr = min(B, W) * 0.32 if abs(np.dot(a, out)) > 0.9 else min(A, B, W) * 0.32
    P.append((cyl(tuple(face), tuple(out), rr, s[0] * 0.5, fillet=rr * 0.15, segs=18), ALUC))
    P.append((cyl(tuple(face + out * s[0] * 0.5 + np.array([0, rr * 0.4, 0])), tuple(out), rr * 1.1, s[0] * 0.12, segs=18), BLACK))
    P.append((tube([tuple(c - out * s[0] * 0.4), tuple(c - out * s[0] * 1.2 - np.array([0, rr * 2, 0]))], rr * 0.35, segs=8), RUB))
    lo = c - np.array([0, s[1] * 0.35, 0])
    bolts = [face + np.array([0, s[1] * 0.38, s[2] * 0.38]), face + np.array([0, -s[1] * 0.38, -s[2] * 0.38])]
    P += heads(bolts, out, max(0.3, rr * 0.18), 0.2)
    return P, bolts


def build_piece(part, p, st):
    n, sh = p["name"].lower(), p["shape"]
    pl = part.lower()
    if p.get("picture") or p.get("paint") or sh in ("Wheel", "Shell", "Outline", "Original", "Wedge"):
        return None
    if sh == "Round":
        if "starter" in n:
            return starter_motor(p)
        if "alternator" in n:
            return alternator_r(p)
        if "water pump" in n:
            return pump_r(p)
        if "compressor" in n:
            return compressor_r(p)
        if "air dryer" in n:
            return can_r(p, color=(0.12, 0.12, 0.13))
        if "filter" in n and "air" not in n:
            return can_r(p)
        if "brake drum" in n:
            return drum(p)
        if "brake chamber" in n:
            return chamber_r(p)
        if "air tank" in n:
            return tank_r(p, PAINTED_BLACK)
        if "fuel tank body" in n:
            return tank_r(p, bands=0)
        if "propane" in n:
            return propane_r(p)
        if "shock" in n:
            return shock_r(p)
        if "driveshaft" in n or "inter-axle" in n or "drive shaft" in n:
            return shaft_r(p)
        if "axle beam" in n:
            return trailer_axle_r(p)
        if "kingpin pin" in n:
            return kingpin_r(p)
        if "axle housing" in n or n in ("axle",):
            return axle_r(p)
        if "bell housing" in n:
            return bell_r(p)
        if "gladhand" in n:
            return gladhand_r(p)
        if "hub" in n and "cap" not in n and pl.endswith(("hub", "wheel", "wheels")) and "hub" in pl:
            return hub_r(p, 6)
        if "jack" in n:
            return jack_r(p)
        if ("muffler" in n or "silencer" in n) and "shield" not in n:
            return muffler_can(p)
    if sh == "Ball":
        if "turbo housing" in n:
            return turbo_ball(p)
        if "differential" in n:
            return diff_ball(p)
    if sh == "Box":
        if "coupler plate" in n:
            return coupler_plate(p)
        if "light plug" in n:
            return light_plug_box(p)
        if "spring" in n and "air" not in n:
            return leaf_spring(p)
        if "axle beam" in n:
            return ibeam(p)
        if "oil pan" in n:
            return oil_pan(p)
        if "cylinder head casting" in n or "engine brake" in n:
            return iron_box(p, metal(st["head"]), ribs=0)
        if "transmission case" in n:
            return iron_box(p, ALUC, ribs=5)
        if "battery" in n and "lid" not in n:
            return battery_box(p) if not any(p.get("rot", [0, 0, 0])) else None
        if "furnace" in n:
            return appliance(p, "furnace")
        if "generator case" in n:
            return appliance(p, "generator")
        if "water heater" in n:
            return appliance(p, "heater")
        if "fridge body" in n or n == "fridge" or "icebox" in n:
            return appliance(p, "fridge")
        if "stove" in n:
            return appliance(p, "stove")
        if "water tank" in n:
            return appliance(p, "tank")
        if "chain" in n:
            return chain_box(p)
    return None


def detail_rig(m, kind):
    """Upgrades a semi's, camper's or RV's plain parts; returns the parts done (their bolts in m.lib_bolts)."""
    if not hasattr(m, "lib_bolts") or m.lib_bolts is None:
        m.lib_bolts = {}
    done = []
    if kind == "rv":
        for fn in (partlib.detail_engine, partlib.detail_running, partlib.detail_interior):
            r = fn(m, {})
            done += r if isinstance(r, list) else []
    st = STYLE["diesel_modern"] if kind == "rig" else partlib.style_of(m)
    groups = {}
    for p in m.pieces:
        part = p.get("part") or p["name"]
        if part in done:
            continue
        groups.setdefault(part, []).append(p)
    for part, pcs in groups.items():
        built = []
        for p in pcs:
            r = build_piece(part, p, st)
            if r is not None:
                built.append((p, r))
        if not built:
            continue
        subs, bolts, keep = [], [], []
        names_built = {p["name"] for p, _ in built}
        for p in pcs:
            if p["name"] in names_built:
                continue
            g = generic(p) if not (p.get("picture") or p.get("paint") or p["shape"] in ("Wheel", "Shell", "Outline", "Original", "Wedge")) else None
            if g:
                subs += g
            else:
                keep.append(p["name"])
        for p, (P, b) in built:
            subs += P
            bolts += [tuple(float(v) for v in q) for q in b]
        region = pcs[0].get("region", 1)
        special = max(int(p.get("special", 0) or 0) for p in pcs)
        put_part(m, part, region, special, subs, keep_names=tuple(keep))
        if len(bolts) >= 2:
            m.lib_bolts[part] = bolts
        done.append(part)
    return done
