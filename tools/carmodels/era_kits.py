"""Full-range pass, K2 (2026-12-14): era looks for every new car, so a 2005 sedan can wear a 50s or 70s look as a
special request. 50s custom: Fender Skirts, Lake Pipes, Continental Kit. 70s muscle: Rear Window Louvers, Hood Pins.
80s: Ground Effects (rocker skirts and a front lip). 2000s tuner: Underglow Kit and Clear Tail Lights (a copy of the
stock tail lights, tuner.SWAP_COPIES). Bolt-ons with no stock part; the rocker pieces (Lake Pipes, Ground Effects,
Side Pipes) share one spot (ROCKER, one mutex bit in kit.add_rules). Looks parts: a few clear steps, nothing silly."""
import numpy as np
from parts import *  # noqa: F401,F403
from parts import BLACK, CHROME, DARK, LIGHT, BODY, GEAR, ARCH  # noqa: E402

PRICES = {"Fender Skirts": (15, 140), "Lake Pipes": (40, 320), "Continental Kit": (50, 380),
          "Rear Window Louvers": (25, 190), "Hood Pins": (5, 40), "Ground Effects": (45, 360), "Underglow Kit": (20, 180)}
CUSTOM = set(PRICES)
ERAS = {"50s": ["Fender Skirts", "Lake Pipes", "Continental Kit"], "70s": ["Rear Window Louvers", "Hood Pins"],
        "80s": ["Ground Effects"], "2000s": ["Underglow Kit", "Clear Tail Lights"]}
ROCKER = ["Lake Pipes", "Ground Effects", "Side Pipes"]
REAR_WHEELS = ["Left Rear Wheel", "Right Rear Wheel"]
NEON = (0.20, 0.85, 1.0)


def _body_tris(m):
    T = [piece_tris(p) for p in m.pieces if p.get("paint") and p.get("region", BODY) == BODY]
    T = [t for t in T if len(t)]
    return np.concatenate(T) if T else None


def side_z(m, T, x, y):
    """The body's left (+z) side surface at (x, y) (None: no body there)."""
    if T is None:
        return None
    t = raycast(T, (x, y, 400.0), (0, 0, -1))
    return None if t is None else 400.0 - t


def fender_skirts(m, g, T):
    R, axr = g["R"], g["axr"]
    x0, x1 = axr - R - 1, axr + R + 1
    yb = g["ys"]
    yt = G + 2 * R + 1
    # the body around the arch (in front of it, behind it, over it): the skirt closes the opening flush with it
    zs = [side_z(m, T, x, y) for x, y in ((x0 - ARCH, yb + 6), (x1 + ARCH, yb + 6), (axr, yt + ARCH * 0.6))]
    zs = [z for z in zs if z is not None]
    if len(zs) < 2 or max(zs) - min(zs) > 8:
        return False
    z = max(zs) + 0.4
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Fender Skirt", "Box", (axr, (yb + yt) / 2, sz * z), (x1 - x0, yt - yb, 1.2), (0.6, 0.6, 0.6), paint=True,
              part="Fender Skirts", edge=0.5, steps=1, smooth=True)
        m.add(f"{side} Fender Skirt Trim", "Box", (axr, yb + 0.8, sz * (z + 0.5)), (x1 - x0, 1.2, 0.5), CHROME,
              part="Fender Skirts")
    return True


def _rocker(g):
    return g["axr"] + g["R"] + ARCH + 3, g["axf"] - g["R"] - ARCH - 3


def lake_pipes(m, g, T):
    x0, x1 = _rocker(g)
    y = g["ys"] - 1.5
    z = side_z(m, T, (x0 + x1) / 2, g["ys"] + 2)
    if z is None or x1 - x0 < 30:
        return False
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Lake Pipe", "Round", ((x0 + x1) / 2, y, sz * (z + 1.6)), (4, x1 - x0, 4), CHROME, region=GEAR,
              rot=(0, 0, 90), part="Lake Pipes", smooth=True)
        m.add(f"{side} Lake Pipe Cap", "Round", (x0 - 0.4, y, sz * (z + 1.6)), (4.6, 1.2, 4.6), CHROME, region=GEAR,
              rot=(0, 0, 90), part="Lake Pipes")
        for i, x in enumerate((x0 + 6, x1 - 6)):
            m.add(f"{side} Lake Pipe Hanger {i + 1}", "Box", (x, y + 2.6, sz * (z + 0.6)), (2.4, 3, 2.4), DARK, region=GEAR,
                  part="Lake Pipes")
    return True


