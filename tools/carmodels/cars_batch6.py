"""Batch 6 of the 2002-2010 cars (from the approved candidate list): 2007 Toyota FJ Cruiser, 2006 Dodge Sprinter 2500
High Roof, 2002 MINI Cooper, 2005 Ford Escape, 2005 Chevrolet Corvette. Run: python3 -I cars_batch6.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402
from cars_batch3 import crosshair  # noqa: E402

GUN = (0.20, 0.20, 0.22)
CLAD = (0.40, 0.40, 0.42)
FORD_BLUE = (0.15, 0.25, 0.70)


def drop(m, *names):
    """Take pieces out again (a helper's door handles on doors that have none, ...)."""
    m.pieces[:] = [p for p in m.pieces if p["name"] not in names]


def toyota_fj_cruiser():
    """2007 Toyota FJ Cruiser: the retro off-roader (after the FJ40). A short square nose with the round lamps in a
    full-width grille under the white bar, a near-upright windshield with three wipers, the white roof floating over
    black-framed glass and a very wide C pillar, rear half doors with no handles, black flares over big tyres, the spare
    on the side-hinged back door."""
    L, W = 299, 122
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 28, G + 80, G + 116
    axf, axr, R = 97, -75, 25
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2007 Toyota FJ Cruiser", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=66, xrf=54, xrr=xr + 6,
        xc=xr + 3, doors=[("Front Door", 4, a1), ("Rear Door", a0, 4)], rwd=True, kind="suv", eng_dx=-14, cab_x=0,
        hood_rise=2.0, hood_crown=4, pillar=BLACK, seat_dy=22, seat_z=28, exhaust_z=34, mirror=(6, 11, 9), lips=False,
        liftgate=False, nose_drop=3, hood_curve=1.6, tail_drop=0, nose_r=7, nose_flat=0.75, tail_r=5, tail_flat=0.82,
        lean=1.2, glass=dict(tumble=4, roof_arc=0.3, ws_bow=0.02, rw_bow=0.0, inset=3, c_thick=18, roof_crown=2.5,
                             roof_over=2.0, roof_color=WHITE))
    m.engine = "v6_modern"
    hw = W / 2
    drop(m, "Left Rear Door Handle", "Right Rear Door Handle")  # the rear half doors open from inside
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 2, hw - 16 - 4, hw + 4.5)
    yt, ytr = prof.top(xf), prof.top(xr)
    # the white bar over a full-width dark grille, round lamps in its ends, the badge in the middle
    front(m, prof, "Grille", -(hw - 4), hw - 4, yt - 20, yt - 6, proud=0.8, depth=2.5, pair=False, color=(0.10, 0.10, 0.11),
          finish=GRILLE, n=14)
    front(m, prof, "Grille Bar", -(hw - 3), hw - 3, yt - 6, yt - 0.5, proud=1.6, depth=2.5, pair=False, color=WHITE, n=14)
    round_lamp(m, prof, "Headlight", hw - 13, yt - 13, 12, proud=1.4, depth=1.6)
    front(m, prof, "Grille Badge", -6, 6, yt - 15, yt - 10, proud=1.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Turn Signal", hw - 6, hw - 1, yt - 19, yt - 7, proud=1.0, depth=2, n=1, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf - 2, xf + 7, ys - 6, ys + 10, -(hw + 1), hw + 1, color=GUN, edge=2.5, steps=2,
           smooth=True)
    step_bumper(m, "Rear Bumper", xr - 6, xr + 2, ys - 6, ys + 8, hw + 1, color=GUN, edge=2.5, steps=2, smooth=True)
    # the back door (hinged on the right) with the spare, tall tail lamps in the corners
    back(m, prof, "Back Door", -(hw * 0.82 - 1), hw * 0.82 - 1, ys + 12, ytr - 0.5, proud=0.7, depth=2, pair=False,
         paint=True, n=8)
    back(m, prof, "Tail Light", hw * 0.82, hw - 1, yb - 26, yb - 2, proud=1.0, n=1, color=RED, finish=LIGHT)
    m.add("Spare Tire", "Wheel", (xr - 11, yb - 18, -6), (2 * R - 6, 2 * R - 6, 16), color=GREY, rot=(0, 90, 0))
    m.add("Spare Tire Carrier", "Box", (xr - 1.8, yb - 18, -6), (3.4, 10, 10), color=BLACK)
    # the third wiper
    m.add("Wiper 3", "Box", (66 - 6, prof.top(66) + 3.2, -(hw - 10) * 0.75), (3, 1.2, (hw - 10) * 0.6), color=BLACK,
          rot=(0, 12, 0), part="Wipers")
    g.update(spoiler=None, side_pipes=True, y_side_pipes=ys - 8, doors=["Left Front Door", "Right Front Door"],
             bolt_counts={"Back Door": 2, "Left Rear Door": 1, "Right Rear Door": 1},
             cb=(xr + 14, g["roof"][2] - 0.3, g["roof"][3] - 10))
    return finish_car(m, g, d, shell=shl + ["Grille Bar"],
                      parts={**parts, "Left Front Fender Flare*": "Left Front Fender",
                             "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Rear Quarter Panel",
                             "Right Rear Fender Flare*": "Right Rear Quarter Panel",
                             "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Spare Tire Carrier": "Back Door", "Wiper 3": "Windshield"})


