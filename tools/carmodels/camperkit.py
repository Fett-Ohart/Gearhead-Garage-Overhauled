"""Shared builder for the campers (kind "camper"): one body made from a side profile (front and rear curves, bottom
corners, a raised nose, a forward-leaning front), a plan rounding, a two-tone or polished skin, windows and doors
placed on the real surface, then running gear (A-frame tongue, fifth-wheel pin box or truck-camper jacks; one or two
axles), systems (ENGINE tab) and an interior laid out from a list of zones (INTERIOR tab).

64 game units a meter, +x front (the tongue), +z the left (road) side, the door on the right (curb) side.
Every camper builder in rigs_campers.py fills a Spec and calls build(spec)."""
import math
import os
import sys
from dataclasses import dataclass, field

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402,F401
from kit import modernize, lug_ring  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, lug_wheel, rules_with, dep_adder  # noqa: E402

CREAM = (0.93, 0.91, 0.84)
CANVAS_TAN = (0.80, 0.72, 0.56)
SATIN = (0.68, 0.70, 0.72)       # riveted, unpolished aluminum

# interior palettes by era: wood, counter, floor, cushion, curtain, wall, accent
PALETTES = {
    "40s": dict(wood=(0.62, 0.42, 0.24), counter=(0.85, 0.82, 0.70), floor=(0.30, 0.22, 0.16), cushion=(0.55, 0.20, 0.16),
                curtain=(0.85, 0.75, 0.55), wall=(0.70, 0.52, 0.32), mattress=(0.75, 0.70, 0.60)),
    "50s": dict(wood=(0.78, 0.62, 0.40), counter=(0.86, 0.80, 0.62), floor=(0.55, 0.20, 0.18), cushion=(0.75, 0.30, 0.22),
                curtain=(0.92, 0.80, 0.40), wall=(0.80, 0.66, 0.46), mattress=(0.30, 0.45, 0.70)),
    "60s": dict(wood=(0.72, 0.55, 0.34), counter=(0.40, 0.70, 0.66), floor=(0.85, 0.82, 0.74), cushion=(0.25, 0.55, 0.55),
                curtain=(0.95, 0.70, 0.45), wall=(0.86, 0.80, 0.66), mattress=(0.85, 0.55, 0.30)),
    "70s": dict(wood=(0.40, 0.26, 0.15), counter=(0.85, 0.62, 0.20), floor=(0.62, 0.50, 0.18), cushion=(0.78, 0.42, 0.12),
                curtain=(0.55, 0.35, 0.15), wall=(0.48, 0.32, 0.18), mattress=(0.55, 0.42, 0.22)),
    "80s": dict(wood=(0.58, 0.42, 0.26), counter=(0.82, 0.76, 0.62), floor=(0.52, 0.42, 0.34), cushion=(0.45, 0.30, 0.25),
                curtain=(0.65, 0.48, 0.36), wall=(0.70, 0.58, 0.42), mattress=(0.50, 0.38, 0.30)),
    "90s": dict(wood=(0.72, 0.56, 0.36), counter=(0.86, 0.84, 0.78), floor=(0.62, 0.58, 0.52), cushion=(0.30, 0.52, 0.52),
                curtain=(0.62, 0.38, 0.46), wall=(0.88, 0.84, 0.76), mattress=(0.62, 0.40, 0.48)),
    "00s": dict(wood=(0.52, 0.28, 0.18), counter=(0.76, 0.70, 0.60), floor=(0.66, 0.58, 0.46), cushion=(0.62, 0.52, 0.40),
                curtain=(0.55, 0.42, 0.30), wall=(0.86, 0.80, 0.68), mattress=(0.72, 0.62, 0.48)),
    "10s": dict(wood=(0.42, 0.42, 0.44), counter=(0.92, 0.92, 0.90), floor=(0.48, 0.44, 0.40), cushion=(0.22, 0.24, 0.26),
                curtain=(0.30, 0.32, 0.34), wall=(0.92, 0.92, 0.90), mattress=(0.80, 0.80, 0.82)),
}
LIGHTC = (1.0, 0.95, 0.75)

CAMPER_PRICES = {
    "Dinette": (30, 260), "Bed": (25, 220), "Stove": (15, 140), "Icebox": (20, 180), "Sink": (10, 90),
    "Water Tank": (15, 120), "Furnace": (30, 260), "Cabinets": (30, 300), "Curtains": (4, 40), "Inside Lights": (4, 50),
    "Battery": (10, 80), "Shell": (300, 2400), "Front Window": (15, 160), "Side Windows": (15, 180),
    "Rear Window": (10, 120), "Door": (40, 320), "Screen Door": (10, 90), "Awning": (25, 240), "Roof Vent": (5, 60),
    "Tail Lights": (4, 50), "Marker Lights": (3, 30), "Entry Step": (5, 50), "Trim": (10, 120), "Wings": (10, 140),
    "Frame": (100, 800), "Tongue": (30, 260), "Coupler": (10, 90), "Safety Chains": (3, 30), "Tongue Jack": (10, 90),
    "Stabilizer Jacks": (10, 120), "Axle": (40, 340), "Leaf Springs": (15, 120), "Left Hub": (8, 70),
    "Right Hub": (8, 70), "Left Brake": (10, 90), "Right Brake": (10, 90), "Left Wheel": (15, 150),
    "Right Wheel": (15, 150), "Propane Tank": (15, 120), "Regulator": (4, 40), "Plug and Wiring": (4, 50),
    "Spare Tire": (15, 120), "Rear Bumper": (8, 80), "Fenders": (10, 90), "Water Heater": (25, 220), "Floor": (20, 200),
    "Hubcaps": (4, 50), "Table": (8, 70),
    # the newer campers' own parts
    "Fridge": (40, 420), "Microwave": (10, 110), "Bathroom": (60, 520), "Sofa": (30, 300), "Bunks": (30, 260),
    "Canvas": (40, 420), "Lift System": (30, 300), "Pop-up Roof": (60, 520), "Hard Walls": (80, 640),
    "Roof Panels": (90, 760), "Top Section": (120, 980), "Slide-out": (150, 1300), "Ramp Door": (90, 780),
    "Pin Box": (60, 420), "Landing Jacks": (40, 360), "Fins": (10, 140), "Roof Rack": (20, 220),
    "Galley Hatch": (40, 360), "Air Conditioner": (60, 620), "Solar Panel": (30, 300), "Ladder": (8, 80),
    "Camper Jacks": (40, 420), "Tie-Downs": (4, 50), "Stripes": (10, 120), "Stone Guard": (8, 80),
    "Tongue Box": (15, 140), "Jerry Cans": (8, 70), "Light Bar": (15, 160), "Bunk Ends": (40, 360),
    "Fuel Station": (30, 280), "Left Wheels": (25, 260), "Right Wheels": (25, 260), "Nose Cap": (40, 380),
}
INSIDE = ["Dinette", "Bed", "Stove", "Icebox", "Sink", "Cabinets", "Curtains", "Inside Lights", "Table", "Floor",
          "Fridge", "Microwave", "Bathroom", "Sofa", "Bunks"]
BOLTS = {"Dinette": 3, "Bed": 3, "Stove": 2, "Icebox": 2, "Sink": 2, "Water Tank": 2, "Furnace": 2, "Cabinets": 2,
         "Curtains": 0, "Inside Lights": 1, "Battery": 2, "Shell": 0, "Front Window": 2, "Side Windows": 2,
         "Rear Window": 2, "Door": 3, "Screen Door": 2, "Awning": 2, "Roof Vent": 2, "Tail Lights": 2,
         "Marker Lights": 1, "Entry Step": 2, "Trim": 1, "Wings": 2, "Frame": 0, "Tongue": 3, "Coupler": 2,
         "Safety Chains": 1, "Tongue Jack": 2, "Stabilizer Jacks": 2, "Axle": 2, "Leaf Springs": 2, "Left Hub": 1,
         "Right Hub": 1, "Left Brake": 2, "Right Brake": 2, "Propane Tank": 2, "Regulator": 1, "Plug and Wiring": 1,
         "Rear Bumper": 2, "Fenders": 2, "Water Heater": 2, "Floor": 0, "Hubcaps": 0, "Table": 1, "Fridge": 2,
         "Microwave": 2, "Bathroom": 2, "Sofa": 2, "Bunks": 2, "Canvas": 0, "Lift System": 2, "Pop-up Roof": 3,
         "Hard Walls": 3, "Roof Panels": 3, "Top Section": 3, "Slide-out": 3, "Ramp Door": 3, "Pin Box": 3,
         "Landing Jacks": 2, "Fins": 2, "Roof Rack": 2, "Galley Hatch": 2, "Air Conditioner": 2, "Solar Panel": 2,
         "Ladder": 2, "Camper Jacks": 2, "Tie-Downs": 1, "Stripes": 0, "Stone Guard": 1, "Tongue Box": 2,
         "Jerry Cans": 1, "Light Bar": 2, "Bunk Ends": 2, "Fuel Station": 2, "Spare Tire": 1, "Nose Cap": 2}


