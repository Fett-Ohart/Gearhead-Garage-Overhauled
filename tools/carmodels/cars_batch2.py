"""Batch 2 of the 2002-2010 cars (from the approved candidate list): 2005 Ford Mustang GT, 2007 Toyota Camry,
2005 Chrysler PT Cruiser, 2003 Dodge Ram 1500, 2003 Hummer H2. Run: python3 -I cars_batch2.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

SILVER = (0.70, 0.71, 0.74)


def ford_mustang():
    """2005 Ford Mustang GT coupe (S197, the retro one): long flat hood over a blunt upright nose with a big
    trapezoid grille and round lamps, a short high deck, a fastback roof falling to it over wide sail C pillars,
    the side scoop ahead of the rear wheel, three-bar tail lamps."""
    L, W = 306, 120
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 60, G + 88
    m, g, d, shl, parts, prof = sedan(
        "2005 Ford Mustang GT", L=L, W=W, axf=97, axr=-77, R=21.5, tw=15, ys=ys, yb=yb, yr=yr, xa=56, xrf=8, xrr=-30,
        xc=-106, bx=-22, four_doors=False, rwd=True, eng_dx=-22, cab_x=-8, crown=4, side_pipes=True,
        body_line=(yb - 8, yb - 6), hood_rise=2.0, seat_z=27,
        belt_rise=3, nose_drop=5, hood_curve=2.4, tail_drop=2, nose_r=8, nose_flat=0.62, tail_r=6, tail_flat=0.72,
        lean=2.5, glass=dict(tumble=8, roof_arc=1.4, ws_bow=0.06, rw_bow=0.05, inset=3, c_thick=14, roof_fall=4.0))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the hood's raised middle (power dome)
    shell(m, "Hood Dome", [(x, prof.top(x) - 1, prof.top(x) + 3.4 - 1.2 * (x - 56) / 97, 15, 10, 1.0)
                           for x in (60, 85, 110, 135)], paint=True, part="Hood")
    # big upright trapezoid grille, round lamps inside it (the GT), pony badge; headlights at the corners
    front(m, prof, "Grille", -30, 30, ys + 17, yt - 2, proud=1.2, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Badge", -5, 5, ys + 26, ys + 31, proud=2.2, depth=1.2, pair=False, color=CHROME, part="Grille")
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(21)
        m.add(f"{side} Grille Lamp", "Round", (x + 1.6, yt - 9, sz * 21), (8, 1.2, 8), color=WHITE, finish=LIGHT,
              rot=(0, 0, 90), part="Headlights")
    front(m, prof, "Headlight", 32, 55, yt - 11, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 2, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: three vertical bars in each tail lamp, the round badge between them, the high short deck
    for i, (z0, z1) in enumerate(((22, 30), (31.5, 39.5), (41, 49))):
        back(m, prof, f"Tail Light {i + 1}", z0, z1, ytr - 15, ytr - 1, proud=0.9, n=2, color=RED, finish=LIGHT,
             part="Tail Lights")
    back(m, prof, "Tail Panel", -20, 20, ytr - 15, ytr - 1, proud=0.5, depth=2, pair=False, color=BLACK)
    x, _ = prof.end_x(0, front=False)
    m.add("Tail Badge", "Round", (x - 1.0, ytr - 8, 0), (10, 1.2, 10), color=CHROME, rot=(0, 0, 90))
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    back(m, prof, "Rear Valance", -34, 34, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    # the side scoop ahead of the rear arch
    zs = prof.side_z(yb - 16)
    m.pair("Side Scoop", "Box", -52, -36, yb - 21, yb - 12, zs - 1.5, zs + 0.8, color=BLACK, rot=(-prof.lean, 0, 0),
           edge=0.8, steps=1, smooth=True)
    g.update(nitrous=(-42, prof.top(-42) - 0.6, 0), firewall=56 - 6)
    return finish_car(m, g, d, shell=shl + ["Tail Panel", "Tail Badge", "Left Side Scoop", "Right Side Scoop"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Valance": "Rear Bumper"})


def toyota_camry():
    """2007 Toyota Camry (XV40): smooth front-drive sedan, a rounded nose with a wide trapezoid chrome-barred
    grille between swept-back headlights, a tall arched roof, the belt rising to a high short deck, tail lamps
    wrapping round the corners."""
    L, W = 307, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 94
    m, g, d, shl, parts, prof = sedan(
        "2007 Toyota Camry", L=L, W=W, axf=90, axr=-88, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=76, xrf=22, xrr=-56,
        xc=-102, bx=-16, rwd=False, eng_dx=2, cab_x=-12, crown=6, body_line=(yb - 12, yb - 5), pillar=BLACK,
        belt_rise=6, nose_drop=10, hood_curve=1.35, tail_drop=2.5, nose_r=17, nose_flat=0.36, tail_r=12, tail_flat=0.5,
        lean=3.0, glass=dict(tumble=9, roof_arc=4.0, ws_bow=0.14, rw_bow=0.24, inset=2.8, c_thick=7))
    m.engine = "four_modern"
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -22, 22, yt - 11, yt - 1.5, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    for i, y in enumerate((yt - 9, yt - 5.5)):
        front(m, prof, f"Grille Bar {i + 1}", -22, 22, y - 0.8, y + 0.8, proud=1.8, depth=1.5, pair=False, color=CHROME)
    front(m, prof, "Grille Surround", -23, 23, yt - 2.2, yt - 0.6, proud=1.6, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 8, yt - 3.5, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 23, 54, yt - 10, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=10, paint=True)
    front(m, prof, "Front Lower Grille", -27, 27, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(42, front=True)
        m.add(f"{side} Fog Light", "Round", (x + 5.0, ys + 7, sz * 42), (6, 1, 6), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    back(m, prof, "Tail Light", 24, 56, ytr - 11, ytr + 1.5, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -22, 22, ytr - 8, ytr - 5.5, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 19, front=False, depth=5, wrap=10, paint=True)
    back(m, prof, "Rear Reflector Strip", -36, 36, ys + 5, ys + 7, proud=5.5, depth=1.5, pair=False,
         color=(0.55, 0.08, 0.06), finish=LIGHT)
    return finish_car(m, g, d, shell=shl + ["Trunk Chrome", "Grille Surround"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Reflector Strip": "Rear Bumper"})


def pt_cruiser():
    """2005 Chrysler PT Cruiser: the 1930s-style tall wagon. The fender line falls away to the nose under a tall
    narrow raised hood carrying the chrome-barred grille, pontoon front fenders bulge out over the wheels with the
    headlights in them, a tall arched roof, a near upright liftgate with the tail lamps up the corners."""
    L, W = 274, 109
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 62, G + 102
    axf, axr, R = 84, -84, 20
    a1 = axf - R - ARCH
    xa = 60
    m, g, d, shl, parts, prof = two_box(
        "2005 Chrysler PT Cruiser", L=L, W=W, axf=axf, axr=axr, R=R, tw=13, ys=ys, yb=yb, yr=yr, xa=xa, xrf=18,
        xrr=-128, xc=-133, doors=[("Front Door", -14, a1), ("Rear Door", axr + R + ARCH, -14)], rwd=False, kind="car",
        eng_dx=4, cab_x=-2, hood_rise=1.0, hood_crown=8, hood_inset=14, pillar=BLACK, seat_dy=20, seat_z=24,
        belt_rise=2, nose_drop=17, hood_curve=1.1, tail_drop=3, nose_r=18, nose_flat=0.3, tail_r=8, tail_flat=0.62,
        lean=2.5, glass=dict(tumble=8, roof_arc=4.5, ws_bow=0.1, rw_bow=0.06, inset=3.5, c_thick=7, roof_crown=6))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the tall narrow raised hood running out to the grille
    hood_top = lambda x: yb + 1.5 - 5.5 * max(0.0, (x - xa) / (xf - xa)) ** 1.6
    shell(m, "Hood Center", [(x, prof.top(x) - 3, hood_top(x), 27, 21, 1.0) for x in prof.xs(xa + 1, xf - 4, 15)],
          paint=True, part="Hood")
    yg = hood_top(xf - 4)
    # the pontoon fenders bulging out over the front wheels, headlights at their front
    pod_fender(m, "Fender Pod", axf, R, prof, z_in=hw - 14, z_out=hw + 8, x_back=axf - R - 18, x_front=xf - 5,
               y_low=ys + 9, thick=9, flat=0.5, fall=0.0036, paint=True, part="Front Fender")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight", "Round", (xf - 7.5, G + 2 * R + 5.5, sz * (hw - 4)), (12.5, 2.4, 12.5), color=WHITE,
              finish=LIGHT, rot=(0, 0, 90))
    # the grille on the raised hood's nose: chrome bars, the winged badge on top
    x0, _ = prof.end_x(0)
    xg = min(x0, xf - 4) + 1.0
    m.span("Grille", "Box", xg - 2, xg, ys + 16, yg - 1, -19, 19, color=BLACK, finish=GRILLE)
    for i, y in enumerate(range(int(ys + 19), int(yg - 2), 5)):
        m.span(f"Grille Bar {i + 1}", "Box", xg - 1, xg + 1.2, y - 0.9, y + 0.9, -19, 19, color=CHROME)
    m.span("Grille Badge", "Box", xg - 1, xg + 1.8, yg - 3.5, yg + 0.5, -6, 6, color=CHROME, part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 16, depth=5, wrap=6, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -20, 20, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: tall tail lamps up the corners, chrome handle on the liftgate
    back(m, prof, "Tail Light", 32, 50, ytr - 24, ytr + 6, proud=1.4, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -10, 10, ytr - 12, ytr - 8, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=4.5, wrap=6, rnd=0.6, paint=True)
    g.update(rollbar=None, radiator_cover=["Grille", "Hood"])
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate"})


def dodge_ram():
    """2003 Dodge Ram 1500 Quad Cab: the big-rig look, a tall raised hood standing above dropped front fenders, the
    huge chrome crosshair grille, tall stacked headlamps, a square lofted cab with four doors, a short bed."""
    m = Model("2003 Dodge Ram 1500")
    L, W = 370, 127
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 126, -123, 25, 16
    ys, yb, yr = G + 27, G + 82, G + 123
    s = tw + 4
    hw = W / 2
    cab_back, bed_front = -60, -62
    xa = 92
    m.engine = "v8_modern"
    # the fenders fall away from the hood: the body top drops 7 towards the nose at the sides
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=cab_back, nose_drop=9, hood_curve=1.3, nose_r=7,
                   nose_flat=0.72, tail_r=0, lean=1.2)
    z, doors, gh = truck_cab(m, prof=prof, axf=axf, axr=axr, R=R, tw=tw, cab_back=cab_back, bed_front=bed_front, xa=xa,
                             xrf=62, yr=yr, b_pillar=-12, rear_door=-12, lip=3.2, tumble=5, crown=4, hood_rise=1.0,
                             bed_floor=G + 56, tailgate_bottom=ys + 4)
    # the raised middle of the hood (big-rig): a crowned block running to the grille
    hood_top = lambda x: yb + 2.5 - 2.5 * max(0.0, (x - xa) / (xf - xa)) ** 2
    shell(m, "Hood Bulge", [(x, prof.top(x) - 4, hood_top(x), 36, 28, 1.0) for x in prof.xs(xa + 2, xf - 3, 18)],
          paint=True, part="Hood")
    yt = prof.top(xf)
    yg = hood_top(xf - 3)
    # the crosshair grille: chrome surround, a cross in the middle, dark mesh in the four openings
    front(m, prof, "Grille", -30, 30, ys + 12, yg - 2, proud=1.2, pair=False, color=(0.12, 0.12, 0.13), finish=GRILLE)
    front(m, prof, "Grille Surround Top", -33, 33, yg - 3, yg, proud=3.0, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -33, 33, ys + 10, ys + 13, proud=3.0, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 29.5, 33, ys + 10, yg, proud=3.0, depth=2.6, n=1, color=CHROME)
    yc = (ys + 12 + yg - 2) / 2
    front(m, prof, "Grille Cross Bar", -30, 30, yc - 2.2, yc + 2.2, proud=3.4, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Cross Post", -2.4, 2.4, ys + 12, yg - 2, proud=3.4, depth=2.4, n=1, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -5, 5, yc - 3.5, yc + 3.5, proud=4.6, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 35, 58, yt - 16, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Lower Lamp", 37, 58, yt - 26, yt - 17, proud=0.9, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 7, ys + 10, depth=7, wrap=6, rnd=0.35, out=2.0, color=CHROME)
    front(m, prof, "Front Valance", -(hw - 8), hw - 8, ys - 10, ys - 6, proud=2, depth=8, pair=False, color=BLACK)
    m.span("Rear Bumper", "Box", xr - 8, xr, ys - 4, ys + 9, -(hw + 1), hw + 1, color=CHROME, edge=3, steps=2, smooth=True)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -18, 18, color=BLACK)
    zt = prof.side_z(yb - 18)
    m.pair("Tail Light", "Box", xr - 1.5, xr + 0.5, yb - 34, yb - 2, hw - s + 2, zt - 1.2, color=RED, finish=LIGHT)
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 12, yb - 8, -14, 14, color=CHROME, part="Tailgate")
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 10, zm + 4.4), (6, 15, 11), color=BLACK)
    zr = prof.side_z(ys - 4)
    m.pair("Running Board", "Box", cab_back + 4, axf - R - 6, ys - 7, ys - 3, zr - 5, zr + 5, color=BLACK, edge=1.5, steps=1,
           smooth=True)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 4, axr, 36, 0, ys + 20, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, doors, yb - 10, prof.side_z(yb - 10) - 0.3, color=BLACK)
    wipers(m, xa, prof.top(xa) + 3, hw - 8)
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=gh["roof"], dice=(62 - 7, gh["under"](55) - 0.6), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 12, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall",
                                      "Left Running Board", "Right Running Board", "Left Cab Corner", "Right Cab Corner",
                                      "Front Valance", "Grille Surround Top", "Grille Surround Low", "Left Grille Surround Side",
                                      "Right Grille Surround Side"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door",
                             "Left Bed Rail Cap": "Left Bed Side", "Right Bed Rail Cap": "Right Bed Side",
                             "Grille Cross Bar": "Grille", "Grille Cross Post": "Grille", "Left Lower Lamp": "Headlights",
                             "Right Lower Lamp": "Headlights", "Rear Step": "Rear Bumper"})


def hummer_h2():
    """2003 Hummer H2: all flat slabs: tall slab sides with hardly any lean, a short flat hood, an upright shallow
    windshield under a flat roof, the seven-slot grille with round lamps, black flares over huge tyres, a brush
    guard, the spare on the side-hinged back door."""
    L, W = 309, 132
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 36, G + 94, G + 128
    axf, axr, R = 104, -96, 28.5
    a1 = axf - R - ARCH
    m, g, d, shl, parts, prof = two_box(
        "2003 Hummer H2", L=L, W=W, axf=axf, axr=axr, R=R, tw=19, ys=ys, yb=yb, yr=yr, xa=60, xrf=44, xrr=xr + 5,
        xc=xr + 3, doors=[("Front Door", -6, a1), ("Rear Door", axr + R + ARCH, -6)], rwd=True, kind="suv",
        eng_dx=-16, cab_x=-2, hood_rise=1.5, hood_crown=3, hood_inset=2, pillar=BLACK, seat_dy=22, seat_z=30, lips=False,
        exhaust_z=36, mirror=(6, 12, 9), liftgate=False,
        nose_drop=2, hood_curve=1.6, tail_drop=0, nose_r=5, nose_flat=0.86, tail_r=4, tail_flat=0.88, lean=0.8,
        glass=dict(tumble=3, roof_arc=0.3, ws_bow=0.02, rw_bow=0.0, inset=2.5, c_thick=6, roof_crown=2.5, roof_over=1.5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 1, hw - 19 - 6, hw + 6)
    for i, zz in enumerate(range(-24, 25, 8)):
        front(m, prof, f"Grille Slot {i + 1}", zz - 2.4, zz + 2.4, yt - 26, yt - 4, proud=0.8, depth=1.8, n=1, pair=False,
              color=BLACK)
    x0, _ = prof.end_x(40)
    m.pair_at("Headlight", "Round", (x0 + 1, yt - 14, 40), (14, 2.4, 14), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    m.pair_at("Turn Signal", "Box", (x0 + 0.8, yt - 24, 52), (1.6, 4, 7), color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 9, ys - 8, ys + 8, -(hw + 2), hw + 2, color=BLACK, edge=2, steps=2, smooth=True)
    # brush guard over the grille: two uprights from the bumper and a top bar
    m.pair("Brush Guard Upright", "Box", xf + 9, xf + 12, ys + 4, yt - 2, 26, 30, color=BLACK, edge=1, steps=1, smooth=True)
    m.span("Brush Guard Top", "Box", xf + 9, xf + 12, yt - 5, yt - 2, -30, 30, color=BLACK, edge=1, steps=1, smooth=True)
    m.span("Rear Bumper", "Box", xr - 7, xr, ys - 6, ys + 6, -(hw + 1), hw + 1, color=BLACK, edge=2, steps=2, smooth=True)
    back(m, prof, "Tail Light", 54, 63, yb - 26, yb - 4, proud=0.9, n=2, color=RED, finish=LIGHT)
    m.add("Spare Tire", "Wheel", (xr - 11, yb - 20, -8), (2 * R - 4, 2 * R - 4, 18), color=GREY, rot=(0, 90, 0))
    m.add("Spare Tire Carrier", "Box", (xr - 1.5, yb - 20, -8), (3, 10, 10), color=BLACK)
    g.update(spoiler=None, side_pipes=True, y_side_pipes=ys - 6,
             cb=(xr + 14, g["roof"][2] - 0.3, g["roof"][3] - 10))
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Left Front Fender Flare*": "Left Front Fender",
                             "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Rear Quarter Panel",
                             "Right Rear Fender Flare*": "Right Rear Quarter Panel",
                             "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "*Brush Guard Upright": "Front Bumper", "Brush Guard Top": "Front Bumper",
                             "Spare Tire Carrier": "Spare Tire"})


CARS = [("ford_mustang_2005", ford_mustang), ("toyota_camry_2007", toyota_camry), ("chrysler_pt_cruiser", pt_cruiser),
        ("dodge_ram_2003", dodge_ram), ("hummer_h2", hummer_h2)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
