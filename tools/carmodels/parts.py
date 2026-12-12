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

    def add(self, name, shape, pos, size, color=GREY, paint=False, finish=PLAIN, region=BODY, special=0, rot=(0, 0, 0)):
        assert name not in {p["name"] for p in self.pieces}, name
        assert all(s >= 1 for s in size), (name, size)
        self.pieces.append({"name": name, "shape": shape, "region": region,
                            "pos": [round(v, 2) for v in pos], "rot": [round(v, 2) for v in rot],
                            "size": [round(v, 2) for v in size], "color": list(color), "paint": paint,
                            "finish": finish, "special": special})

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
        """Engine bay, exhaust and interior, the same parts the official cars have."""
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
        self.add("Battery", "Box", (e + 30 * s, b + 40 * s, 36 * s), (18 * s, 15 * s, 15 * s), BLACK, region=ENGINE)
        if rwd:
            length = e - 36 * s - x_rear_axle
            self.add("Driveshaft", "Round", ((e - 36 * s + x_rear_axle) / 2, b + 4, 0), (6, length, 6), DARK, region=GEAR, rot=(0, 0, 90))
            self.add("Rear Axle", "Round", (x_rear_axle, b + 4, 0), (12, 2 * z_exhaust + 20, 12), DARK, region=GEAR, rot=(90, 0, 0))
        # pipe from the engine to the muffler (ahead of the rear axle), tail pipe to just past the back of the car
        xm = x_rear_axle + 38
        tail = (x_rear_axle - 60) if x_tail is None else x_tail - 3
        self.add("Exhaust Pipe", "Round", ((e - 30 * s + xm + 22) / 2, b - 2, -z_exhaust), (5, e - 30 * s - xm - 22, 5), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Muffler", "Round", (xm, b - 2, -z_exhaust), (13, 44, 13), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Tail Pipe", "Round", ((xm - 22 + tail) / 2, b - 2, -z_exhaust), (5, xm - 22 - tail, 5), CHROME, region=GEAR, rot=(0, 0, 90))
        self.pair_at("Seat", "Box", (x_cab, y_seat, z_seat), (34, 9, 32), color=TAN)
        self.pair_at("Seat Back", "Box", (x_cab - 18, y_seat + 18, z_seat), (7, 32, 32), color=TAN, rot=(0, 0, 10))
        self.add("Steering Wheel", "Wheel", (x_cab + 34, y_seat + 26, z_seat), (24, 24, 3), BLACK, rot=(0, 90, -30))

    def save(self, path):
        doc = {"format": 1, "name": self.name, "pieces": self.pieces, "car": "", "blueprint_side": "", "blueprint_top": ""}
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc


import math


def lower_body(m, *, xf, xr, axf, axr, R, tw, W, ys, yb, doors, front_top=None, rear_top=None, core_name="Body"):
    """Body below the belt line, cut around the wheels: a narrow core, full-width front and rear ends,
    fender strips over the wheels and door strips between them. Returns the wheels' z."""
    s = tw + 4
    ft = yb if front_top is None else front_top
    rt = yb if rear_top is None else rear_top
    hw = W / 2
    arch_f0, arch_f1 = axf - R - 2, axf + R + 2
    arch_r0, arch_r1 = axr - R - 2, axr + R + 2
    m.span(core_name, "Box", arch_r0, arch_f1, ys, yb, -(hw - s), hw - s, paint=True)
    m.span("Front End", "Box", arch_f1, xf, ys, ft, -hw, hw, paint=True)
    m.span("Rear End", "Box", xr, arch_r0, ys, rt, -hw, hw, paint=True)
    top = G + 2 * R + 2
    m.pair("Front Fender", "Box", arch_f0, arch_f1, top, ft, hw - s, hw, paint=True)
    m.pair("Rear Quarter Panel", "Box", arch_r0, arch_r1, top, rt, hw - s, hw, paint=True)
    for name, x0, x1 in doors:
        m.pair(name, "Box", x0, x1, ys, yb, hw - s, hw, paint=True)
    return hw - s / 2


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