def dodge_sprinter():
    """2006 Dodge Sprinter 2500 High Roof (the first one): a very tall cargo box on a short sloping nose. The steep
    windshield runs on from the hood, the high roof's front hangs over it, tall swept headlamps either side of the
    crosshair grille, a sliding door on the right, twin rear doors, plain slab sides."""
    L, W = 378, 125
    m, g, d, shl, parts, prof = cargo_van(
        "2006 Dodge Sprinter 2500", L=L, W=W, axf=128, axr=-99, R=23, tw=15, ys=G + 22, yh=G + 82, yb=G + 88,
        yg=G + 128, yr=G + 168, xa=92, xw=50, xb=40, nose_drop=16, nose_r=12, nose_flat=0.55, hood_curve=1.3,
        hood_rise=2.5, lean=1.2, slide=(-58, 30), cab_x=50, seat_dy=30, seat_z=30, eng_dx=-8, exhaust_z=38,
        mirror=(5, 20, 11), cowl=False, eng_scale=0.7)
    m.engine = "diesel_modern"
    xf, xr = L / 2, -L / 2
    hw = W / 2
    ys, yb = G + 22, G + 88
    yt = prof.top(xf)
    grp = crosshair(m, prof, 22, ys + 22, yt - 1, proud=1.2, bar=2.0)
    front(m, prof, "Grille Badge", -4, 4, yt - 10, yt - 6, proud=3.4, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 26, 54, ys + 24, yt + 1, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 54, 60, ys + 24, ys + 36, proud=0.7, depth=2.5, n=1, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 20, depth=6, wrap=8, rnd=0.35, out=1.5, color=GUN)
    front(m, prof, "Front Lower Grille", -28, 28, ys + 2, ys + 10, proud=7.0, depth=2, pair=False, color=BLACK,
          finish=GRILLE)
    step_bumper(m, "Rear Bumper", xr - 7, xr, ys - 4, ys + 8, hw + 1, color=GUN, edge=2.5, steps=2, smooth=True)
    back(m, prof, "Tail Light", 54, 61.5, ys + 6, ys + 40, proud=0.8, n=1, color=RED, finish=LIGHT)
    # the rubbing strip along the sides
    zs = prof.side_z(ys + 14)
    m.pair("Side Strip", "Box", -150, 100, ys + 12, ys + 17, zs - 0.4, zs + 1.0, color=GUN, rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shl + ["Left Side Strip", "Right Side Strip"],
                      parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper"})


def mini_cooper():
    """2002 MINI Cooper (R50): a tiny two-door hatch with its wheels pushed to the corners. A clamshell bonnet with
    the big round lamps standing up at its sides, the hexagon grille with the chrome bar, black pillars all round
    under a white roof that seems to float, an upright hatch, round-cornered upright tail lamps."""
    L, W = 232, 108
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 10, G + 58, G + 90
    axf, axr, R = 81, -77, 19.5
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    xa = 46
    m, g, d, shl, parts, prof = two_box(
        "2002 MINI Cooper", L=L, W=W, axf=axf, axr=axr, R=R, tw=13, ys=ys, yb=yb, yr=yr, xa=xa, xrf=16, xrr=xr + 8,
        xc=xr + 4, doors=[("Door", -34, a1), ("Quarter Skin", a0, -34)], rwd=False, kind="car", eng_dx=0, cab_x=-14,
        hood_rise=2.4, hood_crown=8, hood_inset=1.0, pillar=BLACK, seat_dy=17, seat_z=24, exhaust_z=24,
        mirror=(7, 6, 6), b_pillars=[-34], eng_scale=0.62, belt_rise=1, nose_drop=12, hood_curve=1.4, tail_drop=2, nose_r=16,
        nose_flat=0.42, tail_r=9, tail_flat=0.66, lean=3.0,
        glass=dict(tumble=6, roof_arc=1.0, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=8, roof_crown=4, roof_over=1.8,
                   roof_color=WHITE, pillar_color=BLACK))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the big round lamps in the bonnet's front corners, the hexagon grille and its chrome bar, the badge on the nose
    round_lamp(m, prof, "Headlight", hw - 15, yt - 6, 15, proud=1.2, depth=2)
    round_lamp(m, prof, "Headlight Ring", hw - 15, yt - 6, 17, proud=0.6, depth=1.4, color=CHROME, finish=PLAIN)
    front(m, prof, "Grille", -14, 14, yt - 11, yt - 3, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Frame", -15, 15, yt - 3.5, yt - 1.5, proud=1.6, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -14, 14, yt - 7.8, yt - 6.4, proud=1.8, depth=1.6, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -6, 6, yt + 0.5, yt + 2.5, proud=1.0, depth=1, pair=False, color=CHROME, part="Hood")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 18, depth=5, wrap=0.5, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -16, 16, ys + 4, ys + 9, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 36, ys + 7, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 36, 50, ytr - 16, ytr - 1, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -9, 9, ytr - 9, ytr - 6, proud=1.4, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=4.5, wrap=0.5, rnd=0.6, paint=True)
    g.update(rollbar=None, cb=(xr + 22, g["roof"][2] - 0.3, g["roof"][3] - 10),
             bolt_counts={"Liftgate": 2, "Left Quarter Skin": 0, "Right Quarter Skin": 0})
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Left Quarter Skin", "Right Quarter Skin"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Handle": "Liftgate", "Grille Bar": "Grille",
                             "Left Headlight Ring": "Headlights", "Right Headlight Ring": "Headlights"})


