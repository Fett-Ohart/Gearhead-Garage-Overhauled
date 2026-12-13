"""The finishing touches that make a code-made car sit next to the remodelled ("Enhanced") official cars, on every car
through finish_car (kit.py), placed on the finished body by ray casts so each car's own shape is followed:

- glass: the official cars' flat light cyan (their window material, (0.588, 0.863, 0.863), no shine streaks)
- wheels: each road wheel's whole face as one picture disc over the tyre (side wall with raised lettering, rim lip,
  hubcap / alloy / chrome truck wheel drawn like the official wheel textures); the lug nut bolts sit on top
- pictures (art.py, Model Creator piece pictures): the make's grille (Ford mesh, Chevy bar, Dodge crosshair, Jeep
  slots, Toyota / Honda bars...), emblems on the badge pieces, clear composite / round headlamps with the amber
  corner outboard, tail lamps with reflector cells and a reverse section, licence plates with lettering, the model
  name on the tail, chrome trim with its highlight, door handles with keyholes
- licence plates front and back (a dark frame and the plate picture), a badge over the back one
- chrome / dark trim: a moulding along the foot of the side glass and a protective strip along the doors, small
  side marker lamps (amber front, red back), door handles where a car has none, grille mesh lightened
- soften: body side panels get rounded rims (soft seams between panels) and crowned shading
Details are their own pieces (never paint), each on the part it sits on, so paint regions stay paintable and parts
come off with their trim. All of it is in the car's own +x-forward space (MAKE CAR turns the car to face -x).
"""
import math
import zlib

import numpy as np
from PIL import ImageOps

import art

from parts import (BODY, ENGINE, GEAR, GLASSF, LIGHT, PLAIN, GRILLE, CHROME, WHITE, FRAME, piece, piece_box, piece_tris,
                   part_of, part_box, has, rotation)

OFFICIAL_GLASS = (0.588, 0.863, 0.863)  # the remodelled official cars' window colour (roof01 4 / fwindow / rwindow)
PLATE = (0.93, 0.93, 0.88)
FRAME_DARK = (0.08, 0.08, 0.09)
TRIM_DARK = (0.16, 0.16, 0.17)
RED_LENS = (0.98, 0.45, 0.40)
AMBER_LENS = (0.98, 0.62, 0.20)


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


# ---- 2. wheels and 3. lamps: pictures (section 6) ----

WHEELS = [f"{s} {w} Wheel" for w in ("Front", "Rear") for s in ("Left", "Right")]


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


# ---- 6. pictures (Model Creator piece pictures, tools/carmodels/art.py) ----

UV_FIT, UV_FRONT, UV_SIDE, UV_TOP = 0, 1, 2, 3
MAKES = {"Mazda3": "Mazda", "Mazda": "Mazda", "MINI": "MINI"}


def make_of(m):
    w = m.name.split()
    mk = w[1] if len(w) > 1 else "Generic"
    return MAKES.get(mk, mk)


def model_word(m):
    """The model's name as its badge reads: '2004 Chevrolet Malibu' -> MALIBU, 'F-150 SuperCab' -> F-150."""
    w = m.name.split()[2:]
    if not w:
        return ""
    word = w[0]
    if word in ("Grand", "Town", "Trans", "Crown", "Super", "PT", "Monte") and len(w) > 1:
        word += " " + w[1]
    return word.upper()


def picture(m, name, img):
    """Registers a picture in the model (embedded PNG); returns its name."""
    if not hasattr(m, "pictures"):
        m.pictures = {}
    if name not in m.pictures:
        m.pictures[name] = art.to_png(img)
    return name


def wear(p, name, uv):
    p["picture"] = name
    p["uv"] = uv
    p["color"] = [1.0, 1.0, 1.0]
    p["paint"] = False
    p["finish"] = PLAIN


def face_size(p, front=True):
    """The piece's face as seen from the front / back (across z, up y) or the side (along x, up y), car space."""
    lo, hi = piece_box(p)
    return ((hi[2] - lo[2]) if front else (hi[0] - lo[0])), hi[1] - lo[1]


