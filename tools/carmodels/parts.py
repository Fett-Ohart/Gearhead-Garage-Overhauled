"""Helpers to write model-creator files (userdata/models/*.json) from code.

Units are the game's: x along the car (+x = front), y up (ground at -41.15), z across (+z = the car's left).
Shapes, sizes and rotations mean exactly what they mean in the model creator (src/modeler.cpp).
"""
import json

G = -41.15  # ground

BLACK = (0.09, 0.09, 0.10)
DARK = (0.30, 0.30, 0.32)
GREY = (0.55, 0.55, 0.58)
CHROME = (0.85, 0.85, 0.88)
WHITE = (0.95, 0.95, 0.95)
RED = (0.75, 0.12, 0.10)
AMBER = (0.95, 0.50, 0.10)
GLASS = (0.55, 0.75, 0.85)
TAN = (0.55, 0.38, 0.22)
HUB = (0.70, 0.70, 0.70)  # the model creator's default wheel colour: drawn as a light chrome hub

PLAIN, GRILLE, LIGHT, TREAD, GLASSF = 0, 1, 2, 3, 4
ENGINE, BODY, GEAR = 1, 2, 3


class Model:
    def __init__(self, name):
        self.name = name
        self.pieces = []
        self.trims = []  # Model Creator 2 trims: names; pieces with only=[...] are in those trims alone
        self.rules = {}  # part name -> {custom, cost, bolts, attach, remove, mutex} (MAKE CAR's part setup)

    def add(self, name, shape, pos, size, color=GREY, paint=False, finish=PLAIN, region=BODY, special=0, rot=(0, 0, 0),
            **extra):
        """extra: Model Creator 2 fields: edge (rounded box edges), smooth, part (group into one car part),
        points/cuts (outline), sections (shell), only (trims)."""
        assert name not in {p["name"] for p in self.pieces}, name
        assert all(s >= 1 for s in size), (name, size)
        p = {"name": name, "shape": shape, "region": region,
             "pos": [round(v, 2) for v in pos], "rot": [round(v, 2) for v in rot],
             "size": [round(v, 2) for v in size], "color": list(color), "paint": paint,
             "finish": finish, "special": special}
        p.update(extra)
        self.pieces.append(p)
        return p

    def outline(self, name, pts, z0, z1, cuts=(), **kw):
        """An outline piece: pts are (x, y) in the car's side view (counter-clockwise), pushed out from z0 to z1;
        cuts are round cut-outs (x, y, radius) in the same view, e.g. wheel arches."""
        xs, ys_ = [q[0] for q in pts], [q[1] for q in pts]
        cx, cy = (min(xs) + max(xs)) / 2, (min(ys_) + max(ys_)) / 2
        local = [[round(x - cx, 2), round(y - cy, 2)] for x, y in pts]
        lc = [[round(x - cx, 2), round(y - cy, 2), round(r, 2)] for x, y, r in cuts]
        return self.add(name, "Outline", (cx, cy, (z0 + z1) / 2), (max(xs) - min(xs), max(ys_) - min(ys_), abs(z1 - z0)),
                        points=local, cuts=lc, **kw)

    def outline_pair(self, name, pts, za, zb, cuts=(), **kw):
        self.outline("Left " + name, pts, za, zb, cuts, **kw)
        self.outline("Right " + name, pts, -zb, -za, cuts, **kw)

    def span(self, name, shape, x0, x1, y0, y1, z0, z1, **kw):
        """A piece filling the box x0..x1, y0..y1, z0..z1 (shape's own axes)."""
        self.add(name, shape, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                 (abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)), **kw)

    def pair(self, name, shape, x0, x1, y0, y1, za, zb, **kw):
        """Left (+z) and right (-z) copies: za..zb are the left one's z (both positive)."""
        rot = kw.pop("rot", (0, 0, 0))
        self.span("Left " + name, shape, x0, x1, y0, y1, za, zb, rot=rot, **kw)
        self.span("Right " + name, shape, x0, x1, y0, y1, -zb, -za, rot=(-rot[0], -rot[1], rot[2]), **kw)

    def pair_at(self, name, shape, pos, size, **kw):
        rot = kw.pop("rot", (0, 0, 0))
        self.add("Left " + name, shape, pos, size, rot=rot, **kw)
        self.add("Right " + name, shape, (pos[0], pos[1], -pos[2]), size, rot=(-rot[0], -rot[1], rot[2]), **kw)

    # -- common groups --
    def wheels(self, xf, xr, z, dia, width, hub=HUB, rear_dual=False):
        y = G + dia / 2
        for side, sz in (("Left", 1), ("Right", -1)):
            for where, x in (("Front", xf), ("Rear", xr)):
                self.add(f"{side} {where} Wheel", "Wheel", (x, y, sz * z), (dia, dia, width), color=hub, region=GEAR)

    def drivetrain(self, x_engine, y_floor, x_rear_axle, z_exhaust, x_cab, y_seat, z_seat, rwd=True, scale=1.0, x_tail=None):
        """Engine bay, exhaust and interior, the same parts the official cars have, plus the water pump, spark plug
        wires and exhaust manifolds. Returns where things went (for the parts kit)."""
        s = scale
        e = x_engine
        b = y_floor
        self.add("Engine Block", "Box", (e, b + 20 * s, 0), (64 * s, 38 * s, 44 * s), DARK, region=ENGINE, special=1)
        self.pair_at("Cylinder Head", "Box", (e, b + 44 * s, 17 * s), (60 * s, 10 * s, 16 * s), color=RED, region=ENGINE)
        self.add("Air Filter", "Round", (e, b + 55 * s, 0), (36 * s, 9 * s, 36 * s), CHROME, region=ENGINE)
        self.add("Fan", "Wheel", (e + 40 * s, b + 22 * s, 0), (32 * s, 32 * s, 4), DARK, region=ENGINE, special=3, rot=(0, 90, 0))
        self.add("Starter", "Round", (e - 20 * s, b + 6 * s, 28 * s), (11 * s, 24 * s, 11 * s), DARK, region=ENGINE, special=2, rot=(0, 0, 90))
        self.add("Alternator", "Round", (e + 30 * s, b + 38 * s, -24 * s), (14 * s, 12 * s, 14 * s), GREY, region=ENGINE, rot=(0, 0, 90))
        self.add("Radiator", "Box", (e + 52 * s, b + 24 * s, 0), (5, 40 * s, 66 * s), DARK, finish=GRILLE, region=ENGINE)
        # on the radiator support, behind the radiator on the left (clear of the fan)
        self.add("Battery", "Box", (e + 43 * s - 2.5, b + 36 * s, 27.5 * s), (18 * s, 15 * s, 15 * s), BLACK, region=ENGINE)
        # behind the fan on the front of the block
        lp = max(1.5, min(5.0, 8 * s - 2.6))
        self.add("Water Pump", "Round", (e + 32 * s + lp / 2, b + 15 * s, 0), (12 * s, lp, 12 * s), GREY, region=ENGINE, rot=(0, 0, 90))
        # down the outside of each head, joined by a loom along the top
        for side, sz in (("Left", 1), ("Right", -1)):
            zo = sz * (25 * s + 0.8)
            for i, xx in enumerate((-18, 0, 18)):
                self.add(f"{side} Plug Wire {i + 1}", "Box", (e + xx * s, b + 44 * s, zo), (1.6, 8 * s, 1.6), (0.15, 0.30, 0.85),
                         region=ENGINE, part="Spark Plug Wires")
            self.add(f"{side} Plug Wire Loom", "Box", (e, b + 48 * s + 0.8, zo), (40 * s, 1.6, 1.6), (0.15, 0.30, 0.85),
                     region=ENGINE, part="Spark Plug Wires")
            self.add(f"{side} Exhaust Manifold", "Box", (e - 2 * s, b + 30 * s, sz * (22 * s + 3)), (42 * s, 8 * s, 6), (0.40, 0.30, 0.25),
                     region=ENGINE, part="Exhaust Manifold")
        rear_axle = None
        if rwd:
            length = e - 32 * s - x_rear_axle
            self.add("Driveshaft", "Round", ((e - 32 * s + x_rear_axle) / 2, b + 4, 0), (6, length, 6), DARK, region=GEAR, rot=(0, 0, 90))
            self.add("Rear Axle", "Round", (x_rear_axle, b + 4, 0), (12, 2 * z_exhaust + 20, 12), DARK, region=GEAR, rot=(90, 0, 0))
        # pipe from the engine to the muffler (ahead of the rear axle), tail pipe to just past the back of the car
        xm = x_rear_axle + 38
        tail = (x_rear_axle - 60) if x_tail is None else x_tail - 3
        self.add("Exhaust Pipe", "Round", ((e - 30 * s + xm + 22) / 2, b - 2, -z_exhaust), (5, e - 30 * s - xm - 22, 5), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Muffler", "Round", (xm, b - 2, -z_exhaust), (13, 44, 13), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Tail Pipe", "Round", ((xm - 22 + tail) / 2, b - 2, -z_exhaust), (5, xm - 22 - tail, 5), CHROME, region=GEAR,
                 rot=(0, 0, 90), part="Muffler")
        self.pair_at("Seat", "Box", (x_cab, y_seat, z_seat), (34, 9, 32), color=TAN, part="Seats")
        self.pair_at("Seat Back", "Box", (x_cab - 18, y_seat + 18, z_seat), (7, 32, 32), color=TAN, rot=(0, 0, 10), part="Seats")
        self.add("Steering Wheel", "Wheel", (x_cab + 34, y_seat + 26, z_seat), (24, 24, 3), BLACK, rot=(0, 90, -30))
        return dict(e=e, b=b, s=s, xm=xm, tail=tail, z_exhaust=z_exhaust, x_cab=x_cab, y_seat=y_seat, z_seat=z_seat, rwd=rwd,
                    x_rear_axle=x_rear_axle)

    def save(self, path):
        doc = {"format": 1, "name": self.name, "pieces": self.pieces, "car": "", "blueprint_side": "", "blueprint_top": ""}
        if self.trims:
            doc.update({"trims": self.trims, "trim_cars": [""] * len(self.trims), "trim": -1})
        if self.rules:
            doc["rules"] = self.rules
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc


import math


ARCH = 10  # Model Creator 2 cars: fenders reach this far past the wheel on each side, with a round arch cut out


def corner_box(x0, x1, y0, y1, c=4.0):
    """A rectangle outline with extra points c from each corner, so smoothing rounds only the corners (a small
    radius) instead of turning the whole panel into a bubble."""
    c = min(c, (x1 - x0) / 4, (y1 - y0) / 4)
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0), (x1, y0 + c), (x1, y1 - c), (x1, y1), (x1 - c, y1), (x0 + c, y1), (x0, y1),
            (x0, y1 - c), (x0, y0 + c), (x0, y0)]


def arch_panel(m, name, x0, x1, y0, y1, ax, R, za, zb, gap=3, **kw):
    """A side panel (pair) from x0..x1, y0..y1 with a wheel arch round the wheel at ax."""
    m.outline_pair(name, corner_box(x0, x1, y0, y1), za, zb, cuts=[(ax, G + R, R + gap)], paint=True, smooth=True, **kw)


def lower_body(m, *, xf, xr, axf, axr, R, tw, W, ys, yb, doors, front_top=None, rear_top=None, core_name="Body"):
    """Body below the belt line: a narrow core between the wheels, full-width front and rear ends, and side panels:
    fenders and rear quarters with round wheel arches, doors between them. Returns the wheels' z.
    The doors should run from axr + R + ARCH to axf - R - ARCH."""
    s = tw + 4
    ft = yb if front_top is None else front_top
    rt = yb if rear_top is None else rear_top
    hw = W / 2
    arch_f0, arch_f1 = axf - R - ARCH, axf + R + ARCH
    arch_r0, arch_r1 = axr - R - ARCH, axr + R + ARCH
    m.span(core_name, "Box", arch_r0, arch_f1, ys, yb, -(hw - s), hw - s, paint=True, edge=2, smooth=True)
    m.span("Front End", "Box", arch_f1, xf, ys, ft, -hw, hw, paint=True, edge=6, smooth=True)
    m.span("Rear End", "Box", xr, arch_r0, ys, rt, -hw, hw, paint=True, edge=6, smooth=True)
    arch_panel(m, "Front Fender", arch_f0, arch_f1, ys, ft, axf, R, hw - s, hw)
    arch_panel(m, "Rear Quarter Panel", arch_r0, arch_r1, ys, rt, axr, R, hw - s, hw)
    for name, x0, x1 in doors:
        m.pair(name, "Box", x0, x1, ys, yb, hw - s, hw, paint=True, edge=2, smooth=True)
    return hw - s / 2