@dataclass
class Spec:
    name: str
    era: str = "60s"
    L: float = 250.0            # body length
    W: float = 124.0            # body width
    H: float = 150.0            # roof height above the ground
    floor: float = 30.0         # body bottom above the ground
    tongue: float = 52.0
    # side profile: front / rear curve radius along x and the height (over the body bottom) where it meets the end
    fr: float = 40.0
    fb: float = 40.0
    rr: float = 30.0
    rb: float = 40.0
    br_f: float = 10.0          # bottom corner radius front / rear
    br_r: float = 8.0
    slant: float = 0.0          # front wall leaning forward: the bottom of the front wall is this far back
    nose: tuple = ()            # (length, height over the body bottom): raised front (fifth wheel, truck camper)
    plan_r: float = 0.0         # plan view rounding near the ends (x distance)
    plan_k: float = 0.0         # how much narrower the very end is (0..0.6)
    round_lo: float = 0.12      # shell section roundness (lower, upper)
    round_up: float = 0.30
    tumble: float = 2.0         # upper shell narrower at the roof
    f_line: bool = False        # straight (chamfered) front / rear instead of the elliptic curve
    r_line: bool = False
    narrow: float = 0.0         # truck camper: half width of the part that sits in the pickup bed
    narrow_h: float = 0.0       #   up to this height over the body bottom
    # skin
    paint: tuple = (0.20, 0.62, 0.62)
    top: tuple = CREAM
    top_paint: bool = False     # upper shell painted too (one color body)
    polished: bool = False      # the shell is bare aluminum (not painted); the belt band carries the paint
    metal: tuple = ALU
    belt: float = 0.42          # belt line, fraction of the body height
    belt_trim: bool = True
    seams: int = 0              # vertical panel seams (aluminum bodies)
    stripes: list = field(default_factory=list)   # (y0, y1 over the body bottom, color, painted)
    swoosh: tuple = ()          # colors of the swoosh decal (modern trailers)
    # openings
    front_window: str = "wide"  # wide | louver | wrap | slant | pair | none
    fw_y: tuple = (0.50, 0.75)  # front window band (fractions of the body height)
    win_y: tuple = (0.50, 0.80)
    left_windows: list = field(default_factory=list)   # (center fraction 0 rear .. 1 front, width)
    right_windows: list = field(default_factory=list)
    rear_window: bool = True
    door_at: float = 0.62       # door center (fraction from the rear)
    door_w: float = 34.0
    door_round: bool = False    # teardrop "D" door
    door_color: tuple = None
    door_rear: bool = False     # truck camper: the door is in the back wall
    door_h: float = 0.0         # door height (0: to under the roof)
    marker_y: float = 0.0       # marker lights height over the body bottom (0: under the roof)
    awning: float = 120.0       # 0 = none
    modern: bool = False        # LED lights, A/C, fridge, microwave, square awning box
    roof_vent: bool = True
    ac: bool = False
    solar: bool = False
    ladder: bool = False
    wings: bool = False
    fins: bool = False
    stone_guard: bool = False
    roof_rack: bool = False
    light_bar: bool = False
    galley_hatch: bool = False
    ramp_door: bool = False
    slide_out: tuple = ()       # (center fraction, length, depth) on the left side
    nose_cap: bool = False
    # running gear
    hitch: str = "a"            # a (A-frame tongue) | fifth | none (truck camper on its jacks)
    axles: int = 1
    td: float = 40.0
    tyre_w: float = 14.0
    ax_at: float = 0.45         # axle (group) center, fraction from the rear
    wheels_out: bool = False    # wheels outside the body (teardrops)
    fender: str = "alu"         # alu | black | flare
    hubcaps: bool = True
    hub: tuple = HUB
    jerry_cans: bool = False
    tongue_box: bool = False
    spare: str = ""             # "" | rear | tongue
    propane: int = 1
    # inside
    layout: list = field(default_factory=list)    # zones rear to front, see interior()
    ceiling: float = 0.0        # inside ceiling height (0: roof - 4)
    inside_x: tuple = ()        # usable inside (x0, x1); () = from the profile
    x_shift: float = 0.0        # move the body back (an RV's hood or cab runs ahead of it)
    hood: tuple = ()            # (hood length, hood height over the body bottom, windshield run): a van nose
    a_frame: tuple = ()         # (base y, ridge y): the inside narrows to the ridge above the base (A-frame)


def _corner_r(rnd, h, w0, w1):
    """Corner radius the game gives a shell section (modeler.cpp section_ring)."""
    return max(0.01, max(0.0, min(1.0, rnd)) * 0.5 * min(h, 2 * w0, 2 * w1))


def _ring_half(y, y0, y1, w0, w1, rnd):
    """Half width of a shell section at height y (0 outside), as modeler.cpp section_ring draws it."""
    if y < y0 or y > y1:
        return 0.0
    r = _corner_r(rnd, y1 - y0, w0, w1)
    if y < y0 + r:
        u = (y0 + r - y) / r
        return w0 - r + r * math.sqrt(max(0.0, 1 - u * u))
    if y > y1 - r:
        u = (y - (y1 - r)) / r
        return w1 - r + r * math.sqrt(max(0.0, 1 - u * u))
    t = (y - (y0 + r)) / max(1e-6, (y1 - r) - (y0 + r))
    return w0 + (w1 - w0) * t


class Body:
    """The profile functions of a spec (car space)."""

    def __init__(self, s):
        self.s = s
        self.xf = ((s.L - s.tongue) / 2 if s.hitch == "a" else s.L / 2) - s.x_shift
        self.xr = self.xf - s.L
        self.hw = s.W / 2
        self.yb = G + s.floor
        self.yt = G + s.H
        self.belt = self.yb + s.belt * (self.yt - self.yb)

    def top(self, x):
        s, yb, yt = self.s, self.yb, self.yt
        if s.hood:
            hl, hh, wl = s.hood
            xw = self.xf - hl
            if x > xw:
                t = yb + hh - 5 * (x - xw) / hl
                if x > self.xf - s.fr:
                    u = min(1.0, (x - (self.xf - s.fr)) / s.fr)
                    t = yb + s.fb + (t - yb - s.fb) * math.sqrt(max(0.0, 1 - u * u))
                return t
            if x > xw - wl:
                u = (x - (xw - wl)) / wl
                return yt - (yt - yb - hh) * (u * u * (3 - 2 * u)) ** 0.8
            if x < self.xr + s.rr:
                u = min(1.0, ((self.xr + s.rr) - x) / s.rr)
                k = (1 - u) if s.r_line else math.sqrt(max(0.0, 1 - u * u))
                return yb + s.rb + (yt - yb - s.rb) * k
            return yt
        if x > self.xf - s.fr:
            u = min(1.0, (x - (self.xf - s.fr)) / s.fr)
            k = (1 - u) if s.f_line else math.sqrt(max(0.0, 1 - u * u))
            return yb + s.fb + (yt - yb - s.fb) * k
        if x < self.xr + s.rr:
            u = min(1.0, ((self.xr + s.rr) - x) / s.rr)
            k = (1 - u) if s.r_line else math.sqrt(max(0.0, 1 - u * u))
            return yb + s.rb + (yt - yb - s.rb) * k
        return yt

    def bottom(self, x):
        s, yb = self.s, self.yb
        b = yb
        if s.nose:
            nl, nh = s.nose
            x0 = self.xf - nl
            if x > x0:
                b = yb + nh * min(1.0, (x - x0) / 10.0)
        if s.slant and x > self.xf - s.slant:
            b = max(b, yb + (x - (self.xf - s.slant)) / s.slant * (self.yt - yb - 12))
        if x > self.xf - s.br_f:
            u = (x - (self.xf - s.br_f)) / s.br_f
            b = max(b, (yb if not s.nose else b) + s.br_f * (1 - math.sqrt(max(0.0, 1 - u * u))))
        if x < self.xr + s.br_r:
            u = ((self.xr + s.br_r) - x) / s.br_r
            b = max(b, yb + s.br_r * (1 - math.sqrt(max(0.0, 1 - u * u))))
        return b

    def half(self, x):
        s = self.s
        if not s.plan_r:
            return self.hw
        d = min(x - self.xr, self.xf - x)
        if d >= s.plan_r:
            return self.hw
        u = (s.plan_r - d) / s.plan_r
        return self.hw * (1 - s.plan_k * (1 - math.sqrt(max(0.0, 1 - u * u))))

    def side_z(self, x, y):
        """Half width of the body side at x, height y (the narrow bed part of a truck camper)."""
        s = self.s
        if s.narrow and y < self.yb + s.narrow_h:
            return s.narrow
        return self.half(x)

    def sections(self, x):
        """The lower and upper shell cross-sections at x, (x, bottom, top, half width bottom, top, roundness) or
        None. The two shells overlap at the belt by their corner radius, so their rounded corners hide inside each
        other and the side runs on smoothly (no groove at the belt)."""
        s = self.s
        bt, t, h = self.bottom(x), self.top(x), self.half(x)
        tb = min(t, self.belt)
        lo = up = None
        if tb - bt > 1:
            y1 = tb
            if t > self.belt:  # reach up past the belt by the top corner's radius
                for _ in range(4):
                    y1 = min(t, tb + _corner_r(s.round_lo, y1 - bt, h, h))
            dz = 0.25 if y1 > tb else 0.0  # a hair inside the upper shell where they overlap (no flicker)
            lo = (x, bt, y1, h - dz, h - dz, s.round_lo)
        yb = max(self.belt, bt)
        if t - yb > 1:
            w1 = max(1.0, h - s.tumble)
            y0 = yb
            if bt < self.belt:  # reach down below the belt by the bottom corner's radius
                for _ in range(4):
                    y0 = max(bt, yb - _corner_r(s.round_up, t - y0, h, w1))
            up = (x, y0, t, h, w1, s.round_up)
        return lo, up

    def shell_half(self, x, y):
        """Half width of the shells' outer surface at x, y (as the game draws them), 0 outside."""
        w = 0.0
        for sec in self.sections(x):
            if sec:
                w = max(w, _ring_half(y, *sec[1:]))
        return w

    def skin(self, x, y):
        """(half width of the outer skin at x, y; lean in degrees) following the shells: the rounded bottom, the
        tumble above the belt and the rounded shoulder at the roof."""
        s = self.s
        h = self.side_z(x, y)
        if s.narrow and y < self.yb + s.narrow_h:
            return h, 0.0
        if not getattr(self, 'std_shell', False) or s.a_frame or not (self.bottom(x) <= y <= self.top(x)):
            return self._skin_old(x, y)
        w = self.shell_half(x, y)
        if w <= 0:
            return self._skin_old(x, y)
        dy = 1.0
        wa, wb = self.shell_half(x, y - dy), self.shell_half(x, y + dy)
        if wa <= 0 or wb <= 0:
            lean = self._skin_old(x, y)[1]
        else:
            lean = max(0.0, math.degrees(math.atan2(wa - wb, 2 * dy)))
            lean = min(lean, math.degrees(math.asin(0.95)))
        return w, lean

    def _skin_old(self, x, y):
        s = self.s
        h = self.side_z(x, y)
        lean = 0.0
        if y > self.belt and self.yt > self.belt and s.tumble:
            h -= s.tumble * (y - self.belt) / (self.yt - self.belt)
            lean = math.degrees(math.atan2(s.tumble, self.yt - self.belt))
        # the rounded shoulder at the roof
        R = s.round_up * min(self.top(x) - self.belt, h)
        y0 = self.top(x) - R
        if R > 1 and y > y0:
            u = min(1.0, (y - y0) / R)
            h -= R * (1 - math.sqrt(max(0.0, 1 - u * u)))
            lean = max(lean, math.degrees(math.asin(min(0.95, u))))
        return h, lean

    def inner(self, x, y):
        """Inside half width at x, height y (inside the shell's lean, plan rounding and an A-frame's slopes)."""
        s = self.s
        h = self.side_z(x, y) - 3
        if s.a_frame:
            yb_, yr_ = s.a_frame
            if y > yb_:
                return max(1.0, (self.hw - 4) * (yr_ - y) / (yr_ - yb_) - 2)
            return h
        return self.skin(x, y)[0] - 3

    def xs(self):
        n = 40
        pts = [self.xr + (self.xf - self.xr) * (1 - math.cos(math.pi * k / n)) / 2 for k in range(n + 1)]
        s = self.s
        extra = []
        if s.nose:
            extra += [self.xf - s.nose[0] + d for d in (-0.5, 0, 3, 6, 10, 10.5)]
        if s.slant:
            extra += [self.xf - s.slant + d for d in (-0.5, 0, 0.5)] + [self.xf - s.slant * k / 6 for k in range(6)]
        if s.hood:
            hl, hh, wl = s.hood
            xw = self.xf - hl
            extra += [xw - wl * k / 8 for k in range(9)] + [xw + hl * k / 6 for k in range(1, 6)]
        pts = sorted(set(round(p, 2) for p in pts + extra))
        pts[0], pts[-1] = self.xr + 0.01, self.xf - 0.01
        return pts

    def surf_x(self, y, end):
        """x of the body surface at height y, front (end=1) or rear (-1)."""
        step = 0.5
        x = self.xf if end > 0 else self.xr
        for _ in range(int((self.xf - self.xr) / step)):
            if self.bottom(x) <= y <= self.top(x):
                return x
            x -= end * step
        return (self.xf + self.xr) / 2

    def normal_deg(self, y, end):
        """Rotation (about z, degrees) that turns a thin-in-x box to lie on the end surface at height y."""
        dxdy = (self.surf_x(y + 2, end) - self.surf_x(y - 2, end)) / 4
        if end > 0:
            return math.degrees(math.atan2(-dxdy, 1))
        return math.degrees(math.atan2(dxdy, -1))

    def flat_range(self, y0, y1):
        """x range where the side is straight between heights y0 and y1."""
        xs = [self.xr + k * 0.5 for k in range(int((self.xf - self.xr) / 0.5) + 1)]
        ok = [x for x in xs if self.top(x) >= y1 + 1 and self.bottom(x) <= y0 - 1 and self.half(x) >= self.hw - 0.3]
        return (min(ok), max(ok)) if ok else ((self.xf + self.xr) / 2 - 1, (self.xf + self.xr) / 2 + 1)

    def at(self, frac):
        return self.xr + frac * (self.xf - self.xr)


