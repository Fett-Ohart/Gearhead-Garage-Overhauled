"""Campers (kind "camper", ids 800-849: no engine, a hitch, an INTERIOR tab). Run: python3 -I rigs_campers.py <out> [stem]
64 game units a metre, +x front (the tongue), +z the left (road) side; the door is on the right (curb) side.

Workshop tabs on a camper: ENGINE holds its systems (battery, propane, water, furnace, wiring, brakes controller),
BODY the outside (shell, windows, door, awning, lights, trim), RUNNING GEAR the frame, tongue, axle and wheels, and
INTERIOR (the Body tab's inside view) the furniture: dinette, bed, galley, cabinets, lamps."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402
from kit import modernize, tally, lug_ring  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, lug_wheel, rules_with, dep_adder, save_kind  # noqa: E402

CREAM = (0.93, 0.91, 0.84)
TURQ = (0.20, 0.62, 0.62)
BIRCH = (0.78, 0.62, 0.40)
FORMICA = (0.86, 0.80, 0.62)
LINO = (0.55, 0.20, 0.18)
CUSHION = (0.75, 0.30, 0.22)
CURTAIN = (0.92, 0.80, 0.40)

CAMPER_PRICES = {
    "Dinette": (30, 260), "Bed": (25, 220), "Stove": (15, 140), "Icebox": (20, 180), "Sink": (10, 90),
    "Water Tank": (15, 120), "Furnace": (30, 260), "Cabinets": (30, 300), "Curtains": (4, 40), "Inside Lights": (4, 50),
    "Battery": (10, 80), "Shell": (300, 2400), "Front Window": (15, 160), "Side Windows": (15, 180),
    "Rear Window": (10, 120), "Door": (40, 320), "Screen Door": (10, 90), "Awning": (25, 240), "Roof Vent": (5, 60),
    "Tail Lights": (4, 50), "Marker Lights": (3, 30), "Entry Step": (5, 50), "Trim": (10, 120), "Wings": (10, 140),
    "Frame": (100, 800), "Tongue": (30, 260), "Coupler": (10, 90), "Safety Chains": (3, 30), "Tongue Jack": (10, 90),
    "Stabiliser Jacks": (10, 120), "Axle": (40, 340), "Leaf Springs": (15, 120), "Left Hub": (8, 70),
    "Right Hub": (8, 70), "Left Brake": (10, 90), "Right Brake": (10, 90), "Left Wheel": (15, 150),
    "Right Wheel": (15, 150), "Propane Tank": (15, 120), "Regulator": (4, 40), "Plug and Wiring": (4, 50),
    "Spare Tire": (15, 120), "Rear Bumper": (8, 80), "Fenders": (10, 90), "Water Heater": (25, 220), "Floor": (20, 200),
    "Hubcaps": (4, 50), "Table": (8, 70),
}
INSIDE = ["Dinette", "Bed", "Stove", "Icebox", "Sink", "Cabinets", "Curtains", "Inside Lights", "Table", "Floor"]


def canned_ham(name, *, paint=TURQ, L_body=250, W=124, H=150, tongue=52, front_r=60, rear_r=44, floor=30,
               wings=True, belt=None, top_color=CREAM):
    """A classic canned-ham travel trailer: a rounded front sloping back to a flat-topped roof, a rounder rear, the
    body two-tone (painted lower, cream upper) split by a polished belt moulding, a big front window, a curb-side door,
    a single axle under the middle, an A-frame tongue with a propane bottle and the jack. wings: the little polished
    wings on the rear upper corners."""
    m = Model(name)
    m.engine = ""
    xf, xr = L_body / 2 - 20, -L_body / 2 - 20    # body front / back (the tongue runs ahead of xf)
    hw = W / 2
    yb = G + floor                                # body bottom
    yt = G + H                                    # roof top
    belt = yb + 0.42 * (yt - yb) if belt is None else belt
    td = 40                                       # 15 in. tyres on a small trailer
    R = td / 2
    ax = (xf + xr) / 2 - 12                       # axle a little behind the middle
    yw = G + R

    def top(x):
        """The roof line seen from the side: a quarter ellipse down to the front and rear."""
        if x > xf - front_r:
            u = (x - (xf - front_r)) / front_r
            return yb + 26 + (yt - yb - 26) * math.sqrt(max(0.0, 1 - u * u))
        if x < xr + rear_r:
            u = ((xr + rear_r) - x) / rear_r
            return yb + 18 + (yt - yb - 18) * math.sqrt(max(0.0, 1 - u * u))
        return yt

    def bottom(x):
        if x > xf - 16:
            u = (x - (xf - 16)) / 16
            return yb + 16 * (1 - math.sqrt(max(0.0, 1 - u * u)))
        if x < xr + 12:
            u = ((xr + 12) - x) / 12
            return yb + 12 * (1 - math.sqrt(max(0.0, 1 - u * u)))
        return yb

    xs_ = [xr + 0.01] + [xr + rear_r * (1 - math.cos(math.radians(a))) for a in (12, 25, 40, 55, 70, 85)]
    xs_ += [xr + rear_r + (xf - front_r - xr - rear_r) * k / 4 for k in range(5)]
    xs_ += [xf - front_r + front_r * math.sin(math.radians(a)) for a in (15, 30, 45, 60, 72, 82, 89)] + [xf - 0.01]

    # lower (painted) shell up to the belt and the cream upper over it: one shell each, same sections
    lo, up = [], []
    for x in xs_:
        b, t = bottom(x), top(x)
        tb = min(t, belt)
        if tb - b > 1:
            lo.append((x, b, tb, hw, hw, 0.12))
        if t - belt > 1:
            up.append((x, max(belt, b), t, hw, hw - 3, 0.35))
    shell(m, "Lower Shell", lo, paint=True, color=paint, part="Shell")
    shell(m, "Upper Shell", up, color=top_color, part="Shell")
    # end caps where the ends drop below the belt line
    # polished belt moulding all round (sides as strips, ends follow the shell)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Belt Moulding", "Box", ((xf + xr) / 2, belt, sz * (hw + 0.4)), (xf - xr - 18, 3, 1.4), ALU,
              region=BODY, part="Trim", edge=0.6, steps=1, smooth=True)
        m.add(f"{side} Drip Rail", "Box", ((xf + xr) / 2 - 6, yt - 10, sz * (hw - 1.5)), (xf - xr - front_r - rear_r + 26,
              1.6, 1.4), ALU, region=BODY, part="Trim")
        m.add(f"{side} Badge", "Box", (xf - front_r + 4, belt + 10, sz * (hw + 0.3)), (26, 6, 1), ALU, region=BODY,
              part="Trim", rot=(0, 0, 8))
    # front window: a wide, curved, louvred window on the front slope
    yfw0, yfw1 = belt + 6, belt + 34
    xfw = lambda y: xf - front_r + front_r * math.sqrt(max(0.0, 1 - ((y - yb - 26) / (yt - yb - 26)) ** 2))
    m.add("Front Window", "Box", (xfw((yfw0 + yfw1) / 2) + 0.6, (yfw0 + yfw1) / 2, 0), (2, yfw1 - yfw0, 2 * hw - 30),
          GLASS, finish=GLASSF, region=BODY, rot=(0, 0, 52), edge=1, steps=2, smooth=True)
    for k in range(4):
        y = yfw0 + 4 + k * 7
        m.add(f"Louvre {k + 1}", "Box", (xfw(y) + 1.6, y, 0), (1.2, 1.4, 2 * hw - 32), ALU, region=BODY,
              rot=(0, 0, 52), part="Front Window")
    # side windows (left: two, right: one by the door), rear window
    for side, sz, wins in (("Left", 1, ((xr + 50, xr + 90), (xf - front_r - 16, xf - front_r + 18))),
                           ("Right", -1, ((xr + 50, xr + 88),))):
        for k, (a, b2) in enumerate(wins):
            m.add(f"{side} Window {k + 1}", "Box", ((a + b2) / 2, belt + 22, sz * (hw - 0.3)), (b2 - a, 26, 1.6), GLASS,
                  finish=GLASSF, region=BODY, part="Side Windows", edge=0.6, steps=2, smooth=True)
            m.add(f"{side} Window {k + 1} Frame", "Box", ((a + b2) / 2, belt + 22, sz * (hw - 0.6)), (b2 - a + 3, 29, 1),
                  ALU, region=BODY, part="Side Windows")
            m.add(f"{side} Window {k + 1} Curtain", "Box", ((a + b2) / 2, belt + 30, sz * (hw - 3)), (b2 - a - 2, 10, 1),
                  CURTAIN, region=BODY, part="Curtains")
    m.add("Rear Window", "Box", (xr + 2.5, belt + 26, 0), (1.6, 20, 40), GLASS, finish=GLASSF, region=BODY,
          rot=(0, 0, -70), edge=0.6, steps=2, smooth=True)
    # curb-side door with a small window and a screen door, entry step
    dx = xf - front_r - 54
    m.add("Door Panel", "Box", (dx, (yb + yt - 14) / 2, -(hw + 0.3)), (34, yt - 14 - yb - 4, 1.6), top_color,
          region=BODY, part="Door", edge=0.8, steps=2, smooth=True)
    m.add("Door Lower", "Box", (dx, (yb + belt) / 2 + 1, -(hw + 1.1)), (34, belt - yb - 4, 1), paint, paint=True,
          region=BODY, part="Door")
    m.add("Door Window", "Box", (dx, yt - 40, -(hw + 1.2)), (16, 16, 1), GLASS, finish=GLASSF, region=BODY, part="Door")
    m.add("Door Handle", "Box", (dx - 13, belt + 4, -(hw + 1.8)), (5, 2, 1.2), ALU, region=BODY, part="Door")
    m.add("Screen Door Frame", "Box", (dx, (yb + yt - 14) / 2, -(hw + 2.4)), (32, yt - 14 - yb - 8, 1), ALU,
          region=BODY, part="Screen Door")
    m.add("Entry Step", "Box", (dx, yb - 8, -(hw + 8)), (26, 2, 14), ALU, finish=GRILLE, region=BODY, part="Entry Step")
    # awning rail and rolled awning on the curb side
    m.add("Awning Roll", "Round", (dx + 10, yt - 12, -(hw + 4)), (5, 120, 5), (0.90, 0.85, 0.75), region=BODY,
          rot=(0, 0, 90), part="Awning")
    m.add("Awning Stripe", "Round", (dx + 10, yt - 12, -(hw + 4.2)), (5.4, 116, 5.4), (0.20, 0.55, 0.55),
          region=BODY, rot=(0, 0, 90), part="Awning", finish=GRILLE)
    # roof vent, wings, marker lights, tail lights, bumper
    m.add("Roof Vent Base", "Box", (xr + rear_r + 40, yt + 1.5, 0), (24, 3, 24), ALU, region=BODY, part="Roof Vent")
    m.add("Roof Vent Lid", "Box", (xr + rear_r + 40, yt + 4.5, 0), (22, 2.4, 22), (0.85, 0.85, 0.80), region=BODY,
          part="Roof Vent", rot=(0, 0, 8))
    if wings:
        for side, sz in (("Left", 1), ("Right", -1)):
            m.outline(f"{side} Wing", [(xr + 4, belt + 12), (xr + 30, belt + 22), (xr + 22, belt + 30), (xr - 2, belt + 34)],
                      sz * (hw + 0.2) if sz > 0 else -(hw + 1.6), sz * (hw + 1.6) if sz > 0 else -(hw + 0.2), color=ALU,
                      region=BODY, part="Wings", smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Tail Light", "Round", (xr + 3, yb + 10, sz * (hw - 10)), (8, 2, 8), RED, finish=LIGHT,
              region=BODY, rot=(0, 0, 90), part="Tail Lights")
        m.add(f"{side} Front Marker", "Box", (xf - front_r + 2, yt - 3, sz * (hw - 6)), (4, 3, 3), AMBER, finish=LIGHT,
              region=BODY, part="Marker Lights")
        m.add(f"{side} Rear Marker", "Box", (xr + rear_r - 2, yt - 3, sz * (hw - 6)), (4, 3, 3), RED, finish=LIGHT,
              region=BODY, part="Marker Lights")
    m.span("Rear Bumper", "Box", xr - 6, xr - 1, yb - 8, yb - 1, -(hw - 6), hw - 6, color=ALU, region=BODY, edge=1.5,
           steps=2, smooth=True)
    m.add("License Plate", "Box", (xr - 1.5, yb + 8, 0), (1, 10, 20), (0.95, 0.85, 0.30), region=BODY, part="Rear Bumper")

    # ---------------- running gear: frame, tongue, axle, wheels ----------------
    yfr = yb - 2
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Frame Rail", "Box", xr + 4, xf - 4, yfr - 10, yfr, sz * (hw - 14), sz * (hw - 8), color=BLACK,
               region=GEAR, part="Frame")
        bar3d(m, f"{side} Tongue Rail", (xf - 6, yfr - 5, sz * (hw - 11)), (xf + tongue, yfr - 5, sz * 4), 9, 5,
              color=BLACK, region=GEAR, part="Tongue")
    for k, x in enumerate((xr + 10, ax - 30, ax + 30, xf - 10)):
        m.span(f"Cross Member {k + 1}", "Box", x - 2, x + 2, yfr - 9, yfr - 1, -(hw - 14), hw - 14, color=BLACK,
               region=GEAR, part="Frame")
    xc = xf + tongue + 4
    m.add("Coupler Body", "Box", (xc, yfr - 3, 0), (18, 9, 10), BLACK, region=GEAR, part="Coupler", edge=1.5, steps=1)
    m.add("Coupler Ball Cup", "Ball", (xc + 8, yfr - 6, 0), (10, 8, 10), STEEL, region=GEAR, part="Coupler")
    m.add("Coupler Latch", "Box", (xc + 2, yfr + 2, 0), (10, 2, 4), (0.85, 0.15, 0.10), region=GEAR, part="Coupler")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Safety Chain", "Box", (xc - 6, yfr - 12, sz * 4), (18, 1.5, 1.5), STEEL, region=GEAR,
              part="Safety Chains", rot=(0, 0, 30))
    m.add("Jack Tube", "Round", (xf + tongue - 22, yfr + 6, 0), (6, 40, 6), (0.90, 0.90, 0.92), region=GEAR,
          part="Tongue Jack")
    m.add("Jack Crank", "Box", (xf + tongue - 22, yfr + 27, 4), (2, 2, 10), BLACK, region=GEAR, part="Tongue Jack")
    m.add("Jack Foot", "Round", (xf + tongue - 22, G + 2, 0), (12, 3, 12), BLACK, region=GEAR, part="Tongue Jack")
    for k, (x, sz) in enumerate(((xr + 14, 1), (xr + 14, -1), (xf - 14, 1), (xf - 14, -1))):
        m.add(f"Stabiliser Jack {k + 1}", "Box", (x, yfr - 12, sz * (hw - 12)), (4, 18, 4), STEEL, region=GEAR,
              part="Stabiliser Jacks", rot=(0, 0, 25 if x > 0 else -25))
    m.add("Axle Tube", "Round", (ax, yw, 0), (6, 2 * hw - 20, 6), DARK, region=GEAR, rot=(90, 0, 0), part="Axle")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Leaf Spring", "Box", ax - 24, ax + 24, yw + 3, yw + 7, sz * (hw - 14), sz * (hw - 9), color=DARK,
               region=GEAR, part="Leaf Springs", edge=0.8, steps=1)
        zw = sz * (hw - 4)
        lug_wheel(m, f"{side} Wheel", ax, zw, td, 14)
        m.add(f"{side} Hubcap", "Ball", (ax, yw, zw + sz * 8.5), (14, 14, 5), CHROME, region=GEAR, part="Hubcaps")
        m.add(f"{side} Hub Drum", "Round", (ax, yw, sz * (hw - 14)), (18, 6, 18), DARK, region=GEAR, rot=(90, 0, 0),
              part=f"{side} Hub")
        m.add(f"{side} Brake Backing", "Round", (ax, yw, sz * (hw - 18)), (16, 2, 16), BLACK, region=GEAR,
              rot=(90, 0, 0), part=f"{side} Brake")
        m.outline(f"{side} Fender", arc_pts(ax, yw, R + 3, R + 5, 10, 170, 14), sz * (hw - 12) if sz > 0 else -(hw + 1),
                  sz * (hw + 1) if sz > 0 else -(hw - 12), color=ALU, region=GEAR, part="Fenders", smooth=True)

    # ---------------- systems (ENGINE tab): propane, battery, water, furnace, wiring ----------------
    m.add("Propane Bottle", "Round", (xf + tongue * 0.45, yfr + 16, 0), (24, 30, 24), WHITE, region=ENGINE,
          part="Propane Tank", smooth=True)
    m.add("Propane Collar", "Round", (xf + tongue * 0.45, yfr + 34, 0), (14, 6, 14), WHITE, region=ENGINE,
          part="Propane Tank")
    m.add("Regulator Body", "Box", (xf + tongue * 0.45, yfr + 40, 0), (6, 4, 6), (0.45, 0.45, 0.47), region=ENGINE,
          part="Regulator")
    m.add("Battery Box", "Box", (xf + tongue * 0.18, yfr + 6, 0), (18, 14, 26), BLACK, region=ENGINE, part="Battery",
          edge=1.5, steps=1)
    m.add("Plug Cable", "Round", (xf + tongue * 0.6, yfr + 1, 6), (1.6, tongue * 0.8, 1.6), BLACK, region=ENGINE,
          rot=(0, 0, 90), part="Plug and Wiring")
    m.add("Plug Head", "Round", (xc - 4, yfr + 1, 8), (4, 6, 4), BLACK, region=ENGINE, rot=(0, 0, 90),
          part="Plug and Wiring")
    m.span("Water Tank Body", "Box", ax - 60, ax - 30, yfr - 14, yfr - 2, -20, 20, color=(0.85, 0.85, 0.80),
           region=ENGINE, part="Water Tank", edge=2, steps=1)
    m.add("Furnace Vent", "Box", (ax + 40, belt - 14, hw + 0.4), (12, 10, 1), (0.85, 0.85, 0.82), region=ENGINE,
          part="Furnace")
    m.add("Furnace Box", "Box", (ax + 40, belt - 14, hw - 10), (18, 16, 18), DARK, region=ENGINE, part="Furnace")
    m.add("Water Heater Door", "Box", (ax - 44, belt - 16, hw + 0.4), (14, 14, 1), (0.85, 0.85, 0.82),
          region=ENGINE, part="Water Heater")
    m.add("Water Heater Tank", "Round", (ax - 44, belt - 16, hw - 10), (14, 16, 14), WHITE, region=ENGINE,
          part="Water Heater", rot=(90, 0, 0))

    # ---------------- inside (INTERIOR tab) ----------------
    yf = yb + 2                                   # floor top
    m.span("Floor Linoleum", "Box", xr + 6, xf - 6, yb - 1, yf, -(hw - 3), hw - 3, color=LINO, region=BODY, part="Floor")
    # front dinette: two benches and a table under the front window
    m.span("Front Bench", "Box", xf - front_r + 10, xf - 22, yf, yf + 18, -(hw - 6), hw - 6, color=BIRCH, region=BODY,
           part="Dinette")
    m.span("Front Bench Cushion", "Box", xf - front_r + 10, xf - 22, yf + 18, yf + 23, -(hw - 7), hw - 7, color=CUSHION,
           region=BODY, part="Dinette", edge=1.5, steps=1)
    m.span("Front Bench Back", "Box", xf - 26, xf - 22, yf + 23, yf + 44, -(hw - 7), hw - 7, color=CUSHION,
           region=BODY, part="Dinette", edge=1.5, steps=1)
    m.span("Rear Bench", "Box", xf - front_r - 36, xf - front_r - 10, yf, yf + 18, 4, hw - 6, color=BIRCH,
           region=BODY, part="Dinette")
    m.span("Rear Bench Cushion", "Box", xf - front_r - 36, xf - front_r - 10, yf + 18, yf + 23, 4, hw - 7,
           color=CUSHION, region=BODY, part="Dinette", edge=1.5, steps=1)
    m.span("Table Top", "Box", xf - front_r - 8, xf - front_r + 8, yf + 30, yf + 32, 6, hw - 8, color=FORMICA,
           region=BODY, part="Table", edge=0.6, steps=1)
    m.add("Table Leg", "Round", (xf - front_r, yf + 15, 30), (3, 30, 3), ALU, region=BODY, part="Table")
    # galley on the left: counter with sink and stove, icebox
    gx0, gx1 = xr + rear_r + 40, xr + rear_r + 100
    m.span("Counter Base", "Box", gx0, gx1, yf, yf + 36, hw - 26, hw - 3, color=BIRCH, region=BODY, part="Cabinets")
    m.span("Counter Top", "Box", gx0 - 1, gx1 + 1, yf + 36, yf + 38, hw - 27, hw - 3, color=FORMICA, region=BODY,
           part="Cabinets")
    m.add("Sink Bowl", "Box", (gx0 + 14, yf + 37.5, hw - 14), (14, 2, 12), ALU, region=BODY, part="Sink")
    m.add("Hand Pump", "Round", (gx0 + 14, yf + 44, hw - 7), (2, 12, 2), CHROME, region=BODY, part="Sink")
    m.add("Stove Top", "Box", (gx1 - 14, yf + 38.5, hw - 14), (18, 1.5, 16), BLACK, region=BODY, part="Stove")
    for k, (dx_, dz_) in enumerate(((-4, -4), (4, -4), (-4, 4), (4, 4))):
        m.add(f"Burner {k + 1}", "Round", (gx1 - 14 + dx_, yf + 39.6, hw - 14 + dz_), (5, 1, 5), DARK, region=BODY,
              part="Stove")
    m.span("Icebox", "Box", gx1 + 2, gx1 + 26, yf, yf + 52, hw - 26, hw - 3, color=CREAM, region=BODY, part="Icebox",
           edge=1.5, steps=1)
    m.add("Icebox Handle", "Box", (gx1 + 14, yf + 40, hw - 26.6), (10, 2, 1.2), CHROME, region=BODY, part="Icebox")
    # overhead cabinets along the left wall and a ceiling lamp
    m.span("Overhead Cabinets", "Box", gx0, gx1 + 26, yt - 34, yt - 14, hw - 20, hw - 3, color=BIRCH, region=BODY,
           part="Cabinets")
    m.add("Ceiling Lamp", "Round", ((xf + xr) / 2, yt - 6, 0), (12, 3, 12), (1.0, 0.95, 0.75), finish=LIGHT,
          region=BODY, part="Inside Lights")
    m.add("Reading Lamp", "Round", (xf - front_r - 4, yt - 16, hw - 8), (6, 4, 6), (1.0, 0.95, 0.75), finish=LIGHT,
          region=BODY, part="Inside Lights")
    # rear bed across the back
    m.span("Bed Base", "Box", xr + 8, xr + rear_r + 34, yf, yf + 16, -(hw - 4), hw - 4, color=BIRCH, region=BODY,
           part="Bed")
    m.span("Mattress", "Box", xr + 9, xr + rear_r + 33, yf + 16, yf + 24, -(hw - 5), hw - 5, color=(0.30, 0.45, 0.70),
           region=BODY, part="Bed", edge=2, steps=1)
    m.add("Pillow", "Box", (xr + 18, yf + 27, 0), (12, 5, 40), WHITE, region=BODY, part="Bed", edge=2, steps=1)
    m.span("Closet", "Box", xr + rear_r + 36, xr + rear_r + 38, yf, yt - 8, -(hw - 3), -(hw - 26), color=BIRCH,
           region=BODY, part="Cabinets")

    g = {"kind": "camper", "bolt_counts": {}, "extra_bolts": {}}
    bc = g["bolt_counts"]
    bc.update({"Dinette": 4, "Bed": 4, "Stove": 2, "Icebox": 2, "Sink": 2, "Water Tank": 2, "Furnace": 2,
               "Cabinets": 3, "Curtains": 0, "Inside Lights": 2, "Battery": 2, "Shell": 0, "Front Window": 2,
               "Side Windows": 3, "Rear Window": 2, "Door": 3, "Screen Door": 2, "Awning": 3, "Roof Vent": 2,
               "Tail Lights": 2, "Marker Lights": 2, "Entry Step": 2, "Trim": 2, "Wings": 2, "Frame": 0, "Tongue": 4,
               "Coupler": 2, "Safety Chains": 2, "Tongue Jack": 3, "Stabiliser Jacks": 4, "Axle": 2,
               "Leaf Springs": 4, "Left Hub": 1, "Right Hub": 1, "Left Brake": 2, "Right Brake": 2,
               "Propane Tank": 2, "Regulator": 1, "Plug and Wiring": 1, "Rear Bumper": 2, "Fenders": 2,
               "Water Heater": 2, "Floor": 0, "Hubcaps": 0, "Table": 2})
    g["extra_bolts"]["Left Wheel"] = lambda mm, part: lug_ring(mm, part, 5)
    g["extra_bolts"]["Right Wheel"] = lambda mm, part: lug_ring(mm, part, 5)
    frame(m, "Left Frame Rail", "Right Frame Rail", "Cross Member 1", "Cross Member 2", "Cross Member 3",
          "Cross Member 4")
    modernize(m)
    rules = rules_with(m, g, CAMPER_PRICES)
    dep = dep_adder(rules)
    for s in ("Left", "Right"):
        dep(f"{s} Wheel", "attach", [f"{s} Hub"])
        dep(f"{s} Hub", "remove", [f"{s} Wheel"])
        dep(f"{s} Hub", "attach", [f"{s} Brake"])
        dep(f"{s} Brake", "remove", [f"{s} Hub"])
    dep("Screen Door", "attach", ["Door"])
    dep("Door", "remove", ["Screen Door"])
    dep("Regulator", "attach", ["Propane Tank"])
    dep("Propane Tank", "remove", ["Regulator"])
    dep("Table", "attach", ["Dinette"])
    dep("Dinette", "remove", ["Table"])
    dep("Sink", "attach", ["Cabinets"])
    dep("Stove", "attach", ["Cabinets"])
    dep("Cabinets", "remove", ["Sink", "Stove"])
    dep("Axle", "remove", ["Left Hub", "Right Hub", "Leaf Springs"])
    dep("Leaf Springs", "attach", ["Axle"])
    m.rules = rules
    return m


def shasta_airflyte():
    """1961 Shasta Airflyte 16: the canned ham with the little rear wings: turquoise lower, cream upper, a polished
    belt moulding, a louvred front window, chrome hubcaps."""
    return canned_ham("1961 Shasta Airflyte", paint=TURQ, wings=True)


CAMPERS = [("shasta_airflyte", shasta_airflyte)]


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CAMPERS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "camper", INSIDE)
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
