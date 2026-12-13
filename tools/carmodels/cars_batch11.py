"""Batch 11 of the 2002-2010 cars (from the approved candidate list), crossovers: 2008 Toyota Highlander, 2007 Ford
Edge, 2003 Subaru Forester XT, 2009 Chevrolet Traverse, 2007 Jeep Patriot. Run: python3 -I cars_batch11.py <out dir>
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
SILVER = (0.66, 0.67, 0.70)


def toyota_highlander():
    """2008 Toyota Highlander (second generation): the smooth mid-size Toyota. A rounded nose with a slim grille of
    thin chrome bars, big lamps swept far back, the belt rising to big rounded haunches over the rear wheels, a raked
    rear window, tail lamps wrapping round the corners."""
    L, W = 306, 122
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 74, G + 113
    axf, axr, R = 92, -87, 23.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2008 Toyota Highlander", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=64, xrf=24, xrr=xr + 20,
        xc=xr + 6, doors=[("Front Door", -8, a1), ("Rear Door", a0, -8)], rwd=False, kind="suv", eng_dx=2, cab_x=-4,
        hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=21, seat_z=28, exhaust_z=32, mirror=(7, 10, 9),
        body_line=(yb - 10, yb - 5), belt_rise=5, nose_drop=12, hood_curve=1.4, tail_drop=3, nose_r=16, nose_flat=0.44,
        tail_r=12, tail_flat=0.56, lean=2.8,
        glass=dict(tumble=8, roof_arc=1.6, ws_bow=0.12, rw_bow=0.1, inset=3, c_thick=10, roof_crown=5.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the rounded haunch over the rear wheel (body colour)
    flare(m, "Rear Haunch", axr, R, G + 2 * R + 3, hw - 15 - 3, hw + 1.6, paint=True, edge=1.0)
    front(m, prof, "Grille", -22, 22, yt - 11, yt - 1, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 22, [yt - 8.5, yt - 6, yt - 3.5], h=1.0, proud=1.8, depth=1.2)
    front(m, prof, "Grille Badge", -5, 5, yt - 9, yt - 2.5, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 23, hw - 5, yt - 11, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 6)[0] - 7
    m.pair_at("Headlight Sweep", "Box", (xh - 4, yt - 3, prof.half(xh) - 1.6), (16, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -24, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 21, depth=6, wrap=9, rnd=0.55, out=1.4, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 13, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 6, 6, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 34, hw - 1, ytr - 12, ytr + 2, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -20, 20, ytr - 10, ytr - 7, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 17, front=False, depth=6, wrap=9, rnd=0.55, out=1.4, paint=True)
    rails = roof_rails(m, g, color=SILVER, trim=40)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **grp, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Left Rear Haunch*": "Left Rear Quarter Panel", "Right Rear Haunch*": "Right Rear Quarter Panel"})


def ford_edge():
    """2007 Ford Edge: the big-shouldered Ford crossover. The huge grille of three thick chrome bars filling the nose
    between swept lamps, a high belt under short glass, black lower cladding, a strongly raked rear window and
    liftgate, wide tail lamps wrapping the corners, the oval on the liftgate."""
    L, W = 302, 123
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 76, G + 109
    axf, axr, R = 92, -88, 24
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", -10, a1), ("Rear Door", a0, -10)]
    m, g, d, shl, parts, prof = two_box(
        "2007 Ford Edge", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=62, xrf=22, xrr=xr + 26,
        xc=xr + 8, doors=doors, rwd=False, kind="suv", eng_dx=2, cab_x=-6, hood_rise=2.2, hood_crown=6, pillar=BLACK,
        seat_dy=21, seat_z=27, exhaust_z=32, mirror=(7, 10, 9), body_line=yb - 6, belt_rise=4, nose_drop=9,
        hood_curve=1.5, tail_drop=3, nose_r=12, nose_flat=0.55, tail_r=12, tail_flat=0.55, lean=2.6,
        glass=dict(tumble=8, roof_arc=1.4, ws_bow=0.12, rw_bow=0.08, inset=3.5, c_thick=12, roof_crown=5, roof_fall=3))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the three-bar grille nearly as tall as the nose
    front(m, prof, "Grille", -30, 30, yt - 18, yt - 1, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 30, [yt - 15, yt - 9.5, yt - 4], h=3.6, proud=2.8, depth=2.4)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.3, yt - 9.5, 0), (4.8, 1.2, 13), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 31, hw - 3, yt - 12, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 18, depth=6, wrap=8, rnd=0.45, out=1.5, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys + 2, ys + 11, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 44, ys + 5, 6.5, proud=6.4, depth=1)
    clad = cladding(m, prof, doors, ys + 7, color=BLACK)
    back(m, prof, "Tail Light", 30, hw - 1, ytr - 10, ytr + 2, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -18, 18, ytr - 9, ytr - 6, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    m.add("Liftgate Badge", "Round", (prof.end_x(0, False)[0] - 1.6, ytr - 13, 0), (4, 1.2, 11), color=FORD_BLUE,
          rot=(0, 0, 90), part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 16, front=False, depth=6, wrap=8, rnd=0.45, out=1.5, paint=True)
    back(m, prof, "Rear Skid Strip", -30, 30, ys - 3, ys + 1, proud=6.6, depth=2.5, pair=False, color=BLACK)
    rails = roof_rails(m, g, color=SILVER, trim=40)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **grp, **clad, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Rear Skid Strip": "Rear Bumper"})


def subaru_forester():
    """2003 Subaru Forester XT (second generation): the tall rally wagon. A low nose with the chrome-framed grille and
    the turbo's bonnet scoop, a tall upright glasshouse with thin pillars, two-tone grey lower bumpers and cladding,
    roof rails, an upright tail with lamps wrapping the corners."""
    L, W = 287, 111
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 18, G + 64, G + 102
    axf, axr, R = 84, -78, 21.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    doors = [("Front Door", -10, a1), ("Rear Door", a0, -10)]
    m, g, d, shl, parts, prof = two_box(
        "2003 Subaru Forester XT", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=56, xrf=22, xrr=xr + 9,
        xc=xr + 5, doors=doors, rwd=False, kind="suv", eng_dx=0, cab_x=-6, hood_rise=2.2, hood_crown=6, pillar=BLACK,
        seat_dy=19, seat_z=26, exhaust_z=28, mirror=(7, 9, 8), belt_rise=1.0, nose_drop=8, hood_curve=1.5,
        tail_drop=1, nose_r=12, nose_flat=0.5, tail_r=8, tail_flat=0.72, lean=1.8,
        glass=dict(tumble=5, roof_arc=0.8, ws_bow=0.1, rw_bow=0.03, inset=3, c_thick=7, roof_crown=4))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the turbo's bonnet scoop
    xs_ = 90
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.0, 0), (22, 4.0, 22), paint=True, part="Hood", edge=1.6, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 11.2, ysc + 2.2, 0), (1, 2.4, 17), color=BLACK, finish=GRILLE, part="Hood")
    front(m, prof, "Grille", -18, 18, yt - 9, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Frame", -20, 20, yt - 2.2, yt - 0.2, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -18, 18, yt - 6, yt - 4.5, proud=1.8, depth=1.6, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 7, yt - 3.5, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 20, hw - 3, yt - 10, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    # two-tone: grey lower bumpers and cladding, body colour above
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 17, depth=6, wrap=7, rnd=0.45, out=1.4, paint=True)
    front(m, prof, "Lower Valance", -(hw - 4), hw - 4, ys - 3, ys + 7, proud=6.4, depth=2.5, pair=False, color=CLAD, n=12)
    front(m, prof, "Front Lower Grille", -22, 22, ys + 8, ys + 13, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 38, ys + 10.5, 5.5, proud=6.4, depth=1)
    clad = cladding(m, prof, doors, ys + 10, color=CLAD)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 1.6, name="Arch Lip", color=CLAD, edge=0)
    back(m, prof, "Tail Light", 36, hw - 1, yb - 16, yb + 6, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -16, 16, yb - 8, yb - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 15, front=False, depth=6, wrap=7, rnd=0.45, out=1.4, paint=True)
    back(m, prof, "Rear Valance", -(hw - 4), hw - 4, ys - 3, ys + 7, proud=6.4, depth=2.5, pair=False, color=CLAD, n=12)
    rails = roof_rails(m, g, color=BLACK, posts=True)
    g.update(rollbar=None, side_pipes=True, y_side_pipes=ys - 5)
    return finish_car(m, g, d, shell=shl + ["Grille Frame"] + rails,
                      parts={**parts, **clad, **fl, "Grille Bar": "Grille", "Lower Valance": "Front Bumper",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Rear Valance": "Rear Bumper"})


def chevrolet_traverse():
    """2009 Chevrolet Traverse: the big three-row Chevy crossover. A two-port nose (a slim chrome-barred upper
    grille with the gold bowtie, a big lower grille in the bumper), lamps swept back, a long body with blacked-out
    pillars making the glass wrap round to the back, a roof falling gently to a raked liftgate, wide tail lamps."""
    L, W = 333, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 76, G + 116
    axf, axr, R = 98, -95, 25.25  # 255/65R18 (789 mm; was 24.5, 12.33)
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2009 Chevrolet Traverse", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=68, xrf=28,
        xrr=xr + 20, xc=xr + 6, doors=[("Front Door", -4, a1), ("Rear Door", a0, -4)], rwd=False, kind="suv", eng_dx=2,
        cab_x=0, hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=22, seat_z=28, exhaust_z=32, mirror=(7, 11, 9),
        body_line=(yb - 8, yb - 4), belt_rise=4, nose_drop=11, hood_curve=1.5, tail_drop=2.5, nose_r=14, nose_flat=0.5,
        tail_r=12, tail_flat=0.56, lean=2.6,
        glass=dict(tumble=8, roof_arc=1.2, ws_bow=0.12, rw_bow=0.08, inset=3, c_thick=8, roof_crown=5, roof_fall=3))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    flare(m, "Rear Haunch", axr, R, G + 2 * R + 3, hw - 16 - 3, hw + 1.4, paint=True, edge=1.0)
    front(m, prof, "Grille", -26, 26, yt - 9, yt - 1, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -28, 28, yt - 6, yt - 3.6, proud=2.2, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 7.2, yt - 2.4, proud=3.0, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 27, hw - 4, yt - 11, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 22, depth=6, wrap=9, rnd=0.5, out=1.5, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 4, ys + 16, proud=6.6, depth=2, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Lower Grille Bar", -30, 30, ys + 9.5, ys + 11.5, proud=7.4, depth=1.6, pair=False, color=CHROME)
    round_lamp(m, prof, "Fog Light", 46, ys + 7, 6.5, proud=6.4, depth=1)
    # blacked-out D pillars: the glass seems to wrap round the back
    zq = prof.side_z(yb + 10)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} D Pillar Black", "Box", (xr + 26, yb + 12, sz * (zq - 3.2)), (24, 16, 1.2), color=GLASS,
              finish=GLASSF, rot=(-sz * 6, 0, 0))
    back(m, prof, "Tail Light", 32, hw - 1, ytr - 12, ytr + 2, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -22, 22, ytr - 10, ytr - 7, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    m.add("Liftgate Bowtie", "Box", (prof.end_x(0, False)[0] - 1.0, ytr - 14, 0), (1.2, 3.6, 11), color=GOLD, part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 17, front=False, depth=6, wrap=9, rnd=0.5, out=1.5, paint=True)
    rails = roof_rails(m, g, color=SILVER, trim=40)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + rails + ["Left D Pillar Black", "Right D Pillar Black"],
                      parts={**parts, "Grille Bar": "Grille", "Front Lower Grille": "Front Bumper",
                             "Lower Grille Bar": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate",
                             "Left Rear Haunch*": "Left Rear Quarter Panel", "Right Rear Haunch*": "Right Rear Quarter Panel"})


def jeep_patriot():
    """2007 Jeep Patriot: the little square Jeep (a mini Cherokee). An upright flat nose with the seven-slot grille
    between big round lamps, black trapezoid flares, square sides, a tall boxy glasshouse with roof rails, an upright
    liftgate with square tail lamps."""
    L, W = 282, 113
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 72, G + 107
    axf, axr, R = 88, -81, 22.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2007 Jeep Patriot", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=58, xrf=26, xrr=xr + 8,
        xc=xr + 4, doors=[("Front Door", -12, a1), ("Rear Door", a0, -12)], rwd=False, kind="suv", eng_dx=2, cab_x=-6,
        hood_rise=2.0, hood_crown=4, pillar=BLACK, seat_dy=20, seat_z=26, exhaust_z=30, mirror=(6, 9, 8),
        belt_rise=1.0, nose_drop=4, hood_curve=1.7, tail_drop=0.5, nose_r=6, nose_flat=0.78, tail_r=5, tail_flat=0.82,
        lean=1.2, glass=dict(tumble=4, roof_arc=0.4, ws_bow=0.06, rw_bow=0.02, inset=3, c_thick=8, roof_crown=3))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 3.4, color=BLACK, edge=0)
    grp = slot_grille(m, prof, 18, yt - 17, yt - 3, n=7, color=(0.70, 0.70, 0.72))
    round_lamp(m, prof, "Headlight", 31, yt - 10, 14, proud=1.4, depth=1.6)
    front(m, prof, "Headlight Surround", 23, hw - 2, yt - 18, yt - 2, proud=0.8, depth=2, color=BLACK)
    bumper_shell(m, "Front Bumper", prof, ys - 5, ys + 14, depth=6, wrap=7, rnd=0.35, out=1.6, color=BLACK)
    front(m, prof, "Front Lower Grille", -24, 24, ys - 1, ys + 7, proud=6.6, depth=2, pair=False, color=MESH, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 38, ys + 3, 6, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 40, hw - 1, yb - 18, yb + 4, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -11, 11, yb - 8, yb - 4, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 5, ys + 12, front=False, depth=6, wrap=7, rnd=0.35, out=1.6, color=BLACK)
    rails = roof_rails(m, g, color=BLACK, posts=True)
    g.update(side_pipes=True, y_side_pipes=ys - 6)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **fl, **grp, "Left Headlight Surround": "Headlights",
                             "Right Headlight Surround": "Headlights", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Handle": "Liftgate"})


CARS = [("toyota_highlander_2008", toyota_highlander), ("ford_edge_2007", ford_edge),
        ("subaru_forester_2003", subaru_forester), ("chevrolet_traverse_2009", chevrolet_traverse),
        ("jeep_patriot_2007", jeep_patriot)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