class Names:
    def __init__(self, m):
        self.m = m
        self.n = {}

    def __call__(self, base):
        k = self.n.get(base, 0) + 1
        self.n[base] = k
        return base if k == 1 else f"{base} {k}"


def body(m, b, nm):
    s = b.s
    b.std_shell = True  # skin() follows these shells
    lo, up = [], []
    for x in b.xs():
        a, c = b.sections(x)
        if a:
            lo.append(a)
        if c:
            up.append(c)
    shell_col = s.metal if s.polished else s.paint
    top_col = s.metal if s.polished else s.top
    if len(lo) >= 2:
        shell(m, "Lower Shell", lo, paint=not s.polished, color=shell_col, part="Shell")
    shell(m, "Upper Shell", up, color=top_col, paint=(s.top_paint and not s.polished), part="Shell", roof=True,
          **({"finish": PLAIN} if not s.polished else {}))
    if s.belt_trim:
        x0, x1 = b.flat_range(b.belt - 2, b.belt + 2)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Belt Molding", "Box", ((x0 + x1) / 2, b.belt, sz * (b.hw + 0.4)), (x1 - x0, 3, 1.4),
                  s.paint if s.polished else ALU, paint=s.polished, region=BODY, part="Trim", edge=0.6, steps=1,
                  smooth=True)
    for k, (y0, y1, col, painted) in enumerate(s.stripes):
        ya, yc = b.yb + y0, b.yb + y1
        x0, x1 = b.flat_range(ya, yc)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Stripe {k + 1}", "Box", ((x0 + x1) / 2, (ya + yc) / 2, sz * (b.hw + 0.35)),
                  (x1 - x0 - 2, yc - ya, 1), col, paint=painted, region=BODY, part="Stripes")
    if s.swoosh:
        x0, x1 = b.flat_range(b.yb + 8, b.yt - 10)
        Ln = x1 - x0
        hh = b.yt - b.yb
        for k, col in enumerate(s.swoosh):
            off = k * 6
            pts = []
            for j in range(13):
                t = j / 12
                pts.append((x0 + 4 + t * (Ln - 8), b.yb + 0.22 * hh + off + 0.45 * hh * (t ** 2.2)))
            for j in range(12, -1, -1):
                t = j / 12
                pts.append((x0 + 4 + t * (Ln - 8), b.yb + 0.22 * hh + off + 3.5 + 0.45 * hh * (t ** 2.2) + 2.5 * t))
            pts = [(x, y) for x, y in pts]
            for side, sz in (("Left", 1), ("Right", -1)):
                m.outline(f"{side} Swoosh {k + 1}", pts, sz * (b.hw + 0.1) if sz > 0 else -(b.hw + 1.2),
                          sz * (b.hw + 1.2) if sz > 0 else -(b.hw + 0.1), color=col, region=BODY, part="Stripes")
    if s.seams:
        x0, x1 = b.flat_range(b.yb + 4, b.yt - 6)
        lean = math.atan2(s.tumble, b.yt - b.belt)
        for k in range(1, s.seams + 1):
            x = x0 + (x1 - x0) * k / (s.seams + 1)
            ya, yc = b.bottom(x) + max(3, s.round_lo * (b.belt - b.bottom(x)) * 0.8), b.belt
            yd = b.top(x) - max(6, s.round_up * (b.top(x) - b.belt) * 0.8)
            for side, sz in (("Left", 1), ("Right", -1)):
                m.add(f"{side} Panel Seam {k}", "Box", (x, (ya + yc) / 2, sz * (b.half(x) + 0.25)), (1.2, yc - ya, 1),
                      (0.62, 0.63, 0.66), region=BODY, part="Trim")
                if yd - yc > 4:
                    zm, ln = b.skin(x, (yc + yd) / 2)
                    if not getattr(b, 'std_shell', False):
                        zm, ln = b.half(x) - s.tumble * ((yc + yd) / 2 - b.belt) / (b.yt - b.belt), math.degrees(lean)
                    m.add(f"{side} Upper Seam {k}", "Box", (x, (yc + yd) / 2, sz * (zm + 0.25)), (1.2, yd - yc, 1),
                          (0.62, 0.63, 0.66), region=BODY, part="Trim", rot=(-sz * ln, 0, 0))
            m.add(f"Roof Seam {k}", "Box", (x, b.top(x) + 0.2, 0), (1.2, 1, max(2, 2 * (b.half(x) - s.tumble) - 14)),
                  (0.62, 0.63, 0.66), region=BODY, part="Trim")


def window_box(m, b, name, x0, x1, y0, y1, side, part, curtain, nm, frame_col=ALU):
    sz = 1 if side == "Left" else -1
    xm, ym = (x0 + x1) / 2, (y0 + y1) / 2
    z, lean = b.skin(xm, ym)
    rot = (-sz * lean, 0, 0)
    m.add(nm(f"{side} Window"), "Box", (xm, ym, sz * (z - 0.3)), (x1 - x0, y1 - y0, 1.6), GLASS,
          finish=GLASSF, region=BODY, part=part, edge=0.6, steps=2, smooth=True, rot=rot)
    m.add(nm(f"{side} Window Frame"), "Box", (xm, ym, sz * (z - 0.6)), (x1 - x0 + 3, y1 - y0 + 3, 1),
          frame_col, region=BODY, part=part, rot=rot)
    if curtain:
        zc = b.inner(xm, y1 - 4) - 1
        m.add(nm(f"{side} Curtain"), "Box", (xm, y1 - 4, sz * zc), (x1 - x0 - 2, 8, 1), curtain,
              region=BODY, part="Curtains", rot=rot)


