"""Holiday bolt-ons (holiday picks P1-P6) for every new car, truck, SUV and van: cheap add-ons the catalog sells all
year, placed on the car's own surfaces (roof, hood, grille, mirrors, rear window, tail) so they sit right on any body.

  P1 Reindeer Antlers (roof edges) and Reindeer Nose (grille)        P2 Roof String Lights and Grille Wreath
  P3 Pumpkin Hood Ornament, Mirror Bat Wings, Cobweb (rear window)   P4 Parade Flags (front fenders)
  P5 Bunny Ears (roof) and Bunny Tail (tail)                         P6 Cupid Hood Ornament and Heart Lights

The nose and the wreath share the grille, the two hood ornaments share the hood: each pair swaps (SWAPS in kit.py).
A part whose spot the car lacks (no grille, no rear window...) is left out. Called by kit.add_kit."""
import math

from parts import part_of, piece, piece_box, has, part_box, surface_y, surface_x, tris_of, raycast  # noqa: F401
from parts import BLACK, WHITE, CHROME, LIGHT, PLAIN, BODY  # noqa: F401

BROWN = (0.42, 0.27, 0.14)
NOSE_RED = (0.85, 0.06, 0.06)
PINE = (0.08, 0.36, 0.14)
BOW_RED = (0.80, 0.06, 0.10)
PUMPKIN = (0.92, 0.45, 0.06)
STEM = (0.25, 0.40, 0.12)
BAT = (0.07, 0.06, 0.08)
WEB = (0.92, 0.92, 0.94)
FLAG_RED = (0.72, 0.08, 0.12)
FLAG_BLUE = (0.10, 0.16, 0.45)
BUNNY = (0.96, 0.95, 0.93)
BUNNY_PINK = (0.96, 0.66, 0.74)
HEART_RED = (0.88, 0.10, 0.22)
GOLD = (0.86, 0.68, 0.22)
BULBS = [(0.95, 0.15, 0.12), (0.12, 0.75, 0.25), (0.20, 0.40, 0.95), (0.98, 0.80, 0.15)]

PARTS = ["Reindeer Antlers", "Reindeer Nose", "Roof String Lights", "Grille Wreath", "Pumpkin Hood Ornament",
         "Mirror Bat Wings", "Cobweb", "Parade Flags", "Bunny Ears", "Bunny Tail", "Cupid Hood Ornament", "Heart Lights"]
PRICES = {"Reindeer Antlers": (2, 15), "Reindeer Nose": (1, 6), "Roof String Lights": (3, 25), "Grille Wreath": (2, 14),
          "Pumpkin Hood Ornament": (2, 14), "Mirror Bat Wings": (2, 12), "Cobweb": (1, 6), "Parade Flags": (2, 16),
          "Bunny Ears": (2, 14), "Bunny Tail": (1, 8), "Cupid Hood Ornament": (2, 16), "Heart Lights": (3, 22)}
SWAPS = [("Reindeer Nose", ["Grille Wreath"]), ("Pumpkin Hood Ornament", ["Cupid Hood Ornament"])]
# the stock part each one clips onto: off with it (and back on after it)
ON = {"Reindeer Nose": "Grille", "Grille Wreath": "Grille", "Pumpkin Hood Ornament": "Hood", "Cupid Hood Ornament": "Hood",
      "Mirror Bat Wings": None, "Cobweb": "Rear Window", "Heart Lights": "Rear Window"}


_PART_MODE = [False]   # rigs: a stock part is found by its part name (their pieces have their own names)


def _has(m, name):
    return has(m, name) or (_PART_MODE[0] and any(part_of(p) == name for p in m.pieces))


def _body_names(m):
    """The car's own outside: pieces that are not kit add-ons (roof rack, light bar...) or glass-only trims."""
    skip = {"Roof Rack", "Light Bar", "CB Antenna", "Fuzzy Dice", "Rear Spoiler", "Roll Bar", "Hood Scoop", "Window Tint",
            "Tow Hitch", "Lift Kit"} | set(PARTS)
    return [p["name"] for p in m.pieces if part_of(p) not in skip and p["shape"] != "Tube"]


def _add(m, name, shape, pos, size, color, **kw):
    """m.add with every size at least 1 (the Model Creator's smallest)."""
    return m.add(name, shape, pos, tuple(max(1.0, v) for v in size), color, **kw)