def ford_escape():
    """2005 Ford Escape: the boxy small SUV. An upright nose with a chrome-barred grille and the blue oval between
    square lamps, grey cladding all along the bottom and round the arches, flat sides, a big square glasshouse, roof
    rails, tall tail lamps either side of the liftgate."""
    L, W = 281, 114
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 74, G + 110
    axf, axr, R = 88, -80, 23.25  # 235/70R16 (735 mm; was 22, 12.33)
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    doors = [("Front Door", -6, a1), ("Rear Door", a0, -6)]
    m, g, d, shl, parts, prof = two_box(
        "2005 Ford Escape", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=64, xrf=30, xrr=xr + 8,
        xc=xr + 4, doors=doors, rwd=False, kind="suv", eng_dx=2, cab_x=-4, hood_rise=2.0, hood_crown=5, pillar=BLACK,
        seat_dy=21, seat_z=26, exhaust_z=30, mirror=(6, 10, 8), body_line=yb - 7, belt_rise=1.5, nose_drop=7,
        hood_curve=1.5, tail_drop=0.5, nose_r=9, nose_flat=0.6, tail_r=6, tail_flat=0.78, lean=1.6,
        glass=dict(tumble=5, roof_arc=0.6, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=7, roof_crown=3.5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    clad = cladding(m, prof, doors, ys + 12)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 3, hw - 14 - 4, hw + 2.6, color=CLAD, edge=0)
    front(m, prof, "Grille", -24, 24, yt - 15, yt - 2, proud=1.0, pair=False, color=(0.14, 0.14, 0.15), finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 24, [yt - 11, yt - 6], h=1.8, proud=2.2)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 2.6, yt - 8.5, 0), (4.6, 1.2, 13), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 26, 52, yt - 14, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 5, ys + 13, depth=6, wrap=7, rnd=0.4, out=1.5, color=CLAD)
    front(m, prof, "Front Lower Grille", -26, 26, ys - 2, ys + 6, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 38, ys + 2, 6, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 42, 54, yb - 20, yb + 8, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -10, 10, yb - 8, yb - 4, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 5, ys + 12, front=False, depth=6, wrap=7, rnd=0.4, out=1.5, color=CLAD)
    # stock roof rails (the kit's roof rack crossbars sit on them)
    x0r, x1r, yrt, half = g["roof"]
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Roof Side Rail", "Box", ((x0r + x1r) / 2 - 4, yrt + 0.6, sz * (half - 3)), (x1r - x0r - 28, 2.2, 2.6),
              color=(0.60, 0.60, 0.62), edge=0.9, steps=1, smooth=True)
    g.update(side_pipes=True, y_side_pipes=ys - 7)
    return finish_car(m, g, d, shell=shl + ["Left Roof Side Rail", "Right Roof Side Rail"],
                      parts={**parts, **clad, **grp, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Rear Quarter Panel",
                             "Right Rear Fender Flare*": "Right Rear Quarter Panel"})