def openings(m, b, pal, nm):
    s = b.s
    hgt = b.yt - b.yb
    wy0, wy1 = b.yb + s.win_y[0] * hgt, b.yb + s.win_y[1] * hgt
    for side, wins in (("Left", s.left_windows), ("Right", s.right_windows)):
        for c, w in wins:
            x = b.at(c)
            window_box(m, b, side, x - w / 2, x + w / 2, wy0, wy1, side, "Side Windows", pal["curtain"], nm)
    # front window(s) on the front surface
    fy0, fy1 = b.yb + s.fw_y[0] * hgt, b.yb + s.fw_y[1] * hgt
    if s.front_window in ("wide", "louver", "wrap", "pair"):
        y = (fy0 + fy1) / 2
        x = b.surf_x(y, 1)
        ang = b.normal_deg(y, 1)
        hz = b.half(x - 2)
        width = 2 * hz - (14 if s.front_window != "wrap" else 4)
        th = (fy1 - fy0) / max(0.35, math.cos(math.radians(ang)))
        th = min(th, fy1 - fy0 + 30)
        if s.front_window == "pair":
            for k, sz in enumerate((1, -1)):
                m.add(f"Front Window {k + 1}", "Box", (x + 0.6, y, sz * hz * 0.42), (2, th, hz * 0.62), GLASS,
                      finish=GLASSF, region=BODY, part="Front Window", rot=(0, 0, ang), edge=1.5, steps=2, smooth=True)
        else:
            m.add("Front Window", "Box", (x + 0.6, y, 0), (2, th, width), GLASS, finish=GLASSF, region=BODY,
                  part="Front Window", rot=(0, 0, ang), edge=1, steps=2, smooth=True)
        if s.front_window == "louver":
            for k in range(4):
                yy = fy0 + (k + 0.6) * (fy1 - fy0) / 4.2
                m.add(f"Louver {k + 1}", "Box", (b.surf_x(yy, 1) + 1.6, yy, 0), (1.2, 1.4, width - 2), ALU,
                      region=BODY, rot=(0, 0, b.normal_deg(yy, 1)), part="Front Window")
        if s.stone_guard:
            yy = fy0 - 6
            m.add("Stone Guard", "Box", (b.surf_x(yy, 1) + 1.8, yy, 0), (1.4, 10, width - 6), ALU, region=BODY,
                  rot=(0, 0, b.normal_deg(yy, 1)), part="Stone Guard", finish=GRILLE)
    elif s.front_window == "slant":
        # a window wall on the forward-leaning front
        ya, yc = b.yb + 14, b.yt - 18
        xa, xc = b.surf_x(ya, 1), b.surf_x(yc, 1)
        ln = math.hypot(xc - xa, yc - ya)
        ang = math.degrees(math.atan2(-(xc - xa), yc - ya))
        m.add("Front Window", "Box", ((xa + xc) / 2 + 0.8, (ya + yc) / 2, 0), (2, ln, 2 * b.hw - 20), GLASS,
              finish=GLASSF, region=BODY, part="Front Window", rot=(0, 0, ang), edge=1, steps=2, smooth=True)
        for k in (-1, 0, 1):
            m.add(f"Front Window Mullion {k + 2}", "Box", ((xa + xc) / 2 + 1.8, (ya + yc) / 2, k * (b.hw - 10) / 1.5),
                  (1.4, ln, 2), ALU, region=BODY, part="Front Window", rot=(0, 0, ang))
    if s.rear_window:
        y = b.yb + 0.62 * hgt
        x = b.surf_x(y, -1)
        m.add("Rear Window", "Box", (x - 0.6, y, 0), (1.6, 0.16 * hgt, min(44, 2 * b.half(x + 2) - 30)), GLASS,
              finish=GLASSF, region=BODY, rot=(0, 0, b.normal_deg(y, -1)), edge=0.6, steps=2, smooth=True)
    # curb-side door
    dx = b.at(s.door_at)
    z = b.half(dx)
    dy0, dy1 = b.yb + 4, min(b.top(dx) - 10, b.yb + 128)
    if s.door_h:
        dy1 = dy0 + s.door_h
    dc = s.door_color or (s.top if not s.polished else s.metal)
    if s.door_rear:
        y = (dy0 + dy1) / 2
        xd = b.surf_x(y, -1)
        m.add("Door Panel", "Box", (xd - 0.3, y, 20), (1.6, dy1 - dy0, s.door_w), dc, paint=s.top_paint,
              region=BODY, part="Door", edge=0.8, steps=2, smooth=True)
        m.add("Door Window", "Box", (xd - 1.2, dy1 - 26, 20), (1, 18, s.door_w * 0.5), GLASS, finish=GLASSF,
              region=BODY, part="Door")
        m.add("Screen Door Frame", "Box", (xd - 2.4, y, 20), (1, dy1 - dy0 - 4, s.door_w - 2), ALU, region=BODY,
              part="Screen Door")
        m.add("Door Handle", "Box", (xd - 1.8, y, 20 - s.door_w / 2 + 4), (1.2, 2, 5), CHROME, region=BODY, part="Door")
        m.add("Entry Step", "Box", (xd - 9, b.yb - 8, 20), (14, 2, s.door_w - 8), ALU, finish=GRILLE, region=BODY,
              part="Entry Step")
        return dx
    if s.door_round:
        r = s.door_w / 2
        pts = [(dx - r, dy0), (dx + r, dy0)] + [(dx + r * math.cos(math.radians(a)), dy1 - r + r * math.sin(math.radians(a)))
                                               for a in range(0, 181, 15)]
        m.outline("Door Panel", pts, -(z + 1.2), -(z - 0.2), color=dc, paint=s.door_color is None and not s.polished,
                  region=BODY, part="Door", smooth=True)
        m.add("Door Window", "Round", (dx, dy1 - r, -(z + 1.4)), (12, 1, 12), GLASS, finish=GLASSF, region=BODY,
              part="Door", rot=(90, 0, 0))
    else:
        # a flat door can't follow a shell that curves in hard up top (Airstreams): stop it where the side still stands
        zlo = b.skin(dx, dy0 + 10)[0]
        dy_full = dy1
        while dy1 > dy0 + 64 and b.skin(dx, dy1 - 2)[0] < zlo - 3.5:
            dy1 -= 2
        if dy_full - dy1 > 8:  # the rest of the door bends in with the shell, as on the real thing
            za, zb = b.skin(dx, dy1)[0], b.skin(dx, dy_full - 2)[0]
            hh = math.hypot(dy_full - 2 - dy1, za - zb)
            ang = math.degrees(math.atan2(za - zb, dy_full - 2 - dy1))
            m.add("Door Upper Panel", "Box", (dx, (dy1 + dy_full - 2) / 2, -((za + zb) / 2 + 0.3)), (s.door_w, hh, 1.6), dc,
                  paint=(s.top_paint and not s.polished and s.door_color is None), region=BODY, part="Door", edge=0.8,
                  steps=2, smooth=True, rot=(ang, 0, 0))
        zd, ld = b.skin(dx, (dy0 + dy1) / 2)
        ld *= (dy1 - b.belt) / max(1.0, dy1 - dy0) if dy1 > b.belt else 0
        z = zd if ld else z
        m.add("Door Panel", "Box", (dx, (dy0 + dy1) / 2, -(z + 0.3)), (s.door_w, dy1 - dy0, 1.6), dc,
              paint=(s.top_paint and not s.polished and s.door_color is None), region=BODY, part="Door", edge=0.8,
              steps=2, smooth=True, rot=(ld, 0, 0))
        m.add("Door Window", "Box", (dx, dy1 - 26, -(z + 1.2)), (s.door_w * 0.5, 18, 1), GLASS, finish=GLASSF,
              region=BODY, part="Door")
        m.add("Screen Door Frame", "Box", (dx, (dy0 + dy1) / 2, -(z + 2.4)), (s.door_w - 2, dy1 - dy0 - 4, 1), ALU,
              region=BODY, part="Screen Door", rot=(ld, 0, 0))
    m.add("Door Handle", "Box", (dx - s.door_w / 2 + 4, (dy0 + dy1) / 2, -(z + 1.8)), (5, 2, 1.2), CHROME, region=BODY,
          part="Door")
    if s.hitch != "none" and b.yb - G > 14:
        m.add("Entry Step", "Box", (dx, b.yb - 10, -(z + 8)), (s.door_w - 8, 2, 14), ALU, finish=GRILLE, region=BODY,
              part="Entry Step")
        m.add("Entry Step Hanger", "Box", (dx, b.yb - 5, -(z + 2)), (s.door_w - 10, 10, 2), DARK, region=BODY,
              part="Entry Step")
    return dx