def _tube(m, name, pts, thick, color, part, finish=PLAIN):
    lo = [min(q[i] for q in pts) for i in range(3)]
    hi = [max(q[i] for q in pts) for i in range(3)]
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    path = [[round(q[i] - c[i], 2) for i in range(3)] for q in pts]
    size = [max(1.0, hi[i] - lo[i] + thick) for i in range(3)]
    return m.add(name, "Tube", c, size, color, finish=finish, path=path, thick=round(thick, 2), smooth=True, part=part)


def _flat(m, name, pts, center, thick, color, part, rot=(0, 0, 0), finish=PLAIN):
    """A flat cut-out shape: pts (u, v) around (0, 0), u along x, v up, pushed out `thick` along z, then turned by rot."""
    us, vs = [q[0] for q in pts], [q[1] for q in pts]
    cu, cv = (min(us) + max(us)) / 2, (min(vs) + max(vs)) / 2
    local = [[round(u - cu, 2), round(v - cv, 2)] for u, v in pts]
    return m.add(name, "Outline", center, (max(1.0, max(us) - min(us)), max(1.0, max(vs) - min(vs)), max(1.0, thick)),
                 color=color, finish=finish, points=local, cuts=[], rot=rot, part=part)


def _heart_pts(r, n=28):
    out = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        out.append((x * r / 17, y * r / 17))
    return out[::-1] if _area(out) < 0 else out


def _area(pts):
    return sum(pts[i][0] * pts[(i + 1) % len(pts)][1] - pts[(i + 1) % len(pts)][0] * pts[i][1] for i in range(len(pts))) / 2


def _ccw(pts):
    return pts if _area(pts) > 0 else pts[::-1]


def _roof_y(m, body, x, z):
    y = surface_y(m, body, x, z)
    return y


# ---- P1 ----

def antlers(m, g, body):
    x0, x1, yt, half = g["roof"]
    x = x1 - min(16, (x1 - x0) * 0.22)
    # a beam sweeping up and back with three tines (side view: +x is the front)
    beam = [(0, 0), (2.2, 0), (2.6, 6), (1.8, 11), (5.2, 15.5), (3.8, 16.6), (0.6, 12.6), (-0.6, 15.6), (-2.8, 18.8),
            (-4.0, 17.8), (-2.4, 14.6), (-2.0, 10.2), (-5.6, 13.4), (-7.4, 12.6), (-2.4, 7.6), (-0.6, 4)]
    beam = _ccw([(u * 1.45, v * 1.45) for u, v in beam])
    made = 0
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * (half - 5)
        y = _roof_y(m, body, x, z)
        if y is None:
            continue
        _add(m, f"{side} Antler Clip", "Box", (x, y + 0.6, z), (5, 1.6, 3.2), BLACK, part="Reindeer Antlers", edge=0.5, steps=1)
        _flat(m, f"{side} Antler", beam, (x - 1.3, y + 1.2 + 13.6, z), 2.4, BROWN, "Reindeer Antlers")
        made += 1
    return made == 2


def nose(m, g, body):
    if not _has(m, "Grille"):
        return False
    lo, hi = part_box(m, "Grille")
    y, z = (lo[1] + hi[1]) / 2, 0.0
    x = surface_x(m, [p["name"] for p in m.pieces if part_of(p) == "Grille"], y, z)
    if x is None:
        x = hi[0]
    d = max(5.0, min(8.0, (hi[1] - lo[1]) * 0.45))
    _add(m, "Reindeer Nose Ball", "Ball", (x + d / 2 - 0.4, y, z), (d, d, d), NOSE_RED, part="Reindeer Nose", smooth=True)
    _add(m, "Reindeer Nose Clip", "Box", (x + 0.3, y, z), (1.2, 2.4, 2.4), BLACK, part="Reindeer Nose")
    return True


# ---- P2 ----

def roof_lights(m, g, body):
    x0, x1, yt, half = g["roof"]
    inset = 3.0
    xa, xb, zr = x0 + inset + 2, x1 - inset - 2, half - inset
    ring = []
    n_long, n_wide = max(7, round((xb - xa) / 16)), max(5, round(2 * zr / 16))   # a bulb about every 16 units
    for i in range(n_long + 1):
        ring.append((xb - (xb - xa) * i / n_long, zr))
    for i in range(1, n_wide + 1):
        ring.append((xa, zr - 2 * zr * i / n_wide))
    for i in range(1, n_long + 1):
        ring.append((xa + (xb - xa) * i / n_long, -zr))
    for i in range(1, n_wide):
        ring.append((xb, -zr + 2 * zr * i / n_wide))
    pts = []
    for x, z in ring:
        y = _roof_y(m, body, x, z)
        if y is None:
            return False
        pts.append((x, y + 0.7, z))
    _tube(m, "Light String Wire", pts + [pts[0]], 0.45, (0.10, 0.22, 0.10), "Roof String Lights")
    for i, (x, y, z) in enumerate(pts):
        _add(m, f"Light String Bulb {i + 1}", "Ball", (x, y + 1.5, z), (2.4, 3.0, 2.4), BULBS[i % 4], finish=LIGHT,
              part="Roof String Lights")
    return True


