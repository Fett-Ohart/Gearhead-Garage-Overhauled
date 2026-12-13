"""Batch 10 of the 2002-2010 cars (from the approved candidate list), SUVs and crossovers: 2004 Dodge Durango, 2007
Honda CR-V, 2006 Toyota RAV4, 2005 Chevrolet Equinox, 2009 Honda Pilot. Run: python3 -I cars_batch10.py <out dir>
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


def dodge_durango():
    """2004 Dodge Durango: the big Dodge SUV with the Ram's face. A raised middle on the hood over dropped fenders,
    the chrome crosshair grille, tall lamps, bulges over the wheels, a rounded roof falling to a raked back window
    and a sloping D pillar, tall tail lamps."""
    L, W = 326, 124
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 27, G + 82, G + 119
    axf, axr, R = 106, -88, 25
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2004 Dodge Durango", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=74, xrf=38, xrr=xr + 20,
        xc=xr + 5, doors=[("Front Door", 0, a1), ("Rear Door", a0, 0)], rwd=True, kind="suv", eng_dx=-20, cab_x=2,
        hood_rise=1.4, hood_crown=5, pillar=BLACK, seat_dy=22, seat_z=29, exhaust_z=36, mirror=(6, 12, 10),
        belt_rise=3, nose_drop=9, hood_curve=1.3, tail_drop=2, nose_r=9, nose_flat=0.66, tail_r=10, tail_flat=0.64,
        lean=2.0, glass=dict(tumble=7, roof_arc=1.4, ws_bow=0.1, rw_bow=0.08, inset=3, c_thick=12, roof_crown=5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    top = hood_bulge(m, "Hood Bulge", prof, 74, xf, yb, 2.4, 34, 27, fall=2.4)
    yg = top(xf - 3)
    grp = crosshair(m, prof, 30, ys + 16, yg - 2, proud=1.2, bar=2.6)
    front(m, prof, "Grille Badge", -5, 5, (ys + 16 + yg - 2) / 2 - 3.5, (ys + 16 + yg - 2) / 2 + 3.5, proud=4.2,
          depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 35, hw - 3, yt - 16, yt - 1.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 36, hw - 3, yt - 22, yt - 16.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 14, depth=7, wrap=8, rnd=0.4, out=1.8, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys - 2, ys + 7, proud=7.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 46, ys + 3, 7, proud=7.4, depth=1)
    fl = flares(m, prof, R, axf, axr, hw - 16 - 3, hw + 2.4, name="Arch Bulge", paint=True)
    back(m, prof, "Tail Light", 36, hw - 1, yb - 24, yb + 6, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -22, 22, yb - 9, yb - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 6, ys + 13, front=False, depth=7, wrap=7, rnd=0.4, out=1.8, paint=True)
    back(m, prof, "Rear Step Pad", -24, 24, ys + 9.5, ys + 13.5, proud=7.2, depth=4, pair=False, color=BLACK, n=6)
    rails = roof_rails(m, g, color=GUN)
    g.update(side_pipes=True, y_side_pipes=ys - 7)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **grp, **fl, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Rear Step Pad": "Rear Bumper"})


def honda_crv():
    """2007 Honda CR-V (third generation): the rounded little Honda. A big two-tier nose: a chrome bar with the H over
    a deep lower grille in the bumper, lamps swept back, a rising belt, the back side glass curving up under a thick
    D pillar, tall tail lamps up the pillars, the liftgate rounded over at the top."""
    L, W = 289, 116
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 20, G + 70, G + 106
    axf, axr, R = 86, -82, 23
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2007 Honda CR-V", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=58, xrf=20, xrr=xr + 22,
        xc=xr + 6, doors=[("Front Door", -12, a1), ("Rear Door", a0, -12)], rwd=False, kind="suv", eng_dx=2, cab_x=-6,
        hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=20, seat_z=26, exhaust_z=30, mirror=(7, 9, 8),
        belt_rise=6, nose_drop=12, hood_curve=1.4, tail_drop=3, nose_r=16, nose_flat=0.42, tail_r=12, tail_flat=0.55,
        lean=2.8, glass=dict(tumble=8, roof_arc=2.4, ws_bow=0.12, rw_bow=0.1, inset=3, c_thick=14, roof_crown=5.5,
                             roof_fall=2.0))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the upper grille: a dark slot under a wide chrome bar with the H
    front(m, prof, "Grille", -24, 24, yt - 10, yt - 1, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Bar", -26, 26, yt - 6.5, yt - 3, proud=2.0, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 7.5, yt - 2, proud=2.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 25, hw - 6, yt - 11, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 7)[0] - 7
    m.pair_at("Headlight Sweep", "Box", (xh - 3, yt - 3, prof.half(xh) - 1.5), (14, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -26, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 21, depth=6, wrap=9, rnd=0.55, out=1.4, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 4, ys + 15, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Lower Grille Bar", -26, 26, ys + 9, ys + 11, proud=7.4, depth=1.6, pair=False, color=CHROME)
    round_lamp(m, prof, "Fog Light", 40, ys + 6, 6, proud=6.4, depth=1)
    front(m, prof, "Skid Strip", -30, 30, ys - 3, ys, proud=6.6, depth=2.5, pair=False, color=CLAD)
    # tall lamps up the D pillars, the liftgate chrome
    back(m, prof, "Tail Light", hw * 0.55 + 1, hw - 1, yb - 14, yb + 22, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -18, 18, yb - 4, yb - 1, proud=1.2, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 17, front=False, depth=6, wrap=9, rnd=0.55, out=1.4, paint=True)
    back(m, prof, "Rear Skid Strip", -30, 30, ys - 3, ys, proud=6.6, depth=2.5, pair=False, color=CLAD)
    clad = cladding(m, prof, [("Front Door", -12, a1), ("Rear Door", a0, -12)], ys + 4, color=CLAD)
    rails = roof_rails(m, g, color=GUN, trim=40)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **clad, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Lower Grille Bar": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper", "Skid Strip": "Front Bumper",
                             "Liftgate Chrome": "Liftgate", "Rear Skid Strip": "Rear Bumper"})


def toyota_rav4():
    """2006 Toyota RAV4 (third generation): the long, flat-sided little Toyota. A slim grille with two bars between
    big swept lamps, gently flared arches with grey lips, grey lower cladding, a long flat glasshouse, the spare in a
    cover on the side-hinged back door, small upright tail lamps."""
    L, W = 294, 116
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 21, G + 70, G + 108
    axf, axr, R = 86, -84, 23.0  # 225/65R17 (725 mm; was 22.5, 12.33)
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", -10, a1), ("Rear Door", a0, -10)]
    m, g, d, shl, parts, prof = two_box(
        "2006 Toyota RAV4", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=60, xrf=22, xrr=xr + 10,
        xc=xr + 6, doors=doors, rwd=False, kind="suv", eng_dx=2, cab_x=-6, hood_rise=2.2, hood_crown=6, pillar=BLACK,
        seat_dy=20, seat_z=26, exhaust_z=30, mirror=(7, 9, 8), liftgate=False, belt_rise=3, nose_drop=11,
        hood_curve=1.4, tail_drop=1, nose_r=14, nose_flat=0.46, tail_r=8, tail_flat=0.7, lean=2.2,
        glass=dict(tumble=6, roof_arc=1.0, ws_bow=0.12, rw_bow=0.03, inset=3, c_thick=9, roof_crown=4.5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -20, 20, yt - 9, yt - 1, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 20, [yt - 6.5, yt - 3.5], h=1.4, proud=1.8, depth=1.4)
    front(m, prof, "Grille Badge", -4, 4, yt - 8, yt - 2, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 21, hw - 5, yt - 10, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 19, depth=6, wrap=8, rnd=0.5, out=1.4, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 3, ys + 12, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 5, 6, proud=6.4, depth=1)
    front(m, prof, "Skid Strip", -32, 32, ys - 3, ys + 1, proud=6.6, depth=2.5, pair=False, color=CLAD)
    clad = cladding(m, prof, doors, ys + 9, color=CLAD)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 1.8, name="Arch Lip", color=CLAD, edge=0)
    sp = spare_back_door(m, prof, R, frac=0.72, cover=(0.62, 0.62, 0.64), tail=(22, 6))
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 13, front=False, depth=6, wrap=8, rnd=0.5, out=1.4, color=CLAD)
    rails = roof_rails(m, g, color=GUN)
    g.update(bolt_counts={"Back Door": 2, "Left Rear Door": 1, "Right Rear Door": 1}, rollbar=None,
             doors=["Left Front Door", "Right Front Door"], cb=(xr + 24, g["roof"][2] - 0.3, g["roof"][3] - 10))
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **grp, **clad, **fl, **sp, "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Skid Strip": "Front Bumper"})


def chevrolet_equinox():
    """2005 Chevrolet Equinox: the long-wheelbase small Chevy. A rounded nose with a chrome bar across the grille
    carrying the gold bowtie, tall lamps swept back, the wheels pushed to the corners, a long cabin with black pillars,
    a gently raked liftgate, tall tail lamps, the bumpers in body colour."""
    L, W = 307, 116
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 72, G + 109
    axf, axr, R = 96, -87, 23
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2005 Chevrolet Equinox", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=66, xrf=28, xrr=xr + 16,
        xc=xr + 6, doors=[("Front Door", -6, a1), ("Rear Door", a0, -6)], rwd=False, kind="suv", eng_dx=2, cab_x=-4,
        hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=21, seat_z=27, exhaust_z=30, mirror=(7, 10, 8),
        body_line=(yb - 6, yb - 8), belt_rise=3, nose_drop=10, hood_curve=1.5, tail_drop=2, nose_r=14, nose_flat=0.5,
        tail_r=10, tail_flat=0.62, lean=2.4,
        glass=dict(tumble=7, roof_arc=1.2, ws_bow=0.12, rw_bow=0.06, inset=3, c_thick=9, roof_crown=5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -24, 24, yt - 15, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -27, 27, yt - 10, yt - 6, proud=2.4, depth=2.4, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 10.4, yt - 5.6, proud=3.4, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 26, hw - 4, yt - 14, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", hw - 4, hw - 1, yt - 14, yt - 4, proud=0.8, depth=2, n=1, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 19, depth=6, wrap=8, rnd=0.5, out=1.4, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 2, ys + 10, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 5, 6, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 36, hw - 1, ytr - 18, ytr + 2, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -20, 20, ytr - 8, ytr - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    m.add("Liftgate Bowtie", "Box", (prof.end_x(0, False)[0] - 1.0, ytr - 13, 0), (1.2, 3.6, 11), color=GOLD, part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 16, front=False, depth=6, wrap=8, rnd=0.5, out=1.4, paint=True)
    rails = roof_rails(m, g, color=GUN, trim=36)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, "Grille Bar": "Grille", "Left Turn Signal": "Headlights",
                             "Right Turn Signal": "Headlights", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate"})


def honda_pilot():
    """2009 Honda Pilot (second generation): the brick. A tall flat nose with the big chrome three-bar grille, upright
    lamps, squared fenders over the wheels, a flat roof with rails, the third side window kinking up at its back, an
    upright liftgate with square tail lamps, black lower trim."""
    L, W = 310, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 24, G + 80, G + 118
    axf, axr, R = 96, -82, 24
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", -2, a1), ("Rear Door", a0, -2)]
    m, g, d, shl, parts, prof = two_box(
        "2009 Honda Pilot", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=70, xrf=34, xrr=xr + 7,
        xc=xr + 3, doors=doors, rwd=False, kind="suv", eng_dx=2, cab_x=2, hood_rise=1.8, hood_crown=4, pillar=BLACK,
        seat_dy=22, seat_z=28, exhaust_z=34, mirror=(7, 11, 9), body_line=yb - 7, belt_rise=1.0, nose_drop=5,
        hood_curve=1.6, tail_drop=0.3, nose_r=8, nose_flat=0.7, tail_r=6, tail_flat=0.8, lean=1.4,
        glass=dict(tumble=5, roof_arc=0.4, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=9, roof_crown=3))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the third side window kinking up at its back
    zq = prof.side_z(yb + 6) - 2.6
    m.outline_pair("Quarter Kink", [(axr - 10, yb - 0.5), (axr + 22, yb - 0.5), (axr - 10, yb + 9)], zq - 1.2, zq + 0.8,
                   paint=True, rot=(-prof.lean, 0, 0))
    front(m, prof, "Grille", -32, 32, yt - 20, yt - 1.5, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 32, [yt - 16, yt - 10.5, yt - 5], h=3.6, proud=2.8, depth=2.2)
    front(m, prof, "Grille Badge", -5, 5, yt - 13, yt - 8, proud=3.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 34, hw - 2, yt - 16, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 5, ys + 18, depth=6, wrap=8, rnd=0.35, out=1.6, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys - 1, ys + 8, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 46, ys + 3, 6.5, proud=6.4, depth=1)
    fl = flares(m, prof, R, axf, axr, hw - 16 - 3, hw + 1.2, name="Arch", paint=True)
    clad = cladding(m, prof, doors, ys + 6, color=BLACK)
    back(m, prof, "Tail Light", 46, hw - 1, yb - 18, yb + 10, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -26, 26, yb - 7, yb - 3, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 5, ys + 15, front=False, depth=6, wrap=8, rnd=0.35, out=1.6, paint=True)
    back(m, prof, "Rear Step Pad", -26, 26, ys + 11, ys + 15, proud=6.2, depth=4, pair=False, color=BLACK, n=6)
    rails = roof_rails(m, g, color=BLACK)
    g.update(side_pipes=True, y_side_pipes=ys - 6)
    return finish_car(m, g, d, shell=shl + ["Left Quarter Kink", "Right Quarter Kink"] + rails,
                      parts={**parts, **grp, **fl, **clad, "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate", "Rear Step Pad": "Rear Bumper"})


CARS = [("dodge_durango_2004", dodge_durango), ("honda_crv_2007", honda_crv), ("toyota_rav4_2006", toyota_rav4),
        ("chevrolet_equinox_2005", chevrolet_equinox), ("honda_pilot_2009", honda_pilot)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