def extras(m, b, pal, dx, nm):
    s = b.s
    hgt = b.yt - b.yb
    # awning on the curb side
    if s.awning:
        z = b.skin(dx, b.yt - 12)[0]
        ax0 = max(b.flat_range(b.yt - 14, b.yt - 10)[0] + s.awning / 2, min(dx + 10, b.flat_range(b.yt - 14, b.yt - 10)[1] - s.awning / 2))
        if s.modern:
            m.add("Awning Box", "Box", (ax0, b.yt - 12, -(z + 4)), (s.awning, 8, 7), WHITE, region=BODY, part="Awning",
                  edge=2, steps=2, smooth=True)
            m.add("Awning Arm Front", "Box", (ax0 + s.awning / 2 - 3, (b.yb + b.yt) / 2, -(z + 1.5)), (2, hgt - 26, 2),
                  ALU, region=BODY, part="Awning")
            m.add("Awning Arm Rear", "Box", (ax0 - s.awning / 2 + 3, (b.yb + b.yt) / 2, -(z + 1.5)), (2, hgt - 26, 2),
                  ALU, region=BODY, part="Awning")
        else:
            m.add("Awning Roll", "Round", (ax0, b.yt - 12, -(z + 4)), (5, s.awning, 5), (0.90, 0.85, 0.75),
                  region=BODY, rot=(0, 0, 90), part="Awning")
            m.add("Awning Stripe", "Round", (ax0, b.yt - 12, -(z + 4.2)), (5.4, s.awning - 4, 5.4), s.paint,
                  region=BODY, rot=(0, 0, 90), part="Awning", finish=GRILLE)
    mid = (b.xf + b.xr) / 2
    if s.roof_vent:
        for k, x in enumerate([mid - 0.22 * s.L] + ([mid + 0.18 * s.L] if s.L > 320 else [])):
            y = b.top(x)
            m.add(nm("Roof Vent Base"), "Box", (x, y + 1.5, 0), (24, 3, 24), ALU, region=BODY, part="Roof Vent")
            m.add(nm("Roof Vent Lid"), "Box", (x, y + 4.5, 0), (22, 2.4, 22), WHITE if s.modern else (0.85, 0.85, 0.80),
                  region=BODY, part="Roof Vent", rot=(0, 0, 8))
    if s.ac:
        x = mid + 0.02 * s.L
        y = b.top(x)
        m.add("A/C Shroud", "Box", (x, y + 9, 0), (60, 18, 46), WHITE, region=ENGINE, part="Air Conditioner", edge=6,
              steps=3, smooth=True)
        m.add("A/C Grille", "Box", (x - 30.5, y + 8, 0), (1, 10, 36), DARK, region=ENGINE, part="Air Conditioner",
              finish=GRILLE)
    if s.solar:
        x = mid - 0.05 * s.L
        y = b.top(x)
        m.add("Solar Panel", "Box", (x - 70, y + 3, 10), (60, 2, 38), (0.10, 0.14, 0.30), region=ENGINE,
              part="Solar Panel", finish=GRILLE)
        m.add("Solar Frame", "Box", (x - 70, y + 1.5, 10), (62, 2, 40), ALU, region=ENGINE, part="Solar Panel")
    if s.ladder:
        y0, y1 = b.yb + 6, b.yt + 4
        x = b.surf_x(b.yb + hgt / 2, -1) - 4
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Ladder Rail", "Box", (x, (y0 + y1) / 2, sz * 10 - 30), (2, y1 - y0, 2), ALU, region=BODY,
                  part="Ladder")
        for k in range(int((y1 - y0) / 18)):
            m.add(f"Ladder Rung {k + 1}", "Box", (x, y0 + 8 + 18 * k, -30), (2, 2, 20), ALU, region=BODY, part="Ladder")
    if s.wings:
        for side, sz in (("Left", 1), ("Right", -1)):
            xr = b.xr
            m.outline(f"{side} Wing", [(xr + 4, b.belt + 12), (xr + 30, b.belt + 22), (xr + 22, b.belt + 30),
                                       (xr - 2, b.belt + 34)],
                      sz * (b.hw + 0.2) if sz > 0 else -(b.hw + 1.6), sz * (b.hw + 1.6) if sz > 0 else -(b.hw + 0.2),
                      color=ALU, region=BODY, part="Wings", smooth=True)
    if s.fins:
        for side, sz in (("Left", 1), ("Right", -1)):
            xr = b.xr
            z0 = sz * (b.hw - 4)
            m.outline(f"{side} Fin", [(xr + 2, b.yt - 24), (xr + 30, b.yt - 1), (xr + 30, b.yt + 1), (xr - 4, b.yt + 9),
                                      (xr - 6, b.yt + 7)], z0 - 1.2, z0 + 1.2, color=s.paint, paint=True, region=BODY,
                      part="Fins", smooth=True)
    if s.roof_rack:
        x0, x1 = b.flat_range(b.yt - 6, b.yt - 2)
        x0, x1 = max(x0, b.xr + 20), min(x1 + 30, b.xf - 10)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Rack Rail", "Box", ((x0 + x1) / 2, b.top((x0 + x1) / 2) + 7, sz * (b.hw - 6)), (x1 - x0, 3, 3),
                  BLACK, region=BODY, part="Roof Rack")
        for k in range(4):
            x = x0 + 6 + (x1 - x0 - 12) * k / 3
            m.add(f"Rack Bar {k + 1}", "Box", (x, b.top((x0 + x1) / 2) + 7, 0), (3, 3, 2 * b.hw - 12), BLACK,
                  region=BODY, part="Roof Rack")
            for side, sz in (("Left", 1), ("Right", -1)):
                m.add(f"{side} Rack Foot {k + 1}", "Box", (x, b.top(x) + 3, sz * (b.hw - 6)), (4, 8, 4), DARK,
                      region=BODY, part="Roof Rack")
    if s.light_bar:
        x = b.xf - s.fr * 0.4
        m.add("Light Bar", "Box", (x, b.top(x) + 6, 0), (6, 6, 70), BLACK, region=BODY, part="Light Bar", edge=1,
              steps=1)
        m.add("Light Bar Lens", "Box", (x + 3.2, b.top(x) + 6, 0), (1, 4, 66), WHITE, finish=LIGHT, region=BODY,
              part="Light Bar")
    if s.nose_cap:
        x = b.xf - 10
        y0 = b.belt
        m.add("Nose Cap Panel", "Box", (b.surf_x(y0 + 18, 1) + 0.5, y0 + 18, 0), (2, 40, 2 * b.half(b.xf - 6) - 8),
              (0.88, 0.88, 0.86), region=BODY, part="Nose Cap", rot=(0, 0, b.normal_deg(y0 + 18, 1)), edge=2, steps=2,
              smooth=True)
    if s.galley_hatch:
        # the rear galley lid: follows the rear slope, hinged at the top, with a handle and two struts
        ya, yc = b.yb + 8, b.yt - 10
        xa, xc = b.surf_x(ya, -1), b.surf_x(yc, -1)
        ln = math.hypot(xc - xa, yc - ya)
        ang = math.degrees(math.atan2(-(xc - xa), yc - ya)) + 180
        m.add("Galley Hatch Lid", "Box", ((xa + xc) / 2 - 1.2, (ya + yc) / 2, 0), (1.6, ln, 2 * b.hw - 6), s.paint,
              paint=True, region=BODY, part="Galley Hatch", rot=(0, 0, ang), edge=1, steps=2, smooth=True)
        m.add("Galley Hatch Handle", "Box", (xa - 2.4, ya + 6, 0), (1.4, 2, 14), CHROME, region=BODY,
              part="Galley Hatch")
    if s.ramp_door:
        ya, yc = b.yb + 2, b.yt - 10
        x = b.surf_x((ya + yc) / 2, -1)
        m.add("Ramp Door Panel", "Box", (x - 0.8, (ya + yc) / 2, 0), (1.8, yc - ya, 2 * b.hw - 10), s.top,
              paint=s.top_paint, region=BODY, part="Ramp Door", edge=1, steps=2, smooth=True)
        for k, z in enumerate((-(b.hw - 12), 0, b.hw - 12)):
            m.add(f"Ramp Hinge {k + 1}", "Round", (x - 1.5, ya + 2, z), (3, 10, 3), DARK, region=BODY,
                  part="Ramp Door", rot=(90, 0, 0))
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Ramp Cable", "Box", (x - 3, (ya + yc) / 2, sz * (b.hw - 8)), (1, yc - ya - 8, 1), STEEL,
                  region=BODY, part="Ramp Door", rot=(0, 0, 8))
        m.add("Ramp Latch", "Box", (x - 2, yc - 8, 0), (1.4, 3, 12), CHROME, region=BODY, part="Ramp Door")
    if s.slide_out:
        c, ln, dep = s.slide_out
        x = b.at(c)
        ya, yc = b.yb + 10, b.yt - 14
        m.add("Slide-out Box", "Box", (x, (ya + yc) / 2, b.hw + dep / 2 - 1), (ln, yc - ya, dep + 2), s.top,
              paint=s.top_paint, region=BODY, part="Slide-out", edge=1.5, steps=2, smooth=True)
        m.add("Slide-out Seal", "Box", (x, (ya + yc) / 2, b.hw + 0.2), (ln + 4, yc - ya + 4, 1), BLACK, region=BODY,
              part="Slide-out")
        m.add("Slide-out Topper", "Round", (x, yc + 3, b.hw + dep / 2), (4, ln, 4), WHITE, region=BODY,
              part="Slide-out", rot=(0, 0, 90))
        m.add("Slide-out Window", "Box", (x, ya + (yc - ya) * 0.62, b.hw + dep + 0.4), (ln * 0.6, (yc - ya) * 0.34, 1),
              GLASS, finish=GLASSF, region=BODY, part="Slide-out")
    # lights
    yl = b.yb + 0.12 * hgt + 4
    xl = b.surf_x(yl, -1)
    for side, sz in (("Left", 1), ("Right", -1)):
        hz = b.side_z(xl + 2, yl)
        if s.modern:
            m.add(f"{side} Tail Light", "Box", (xl - 0.6, yl, sz * (hz - 12)), (2, 12, 6), RED, finish=LIGHT,
                  region=BODY, rot=(0, 0, b.normal_deg(yl, -1)), part="Tail Lights", edge=1, steps=1)
        else:
            m.add(f"{side} Tail Light", "Round", (xl - 0.6, yl, sz * (hz - 10)), (8, 2, 8), RED, finish=LIGHT,
                  region=BODY, rot=(0, 0, 90 + b.normal_deg(yl, -1)), part="Tail Lights")
        ymk = (b.yb + s.marker_y) if s.marker_y else b.yt - 5
        xm0, xm1 = b.flat_range(ymk - 1, ymk + 1)
        for nm_, xx, col in (("Front", xm1 - 2, AMBER), ("Rear", xm0 + 2, RED)):
            zk, lk = b.skin(xx, ymk)
            m.add(f"{side} {nm_} Marker", "Box", (xx, ymk, sz * (zk + 0.4)), (4, 3, 1.4), col, finish=LIGHT,
                  region=BODY, part="Marker Lights", rot=(-sz * lk, 0, 0))
    yr = b.yb + 4
    xb = b.surf_x(yr + 4, -1)
    bw = b.side_z(xb, b.yb + 2) - 8
    m.span("Rear Bumper", "Box", xb - 6, xb - 1, b.yb - 8, b.yb - 1, -bw, bw,
           color=BLACK if s.modern else ALU, region=BODY, edge=1.5, steps=2, smooth=True)
    m.add("License Plate", "Box", (xb - 1.5, b.yb + 8, 8), (1, 10, 20), (0.95, 0.85, 0.30), region=BODY,
          part="Rear Bumper")
    if s.spare == "rear":
        y = b.yb + 0.35 * hgt
        x = b.surf_x(y, -1)
        m.add("Spare Tire", "Wheel", (x - s.tyre_w / 2 - 2, y, -20), (s.td, s.td, s.tyre_w), s.hub, region=BODY,
              rot=(0, 90, 0), smooth=True)
        m.add("Spare Cover", "Round", (x - s.tyre_w - 2.6, y, -20), (s.td * 0.8, 2, s.td * 0.8), s.paint, paint=True,
              region=BODY, rot=(0, 0, 90), part="Spare Tire")


