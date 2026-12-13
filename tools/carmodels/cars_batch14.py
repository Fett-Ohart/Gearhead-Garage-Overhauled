"""Batch 14 of the 2002-2010 cars (from the approved candidate list), the rest of the compacts and the retro Ford:
2002 Ford Focus ZX3, 2003 Pontiac Sunfire coupe, 2004 Mazda3 hatchback, 2007 Nissan Sentra, 2002 Ford Thunderbird.
Run: python3 -I cars_batch14.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

MESH = (0.12, 0.12, 0.13)
FORD_BLUE = (0.15, 0.25, 0.70)
PONTIAC_RED = (0.80, 0.12, 0.10)
CLEAR = (0.85, 0.88, 0.92)


def ford_focus():
    """2002 Ford Focus ZX3: the 'New Edge' three-door hatch. Triangular lamps sweeping up into the fenders round a
    small grille with the oval, a tall arched roof, long doors, a triangle of glass in the C pillar, an upright hatch
    with tall tail lamps high up the pillars."""
    L, W = 267, 109
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 92
    axf, axr, R = 82, -86, 20
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2002 Ford Focus ZX3", L=L, W=W, axf=axf, axr=axr, R=R, tw=13, ys=ys, yb=yb, yr=yr, xa=52, xrf=12, xrr=xr + 18,
        xc=xr + 8, doors=[("Door", -30, a1), ("Quarter Skin", a0, -30)], rwd=False, kind="car", eng_dx=0, cab_x=-12,
        hood_rise=2.2, hood_crown=6, pillar=BLACK, seat_dy=17, seat_z=24, exhaust_z=26, mirror=(7, 7, 6),
        b_pillars=[-30], eng_scale=0.66, body_line=(yb - 12, yb - 6), belt_rise=5, nose_drop=12, hood_curve=1.4,
        tail_drop=2, nose_r=14, nose_flat=0.42, tail_r=8, tail_flat=0.7, lean=3.0,
        glass=dict(tumble=7, roof_arc=2.4, ws_bow=0.12, rw_bow=0.03, inset=3, c_thick=9, roof_crown=5, roof_fall=3))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # triangular lamps: low at the grille, rising to a point up the fender
    front(m, prof, "Grille", -13, 13, yt - 7, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 1.6, yt - 4.2, 0), (4, 1.0, 11), color=FORD_BLUE, rot=(0, 0, 90), part="Grille")
    front(m, prof, "Headlight", 14, hw - 6, yt - 8, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 7)[0] - 8
    m.pair_at("Headlight Sweep", "Box", (xh - 5, yt - 1.5, prof.half(xh) - 1.8), (18, 6, 2), color=WHITE, finish=LIGHT,
              rot=(0, -26, 12))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=8, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -22, 22, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 36, ys + 7, 5.5, proud=5.6, depth=1)
    # tall tail lamps high up the D pillars, the hatch handle
    back(m, prof, "Tail Light", hw * 0.7, hw - 1, yb - 12, yb + 8, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -9, 9, ytr - 9, ytr - 6, proud=1.4, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=4.5, wrap=8, rnd=0.6, paint=True)
    g.update(rollbar=None, cb=(xr + 22, g["roof"][2] - 0.3, g["roof"][3] - 10),
             bolt_counts={"Liftgate": 2, "Left Quarter Skin": 0, "Right Quarter Skin": 0})
    return finish_car(m, g, d, shell=shl + ["Left Quarter Skin", "Right Quarter Skin", "Left Quarter Skin Line",
                                            "Right Quarter Skin Line"],
                      parts={**parts, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Handle": "Liftgate"})


def pontiac_sunfire():
    """2003 Pontiac Sunfire coupe (the facelift): the cheap sporty Pontiac. A pointed nose with the twin-port grille
    split by a body-colour beak with the red arrowhead, big lamps swept back, long doors, ribbed side cladding, a
    low coupe roof falling into a long rear window, the stock deck spoiler, tail lamps across the tail."""
    L, W = 296, 111
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 54, G + 86
    m, g, d, shl, parts, prof = sedan(
        "2003 Pontiac Sunfire", L=L, W=W, axf=88, axr=-81, R=20, tw=14, ys=ys, yb=yb, yr=yr, xa=58, xrf=6, xrr=-46,
        xc=-102, bx=-30, four_doors=False, rwd=False, eng_dx=2, cab_x=-14, crown=6, hood_rise=2.2, seat_z=25,
        body_line=None, belt_rise=5, nose_drop=11, hood_curve=1.4, tail_drop=2, nose_r=16, nose_flat=0.36, tail_r=10,
        tail_flat=0.56, lean=3.2,
        glass=dict(tumble=10, roof_arc=2.4, ws_bow=0.12, rw_bow=0.1, inset=3, c_thick=11, roof_crown=5, roof_fall=3))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # twin ports either side of a body-colour beak carrying the arrowhead
    for side, z0, z1 in (("Left", 4, 18), ("Right", -18, -4)):
        front(m, prof, f"{side} Grille Port", z0, z1, ys + 10, ys + 17, proud=5.4, depth=2, pair=False, color=MESH,
              finish=GRILLE, part="Grille")
    front(m, prof, "Grille Badge", -3, 3, ys + 11, ys + 17, proud=6.2, depth=1, pair=False, color=PONTIAC_RED, part="Grille")
    front(m, prof, "Headlight", 10, hw - 4, yt - 8, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 5)[0] - 8
    m.pair_at("Headlight Sweep", "Box", (xh - 5, yt - 2, prof.half(xh) - 1.8), (18, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -24, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=9, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 1, ys + 7, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 38, ys + 4, 5, proud=5.6, depth=1)
    # ribbed cladding along the doors and quarters
    a1, a0 = 88 - 20 - ARCH, -81 + 20 + ARCH
    clad = cladding(m, prof, [("Door", -30, a1), ("Quarter Skin", a0, -30)], ys + 10, color=(0.30, 0.30, 0.32))
    for k in [k for k in clad if "Quarter Skin" in k]:
        del clad[k]
    for i, yy in enumerate((ys + 4, ys + 7)):
        zz = prof.side_z(yy)
        m.pair(f"Cladding Rib {i + 1}", "Box", a0 + 2, a1 - 2, yy - 0.5, yy + 0.5, zz + 0.4, zz + 1.6,
               color=(0.22, 0.22, 0.24), rot=(-prof.lean, 0, 0))
    # tail lamps across the tail, the stock deck spoiler
    back(m, prof, "Tail Light", 18, hw - 1, ytr - 10, ytr + 1, proud=0.9, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Tail Panel", -18, 18, ytr - 10, ytr + 1, proud=0.6, depth=2, pair=False, color=(0.55, 0.10, 0.08),
         finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=9, rnd=0.6, paint=True)
    xw = xr + 10
    y1, zp = surface_y_in(m, ["Trunk Lid"], xw, hw - 14)  # the lid narrows toward the raked tail
    yl = max(y1, surface_y_in(m, ["Trunk Lid"], xw, -zp)[0]) - 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Deck Wing Post", "Box", (xw, yl + 2.5, sz * zp), (6, 5, 3), paint=True, part="Trunk Lid",
              edge=1, steps=1, smooth=True)
    m.add("Deck Wing", "Box", (xw - 1, yl + 5.5, 0), (10, 2.0, 2 * hw - 18), paint=True, part="Trunk Lid", rot=(0, 0, -3),
          edge=0.9, steps=1, smooth=True)
    g.update(spoiler=None)
    ribs = [f"{s} Cladding Rib {i}" for s in ("Left", "Right") for i in (1, 2)]
    return finish_car(m, g, d, shell=shl + ["Tail Panel"],
                      parts={**parts, **clad, **{r: f"{r.split()[0]} Door" for r in ribs},
                             "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


def mazda3():
    """2004 Mazda3 hatchback (five-door): the sporty little Mazda. A five-point grille dipping into the bumper with
    the chrome badge, big lamps swept back, flared arches, a raked windshield, a sloping hatch with the roof spoiler
    and round tail lamps in clear housings."""
    L, W = 283, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 58, G + 94
    axf, axr, R = 86, -83, 20.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    m, g, d, shl, parts, prof = two_box(
        "2004 Mazda3 Hatchback", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=56, xrf=12, xrr=xr + 36,
        xc=xr + 8, doors=[("Front Door", -14, a1), ("Rear Door", a0, -14)], rwd=False, kind="car", eng_dx=2, cab_x=-10,
        hood_rise=2.2, hood_crown=7, pillar=BLACK, seat_dy=18, seat_z=25, exhaust_z=26, mirror=(7, 7, 6),
        eng_scale=0.7, body_line=(yb - 8, yb - 4), belt_rise=5, nose_drop=12, hood_curve=1.4, tail_drop=3, nose_r=15,
        nose_flat=0.4, tail_r=10, tail_flat=0.6, lean=3.0,
        glass=dict(tumble=8, roof_arc=1.8, ws_bow=0.12, rw_bow=0.06, inset=3, c_thick=11, roof_crown=5, roof_fall=3))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    fl = flares(m, prof, R, axf, axr, hw - 14 - 3, hw + 1.4, name="Arch", paint=True)
    # the five-point grille: wide at the top, narrowing down into the bumper
    for i, (z, y0, y1) in enumerate(((16, yt - 6, yt - 1.5), (11, ys + 12, yt - 6), (6, ys + 6, ys + 12))):
        front(m, prof, f"Grille {i + 1}" if i else "Grille", -z, z, y0, y1, proud=0.9 if i == 0 else 5.0 if i == 2 else 3.0,
              depth=2.5, pair=False, color=MESH, finish=GRILLE, part="Grille")
    front(m, prof, "Grille Badge", -4, 4, yt - 6, yt - 2, proud=1.8, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 17, hw - 4, yt - 9, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 5)[0] - 8
    m.pair_at("Headlight Sweep", "Box", (xh - 5, yt - 2, prof.half(xh) - 1.8), (18, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -24, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=9, rnd=0.6, paint=True)
    round_lamp(m, prof, "Fog Light", 38, ys + 8, 6, proud=5.6, depth=1)
    # round tail lamps in clear housings, the roof spoiler, the hatch handle
    back(m, prof, "Tail Light", 30, hw - 1, ytr - 14, ytr + 1, proud=0.9, n=3, color=CLEAR, finish=LIGHT)
    for i, zz in enumerate((38, 48)):
        round_lamp(m, prof, f"Tail Lamp {i + 1}", zz, ytr - 6.5, 8, front=False, proud=1.6, color=RED, part="Tail Lights")
    back(m, prof, "Liftgate Handle", -9, 9, ytr - 9, ytr - 6, proud=1.4, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=9, rnd=0.6, paint=True)
    back(m, prof, "Rear Diffuser", -26, 26, ys - 1, ys + 3, proud=5.0, depth=2.5, pair=False, color=BLACK)
    g.update(rollbar=None, cb=(xr + 30, g["roof"][2] - 0.3, g["roof"][3] - 10))
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, **fl, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Liftgate Handle": "Liftgate", "Rear Diffuser": "Rear Bumper"})


def nissan_sentra():
    """2007 Nissan Sentra: the tall, boxy compact. A blunt nose with the chrome wing grille, big lamps reaching up the
    fenders, a tall arched cabin with a high roof, a high squared deck with tall boomerang tail lamps."""
    L, W = 292, 115
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 60, G + 97
    m, g, d, shl, parts, prof = sedan(
        "2007 Nissan Sentra", L=L, W=W, axf=88, axr=-84, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=64, xrf=22, xrr=-54,
        xc=-94, bx=-14, rwd=False, eng_dx=2, cab_x=-10, crown=5, body_line=(yb - 7, yb - 7), eng_scale=0.74,
        belt_rise=4, nose_drop=8, hood_curve=1.5, tail_drop=1.0, nose_r=12, nose_flat=0.52, tail_r=8, tail_flat=0.66,
        lean=3.0, glass=dict(tumble=10, roof_arc=2.0, ws_bow=0.12, rw_bow=0.12, inset=3, c_thick=9, roof_crown=5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -20, 20, yt - 12, yt - 1.5, proud=0.9, pair=False, color=MESH, finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", 22, [yt - 9, yt - 4.5], h=1.8, proud=2.0, depth=1.6)
    front(m, prof, "Grille Badge", -5, 5, yt - 10, yt - 3.5, proud=2.6, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 23, hw - 3, yt - 12, yt + 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=8, rnd=0.45, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 7, 6, proud=5.6, depth=1)
    # boomerang tail lamps: a wide upper lamp and a drop down the corner
    back(m, prof, "Tail Light", 28, hw - 1, ytr - 7, ytr + 1, proud=0.9, n=3, color=RED, finish=LIGHT)
    back(m, prof, "Tail Lamp Drop", hw - 10, hw - 1, ytr - 17, ytr - 7, proud=0.9, n=1, color=RED, finish=LIGHT,
         part="Tail Lights")
    back(m, prof, "Trunk Chrome", -22, 22, ytr - 5, ytr - 3, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, rnd=0.45, paint=True)
    return finish_car(m, g, d, shell=shl + ["Trunk Chrome"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


def ford_thunderbird():
    """2002 Ford Thunderbird: the retro two-seater. A wide oval egg-crate mouth, round lamps under clear covers, the
    bonnet scoop, a long hood over a short cabin, the white porthole hardtop, the belt rising to a short deck with
    round tail lamps."""
    L, W = 303, 117
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 54, G + 84
    m, g, d, shl, parts, prof = sedan(
        "2002 Ford Thunderbird", L=L, W=W, axf=96, axr=-78, R=21, tw=15, ys=ys, yb=yb, yr=yr, xa=34, xrf=-8, xrr=-54,
        xc=-84, bx=-34, four_doors=False, rwd=True, eng_dx=-18, cab_x=-26, crown=7, hood_rise=2.2, seat_z=25, seat_dy=14,
        body_line=(yb - 8, yb - 8), eng_scale=0.62, belt_rise=3, nose_drop=9, hood_curve=1.6, tail_drop=3, nose_r=20,
        nose_flat=0.32, tail_r=14, tail_flat=0.45, lean=3.0,
        glass=dict(tumble=8, roof_arc=1.6, ws_bow=0.1, rw_bow=0.06, inset=3.5, c_thick=16, roof_crown=6, roof_over=1.8,
                   roof_color=WHITE))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the wide oval mouth with its egg-crate, ringed in chrome
    x0, _ = prof.end_x(0)
    m.add("Grille", "Round", (x0 + 4.2, ys + 13, 0), (11, 2.0, 50), color=MESH, finish=GRILLE, rot=(0, 0, 90))
    m.add("Grille Ring", "Round", (x0 + 3.8, ys + 13, 0), (13, 1.6, 53), color=CHROME, rot=(0, 0, 90), part="Grille")
    for i, zz in enumerate((-12, 0, 12)):
        m.add(f"Grille Post {i + 1}", "Box", (x0 + 5.0, ys + 13, zz), (1.2, 10, 1.0), color=CHROME, part="Grille")
    m.add("Grille Bar", "Box", (x0 + 5.0, ys + 13, 0), (1.2, 1.0, 46), color=CHROME, part="Grille")
    m.add("Grille Badge", "Box", (x0 + 1.0, yt - 3, 0), (1.0, 2.6, 7), color=CHROME, part="Hood")
    # round lamps under clear covers
    round_lamp(m, prof, "Headlight", hw - 17, yt - 6, 11, proud=0.8, depth=1.6)
    front(m, prof, "Headlight Cover", hw - 26, hw - 6, yt - 12, yt + 0.5, proud=1.4, depth=1.0, color=CLEAR,
          finish=LIGHT)
    # the bonnet scoop
    xs_ = 70
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.0, 0), (24, 4.0, 22), paint=True, part="Hood", edge=1.6, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 12.2, ysc + 2.2, 0), (1, 2.4, 17), color=BLACK, finish=GRILLE, part="Hood")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 6, depth=5, wrap=10, rnd=0.7, paint=True)
    # the hardtop's portholes
    zp = prof.side_z(yb + 16) - 6
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Porthole", "Round", (-60, yb + 16, sz * zp), (10, 2.4, 10), color=GLASS, finish=GLASSF,
              rot=(sz * (90 - 8), 0, 0))
        m.add(f"{side} Porthole Ring", "Round", (-60, yb + 16, sz * (zp - 0.4)), (12, 2.2, 12), color=CHROME,
              rot=(sz * (90 - 8), 0, 0))
    # round tail lamps
    back(m, prof, "Tail Panel", -(hw - 12), hw - 12, ytr - 11, ytr - 1, proud=0.5, depth=2, pair=False, color=CHROME, n=10)
    round_lamp(m, prof, "Tail Light", hw - 18, ytr - 6, 11, front=False, proud=1.4, color=RED)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 14, front=False, depth=5, wrap=10, rnd=0.7, paint=True)
    g.update(spoiler="trunk")
    return finish_car(m, g, d, shell=shl + ["Tail Panel", "Left Porthole", "Right Porthole", "Left Porthole Ring",
                                            "Right Porthole Ring"],
                      parts={**parts, "Left Headlight Cover": "Headlights", "Right Headlight Cover": "Headlights"})


CARS = [("ford_focus_2002", ford_focus), ("pontiac_sunfire_2003", pontiac_sunfire), ("mazda3_2004", mazda3),
        ("nissan_sentra_2007", nissan_sentra), ("ford_thunderbird_2002", ford_thunderbird)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
