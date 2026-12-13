"""Batch 7 of the 2002-2010 cars (from the approved candidate list): 2004 Ford Ranger, 2005 Honda Odyssey, 2007 Dodge
Caliber, 2003 Ford Mustang GT ("New Edge"), 2006 Ford Fusion. Run: python3 -I cars_batch7.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402
from cars_batch3 import crosshair  # noqa: E402

GUN = (0.20, 0.20, 0.22)
FORD_BLUE = (0.15, 0.25, 0.70)


def ford_ranger():
    """2004 Ford Ranger regular cab, long bed: the simple small pickup. A squared nose with the tall grille split by a
    wide body-colour bar carrying the blue oval, big square lamps, a short square cab with a flat roof, a long bed
    with tall tail lamps, a chrome step bumper."""
    L, W = 304, 112
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 96, -85, 22, 14
    ys, yb, yr = G + 24, G + 76, G + 104
    xa, cab_back = 64, -26
    m, g, d, shl, parts, prof = pickup(
        "2004 Ford Ranger", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=40,
        cab_back=cab_back, lip=3.0, tumble=5, roof_arc=0.5, crown=5, hood_rise=2.0, bed_floor=G + 50,
        tailgate_bottom=ys + 4, eng_dx=-16, cab_x=-2, seat_dy=18, seat_z=26, exhaust_z=30, mirror=(5, 9, 8), tail=(28, 2),
        y_side_pipes=ys - 6, nose_drop=5, hood_curve=1.6, nose_r=7, nose_flat=0.7, lean=1.4)
    m.engine = "four_modern"
    hw = W / 2
    yt = prof.top(xf)
    front(m, prof, "Grille", -24, 24, yt - 22, yt - 2, proud=1.0, pair=False, color=(0.12, 0.12, 0.13), finish=GRILLE)
    front(m, prof, "Grille Surround", -26, 26, yt - 2.6, yt - 0.4, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -26, 26, yt - 14, yt - 9, proud=2.4, depth=2.6, pair=False, paint=True, n=8)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.0, yt - 11.5, 0), (4.6, 1.2, 13), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 27, hw - 3, yt - 14, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 28, hw - 3, yt - 21, yt - 15, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 9, depth=6, wrap=5, rnd=0.35, out=1.6, color=CHROME)
    front(m, prof, "Front Valance", -(hw - 8), hw - 8, ys - 9, ys - 5, proud=2, depth=7, pair=False, color=BLACK, n=8)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -16, 16, color=BLACK)
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 12, yb - 8, -12, 12, color=GUN, part="Tailgate")
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Grille Bar", "Front Valance"],
                      parts={**parts, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Rear Step": "Rear Bumper"})


def honda_odyssey():
    """2005 Honda Odyssey: the long, sleek minivan. A rounded nose with the chrome wing grille, big swept lamps, a
    steeply raked windshield, the belt stepping down behind the sliding door (the 'lightning bolt' glass), a long
    roof, a near-upright liftgate."""
    L, W = 327, 125
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 16, G + 66, G + 111
    axf, axr, R = 98, -94, 22.75  # 235/65R16 (712 mm; was 21.5, 12.33)
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2005 Honda Odyssey", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=84, xrf=30,
        xrr=xr + 8, xc=xr + 4, doors=[("Front Door", 16, a1), ("Sliding Door", -50, 16), ("Side Panel", a0, -50)],
        rwd=False, kind="van", eng_dx=6, cab_x=6, hood_rise=2.0, hood_crown=7, pillar=BLACK, seat_dy=22, seat_z=30,
        exhaust_z=34, mirror=(7, 9, 8), body_line=(yb - 12, yb - 10), b_pillars=[16, -50],
        belt_rise=3, nose_drop=14, hood_curve=1.25, tail_drop=1, nose_r=16, nose_flat=0.42, tail_r=8, tail_flat=0.7,
        lean=2.4, glass=dict(tumble=8, roof_arc=1.6, ws_bow=0.1, rw_bow=0.03, inset=3, c_thick=8, roof_crown=5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the lightning-bolt glass: the rear quarter window reaching down below the belt behind the sliding door
    side_panel(m, "Quarter Glass Drop", -132, -52, prof, y0=yb - 9, top=lambda x: prof.top(x) - 0.4, depth=1.0, out=0.7,
               color=GLASS, finish=GLASSF, c=1.0)
    front(m, prof, "Grille", -20, 20, yt - 9, yt - 1.5, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Wing", -26, 26, yt - 3, yt - 0.5, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 7.5, yt - 3, proud=1.8, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 21, 57, yt - 9, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=8, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 44, ys + 7, 6, proud=5.6, depth=1)
    zt = prof.side_z(yb - 4)
    m.pair("Slider Track", "Box", -80, -52, yb - 5, yb - 3, zt - 0.8, zt + 0.6, color=BLACK, rot=(-prof.lean, 0, 0))
    zh = prof.side_z(yb - 9)
    m.pair("Sliding Door Handle", "Box", 5, 13, yb - 10.2, yb - 7.8, zh - 0.3, zh + 1.3, color=CHROME, edge=0.6, steps=1,
           smooth=True)
    back(m, prof, "Tail Light", 44, 58, yb - 16, yb + 10, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -26, 26, yb - 7, yb - 4, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, paint=True)
    g.update(spoiler="roof", rollbar=None, bolt_counts={"Liftgate": 2, "Left Side Panel": 0, "Right Side Panel": 0})
    return finish_car(m, g, d, shell=shl + ["Left Slider Track", "Right Slider Track", "Left Side Panel", "Right Side Panel",
                                            "Left Side Panel Line", "Right Side Panel Line", "Left Quarter Glass Drop",
                                            "Right Quarter Glass Drop", "Grille Wing"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Left Sliding Door Handle": "Left Sliding Door", "Right Sliding Door Handle": "Right Sliding Door"})


def dodge_caliber():
    """2007 Dodge Caliber: a tall, chunky five-door hatch (a small crossover look). The crosshair grille with the big
    badge between big square lamps, squared bulges over the arches, a high belt under short glass, a thick C pillar,
    the roof spoiler over the raked hatch, big tail lamps."""
    L, W = 282, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 16, G + 68, G + 98
    axf, axr, R = 88, -81, 21.5
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2007 Dodge Caliber", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=62, xrf=24, xrr=-108,
        xc=-128, doors=[("Front Door", -12, a1), ("Rear Door", a0, -12)], rwd=False, kind="car", eng_dx=4, cab_x=-6,
        hood_rise=2.2, hood_crown=5, pillar=BLACK, seat_dy=20, seat_z=26, body_line=(yb - 8, yb - 6),
        belt_rise=4, nose_drop=8, hood_curve=1.5, tail_drop=2, nose_r=10, nose_flat=0.6, tail_r=7, tail_flat=0.7, lean=2.0,
        glass=dict(tumble=7, roof_arc=1.2, ws_bow=0.08, rw_bow=0.04, inset=3.5, c_thick=12, roof_crown=4.5, quarter=True))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Arch Bulge", ax, R, G + 2 * R + 2, hw - 14 - 3, hw + 1.8, paint=True)
    grp = crosshair(m, prof, 20, yt - 15, yt - 1, proud=1.2, bar=2.4)
    front(m, prof, "Grille Badge", -5, 5, yt - 10, yt - 6, proud=3.8, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 23, hw - 3, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=6, rnd=0.4, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 7, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 30, hw - 2, ytr - 12, ytr + 2, proud=1.0, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -10, 10, ytr - 10, ytr - 6, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=6, rnd=0.4, paint=True)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Left Front Arch Bulge*": "Left Front Fender", "Right Front Arch Bulge*": "Right Front Fender",
                             "Left Rear Arch Bulge*": "Left Rear Quarter Panel",
                             "Right Rear Arch Bulge*": "Right Rear Quarter Panel"})


def ford_mustang_new_edge():
    """2003 Ford Mustang GT coupe ("New Edge"): sharp creases on the SN95 body. A pointed nose with big angular lamps
    and a small grille with the pony, the GT's hood scoop, a sharp crease along the sides into the big triangular scoop
    ahead of the rear wheel, a notchback roof, the GT's deck wing, the vertical three-bar tail lamps."""
    L, W = 298, 119
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 86
    m, g, d, shl, parts, prof = sedan(
        "2003 Ford Mustang GT", L=L, W=W, axf=92, axr=-72, R=21, tw=15, ys=ys, yb=yb, yr=yr, xa=50, xrf=6, xrr=-36,
        xc=-96, bx=-24, four_doors=False, rwd=True, eng_dx=-22, cab_x=-10, crown=4, side_pipes=True, hood_rise=2.0,
        seat_z=27, body_line=(yb - 9, yb - 11),
        belt_rise=3, nose_drop=8, hood_curve=1.5, tail_drop=2, nose_r=10, nose_flat=0.5, tail_r=6, tail_flat=0.7,
        lean=3.0, glass=dict(tumble=8, roof_arc=1.4, ws_bow=0.08, rw_bow=0.08, inset=3, c_thick=11, roof_crown=4.5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the GT's hood scoop (stock, a closed one)
    xs_ = 92
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.2, 0), (24, 4.6, 24), paint=True, part="Hood", edge=1.8, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 12.2, ysc + 2.4, 0), (1, 2.6, 18), color=BLACK, finish=GRILLE, part="Hood")
    # small grille with the pony, big angular lamps sweeping up into the fenders
    front(m, prof, "Grille", -18, 18, yt - 9, yt - 2, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Badge", -4, 4, yt - 7.5, yt - 3.5, proud=1.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 20, 54, yt - 9, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=8, rnd=0.4, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 7, 6, proud=5.6, depth=1)
    # the big triangular side scoop ahead of the rear wheel
    zs = prof.side_z(yb - 16)
    m.outline_pair("Side Scoop", [(-56, yb - 22), (-34, yb - 12), (-54, yb - 10)], zs - 1.2, zs + 1.0, color=BLACK,
                   rot=(-prof.lean, 0, 0))
    # three vertical bars in each tail lamp, the pony badge between them, the GT deck wing
    for i, (z0, z1) in enumerate(((20, 28), (29.5, 37.5), (39, 47))):
        back(m, prof, f"Tail Light {i + 1}", z0, z1, ytr - 14, ytr - 1, proud=0.9, n=2, color=RED, finish=LIGHT,
             part="Tail Lights")
    back(m, prof, "Tail Panel", -18, 18, ytr - 14, ytr - 1, proud=0.5, depth=2, pair=False, color=BLACK)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, rnd=0.4, paint=True)
    back(m, prof, "Rear Valance", -34, 34, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    xw = xr + 12
    yl = max(surface_y(m, ["Trunk Lid"], xw, hw - 16), surface_y(m, ["Trunk Lid"], xw, -(hw - 16))) - 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Deck Wing Post", "Box", (xw, yl + 3.5, sz * (hw - 16)), (7, 7, 3), paint=True, part="Trunk Lid",
              edge=1, steps=1, smooth=True)
    m.add("Deck Wing", "Box", (xw - 1, yl + 7.5, 0), (12, 2.4, 2 * hw - 20), paint=True, part="Trunk Lid", rot=(0, 0, -4),
          edge=1.0, steps=2, smooth=True)
    g.update(spoiler=None, nitrous=(-36, prof.top(-36) - 0.6, 0), firewall=50 - 6)
    return finish_car(m, g, d, shell=shl + ["Tail Panel", "Left Side Scoop", "Right Side Scoop"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Valance": "Rear Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper"})


def ford_fusion():
    """2006 Ford Fusion: the crisp mid-size sedan. The big three-bar chrome grille filling the nose between swept
    lamps, a flat hood, flat sides with a straight body line, a tall arched roof and glass, a short high deck with a
    chrome bar and wide tail lamps."""
    L, W = 309, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 93
    m, g, d, shl, parts, prof = sedan(
        "2006 Ford Fusion", L=L, W=W, axf=90, axr=-85, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=72, xrf=20, xrr=-56,
        xc=-98, bx=-16, rwd=False, eng_dx=2, cab_x=-12, crown=4.5, body_line=(yb - 7, yb - 6),
        belt_rise=3, nose_drop=7, hood_curve=1.7, tail_drop=2.5, nose_r=10, nose_flat=0.58, tail_r=9, tail_flat=0.6,
        lean=3.0, glass=dict(tumble=10, roof_arc=3.4, ws_bow=0.12, rw_bow=0.16, inset=3, c_thick=8, roof_crown=5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the big three-bar chrome grille, the blue oval on the middle bar
    front(m, prof, "Grille", -28, 28, yt - 15, yt - 1, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    h = 14
    grp = grille_bars(m, prof, "Grille Bar", 28, [yt - 15 + h * f for f in (0.2, 0.5, 0.8)], h=2.6, proud=2.4, depth=2)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.0, yt - 8, 0), (4.6, 1.2, 13), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 29, 55, yt - 12, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 18, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 6, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 26, 56, ytr - 12, ytr + 1, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -25, 25, ytr - 7, ytr - 4.5, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    return finish_car(m, g, d, shell=shl + ["Trunk Chrome"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


CARS = [("ford_ranger_2004", ford_ranger), ("honda_odyssey_2005", honda_odyssey), ("dodge_caliber_2007", dodge_caliber),
        ("ford_mustang_2003", ford_mustang_new_edge), ("ford_fusion_2006", ford_fusion)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