def _dims(w, h, px=6.0, lo=32, hi=512):
    """Picture size for a face w x h units: about px pixels a unit, each side a multiple of 8."""
    k = min(hi / max(w * px, 1), hi / max(h * px, 1), 1.0)
    W = int(max(lo, min(hi, round(w * px * k / 8) * 8)))
    H = int(max(lo // 2, min(hi, round(h * px * k / 8) * 8)))
    return W, H


def _aspect_class(w, h):
    """Lamps share pictures by shape: the face's width / height rounded to a few steps."""
    a = w / max(h, 0.1)
    for c in (0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 4.5):
        if a <= c * 1.2:
            return c
    return 6.0


def grille_pictures(m, make):
    grille_part = [p for p in m.pieces if p.get("part") == "Grille" or p["name"] == "Grille"]
    has_badge = any(any(k in p["name"] for k in ("Badge", "Bowtie", "Emblem")) for p in grille_part)
    for p in m.pieces:
        n = p["name"]
        if p["finish"] != GRILLE or p["region"] != BODY or any(k in n for k in ("Scoop", "Mouth", "Intake", "Cowl")):
            continue
        w, h = face_size(p)
        if w < 6 or h < 2:
            continue
        lower = "Lower" in n or "Dam" in n or p.get("part") == "Front Bumper"
        W, H = _dims(w, h, px=6.5)
        if lower:
            name = picture(m, f"lower grille {W}x{H}", art.grille("Ford", W, H, badge=False))
        else:
            name = picture(m, f"grille {make} {W}x{H}{' b' if not has_badge else ''}", art.grille(make, W, H, badge=not has_badge))
        wear(p, name, UV_FRONT)


def badge_pictures(m, make):
    for p in m.pieces:
        n = p["name"]
        if not any(k in n for k in ("Badge", "Bowtie", "Emblem")) or "Bar" in n or "Panel" in n:
            continue
        if p["region"] != BODY:
            continue
        lo, hi = piece_box(p)
        front = (hi[2] - lo[2]) >= (hi[0] - lo[0]) * 0.6
        w, h = face_size(p, front)
        if w < 1.5 or h < 1.0:
            continue
        a = w / max(h, 0.1)
        W = 128
        H = int(max(32, min(128, round(W / a / 8) * 8)))
        name = picture(m, f"badge {make} {W}x{H}", art.emblem(make, W, H))
        wear(p, name, UV_FRONT if front else UV_SIDE)


def lamp_pictures(m):
    for p in m.pieces:
        part = part_of(p)
        if part not in ("Headlights", "Tail Lights") or p["finish"] != LIGHT or p["region"] != BODY:
            continue
        n = p["name"]
        if "Seam" in n or "Cover" in n:
            continue
        w, h = face_size(p)
        if w < 1.5 or h < 1.5:
            continue
        left = p["pos"][2] > 0
        c = _aspect_class(w, h)
        H = 96 if c >= 1 else 128
        W = int(round(H * c / 8) * 8)
        if part == "Headlights":
            if "Turn" in n or "Signal" in n or "Marker" in n:
                img, key = art.taillamp(W, H, "amber"), "amber"
                img = _amber(img)
            else:
                kind = "round" if p["shape"] in ("Round", "Ball") or c <= 1.0 else "composite"
                img, key = art.headlamp(W, H, kind), "head " + kind
            mirror = left  # the amber corner outboard: the left lamp is on the left seen from the front
        else:
            img, key = art.taillamp(W, H, "tall" if c < 1 else "wide"), "tail"
            mirror = not left  # seen from behind the left lamp is on the right
        if mirror:
            img = ImageOps.mirror(img)
        name = picture(m, f"{key} {W}x{H}{' m' if mirror else ''}", img)
        wear(p, name, UV_FRONT)


def _amber(img):
    """A tail lamp picture turned amber (turn signals)."""
    a = np.asarray(img).astype(np.float32)
    lum = a.mean(-1, keepdims=True)
    out = np.concatenate([np.clip(lum * 1.5 + 40, 0, 255), np.clip(lum * 0.95 + 20, 0, 255), lum * 0.2], -1)
    from PIL import Image
    return Image.fromarray(out.astype(np.uint8))


def plate_text(m):
    h = zlib.crc32(m.name.encode())
    letters = "ABCDEFGHJKLMNPRSTUVWXYZ"
    return f"{m.name[2:4]}{letters[h % 23]}{letters[(h >> 5) % 23]} {(h >> 10) % 900 + 100}"


def plate_pictures(m):
    name = picture(m, "plate", art.plate(plate_text(m)))
    for p in m.pieces:
        if p["name"] in ("Front Plate", "Rear Plate"):
            wear(p, name, UV_FRONT)


def script_pictures(m, make):
    """The model name on the tail (one name plate in place of the script bars)."""
    word = model_word(m)
    scripts = [p for p in m.pieces if p["name"].startswith("Rear Script")]
    if not scripts or not word:
        return
    keep = scripts[0]
    for p in scripts[1:]:
        m.pieces.remove(p)
    ln = min(18.0, 1.2 * len(word) + 2.5)
    keep["size"] = [keep["size"][0], 1.9, round(ln, 2)]
    z0 = keep["pos"][2]
    keep["pos"][2] = round(z0 - (ln - 4.6) / 2 * (1 if z0 >= 0 else -1), 2)
    name = picture(m, "script", art.script(word, 256, max(32, int(256 * 1.9 / ln / 8) * 8)))
    wear(keep, name, UV_FRONT)


def trim_pictures(m):
    ch = picture(m, "chrome", art.chrome(64, 16))
    hd = picture(m, "handle", art.handle())
    for p in m.pieces:
        n = p["name"]
        if p["region"] != BODY or p.get("picture"):
            continue
        if "Handle" in n and p["shape"] == "Box" and tuple(p["color"]) == CHROME:
            wear(p, hd, UV_SIDE)
        elif ("Belt Trim" in n or "Strip Line" in n) and p["shape"] == "Box":
            wear(p, ch, UV_SIDE)


def wheel_kind(m, g):
    if g.get("wheel_style"):
        return {"alloy5": "alloy5", "alloy7": "alloy7", "steel": "steel_cover"}.get(g["wheel_style"], g["wheel_style"])
    kind = g.get("kind", "car")
    h = sum(ord(c) for c in m.name)
    if kind == "van":
        return "steel_cover"
    if kind == "truck":  # pickups: chrome slotted wheels (the officials' F150 wears a bright alloy too)
        return "truck_chrome"
    return ("alloy5", "alloy7", "alloy_multi")[h % 3]


def wheel_pictures(m, g):
    """Each road wheel's face as one picture disc over the tyre (side wall lettering, rim, hubcap or alloy), like
    the official cars' wheel textures; the bolts (lug nuts) stay on top of it."""
    style = wheel_kind(m, g)
    for w in WHEELS + [x.replace(" Wheel", " Sport Wheel") for x in WHEELS]:
        if not has(m, w):
            continue
        p = piece(m, w)
        if p["shape"] != "Wheel":
            continue
        sport = "Sport" in w
        st = "alloy_multi" if sport and style != "alloy_multi" else ("alloy5" if sport else style)
        (x, y, z), (dia, _, wd) = p["pos"], p["size"]
        inch = int(round(dia / 1.1 / 64 * 39.37 * 0.62))  # rim size from the tyre: about 0.62 of it
        txt = f"P{205 + 10 * (inch - 15)}/{60 if inch < 17 else 55}R{inch}"
        name = picture(m, f"wheel {st} {inch}", art.wheel(st, 0.62, "GEARHEAD RADIAL" if dia > 50 else "GEARHEAD", txt))
        sgn = 1 if z >= 0 else -1
        face = z + sgn * wd * 0.52
        part = p.get("part") or w
        # everything the old dress put on this wheel goes (the picture draws it)
        m.pieces[:] = [q for q in m.pieces if not (q.get("part") == part and q["name"].startswith(w + " ") and
                                                  any(k in q["name"] for k in ("Face", "Window", "Slot", "Cap", "Cover Ring")))]
        d = disc(m, f"{w} Face", (x, y, face - sgn * 0.3), dia * 0.985, 1.0, n=24, region=GEAR, part=part)
        wear(d, name, UV_SIDE)


def soften(m):
    """Body side panels (painted outlines drawn in the side view): rounded rims and a crowned face, so doors, fenders
    and quarters read like pressed metal with soft seams (Model Creator outline edge / crown)."""
    for p in m.pieces:
        if p["shape"] != "Outline" or not p["paint"] or p["region"] != BODY:
            continue
        if any(abs(r) > 1 for r in p["rot"]):
            continue
        depth = p["size"][2]
        if depth < 3 or min(p["size"][0], p["size"][1]) < 12:
            continue
        p["edge"] = round(min(2.6, depth * 0.3), 2)
        p.setdefault("steps", 2)  # flares set their own (fewer triangles)
        p["crown"] = 16
        p["smooth"] = True


def pictures(m, g):
    make = make_of(m)
    grille_pictures(m, make)
    badge_pictures(m, make)
    lamp_pictures(m)
    plate_pictures(m)
    script_pictures(m, make)
    trim_pictures(m)
    wheel_pictures(m, g)


def dress(m, g):
    """Every touch above, in order (the ray casts see the body as it was before any detail went on)."""
    glass(m)
    grilles(m)
    body = Body(m)
    side_markers(m, body, g)
    handles(m, body, g)
    side_trim(m, body, g)
    rear = plate(m, body, False, g)
    plate(m, body, True, g)
    rear_badge(m, body, g, rear)
    pictures(m, g)
    soften(m)
    return m
