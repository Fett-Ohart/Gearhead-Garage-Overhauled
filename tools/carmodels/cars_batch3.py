"""Batch 3 of the 2002-2010 cars (from the approved candidate list): 2006 Dodge Charger R/T, 2008 Dodge Challenger
SRT8, 2010 Chevrolet Camaro SS, 2004 Toyota Prius, 2002 Ford Explorer. Run: python3 -I cars_batch3.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GUN = (0.20, 0.20, 0.22)


def crosshair(m, prof, z, y0, y1, proud=1.4, bar=2.2, frame=CHROME):
    """Dodge's crosshair grille on the nose: dark mesh, a surround and a cross (pieces 'Grille ...')."""
    front(m, prof, "Grille", -z, z, y0, y1, proud=proud, pair=False, color=(0.10, 0.10, 0.11), finish=GRILLE)
    front(m, prof, "Grille Surround Top", -z - 2, z + 2, y1 - 2, y1 + 0.5, proud=proud + 1.4, depth=2.2, pair=False, color=frame)
    front(m, prof, "Grille Surround Low", -z - 2, z + 2, y0 - 0.5, y0 + 2, proud=proud + 1.4, depth=2.2, pair=False, color=frame)
    front(m, prof, "Grille Surround Side", z - 0.5, z + 2, y0 - 0.5, y1 + 0.5, proud=proud + 1.4, depth=2.2, n=1, color=frame)
    yc = (y0 + y1) / 2
    front(m, prof, "Grille Cross Bar", -z, z, yc - bar / 2, yc + bar / 2, proud=proud + 1.6, depth=2.0, pair=False, color=frame)
    front(m, prof, "Grille Cross Post", -bar / 2, bar / 2, y0, y1, proud=proud + 1.6, depth=2.0, n=1, pair=False, color=frame)
    return {"Grille Surround Top": "Grille", "Grille Surround Low": "Grille", "Left Grille Surround Side": "Grille",
            "Right Grille Surround Side": "Grille", "Grille Cross Bar": "Grille", "Grille Cross Post": "Grille"}


