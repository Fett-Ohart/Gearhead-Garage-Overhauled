"""Batch 12 of the 2002-2010 cars (from the approved candidate list), minivans and the Chevy van: 2004 Toyota
Sienna, 2004 Ford Freestar, 2005 Chevrolet Uplander, 2006 Kia Sedona, 2003 Chevrolet Express 1500 van.
Run: python3 -I cars_batch12.py <out dir>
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


def minivan(name, *, L, W, axf, axr, R, ys, yb, yr, xa, xrf, xb, xs, tw=14, xrr=None, xc=None, slide_handle=CHROME,
            **kw):
    """The shared minivan: two_box() with a front door ahead of the B pillar xb, a sliding door from xs back to xb,
    a fixed side panel behind it, the slider's track along the quarter and a handle on the sliding door.
    Returns (model, g, d, shell, parts, prof) like two_box(); g already says roof spoiler, no roll bar."""
    xr = -L / 2
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    xrr = xr + 7 if xrr is None else xrr
    xc = xr + 3 if xc is None else xc
    m, g, d, shl, parts, prof = two_box(
        name, L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=xrf, xrr=xrr, xc=xc,
        doors=[("Front Door", xb, a1), ("Sliding Door", xs, xb), ("Side Panel", a0, xs)], rwd=False, kind="van",
        b_pillars=[xb, xs], **kw)
    zt = prof.side_z(yb - 4)
    m.pair("Slider Track", "Box", xs - 28, xs, yb - 5, yb - 3, zt - 0.8, zt + 0.6, color=BLACK, rot=(-prof.lean, 0, 0))
    zh = prof.side_z(yb - 9)
    m.pair("Sliding Door Handle", "Box", xb - 11, xb - 3, yb - 10.2, yb - 7.8, zh - 0.3, zh + 1.3, color=slide_handle,
           edge=0.6, steps=1, smooth=True)
    g.update(spoiler="roof", rollbar=None, bolt_counts={"Liftgate": 2, "Left Side Panel": 0, "Right Side Panel": 0})
    shl = shl + ["Left Slider Track", "Right Slider Track", "Left Side Panel", "Right Side Panel"]
    if kw.get("body_line") is not None:
        shl += ["Left Side Panel Line", "Right Side Panel Line"]
    parts = {**parts, "Left Sliding Door Handle": "Left Sliding Door", "Right Sliding Door Handle": "Right Sliding Door"}
    return m, g, d, shl, parts, prof


def toyota_sienna():
    """2004 Toyota Sienna (second generation): the smooth, rounded Toyota van. A low rounded nose with a slim grille
    and its chrome bar, big lamps swept back, a long raked windshield, a gently rising belt with the back quarter
    window curving up at its rear, tall tail lamps up the D pillars, a chrome strip on the liftgate."""
    L, W = 325, 126
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 15, G + 66, G + 112
    axf, axr, R = 100, -94, 22.5
    m, g, d, shl, parts, prof = minivan(
        "2004 Toyota Sienna", L=L, W=W, axf=axf, axr=axr, R=R, ys=ys, yb=yb, yr=yr, xa=84, xrf=30, xb=16, xs=-50,
        xrr=xr + 12, xc=xr + 4, eng_dx=6, cab_x=6, hood_rise=2.0, hood_crown=7, pillar=BLACK, seat_dy=22, seat_z=30,
        exhaust_z=34, mirror=(7, 9, 8), body_line=(yb - 12, yb - 9), belt_rise=4, nose_drop=14, hood_curve=1.3,
        tail_drop=1.5, nose_r=16, nose_flat=0.42, tail_r=10, tail_flat=0.62, lean=2.6,
        glass=dict(tumble=8, roof_arc=1.6, ws_bow=0.1, rw_bow=0.04, inset=3, c_thick=9, roof_crown=5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    zq = prof.side_z(yb + 6) - 2.6
    m.outline_pair("Quarter Kink", [(axr - 14, yb - 0.5), (axr + 26, yb - 0.5), (axr - 14, yb + 7)], zq - 1.2, zq + 0.8,
                   paint=True, rot=(-prof.lean, 0, 0))
    front(m, prof, "Grille", -20, 20, yt - 9, yt - 1, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -22, 22, yt - 5.6, yt - 3.4, proud=1.8, depth=1.6, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 8, yt - 2, proud=2.4, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 21, hw - 6, yt - 10, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 7)[0] - 7
    m.pair_at("Headlight Sweep", "Box", (xh - 4, yt - 3, prof.half(xh) - 1.6), (16, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -26, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=9, rnd=0.55, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 7, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 44, hw - 1, yb - 14, yb + 20, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -26, 26, yb - 6, yb - 3, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, rnd=0.55, paint=True)
    return finish_car(m, g, d, shell=shl + ["Left Quarter Kink", "Right Quarter Kink"],
                      parts={**parts, "Grille Bar": "Grille", "Left Headlight Sweep": "Headlights",
                             "Right Headlight Sweep": "Headlights", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate"})


def ford_freestar():
    """2004 Ford Freestar: the upright Ford van. A taller, squarer nose with the chrome egg-crate grille and the blue
    oval between square lamps, a body-side moulding along the doors, flat upright sides, a near-vertical liftgate with
    tall tail lamps."""
    L, W = 327, 125
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 16, G + 70, G + 113
    axf, axr, R = 100, -96, 22.5
    m, g, d, shl, parts, prof = minivan(
        "2004 Ford Freestar", L=L, W=W, axf=axf, axr=axr, R=R, ys=ys, yb=yb, yr=yr, xa=80, xrf=34, xb=16, xs=-52,
        eng_dx=6, cab_x=6, hood_rise=2.2, hood_crown=6, pillar=BLACK, seat_dy=22, seat_z=30, exhaust_z=34,
        mirror=(7, 10, 8), belt_rise=1.5, nose_drop=9, hood_curve=1.4, tail_drop=0.5, nose_r=10, nose_flat=0.6,
        tail_r=6, tail_flat=0.76, lean=1.8,
        glass=dict(tumble=6, roof_arc=0.8, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=8, roof_crown=4))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the body-side moulding
    zm = prof.side_z(ys + 18)
    m.pair("Side Moulding", "Box", axr + R + ARCH + 1, axf - R - ARCH - 1, ys + 16, ys + 21, zm - 0.4, zm + 1.2,
           color=GUN, rot=(-prof.lean, 0, 0))
    front(m, prof, "Grille", -26, 26, yt - 16, yt - 1.5, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround", -28, 28, yt - 2.2, yt + 0.2, proud=2.0, depth=2.2, pair=False, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 26, [yt - 12, yt - 6.5], h=1.4, proud=2.0, depth=1.4)
    for i, zz in enumerate((-13, 0, 13)):
        nm = f"Grille Post {i + 1}"
        front(m, prof, nm, zz - 0.7, zz + 0.7, yt - 16, yt - 1.5, proud=2.0, depth=1.4, pair=False, n=1, color=CHROME)
        grp[nm] = "Grille"
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.0, yt - 9, 0), (4.6, 1.2, 13), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 29, hw - 3, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 30, hw - 3, yt - 17, yt - 13.5, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 18, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 2, ys + 10, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 6, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 50, hw - 1, yb - 20, yb + 16, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -12, 12, yb - 9, yb - 5, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 17, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Left Side Moulding", "Right Side Moulding"],
                      parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Handle": "Liftgate"})


def chevrolet_uplander():
    """2005 Chevrolet Uplander (extended): the minivan with an SUV nose. A long tall hood with a raised middle, the
    two-tier grille split by a chrome bar with the gold bowtie, the windshield set far back, a tall body with grey
    lower cladding, roof rails, tall tail lamps."""
    L, W = 333, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 18, G + 74, G + 117
    axf, axr, R = 104, -92, 23
    m, g, d, shl, parts, prof = minivan(
        "2005 Chevrolet Uplander", L=L, W=W, axf=axf, axr=axr, R=R, ys=ys, yb=yb, yr=yr, xa=72, xrf=34, xb=12, xs=-54,
        eng_dx=4, cab_x=4, hood_rise=2.0, hood_crown=5, pillar=BLACK, seat_dy=22, seat_z=30, exhaust_z=34,
        mirror=(7, 10, 8), belt_rise=1.5, nose_drop=7, hood_curve=1.6, tail_drop=0.5, nose_r=10, nose_flat=0.6,
        tail_r=6, tail_flat=0.76, lean=1.8,
        glass=dict(tumble=6, roof_arc=0.8, ws_bow=0.1, rw_bow=0.02, inset=3, c_thick=8, roof_crown=4))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    hood_bulge(m, "Hood Bulge", prof, 72, xf, yb, 1.6, 22, 16, fall=1.6)
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    clad = cladding(m, prof, [("Front Door", 12, a1), ("Sliding Door", -54, 12)], ys + 10, color=CLAD)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 1.8, name="Arch Lip", color=CLAD, edge=0)
    front(m, prof, "Grille", -26, 26, yt - 18, yt - 1.5, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -29, 29, yt - 11.5, yt - 7, proud=2.6, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 11.4, yt - 7.1, proud=3.6, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 29, hw - 2, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 17, depth=6, wrap=8, rnd=0.45, out=1.5, color=CLAD)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 1, ys + 9, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 40, ys + 5, 6, proud=6.4, depth=1)
    back(m, prof, "Tail Light", 44, hw - 1, yb - 20, yb + 14, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -22, 22, yb - 8, yb - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    m.add("Liftgate Bowtie", "Box", (prof.end_x(0, False)[0] - 1.0, yb - 12, 0), (1.2, 3.6, 11), color=GOLD, part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 15, front=False, depth=6, wrap=8, rnd=0.45, out=1.5, color=CLAD)
    rails = roof_rails(m, g, color=SILVER)
    return finish_car(m, g, d, shell=shl + rails,
                      parts={**parts, **clad, **fl, "Grille Bar": "Grille", "Front Lower Grille": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Chrome": "Liftgate", "Left Side Panel Arch Lip*": "Left Side Panel"})


def kia_sedona():
    """2006 Kia Sedona (second generation): the rounded Kia van. A curved nose with a chrome-framed grille of
    horizontal bars, big round-cornered lamps, a dipping belt under big glass, a rounded roof, wide tail lamps
    wrapping the corners, a chrome strip on the liftgate."""
    L, W = 328, 127
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 15, G + 67, G + 113
    axf, axr, R = 100, -93, 23
    m, g, d, shl, parts, prof = minivan(
        "2006 Kia Sedona", L=L, W=W, axf=axf, axr=axr, R=R, ys=ys, yb=yb, yr=yr, xa=82, xrf=30, xb=14, xs=-52,
        xrr=xr + 10, xc=xr + 4, eng_dx=6, cab_x=6, hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=22, seat_z=30,
        exhaust_z=34, mirror=(7, 9, 8), body_line=(yb - 8, yb - 8), belt_rise=2.5, nose_drop=13, hood_curve=1.4,
        tail_drop=1.5, nose_r=15, nose_flat=0.45, tail_r=10, tail_flat=0.6, lean=2.4,
        glass=dict(tumble=8, roof_arc=1.8, ws_bow=0.1, rw_bow=0.05, inset=3, c_thick=8, roof_crown=5.5))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -22, 22, yt - 11, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Surround", -24, 24, yt - 2.2, yt + 0.2, proud=1.9, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -24, 24, yt - 12.5, yt - 10.5, proud=1.9, depth=2, pair=False, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 22, [yt - 8.5, yt - 5], h=1.2, proud=1.8, depth=1.2)
    front(m, prof, "Grille Badge", -5, 5, yt - 9, yt - 4, proud=2.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 25, hw - 4, yt - 12, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    round_lamp(m, prof, "Headlight Lens", 33, yt - 5.5, 8, proud=1.5, depth=1.0, color=(0.85, 0.88, 0.92))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=9, rnd=0.55, paint=True)
    front(m, prof, "Front Lower Grille", -28, 28, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 44, ys + 7, 6, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 36, hw - 1, yb - 8, yb + 8, proud=1.0, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Chrome", -28, 28, yb - 3, yb, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, rnd=0.55, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Surround", "Grille Surround Low"],
                      parts={**parts, **grp, "Left Headlight Lens": "Headlights", "Right Headlight Lens": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Chrome": "Liftgate"})


def chevrolet_express():
    """2003 Chevrolet Express 1500 cargo van: the Chevy box on wheels. A short crowned nose with the two-tier grille
    split by a chrome bar and the bowtie, stacked square lamps, a tall slab-sided box with a sliding door on the right,
    twin rear doors, a black rub strip along the sides."""
    L, W = 364, 128
    m, g, d, shl, parts, prof = cargo_van(
        "2003 Chevrolet Express 1500", L=L, W=W, axf=118, axr=-101, R=24.5, tw=15, ys=G + 24, yh=G + 80, yb=G + 86,
        yg=G + 128, yr=G + 134, xa=78, xw=40, xb=30, nose_drop=4, nose_r=10, nose_flat=0.62, hood_curve=1.5, hood_rise=3,
        lean=1.0, slide=(-60, 26), cab_x=16, seat_dy=28, seat_z=30, eng_dx=-14, exhaust_z=40, mirror=(5, 17, 10))
    m.engine = "v8_modern"
    xf, xr = L / 2, -L / 2
    hw = W / 2
    ys = G + 24
    yt = prof.top(xf)
    front(m, prof, "Grille", -30, 30, yt - 26, yt - 2, proud=1.0, pair=False, color=MESH, finish=GRILLE)
    front(m, prof, "Grille Bar", -40, 40, yt - 17, yt - 11, proud=3.0, depth=3, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -8, 8, yt - 16.6, yt - 11.4, proud=3.8, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 34, hw - 3, yt - 12, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Lower Lamp", 36, hw - 3, yt - 24, yt - 15, proud=0.9, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 10, depth=6, wrap=6, rnd=0.35, out=1.8, color=GUN)
    front(m, prof, "Front Valance", -(hw - 8), hw - 8, ys - 9, ys - 5, proud=2, depth=7, pair=False, color=BLACK)
    m.span("Rear Bumper", "Box", xr - 7, xr, ys - 4, ys + 8, -(hw + 1), hw + 1, color=GUN, edge=2.5, steps=2, smooth=True)
    back(m, prof, "Tail Light", 56, hw - 0.5, ys + 10, ys + 50, proud=0.8, n=1, color=RED, finish=LIGHT)
    zs = prof.side_z(ys + 20)
    m.pair("Side Strip", "Box", -160, 112, ys + 18, ys + 23, zs - 0.4, zs + 1.0, color=BLACK, rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shl + ["Front Valance", "Grille Bar", "Left Side Strip", "Right Side Strip"],
                      parts={**parts, "Left Lower Lamp": "Headlights", "Right Lower Lamp": "Headlights"})


CARS = [("toyota_sienna_2004", toyota_sienna), ("ford_freestar_2004", ford_freestar),
        ("chevrolet_uplander_2005", chevrolet_uplander), ("kia_sedona_2006", kia_sedona),
        ("chevrolet_express_2003", chevrolet_express)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