def wreath(m, g, body):
    if not _has(m, "Grille"):
        return False
    lo, hi = part_box(m, "Grille")
    y, z = (lo[1] + hi[1]) / 2, 0.0
    x = surface_x(m, [p["name"] for p in m.pieces if part_of(p) == "Grille"], y, z)
    if x is None:
        x = hi[0]
    r = max(5.0, min(9.0, (hi[1] - lo[1]) * 0.42))
    ring = []
    for i in range(17):
        a = 2 * math.pi * i / 16
        ring.append((x + 3.2, y + r * math.sin(a), z + r * math.cos(a)))
    _tube(m, "Wreath Ring", ring, 2.8, PINE, "Grille Wreath")
    for i in range(8):  # berries
        a = 2 * math.pi * (i + 0.5) / 8
        _add(m, f"Wreath Berry {i + 1}", "Ball", (x + 4.6, y + r * math.sin(a), z + r * math.cos(a)), (1.3, 1.3, 1.3), BOW_RED,
              part="Grille Wreath")
    for sz in (1, -1):
        _add(m, f"Wreath Bow {'Left' if sz > 0 else 'Right'}", "Box", (x + 4.4, y - r + 0.6, sz * 1.8), (1.2, 2.4, 3.4),
              BOW_RED, rot=(sz * 25, 0, 0), part="Grille Wreath", edge=0.5, steps=1)
    xc = surface_x(m, _body_names(m), y - r, 0)   # the clip reaches back to the grille below the ring
    xc = xc if xc is not None and xc < x + 4.0 else x
    _add(m, "Wreath Clip", "Box", ((xc + x + 3.2) / 2 - 0.2, y - r, 0), (x + 3.4 - xc, 2.0, 2.0), BLACK, part="Grille Wreath")
    _add(m, "Wreath Bow Knot", "Ball", (x + 4.7, y - r + 0.6, 0), (1.6, 1.6, 1.6), BOW_RED, part="Grille Wreath")
    return True


# ---- hood ornaments (P3, P6) ----

def _part_piece(m, name):
    """The piece called name, or (rigs) a box standing for every piece of the part; with the names to ray against."""
    if has(m, name):
        return piece(m, name), [name]
    lo, hi = part_box(m, name)
    return ({"pos": [(a + b) / 2 for a, b in zip(lo, hi)], "size": [b - a for a, b in zip(lo, hi)]},
            [p["name"] for p in m.pieces if part_of(p) == name])


def _hood_spot(m, body):
    if not _has(m, "Hood") or has(m, "Hood Ornament"):   # a semi's own chrome ornament keeps its spot
        return None
    h, names = _part_piece(m, "Hood")
    x = h["pos"][0] + h["size"][0] / 2 - min(14.0, h["size"][0] * 0.16)
    y = surface_y(m, names, x, 0)
    return None if y is None else (x, y)


def pumpkin(m, g, body):
    s = _hood_spot(m, body)
    if not s:
        return False
    x, y = s
    _add(m, "Pumpkin Base", "Round", (x, y + 0.5, 0), (5, 1, 5), BLACK, part="Pumpkin Hood Ornament")
    for i, (dz, w) in enumerate(((-2.2, 4.8), (2.2, 4.8), (0, 5.6))):
        _add(m, f"Pumpkin Lobe {i + 1}", "Ball", (x, y + 4.0, dz), (6.2, 6.4, w), PUMPKIN, part="Pumpkin Hood Ornament",
              smooth=True)
    _add(m, "Pumpkin Stem", "Round", (x, y + 7.8, 0), (1.2, 2.2, 1.2), STEM, part="Pumpkin Hood Ornament")
    fx = x + 3.05
    for sz in (1, -1):
        _add(m, f"Pumpkin Eye {'Left' if sz > 0 else 'Right'}", "Wedge", (fx, y + 5.0, sz * 1.3), (0.4, 1.2, 1.3), BLACK,
              rot=(0, 90, 0), part="Pumpkin Hood Ornament")
    _add(m, "Pumpkin Grin", "Box", (fx, y + 2.8, 0), (0.4, 0.8, 3.4), BLACK, part="Pumpkin Hood Ornament")
    return True


