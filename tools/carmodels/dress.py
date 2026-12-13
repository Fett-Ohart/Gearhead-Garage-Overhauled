"""The finishing touches that make a code-made car sit next to the remodelled ("Enhanced") official cars, on every car
through finish_car (kit.py), placed on the finished body by ray casts so each car's own shape is followed:

- glass: the official cars' flat light cyan (their window material, (0.588, 0.863, 0.863), no shine streaks)
- wheels: the stock wheel dressed like the official ones: a bright rim lip, a silver face with dark windows (a cast
  alloy) or slots (a steel wheel's cover), a chrome centre cap; the lug nuts stay where kit.py puts them
- lamps: a chrome reflector ring and a lighter lens in each head lamp, a lighter inner lens in each tail lamp (two
  in a wide lamp, the inner one a white reverse lamp)
- licence plates front and back (light plate in a dark frame, dark characters), a chrome badge over the back one
- chrome / dark trim: a moulding along the foot of the side glass and a protective strip along the doors, small
  side marker lamps (amber front, red back), door handles where a car has none, grille mesh lightened so its bars
  read like the official grille art
Details are their own pieces (never paint), each on the part it sits on, so paint regions stay paintable and parts
come off with their trim. All of it is in the car's own +x-forward space (MAKE CAR turns the car to face -x).
"""
import math

import numpy as np

from parts import (BODY, ENGINE, GEAR, GLASSF, LIGHT, PLAIN, GRILLE, CHROME, WHITE, FRAME, piece, piece_box, piece_tris,
                   part_of, part_box, has)

OFFICIAL_GLASS = (0.588, 0.863, 0.863)  # the remodelled official cars' window colour (roof01 4 / fwindow / rwindow)
RIM_LIP = (0.90, 0.90, 0.92)
ALLOY_FACE = (0.70, 0.72, 0.76)
STEEL_COVER = (0.78, 0.79, 0.81)
POCKET = (0.11, 0.11, 0.12)
PLATE = (0.93, 0.93, 0.88)
PLATE_INK = (0.12, 0.18, 0.42)
PLATE_BAND = (0.70, 0.12, 0.12)
FRAME_DARK = (0.08, 0.08, 0.09)
TRIM_DARK = (0.16, 0.16, 0.17)
RED_LENS = (0.98, 0.45, 0.40)
AMBER_LENS = (0.98, 0.62, 0.20)
REVERSE = (0.97, 0.97, 0.95)


# ---- ray casts on the body, telling which piece was hit ----