def running_gear(m, b, nm):
    s = b.s
    yfr = b.yb - 2
    hw = b.hw
    rail_z = hw - 14 if not s.wheels_out else hw - 10
    x_end = b.xf - 4 - (s.nose[0] if s.nose and s.hitch == "fifth" else 0)
    if s.hitch != "none":
        for side, sz in (("Left", 1), ("Right", -1)):
            m.span(f"{side} Frame Rail", "Box", b.xr + 6, x_end, yfr - 10, yfr, sz * rail_z, sz * (rail_z + 6),
                   color=BLACK, region=GEAR, part="Frame")
        xs = [b.xr + 10] + [b.xr + 10 + (x_end - b.xr - 20) * k / 4 for k in (1, 2, 3)] + [x_end - 4]
        for k, x in enumerate(xs):
            m.span(f"Cross Member {k + 1}", "Box", x - 2, x + 2, yfr - 9, yfr - 1, -rail_z, rail_z, color=BLACK,
                   region=GEAR, part="Frame")
    # hitch
    if s.hitch == "a":
        for side, sz in (("Left", 1), ("Right", -1)):
            bar3d(m, f"{side} Tongue Rail", (b.xf - 8, yfr - 5, sz * (rail_z + 3)), (b.xf + s.tongue, yfr - 5, sz * 4),
                  9, 5, color=BLACK, region=GEAR, part="Tongue")
        xc = b.xf + s.tongue + 4
        m.add("Coupler Body", "Box", (xc, yfr - 3, 0), (18, 9, 10), BLACK, region=GEAR, part="Coupler", edge=1.5,
              steps=1)
        m.add("Coupler Ball Cup", "Ball", (xc + 8, yfr - 6, 0), (10, 8, 10), STEEL, region=GEAR, part="Coupler", hitch=True)
        m.add("Coupler Latch", "Box", (xc + 2, yfr + 2, 0), (10, 2, 4), (0.85, 0.15, 0.10), region=GEAR,
              part="Coupler")
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Safety Chain", "Box", (xc - 6, yfr - 12, sz * 4), (18, 1.5, 1.5), STEEL, region=GEAR,
                  part="Safety Chains", rot=(0, 0, 30))
        xj = b.xf + s.tongue - 22
        jl = yfr + 30 - G
        m.add("Jack Tube", "Round", (xj, G + 2 + jl / 2, 0), (6, jl - 4, 6), (0.90, 0.90, 0.92), region=GEAR,
              part="Tongue Jack")
        m.add("Jack Crank", "Box", (xj, yfr + 27, 4), (2, 2, 10), BLACK, region=GEAR, part="Tongue Jack")
        m.add("Jack Foot", "Round", (xj, G + 2, 0), (12, 3, 12), BLACK, region=GEAR, part="Tongue Jack")
        m.add("Plug Cable", "Round", (b.xf + s.tongue * 0.6, yfr + 1, 6), (1.6, s.tongue * 0.8, 1.6), BLACK,
              region=ENGINE, rot=(0, 0, 90), part="Plug and Wiring")
        m.add("Plug Head", "Round", (xc - 4, yfr + 1, 8), (4, 6, 4), BLACK, region=ENGINE, rot=(0, 0, 90),
              part="Plug and Wiring")
    elif s.hitch == "fifth":
        nl, nh = s.nose
        xp = b.xf - nl * 0.45
        ynb = b.yb + nh                      # nose underside
        ypin = G + 82                        # pin box plate at pickup bed rail height
        m.span("Pin Box Column", "Box", xp - 14, xp + 14, ypin + 2, ynb, -12, 12, color=BLACK, region=GEAR,
               part="Pin Box", edge=1.5, steps=1)
        m.span("Pin Box Plate", "Box", xp - 20, xp + 16, ypin - 1, ypin + 2, -18, 18, color=BLACK, region=GEAR,
               part="Pin Box")
        m.add("King Pin", "Round", (xp - 4, ypin - 4, 0), (5, 6, 5), STEEL, region=GEAR, part="Pin Box", hitch=True)
        for side, sz in (("Left", 1), ("Right", -1)):
            xj = b.xf - nl + 8
            m.add(f"{side} Landing Jack", "Box", (xj, (G + b.yb) / 2 + 2, sz * (hw - 8)), (5, b.yb - G - 6, 5), BLACK,
                  region=GEAR, part="Landing Jacks")
            m.add(f"{side} Landing Foot", "Box", (xj, G + 1.5, sz * (hw - 8)), (12, 3, 12), BLACK, region=GEAR,
                  part="Landing Jacks")
        m.add("Plug Cable", "Round", (xp + 10, ypin + 8, 10), (1.6, 20, 1.6), BLACK, region=ENGINE, rot=(0, 0, 90),
              part="Plug and Wiring")
    else:
        # truck camper: four corner jacks standing on the ground
        for k, (x, sz) in enumerate(((b.xr + 12, 1), (b.xr + 12, -1), (b.xf - s.nose[0] - 6, 1),
                                     (b.xf - s.nose[0] - 6, -1))):
            z = sz * (b.half(x) + 7)
            yt = b.yb + 60
            m.add(f"Camper Jack {k + 1}", "Box", (x, (G + yt) / 2, z), (6, yt - G - 2, 6), BLACK, region=GEAR,
                  part="Camper Jacks")
            m.add(f"Camper Jack {k + 1} Bracket", "Box", (x, yt - 8, sz * (b.half(x) + 3)), (8, 14, 8), STEEL,
                  region=GEAR, part="Camper Jacks")
            m.add(f"Camper Jack {k + 1} Foot", "Round", (x, G + 2, z), (12, 3, 12), BLACK, region=GEAR,
                  part="Camper Jacks")
            m.add(f"Camper Jack {k + 1} Crank", "Box", (x, yt - 2, z), (2, 4, 8), CHROME, region=GEAR,
                  part="Camper Jacks")
        m.add("Plug Cable", "Round", (b.xf - s.nose[0] - 2, b.yb + 20, 20), (1.6, 30, 1.6), BLACK, region=ENGINE,
              part="Plug and Wiring")
        return
    if s.hitch == "a":
        for k, (x, sz) in enumerate(((b.xr + 14, 1), (b.xr + 14, -1), (b.xf - 14, 1), (b.xf - 14, -1))):
            m.add(f"Stabilizer Jack {k + 1}", "Box", (x, yfr - 12, sz * (rail_z + 2)), (4, 18, 4), STEEL, region=GEAR,
                  part="Stabilizer Jacks", rot=(0, 0, 25 if x > 0 else -25))
    # axles and wheels
    R = s.td / 2
    yw = G + R
    xa = b.at(s.ax_at)
    gap = s.td + 8
    axl = [xa] if s.axles == 1 else [xa + gap / 2, xa - gap / 2]
    zw_mag = (hw + 8 + s.tyre_w / 2) if s.wheels_out else (hw - 4)
    for i, x in enumerate(axl):
        tag = "" if s.axles == 1 else (" Front" if i == 0 else " Rear")
        m.add(f"Axle Tube{tag}", "Round", (x, yw, 0), (6, 2 * zw_mag - 8, 6), DARK, region=GEAR, rot=(90, 0, 0),
              part="Axle")
        for side, sz in (("Left", 1), ("Right", -1)):
            m.span(f"{side} Leaf Spring{tag}", "Box", x - 22, x + 22, yw + 3, min(yfr - 10, yw + 3 + max(4, yfr - yw - 14)),
                   sz * rail_z, sz * (rail_z + 5), color=DARK, region=GEAR, part="Leaf Springs", edge=0.8, steps=1)
            if yfr - 10 - (yw + 8) > 2:
                m.add(f"{side} Spring Hanger{tag}", "Box", (x, (yw + yfr - 10) / 2 + 2, sz * (rail_z + 2.5)),
                      (6, yfr - 10 - yw - 4, 4), BLACK, region=GEAR, part="Leaf Springs")
            zw = sz * zw_mag
            wpart = f"{side} Wheel" if s.axles == 1 else f"{side} Wheels"
            lug_wheel(m, f"{side} Wheel{tag}", x, zw, s.td, s.tyre_w, hub=s.hub, part=wpart)
            if s.hubcaps:
                m.add(f"{side} Hubcap{tag}", "Ball", (x, yw, zw + sz * (s.tyre_w / 2 + 1.5)), (s.td * 0.35, s.td * 0.35, 5),
                      CHROME, region=GEAR, part="Hubcaps")
            m.add(f"{side} Hub Drum{tag}", "Round", (x, yw, sz * (zw_mag - s.tyre_w / 2 - 4)), (18, 6, 18), DARK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} Hub")
            m.add(f"{side} Brake Backing{tag}", "Round", (x, yw, sz * (zw_mag - s.tyre_w / 2 - 8)), (16, 2, 16), BLACK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} Brake")
    # fenders
    x0, x1 = min(axl), max(axl)
    for side, sz in (("Left", 1), ("Right", -1)):
        if s.fender == "flare":
            pts = arc_pts((x0 + x1) / 2, yw, R + 3, R + 9, 0, 180, 16)
            pts = [(x if x < (x0 + x1) / 2 - 1 else x, y) for x, y in pts]
            zz = zw_mag + s.tyre_w / 2 + 2
            m.outline(f"{side} Fender", arc_pts(x0, yw, R + 3, R + 8, 0, 180, 16) if s.axles == 1 else
                      [(x0 - R - 8, yw), (x0 - R - 3, yw)] + [(x0 - R - 3 + (x1 - x0 + 2 * R + 6) * k / 8, yw + R + 3) for k in range(9)]
                      + [(x1 + R + 3, yw), (x1 + R + 8, yw), (x1 + R + 8, yw + 2)] +
                      [(x1 + R + 8 - (x1 - x0 + 2 * R + 16) * k / 8, yw + R + 8) for k in range(9)] + [(x0 - R - 8, yw + 2)],
                      sz * (zz - s.tyre_w - 4) if sz > 0 else -(zz + 1), sz * (zz + 1) if sz > 0 else -(zz - s.tyre_w - 4),
                      color=BLACK, region=GEAR, part="Fenders", smooth=True)
        elif s.axles == 1:
            col = ALU if s.fender == "alu" else BLACK
            z0, z1 = (zw_mag - 10, zw_mag + 5) if s.wheels_out else (hw - 12, hw + 1)
            m.outline(f"{side} Fender", arc_pts(x0, yw, R + 3, R + 5, 10, 170, 14),
                      sz * z0 if sz > 0 else -z1, sz * z1 if sz > 0 else -z0, color=col, region=GEAR, part="Fenders",
                      smooth=True)
        else:
            col = ALU if s.fender == "alu" else BLACK
            pts = arc_pts(x1, yw, R + 3, R + 5, 10, 90, 7)[:8] + []
            band = [(x0 - R - 5, yw), (x0 - R - 3, yw)] + [(x0 + (R + 3) * math.cos(math.radians(a)), yw + (R + 3) * math.sin(math.radians(a))) for a in range(170, 90, -16)]
            band += [(x1 + (R + 3) * math.cos(math.radians(a)), yw + (R + 3) * math.sin(math.radians(a))) for a in range(90, 9, -16)]
            band += [(x1 + R + 5, yw + 2)] + [(x1 + (R + 5) * math.cos(math.radians(a)), yw + (R + 5) * math.sin(math.radians(a))) for a in range(10, 91, 16)]
            band += [(x0 + (R + 5) * math.cos(math.radians(a)), yw + (R + 5) * math.sin(math.radians(a))) for a in range(90, 171, 16)]
            del pts
            z0, z1 = hw - 12, hw + 1
            m.outline(f"{side} Fender", band, sz * z0 if sz > 0 else -z1, sz * z1 if sz > 0 else -z0, color=col,
                      region=GEAR, part="Fenders", smooth=True)


