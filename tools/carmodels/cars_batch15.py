"""Batch 15 of the 2002-2010 cars (from the approved candidate list), the last four, the sports and specialty cars:
2002 Pontiac Firebird Trans Am WS6, 2002 Plymouth Prowler, 2006 Mazda MX-5 Miata, 2005 Ford GT.
Run: python3 -I cars_batch15.py <out dir>
Scale: 64 game units per meter; real lengths, widths, heights and wheelbases."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

MESH = (0.12, 0.12, 0.13)
CLEAR = (0.85, 0.88, 0.92)
PONTIAC_RED = (0.80, 0.12, 0.10)


DRIVETRAIN = ["Engine Block", "Left Cylinder Head", "Right Cylinder Head", "Air Filter", "Fan", "Starter", "Alternator",
              "Radiator", "Battery", "Water Pump", "Exhaust Pipe", "Muffler", "Tail Pipe", "Left Seat", "Right Seat",
              "Left Seat Back", "Right Seat Back", "Steering Wheel"] + \
             [f"{s} {n}" for s in ("Left", "Right") for n in ("Plug Wire 1", "Plug Wire 2", "Plug Wire 3", "Plug Wire Loom",
                                                              "Exhaust Manifold")]


def rename(m, old, new):
    """Rename a piece (and the part of every piece that named it as its part)."""
    for p in m.pieces:
        if p["name"] == old:
            p["name"] = new
        if p.get("part") == old:
            p["part"] = new


def pontiac_firebird(ttop=False):
    """2002 Pontiac Firebird Trans Am WS6: the wedge-nosed muscle car. A long, very pointed nose with the pop-up
    lamps shut in it and twin nostrils under them, the WS6 ram-air hood with two scoops, a very raked windshield, the
    big glass hatch falling to a short tail, the full-width wing, the tail lamp band across the back."""
    L, W = 315, 121
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 10, G + 53, G + 84
    m, g, d, shl, parts, prof = sedan(
        "2002 Pontiac Firebird Trans Am" + (" T-Top" if ttop else ""), L=L, W=W, axf=88, axr=-77, R=21, tw=16, ys=ys, yb=yb, yr=yr, xa=36, xrf=-18,
        xrr=-72, xc=-126, bx=-30, four_doors=False, rwd=True, eng_dx=-24, cab_x=-26, crown=6, side_pipes=True,
        hood_rise=2.2, seat_z=26, seat_dy=12, exhaust_z=22, eng_scale=0.6, body_line=(yb - 12, yb - 8),
        belt_rise=4, nose_drop=13, hood_curve=1.4, tail_drop=3, nose_r=26, nose_flat=0.22, tail_r=10, tail_flat=0.6,
        lean=3.4, glass=dict(tumble=11, roof_arc=1.6, ws_bow=0.06, rw_bow=0.04, inset=4, c_thick=12, roof_crown=6,
                             roof_fall=5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the pop-up lamps shut: body-color doors with a dark seam, on the nose's shoulders
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = hw - 20
        x = prof.end_x(zl)[0] - 26  # on the shoulder behind the nose's roll-over, where a flat door can lie flush
        # laid on the nose's own slope (surface_tilt), the door's face just proud of it and the dark seam showing
        # round it as a shut line, not a slab standing on the nose
        fit = surface_tilt(m, ["Hood", "Front End"], x, sz * zl, 16, 15)
        y, (rx, _, rz) = fit if fit else (prof.top(x), (0, 0, -8))
        m.add(f"{side} Headlight", "Box", (x, y - 0.2, sz * zl), (16, 1.0, 15), paint=True, rot=(rx, 0, rz),
              edge=0.35, steps=1, smooth=True)
        m.add(f"{side} Headlight Seam", "Box", (x, y - 0.38, sz * zl), (17, 1.0, 16), color=BLACK, rot=(rx, 0, rz),
              part="Headlights")
    # twin nostrils low in the nose, the arrowhead between, amber corner lamps
    for side, z0, z1 in (("Left", 5, 19), ("Right", -19, -5)):
        front(m, prof, f"{side} Grille Port", z0, z1, ys + 9, ys + 15, proud=4.4, depth=2, pair=False, color=MESH,
              finish=GRILLE, part="Grille")
    front(m, prof, "Grille Badge", -3, 3, ys + 10, ys + 15, proud=5.0, depth=1, pair=False, color=PONTIAC_RED, part="Grille")
    front(m, prof, "Turn Signal", 34, 46, ys + 9, ys + 13, proud=4.4, depth=2, color=AMBER, finish=LIGHT)
    round_lamp(m, prof, "Fog Light", 26, ys + 5, 5, proud=4.6, depth=1)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=4, wrap=9, rnd=0.7, paint=True)
    # the WS6 ram-air hood: two scoops side by side near the nose
    for side, sz in (("Left", 1), ("Right", -1)):
        xs_ = 92
        ysc = surface_y(m, ["Hood"], xs_, sz * 12) - 0.5
        m.add(f"{side} Ram Air Scoop", "Box", (xs_, ysc + 1.8, sz * 12), (22, 3.6, 13), paint=True, part="Hood", edge=1.4,
              steps=2, smooth=True)
        m.add(f"{side} Ram Air Mouth", "Box", (xs_ + 11.2, ysc + 2.0, sz * 12), (1, 2.2, 10), color=BLACK, finish=GRILLE,
              part="Hood")
    # the tail lamp band, the full-width wing on the short deck
    back(m, prof, "Tail Light", 8, hw - 2, ytr - 9, ytr - 1, proud=0.9, n=4, color=RED, finish=LIGHT)
    back(m, prof, "Tail Panel", -8, 8, ytr - 9, ytr - 1, proud=0.7, depth=2, pair=False, color=BLACK)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 15, front=False, depth=5, wrap=9, rnd=0.6, paint=True)
    xw = xr + 8
    y1, zp = surface_y_in(m, ["Trunk Lid"], xw, hw - 10)
    yl = max(y1, surface_y_in(m, ["Trunk Lid"], xw, -zp)[0]) - 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Deck Wing Post", "Box", (xw, yl + 3.5, sz * zp), (8, 7, 4), paint=True, part="Trunk Lid",
              edge=1, steps=1, smooth=True)
    m.add("Deck Wing", "Box", (xw - 1, yl + 7.5, 0), (11, 2.2, 2 * hw - 12), paint=True, part="Trunk Lid", rot=(0, 0, -4),
          edge=1.0, steps=2, smooth=True)
    g.update(spoiler=None, nitrous=(-40, prof.top(-40) - 0.6, 0), firewall=36 - 6)
    if ttop:
        shl = shl + t_top(m)
    return finish_car(m, g, d, shell=shl + ["Tail Panel"],
                      parts={**parts, "Left Headlight Seam": "Headlights", "Right Headlight Seam": "Headlights",
                             "Left Turn Signal": "Front Bumper", "Right Turn Signal": "Front Bumper",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper"})


def plymouth_prowler():
    """2002 Plymouth Prowler: the factory hot rod. A long narrow beak of a nose with the vertical-bar chrome grille,
    the front wheels standing out in the open under cycle fenders on bare suspension arms, a low cockpit with the
    black soft top, big rear wheels inside bulging rear fenders, a short round tail with round lamps and chrome
    bumperettes."""
    L, W = 269, 124
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 52, G + 83
    axf, axr = 90, -94
    R = 21.5
    m, g, d, shl, parts, prof = sedan(
        "2002 Plymouth Prowler", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=8, xrf=-20,
        xrr=-60, xc=-80, bx=-56, four_doors=False, rwd=True, eng_dx=-36, cab_x=-46, crown=6, hood_rise=2.0, seat_z=25,
        seat_dy=12, exhaust_z=22, eng_scale=0.56, body_line=None, side_pipes=True,
        belt_rise=3, nose_drop=4, hood_curve=1.6, tail_drop=6, nose_r=10, nose_flat=0.5, tail_r=24, tail_flat=0.32,
        lean=3.0, face_rake=0, glass=dict(tumble=7, roof_arc=1.4, ws_bow=0.06, rw_bow=0.04, inset=4, c_thick=12, roof_crown=6,
                             roof_color=BLACK, pillar_color=BLACK))
    m.engine = "v6_modern"
    hw = W / 2
    a1 = axf - R - ARCH
    # take the full-width front away: a narrow beak, a narrow hood, open wheels under cycle fenders
    drop(m, "Front End", "Hood", "Left Front Fender", "Right Front Fender", "Left Front Wheel Lip", "Right Front Wheel Lip",
         "Left Front Wheel Liner", "Right Front Wheel Liner", "Left Front Wheel Well", "Right Front Wheel Well",
         "Left Front Fender Line", "Right Front Fender Line")
    s_ = 15 + 4
    drop(m, "Body", "Left Rocker", "Right Rocker")
    shell(m, "Body", [(x, ys, prof.top(x) - 0.6, hw - s_, hw - s_, 0.0) for x in prof.xs(axr - R - ARCH, a1, 40)],
          paint=True, smooth=False)
    zr = prof.side_z(ys)
    m.pair("Rocker", "Box", axr + R + ARCH - 2, a1 + 2, ys - 3.5, ys + 3, zr - 6, zr - 1.4, paint=True, edge=2.4, steps=2,
           smooth=True, node=FRAME)
    beak = Profile(xf=xf, xr=xr, hw=30, ys=ys + 4, yb=yb - 2, xa=8, xc=xr, nose_drop=12, hood_curve=1.5, nose_r=100,
                   nose_flat=0.38, tail_r=0, lean=4.0, round_ends=False, bulge=0, bow=0)
    end_shell(m, "Front End", beak, a1 - 2, front=True, tuck=3.0, rnd=0.35, paint=True)
    lid_shell(m, "Hood", beak, 8, xf - 0.8, rise=2.0, crown=5, inset=1.2)
    # the cowl between the full-width cockpit and the beak
    end_shell(m, "Cowl", Profile(xf=a1 + 22, xr=xr, hw=hw, ys=ys, yb=yb, xa=a1 + 22, xc=xr, nose_r=22, nose_flat=0.48,
                                 tail_r=0, lean=3.0, round_ends=False, bulge=0, bow=0), a1 - 4,
             front=True, rnd=0.3, paint=True)
    zw = hw - 15 / 2 - 4  # the wheels' middle (lower_body: hw - s / 2)
    zw = g["wz"]
    pod_fender(m, "Front Fender", axf, R, prof, z_in=zw - 9, z_out=zw + 9, x_back=axf - R - 4, x_front=axf + R + 6,
               y_low=G + R + 2, thick=2.6, rnd=0.8, flat=0.85, fall=0.006, paint=True)
    for side, sz in (("Left", 1), ("Right", -1)):  # bare suspension arms from the beak out to the hubs
        for i, (yy, dx) in enumerate(((G + R + 6, 6), (G + R - 5, -6))):
            bar3d(m, f"{side} Front Arm {i + 1}", (axf + dx, yy, sz * 22), (axf, yy, sz * (zw - 8)), 2.2, 2.2, color=CHROME)
        bar3d(m, f"{side} Fender Stay", (axf - 6, G + R + 4, sz * (zw - 8)), (axf - 6, G + 2 * R + 2, sz * zw), 2.0, 2.0,
              color=BLACK)
    # the vertical-bar chrome grille at the tip of the beak, small round lamps on stalks behind it
    yt = beak.top(xf)
    front(m, beak, "Grille", -11, 11, ys + 10, yt - 1, proud=0.8, pair=False, color=MESH, finish=GRILLE)
    grp = {}
    for i, zz in enumerate((-8, -4, 0, 4, 8)):
        nm = f"Grille Bar {i + 1}"
        front(m, beak, nm, zz - 0.6, zz + 0.6, ys + 10, yt - 1, proud=1.8, depth=1.6, pair=False, n=1, color=CHROME)
        grp[nm] = "Grille"
    front(m, beak, "Grille Surround", -13, 13, yt - 1.5, yt + 0.5, proud=1.8, depth=2, pair=False, color=CHROME)
    for side, sz in (("Left", 1), ("Right", -1)):
        xl = xf - 30
        zl = beak.half(xl) + 4
        m.add(f"{side} Headlight", "Round", (xl, yt - 4, sz * zl), (10, 4, 10), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
        m.add(f"{side} Headlight Pod", "Round", (xl - 3, yt - 4, sz * zl), (11.5, 4, 11.5), color=CHROME, rot=(0, 0, 90),
              part="Headlights")
    m.span("Front Bumper", "Box", xf - 4, xf + 2, ys + 2, ys + 8, -18, 18, color=CHROME, edge=2.4, steps=2, smooth=True)
    # the round tail: round lamps, chrome bumperettes at the corners
    ytr = prof.top(xr)
    round_lamp(m, prof, "Tail Light", hw - 22, ytr - 7, 9, front=False, proud=1.2, color=RED)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(hw - 14, front=False)
        m.add(f"{side} Rear Bumperette", "Box", (x - 2, ys + 8, sz * (hw - 14)), (6, 6, 22), color=CHROME, edge=2.4, steps=2,
              smooth=True, part="Rear Bumper")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 5, front=False, depth=3, wrap=6, rnd=0.7, paint=True)
    g.update(spoiler=None, bolted_panels=["Left Front Fender", "Right Front Fender"])
    arms = [f"{s} Front Arm {i}" for s in ("Left", "Right") for i in (1, 2)] + ["Left Fender Stay", "Right Fender Stay"]
    return finish_car(m, g, d, shell=shl + ["Cowl", "Grille Surround"] + arms,
                      parts={**parts, **grp, "Left Headlight Pod": "Headlights", "Right Headlight Pod": "Headlights"})


def mazda_mx5():
    """2006 Mazda MX-5 Miata (NC): the little roadster. A smiling oval mouth, lamps swept up over bulging front
    fenders, a long low hood, the black soft top over a short cockpit, the rear fenders swelling over the wheels, a
    short deck with round-cornered tail lamps."""
    L, W = 257, 110
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 10, G + 50, G + 80
    m, g, d, shl, parts, prof = sedan(
        "2006 Mazda MX-5 Miata", L=L, W=W, axf=78, axr=-71, R=19.5, tw=14, ys=ys, yb=yb, yr=yr, xa=24, xrf=-12, xrr=-46,
        xc=-70, bx=-38, four_doors=False, rwd=True, eng_dx=-22, cab_x=-28, crown=7, hood_rise=2.2, seat_z=22, seat_dy=12,
        exhaust_z=20, eng_scale=0.56, body_line=None,
        belt_rise=3, nose_drop=11, hood_curve=1.6, tail_drop=3, nose_r=16, nose_flat=0.36, tail_r=12, tail_flat=0.5,
        lean=3.2, glass=dict(tumble=8, roof_arc=2.0, ws_bow=0.08, rw_bow=0.06, inset=4, c_thick=12, roof_crown=7,
                             roof_color=BLACK, pillar_color=BLACK))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    fl = flares(m, prof, 19.5, 78, -71, hw - 14 - 3, hw + 1.6, name="Fender Bulge", paint=True)
    # the smiling oval mouth, the badge over it
    x0, _ = prof.end_x(0)
    m.add("Grille", "Round", (x0 + 4.4, ys + 9, 0), (8, 1.8, 38), color=MESH, finish=GRILLE, rot=(0, 0, 90))
    m.add("Grille Ring", "Round", (x0 + 4.0, ys + 9, 0), (9.6, 1.4, 40), color=(0.25, 0.25, 0.27), rot=(0, 0, 90),
          part="Grille")
    front(m, prof, "Grille Badge", -3.5, 3.5, yt - 4, yt - 1, proud=1.0, depth=1, pair=False, color=CHROME, part="Hood")
    front(m, prof, "Headlight", 18, hw - 4, yt - 7, yt + 1, proud=0.9, color=WHITE, finish=LIGHT)
    xh = prof.end_x(hw - 5)[0] - 8
    m.pair_at("Headlight Sweep", "Box", (xh - 5, yt - 1, prof.half(xh) - 1.8), (18, 5, 2), color=WHITE, finish=LIGHT,
              rot=(0, -22, 8))
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=9, rnd=0.7, paint=True)
    round_lamp(m, prof, "Fog Light", 34, ys + 7, 5, proud=5.6, depth=1)
    back(m, prof, "Tail Light", 26, hw - 2, ytr - 10, ytr + 1, proud=1.0, n=3, color=RED, finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(38, front=False)
        m.add(f"{side} Tail Lamp Ring", "Round", (x - 1.6, ytr - 4.5, sz * 38), (7, 1, 7), color=(0.95, 0.85, 0.85),
              finish=LIGHT, rot=(0, 0, 90), part="Tail Lights")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 15, front=False, depth=5, wrap=9, rnd=0.7, paint=True)
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, **fl, "Left Headlight Sweep": "Headlights", "Right Headlight Sweep": "Headlights",
                             "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper"})


def ford_gt():
    """2005 Ford GT: the mid-engined Ford supercar (after the GT40). Very low and wide: a wide oval mouth with bars
    over a smooth nose, covered round lamps, a raked windshield into a tiny cockpit whose doors cut into the roof, big
    intakes behind the doors, the long engine cover with its louvers, round tail lamps, twin stripes. Built mid-engine:
    the engine sits behind the seats under the rear cover (the 'Hood' in the workshop), the front lid is the trunk."""
    L, W = 297, 125
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 9, G + 51, G + 75
    axf, axr, R = 90, -83, 21
    m, g, d, shl, parts, prof = sedan(
        "2005 Ford GT", L=L, W=W, axf=axf, axr=axr, R=R, tw=17, ys=ys, yb=yb, yr=yr, xa=46, xrf=6, xrr=-36, xc=-48,
        bx=-32, four_doors=False, rwd=False, eng_dx=-14, cab_x=6, crown=7, hood_rise=1.8, seat_z=20, seat_dy=10,
        exhaust_z=20, eng_scale=0.5, body_line=None,
        belt_rise=4, nose_drop=9, hood_curve=1.6, tail_drop=2, nose_r=18, nose_flat=0.36, tail_r=10, tail_flat=0.6,
        lean=3.6, glass=dict(tumble=11, roof_arc=1.4, ws_bow=0.06, rw_bow=0.04, inset=4, c_thick=12, roof_crown=6,
                             roof_fall=2))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # mid-engine: the engine moved behind the seats (the muffler behind it, in the tail), seats and wheel as before
    drop(m, *DRIVETRAIN)
    d = m.drivetrain(-50, ys + 2, -130, 20, 6, ys + 10, 20, rwd=False, scale=0.5, x_tail=xr)
    # mid-engine: the rear cover is the Hood (engine access, the scoop goes there), the front lid the trunk
    rename(m, "Hood", "Front Lid")
    rename(m, "Trunk Lid", "Hood")
    rename(m, "Front Lid", "Trunk Lid")
    # louvers on the engine cover
    for i in range(4):
        xx = -64 - i * 9
        yy = surface_y(m, ["Hood"], xx, 0) or prof.top(xx)
        m.add(f"Engine Louver {i + 1}", "Box", (xx, yy + 0.1, 0), (3.4, 1.2, 40), color=BLACK, part="Hood")
    # the wide oval mouth with two bars, covered round lamps
    front(m, prof, "Grille", -26, 26, ys + 4, ys + 15, proud=1.4, pair=False, color=MESH, finish=GRILLE, n=12)
    grp = grille_bars(m, prof, "Grille Bar", 26, [ys + 7.5, ys + 11.5], h=1.4, proud=2.2, depth=1.4)
    round_lamp(m, prof, "Headlight", hw - 18, yt - 5, 10, proud=0.8, depth=1.6)
    front(m, prof, "Headlight Cover", hw - 28, hw - 6, yt - 10, yt + 0.5, proud=1.3, depth=1.0, color=CLEAR, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 3, depth=4, wrap=0.5, rnd=0.6, paint=True)
    # twin stripes over the front lid: short boxes following its slope
    for side, sz in (("Left", 1), ("Right", -1)):
        for xx in range(int(xf - 10), 50, -6):
            ya, yb_ = surface_y(m, ["Trunk Lid"], xx + 3, sz * 7), surface_y(m, ["Trunk Lid"], xx - 3, sz * 7)
            if ya is None or yb_ is None:
                continue
            ang = math.degrees(math.atan2(ya - yb_, 6))
            m.add(f"{side} Stripe {xx}", "Box", (xx, (ya + yb_) / 2 + 0.2, sz * 7), (6.8, 1.0, 6), color=WHITE,
                  rot=(0, 0, ang), part="Trunk Lid")
    # the big intakes behind the doors
    vents = side_slots(m, prof, "Side Intake", -36, yb - 24, yb - 8, n=2, pitch=6, width=4, slant=-20)
    # round tail lamps in a black panel, the diffuser
    back(m, prof, "Tail Panel", -(hw - 10), hw - 10, ytr - 12, ytr - 1, proud=0.5, depth=2, pair=False, color=BLACK, n=12)
    for i, zz in enumerate((hw - 16, hw - 28)):
        round_lamp(m, prof, f"Tail Lamp {i + 1}", zz, ytr - 6.5, 9, front=False, proud=1.2, color=RED, part="Tail Lights")
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 12, front=False, depth=5, wrap=9, rnd=0.5, paint=True)
    back(m, prof, "Rear Diffuser", -30, 30, ys - 1, ys + 3, proud=5.0, depth=2.5, pair=False, color=BLACK)
    for i, zz in enumerate((-4, 4)):
        x, _ = prof.end_x(zz, front=False)
        m.add(f"Exhaust Tip {i + 1}", "Round", (x - 4.5, ys + 8, zz), (6, 6, 6), color=CHROME, rot=(0, 0, 90),
              part="Rear Bumper")
    g.update(spoiler=None, trunk="Trunk Lid", cb=(-20, g["roof"][2] - 0.3, g["roof"][3] - 8))
    stripes = [p["name"] for p in m.pieces if " Stripe " in p["name"]]
    return finish_car(m, g, d, shell=shl + ["Tail Panel"] + vents,
                      parts={**parts, **grp, **{s: "Trunk Lid" for s in stripes},
                             "Left Headlight Cover": "Headlights", "Right Headlight Cover": "Headlights",
                             "Rear Diffuser": "Rear Bumper"})


def t_top(m, bar=9.0, edge=1.5, gap=0.5):
    """The T-top roof: the roof shell keeps its front header and rear bow, a body-color T-bar runs between them down
    the middle, and two tinted glass panels (each its own part: they lift out) fill the openings out to the door glass
    seal. Returns the new fixed-body pieces (for finish_car's shell list)."""
    roof = next(p for p in m.pieces if p["name"] == "Roof")
    cx, cy, _ = roof["pos"]
    secs = [list(s_) for s_ in roof["sections"]]
    x0, x1 = secs[0][0], secs[-1][0]
    a, b = x0 + 0.14 * (x1 - x0), x1 - 0.10 * (x1 - x0)  # the opening, local x (+x = front: a short header, a wider rear bow)

    def at(x):
        for s0, s1 in zip(secs, secs[1:]):
            if s0[0] <= x <= s1[0]:
                t = (x - s0[0]) / max(1e-6, s1[0] - s0[0])
                return [s0[k] + (s1[k] - s0[k]) * t for k in range(6)]
        return list(secs[-1 if x > x1 else 0][:6])
    hw = min(s_[4] for s_ in secs)
    # heights of the closed roof where the glass goes, measured before it opens
    zc = (bar + gap + hw - edge) / 2
    hz = (hw - edge - bar - gap) / 2
    xs = [a + gap + (b - a - 2 * gap) * k / 6 for k in range(7)]
    tops = [surface_y(m, ["Roof"], cx + x, zc) for x in xs]
    tops = [t if t is not None else cy + at(x)[2] for x, t in zip(xs, tops)]
    bxs = [a - 1.0 + (b - a + 2.0) * k / 6 for k in range(7)]
    btops = [surface_y(m, ["Roof"], cx + x, 0.0) for x in bxs]
    btops = [t if t is not None else cy + at(x)[2] for x, t in zip(bxs, btops)]
    roof["sections"] = [s_ for s_ in secs if s_[0] < a - 0.6] + [at(a - 0.5)[:6] + [], at(a)[:6]]
    rear = [at(b)[:6], at(b + 0.5)[:6]] + [s_ for s_ in secs if s_[0] > b + 0.6]
    # shells are measured from their own center: rebuild each from car-space sections
    def put(name, ss, z=0.0, **kw):
        return shell(m, name, [(cx + s_[0], cy + s_[1], cy + s_[2], s_[3], s_[4], s_[5]) for s_ in ss], z=z, **kw)
    front_ss = roof["sections"]
    m.pieces.remove(roof)
    put("Roof Rear Bow", front_ss, paint=True, smooth=True)  # +x is the front: the low-x end is the rear bow
    put("Roof", rear, paint=True, smooth=True)
    # the bar sits in car space already (x along the roof, y on the closed roof top): no put() offset
    shell(m, "T-Bar", [(cx + x, t - 3.5, t, bar + 1.0, bar, 0.35) for x, t in zip(bxs, btops)], paint=True, smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        ss = [(cx + x, t - 1.2, t - 0.1, hz, hz - 0.3, 0.12) for x, t in zip(xs, tops)]
        shell(m, f"{side} T-Top Glass", ss, z=sz * zc, color=GLASS, finish=GLASSF, part=f"{side} T-Top", smooth=True)
        ss2 = [(cx + x, t - 1.6, t - 0.6, hz + 0.6, hz + 0.6, 0.0) for x, t in zip(xs, tops)]
        shell(m, f"{side} T-Top Seal", ss2, z=sz * zc, color=BLACK, part=f"{side} T-Top", smooth=False)
    return ["Roof Rear Bow", "T-Bar"]


def pontiac_firebird_ttop():
    """The 2002 Trans Am T-top: the same car with the two lift-out glass roof panels either side of the T-bar."""
    return pontiac_firebird(ttop=True)


CARS = [("pontiac_firebird_2002", pontiac_firebird), ("pontiac_firebird_ttop", pontiac_firebird_ttop), ("plymouth_prowler_2002", plymouth_prowler),
        ("mazda_mx5_2006", mazda_mx5), ("ford_gt_2005", ford_gt)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