def continental(m, g, T):
    if not has(m, "Rear Bumper") and not any(part_of(p) == "Rear Bumper" for p in m.pieces):
        return False
    lo, hi = part_box(m, "Rear Bumper")
    names = [p["name"] for p in m.pieces if part_of(p) == "Rear Bumper"]
    yb = hi[1] - 2.0
    xs = surface_x(m, names, yb, 0.0, front=False)   # the bumper's back face, where the bracket bolts on
    if xs is None:
        return False
    r = g["R"] * 0.85
    x = xs - 7.5
    y = hi[1] + r - 1
    m.add("Continental Tire", "Round", (x, y, 0), (2 * r, 6, 2 * r), BLACK, finish=TREAD, rot=(0, 0, 90),
          part="Continental Kit", smooth=True)
    m.add("Continental Cover", "Round", (x - 3.3, y, 0), (2 * r * 0.82, 1.2, 2 * r * 0.82), (0.6, 0.6, 0.6), paint=True,
          rot=(0, 0, 90), part="Continental Kit", smooth=True)
    m.add("Continental Ring", "Round", (x - 3.6, y, 0), (2 * r * 0.88, 0.6, 2 * r * 0.88), CHROME, rot=(0, 0, 90),
          part="Continental Kit")
    m.add("Continental Bracket", "Box", (xs - 2.5, yb, 0), (6, 3, 10), CHROME, part="Continental Kit")
    m.add("Continental Post", "Box", (x + 2.5, (yb + y) / 2, 0), (3, y - yb, 4), CHROME, part="Continental Kit")
    return True


def louvers(m, g, T):
    if not any(part_of(p) == "Rear Window" for p in m.pieces):
        return False
    names = [p["name"] for p in m.pieces if part_of(p) == "Rear Window"]
    lo, hi = part_box(m, "Rear Window")
    if hi[1] - lo[1] > 1.3 * (hi[0] - lo[0]):   # an upright back window (wagons, SUVs): no louvers
        return False
    w = (hi[2] - lo[2]) * 0.86
    n = 7
    made = 0
    for i in range(n):
        x = lo[0] + (hi[0] - lo[0]) * (0.1 + 0.8 * i / (n - 1))
        y = surface_y(m, names, x, 0)
        if y is None:
            continue
        m.add(f"Rear Louver Slat {i + 1}", "Box", (x, y + 1.0, 0), (2.2, 0.6, w), BLACK, part="Rear Window Louvers")
        made += 1
    if made < 4:
        return False
    xs = [lo[0] + (hi[0] - lo[0]) * f for f in (0.1, 0.9)]
    ys = [surface_y(m, names, x, 0) or hi[1] for x in xs]
    import math
    ang = math.degrees(math.atan2(ys[1] - ys[0], xs[1] - xs[0]))
    ln = math.hypot(xs[1] - xs[0], ys[1] - ys[0])
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Louver Rail", "Box", ((xs[0] + xs[1]) / 2, (ys[0] + ys[1]) / 2 + 1.0, sz * w / 2), (ln, 1.2, 1.6), BLACK,
              rot=(0, 0, ang), part="Rear Window Louvers")
    return True


def hood_pins(m, g, T):
    if not any(part_of(p) == "Hood" for p in m.pieces):
        return False
    names = [p["name"] for p in m.pieces if part_of(p) == "Hood"]
    lo, hi = part_box(m, "Hood")
    z = (hi[2] - lo[2]) / 2 - 9
    for side, sz in (("Left", 1), ("Right", -1)):
        for back in (6, 9, 12, 16):
            y = surface_y(m, names, hi[0] - back, sz * z)
            if y is not None:
                break
        if y is None:
            return False
        m.add(f"{side} Hood Pin Plate", "Round", (hi[0] - back, y + 0.15, sz * z), (3.2, 0.3, 3.2), CHROME, part="Hood Pins")
        m.add(f"{side} Hood Pin", "Round", (hi[0] - back, y + 1.0, sz * z), (0.8, 1.8, 0.8), CHROME, part="Hood Pins")
        m.add(f"{side} Hood Pin Clip", "Box", (hi[0] - back - 1.6, y + 0.5, sz * z), (2.6, 0.4, 0.8), CHROME, part="Hood Pins")
    return True


def ground_effects(m, g, T):
    x0, x1 = _rocker(g)
    yb = g["ys"]
    zs = [side_z(m, T, x, yb + 2) for x in (x0, (x0 + x1) / 2, x1)]
    if any(z is None for z in zs) or x1 - x0 < 30:
        return False
    z = max(zs) + 0.3
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Side Skirt", "Box", ((x0 + x1) / 2, yb + 1.5, sz * z), (x1 - x0 + 8, 7, 2.4), (0.6, 0.6, 0.6),
              paint=True, part="Ground Effects", edge=1, steps=1, smooth=True)
    if any(part_of(p) == "Front Bumper" for p in m.pieces):
        lo, hi = part_box(m, "Front Bumper")
        m.add("Front Lip", "Box", (hi[0] - 3, lo[1] - 0.8, 0), (8, 2, (hi[2] - lo[2]) * 0.8), (0.6, 0.6, 0.6), paint=True,
              part="Ground Effects", edge=0.8, steps=1, smooth=True)
    return True