def modernize(m):
    """Model Creator 2 finish on a whole model: rounded edges on boxes (bigger on paint), smooth shading, wheels
    smooth, and the usual groups made one part (grille bars with their grille, seat backs with their seats)."""
    for p in m.pieces:
        if p["shape"] == "Box" and "edge" not in p:
            least = min(p["size"])
            want = 3.0 if p["paint"] else 1.0
            e = min(want, least / 2 - 0.05)
            if e >= 0.4:
                p["edge"] = round(e, 2)
                p["smooth"] = True
        if p["shape"] == "Box" and p.get("edge", 0) > 0 and "steps" not in p:
            # rounding steps where they are seen: small or hidden pieces get a chamfer (smooth shading rounds it),
            # body panels 2 steps, only big curves 3 (each step costs triangles on every edge and corner)
            e, least = p["edge"], min(p["size"])
            if p["region"] != BODY or least < 5 or e < 1.6:
                p["steps"] = 1
            elif p["paint"] and e >= 2.5:
                p["steps"] = 3
            else:
                p["steps"] = 2
        if p["shape"] in ("Wheel", "Round", "Ball"):
            p["smooth"] = True
        n = p["name"]
        if n.startswith("Grille ") and "part" not in p and n != "Grille Badge":
            p["part"] = "Grille"
        if n.endswith("Seat Back") and "part" not in p:
            p["part"] = n[: -len(" Back")]
    if any(p["name"] == "Grille" for p in m.pieces):
        for p in m.pieces:
            if p["name"] == "Grille":
                p["part"] = "Grille"