def systems(m, b, nm):
    s = b.s
    yfr = b.yb - 2
    hgt = b.yt - b.yb
    ax = b.at(s.ax_at)
    if s.hitch == "a":
        for k in range(s.propane):
            xp = b.xf + s.tongue * (0.45 if s.propane == 1 else 0.36)
            zp = 0 if s.propane == 1 else (14 if k == 0 else -14)
            m.add(nm("Propane Bottle"), "Round", (xp, yfr + 16, zp), (24, 30, 24), WHITE, region=ENGINE,
                  part="Propane Tank", smooth=True)
            m.add(nm("Propane Collar"), "Round", (xp, yfr + 34, zp), (14, 6, 14), WHITE, region=ENGINE,
                  part="Propane Tank")
        m.add("Regulator Body", "Box", (b.xf + s.tongue * 0.45 - (6 if s.propane > 1 else 0), yfr + 40, 0), (6, 4, 6),
              (0.45, 0.45, 0.47), region=ENGINE, part="Regulator")
        if s.tongue_box:
            m.span("Tongue Box", "Box", b.xf + 2, b.xf + s.tongue * 0.3, yfr, yfr + 26, -(b.hw - 26), b.hw - 26,
                   color=BLACK, region=BODY, part="Tongue Box", edge=1.5, steps=1)
        if s.jerry_cans:
            for k, z in enumerate((22, -22)):
                m.add(f"Jerry Can {k + 1}", "Box", (b.xf + s.tongue * 0.56, yfr + 16, z), (8, 26, 18),
                      (0.30, 0.40, 0.22), region=BODY, part="Jerry Cans", edge=1.5, steps=1)
        xbat = b.xf + s.tongue * 0.18 if not s.tongue_box else b.xf + s.tongue * 0.66
        m.add("Battery Box", "Box", (xbat, yfr + 6, 0), (16, 14, 22), BLACK, region=ENGINE, part="Battery", edge=1.5,
              steps=1)
    else:
        # propane and battery in a side compartment at the front
        x = b.xf - (s.nose[0] if s.nose else 20) - 20
        z = b.side_z(x, b.yb + 22)
        m.add("Propane Door", "Box", (x, b.yb + 22, z + 0.3), (30, 30, 1), (0.85, 0.85, 0.82), region=ENGINE,
              part="Propane Tank")
        for k in range(min(2, s.propane)):
            m.add(nm("Propane Bottle"), "Round", (x - 8 + 16 * k, b.yb + 22, z - 14), (14, 28, 14), WHITE,
                  region=ENGINE, part="Propane Tank")
        m.add("Regulator Body", "Box", (x, b.yb + 40, z - 10), (6, 4, 6), (0.45, 0.45, 0.47), region=ENGINE,
              part="Regulator")
        m.add("Battery Box", "Box", (x, b.yb + 10, -(z - 14)), (16, 14, 22), BLACK, region=ENGINE, part="Battery",
              edge=1.5, steps=1)
    if s.spare == "tongue" and s.hitch == "a":
        m.add("Spare Tire", "Wheel", (b.xf + s.tongue * 0.5, yfr + 6, 0), (s.td, s.td, s.tyre_w), s.hub, region=BODY,
              rot=(90, 0, 0), smooth=True)
    if s.hitch != "none":
        m.span("Water Tank Body", "Box", ax - 70, ax - 40, yfr - 14, yfr - 2, -20, 20, color=(0.85, 0.85, 0.80),
               region=ENGINE, part="Water Tank", edge=2, steps=1)
    else:
        m.span("Water Tank Body", "Box", b.xr + 30, b.xr + 70, b.yb + 2, b.yb + 14, -10, 20, color=(0.85, 0.85, 0.80),
               region=ENGINE, part="Water Tank", edge=2, steps=1)
    xs_ = b.flat_range(b.yb + 8, b.belt)
    xfu = min(xs_[1] - 10, max(xs_[0] + 10, ax + 40))
    xwh = min(xs_[1] - 10, max(xs_[0] + 10, ax - 44))
    yv = b.yb + 0.25 * hgt
    zs = b.side_z(xfu, yv)
    m.add("Furnace Vent", "Box", (xfu, yv, zs + 0.4), (12, 10, 1), (0.85, 0.85, 0.82), region=ENGINE, part="Furnace")
    m.add("Furnace Box", "Box", (xfu, yv, zs - 10), (18, 16, 18), DARK, region=ENGINE, part="Furnace")
    if s.L > 200:
        m.add("Water Heater Door", "Box", (xwh, yv, zs + 0.4), (14, 14, 1), (0.85, 0.85, 0.82), region=ENGINE,
              part="Water Heater")
        m.add("Water Heater Tank", "Round", (xwh, yv, zs - 10), (14, 16, 14), WHITE, region=ENGINE,
              part="Water Heater", rot=(90, 0, 0))


# ---------------------------------------------------------------- inside ----------------------------------------
class Inside:
    def __init__(self, m, b, pal, nm):
        self.m, self.b, self.pal, self.nm = m, b, pal, nm
        s = b.s
        self.yf = b.yb + 2
        self.yc = (G + s.ceiling) if s.ceiling else b.yt - 4
        self.zw = (s.narrow - 4) if s.narrow else b.hw - 4

    def add(self, base, shape, x0, x1, y0, y1, z0, z1, col, part, **kw):
        b = self.b
        y1 = min(y1, min(b.top(x0), b.top(x1), b.top((x0 + x1) / 2)) - 3)
        if y1 - y0 < 1:
            return
        lim = min(b.inner(x, y) for x in (x0, x1) for y in (y0 + 0.5, y1))
        z0, z1 = max(z0, -lim), min(z1, lim)
        if z1 - z0 < 1:
            return
        self.m.span(self.nm(base), shape, x0, x1, y0, y1, z0, z1, color=col, region=BODY, part=part, **kw)

    def zone(self, side):
        """(z0, z1) for a side: L = left wall half, R = right wall half, B = both (full width)."""
        zw = self.zw
        if side == "L":
            return (zw * 0.18, zw)
        if side == "R":
            return (-zw, -zw * 0.18)
        return (-zw, zw)

    def floor(self, x0, x1, col=None, name="Floor Covering"):
        self.add(name, "Box", x0, x1, self.b.yb - 1, self.yf, -(self.zw + 1), self.zw + 1, col or self.pal["floor"],
                 "Floor")

    def lamp(self, x):
        self.m.add(self.nm("Ceiling Lamp"), "Round", (x, min(self.yc, self.b.top(x) - 4) - 2, 0), (12, 3, 12), LIGHTC, finish=LIGHT,
                   region=BODY, part="Inside Lights")

    def bed(self, x0, x1, side="B", y=16, pillow_at=-1):
        z0, z1 = self.zone(side) if side != "B" else (-self.zw, self.zw)
        yf, p = self.yf, self.pal
        self.add("Bed Base", "Box", x0, x1, yf, yf + y, z0, z1, p["wood"], "Bed")
        self.add("Mattress", "Box", x0 + 1, x1 - 1, yf + y, yf + y + 9, z0 + 1, z1 - 1, p["mattress"], "Bed", edge=2,
                 steps=1)
        xp = x0 + 9 if pillow_at < 0 else x1 - 9
        self.add("Pillow", "Box", xp - 5, xp + 5, yf + y + 9, yf + y + 14, z0 + 8, z1 - 8, WHITE, "Bed", edge=2, steps=1)
        self.add("Blanket", "Box", (x0 + x1) / 2 - (x1 - x0) * 0.1, x1 - 2 if pillow_at < 0 else x0 + 2 + (x1 - x0) * 0.5,
                 yf + y + 9, yf + y + 10.5, z0 + 1.5, z1 - 1.5, p["curtain"], "Bed")

    def bed_raised(self, x0, x1, y):
        """A bed up in a raised nose (fifth wheel, truck camper): y = mattress platform height."""
        p = self.pal
        self.add("Bed Platform", "Box", x0, x1, y - 3, y, -self.zw, self.zw, p["wood"], "Bed")
        self.add("Mattress", "Box", x0 + 1, x1 - 2, y, y + 8, -self.zw + 2, self.zw - 2, p["mattress"], "Bed", edge=2,
                 steps=1)
        self.add("Pillow", "Box", x1 - 14, x1 - 4, y + 8, y + 13, -self.zw + 10, self.zw - 10, WHITE, "Bed", edge=2,
                 steps=1)

    def dinette(self, x0, x1, side="B"):
        z0, z1 = self.zone(side)
        yf, p = self.yf, self.pal
        bl = min(22, (x1 - x0) * 0.32)
        for k, (a, c, back) in enumerate(((x0, x0 + bl, x0 + 3), (x1 - bl, x1, x1 - 3))):
            self.add("Bench", "Box", a, c, yf, yf + 17, z0, z1, p["wood"], "Dinette")
            self.add("Bench Cushion", "Box", a, c, yf + 17, yf + 22, z0 + 1, z1 - 1, p["cushion"], "Dinette", edge=1.5,
                     steps=1)
            bx = (a, a + 4) if k == 0 else (c - 4, c)
            self.add("Bench Back", "Box", bx[0], bx[1], yf + 22, yf + 44, z0 + 1, z1 - 1, p["cushion"], "Dinette",
                     edge=1.5, steps=1)
        self.add("Table Top", "Box", x0 + bl + 1, x1 - bl - 1, yf + 30, yf + 32, z0 + 3, z1 - 3, p["counter"], "Table",
                 edge=0.6, steps=1)
        self.m.add(self.nm("Table Leg"), "Round", ((x0 + x1) / 2, yf + 15, (z0 + z1) / 2), (3, 30, 3), ALU,
                   region=BODY, part="Table")

    def galley(self, x0, x1, side, cold="icebox", micro=False):
        z0, z1 = self.zone(side)
        yf, p = self.yf, self.pal
        wall = z1 if side == "L" else z0
        zin = (z1 - 22, z1) if side == "L" else (z0, z0 + 22)
        cl = 22 if (x1 - x0) > 60 else 0
        cx1 = x1 - cl
        self.add("Counter Base", "Box", x0, cx1, yf, yf + 36, zin[0], zin[1], p["wood"], "Cabinets")
        self.add("Counter Top", "Box", x0 - 1, cx1 + 1, yf + 36, yf + 38, zin[0] - 1, zin[1], p["counter"], "Cabinets")
        zm = (zin[0] + zin[1]) / 2
        self.m.add(self.nm("Sink Bowl"), "Box", (x0 + 12, yf + 37.5, zm), (14, 2, 12), ALU, region=BODY, part="Sink")
        self.m.add(self.nm("Faucet"), "Round", (x0 + 12, yf + 43, wall - (2 if side == "L" else -2) * 1.5),
                   (2, 10, 2), CHROME, region=BODY, part="Sink")
        if cx1 - x0 > 34:
            self.m.add(self.nm("Stove Top"), "Box", (cx1 - 12, yf + 38.5, zm), (18, 1.5, 16), BLACK, region=BODY,
                       part="Stove")
            for k, (dx_, dz_) in enumerate(((-4, -4), (4, -4), (-4, 4))):
                self.m.add(self.nm("Burner"), "Round", (cx1 - 12 + dx_, yf + 39.6, zm + dz_), (5, 1, 5), DARK,
                           region=BODY, part="Stove")
        if not cl and cx1 - x0 >= 30:
            # short galley: a small cold box behind a door in the counter front
            prt = "Icebox" if cold == "icebox" else "Fridge"
            zf = zin[0] - 0.8 if side == "L" else zin[1] + 0.8
            self.m.add(self.nm(prt + " Door"), "Box", (x1 - 12, yf + 18, zf), (18, 26, 1.6),
                       CREAM if prt == "Icebox" else WHITE, region=BODY, part=prt, edge=1)
            self.m.add(self.nm(prt + " Handle"), "Box", (x1 - 12, yf + 27, zf - 1.2 if side == "L" else zf + 1.2),
                       (10, 2, 1.2), CHROME, region=BODY, part=prt)
        if cl:
            if cold == "icebox":
                self.add("Icebox", "Box", x1 - cl + 1, x1, yf, yf + 52, zin[0], zin[1], CREAM, "Icebox", edge=1.5,
                         steps=1)
                self.m.add(self.nm("Icebox Handle"), "Box", (x1 - cl / 2, yf + 40, zin[0] - 0.6 if side == "L" else zin[1] + 0.6),
                           (10, 2, 1.2), CHROME, region=BODY, part="Icebox")
            else:
                yt_ = min(self.yc - 4, yf + 92)
                col = BLACK if self.b.s.era in ("10s",) else WHITE
                self.add("Fridge", "Box", x1 - cl + 1, x1, yf, yt_, zin[0], zin[1], col, "Fridge", edge=1, steps=1)
                self.m.add(self.nm("Fridge Handle"), "Box", (x1 - cl + 4, (yf + yt_) / 2, zin[0] - 0.6 if side == "L" else zin[1] + 0.6),
                           (1.2, 26, 1.2), CHROME, region=BODY, part="Fridge")
        yo = self.yc
        if yo - (yf + 70) > 12:
            self.add("Overhead Cabinets", "Box", x0, x1 - cl, yo - 22, yo, (zin[0] + 4) if side == "L" else zin[0],
                     zin[1] if side == "L" else zin[1] - 4, p["wood"], "Cabinets")
            if micro:
                self.add("Microwave", "Box", cx1 - 25, cx1 - 3, yo - 32, yo - 20, zm - 8, zm + 8, BLACK, "Microwave",
                         edge=1, steps=1)

    def sofa(self, x0, x1, side):
        z0, z1 = self.zone(side)
        yf, p = self.yf, self.pal
        zin = (z1 - 22, z1) if side == "L" else (z0, z0 + 22)
        wall = (z1 - 5, z1) if side == "L" else (z0, z0 + 5)
        self.add("Sofa Base", "Box", x0, x1, yf, yf + 16, zin[0], zin[1], p["cushion"], "Sofa", edge=1.5, steps=1)
        self.add("Sofa Seat", "Box", x0 + 1, x1 - 1, yf + 16, yf + 21, zin[0] + 1, zin[1] - 1, p["cushion"], "Sofa",
                 edge=2, steps=1)
        self.add("Sofa Back", "Box", x0 + 1, x1 - 1, yf + 21, yf + 44, wall[0], wall[1], p["cushion"], "Sofa", edge=2,
                 steps=1)
        for k, x in enumerate((x0, x1 - 4)):
            self.add("Sofa Arm", "Box", x, x + 4, yf + 16, yf + 28, zin[0], zin[1], p["cushion"], "Sofa", edge=1.5,
                     steps=1)

    def bath(self, x0, x1, side):
        z0, z1 = self.zone(side)
        p = self.pal
        zin = (z1 - 30, z1) if side == "L" else (z0, z0 + 30)
        top = self.yc - 1
        self.add("Bath Wall", "Box", x0, x0 + 2, self.yf, top, zin[0], zin[1], p["wall"], "Bathroom")
        self.add("Bath Wall", "Box", x1 - 2, x1, self.yf, top, zin[0], zin[1], p["wall"], "Bathroom")
        zi = zin[0] if side == "L" else zin[1]
        self.add("Bath Door", "Box", x0 + 2, x1 - 2, self.yf, top - 6, zi - 1, zi + 1, p["wood"], "Bathroom")
        self.m.add(self.nm("Bath Door Knob"), "Ball", (x1 - 8, self.yf + 40, zi + (-1.5 if side == "L" else 1.5)),
                   (2, 2, 2), CHROME, region=BODY, part="Bathroom")
        self.m.add(self.nm("Toilet"), "Round", ((x0 + x1) / 2, self.yf + 8, (zin[0] + zin[1]) / 2), (14, 16, 16),
                   WHITE, region=BODY, part="Bathroom")

    def wardrobe(self, x0, x1, side):
        z0, z1 = self.zone(side)
        zin = (z1 - 24, z1) if side == "L" else (z0, z0 + 24)
        self.add("Wardrobe", "Box", x0, x1, self.yf, self.yc - 1, zin[0], zin[1], self.pal["wood"], "Cabinets")

    def bunks(self, x0, x1):
        p, yf = self.pal, self.yf
        for k, y in enumerate((yf + 14, yf + 52)):
            if y + 12 > self.yc - 6:
                continue
            self.add("Bunk Board", "Box", x0, x1, y - 2, y, -self.zw, self.zw, p["wood"], "Bunks")
            self.add("Bunk Mattress", "Box", x0 + 1, x1 - 1, y, y + 7, -self.zw + 1, self.zw - 1, p["mattress"],
                     "Bunks", edge=2, steps=1)
        self.add("Bunk Post", "Box", x1 - 3, x1, yf, min(self.yc - 1, yf + 80), -self.zw * 0.1 - 2, -self.zw * 0.1,
                 p["wood"], "Bunks")

    def garage(self, x0, x1):
        """Toy hauler garage: rubber floor, fold-up couches on both walls, tie-down rings, a fuel station."""
        yf, p = self.yf, self.pal
        self.add("Garage Floor", "Box", x0, x1, self.b.yb - 1, yf, -self.zw, self.zw, (0.18, 0.18, 0.20), "Floor")
        for side in ("L", "R"):
            z0, z1 = self.zone(side)
            zin = (z1 - 14, z1) if side == "L" else (z0, z0 + 14)
            self.add("Fold-up Couch", "Box", x0 + 6, x1 - 10, yf + 50, yf + 54, zin[0], zin[1], p["cushion"], "Sofa")
            self.add("Couch Back", "Box", x0 + 6, x1 - 10, yf + 54, yf + 76, (zin[1] - 4) if side == "L" else zin[0],
                     zin[1] if side == "L" else zin[0] + 4, p["cushion"], "Sofa")
        for k in range(4):
            x = x0 + 12 + (x1 - x0 - 24) * (k % 2)
            z = (self.zw - 6) * (1 if k < 2 else -1)
            self.m.add(self.nm("Tie-Down Ring"), "Round", (x, yf + 1, z), (5, 1.5, 5), STEEL, region=BODY,
                       part="Tie-Downs")