def cupid(m, g, body):
    s = _hood_spot(m, body)
    if not s:
        return False
    x, y = s
    _add(m, "Cupid Base", "Round", (x, y + 0.5, 0), (5, 1, 5), CHROME, part="Cupid Hood Ornament")
    _add(m, "Cupid Post", "Round", (x, y + 2.0, 0), (1, 3, 1), CHROME, part="Cupid Hood Ornament")
    # the heart faces forward: drawn in the side-view plane, turned a quarter about y
    _flat(m, "Cupid Heart", _heart_pts(4.2), (x, y + 7.2, 0), 1.6, HEART_RED, "Cupid Hood Ornament", rot=(0, 90, 0))
    _tube(m, "Cupid Arrow Shaft", [(x + 0.2, y + 5.0, -6.2), (x + 0.2, y + 9.2, 6.2)], 0.45, GOLD, "Cupid Hood Ornament")
    _add(m, "Cupid Arrow Head", "Wedge", (x + 0.2, y + 9.6, 6.6), (0.6, 1.6, 1.8), GOLD, rot=(0, 90, -34),
          part="Cupid Hood Ornament")
    return True


# ---- P3 ----

def bat_wings(m, g, body):
    made = 0
    wing = _ccw([(u * 1.6, v * 1.6) for u, v in [(0, 0), (6, 3.5), (9.5, 7.5), (8.6, 4.4), (11, 3.2), (9.4, 1.4), (11.4, -0.6), (8.2, -0.8), (7.4, -3.2),
                 (5.2, -1.2), (2.8, -2.6), (2.0, -0.6)]])
    for side, sz in (("Left", 1), ("Right", -1)):
        mn = f"{side} Mirror"
        if not _has(m, mn):
            continue
        lo, hi = piece_box(piece(m, mn)) if has(m, mn) else part_box(m, mn)
        y = (lo[1] + hi[1]) / 2
        zf = hi[2] if sz > 0 else lo[2]
        x = (lo[0] + hi[0]) / 2 - 1.0
        # the wing sticks out sideways and back from the mirror's outer end: drawn in the top view (x, z), turned
        pts = [(-u, v) for u, v in wing]
        _flat(m, f"{side} Bat Wing", _ccw(pts), (x - 7.0, y + 1.0, zf + sz * 7.0), 1.0, BAT, "Mirror Bat Wings",
              rot=(sz * 90, 0, 0))
        made += 1
    return made == 2


def _rear_glass(m):
    if not _has(m, "Rear Window"):
        return None
    names = [p["name"] for p in m.pieces if part_of(p) == "Rear Window"]
    lo, hi = part_box(m, "Rear Window")
    return names, lo, hi


def _on_glass(m, names, y, z, out=0.5):
    x = surface_x(m, names, y, z, front=False)
    return None if x is None else (x - out, y, z)


def cobweb(m, g, body):
    rg = _rear_glass(m)
    if not rg:
        return False
    names, lo, hi = rg
    hy, hz = hi[1] - lo[1], hi[2] - lo[2]
    yc, zc = hi[1] - hy * 0.2, lo[2] + hz * 0.2   # the web's corner, a little in from the glass edges
    span = min(hy * 0.55, hz * 0.30)
    anchor = _on_glass(m, names, yc, zc)
    if anchor is None:
        return False
    spokes = []
    for k, a in enumerate((-90, -60, -30, 0)):  # from straight down to straight across
        pts = []
        for t in (0.0, 0.34, 0.67, 1.0):
            r = span * t
            q = _on_glass(m, names, yc + r * math.sin(math.radians(a)), zc + r * math.cos(math.radians(a)))
            if q is None:
                return False
            pts.append(q)
        spokes.append(pts)
        _tube(m, f"Cobweb Spoke {k + 1}", pts, 0.35, WEB, "Cobweb")
    for j in (1, 2, 3):
        ring = [s[j] for s in spokes]
        sag = []
        for i in range(len(ring) - 1):  # threads sag a little between spokes
            a, b = ring[i], ring[i + 1]
            mid = _on_glass(m, names, (a[1] + b[1]) / 2 - 0.5, (a[2] + b[2]) / 2) or ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2)
            sag += [a, mid]
        sag.append(ring[-1])
        _tube(m, f"Cobweb Ring {j}", sag, 0.3, WEB, "Cobweb")
    sp = spokes[1][2]
    _add(m, "Cobweb Spider", "Ball", (sp[0] - 0.8, sp[1] - 1.2, sp[2]), (1.6, 1.8, 1.6), BAT, part="Cobweb")
    return True


