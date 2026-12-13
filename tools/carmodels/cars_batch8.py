"""Batch 8 of the 2002-2010 cars (from the approved candidate list), the rest of the pickups: 2007 Toyota Tundra
Double Cab, 2004 Chevrolet Colorado Extended Cab, 2005 Dodge Dakota Quad Cab, 2005 Nissan Frontier King Cab, 2002
Chevrolet Avalanche. Run: python3 -I cars_batch8.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402
from cars_batch3 import crosshair  # noqa: E402

GOLD = (0.80, 0.65, 0.22)
GUN = (0.20, 0.20, 0.22)
CLAD = (0.40, 0.40, 0.42)
MESH = (0.12, 0.12, 0.13)


def drop(m, *names):
    """Take pieces out again (a helper's door handles on doors that have none, ...)."""
    m.pieces[:] = [p for p in m.pieces if p["name"] not in names]


def hood_bulge(m, name, prof, xa, xf, yb, rise, w0, w1, fall=None):
    """A raised middle on a truck hood (power dome): a crowned block from the cowl to the nose, `rise` over the belt
    at the cowl, w0 wide at its foot and w1 on top (half widths). fall: how much it drops towards the nose (default
    rise). Part of the Hood. Returns the top line."""
    fall = rise if fall is None else fall
    top = lambda x: yb + rise - fall * max(0.0, (x - xa) / (xf - xa)) ** 2
    shell(m, name, [(x, prof.top(x) - 4, top(x), w0, w1, 1.0) for x in prof.xs(xa + 2, xf - 3, 18)], paint=True, part="Hood")
    return top


def toyota_tundra():
    """2007 Toyota Tundra Double Cab: the big new Toyota. A tall blunt nose with a huge chrome grille of three thick
    bars, big lamps swept up and back into the fenders, a power dome on the high hood, bulging arches over big tyres, a
    four-door cab, the tailgate with a spoiler lip, tall tail lamps."""
    L, W = 372, 130
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 125, -112, 26, 17
    ys, yb, yr = G + 32, G + 98, G + 124
    xa, cab_back = 92, -60
    m, g, d, shl, parts, prof = pickup(
        "2007 Toyota Tundra Double Cab", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=58,
        cab_back=cab_back, b_pillar=-4, rear_door=-4, lip=3.6, tumble=7, roof_arc=0.8, crown=6, hood_rise=1.6,
        bed_floor=G + 64, tailgate_bottom=ys + 4, eng_dx=-22, cab_x=2, seat_dy=24, seat_z=30, exhaust_z=38,
        mirror=(6, 16, 12), tail=(40, 3), y_side_pipes=ys - 10, nose_drop=8, hood_curve=1.3, nose_r=12, nose_flat=0.58,
        lean=2.0)
    m.engine = "v8_modern"
    hw = W / 2
    s = tw + 4
    top = hood_bulge(m, "Hood Dome", prof, xa, xf, yb, 2.6, 30, 24, fall=2.0)
    yt = prof.top(xf)
    # the huge grille: chrome surround, three thick bars, the oval badge on the middle one
    front(m, prof, "Grille", -32, 32, ys + 14, yt - 1, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround Top", -35, 35, yt - 2.5, yt + 0.5, proud=2.8, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 31.5, 35, ys + 12, yt + 0.5, proud=2.8, depth=2.6, n=1, color=CHROME)
    h = yt - 1 - (ys + 14)
    grp = grille_bars(m, prof, "Grille Bar", 32, [ys + 14 + h * f for f in (0.22, 0.5, 0.78)], h=4.6, proud=3.0, depth=2.4)
    front(m, prof, "Grille Badge", -6, 6, ys + 14 + h * 0.5 - 3.4, ys + 14 + h * 0.5 + 3.4, proud=4.2, depth=1.2,
          pair=False, color=CHROME, part="Grille")
    # big lamps swept up and back: the lamp on the nose and its tail running up the fender
    front(m, prof, "Headlight", 36, hw - 2, yt - 15, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 37, hw - 2, yt - 21, yt - 15.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    xh = prof.end_x(hw - 3)[0] - 6
    m.pair_at("Headlight Sweep", "Box", (xh - 3, yt - 3.5, prof.half(xh) - 1.2), (12, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -20, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 8, ys + 14, depth=7, wrap=7, rnd=0.35, out=2.2, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys - 4, ys + 6, proud=7.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 46, ys + 1, 7, proud=7.4, depth=1)
    front(m, prof, "Front Valance", -(hw - 10), hw - 10, ys - 12, ys - 7, proud=2.5, depth=8, pair=False, color=BLACK)
    for where, ax, part in (("Front", axf, "Front Fender"), ("Rear", axr, "Bed Side")):
        flare(m, f"{where} Arch Bulge", ax, R, G + 2 * R + 3, hw - s + 2, hw + 2.6, paint=True)
    # tailgate with its spoiler lip and the badge, the step bumper
    m.span("Tailgate Lip", "Box", xr - 2.5, xr + 4, yb - 1, yb + 1.5, -(hw - s), hw - s, paint=True, part="Tailgate")
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 16, yb - 11, -6, 6, color=CHROME, part="Tailgate")
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -18, 18, color=BLACK)
    zr = prof.side_z(ys - 4)
    m.pair("Running Board", "Box", cab_back + 4, axf - R - 8, ys - 10, ys - 6, zr - 6, zr + 5, color=BLACK, edge=1.5, steps=1,
           smooth=True)
    g.update(bolted_panels=["Left Front Fender", "Right Front Fender", "Left Bed Side", "Right Bed Side"],
             bolt_counts={"Left Bed Side": 0, "Right Bed Side": 0})
    return finish_car(m, g, d, shell=shl + ["Left B Pillar", "Right B Pillar", "Front Valance", "Grille Surround Top",
                                            "Left Grille Surround Side", "Right Grille Surround Side",
                                            "Left Running Board", "Right Running Board"],
                      parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Step": "Rear Bumper",
                             "Left Front Arch Bulge*": "Left Front Fender", "Right Front Arch Bulge*": "Right Front Fender",
                             "Left Rear Arch Bulge*": "Left Bed Side", "Right Rear Arch Bulge*": "Right Bed Side"})


def chevrolet_colorado():
    """2004 Chevrolet Colorado Extended Cab: the plain mid-size Chevy. A short nose with the two-tier grille split by
    a body-colour bar and the gold bowtie, wide lamps with amber corners, squared flares on the fenders, a long cab
    with small rear-hinged back doors (no handles, no B pillar) and a little window behind them, a long bed."""
    L, W = 337, 110
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 114, -91, 23, 14
    ys, yb, yr = G + 24, G + 74, G + 105
    xa, cab_back = 76, -36
    m, g, d, shl, parts, prof = pickup(
        "2004 Chevrolet Colorado Extended Cab", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa,
        xrf=44, cab_back=cab_back, rear_door=10, lip=3.0, tumble=6, roof_arc=0.6, crown=5, hood_rise=2.0,
        bed_floor=G + 52, tailgate_bottom=ys + 4, eng_dx=-14, cab_x=8, seat_dy=18, seat_z=26, exhaust_z=30,
        mirror=(5, 10, 8), tail=(30, 2), y_side_pipes=ys - 6, nose_drop=6, hood_curve=1.5, nose_r=8, nose_flat=0.66,
        lean=1.6)
    m.engine = "four_modern"
    hw = W / 2
    s = tw + 4
    drop(m, "Left Rear Door Handle", "Right Rear Door Handle")  # the back doors open from inside
    # a black post where the back doors close, and the little quarter window behind them
    zq = prof.side_z(yb + 6)
    m.pair("Quarter Post", "Box", 8, 12, yb, yr - 6, zq - 4.5, zq - 2.2, color=BLACK, rot=(-prof.lean, 0, 0))
    yt = prof.top(xf)
    # the two-tier grille, the body-colour bar with the gold bowtie
    front(m, prof, "Grille", -26, 26, yt - 20, yt - 1.5, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Frame", -28, 28, yt - 2, yt + 0.2, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -29, 29, yt - 13, yt - 8, proud=2.4, depth=2.6, pair=False, paint=True, n=8)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 12.6, yt - 8.4, proud=3.6, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 30, hw - 8, yt - 12, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", hw - 8, hw - 1.5, yt - 12, yt - 1.5, proud=0.8, depth=2.5, n=1, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 10, depth=6, wrap=5, rnd=0.35, out=1.6, color=CHROME)
    front(m, prof, "Front Valance", -(hw - 8), hw - 8, ys - 9, ys - 5, proud=2, depth=7, pair=False, color=BLACK, n=8)
    for where, ax, part in (("Front", axf, "Front Fender"), ("Rear", axr, "Bed Side")):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 3, hw - s + 2, hw + 2.2, paint=True, edge=0.8)
    m.add("Tailgate Bowtie", "Box", (xr - 0.6, yb - 10, 0), (1, 3.6, 11), color=GOLD, part="Tailgate")
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -14, 14, color=BLACK)
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Grille Bar", "Front Valance", "Left Quarter Post",
                                            "Right Quarter Post"],
                      parts={**parts, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Rear Step": "Rear Bumper",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Bed Side", "Right Rear Fender Flare*": "Right Bed Side"})


