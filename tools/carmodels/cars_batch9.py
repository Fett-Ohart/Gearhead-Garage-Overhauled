"""Batch 9 of the 2002-2010 cars (from the approved candidate list), truck-based SUVs: 2002 Chevrolet TrailBlazer,
2003 Ford Expedition Eddie Bauer, 2005 Jeep Grand Cherokee, 2002 Jeep Liberty, 2003 Toyota 4Runner.
Run: python3 -I cars_batch9.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GOLD = (0.80, 0.65, 0.22)
GUN = (0.20, 0.20, 0.22)
CLAD = (0.40, 0.40, 0.42)
MESH = (0.12, 0.12, 0.13)
FORD_BLUE = (0.15, 0.25, 0.70)
BEIGE = (0.66, 0.58, 0.45)


def flares(m, prof, R, axf, axr, z0, z1, *, name="Fender Flare", rear="Rear Quarter Panel", **kw):
    """flare() over both wheels; returns the parts mapping (front flares with the fenders, rear with `rear`). Painted
    flares get a small rounding (one step) unless told: the default big rounding triples their triangles."""
    kw.setdefault("edge", 1.0)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} {name}", ax, R, G + 2 * R + 3, z0, z1, **kw)
    return {f"Left Front {name}*": "Left Front Fender", f"Right Front {name}*": "Right Front Fender",
            f"Left Rear {name}*": f"Left {rear}", f"Right Rear {name}*": f"Right {rear}"}


def chevrolet_trailblazer():
    """2002 Chevrolet TrailBlazer: the mid-size Chevy SUV. A tall nose with the two-tier grille split by a
    body-colour bar and the gold bowtie, big lamps wrapping the corners, a raised middle on the hood, squared
    body-colour flares, roof rails, tall tail lamps either side of the liftgate."""
    L, W = 312, 122
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 25, G + 80, G + 116
    axf, axr, R = 96, -88, 24
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2002 Chevrolet TrailBlazer", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=70, xrf=38,
        xrr=xr + 7, xc=xr + 3, doors=[("Front Door", -4, a1), ("Rear Door", a0, -4)], rwd=True, kind="suv", eng_dx=-18,
        cab_x=0, hood_rise=2.0, hood_crown=5, pillar=BLACK, seat_dy=22, seat_z=28, exhaust_z=34, mirror=(6, 11, 9),
        body_line=yb - 8, belt_rise=1.5, nose_drop=8, hood_curve=1.5, tail_drop=0.5, nose_r=12, nose_flat=0.55,
        tail_r=7, tail_flat=0.76, lean=1.8,
        glass=dict(tumble=5, roof_arc=0.6, ws_bow=0.1, rw_bow=0.03, inset=3, c_thick=8, roof_crown=3.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    hood_bulge(m, "Hood Bulge", prof, 70, xf, yb, 1.4, 22, 16, fall=1.6)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 2.4, paint=True)
    front(m, prof, "Grille", -28, 28, yt - 20, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Frame", -30, 30, yt - 2.6, yt - 0.4, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -31, 31, yt - 13, yt - 8, proud=2.4, depth=2.6, pair=False, paint=True, n=8)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 12.6, yt - 8.4, proud=3.6, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 32, hw - 2, yt - 14, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 34, hw - 2, yt - 19, yt - 14.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 5, ys + 15, depth=6, wrap=8, rnd=0.4, out=1.6, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys - 1, ys + 7, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 3, 6.5, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 44, hw - 1, yb - 24, yb + 8, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -12, 12, yb - 8, yb - 4, proud=1.6, depth=1.2, pair=False, color=CHROME)
    m.add("Liftgate Bowtie", "Box", (prof.end_x(0, False)[0] - 1.0, yb - 13, 0), (1.2, 3.6, 11), color=GOLD, part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 5, ys + 13, front=False, depth=6, wrap=7, rnd=0.4, out=1.5, color=CLAD)
    rails = roof_rails(m, g)
    g.update(side_pipes=True, y_side_pipes=ys - 6)
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Grille Bar"] + rails,
                      parts={**parts, **fl, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Handle": "Liftgate"})


def ford_expedition():
    """2003 Ford Expedition Eddie Bauer: the big Ford SUV in its two-tone. A tall blunt nose with a chrome
    egg-crate grille and the blue oval, big square lamps, the beige lower body and bumpers under the body colour,
    running boards, a long glasshouse with a thick D pillar, roof rails on posts, tall tail lamps."""
    L, W = 335, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 28, G + 84, G + 124
    axf, axr, R = 108, -85, 25
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", 4, a1), ("Rear Door", a0, 4)]
    m, g, d, shl, parts, prof = two_box(
        "2003 Ford Expedition", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=76, xrf=42, xrr=xr + 6,
        xc=xr + 3, doors=doors, rwd=True, kind="suv", eng_dx=-20, cab_x=4, hood_rise=2.4, hood_crown=6, pillar=BLACK,
        seat_dy=22, seat_z=30, exhaust_z=36, mirror=(6, 13, 10), belt_rise=1.0, nose_drop=7, hood_curve=1.6,
        tail_drop=0.5, nose_r=10, nose_flat=0.6, tail_r=6, tail_flat=0.8, lean=1.6,
        glass=dict(tumble=6, roof_arc=0.6, ws_bow=0.1, rw_bow=0.02, inset=3, c_thick=13, roof_crown=3.5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the beige lower body (doors, fenders and quarters) and arches
    lower = ys + 20
    clad = cladding(m, prof, doors + [("Front Fender", a1, axf + R + ARCH - 2), ("Rear Quarter Panel", axr - R - 6, a0)],
                    lower, color=BEIGE)
    drop(m, "Left Front Fender Cladding", "Right Front Fender Cladding", "Left Rear Quarter Panel Cladding",
         "Right Rear Quarter Panel Cladding")
    for k in [k for k in clad if "Fender" in k or "Quarter" in k]:
        del clad[k]
    fl = flares(m, prof, R, axf, axr, hw - 16 - 3, hw + 2.6, color=BEIGE, edge=0)
    front(m, prof, "Grille", -32, 32, yt - 24, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround", -34, 34, yt - 2.6, yt + 0.2, proud=2.2, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -34, 34, yt - 26, yt - 23.5, proud=2.2, depth=2.4, pair=False, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 32, [yt - 20, yt - 14, yt - 8], h=1.6, proud=2.2, depth=1.6)
    for i, zz in enumerate((-16, 0, 16)):
        nm = f"Grille Post {i + 1}"
        front(m, prof, nm, zz - 0.8, zz + 0.8, yt - 24, yt - 2, proud=2.2, depth=1.6, pair=False, n=1, color=CHROME)
        grp[nm] = "Grille"
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.4, yt - 13, 0), (5.4, 1.4, 15), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 36, hw - 3, yt - 16, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 37, hw - 3, yt - 22, yt - 16.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 14, depth=7, wrap=8, rnd=0.35, out=2.0, color=BEIGE)
    front(m, prof, "Front Lower Grille", -28, 28, ys - 2, ys + 6, proud=7.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 46, ys + 2, 7, proud=7.4, depth=1)
    back(m, prof, "Tail Light", 50, hw - 1, yb - 26, yb + 10, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -26, 26, yb - 8, yb - 4, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 6, ys + 13, front=False, depth=7, wrap=7, rnd=0.35, out=2.0, color=BEIGE)
    rb = running_board(m, prof, a0 + 2, a1 - 2, ys - 4, color=BEIGE)
    rails = roof_rails(m, g, posts=True, color=BLACK)
    g.update(side_pipes=True, y_side_pipes=ys - 11)
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Grille Surround Low"] + rb + rails,
                      parts={**parts, **clad, **fl, **grp, "Left Turn Signal": "Headlights",
                             "Right Turn Signal": "Headlights", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate"})


def jeep_grand_cherokee():
    """2005 Jeep Grand Cherokee (WK): the rounder Jeep. The seven-slot chrome grille between rounded-square lamps,
    a long hood falling to the nose, the trapezoid wheel arches in body colour, a rounded roof and a raked liftgate
    with the glass sloping forward, wide tail lamps wrapping the corners."""
    L, W = 304, 119
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 74, G + 110
    axf, axr, R = 92, -86, 23.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2005 Jeep Grand Cherokee", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=66, xrf=28,
        xrr=xr + 20, xc=xr + 6, doors=[("Front Door", -8, a1), ("Rear Door", a0, -8)], rwd=True, kind="suv",
        eng_dx=-16, cab_x=-2, hood_rise=2.2, hood_crown=6, pillar=BLACK, seat_dy=21, seat_z=27, exhaust_z=32,
        mirror=(6, 10, 9), belt_rise=3, nose_drop=11, hood_curve=1.5, tail_drop=2.5, nose_r=14, nose_flat=0.5,
        tail_r=11, tail_flat=0.6, lean=2.6,
        glass=dict(tumble=7, roof_arc=1.6, ws_bow=0.12, rw_bow=0.08, inset=3, c_thick=9, roof_crown=5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 2.6, name="Arch", paint=True)
    grp = slot_grille(m, prof, 22, yt - 16, yt - 3, n=7)
    front(m, prof, "Headlight", 25, hw - 6, yt - 15, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    round_lamp(m, prof, "Headlight Lens", 33, yt - 8.5, 9, proud=1.5, depth=1.0, color=(0.85, 0.88, 0.92))
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 17, depth=6, wrap=8, rnd=0.45, out=1.6, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys, ys + 8, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 4, 6.5, proud=6.4, depth=1)
    front(m, prof, "Skid Strip", -30, 30, ys - 4, ys - 1, proud=6.8, depth=2.5, pair=False, color=GUN)
    back(m, prof, "Tail Light", 34, hw - 1, ytr - 10, ytr + 2, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -11, 11, ytr - 9, ytr - 5, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 4, ys + 15, front=False, depth=6, wrap=8, rnd=0.45, out=1.6, paint=True)
    rails = roof_rails(m, g, color=GUN)
    g.update(side_pipes=True, y_side_pipes=ys - 6)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **fl, **grp, "Left Headlight Lens": "Headlights", "Right Headlight Lens": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Skid Strip": "Front Bumper",
                             "Liftgate Handle": "Liftgate"})


def jeep_liberty():
    """2002 Jeep Liberty: the short, tall little Jeep. Big round lamps either side of a rounded-top seven-slot grille,
    a short rounded nose, black trapezoid flares, an upright glasshouse, the spare tyre on a side-hinged back door,
    roof rails, small upright tail lamps."""
    L, W = 284, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 26, G + 78, G + 116
    axf, axr, R = 88, -82, 23.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2002 Jeep Liberty", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=60, xrf=30, xrr=xr + 8,
        xc=xr + 5, doors=[("Front Door", -10, a1), ("Rear Door", a0, -10)], rwd=True, kind="suv", eng_dx=-14,
        cab_x=-4, hood_rise=2.4, hood_crown=7, pillar=BLACK, seat_dy=22, seat_z=27, exhaust_z=32, mirror=(6, 10, 9),
        liftgate=False, belt_rise=1.0, nose_drop=10, hood_curve=1.4, tail_drop=0.5, nose_r=14, nose_flat=0.5, tail_r=7,
        tail_flat=0.76, lean=1.8,
        glass=dict(tumble=5, roof_arc=0.8, ws_bow=0.12, rw_bow=0.02, inset=3, c_thick=7, roof_crown=4))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 3.6, color=GUN, edge=0)
    grp = slot_grille(m, prof, 19, yt - 18, yt - 4, n=7, color=(0.75, 0.75, 0.78))
    round_lamp(m, prof, "Headlight", 31, yt - 10, 14, proud=1.4, depth=1.6)
    round_lamp(m, prof, "Headlight Ring", 31, yt - 10, 16.5, proud=0.7, depth=1.4, color=CHROME, finish=PLAIN)
    front(m, prof, "Turn Signal", hw - 9, hw - 2, yt - 16, yt - 8, proud=0.8, depth=2, n=1, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 12, depth=6, wrap=7, rnd=0.4, out=1.8, color=GUN)
    front(m, prof, "Front Lower Grille", -24, 24, ys - 2, ys + 5, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 38, ys + 1.5, 6, proud=6.4, depth=1)
    # the side-hinged back door with the spare, the tail lamps in the corners
    back(m, prof, "Back Door", -(hw * 0.76 - 1), hw * 0.76 - 1, ys + 12, ytr - 0.5, proud=0.7, depth=2, pair=False,
         paint=True, n=8)
    back(m, prof, "Tail Light", hw * 0.76, hw - 1, yb - 24, yb - 4, proud=1.0, n=1, color=RED, finish=LIGHT)
    m.add("Spare Tire", "Wheel", (xr - 10, yb - 16, 0), (2 * R - 6, 2 * R - 6, 15), color=GREY, rot=(0, 90, 0))
    m.add("Spare Tire Carrier", "Box", (xr - 1.8, yb - 16, 0), (3.4, 10, 10), color=BLACK)
    m.add("Spare Tire Cover", "Round", (xr - 18, yb - 16, 0), (2 * R - 5, 1.2, 2 * R - 5), color=BLACK, rot=(0, 0, 90))
    bumper_shell(m, "Rear Bumper", prof, ys - 6, ys + 11, front=False, depth=6, wrap=7, rnd=0.4, out=1.8, color=GUN)
    rails = roof_rails(m, g, color=BLACK, posts=True)
    g.update(side_pipes=True, y_side_pipes=ys - 7, bolt_counts={"Back Door": 2, "Left Rear Door": 1, "Right Rear Door": 1},
             doors=["Left Front Door", "Right Front Door"],
             cb=(xr + 22, g["roof"][2] - 0.3, g["roof"][3] - 10))
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **fl, **grp, "Left Headlight Ring": "Headlights", "Right Headlight Ring": "Headlights",
                             "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Spare Tire Carrier": "Back Door",
                             "Spare Tire Cover": "Spare Tire"})


def toyota_4runner():
    """2003 Toyota 4Runner (fourth generation): the chunky Toyota. A big chrome-framed grille with heavy bars and the
    badge, angular lamps, the bonnet scoop, big grey flares and grey lower cladding, a wide body with the rear side
    glass kinking up at the back, a power liftgate glass, tall tail lamps."""
    L, W = 307, 120
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 28, G + 80, G + 115
    axf, axr, R = 94, -85, 24
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", -6, a1), ("Rear Door", a0, -6)]
    m, g, d, shl, parts, prof = two_box(
        "2003 Toyota 4Runner", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=68, xrf=36, xrr=xr + 8,
        xc=xr + 4, doors=doors, rwd=True, kind="suv", eng_dx=-16, cab_x=0, hood_rise=2.2, hood_crown=5, pillar=BLACK,
        seat_dy=22, seat_z=28, exhaust_z=34, mirror=(6, 11, 9), belt_rise=2.0, nose_drop=8, hood_curve=1.5,
        tail_drop=0.5, nose_r=10, nose_flat=0.58, tail_r=7, tail_flat=0.76, lean=1.8,
        glass=dict(tumble=6, roof_arc=0.6, ws_bow=0.1, rw_bow=0.02, inset=3, c_thick=8, roof_crown=3.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the rear side glass kinking up at the back: a painted wedge under the back of the quarter window
    zq = prof.side_z(yb + 6) - 2.6
    m.outline_pair("Quarter Kink", [(xr + 8, yb - 0.5), (axr + 10, yb - 0.5), (xr + 8, yb + 10)], zq - 1.2, zq + 0.8,
                   paint=True, rot=(-prof.lean, 0, 0))
    xs_ = 104
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.2, 0), (24, 4.6, 26), paint=True, part="Hood", edge=1.8, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 12.2, ysc + 2.4, 0), (1, 2.6, 20), color=BLACK, finish=GRILLE, part="Hood")
    clad = cladding(m, prof, doors, ys + 13, color=CLAD)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 3.4, color=CLAD, edge=0)
    front(m, prof, "Grille", -29, 29, yt - 18, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround", -31, 31, yt - 2.6, yt + 0.4, proud=2.4, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 28, 31, yt - 19, yt + 0.4, proud=2.4, depth=2.4, n=1, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 29, [yt - 14, yt - 7], h=3.0, proud=2.6, depth=2)
    front(m, prof, "Grille Badge", -6, 6, yt - 13.5, yt - 7.5, proud=3.4, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 33, hw - 2, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 35, hw - 2, yt - 18, yt - 13.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 13, depth=6, wrap=8, rnd=0.4, out=1.8, color=CLAD)
    front(m, prof, "Front Lower Grille", -26, 26, ys - 2, ys + 6, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 2, 6.5, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 44, hw - 1, yb - 26, yb + 9, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -22, 22, yb - 9, yb - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 6, ys + 12, front=False, depth=6, wrap=8, rnd=0.4, out=1.8, color=CLAD)
    rails = roof_rails(m, g, color=GUN)
    rb = running_board(m, prof, a0 + 2, a1 - 2, ys - 4, color=CLAD)
    g.update(side_pipes=True, y_side_pipes=ys - 10)
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Left Grille Surround Side", "Right Grille Surround Side",
                                            "Left Quarter Kink", "Right Quarter Kink"] + rails + rb,
                      parts={**parts, **clad, **fl, **grp, "Left Turn Signal": "Headlights",
                             "Right Turn Signal": "Headlights", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate"})


CARS = [("chevrolet_trailblazer_2002", chevrolet_trailblazer), ("ford_expedition_2003", ford_expedition),
        ("jeep_grand_cherokee_2005", jeep_grand_cherokee), ("jeep_liberty_2002", jeep_liberty),
        ("toyota_4runner_2003", toyota_4runner)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