def dodge_charger():
    """2006 Dodge Charger R/T: the four-door muscle car. Long hood with a raised middle running into the big
    crosshair grille, a high belt under chopped glass, the roof sloping fast to a short deck, the scalloped body
    line kicking down over the rear door, big wheels filling the arches."""
    L, W = 325, 121
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 64, G + 95
    m, g, d, shl, parts, prof = sedan(
        "2006 Dodge Charger R/T", L=L, W=W, axf=101, axr=-94, R=23.25, tw=16, ys=ys, yb=yb, yr=yr, xa=66, xrf=22, xrr=-58,
        xc=-112, bx=-12, rwd=True, eng_dx=-22, cab_x=-6, crown=4, side_pipes=True, body_line=(yb - 7, yb - 14),
        belt_rise=3, nose_drop=6, hood_curve=1.8, tail_drop=3, nose_r=9, nose_flat=0.6, tail_r=8, tail_flat=0.62, lean=2.5,
        glass=dict(tumble=8, roof_arc=2.0, ws_bow=0.1, rw_bow=0.08, inset=3.5, c_thick=10, roof_crown=4))
    m.engine = "v8_modern"
    yt, ytr = prof.top(xf), prof.top(xr)
    hood_top = lambda x: prof.top(x) + 3.4
    shell(m, "Hood Power Bulge", [(x, prof.top(x) - 1, hood_top(x), 24, 18, 1.0) for x in prof.xs(70, xf - 6, 18)],
          paint=True, part="Hood")
    grp = crosshair(m, prof, 25, ys + 17, yt + 1)
    front(m, prof, "Grille Badge", -4, 4, yt - 5, yt - 1, proud=4.0, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 29, 55, yt - 12, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys + 2, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(44, front=True)
        m.add(f"{side} Fog Light", "Round", (x + 5.2, ys + 6, sz * 44), (6, 1, 6), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    back(m, prof, "Tail Light", 24, 57, ytr - 13, ytr + 0.5, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Badge Panel", -23, 23, ytr - 12, ytr - 2, proud=0.6, depth=2, pair=False, color=GUN)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    back(m, prof, "Rear Valance", -36, 36, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    g.update(nitrous=(-40, prof.top(-40) - 0.6, 0), firewall=66 - 6)
    return finish_car(m, g, d, shell=shl + ["Trunk Badge Panel"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Valance": "Rear Bumper"})


def dodge_challenger():
    """2008 Dodge Challenger SRT8: the 1970 car again, very square. A long flat hood with two scoops, a full-width
    recessed grille with the quad round headlamps inside it, a straight belt, long doors, a notchback roof with
    thick C pillars over a short flat deck, the full-width tail lamp band."""
    L, W = 321, 123
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 62, G + 93
    m, g, d, shl, parts, prof = sedan(
        "2008 Dodge Challenger SRT8", L=L, W=W, axf=99, axr=-90, R=23.25, tw=16, ys=ys, yb=yb, yr=yr, xa=58, xrf=14,
        xrr=-50, xc=-96, bx=-24, four_doors=False, rwd=True, eng_dx=-22, cab_x=-8, crown=3, side_pipes=True,
        body_line=(yb - 6, yb - 6), hood_rise=1.8, seat_z=28,
        belt_rise=1, nose_drop=2.5, hood_curve=2.6, tail_drop=1.5, nose_r=5, nose_flat=0.8, tail_r=5, tail_flat=0.8,
        lean=1.6, glass=dict(tumble=7, roof_arc=1.0, ws_bow=0.06, rw_bow=0.1, inset=3, c_thick=13, roof_crown=3))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # two scoops on the hood
    for side, sz in (("Left", 1), ("Right", -1)):
        x = 110
        y = surface_y(m, ["Hood"], x, sz * 22) - 0.3
        m.add(f"{side} Hood Scoop Bump", "Box", (x, y + 1.8, sz * 22), (26, 4, 12), paint=True, part="Hood", edge=1.6,
              steps=2, smooth=True)
        m.add(f"{side} Hood Scoop Mouth", "Box", (x + 13.2, y + 1.9, sz * 22), (1, 2.6, 9), color=BLACK, finish=GRILLE, part="Hood")
    # the full-width recessed grille with quad round lamps inside
    front(m, prof, "Grille", -(hw - 4), hw - 4, yt - 15, yt - 1, proud=0.4, depth=2.5, pair=False, color=(0.08, 0.08, 0.09),
          finish=GRILLE)
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((hw - 12, hw - 25)):
            x, _ = prof.end_x(zz)
            m.add(f"{side} Headlamp {i + 1}", "Round", (x + 0.8, yt - 8, sz * zz), (10, 1.6, 10), color=WHITE, finish=LIGHT,
                  rot=(0, 0, 90), part="Headlights")
    front(m, prof, "Grille Badge", -5, 5, yt - 10, yt - 6, proud=1.6, depth=1, pair=False, color=CHROME, part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=7, rnd=0.4, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 2, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # the full-width tail lamp band
    back(m, prof, "Tail Light", 3, hw - 4, ytr - 11, ytr - 1.5, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Tail Band Middle", -3, 3, ytr - 11, ytr - 1.5, proud=0.9, depth=3, pair=False, color=(0.45, 0.07, 0.06),
         finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=7, rnd=0.4, paint=True)
    back(m, prof, "Rear Valance", -36, 36, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    g.update(nitrous=(-44, prof.top(-44) - 0.6, 0), firewall=58 - 6)
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Valance": "Rear Bumper",
                             "Tail Band Middle": "Tail Lights"})


def chevrolet_camaro():
    """2010 Chevrolet Camaro SS: very high belt and a slit of chopped glass, a long hood with a raised middle and a
    front intake, a shallow wide grille with the lamps set in its ends, a sharp crease over the front arch,
    muscular rear haunches with the gills ahead of them, square twin tail lamps."""
    L, W = 310, 123
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 64, G + 88
    m, g, d, shl, parts, prof = sedan(
        "2010 Chevrolet Camaro SS", L=L, W=W, axf=95, axr=-88, R=23, tw=16, ys=ys, yb=yb, yr=yr, xa=50, xrf=4, xrr=-44,
        xc=-100, bx=-26, four_doors=False, rwd=True, eng_dx=-20, cab_x=-12, crown=4, side_pipes=True,
        body_line=(yb - 4, yb - 10), hood_rise=2.0, seat_z=28, seat_dy=16,
        belt_rise=4, nose_drop=8, hood_curve=1.8, tail_drop=3, nose_r=10, nose_flat=0.6, tail_r=7, tail_flat=0.7,
        lean=3.0, glass=dict(tumble=7, roof_arc=1.5, ws_bow=0.05, rw_bow=0.04, inset=4, c_thick=12, roof_crown=4))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    shell(m, "Hood Bulge", [(x, prof.top(x) - 1, prof.top(x) + 3.6, 20, 14, 1.0) for x in prof.xs(56, xf - 14, 18)],
          paint=True, part="Hood")
    xi = xf - 16
    m.add("Hood Intake", "Box", (xi + 1, prof.top(xi) + 3.2, 0), (2, 2.4, 22), color=BLACK, finish=GRILLE, part="Hood")
    # shallow wide grille with the headlamps in its ends, bowtie in the middle, big lower intake
    front(m, prof, "Grille", -(hw - 8), hw - 8, yt - 9, yt - 1, proud=0.8, depth=2.5, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Headlight", 38, hw - 5, yt - 8, yt - 2, proud=1.3, color=WHITE, finish=LIGHT)
    front(m, prof, "Grille Bowtie", -5, 5, yt - 7, yt - 3, proud=1.8, depth=1, pair=False, color=(0.85, 0.68, 0.20),
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -34, 34, ys + 3, ys + 15, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: two square lamps each side, dark panel between
    for i, (z0, z1) in enumerate(((26, 37), (39, 51))):
        back(m, prof, f"Tail Light {i + 1}", z0, z1, ytr - 12, ytr - 2, proud=0.9, n=2, color=RED, finish=LIGHT,
             part="Tail Lights")
    back(m, prof, "Tail Panel", -24, 24, ytr - 12, ytr - 2, proud=0.5, depth=2, pair=False, color=BLACK)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    back(m, prof, "Rear Diffuser", -38, 38, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    # gills ahead of the rear wheel
    zs = prof.side_z(yb - 14)
    for i in range(3):
        m.pair(f"Gill {i + 1}", "Box", -60 + i * 5, -57 + i * 5, yb - 20, yb - 9, zs - 1.5, zs + 0.7, color=BLACK,
               rot=(-prof.lean, 0, -12))
    g.update(nitrous=(-40, prof.top(-40) - 0.6, 0), firewall=50 - 6)
    gills = {f"{s} Gill {i + 1}": f"{s} Door" for s in ("Left", "Right") for i in range(3)}
    return finish_car(m, g, d, shell=shl + ["Tail Panel"] + [f"{s} Gill {i + 1}" for s in ("Left", "Right") for i in range(3)],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Diffuser": "Rear Bumper"})


def toyota_prius():
    """2004 Toyota Prius: the hybrid wedge. A short low nose, a very raked windshield running up to a roof that
    peaks over the front seats and falls straight down a long rear window to a high cut-off Kamm tail with the
    split glass under the spoiler lip."""
    L, W = 285, 110
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 95
    axf, axr, R = 86, -87, 19.5
    a1 = axf - R - ARCH
    m, g, d, shl, parts, prof = two_box(
        "2004 Toyota Prius", L=L, W=W, axf=axf, axr=axr, R=R, tw=12, ys=ys, yb=yb, yr=yr, xa=86, xrf=8, xrr=-38,
        xc=-136, doors=[("Front Door", -12, a1), ("Rear Door", axr + R + ARCH, -12)], rwd=False, kind="car",
        eng_dx=6, cab_x=-6, hood_rise=1.6, hood_crown=6, pillar=BLACK, seat_dy=19, seat_z=24, body_line=(yb - 14, yb - 5),
        belt_rise=8, nose_drop=14, hood_curve=1.2, tail_drop=1.5, nose_r=18, nose_flat=0.32, tail_r=8, tail_flat=0.6,
        lean=3.0, glass=dict(tumble=9, roof_arc=4.0, ws_bow=0.03, rw_bow=0.02, inset=3, c_thick=6, roof_crown=5,
                             quarter=True))
    m.engine = "hybrid"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -18, 18, yt - 6, yt - 1.5, proud=0.9, pair=False, color=GUN, finish=GRILLE)
    front(m, prof, "Grille Badge", -3.5, 3.5, yt - 5.5, yt - 2, proud=1.5, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 19, 50, yt - 7, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 22, depth=5, wrap=9, paint=True)
    front(m, prof, "Front Lower Grille", -22, 22, ys + 4, ys + 13, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # the Kamm tail: a spoiler lip across under the long rear window, the lower glass panel under it, tail lamps
    x0 = prof.end_x(0, front=False)[0]
    m.span("Tail Spoiler Lip", "Box", x0 - 4, x0 + 6, ytr + 0.5, ytr + 2.5, -(hw - 10), hw - 10, paint=True, edge=0.9, steps=1,
           smooth=True)
    back(m, prof, "Tail Light", 30, 52, ytr - 10, ytr + 1, proud=1.0, color=RED, finish=LIGHT)
    back(m, prof, "Lower Rear Glass", -30, 30, ytr - 15, ytr - 0.5, proud=1.1, depth=1.6, pair=False, color=GLASS, finish=GLASSF)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 20, front=False, depth=4.5, wrap=8, paint=True)
    g.update(rollbar=None, cb=(-38 + 10, surface_y(m, ["Roof"], -28, 0) - 0.3, 0))
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Tail Spoiler Lip": "Liftgate",
                             "Lower Rear Glass": "Liftgate"})


def ford_explorer():
    """2002 Ford Explorer (third generation): tall upright SUV, a wide chrome grille with the oval between swept
    lamps, flat tall sides with grey lower cladding, a big glasshouse with thin pillars and a flat roof with rails,
    the near-vertical liftgate with tall tail lamps."""
    L, W = 308, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 25, G + 80, G + 116
    axf, axr, R = 99, -86, 24
    a1 = axf - R - ARCH
    m, g, d, shl, parts, prof = two_box(
        "2002 Ford Explorer", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=72, xrf=40, xrr=xr + 6,
        xc=xr + 3, doors=[("Front Door", -6, a1), ("Rear Door", axr + R + ARCH, -6)], rwd=True, kind="suv",
        eng_dx=-18, cab_x=0, hood_rise=2.5, hood_crown=6, pillar=BLACK, seat_dy=22, seat_z=28, exhaust_z=34,
        mirror=(6, 11, 9), body_line=yb - 9,
        belt_rise=1.5, nose_drop=6, hood_curve=1.6, tail_drop=0.5, nose_r=10, nose_flat=0.55, tail_r=6, tail_flat=0.78,
        lean=1.5, glass=dict(tumble=5, roof_arc=0.6, ws_bow=0.1, rw_bow=0.02, inset=3, c_thick=6, roof_crown=3.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # grey cladding along the bottom of the sides
    for n, x0, x1 in [("Front Door", -6, a1), ("Rear Door", axr + R + ARCH, -6)]:
        side_panel(m, n + " Cladding", x0 + 0.5, x1 - 0.5, prof, top=lambda x: ys + 10, depth=1.0, out=0.9,
                   color=(0.40, 0.40, 0.42), c=1.5)
    front(m, prof, "Grille", -27, 27, yt - 16, yt - 2, proud=1.2, pair=False, color=(0.14, 0.14, 0.15), finish=GRILLE)
    for i, y in enumerate((yt - 12, yt - 6)):
        front(m, prof, f"Grille Bar {i + 1}", -27, 27, y - 1, y + 1, proud=2.4, depth=1.5, pair=False, color=CHROME)
    front(m, prof, "Grille Surround", -29, 29, yt - 2.5, yt, proud=2.0, depth=2, pair=False, color=CHROME)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 2.6, yt - 9, 0), (5, 1.2, 14), color=(0.15, 0.25, 0.70), rot=(0, 0, 90))
    front(m, prof, "Headlight", 30, 53, yt - 15, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 13, depth=6, wrap=7, rnd=0.4, out=1.5, color=(0.40, 0.40, 0.42))
    front(m, prof, "Front Lower Grille", -26, 26, ys - 1, ys + 7, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    back(m, prof, "Tail Light", 44, 56, yb - 22, yb + 6, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -12, 12, yb - 8, yb - 4, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 4, ys + 12, front=False, depth=6, wrap=7, rnd=0.4, out=1.5,
                 color=(0.40, 0.40, 0.42))
    g.update(side_pipes=True, y_side_pipes=ys - 5)
    clad = {f"{s} {n} Cladding": f"{s} {n}" for s in ("Left", "Right") for n in ("Front Door", "Rear Door")}
    return finish_car(m, g, d, shell=shl + ["Grille Surround"],
                      parts={**parts, **clad, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate",
                             "Grille Badge": "Grille"})


CARS = [("dodge_charger_2006", dodge_charger), ("dodge_challenger_2008", dodge_challenger),
        ("chevrolet_camaro_2010", chevrolet_camaro), ("toyota_prius_2004", toyota_prius), ("ford_explorer_2002", ford_explorer)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