def dodge_dakota():
    """2005 Dodge Dakota Quad Cab: the mid-size Dodge, rounder than the Ram. A rounded nose with a smaller crosshair
    grille in a thick chrome surround, tall lamps with the signals on top, a power bulge on the hood, the fender tops
    swelling over the wheels, a four-door cab, a body-colour bumper with fog lamps, a short bed."""
    L, W = 356, 117
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 118, -96, 24, 15
    ys, yb, yr = G + 26, G + 82, G + 112
    xa, cab_back = 84, -52
    m, g, d, shl, parts, prof = pickup(
        "2005 Dodge Dakota Quad Cab", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=50,
        cab_back=cab_back, b_pillar=-8, rear_door=-8, lip=3.4, tumble=7, roof_arc=1.0, crown=7, hood_rise=1.8,
        bed_floor=G + 56, tailgate_bottom=ys + 4, eng_dx=-18, cab_x=2, seat_dy=20, seat_z=28, exhaust_z=34,
        mirror=(6, 12, 9), tail=(32, 3), y_side_pipes=ys - 7, nose_drop=11, hood_curve=1.6, nose_r=14, nose_flat=0.5,
        lean=2.4)
    m.engine = "v6_modern"
    hw = W / 2
    s = tw + 4
    hood_bulge(m, "Hood Bulge", prof, xa, xf, yb, 2.0, 24, 18, fall=1.6)
    yt = prof.top(xf)
    grp = crosshair(m, prof, 24, ys + 18, yt - 2, proud=1.2, bar=2.6)
    front(m, prof, "Grille Badge", -4.5, 4.5, (ys + 18 + yt - 2) / 2 - 3.5, (ys + 18 + yt - 2) / 2 + 3.5, proud=4.2,
          depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 29, hw - 4, yt - 18, yt - 5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 30, hw - 4, yt - 5, yt - 0.8, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 16, depth=6, wrap=7, rnd=0.45, out=1.8, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys - 2, ys + 7, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 3, 7, proud=6.4, depth=1)
    # the fender tops swelling over the wheels (body colour)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Arch Bulge", ax, R, G + 2 * R + 3, hw - s + 2, hw + 2.0, paint=True)
    m.span("Rear Bumper Pad", "Box", xr - 8.5, xr - 6, ys + 6, ys + 9.2, -20, 20, color=BLACK)
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 13, yb - 9, -12, 12, color=CHROME, part="Tailgate")
    return finish_car(m, g, d, shell=shl + ["Left B Pillar", "Right B Pillar"],
                      parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Bumper Pad": "Rear Bumper",
                             "Left Front Arch Bulge*": "Left Front Fender", "Right Front Arch Bulge*": "Right Front Fender",
                             "Left Rear Arch Bulge*": "Left Bed Side", "Right Rear Arch Bulge*": "Right Bed Side"})