def heart_lights(m, g, body):
    rg = _rear_glass(m)
    if not rg:
        return False
    names, lo, hi = rg
    y = hi[1] - (hi[1] - lo[1]) * 0.22
    zr = (hi[2] - lo[2]) * 0.30
    zc = (hi[2] + lo[2]) / 2
    pts = []
    n = 9
    for i in range(n):
        z = zc - zr + 2 * zr * i / (n - 1)
        dip = 2.2 * math.sin(math.pi * i / (n - 1))  # the string hangs in a shallow curve
        q = _on_glass(m, names, y - dip, z, out=0.7)
        if q is None:
            return False
        pts.append(q)
    _tube(m, "Heart Light Wire", pts, 0.35, (0.75, 0.75, 0.78), "Heart Lights")
    for i, (x, yy, z) in enumerate(pts):
        _flat(m, f"Heart Light {i + 1}", _heart_pts(3.4), (x - 0.6, yy - 2.0, z), 1.2,
              HEART_RED if i % 2 == 0 else (0.98, 0.55, 0.70), "Heart Lights", rot=(0, 90, 0), finish=LIGHT)
    return True


# ---- P4 ----

def parade_flags(m, g, body):
    if not _has(m, "Hood"):
        return False
    h, _ = _part_piece(m, "Hood")
    x = h["pos"][0] + h["size"][0] / 2 - 6
    made = 0
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * (h["size"][2] / 2 - 4)
        y = surface_y(m, body, x, z)
        if y is None:
            continue
        _add(m, f"{side} Flag Clip", "Box", (x, y + 0.5, z), (2.4, 1, 2.4), BLACK, part="Parade Flags")
        _add(m, f"{side} Flag Pole", "Round", (x, y + 11, z), (1, 21, 1), CHROME, part="Parade Flags")
        _add(m, f"{side} Flag Tip", "Ball", (x, y + 22, z), (1.8, 1.8, 1.8), (0.85, 0.70, 0.25), part="Parade Flags")
        # stars-and-stripes style: stripes trailing back from the pole, a blue corner by the top of the pole
        fx = x - 7.6
        for k in range(7):
            _add(m, f"{side} Flag Stripe {k + 1}", "Box", (fx, y + 20.4 - k * 1.3, z), (14.0, 1.3, 1.0),
                  FLAG_RED if k % 2 == 0 else WHITE, part="Parade Flags")
        _add(m, f"{side} Flag Corner", "Box", (x - 3.6, y + 18.4, z + sz * 0.3), (6.0, 5.2, 1.0), FLAG_BLUE, part="Parade Flags")
        made += 1
    return made == 2


# ---- P5 ----

def bunny_ears(m, g, body):
    x0, x1, yt, half = g["roof"]
    x = (x0 + x1) / 2 + (x1 - x0) * 0.12
    y = _roof_y(m, body, x, 0)
    if y is None:
        return False
    _add(m, "Bunny Ear Band", "Box", (x, y + 0.6, 0), (4, 1.2, 14), (0.95, 0.70, 0.78), part="Bunny Ears", edge=0.5, steps=1)
    for side, sz in (("Left", 1), ("Right", -1)):
        _add(m, f"{side} Bunny Ear", "Ball", (x, y + 10.0, sz * 4.4), (4.4, 19, 6.0), BUNNY, rot=(sz * 14, 0, 0), part="Bunny Ears",
              smooth=True)
        _add(m, f"{side} Bunny Ear Inside", "Ball", (x + 1.9, y + 10.4, sz * 4.6), (1.0, 14.5, 3.4), BUNNY_PINK,
              rot=(sz * 14, 0, 0), part="Bunny Ears", smooth=True)
    return True


