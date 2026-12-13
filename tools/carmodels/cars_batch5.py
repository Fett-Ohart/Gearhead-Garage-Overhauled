"""Batch 5 of the 2002-2010 cars (from the approved candidate list): 2005 Ford F-250 Super Duty Crew Cab, 2007
Chevrolet Tahoe, 2003 Honda Accord, 2004 Pontiac GTO, 2004 Chevrolet SSR. Run: python3 -I cars_batch5.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GOLD = (0.80, 0.65, 0.22)
GUN = (0.20, 0.20, 0.22)
FORD_BLUE = (0.15, 0.25, 0.70)


def ford_super_duty():
    """2005 Ford F-250 Super Duty Crew Cab 4x4: the big work truck. A tall flat hood whose middle stands above the
    dropped front fenders, a huge upright chrome grille with three thick bars and the blue oval, tall headlamps
    beside it, a massive chrome bumper, a tall four-door cab with tow mirrors, a long bed, big tyres."""
    L, W = 404, 130
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 141, -113, 26.5, 17
    ys, yb, yr = G + 32, G + 94, G + 129
    xa, cab_back = 104, -62
    m, g, d, shl, parts, prof = pickup(
        "2005 Ford F-250 Super Duty", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=74,
        cab_back=cab_back, b_pillar=24, rear_door=24, lip=3.6, tumble=5, roof_arc=0.5, crown=4, hood_rise=1.0,
        bed_floor=G + 64, tailgate_bottom=ys + 4, eng_dx=-22, cab_x=4, seat_dy=22, seat_z=30, exhaust_z=38,
        mirror=(6, 20, 13), tail=(38, 2), y_side_pipes=ys - 10,
        nose_drop=10, hood_curve=1.2, nose_r=6, nose_flat=0.78, lean=1.0)
    m.engine = "diesel_modern"
    hw = W / 2
    s = tw + 4
    # the raised middle of the hood, standing over the dropped fenders, running flat to the grille
    hood_top = lambda x: yb + 2.0 - 1.5 * max(0.0, (x - xa) / (xf - xa)) ** 2
    shell(m, "Hood Center", [(x, prof.top(x) - 4, hood_top(x), 40, 34, 1.0) for x in prof.xs(xa + 2, xf - 3, 18)],
          paint=True, part="Hood")
    yg = hood_top(xf - 3)
    # the big upright grille: chrome surround, three thick chrome bars, the blue oval on the middle one
    front(m, prof, "Grille", -36, 36, ys + 12, yg - 2, proud=1.2, pair=False, color=(0.12, 0.12, 0.13), finish=GRILLE)
    front(m, prof, "Grille Surround Top", -39, 39, yg - 3.5, yg, proud=3.2, depth=2.8, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -39, 39, ys + 10, ys + 13.5, proud=3.2, depth=2.8, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 35.5, 39, ys + 10, yg, proud=3.2, depth=2.8, n=1, color=CHROME)
    h = yg - 2 - (ys + 13)
    grp = grille_bars(m, prof, "Grille Bar", 36, [ys + 13 + h * f for f in (0.25, 0.5, 0.75)], h=4.0, proud=3.0,
                      depth=2.4)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 3.9, ys + 13 + h * 0.5, 0), (6, 1.4, 17), color=FORD_BLUE, rot=(0, 0, 90),
          part="Grille")
    # tall headlamps beside the grille, amber corner lamps under them
    yt = prof.top(xf)
    front(m, prof, "Headlight", 41, 60, ys + 24, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 42, 60, ys + 15, ys + 23, proud=0.8, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 9, ys + 10, depth=8, wrap=6, rnd=0.3, out=2.2, color=CHROME)
    front(m, prof, "Front Valance", -(hw - 10), hw - 10, ys - 13, ys - 8, proud=2, depth=8, pair=False, color=BLACK)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -18, 18, color=BLACK)
    m.span("Tailgate Badge", "Box", xr - 1, xr, yb - 14, yb - 10, -8, 8, color=FORD_BLUE, part="Tailgate")
    zr = prof.side_z(ys - 4)
    m.pair("Running Board", "Box", cab_back + 4, axf - R - 8, ys - 9, ys - 5, zr - 6, zr + 5, color=BLACK, edge=1.5, steps=1,
           smooth=True)
    g.update(bolted_panels=["Left Front Fender", "Right Front Fender", "Left Bed Side", "Right Bed Side"],
             bolt_counts={"Left Bed Side": 0, "Right Bed Side": 0})
    return finish_car(m, g, d, shell=shl + ["Left B Pillar", "Right B Pillar", "Front Valance", "Grille Surround Top",
                                            "Grille Surround Low", "Left Grille Surround Side", "Right Grille Surround Side",
                                            "Left Running Board", "Right Running Board"],
                      parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                             "Rear Step": "Rear Bumper"})


def chevrolet_tahoe():
    """2007 Chevrolet Tahoe (GMT900): a tall square SUV. A blunt nose with the two-tier grille split by a wide
    body-colour bar carrying the gold bowtie, big square headlamps level with it, flat slab sides with a straight
    belt, a big glasshouse with a thick D pillar, tall tail lamps up the corners of the upright liftgate."""
    L, W = 328, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 26, G + 82, G + 122
    axf, axr, R = 104, -85, 25.7  # 265/70R17 (803 mm; was 24.5, 12.33)
    a1 = axf - R - ARCH
    a0 = axr + R + ARCH
    doors = [("Front Door", 6, a1), ("Rear Door", a0, 6)]
    m, g, d, shl, parts, prof = two_box(
        "2007 Chevrolet Tahoe", L=L, W=W, axf=axf, axr=axr, R=R, tw=16, ys=ys, yb=yb, yr=yr, xa=72, xrf=38, xrr=xr + 6,
        xc=xr + 3, doors=doors, rwd=True, kind="suv", eng_dx=-18, cab_x=4, hood_rise=2.0, hood_crown=5, pillar=BLACK,
        seat_dy=22, seat_z=30, exhaust_z=36, mirror=(6, 12, 10), body_line=yb - 8,
        belt_rise=1, nose_drop=4, hood_curve=1.5, tail_drop=0.5, nose_r=8, nose_flat=0.66, tail_r=6, tail_flat=0.8,
        lean=1.4, glass=dict(tumble=5, roof_arc=0.5, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=11, roof_crown=3.5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the two-tier grille: dark mesh above and below a wide body-colour bar with the bowtie
    front(m, prof, "Grille", -34, 34, yt - 25, yt - 2, proud=1.0, pair=False, color=(0.12, 0.12, 0.13), finish=GRILLE)
    front(m, prof, "Grille Frame", -36, 36, yt - 2.6, yt - 0.4, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Bar", -hw + 4, hw - 4, yt - 15, yt - 9, proud=2.4, depth=3, pair=False, paint=True, n=12)
    front(m, prof, "Grille Bowtie", -8, 8, yt - 14.6, yt - 9.4, proud=3.6, depth=1.2, pair=False, color=GOLD, part="Grille")
    front(m, prof, "Headlight", 37, hw - 3, yt - 20, yt - 3, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 18, depth=6, wrap=8, rnd=0.35, out=1.5, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys - 2, ys + 8, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 44, ys + 3, 6, proud=6.4, depth=1)
    # tail lamps up the D pillars, a chrome bar on the liftgate, the bumper with a step pad
    back(m, prof, "Tail Light", 50, 61, yb - 22, yb + 6, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Bar", -24, 24, yb - 9, yb - 5, proud=1.4, depth=1.2, pair=False, color=CHROME, n=6)
    bumper_shell(m, "Rear Bumper", prof, ys - 6, ys + 14, front=False, depth=6, wrap=7, rnd=0.35, out=1.5, paint=True)
    back(m, prof, "Rear Step Pad", -26, 26, ys + 10.5, ys + 14.5, proud=6.2, depth=4, pair=False, color=BLACK, n=6)
    zr = prof.side_z(ys - 3)
    m.pair("Running Board", "Box", a0 + 2, a1 - 2, ys - 7, ys - 3, zr - 5, zr + 4, color=BLACK, edge=1.5, steps=1,
           smooth=True)
    g.update(side_pipes=True, y_side_pipes=ys - 10)
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Grille Bar", "Left Running Board", "Right Running Board"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Liftgate Bar": "Liftgate", "Rear Step Pad": "Rear Bumper"})


def honda_accord():
    """2003 Honda Accord sedan (seventh generation): a clean wedge. Big swept headlamps reaching back along the
    fenders, a small chrome-topped grille with the H, a rising crease along the lower doors, a tall arched roof, the
    deck short and high with tail lamps wrapping round its corners."""
    L, W = 308, 116
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 57, G + 92
    m, g, d, shl, parts, prof = sedan(
        "2003 Honda Accord", L=L, W=W, axf=90, axr=-85, R=20.5, tw=14, ys=ys, yb=yb, yr=yr, xa=74, xrf=20, xrr=-56,
        xc=-100, bx=-16, rwd=False, eng_dx=2, cab_x=-12, crown=6, body_line=(yb - 20, yb - 9),
        belt_rise=5, nose_drop=10, hood_curve=1.4, tail_drop=2.5, nose_r=15, nose_flat=0.4, tail_r=11, tail_flat=0.52,
        lean=3.3, glass=dict(tumble=10.5, roof_arc=3.6, ws_bow=0.14, rw_bow=0.2, inset=3, c_thick=8, roof_crown=5.5))
    m.engine = "four_modern"
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -16, 16, yt - 8, yt - 1, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Top", -18, 18, yt - 2, yt, proud=1.7, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -3.5, 3.5, yt - 7, yt - 2.5, proud=1.8, depth=1, pair=False, color=CHROME, part="Grille")
    # long swept lamps: wide at the corner, reaching back up the fender
    front(m, prof, "Headlight", 17, 54, yt - 9, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(54)[0] - 6
    zh = prof.half(xh) - 1.5
    m.pair_at("Headlight Sweep", "Box", (xh - 4, yt - 3, zh), (14, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -24, 0))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=9, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 42, ys + 7, 5.5, proud=5.6, depth=1)
    # tail lamps wrapping the deck corners, the chrome bar across the lid
    back(m, prof, "Tail Light", 30, 57, ytr - 12, ytr + 1.5, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Chrome", -28, 28, ytr - 6.5, ytr - 4, proud=0.9, depth=1.6, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=9, paint=True)
    return finish_car(m, g, d, shell=shl + ["Grille Top", "Trunk Chrome"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Left Headlight Sweep": "Headlights",
                             "Right Headlight Sweep": "Headlights"})


def pontiac_gto():
    """2004 Pontiac GTO: a V8 muscle coupe under a plain, rounded body. A soft rounded nose with the split grille
    (two small honeycomb nostrils), long swept lamps, the twin hood scoops, a smooth flank with no body line, a long
    door, a short deck with a small lip spoiler, wide tail lamps and twin pipes each side."""
    L, W = 309, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 60, G + 89
    m, g, d, shl, parts, prof = sedan(
        "2004 Pontiac GTO", L=L, W=W, axf=93, axr=-85, R=21.5, tw=15, ys=ys, yb=yb, yr=yr, xa=58, xrf=12, xrr=-40,
        xc=-96, bx=-24, four_doors=False, rwd=True, eng_dx=-20, cab_x=-10, crown=6, side_pipes=True, hood_rise=2.4,
        seat_z=27, belt_rise=3, nose_drop=9, hood_curve=1.5, tail_drop=3, nose_r=17, nose_flat=0.38, tail_r=13,
        tail_flat=0.5, lean=3.0, glass=dict(tumble=9, roof_arc=2.4, ws_bow=0.12, rw_bow=0.12, inset=3, c_thick=11,
                                            roof_crown=5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # twin hood scoops (stock on the 2005-06 car)
    for side, sz in (("Left", 1), ("Right", -1)):
        x = 96
        y = surface_y(m, ["Hood"], x, sz * 20) - 0.3
        m.add(f"{side} Hood Scoop Bump", "Box", (x, y + 1.6, sz * 20), (22, 3.6, 12), paint=True, part="Hood", edge=1.5,
              steps=2, smooth=True)
        m.add(f"{side} Hood Scoop Mouth", "Box", (x + 11.2, y + 1.7, sz * 20), (1, 2.2, 9), color=BLACK, finish=GRILLE,
              part="Hood")
    # the split grille: two small nostrils either side of the badge
    front(m, prof, "Grille", 4, 20, yt - 9, yt - 2, proud=0.9, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Badge", -3, 3, yt - 8, yt - 3, proud=1.5, depth=1, pair=False, color=(0.75, 0.10, 0.08),
          part="Grille")
    front(m, prof, "Headlight", 23, 55, yt - 8, yt - 0.5, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 20, depth=5, wrap=9, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    round_lamp(m, prof, "Fog Light", 44, ys + 8, 6, proud=5.5, depth=1)
    back(m, prof, "Tail Light", 18, 56, ytr - 10, ytr + 0.5, proud=0.9, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=9, rnd=0.6, paint=True)
    back(m, prof, "Rear Valance", -40, 40, ys - 1, ys + 4, proud=5.0, depth=2.5, pair=False, color=BLACK)
    # the small lip spoiler on the deck
    xs_ = xr + 8
    yl = surface_y(m, ["Trunk Lid"], xs_, 0) - 0.4
    m.add("Deck Lip", "Box", (xs_, yl + 1.0, 0), (7, 2.4, 2 * hw - 30), paint=True, part="Trunk Lid", edge=1.0, steps=1,
          smooth=True)
    # twin tips each side out of the valance
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((30, 37)):
            x, _ = prof.end_x(zz, front=False)
            m.add(f"{side} Exhaust Tip {i + 1}", "Round", (x - 4, ys + 1, sz * zz), (4.6, 6, 4.6), color=CHROME,
                  rot=(0, 0, 90), part="Rear Bumper")
    g.update(nitrous=(-36, prof.top(-36) - 0.6, 0), firewall=58 - 6)
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Valance": "Rear Bumper"})


def chevrolet_ssr():
    """2004 Chevrolet SSR: the retro roadster pickup (after the 1947-53 Advance Design trucks). Big pontoon fenders
    standing out over all four wheels with the round headlamps in the front ones, a tall upright chrome grille with
    the wide bowtie bar, a low chopped cab, running boards between the fenders, a hard tonneau over the short bed."""
    L, W = 311, 116
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 100, -89, 24.5, 16
    ys, yb, yr = G + 20, G + 74, G + 104
    xa, cab_back = 50, -40
    m, g, d, shl, parts, prof = pickup(
        "2004 Chevrolet SSR", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa, xrf=12,
        cab_back=cab_back, lip=0.0, tumble=8, roof_arc=1.4, crown=6, hood_rise=2.0, bed_floor=G + 50,
        tailgate_bottom=ys + 4, eng_dx=-20, cab_x=-12, seat_dy=18, seat_z=26, exhaust_z=30, mirror=(7, 7, 7),
        mirror_color=CHROME, handle_color=CHROME, rear_bumper=CHROME, tail=(14, 6), y_side_pipes=ys - 8,
        nose_drop=14, hood_curve=1.6, nose_r=20, nose_flat=0.35, lean=2.5, eng_scale=0.72)
    m.engine = "v8_modern"
    hw = W / 2
    s = tw + 4
    bed_front = cab_back - 2
    # the pontoon fenders standing out over the wheels; the front ones run out to the nose and carry the lamps
    pod_fender(m, "Fender Pod", axf, R, prof, z_in=hw - 14, z_out=hw + 8, x_back=axf - R - 22, x_front=xf - 6,
               y_low=ys + 6, thick=10, n=8, flat=0.55, paint=True, part="Front Fender")
    pod_fender(m, "Rear Fender Pod", axr, R, prof, z_in=hw - 14, z_out=hw + 8, x_back=xr + 6, x_front=axr + R + 18,
               y_low=ys + 6, thick=10, n=8, flat=0.55, paint=True, part="Bed Side")
    yl = G + 2 * R + 9
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight", "Round", (xf - 7.5, yl, sz * (hw - 3)), (15, 2.6, 15), color=WHITE, finish=LIGHT,
              rot=(0, 0, 90))
        m.add(f"{side} Headlight Ring", "Round", (xf - 8.4, yl, sz * (hw - 3)), (17, 1.6, 17), color=CHROME, rot=(0, 0, 90))
        m.add(f"{side} Tail Lamp", "Round", (xr + 7.4, yl - 4, sz * (hw - 3)), (9, 2, 9), color=RED, finish=LIGHT,
              rot=(0, 0, 90))
    # the tall upright grille: dark mesh, chrome surround, the wide chrome bar with the bowtie
    yt = prof.top(xf)
    front(m, prof, "Grille", -24, 24, ys + 6, yt - 1, proud=1.0, pair=False, color=(0.10, 0.10, 0.11), finish=GRILLE)
    front(m, prof, "Grille Surround", 22, 26, ys + 5, yt, proud=2.4, depth=2.6, n=1, color=CHROME)
    front(m, prof, "Grille Top", -26, 26, yt - 1.5, yt + 0.5, proud=2.4, depth=2.6, pair=False, color=CHROME)
    grp = grille_bars(m, prof, "Grille Bar", 24, [ys + 12, ys + 20], h=1.6, proud=2.2, depth=1.6)
    front(m, prof, "Grille Bowtie Bar", -30, 30, yt - 14, yt - 8, proud=3.0, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Bowtie", -7, 7, yt - 13.4, yt - 8.6, proud=4.0, depth=1.2, pair=False, color=GOLD, part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 8, ys + 4, depth=8, wrap=3, rnd=0.6, out=1.0, color=CHROME)
    # the hard tonneau over the bed, its rail caps painted
    yc = yb + 1.5
    m.span("Tonneau Cover", "Box", xr + 4, bed_front, yb - 1, yc, -(hw - s), hw - s, paint=True, edge=1.0, steps=1, smooth=True)
    for nm in ("Left Bed Rail Cap", "Right Bed Rail Cap"):
        piece(m, nm).update(paint=True, color=list(GREY))
    # running boards between the pods
    zr = prof.side_z(ys)
    m.pair("Running Board", "Box", axr + R + 16, axf - R - 20, ys - 4, ys + 1, zr - 4, hw + 6, paint=True, edge=1.5,
           steps=1, smooth=True)
    g.update(rollbar=(bed_front - 12, yc, yc + 26, hw - s - 4), bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=shl + ["Left Grille Surround", "Right Grille Surround", "Grille Top",
                                            "Grille Bowtie Bar", "Tonneau Cover", "Left Running Board",
                                            "Right Running Board"],
                      parts={**parts, **grp, "Left Headlight Ring": "Headlights", "Right Headlight Ring": "Headlights",
                             "Left Tail Lamp": "Tail Lights", "Right Tail Lamp": "Tail Lights"})


CARS = [("ford_f250_super_duty", ford_super_duty), ("chevrolet_tahoe_2007", chevrolet_tahoe), ("honda_accord_2003", honda_accord),
        ("pontiac_gto_2004", pontiac_gto), ("chevrolet_ssr", chevrolet_ssr)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