def nissan_frontier():
    """2005 Nissan Frontier King Cab: the tough-looking small Nissan. A tall nose with the thick chrome grille frame
    round a dark grille with two bars and the big badge, tall swept lamps, big boxy black flares over big tyres, a
    long cab with rear-hinged back doors and the window line kinking up behind them, a tube step, tall bed with the
    raised rear corners and tail lamps."""
    L, W = 334, 118
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 106, -99, 24.5, 16
    ys, yb, yr = G + 30, G + 82, G + 113
    xa, cab_back = 72, -40
    m, g, d, shl, parts, prof = pickup(
        "2005 Nissan Frontier King Cab", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=40,
        cab_back=cab_back, rear_door=6, lip=3.6, tumble=6, roof_arc=0.5, crown=5, hood_rise=2.2,
        bed_floor=G + 60, tailgate_bottom=ys + 4, eng_dx=-16, cab_x=8, seat_dy=20, seat_z=28, exhaust_z=34,
        mirror=(6, 12, 9), tail=(36, 1), y_side_pipes=ys - 8, nose_drop=8, hood_curve=1.4, nose_r=10, nose_flat=0.62,
        lean=1.6)
    m.engine = "v6_modern"
    hw = W / 2
    s = tw + 4
    drop(m, "Left Rear Door Handle", "Right Rear Door Handle")
    # the window line kinking up behind the back doors: a painted wedge filling the back of the side glass
    zq = prof.side_z(yb + 8) - 2.6
    m.outline_pair("Quarter Kink", [(cab_back + 1, yb - 0.5), (6, yb - 0.5), (cab_back + 1, yb + 12)], zq - 1.2, zq + 0.8,
                   paint=True, rot=(-prof.lean, 0, 0))
    yt = prof.top(xf)
    # the thick chrome frame, a dark grille with two bars and the badge between them
    front(m, prof, "Grille", -27, 27, yt - 20, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround Top", -31, 31, yt - 3, yt + 0.6, proud=3.0, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -31, 31, yt - 22.5, yt - 19, proud=3.0, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 26.5, 31, yt - 22.5, yt + 0.6, proud=3.0, depth=2.6, n=1, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 27, [yt - 14, yt - 8], h=2.2, proud=2.6, depth=2)
    front(m, prof, "Grille Badge", -7, 7, yt - 15.5, yt - 6.5, proud=3.4, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 32, hw - 3, yt - 17, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 8, ys + 10, depth=6, wrap=6, rnd=0.35, out=1.8, color=GUN)
    front(m, prof, "Front Lower Grille", -24, 24, ys - 5, ys + 3, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys - 1, 7, proud=6.4, depth=1)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 3, hw - s + 1, hw + 4.0, color=BLACK)
    # the raised rear bed corners carrying the tail lamps
    zc = prof.side_z(yb + 2)
    m.pair("Bed Corner", "Box", xr, xr + 14, yb - 1, yb + 4, hw - s, zc + 0.6, paint=True, edge=1.2, steps=1, smooth=True)
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 14, yb - 9, -14, 14, color=CHROME, part="Tailgate")
    zr = prof.side_z(ys - 4)
    m.pair("Step Tube", "Box", cab_back + 4, axf - R - 10, ys - 9, ys - 4, zr - 3, zr + 2, color=CHROME, edge=2.4, steps=2,
           smooth=True)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -16, 16, color=BLACK)
    for p in m.pieces:
        if p["name"] == "Rear Bumper":
            p["color"] = list(GUN)
    return finish_car(m, g, d, shell=shl + ["Grille Surround Top", "Grille Surround Low", "Left Grille Surround Side",
                                            "Right Grille Surround Side", "Left Quarter Kink", "Right Quarter Kink",
                                            "Left Step Tube", "Right Step Tube"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Step": "Rear Bumper",
                             "Left Bed Corner": "Left Bed Side", "Right Bed Corner": "Right Bed Side",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Bed Side", "Right Rear Fender Flare*": "Right Bed Side"})


def chevrolet_avalanche():
    """2002 Chevrolet Avalanche: the pickup-SUV mix. A crew cab whose roof runs back into big grey sail panels
    reaching down to the short bed's tail, grey plastic cladding over the whole lower body and round the arches,
    the Silverado-style nose with a chrome bar and bowtie across the grille, stacked lamps."""
    L, W = 360, 129
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 115, -96, 25, 16
    ys, yb, yr = G + 28, G + 84, G + 120
    xa, cab_back = 82, -50
    m, g, d, shl, parts, prof = pickup(
        "2002 Chevrolet Avalanche", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=48,
        cab_back=cab_back, b_pillar=-6, rear_door=-6, lip=3.0, tumble=6, roof_arc=0.6, crown=6, hood_rise=2.4,
        bed_floor=G + 58, tailgate_bottom=ys + 4, eng_dx=-18, cab_x=4, seat_dy=22, seat_z=30, exhaust_z=36,
        mirror=(6, 14, 10), tail=(30, 2), y_side_pipes=ys - 9, nose_drop=6, hood_curve=1.6, nose_r=10, nose_flat=0.62,
        lean=1.6, rear_bumper=CLAD)
    m.engine = "v8_modern"
    hw = W / 2
    s = tw + 4
    # the sail panels: from the roof's back corners down to the tail, over the bed sides
    xs0 = xr + 18
    ytop = g["roof"][2] - 3
    sail_top = lambda x: yb + 1 + (ytop - yb - 1) * max(0.0, (x - xs0) / (cab_back - xs0)) ** 0.8
    side_panel(m, "Sail Panel", xs0, cab_back + 1, prof, y0=yb - 1, top=sail_top, depth=9, out=0.4, color=CLAD, c=2)
    # cladding along the whole lower body, round the arches as flares
    a1 = axf - R - ARCH
    clad = cladding(m, prof, [("Front Door", -6, a1), ("Rear Door", cab_back + 2, -6)], ys + 18, color=CLAD)
    clad.update(cladding(m, prof, [("Bed Side", axr + R + ARCH, cab_back)], ys + 18, color=CLAD))
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 3, hw - s + 1, hw + 3.2, color=CLAD, edge=0)
    yt = prof.top(xf)
    front(m, prof, "Grille", -32, 32, yt - 24, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -36, 36, yt - 16, yt - 10, proud=3.0, depth=3, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -8, 8, yt - 15.6, yt - 10.4, proud=3.8, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 36, hw - 3, yt - 12, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Lower Lamp", 38, hw - 3, yt - 23, yt - 14, proud=0.9, color=(0.95, 0.85, 0.6), finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 16, depth=7, wrap=7, rnd=0.35, out=2.2, color=CLAD)
    front(m, prof, "Front Lower Grille", -28, 28, ys - 2, ys + 7, proud=7.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 46, ys + 3, 7, proud=7.4, depth=1)
    m.add("Tailgate Bowtie", "Box", (xr - 0.6, yb - 10, 0), (1, 4, 12), color=GOLD, part="Tailgate")
    zr = prof.side_z(ys - 4)
    m.pair("Running Board", "Box", cab_back + 4, a1 - 2, ys - 9, ys - 5, zr - 6, zr + 4, color=CLAD, edge=1.5, steps=1,
           smooth=True)
    g["rollbar"] = (cab_back - 14, yb + 2, yb + 26, hw - s - 4)
    return finish_car(m, g, d, shell=shl + ["Left B Pillar", "Right B Pillar", "Left Sail Panel", "Right Sail Panel",
                                            "Grille Bar", "Left Running Board", "Right Running Board"],
                      parts={**parts, **clad, "Left Lower Lamp": "Headlights", "Right Lower Lamp": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Bed Side", "Right Rear Fender Flare*": "Right Bed Side"})


CARS = [("toyota_tundra_2007", toyota_tundra), ("chevrolet_colorado_2004", chevrolet_colorado),
        ("dodge_dakota_2005", dodge_dakota), ("nissan_frontier_2005", nissan_frontier),
        ("chevrolet_avalanche_2002", chevrolet_avalanche)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