def chevrolet_corvette():
    """2005 Chevrolet Corvette (C6): very low and wide. A long low hood falling to a sharp nose with the wide oval
    intake under it, the exposed teardrop lamps on the fender tops, a very raked windshield, a short roof running on
    into the big fastback hatch glass, the vents behind the front wheels, the high rear haunches with four round tail
    lamps and four pipes in the middle."""
    L, W = 284, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 9, G + 53, G + 80
    m, g, d, shl, parts, prof = sedan(
        "2005 Chevrolet Corvette", L=L, W=W, axf=92, axr=-80, R=21, tw=16, ys=ys, yb=yb, yr=yr, xa=36, xrf=-4, xrr=-40,
        xc=-104, bx=-30, four_doors=False, rwd=True, eng_dx=-14, cab_x=-24, crown=7, hood_rise=2.6, seat_z=24, seat_dy=12,
        exhaust_z=22, body_line=(yb - 10, yb - 6), eng_scale=0.6,
        belt_rise=5, nose_drop=11, hood_curve=2.6, tail_drop=3, nose_r=18, nose_flat=0.35, tail_r=10, tail_flat=0.62,
        lean=3.5, glass=dict(tumble=11, roof_arc=2.0, ws_bow=0.08, rw_bow=0.06, inset=4, c_thick=9, roof_crown=6,
                             roof_fall=4.0))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # exposed teardrop lamps lying on the fender tops near the nose
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = hw - 15
        x = prof.end_x(zl)[0] - 9
        y = surface_y(m, ["Front End", "Left Front Fender", "Right Front Fender", "Hood"], x, sz * zl) or prof.top(x)
        m.add(f"{side} Headlight", "Ball", (x, y - 0.6, sz * zl), (20, 4, 13), color=WHITE, finish=LIGHT, rot=(0, -sz * 8, -10))
    # the wide oval intake in the nose, the crossed-flags badge above it
    front(m, prof, "Grille", -30, 30, ys + 4, ys + 13, proud=1.6, pair=False, color=BLACK, finish=GRILLE, n=12)
    front(m, prof, "Grille Badge", -4, 4, yt - 4, yt - 0.5, proud=1.0, depth=1, pair=False, color=(0.80, 0.15, 0.10),
          part="Hood")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 3, depth=4, wrap=0.5, rnd=0.6, paint=True)
    # the vents behind the front wheels
    vents = side_slots(m, prof, "Side Vent", 58, yb - 22, yb - 10, n=2, pitch=5, width=3, slant=-14)
    # four round tail lamps in a dark panel, four pipes in the middle
    back(m, prof, "Tail Panel", -(hw - 10), hw - 10, ytr - 13, ytr - 1, proud=0.5, depth=2, pair=False, color=BLACK, n=12)
    for i, zz in enumerate((hw - 14, hw - 27)):
        round_lamp(m, prof, f"Tail Lamp {i + 1}", zz, ytr - 7, 10, front=False, proud=1.2, color=RED, part="Tail Lights")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 14, front=False, depth=5, wrap=9, rnd=0.5, paint=True)
    back(m, prof, "Rear Diffuser", -28, 28, ys - 1, ys + 3, proud=5.0, depth=2.5, pair=False, color=BLACK)
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((5, 11)):
            x, _ = prof.end_x(zz, front=False)
            m.add(f"{side} Exhaust Tip {i + 1}", "Round", (x - 4.5, ys + 4.5, sz * zz), (4.8, 6, 4.8), color=CHROME,
                  rot=(0, 0, 90), part="Rear Bumper")
    return finish_car(m, g, d, shell=shl + ["Tail Panel"] + vents,
                      parts={**parts, "Rear Diffuser": "Rear Bumper"})


CARS = [("toyota_fj_cruiser", toyota_fj_cruiser), ("dodge_sprinter_2006", dodge_sprinter), ("mini_cooper_2002", mini_cooper),
        ("ford_escape_2005", ford_escape), ("chevrolet_corvette_2005", chevrolet_corvette)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
