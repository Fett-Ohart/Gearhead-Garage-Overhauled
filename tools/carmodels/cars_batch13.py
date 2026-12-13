"""Batch 13 of the 2002-2010 cars (from the approved candidate list), the rest of the mid-size sedans and the Corolla:
2004 Chevrolet Malibu, 2002 Nissan Altima, 2002 Ford Taurus, 2006 Hyundai Sonata, 2003 Toyota Corolla. Each has its
own silhouette: the Malibu upright and square, the Altima a long wedge with a fast rear window, the Taurus round
(oval lamps, oval grille, domed roof), the Sonata long and level with a big chrome grille, the Corolla short and tall.
Run: python3 -I cars_batch13.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GOLD = (0.80, 0.65, 0.22)
MESH = (0.12, 0.12, 0.13)
FORD_BLUE = (0.15, 0.25, 0.70)


def chevrolet_malibu():
    """2004 Chevrolet Malibu: the square, upright Chevy. A blunt nose with the two-tier grille split by a
    body-colour bar and the gold bowtie, square lamps, a near-flat hood, a tall upright greenhouse with a nearly
    flat roof and an upright back window, a short square deck with tall tail lamps."""
    L, W = 306, 114
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 56, G + 92
    m, g, d, shl, parts, prof = sedan(
        "2004 Chevrolet Malibu", L=L, W=W, axf=91, axr=-82, R=21, tw=14, ys=ys, yb=yb, yr=yr, xa=70, xrf=32, xrr=-50,
        xc=-90, bx=-12, rwd=False, eng_dx=2, cab_x=-10, crown=5, body_line=(yb - 8, yb - 8),
        belt_rise=2, nose_drop=6, hood_curve=1.8, tail_drop=1.0, nose_r=9, nose_flat=0.62, tail_r=7, tail_flat=0.68,
        lean=3.0, glass=dict(tumble=10, roof_arc=2.0, ws_bow=0.08, rw_bow=0.06, inset=3, c_thick=10, roof_crown=5.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -24, 24, yt - 15, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Frame", -26, 26, yt - 2, yt, proud=1.7, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -27, 27, yt - 10, yt - 6, proud=2.4, depth=2.6, pair=False, paint=True, n=8)
    front(m, prof, "Grille Bowtie", -6, 6, yt - 9.7, yt - 6.3, proud=3.4, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 27, hw - 3, yt - 11, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=7, rnd=0.4, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    back(m, prof, "Tail Light", 34, hw - 1, ytr - 14, ytr + 1, proud=0.9, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -24, 24, ytr - 6, ytr - 4, proud=0.9, depth=1.6, pair=False, color=CHROME)
    m.add("Trunk Bowtie", "Box", (prof.end_x(0, False)[0] - 0.9, ytr - 10, 0), (1.2, 3.2, 10), color=GOLD, part="Trunk Lid")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=5, wrap=7, rnd=0.4, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Grille Bar", "Trunk Chrome"],
                      parts={**parts, "Front Lower Grille": "Front Bumper"})


def nissan_altima():
    """2002 Nissan Altima (third generation): the big wedge. A pointed nose with the chrome wing across a small grille,
    long lamps swept far back up the fenders, a long raked windshield, an arched roof falling into a fast rear window
    over a short high deck, big tall tail lamps."""
    L, W = 312, 115
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 59, G + 94
    m, g, d, shl, parts, prof = sedan(
        "2002 Nissan Altima", L=L, W=W, axf=94, axr=-85, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=76, xrf=16, xrr=-44,
        xc=-104, bx=-18, rwd=False, eng_dx=2, cab_x=-14, crown=6, body_line=(yb - 16, yb - 6),
        belt_rise=6, nose_drop=11, hood_curve=1.3, tail_drop=2, nose_r=16, nose_flat=0.38, tail_r=10, tail_flat=0.56,
        lean=3.0, glass=dict(tumble=9, roof_arc=3.0, ws_bow=0.14, rw_bow=0.1, inset=3, c_thick=9, roof_crown=5,
                             roof_fall=3.0))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -15, 15, yt - 9, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Wing", -24, 24, yt - 5, yt - 2.5, proud=2.0, depth=1.8, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 7, yt - 1.5, proud=2.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 16, hw - 5, yt - 9, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 6)[0] - 8
    m.pair_at("Headlight Sweep", "Box", (xh - 5, yt - 2.5, prof.half(xh) - 1.6), (18, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -22, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=9, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 7, 5.5, proud=5.6, depth=1)
    # big tall tail lamps on the corners of the short deck
    back(m, prof, "Tail Light", 30, hw - 1, ytr - 16, ytr + 1.5, proud=1.0, n=3, color=RED, finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(44, front=False)
        m.add(f"{side} Tail Lamp Lens", "Round", (x - 1.4, ytr - 7, sz * 44), (9, 1, 9), color=(0.95, 0.85, 0.85),
              finish=LIGHT, rot=(0, 0, 90), part="Tail Lights")
    back(m, prof, "Trunk Chrome", -18, 18, ytr - 4, ytr - 2, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=9, rnd=0.6, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Wing", "Trunk Chrome"],
                      parts={**parts, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


def ford_taurus():
    """2002 Ford Taurus (fourth generation): the round Ford. A smooth nose with a small oval grille ringed in chrome
    with the blue oval, rounded lamps, a domed roof arching over round-topped glass, a high rounded deck with big
    rounded tail lamps."""
    L, W = 321, 119
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 54, G + 91
    m, g, d, shl, parts, prof = sedan(
        "2002 Ford Taurus", L=L, W=W, axf=96, axr=-81, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=72, xrf=24, xrr=-52,
        xc=-104, bx=-14, rwd=False, eng_dx=0, cab_x=-12, crown=7, body_line=(yb - 14, yb - 14),
        belt_rise=4, nose_drop=9, hood_curve=1.5, tail_drop=3, nose_r=20, nose_flat=0.3, tail_r=16, tail_flat=0.4,
        lean=3.8, glass=dict(tumble=12, roof_arc=5.0, ws_bow=0.18, rw_bow=0.26, inset=3, c_thick=7, roof_crown=7))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the small oval grille in a chrome ring
    x0, _ = prof.end_x(0)
    m.add("Grille", "Round", (x0 + 0.4, yt - 7, 0), (8, 1.6, 30), color=MESH, finish=GRILLE, rot=(0, 0, 90))
    m.add("Grille Ring", "Round", (x0 + 0.1, yt - 7, 0), (10.5, 1.4, 33), color=CHROME, rot=(0, 0, 90), part="Grille")
    m.add("Grille Badge", "Round", (x0 + 1.4, yt - 7, 0), (3.6, 1.0, 10), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 20, hw - 6, yt - 9, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    round_lamp(m, prof, "Headlight Lens", 30, yt - 4.5, 8, proud=1.5, depth=1.0, color=(0.85, 0.88, 0.92))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 18, depth=5, wrap=10, rnd=0.7, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # big rounded tail lamps (round lenses on the corners)
    back(m, prof, "Tail Light", 30, hw - 2, ytr - 12, ytr + 1, proud=0.9, n=3, color=RED, finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(46, front=False)
        m.add(f"{side} Tail Lamp Lens", "Ball", (x - 0.5, ytr - 5.5, sz * 44), (5, 12, 18), color=(0.85, 0.12, 0.10),
              finish=LIGHT, part="Tail Lights")
    back(m, prof, "Trunk Chrome", -18, 18, ytr - 9, ytr - 7, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=10, rnd=0.7, paint=True)
    zm = prof.side_z(ys + 15)
    m.pair("Side Molding", "Box", -60, 70, ys + 13.5, ys + 16.5, zm - 0.3, zm + 0.9, color=(0.20, 0.20, 0.22),
           rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shl + ["Trunk Chrome", "Left Side Molding", "Right Side Molding"],
                      parts={**parts, "Left Headlight Lens": "Headlights", "Right Headlight Lens": "Headlights",
                             "Front Lower Grille": "Front Bumper"})


def hyundai_sonata():
    """2006 Hyundai Sonata (NF): the long, level Hyundai. A big chrome-framed grille of horizontal bars with the badge,
    big lamps swept up at the outer corners, a level belt and a straight shoulder line, a long tall greenhouse with a
    thin C pillar, a long deck with wide tail lamps and a chrome strip."""
    L, W = 307, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 57, G + 94
    m, g, d, shl, parts, prof = sedan(
        "2006 Hyundai Sonata", L=L, W=W, axf=91, axr=-84, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=70, xrf=24, xrr=-58,
        xc=-96, bx=-16, rwd=False, eng_dx=2, cab_x=-12, crown=5, body_line=(yb - 5, yb - 5),
        belt_rise=2, nose_drop=8, hood_curve=1.5, tail_drop=1.5, nose_r=13, nose_flat=0.5, tail_r=10, tail_flat=0.58,
        lean=3.2, glass=dict(tumble=10, roof_arc=2.4, ws_bow=0.12, rw_bow=0.14, inset=3, c_thick=6, roof_crown=6))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -24, 24, yt - 13, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround", -26, 26, yt - 2.2, yt + 0.2, proud=1.9, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -26, 26, yt - 14.5, yt - 12.5, proud=1.9, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 24, 26, yt - 14.5, yt + 0.2, proud=1.9, depth=2, n=1, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 24, [yt - 10, yt - 7, yt - 4], h=1.0, proud=1.8, depth=1.2)
    front(m, prof, "Grille Badge", -4.5, 4.5, yt - 9.5, yt - 4.5, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 27, hw - 3, yt - 11, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=8, rnd=0.5, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 6.5, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 26, hw - 1, ytr - 11, ytr + 1, proud=0.9, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -25, 25, ytr - 5, ytr - 3, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=5, wrap=8, rnd=0.5, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Grille Surround Low", "Left Grille Surround Side",
                                            "Right Grille Surround Side", "Trunk Chrome"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


def toyota_corolla():
    """2003 Toyota Corolla (ninth generation): the short, tall compact. A small nose with a slim grille under a chrome
    bar and the badge, tall lamps, a very tall arched cabin over short overhangs, a short high deck with big square
    tail lamps joined by a chrome strip."""
    L, W = 290, 109
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 56, G + 94
    m, g, d, shl, parts, prof = sedan(
        "2003 Toyota Corolla", L=L, W=W, axf=86, axr=-80, R=19.5, tw=13, ys=ys, yb=yb, yr=yr, xa=64, xrf=20, xrr=-50,
        xc=-90, bx=-14, rwd=False, eng_dx=2, cab_x=-12, crown=5, body_line=(yb - 9, yb - 7), eng_scale=0.72,
        belt_rise=3, nose_drop=9, hood_curve=1.4, tail_drop=1.5, nose_r=12, nose_flat=0.5, tail_r=9, tail_flat=0.62,
        lean=3.2, glass=dict(tumble=10, roof_arc=3.4, ws_bow=0.14, rw_bow=0.2, inset=3, c_thick=8, roof_crown=5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -16, 16, yt - 8, yt - 2, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Top", -18, 18, yt - 2.4, yt - 0.4, proud=1.7, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 7, yt - 2.5, proud=2.2, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 18, hw - 4, yt - 11, yt, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 18, depth=5, wrap=8, rnd=0.5, paint=True)
    front(m, prof, "Front Lower Grille", -22, 22, ys + 3, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    back(m, prof, "Tail Light", 22, hw - 1, ytr - 13, ytr + 1, proud=0.9, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -22, 22, ytr - 9, ytr - 6, proud=1.0, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, rnd=0.5, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Top", "Trunk Chrome"],
                      parts={**parts, "Front Lower Grille": "Front Bumper"})


CARS = [("chevrolet_malibu_2004", chevrolet_malibu), ("nissan_altima_2002", nissan_altima),
        ("ford_taurus_2002", ford_taurus), ("hyundai_sonata_2006", hyundai_sonata), ("toyota_corolla_2003", toyota_corolla)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