def interior(m, b, pal, nm):
    s = b.s
    ins = Inside(m, b, pal, nm)
    if s.inside_x:
        x0, x1 = s.inside_x
    else:
        ym = b.yb + 0.45 * (b.yt - b.yb)
        x0, x1 = b.surf_x(ym, -1) + 4, b.surf_x(ym, 1) - 4
        if s.nose and s.hitch != "a":
            x1 = min(x1, b.xf - s.nose[0] - 2)
    ins.floor(x0, x1)
    zones = s.layout or [("bed", 0.3), ("galley_L|dinette_R", 0.4), ("dinette", 0.3)]
    tot = sum(w for _, w in zones)
    x = x0
    for name, w in zones:
        ln = (x1 - x0) * w / tot
        a, c = x, x + ln
        for item in name.split("|"):
            kind, _, side = item.partition("_")
            side = side or "B"
            if kind == "bed":
                ins.bed(a + 1, c - 1, side, pillow_at=-1 if a < (x0 + x1) / 2 else 1)
            elif kind == "dinette":
                ins.dinette(a + 1, c - 1, side)
            elif kind == "galley":
                ins.galley(a + 1, c - 1, side, cold="fridge" if s.modern or s.era in ("80s", "90s", "00s", "10s") else "icebox",
                           micro=s.modern)
            elif kind == "sofa":
                ins.sofa(a + 1, c - 1, side)
            elif kind == "bath":
                ins.bath(a, c, side)
            elif kind == "wardrobe":
                ins.wardrobe(a + 1, c - 1, side)
            elif kind == "bunks":
                ins.bunks(a + 1, c - 1)
            elif kind == "garage":
                ins.garage(a, c)
            elif kind == "aisle":
                pass
            else:
                raise ValueError(kind)
        x = c
    nl = max(1, int((x1 - x0) / 110))
    for k in range(nl):
        ins.lamp(x0 + (x1 - x0) * (k + 0.5) / nl)
    return ins


def finish(m, b, extra_bolts=None, extra_deps=()):
    """Frame, modernize, bolt rules and take-apart order."""
    s = b.s
    g = {"kind": "camper", "bolt_counts": {}, "extra_bolts": {}}
    parts = {p.get("part") or p["name"] for p in m.pieces}
    for prt in parts:
        g["bolt_counts"][prt] = BOLTS.get(prt, 2)
    if s.axles == 1:
        for side in ("Left", "Right"):
            g["extra_bolts"][f"{side} Wheel"] = lambda mm, part: lug_ring(mm, part, 5)
    else:
        for side in ("Left", "Right"):
            g["extra_bolts"][f"{side} Wheels"] = (lambda sd: lambda mm, part: lug_ring(mm, f"{sd} Wheel Front", 4)
                                                  + lug_ring(mm, f"{sd} Wheel Rear", 4))(side)
    g["bolt_counts"].update(extra_bolts or {})
    names = {p["name"] for p in m.pieces}
    rails = [n for n in ("Left Frame Rail", "Right Frame Rail") if n in names]
    rails += sorted(n for n in names if n.startswith("Cross Member"))
    if rails:
        frame(m, *rails)
    modernize(m)
    rules = rules_with(m, g, CAMPER_PRICES)
    dep = dep_adder(rules)
    w = "Wheel" if s.axles == 1 else "Wheels"
    for sd in ("Left", "Right"):
        dep(f"{sd} {w}", "attach", [f"{sd} Hub"])
        dep(f"{sd} Hub", "remove", [f"{sd} {w}"])
        dep(f"{sd} Hub", "attach", [f"{sd} Brake"])
        dep(f"{sd} Brake", "remove", [f"{sd} Hub"])
    dep("Screen Door", "attach", ["Door"])
    dep("Door", "remove", ["Screen Door"])
    dep("Regulator", "attach", ["Propane Tank"])
    dep("Propane Tank", "remove", ["Regulator"])
    dep("Table", "attach", ["Dinette"])
    dep("Dinette", "remove", ["Table"])
    dep("Sink", "attach", ["Cabinets"])
    dep("Stove", "attach", ["Cabinets"])
    dep("Microwave", "attach", ["Cabinets"])
    dep("Cabinets", "remove", ["Sink", "Stove", "Microwave"])
    dep("Axle", "remove", ["Left Hub", "Right Hub", "Leaf Springs"])
    dep("Leaf Springs", "attach", ["Axle"])
    dep("Regulator", "remove", ["Plug and Wiring"])
    for a, k, ns in extra_deps:
        dep(a, k, ns)
    m.rules = rules
    return m


def build(s, top_fn=None, after=None):
    """Build a camper from its spec. top_fn(m, b, nm) replaces the upper shell (pop-ups); after(m, b, nm, ins) adds
    the camper's own touches before the rules are made."""
    m = Model(s.name)
    m.engine = ""
    b = Body(s)
    b.std_shell = top_fn is None
    nm = Names(m)
    pal = PALETTES[s.era]
    if top_fn is None:
        body(m, b, nm)
    else:
        top_fn(m, b, nm)
    dx = openings(m, b, pal, nm)
    extras(m, b, pal, dx, nm)
    running_gear(m, b, nm)
    systems(m, b, nm)
    ins = interior(m, b, pal, nm)
    if after:
        after(m, b, nm, ins)
    return finish(m, b)