def bunny_tail(m, g, body):
    if not _has(m, "Rear Bumper"):
        return False
    lo, hi = part_box(m, "Rear Bumper")
    y = hi[1] + 7
    z = (hi[2] + lo[2]) / 2 + (hi[2] - lo[2]) * 0.30  # off to one side, clear of the license plate
    x = surface_x(m, body, y, z, front=False)
    if x is None:
        return False
    _add(m, "Bunny Tail Puff", "Ball", (x - 2.8, y, z), (6.5, 6.5, 6.5), BUNNY, part="Bunny Tail", smooth=True)
    _add(m, "Bunny Tail Clip", "Box", (x - 0.2, y, z), (0.8, 2.4, 2.4), BLACK, part="Bunny Tail")
    return True


MAKERS = [("Reindeer Antlers", antlers), ("Reindeer Nose", nose), ("Roof String Lights", roof_lights),
          ("Grille Wreath", wreath), ("Pumpkin Hood Ornament", pumpkin), ("Mirror Bat Wings", bat_wings),
          ("Cobweb", cobweb), ("Parade Flags", parade_flags), ("Bunny Ears", bunny_ears), ("Bunny Tail", bunny_tail),
          ("Cupid Hood Ornament", cupid), ("Heart Lights", heart_lights)]


ROOF_PARTS = {"Reindeer Antlers", "Roof String Lights", "Bunny Ears"}
# what suits each kind of rig (rigkit): a camper has no grille, hood or mirrors of its own; a semi gets no bunny tail
RIG_PARTS = {
    "rig": ["Reindeer Antlers", "Reindeer Nose", "Roof String Lights", "Grille Wreath", "Pumpkin Hood Ornament",
            "Mirror Bat Wings", "Parade Flags", "Cupid Hood Ornament"],   # no bunny ears: the air horns stand there
    "rv": PARTS,
    "camper": ["Roof String Lights", "Cobweb", "Bunny Tail", "Heart Lights"],
}


SHELLS = {None, "Shell", "Upper Shell", "Pop-top", "Pop-up Roof", "Roof Panels", "Top Section"}


def _has_part(m, name):
    return any(part_of(p) == name for p in m.pieces)


def rig_roof(m, kind):
    """g["roof"] (x0, x1, top y, half width) for a rig: a semi's cab roof behind the windshield, else the coach roof
    (the shell's flat top, found by rays, so a rounded Airstream or a pop-top works too)."""
    names = [p["name"] for p in m.pieces if part_of(p) in SHELLS and p.get("region", BODY) == BODY and p["shape"] != "Tube"]
    if not names:
        return None
    if kind == "rig":
        if not _has_part(m, "Windshield"):
            return None
        lo, hi = part_box(m, "Windshield")
        x1 = lo[0] - 3
        yt = surface_y(m, names, x1 - 8, 0)
        if yt is None:
            return None
        x0 = x1 - 8
        while x0 > x1 - 60 and (surface_y(m, names, x0 - 4, 0) or -1e9) < yt + 4 and (surface_y(m, names, x0 - 4, 0) or -1e9) > yt - 6:
            x0 -= 4
        return (x0, x1, yt, (hi[2] - lo[2]) / 2 - 4)
    lo = [min(piece_box(p)[0][i] for p in m.pieces if p["name"] in names) for i in range(3)]
    hi = [max(piece_box(p)[1][i] for p in m.pieces if p["name"] in names) for i in range(3)]
    xs = [lo[0] + (hi[0] - lo[0]) * i / 40 for i in range(41)]
    ys = [surface_y(m, names, x, 0) for x in xs]
    top = max(y for y in ys if y is not None)
    flat = [x for x, y in zip(xs, ys) if y is not None and y >= top - 6]
    x0, x1 = min(flat), max(flat)
    xm = (x0 + x1) / 2
    half = 0
    for i in range(1, 60):
        z = hi[2] * i / 60
        y = surface_y(m, names, xm, z)
        if y is None or y < top - 8:
            break
        half = z
    if half < 12 or x1 - x0 < 30:
        return None
    return (x0 + 4, x1 - 4, top, half - 3)


def add_holiday(m, g, only=None, by_part=False):
    """Adds every holiday bolt-on this car has a spot for (of `only`, if given); returns the names added.
    by_part: find stock parts by part name, not piece name (rigs)."""
    if g.get("holiday") is False:
        return []
    _PART_MODE[0] = by_part
    body = _body_names(m)
    added = []
    for name, fn in MAKERS:
        if (only is not None and name not in only) or (name in ROOF_PARTS and not g.get("roof")):
            continue
        before = len(m.pieces)
        ok = fn(m, g, body)
        if not ok:  # a half-made part (one side found, the other not): take it back out
            del m.pieces[before:]
            continue
        added.append(name)
    _PART_MODE[0] = False
    return added