def underglow(m, g, T):
    x0, x1 = _rocker(g)
    zs = [side_z(m, T, (x0 + x1) / 2, g["ys"] + 2)]
    if zs[0] is None:
        return False
    y = g["ys"] - 1.2
    z = zs[0] - 6
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Neon Tube", "Round", ((x0 + x1) / 2, y, sz * z), (1.6, x1 - x0 - 4, 1.6), NEON, finish=LIGHT,
              region=GEAR, rot=(0, 0, 90), part="Underglow Kit")
        for i, x in enumerate((x0 + 4, x1 - 4)):
            m.add(f"{side} Neon Clip {i + 1}", "Box", (x, y + 1.0, sz * z), (1.6, 1.2, 2.4), BLACK, region=GEAR,
                  part="Underglow Kit")
    return True


MAKERS = [("Fender Skirts", fender_skirts), ("Lake Pipes", lake_pipes), ("Continental Kit", continental),
          ("Rear Window Louvers", louvers), ("Hood Pins", hood_pins), ("Ground Effects", ground_effects),
          ("Underglow Kit", underglow)]


def add(m, g, d=None):
    """Adds the era bolt-ons that fit this car; returns their names."""
    if g.get("era") is False:
        return []
    kind = g.get("kind", "car")
    T = _body_tris(m)
    made = []
    for name, fn in MAKERS:
        if has(m, name) or any(part_of(p) == name for p in m.pieces):
            continue
        if name in ("Fender Skirts", "Lake Pipes", "Continental Kit", "Rear Window Louvers") and kind != "car":
            continue   # trucks and SUVs: the rocker and tuner looks only
        if name == "Lake Pipes" and any(part_of(p) == "Side Pipes" for p in m.pieces):
            continue
        before = len(m.pieces)
        if not fn(m, g, T):
            del m.pieces[before:]
            continue
        made.append(name)
    return made


def bolts(m, part, face, box):
    if part == "Fender Skirts":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Fender Skirt"])
            out += face(lo, hi, 2, 1 if side == "Left" else -1, [(0.15, 0.75), (0.85, 0.75)], inset=0.3)
        return out
    if part == "Lake Pipes":
        out = []
        for side in ("Left", "Right"):
            for i in (1, 2):
                lo, hi = box([f"{side} Lake Pipe Hanger {i}"])
                out += face(lo, hi, 1, -1, [(0.5, 0.5)], inset=0.3)
        return out
    if part == "Continental Kit":
        lo, hi = box(["Continental Bracket"])
        return face(lo, hi, 1, 1, [(0.25, 0.3), (0.25, 0.7), (0.75, 0.3), (0.75, 0.7)], inset=0.3)
    if part == "Rear Window Louvers":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Louver Rail"])
            out += face(lo, hi, 1, 1, [(0.5, 0.1), (0.5, 0.9)], inset=0.3)
        return out
    if part == "Hood Pins":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Hood Pin Plate"])
            out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.1)
        return out
    if part == "Ground Effects":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Side Skirt"])
            out += face(lo, hi, 1, -1, [(0.5, 0.1), (0.5, 0.5), (0.5, 0.9)], inset=0.5)
        return out
    if part == "Underglow Kit":
        out = []
        for side in ("Left", "Right"):
            for i in (1, 2):
                lo, hi = box([f"{side} Neon Clip {i}"])
                out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.2)
        return out
    return None


def deps(dep):
    for w in REAR_WHEELS:   # the skirts hide the rear wheels: off first
        for ww in (w, w.replace(" Wheel", " Sport Wheel")):
            dep(ww, "remove", ["Fender Skirts"])
    for b in ("Rear Bumper", "Rear Chrome Bumper", "Rear Carbon Bumper"):
        dep(b, "remove", ["Continental Kit"])
        dep("Continental Kit", "attach", [b])
    for h in ("Hood", "Hood Scoop"):
        dep(h, "remove", ["Hood Pins"])
        dep("Hood Pins", "attach", [h])
    for b in ("Front Bumper", "Front Chrome Bumper", "Front Carbon Bumper"):
        dep(b, "remove", ["Ground Effects"])
    dep("Rear Window", "remove", ["Rear Window Louvers"])
    dep("Window Tint", "remove", ["Rear Window Louvers"])
    dep("Exhaust Pipe", "remove", ["Lake Pipes"])