def door_handles(m, doors, y, z, color=CHROME):
    """Small handles near the back edge of each door (pairs)."""
    for name, x0, x1 in doors:
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} {name} Handle", "Box", (x0 + 9, y, sz * (z + 0.8)), (9, 2.5, 1.6), color=color, edge=0.7,
                  smooth=True, part=f"{side} {name}")


def wipers(m, xa, y, hz):
    for i, zz in enumerate((hz * 0.45, -hz * 0.15)):
        m.add(f"Wiper {i + 1}", "Box", (xa - 6, y + 1.2, zz), (3, 1.2, hz * 0.8), color=BLACK, rot=(0, 12, 0), part="Wipers")


def slope_bar(m, name, xa, ya, xb, yb, z, thick=4, depth=3, **kw):
    """A bar from (xa, ya) to (xb, yb) at side z, as a pair (left at +z)."""
    dx, dy = xb - xa, yb - ya
    ang = math.degrees(math.atan2(dy, dx))
    length = math.hypot(dx, dy)
    m.pair_at(name, "Box", ((xa + xb) / 2, (ya + yb) / 2, z), (length, thick, depth), rot=(0, 0, ang), **kw)


def greenhouse(m, *, xa, xrf, xrr, xc, yb, yr, Wc, b_pillars=(), pillar_color=None, roof_color=None, roof_t=4):
    """Glass cabin over the belt line: windshield (sloping from xrf back at the roof to xa at the belt),
    side windows, rear window (xrr at the roof down to xc at the belt), roof and pillars."""
    top = yr - roof_t
    hz = Wc / 2
    pk = {"paint": True} if pillar_color is None else {"color": pillar_color}
    rk = {"paint": True} if roof_color is None else {"color": roof_color}
    m.span("Windshield", "Wedge", xrf, xa, yb, top, -hz, hz, color=GLASS, finish=GLASSF)
    m.span("Side Windows", "Box", xrr, xrf, yb, top, -hz, hz, color=GLASS, finish=GLASSF)
    if xrr - xc > 1:
        m.span("Rear Window", "Wedge", xc, xrr, yb, top, -hz, hz, color=GLASS, finish=GLASSF, rot=(0, 180, 0))
    m.span("Roof", "Box", xrr - 1, xrf + 1, top, yr, -(hz + 1), hz + 1, **rk)
    slope_bar(m, "A Pillar", xrf, top, xa, yb, hz, **pk)
    if xrr - xc > 1:
        slope_bar(m, "C Pillar", xc, yb, xrr, top, hz, **pk)
    else:
        m.pair("C Pillar", "Box", xrr, xrr + 5, yb, top, hz - 1, hz + 1, **pk)
    for i, x in enumerate(b_pillars):
        nm = "B Pillar" if i == 0 else f"{'CDEF'[i - 1]} Post"
        m.pair(nm, "Box", x - 2.5, x + 2.5, yb, top, hz - 1, hz + 1, **pk)