class Body:
    """The car's outside (all but the engine bay and the inside) as triangles that know their piece."""

    SKIP = ("Seat", "Steering", "Dice", "Wiper", "Liner", "Well", "Spindle")

    def __init__(self, m, extra_skip=()):
        T, ids, self.pieces = [], [], []
        for p in m.pieces:
            if p["region"] == ENGINE or any(s in p["name"] for s in self.SKIP + tuple(extra_skip)):
                continue
            t = piece_tris(p)
            if len(t):
                T.append(t)
                ids += [len(self.pieces)] * len(t)
                self.pieces.append(p)
        self.T = np.concatenate(T)
        self.ids = np.array(ids)

    def cast(self, origin, direction):
        """(distance, piece) of the first hit, or (None, None)."""
        T = self.T
        o, d = np.array(origin, float), np.array(direction, float)
        a, b, c = T[:, 0], T[:, 1], T[:, 2]
        e1, e2 = b - a, c - a
        pv = np.cross(d, e2)
        det = np.einsum("td,td->t", e1, pv)
        ok = np.abs(det) > 1e-9
        inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
        tv = o - a
        u = np.einsum("td,td->t", tv, pv) * inv
        qv = np.cross(tv, e1)
        v = (qv @ d) * inv
        t = np.einsum("td,td->t", e2, qv) * inv
        hit = ok & (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (t > 1e-6)
        if not hit.any():
            return None, None
        k = int(np.where(hit, t, np.inf).argmin())
        return float(t[k]), self.pieces[self.ids[k]]

    def end_x(self, y, z, front=True, far=2000.0):
        x0 = far if front else -far
        t, p = self.cast((x0, y, z), (-1 if front else 1, 0, 0))
        return (None, None) if t is None else ((x0 - t) if front else (x0 + t), p)

    def side_z(self, x, y, far=2000.0):
        t, p = self.cast((x, y, far), (0, 0, -1))
        return (None, None) if t is None else (far - t, p)

    def top_y(self, x, z, far=2000.0):
        t, p = self.cast((x, far, z), (0, -1, 0))
        return (None, None) if t is None else (far - t, p)


def _on(p, **kw):
    """Where a detail lying on piece p goes: its part, or the fixed body when p is shell."""
    if p is None:
        return dict(node=FRAME)
    part = part_of(p)
    return dict(node=FRAME) if part is None else dict(part=part)


def is_glass(p):
    return p["finish"] == GLASSF or tuple(p["color"]) == OFFICIAL_GLASS


def _bad_backing(p, grille_ok=False):
    """Pieces a plate or badge must not sit on: glass, lamps, grilles (a front plate may cover a lower grille),
    wheels and the spare tyre, exhausts."""
    if p is None:
        return True
    n = p["name"]
    grille = p["finish"] == GRILLE or "Grille" in n
    return (p["region"] != BODY or p["finish"] == LIGHT or (grille and not grille_ok) or is_glass(p) or "Spare" in n
            or "Lamp" in n or "Light" in n or "Exhaust" in n or "Tail Pipe" in n or "Diffuser" in n)


def disc(m, name, pos, dia, thick, n=12, facing="z", ang=0.0, **kw):
    """A flat round disc as an n-sided Outline (cheaper than a Round's 20 sides): its face looks along z (wheel
    faces) or x (lamps, badges; turned ang degrees about y)."""
    r = dia / 2
    pts = [[round(r * math.cos(2 * math.pi * k / n), 3), round(r * math.sin(2 * math.pi * k / n), 3)] for k in range(n)]
    rot = (0, 0, 0) if facing == "z" else (0, 90 + ang, 0)
    return m.add(name, "Outline", pos, (dia, dia, thick), points=pts, cuts=[], rot=rot, **kw)


# ---- 1. glass ----

def glass(m):
    for p in m.pieces:
        if p["finish"] == GLASSF:
            p["color"] = list(OFFICIAL_GLASS)
            p["finish"] = PLAIN


# ---- 2. wheels ----

def _sector(cx, cy, r0, r1, a_mid, half, n=2):
    a0, a1 = a_mid - half, a_mid + half
    outer = [(cx + r1 * math.cos(math.radians(a0 + (a1 - a0) * k / n)), cy + r1 * math.sin(math.radians(a0 + (a1 - a0) * k / n)))
             for k in range(n + 1)]
    inner = [(cx + r0 * math.cos(math.radians(a1 - (a1 - a0) * k / n)), cy + r0 * math.sin(math.radians(a1 - (a1 - a0) * k / n)))
             for k in range(n + 1)]
    return outer + inner


def dress_wheel(m, name, style="alloy5", spin=0.0):
    """Dress one stock wheel (a Model Creator Wheel piece: tyre + hub disc 0.6 of its radius). The hub becomes the
    bright rim lip; a face disc, windows / slots and a centre cap stand on it, inside the lug nut ring's plane."""
    p = piece(m, name)
    (x, y, z), (dia, _, w) = p["pos"], p["size"]
    R = dia / 2
    s = 1 if z >= 0 else -1
    face = z + s * w * 0.52  # the hub's outer face (kit.lug_ring puts the nuts 0.4 past it)
    p["color"] = list(RIM_LIP)
    kw = dict(region=GEAR, part=name)
    disc_c = ALLOY_FACE if style.startswith("alloy") else STEEL_COVER
    disc(m, f"{name} Face", (x, y, face - s * 0.4), R * 1.06, 1.0, n=16, color=disc_c, **kw)
    zl = face - s * 0.3  # windows just proud of the face (1 unit thick, sunk into the hub)
    if style == "alloy5" or style == "alloy7":
        n = 5 if style == "alloy5" else 7
        half = 22 if n == 5 else 15
        for k in range(n):
            a = spin + 90 + 360 * k / n + 180 / n
            m.outline(f"{name} Window {k + 1}", _sector(x, y, R * 0.22, R * 0.47, a, half), zl - 0.5, zl + 0.5,
                      color=POCKET, **kw)
    elif style == "steel":
        for k in range(8):
            a = spin + 360 * k / 8
            r = R * 0.41
            m.add(f"{name} Slot {k + 1}", "Box", (x + r * math.cos(math.radians(a)), y + r * math.sin(math.radians(a)), zl),
                  (R * 0.13, max(1.0, R * 0.055), 1.0), color=POCKET, rot=(0, 0, a), **kw, edge=0)
        disc(m, f"{name} Cover Ring", (x, y, zl - s * 0.05), R * 0.62, 1.0, n=12, color=(0.62, 0.63, 0.66), **kw)
    disc(m, f"{name} Cap", (x, y, face + s * 0.1), R * 0.26, 1.2, n=8, color=CHROME, **kw)


WHEELS = [f"{s} {w} Wheel" for w in ("Front", "Rear") for s in ("Left", "Right")]


def wheel_style(m, g):
    """Era-appropriate stock wheels: work trucks and vans steel wheels with covers, the rest cast alloys (5 big
    windows, or 7 small ones on the bigger sedans and SUVs)."""
    if g.get("wheel_style"):
        return g["wheel_style"]
    kind = g.get("kind", "car")
    if kind in ("van",) or (kind == "truck" and g.get("R", 20) < 19):
        return "steel"
    return "alloy7" if (sum(ord(c) for c in m.name) % 3 == 0) else "alloy5"


def wheels(m, g):
    style = wheel_style(m, g)
    for w in WHEELS:
        if has(m, w) and piece(m, w)["shape"] == "Wheel":
            dress_wheel(m, w, style)


# ---- 3. lamps ----

def _lamp_face(body, p, front):
    """Front (or back) face x of lamp piece p at its middle, (x, slope dx/dz) or None."""
    lo, hi = piece_box(p)
    yc, zc = (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
    one = Body.__new__(Body)
    one.pieces = [p]
    one.T = piece_tris(p)
    one.ids = np.zeros(len(one.T), int)
    xa, _ = one.end_x(yc, zc, front)
    if xa is None:
        return None
    dz = (hi[2] - lo[2]) * 0.3
    x1, _ = one.end_x(yc, zc + dz, front)
    x0, _ = one.end_x(yc, zc - dz, front)
    slope = (x1 - x0) / (2 * dz) if (x0 is not None and x1 is not None and dz > 0.1) else 0.0
    return xa, slope, (lo, hi)


def lamps(m, body):
    added = []
    for part, front in (("Headlights", True), ("Tail Lights", False)):
        lamps_ = [p for p in m.pieces if part_of(p) == part and p["finish"] == LIGHT and p["region"] == BODY
                  and p["pos"][2] > 0 and "Cover" not in p["name"] and "Seam" not in p["name"]]
        for p in lamps_:
            f = _lamp_face(body, p, front)
            if f is None:
                continue
            xa, slope, (lo, hi) = f
            h, wz = hi[1] - lo[1], hi[2] - lo[2]
            if min(h, wz) < 2.4:
                continue
            n = 2 if wz > 2.2 * h else 1
            d = min(h * 0.7, wz / n * 0.72)
            sgn = 1 if front else -1
            ang = math.degrees(math.atan(slope))  # face turned about y with the rounded end
            for k in range(n):
                zc = lo[2] + wz * (k + 0.5) / n
                xc = xa + slope * (zc - (lo[2] + hi[2]) / 2)
                yc = (lo[1] + hi[1]) / 2
                base = p["name"].replace("Left ", "")
                nm = f"{base} Lens {k + 1}"
                if has(m, "Left " + nm):
                    continue
                # one lens a lamp: the Light finish draws its lighter inner ring
                col = WHITE if front else (REVERSE if (n == 2 and k == 0) else RED_LENS)  # inner of two tail: reverse
                disc(m, "Left " + nm, (xc - sgn * 0.1, yc, zc), d * 0.8, 1.0, n=10, facing="x", ang=ang, color=col,
                     finish=LIGHT, part=part)
                disc(m, "Right " + nm, (xc - sgn * 0.1, yc, -zc), d * 0.8, 1.0, n=10, facing="x", ang=-ang, color=col,
                     finish=LIGHT, part=part)
                added.append(nm)
    return added


# ---- 4. plates and badges ----

def _flat_spot(body, front, y_lo, y_hi, half_w=9.5, half_h=4.8, target=None, relaxed=False, zc=0.0):
    """The best place for a plate on the nose / tail: a flat, near upright patch at z = 0 between y_lo and y_hi.
    Returns (x, y, tilt degrees about z, backing piece, zc) or None."""
    best = None
    y = y_lo + half_h
    while y <= y_hi - half_h + 1e-6:
        xs, ps = [], []
        for dy in (-half_h, 0, half_h):
            for dz in (-half_w, 0, half_w):
                x, p = body.end_x(y + dy, zc + dz, front)
                xs.append(x)
                ps.append(p)
        if all(x is not None for x in xs) and not any(_bad_backing(p, relaxed) for p in ps):
            xs_ = np.array(xs).reshape(3, 3)
            across = float(np.ptp(xs_, axis=1).max())     # bowed across
            lean = float(xs_[2].mean() - xs_[0].mean())   # top further out (front) / back
            bow = float(abs(xs_[1].mean() - (xs_[0].mean() + xs_[2].mean()) / 2))
            lim = (4.5, 2 * half_h * 0.9, 3.0) if relaxed else (3.0, 2 * half_h * 0.6, 1.5)
            if across < lim[0] and abs(lean) < lim[1] and bow < lim[2]:
                score = across + bow * 2 + abs(lean) * 0.15 + (abs(y - target) * 0.05 if target is not None else 0)
                if best is None or score < best[0]:
                    plane = np.array([[xs_[1].mean() + lean * k / 2] * 3 for k in (-1, 0, 1)])
                    dev = xs_ - plane
                    x_out = xs_[1].mean() + (dev.max() if front else dev.min())
                    tilt = -math.degrees(math.atan2(lean, 2 * half_h))  # about z: leans the plate's top by lean
                    pmid = ps[4]
                    best = (score, x_out, y, tilt, pmid, zc)
        y += 1.0
    return None if best is None else best[1:]


def plate(m, body, front, g):
    ys, yb = g["ys"], g["yb"]
    # a spare wheel on the back door: the plate goes off to the right side of the tail
    tries = [(False, 0.0), (True, 0.0)] + ([] if front else [(True, -g["hw"] * 0.5), (True, g["hw"] * 0.5)])
    for relaxed, zc in tries:
        if front:
            spot = _flat_spot(body, True, ys - 2, yb - 4, target=ys + 8, relaxed=relaxed, zc=zc)
        else:
            spot = _flat_spot(body, False, ys - 2, yb + 6, target=ys + (yb - ys) * 0.55, relaxed=relaxed, zc=zc)
        if spot is not None:
            break
    if spot is None:
        return None
    x, y, tilt, backing, z0 = spot
    sgn = 1 if front else -1
    where = "Front" if front else "Rear"
    on = _on(backing)
    th = math.radians(tilt)

    def at(dx, dy, dz):  # a point dx out of the plate's face, dy up it, turned with it about z
        return (x + sgn * dx * math.cos(th) - dy * math.sin(th), y + sgn * dx * math.sin(th) + dy * math.cos(th), z0 + dz)
    rot = (0, 0, tilt)
    m.add(f"{where} Plate Frame", "Box", at(0.5, 0, 0), (1.0, 10.6, 20.4), color=FRAME_DARK, rot=rot, **on, edge=0)
    m.add(f"{where} Plate", "Box", at(0.8, 0, 0), (1.0, 9.4, 19.0), color=PLATE, rot=rot, **on, edge=0)
    m.add(f"{where} Plate Band", "Box", at(0.95, 3.4, 0), (1.0, 1.3, 17.0), color=PLATE_BAND, rot=rot, **on, edge=0)
    for k, zc in enumerate((-6.2, -3.1, 0.6, 3.7, 6.8)):
        m.add(f"{where} Plate Mark {k + 1}", "Box", at(0.95, -0.8, zc), (1.0, 4.6, 2.2), color=PLATE_INK, rot=rot, **on, edge=0)
    return x, y, backing, z0


def rear_badge(m, body, g, plate_at):
    """A chrome oval badge over the back plate and a chrome name strip at the right of the tail."""
    if plate_at is None:
        return
    _, py, _, z0 = plate_at
    if z0 != 0.0:
        return
    y = py + 9.5
    x, p = body.end_x(y, 0, front=False)
    if x is not None and not _bad_backing(p):
        m.add("Rear Badge", "Round", (x - 0.3, y, 0), (4.2, 1.0, 8.0), color=CHROME, rot=(0, 0, 90), smooth=True, **_on(p))
    for k, zz in enumerate((-16, -21.5)):
        x, p = body.end_x(y, zz, front=False)
        if x is None or _bad_backing(p):
            continue
        m.add(f"Rear Script {k + 1}", "Box", (x - 0.2, y, zz), (1.0, 1.4, 4.6), color=CHROME, **_on(p), edge=0)


# ---- 5. side trim ----

def _bad_side(p):
    return p is None or p["region"] != BODY or is_glass(p) or "Lip" in p["name"] or "Mirror" in p["name"] or \
        "Handle" in p["name"] or p["finish"] == LIGHT


def _strip(m, body, name, x0, x1, y, depth=1.0, h=1.6, color=CHROME, out=0.3, steps=1):
    """A strip along the left body side from x0 to x1 at height y (split into steps boxes following the side),
    mirrored to the right. Each box goes on the part it lies on."""
    xs = [x0 + (x1 - x0) * k / steps for k in range(steps + 1)]
    pts = []
    for x in xs:
        z, p = body.side_z(x, y)
        if z is None:
            return []
        pts.append((x, z, p))
    made = []
    for k in range(steps):
        (xa, za, pa), (xb, zb, pb) = pts[k], pts[k + 1]
        zm, pm = body.side_z((xa + xb) / 2, y)
        if zm is None or pm is None or _bad_side(pa) or _bad_side(pb) or _bad_side(pm):
            continue
        ang = math.degrees(math.atan2(zb - za, xb - xa))
        ln = math.hypot(xb - xa, zb - za)
        zc = max((za + zb) / 2, zm) + out + depth / 2 - 0.4
        nm = f"{name} {k + 1}" if steps > 1 else name
        on = _on(pm)
        part_r = {}
        if "part" in on:
            pr = on["part"].replace("Left ", "Right ") if on["part"].startswith("Left ") else on["part"]
            part_r = dict(part=pr)
        else:
            part_r = dict(node=FRAME)
        m.add("Left " + nm, "Box", ((xa + xb) / 2, y, zc), (ln, h, depth), color=color, rot=(0, -ang, 0), **on, edge=0)
        m.add("Right " + nm, "Box", ((xa + xb) / 2, y, -zc), (ln, h, depth), color=color, rot=(0, ang, 0), **part_r, edge=0)
        made.append(nm)
    return made


def side_trim(m, body, g):
    doors = [d for d in g.get("doors", []) if d.startswith("Left ")]
    if not doors:
        return
    for d in doors:
        try:
            lo, hi = part_box(m, d)
        except KeyError:
            continue
        x0, x1 = lo[0] + 1.5, hi[0] - 1.5
        if x1 - x0 < 10:
            continue
        base = d.replace("Left ", "")
        # belt moulding: the top edge of the door, under the glass
        _strip(m, body, base + " Belt Trim", x0, x1, hi[1] - 1.1, h=1.2, depth=1.0, color=CHROME, out=0.0, steps=3)
        # protective strip a third of the way up the door: dark with a thin chrome line on top
        yb = lo[1] + (hi[1] - lo[1]) * 0.38
        _strip(m, body, base + " Body Strip", x0, x1, yb, h=2.4, depth=1.0, color=TRIM_DARK, out=0.1)
        _strip(m, body, base + " Body Strip Line", x0, x1, yb + 1.4, h=1.0, depth=1.0, color=CHROME, out=0.2)


def side_markers(m, body, g):
    """Small marker lamps low on the front fenders (amber) and the rear quarters (red)."""
    R, ys = g["R"], g["ys"]
    y = ys + R * 0.55 + 4
    for nm, x, col in (("Front Marker", g["axf"] + R + 7, AMBER_LENS), ("Rear Marker", g["axr"] - R - 7, RED_LENS)):
        z, p = body.side_z(x, y)
        if z is None or _bad_side(p) or "Bumper" in str(part_of(p)):
            continue
        on = _on(p)
        m.add("Left " + nm, "Box", (x, y, z + 0.1), (5.0, 1.8, 1.0), color=col, finish=LIGHT, **on, edge=0)
        on_r = dict(part=on["part"].replace("Left ", "Right ")) if "part" in on else dict(node=FRAME)
        m.add("Right " + nm, "Box", (x, y, -(z + 0.1)), (5.0, 1.8, 1.0), color=col, finish=LIGHT, **on_r, edge=0)


def handles(m, body, g):
    """Door handles on doors that have none (the shared builders put them on already)."""
    for d in g.get("doors", []):
        if not d.startswith("Left "):
            continue
        if any(p.get("part") == d and "Handle" in p["name"] for p in m.pieces) or has(m, d + " Handle"):
            continue
        try:
            lo, hi = part_box(m, d)
        except KeyError:
            continue
        x = lo[0] + 9
        y = hi[1] - (hi[1] - lo[1]) * 0.22
        z, p = body.side_z(x, y)
        if z is None:
            continue
        base = d.replace("Left ", "")
        m.add(f"Left {base} Handle", "Box", (x, y, z + 0.5), (9, 2.5, 1.6), color=CHROME, edge=0.7, smooth=True, part=d)
        m.add(f"Right {base} Handle", "Box", (x, y, -(z + 0.5)), (9, 2.5, 1.6), color=CHROME, edge=0.7, smooth=True,
              part=d.replace("Left ", "Right "))


def grilles(m):
    """Grille mesh as dark as black hides the Grille finish's bars: lift it to a dark grey so they read."""
    for p in m.pieces:
        if p["finish"] == GRILLE and p["region"] == BODY and max(p["color"]) < 0.2:
            p["color"] = [0.36, 0.36, 0.38]


def dress(m, g):
    """Every touch above, in order (the ray casts see the body as it was before any detail went on)."""
    glass(m)
    grilles(m)
    body = Body(m)
    wheels(m, g)
    lamps(m, body)
    side_markers(m, body, g)
    handles(m, body, g)
    side_trim(m, body, g)
    rear = plate(m, body, False, g)
    plate(m, body, True, g)
    rear_badge(m, body, g, rear)
    return m
