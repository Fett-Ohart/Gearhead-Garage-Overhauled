"""Batch 1 of the 2002-2010 cars (from the approved candidate list): Chrysler 300, Chevrolet Impala, Chevrolet
Silverado, Honda Civic, Chevrolet Cobalt. Run: python3 -I cars_batch1.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GOLD = (0.85, 0.68, 0.20)


def chrysler_300():
    """2005 Chrysler 300: long flat hood, tall slab sides, a very high belt line under low chopped glass, thick
    C pillars, a big upright chrome-framed grille standing proud of a blunt nose."""
    L, W = 321, 120
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 66, G + 94
    m, g, d, shell, parts, prof = sedan(
        "2005 Chrysler 300", L=L, W=W, axf=99, axr=-96, R=23, tw=15, ys=ys, yb=yb, yr=yr, xa=64, xrf=26, xrr=-68, xc=-104,
        bx=-12, rwd=True, eng_dx=-20, side_pipes=True, crown=4, body_line=(yb - 9, yb - 8),
        belt_rise=2, nose_drop=4, hood_curve=2.4, tail_drop=3, nose_r=8, nose_flat=0.62, tail_r=7, tail_flat=0.62, lean=2.0,
        glass=dict(tumble=7, roof_arc=1.2, ws_bow=0.1, rw_bow=0.12, inset=3.5, c_thick=10, roof_crown=4))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the upright egg-crate grille in a thick chrome frame, standing out of the nose; rectangular headlights wide of it
    front(m, prof, "Grille", -25, 25, ys + 18, yt - 2, proud=2.0, pair=False, color=(0.16, 0.16, 0.18), finish=GRILLE)
    front(m, prof, "Grille Frame Top", -27, 27, yt - 4, yt, proud=3.5, depth=2.5, pair=False, color=CHROME)
    front(m, prof, "Grille Frame Bottom", -27, 27, ys + 16, ys + 19, proud=3.5, depth=2.5, pair=False, color=CHROME)
    front(m, prof, "Grille Frame Side", 24, 27, ys + 16, yt, proud=3.5, depth=2.5, n=1, color=CHROME)
    for i, zz in enumerate((-12.5, 0, 12.5)):
        front(m, prof, f"Grille Bar {i + 1}", zz - 0.8, zz + 0.8, ys + 19, yt - 4, proud=3.0, depth=1.5, n=1, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -7, 7, yt - 2.5, yt + 0.5, proud=4.0, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 29, 53, yt - 14, yt - 3, proud=1.0, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 53, 58, yt - 14, yt - 8, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 16, depth=5, wrap=7, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Fog Light", 36, 46, ys + 4, ys + 10, proud=5.4, depth=2, color=WHITE, finish=LIGHT)
    # back: tall tail lamps at the corners, chrome strip across the trunk, dual chrome tips
    back(m, prof, "Tail Light", 36, 58, ytr - 19, ytr + 1, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -36, 36, ytr - 8, ytr - 5, proud=0.8, depth=2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=5, wrap=7, rnd=0.45, paint=True)
    back(m, prof, "Rear Bumper Strip", -32, 32, ys + 7, ys + 10, proud=5.6, depth=1.5, pair=False, color=BLACK)
    zm = prof.side_z(ys + 15.5)
    m.pair("Side Molding", "Box", -78, 76, ys + 14, ys + 17, zm - 0.3, zm + 0.9, color=CHROME, rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shell + ["Left Side Molding", "Right Side Molding", "Trunk Chrome"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Bumper Strip": "Rear Bumper",
                             "Left Grille Frame Side": "Grille", "Right Grille Frame Side": "Grille"})


def chevrolet_impala():
    """2006 Chevrolet Impala: long plain front-drive sedan, soft rounded nose, a tall arched greenhouse with a
    rounded roof, the belt rising to a tall trunk; split grille with the body-colour bowtie bar."""
    L, W = 326, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 57, G + 95
    m, g, d, shell, parts, prof = sedan(
        "2006 Chevrolet Impala", L=L, W=W, axf=95, axr=-85, R=21.5, tw=14, ys=ys, yb=yb, yr=yr, xa=74, xrf=26, xrr=-62,
        xc=-104, bx=-14, rwd=False, eng_dx=0, crown=6, body_line=(yb - 10, yb - 7),
        belt_rise=5, nose_drop=7, hood_curve=1.6, tail_drop=3, nose_r=14, nose_flat=0.42, tail_r=11, tail_flat=0.5, lean=3.3,
        glass=dict(tumble=10.5, roof_arc=3.5, ws_bow=0.2, rw_bow=0.22, inset=3, c_thick=7))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # body-colour bar with the gold bowtie between an upper and a lower grille, wide headlights
    front(m, prof, "Grille", -24, 24, yt - 8, yt - 1.5, proud=0.8, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Bar", -30, 30, yt - 13, yt - 8, proud=1.6, depth=3, pair=False, paint=True)
    front(m, prof, "Grille Bowtie", -5.5, 5.5, yt - 12.5, yt - 8.5, proud=2.4, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Grille Lower", -26, 26, ys + 17, yt - 13, proud=0.8, pair=False, color=BLACK, finish=GRILLE, part="Grille")
    front(m, prof, "Headlight", 30, 54, yt - 12, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 54, 57.5, yt - 12, yt - 6, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=9, paint=True)
    front(m, prof, "Front Air Dam", -30, 30, ys + 2, ys + 9, proud=5.5, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: wide tail lights with round lamps inside, plate recess between
    back(m, prof, "Tail Light", 26, 56, ytr - 12, ytr + 1.5, proud=0.9, color=RED, finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(44, front=False)
        m.add(f"{side} Tail Lamp Ring", "Round", (x - 1.6, ytr - 5, sz * 44), (8, 1, 8), color=(0.95, 0.25, 0.20),
              finish=LIGHT, rot=(0, 0, 90), part="Tail Lights")
    back(m, prof, "License Recess", -14, 14, ytr - 12, ytr - 2, proud=0.4, depth=1.5, pair=False, color=DARK)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=9, paint=True)
    zm = prof.side_z(ys + 16.5)
    m.pair("Side Molding", "Box", -62, 72, ys + 15, ys + 18, zm - 0.3, zm + 0.9, color=BLACK, rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shell + ["Left Side Molding", "Right Side Molding", "License Recess", "Grille Bar"],
                      parts={**parts, "Front Air Dam": "Front Bumper"})


def chevrolet_silverado():
    """2007 Chevrolet Silverado 1500 regular cab, standard bed: square-shouldered but softened, a broad crowned
    hood, pronounced round wheel flares, big chrome bowtie grille between stacked lamps, chrome bumpers."""
    m = Model("2007 Chevrolet Silverado")
    m.engine = "v8_modern"
    L, W = 334, 130
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 109, -84, 25.5, 16  # 265/70R17 (803 mm; was 25, 12.33)
    ys, yb, yr = G + 26, G + 84, G + 120
    s = tw + 4
    hw = W / 2
    cab_back, bed_front = -36, -38
    xa = 84
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=cab_back, nose_drop=3, hood_curve=2.0, nose_r=7,
                   nose_flat=0.72, tail_r=0, lean=1.5)
    a1 = axf - R - ARCH
    z, doors, gh = truck_cab(m, prof=prof, axf=axf, axr=axr, R=R, tw=tw, cab_back=cab_back, bed_front=bed_front, xa=xa,
                             xrf=52, yr=yr, lip=3.4, tumble=6, crown=7)
    m.add("Tailgate Bowtie", "Box", (xr - 0.6, yb - 10, 0), (1, 4, 12), color=GOLD, part="Tailgate")
    m.span("Tailgate Handle", "Box", xr - 1, xr, yb - 4, yb - 1.5, -8, 8, color=BLACK, part="Tailgate")
    yt = prof.top(xf)
    # front: chrome grille with the wide bar and gold bowtie, headlights stacked high and low
    front(m, prof, "Grille", -34, 34, yt - 28, yt - 3, proud=1.0, pair=False, color=(0.14, 0.14, 0.15), finish=GRILLE)
    front(m, prof, "Grille Bar", -40, 40, yt - 18, yt - 11, proud=3.4, depth=3, pair=False, color=CHROME)
    front(m, prof, "Grille Surround", -36, 36, yt - 3.5, yt - 1, proud=1.8, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -36, 36, yt - 30, yt - 27.5, proud=1.8, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 33.5, 36, yt - 30, yt - 1, proud=1.8, depth=2.4, n=1, color=CHROME)
    front(m, prof, "Grille Bowtie", -8, 8, yt - 17.5, yt - 11.5, proud=4.0, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 38, 61, yt - 14, yt - 3, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Lower Lamp", 40, 61, yt - 27, yt - 17, proud=0.9, color=(0.95, 0.85, 0.6), finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 12, depth=7, wrap=6, rnd=0.35, out=2.0, color=CHROME)
    front(m, prof, "Front Valance", -(hw - 8), hw - 8, ys - 9, ys - 5, proud=2, depth=8, pair=False, color=BLACK)
    step_bumper(m, "Rear Bumper", xr - 8, xr, ys - 4, ys + 8, hw + 1, color=CHROME, edge=3, steps=2, smooth=True)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -18, 18, color=BLACK)
    zt = prof.side_z(yb - 18)
    m.pair("Tail Light", "Box", xr - 1.5, xr + 0.5, yb - 32, yb - 2, hw - s + 2, zt - 1.2, color=RED, finish=LIGHT)
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 10, zm + 4.4), (6, 15, 11), color=BLACK)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 16, ys + 4, axr, 36, 0, ys + 20, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, doors, yb - 10, 0, color=BLACK, prof=prof)
    wipers(m, xa, prof.top(xa) + 3, hw - 8)
    x0, x1, yrt, half = gh["roof"]
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=gh["roof"], dice=(52 - 7, gh["under"](45) - 0.6), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 3, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Door", "Right Door"], bolted_panels=["Left Front Fender", "Right Front Fender", "Left Bed Side", "Right Bed Side"],
             bolt_counts={"Left Bed Side": 0, "Right Bed Side": 0})
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left C Pillar",
                                      "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall", "Left Cab Corner",
                                      "Right Cab Corner", "Front Valance", "Grille Bar", "Grille Surround", "Grille Surround Low",
                                      "Left Grille Surround Side", "Right Grille Surround Side"],
                      parts={"Left Mirror": "Left Door", "Right Mirror": "Right Door", "Left Bed Rail Cap": "Left Bed Side",
                             "Right Bed Rail Cap": "Right Bed Side", "Left Lower Lamp": "Headlights", "Right Lower Lamp": "Headlights",
                             "Rear Step": "Rear Bumper"})


def honda_civic():
    """2006 Honda Civic sedan (8th generation): a one-motion wedge, the steeply raked windshield starting far
    forward over a short hood falling to a low rounded nose, the belt rising to a short high deck, arched roof."""
    L, W = 288, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 54, G + 92
    m, g, d, shell, parts, prof = sedan(
        "2006 Honda Civic", L=L, W=W, axf=85, axr=-88, R=20.25, tw=13, ys=ys, yb=yb, yr=yr, xa=88, xrf=16, xrr=-54,
        xc=-98, bx=-16, rwd=False, eng_dx=4, cab_x=-16, crown=6, body_line=(yb - 13, yb - 6),
        belt_rise=7, nose_drop=12, hood_curve=1.15, tail_drop=2, nose_r=17, nose_flat=0.32, tail_r=10, tail_flat=0.55,
        lean=2.5, glass=dict(tumble=9, roof_arc=2.5, ws_bow=0.04, rw_bow=0.25, inset=2.5, c_thick=8))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # thin black grille bar between headlights sweeping back into the fenders, big lower opening in the bumper
    front(m, prof, "Grille", -17, 17, yt - 7, yt - 1, proud=1.0, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Badge", -3, 3, yt - 6, yt - 2.5, proud=1.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 18, 50, yt - 8, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 50, 54.5, yt - 7, yt - 2.5, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 22, depth=5, wrap=9, paint=True)
    front(m, prof, "Front Lower Grille", -25, 25, ys + 4, ys + 14, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: tail lights wrapping onto the trunk lid and the quarters, short high deck
    back(m, prof, "Tail Light", 20, 53, ytr - 9, ytr + 2, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Garnish", -20, 20, ytr - 7, ytr - 3, proud=0.9, depth=2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 20, front=False, depth=5, wrap=9, paint=True)
    back(m, prof, "Rear Reflector Strip", -30, 30, ys + 6, ys + 8, proud=5.5, depth=1.5, pair=False, color=(0.55, 0.08, 0.06),
         finish=LIGHT)
    return finish_car(m, g, d, shell=shell + ["Trunk Garnish"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Reflector Strip": "Rear Bumper"})


def chevrolet_cobalt():
    """2005 Chevrolet Cobalt coupe: small front-drive two-door, long doors, a low short greenhouse with a fast
    rear window over wide sail C pillars, a short high deck; split grille with the bowtie bar, round tail lamps."""
    L, W = 293, 110
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 56, G + 87
    m, g, d, shell, parts, prof = sedan(
        "2005 Chevrolet Cobalt Coupe", L=L, W=W, axf=88, axr=-80, R=20, tw=13, ys=ys, yb=yb, yr=yr, xa=72, xrf=20,
        xrr=-40, xc=-98, bx=-20, four_doors=False, rwd=False, eng_dx=0, cab_x=-8, crown=5, body_line=(yb - 9, yb - 9),
        belt_rise=4, nose_drop=8, hood_curve=1.5, tail_drop=1, nose_r=12, nose_flat=0.45, tail_r=8, tail_flat=0.6, lean=3.0,
        glass=dict(tumble=8, roof_arc=2.0, ws_bow=0.12, rw_bow=0.08, inset=2.5, c_thick=13))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -22, 22, yt - 7, yt - 1.5, proud=0.8, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Bar", -28, 28, yt - 12, yt - 7, proud=1.6, depth=3, pair=False, paint=True)
    front(m, prof, "Grille Bowtie", -5, 5, yt - 11.5, yt - 7.5, proud=2.4, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Grille Lower", -24, 24, ys + 16, yt - 12, proud=0.8, pair=False, color=BLACK, finish=GRILLE, part="Grille")
    front(m, prof, "Headlight", 28, 51, yt - 11, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 16, depth=5, wrap=8, paint=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(40, front=True)
        m.add(f"{side} Fog Light", "Round", (x + 5.2, ys + 7, sz * 40), (6, 1, 6), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    # back: pairs of round lamps in each tail light
    back(m, prof, "Tail Light", 24, 52, ytr - 12, ytr + 1.5, proud=0.9, color=(0.45, 0.07, 0.06), finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((31, 44)):
            x, _ = prof.end_x(zz, front=False)
            m.add(f"{side} Tail Lamp {i + 1}", "Round", (x - 1.6, ytr - 5, sz * zz), (8.5, 1, 8.5), color=RED, finish=LIGHT,
                  rot=(0, 0, 90), part="Tail Lights")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=5, wrap=8, paint=True)
    back(m, prof, "Rear Diffuser", -30, 30, ys - 1, ys + 3, proud=4.5, depth=3, pair=False, color=BLACK)
    return finish_car(m, g, d, shell=shell + ["Grille Bar"],
                      parts={**parts, "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Rear Diffuser": "Rear Bumper"})


CARS = [("chrysler_300", chrysler_300), ("chevrolet_impala", chevrolet_impala), ("chevrolet_silverado", chevrolet_silverado),
        ("honda_civic", honda_civic), ("chevrolet_cobalt", chevrolet_cobalt)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