def flare(m, name, ax, R, y_top, z0, z1, color=BLACK):
    """A boxy fender flare over a wheel: flat top and two slanted ends (pairs)."""
    a = R * 0.55
    m.pair(name, "Box", ax - a, ax + a, y_top, y_top + 5, z0, z1, color=color)
    zc = (z0 + z1) / 2
    slope_bar(m, name + " Front", ax + a, y_top + 2.5, ax + R + 7, y_top - R * 0.55, zc, thick=5, depth=z1 - z0, color=color)
    slope_bar(m, name + " Rear", ax - R - 7, y_top - R * 0.55, ax - a, y_top + 2.5, zc, thick=5, depth=z1 - z0, color=color)


def engine_scale(ys, ytop):
    return max(0.5, min(1.0, (ytop - ys - 4) / 60))


FRAME = "$0Body"  # mesh node drawn with the car but not a part (the body shell, pillars, roof: never taken off)


def frame(m, *names):
    """Make these pieces part of the car's fixed shell instead of workshop parts."""
    for p in m.pieces:
        if p["name"] in names:
            p["node"] = FRAME
            p.pop("part", None)


def piece(m, name):
    for p in m.pieces:
        if p["name"] == name:
            return p
    raise KeyError(name)


def has(m, name):
    return any(p["name"] == name for p in m.pieces)


def part_of(p):
    """The workshop part a piece belongs to (None for the fixed shell)."""
    if p.get("node", "").startswith("$0"):
        return None
    return p.get("part") or p["name"]


def rotation(rot):
    ax, ay, az = (math.radians(a) for a in rot)
    cx, sx, cy, sy, cz, sz = math.cos(ax), math.sin(ax), math.cos(ay), math.sin(ay), math.cos(az), math.sin(az)
    Rx = [[1, 0, 0], [0, cx, -sx], [0, sx, cx]]
    Ry = [[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]
    Rz = [[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]
    mul = lambda A, B: [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mul(mul(Ry, Rx), Rz)


def piece_box(p):
    """Axis-aligned box (lo, hi) round a piece, turned as the model creator turns it."""
    hx, hy, hz = (v / 2 for v in p["size"])
    if p["shape"] == "Wheel":
        hz *= 1.04
    R = rotation(p["rot"])
    lo, hi = [1e9] * 3, [-1e9] * 3
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                c = (sx * hx, sy * hy, sz * hz)
                w = [sum(R[i][k] * c[k] for k in range(3)) + p["pos"][i] for i in range(3)]
                lo = [min(a, b) for a, b in zip(lo, w)]
                hi = [max(a, b) for a, b in zip(hi, w)]
    return lo, hi


def part_box(m, part, names=None):
    """Box round every piece of a part (or only the named pieces of it)."""
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in m.pieces:
        if part_of(p) != part or (names and p["name"] not in names):
            continue
        a, b = piece_box(p)
        lo = [min(x, y) for x, y in zip(lo, a)]
        hi = [max(x, y) for x, y in zip(hi, b)]
    if lo[0] > hi[0]:
        raise KeyError(part)
    return lo, hi
