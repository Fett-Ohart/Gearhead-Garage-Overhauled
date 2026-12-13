"""Test batch of 2002-2010 cars for the model creator. Run: python3 -I cars_2000s.py <out dir>
Scale: about 64 game units per metre (the official cars are 250-360 long)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, face, tally  # noqa: E402

SHELL = ["Body", "Front End", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar", "Right B Pillar",
         "Left C Pillar", "Right C Pillar"]


def scion_xb():
    """2004 Scion xB: the toaster box, kept upright and square but softened: rounded corners seen from above,
    crowned panels, a near-flat roof over upright glass with a little tumblehome, flat back."""
    m = Model("2004 Scion xB")
    m.engine = "four_modern"
    L, W = 253, 108
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 75, -82, 19.5, 12
    ys, yb, yr = G + 10, G + 63, G + 105
    xa = 72
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 1, nose_drop=5, hood_curve=1.6, nose_r=8,
                   nose_flat=0.55, tail_r=5, tail_flat=0.72, lean=1.5)
    m.prof = prof
    doors = [("Front Door", -8, axf - R - ARCH), ("Rear Door", axr + R + ARCH, -8)]
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, doors=doors, prof=prof,
                   body_line=yb - 8, tail_tuck=2)
    m.wheels(axf, axr, z, 2 * R, tw)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=2, crown=4)
    gh = greenhouse(m, xa=xa, xrf=38, xrr=xr + 4, xc=xr + 1, yb=yb, yr=yr, Wc=W - 6, b_pillars=[-8], prof=prof,
                    tumble=3, roof_arc=0.6, ws_bow=0.1, inset=2.5, pillar_color=BLACK, roof_crown=3)
    yt, ytr = prof.top(xf), prof.top(xr)
    # front: big headlights at the corners, small grille, wide lower intake
    front(m, prof, "Grille", -22, 22, yt - 14, yt - 3, proud=0.8, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Headlight", 25, 50, yt - 16, yt - 2, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 16, depth=4, wrap=7, rnd=0.5, paint=True)
    front(m, prof, "Lower Grille", -30, 30, ys + 3, ys + 12, proud=4.5, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # back: tall tail lights up the corners, flat hatch, bumper
    back(m, prof, "Tail Light", 41, 52.5, ytr - 22, ytr + 8, proud=0.8, color=RED, finish=LIGHT)
    back(m, prof, "Rear Hatch Handle", -14, 14, ytr - 12, ytr - 8, proud=0.7, depth=1.5, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=4, wrap=6, rnd=0.5, paint=True)
    zm = prof.side_z(prof.top(xa - 6))
    m.pair_at("Mirror", "Box", (xa - 6, prof.top(xa - 6) + 4, zm + 2.2), (8, 8, 6.4), color=BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf + 6, ys + 2, axr, 30, -10, ys + 22, 24, rwd=False, scale=s, x_tail=xr)
    door_handles(m, doors, yb - 8, 0, prof=prof)
    wipers(m, xa, prof.top(xa) + 2, W / 2 - 6)
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=W / 2, core=W / 2 - tw - 4,
             roof=gh["roof"], dice=(38 - 7, gh["under"](31) - 0.6), cb=(xr + 14, gh["roof"][2], -(gh["roof"][3] - 9)),
             spoiler="roof", doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=SHELL + ["Rear Hatch Handle"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door", "Lower Grille": "Front Bumper"})


def crown_victoria():
    """2003 Ford Crown Victoria: the long body-on-frame sedan, softly rounded ends, a long flat hood and deck,
    an upright greenhouse with a gently arched roof; Sedan / Police / Taxi trims."""
    L, W = 345, 127
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 56, G + 91
    m, g, d, shell, parts, prof = sedan(
        "2003 Ford Crown Victoria", L=L, W=W, axf=109, axr=-77, R=22, tw=14, ys=ys, yb=yb, yr=yr, xa=70, xrf=32, xrr=-62,
        xc=-98, bx=-2, rwd=True, eng_dx=-20, cab_x=-10, side_pipes=True, crown=5, exhaust_z=34, seat_dy=20, seat_z=28,
        belt_rise=1.5, nose_drop=5.5, hood_curve=2.0, tail_drop=2, nose_r=11, nose_flat=0.55, tail_r=9, tail_flat=0.6, lean=2.8,
        glass=dict(tumble=9.5, roof_arc=2.4, ws_bow=0.14, rw_bow=0.14, inset=3.5, c_thick=7))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # front: chrome grille between square headlights, body-colour bumper with a rub strip
    front(m, prof, "Grille", -30, 30, yt - 16, yt - 2, proud=1.6, pair=False, color=CHROME, finish=GRILLE)
    front(m, prof, "Headlight", 33, 52, yt - 14, yt - 3, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 52, 61, yt - 14, yt - 3, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 16, depth=6, wrap=8, paint=True)
    front(m, prof, "Front Rub Strip", -(hw - 6), hw - 6, ys + 6, ys + 10, proud=7.2, depth=2, color=BLACK, pair=False)
    # back: wide red tail-light band across the trunk panel
    back(m, prof, "Tail Light", 22, 60, ytr - 15, ytr - 3, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Rear Panel", -22, 22, ytr - 15, ytr - 3, proud=0.6, depth=2, pair=False, color=(0.45, 0.08, 0.07), finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=6, wrap=8, paint=True)
    back(m, prof, "Rear Rub Strip", -(hw - 8), hw - 8, ys + 6, ys + 10, proud=7.2, depth=2, color=BLACK, pair=False)
    zm = prof.side_z(ys + 18)
    m.pair("Side Molding", "Box", -77 + 22 + 4, 109 - 22 - 4, ys + 16, ys + 20, zm - 0.3, zm + 1.1, color=BLACK,
           rot=(-prof.lean, 0, 0))
    # trims: the same car as a sedan, a police car and a taxi
    m.trims = ["Sedan", "Police", "Taxi"]
    cop = {"only": ["Police"]}
    xa = 70
    yrt = g["roof"][2]
    m.span("Police Light Bar", "Box", -40, -24, yrt - 0.5, yrt + 5.5, -40, 40, color=DARK, edge=2, smooth=True, part="Police Light Bar", **cop)
    m.span("Police Light Bar Red", "Box", -39, -25, yrt + 0.5, yrt + 6.5, 4, 38, color=RED, finish=LIGHT, edge=1.5, smooth=True, part="Police Light Bar", **cop)
    m.span("Police Light Bar Blue", "Box", -39, -25, yrt + 0.5, yrt + 6.5, -38, -4, color=(0.15, 0.25, 0.85), finish=LIGHT, edge=1.5, smooth=True, part="Police Light Bar", **cop)
    # tubular push bar: a low cross bar, two uprights and a top bar over the grille
    m.span("Push Bar", "Box", xf + 8, xf + 12, ys + 2, ys + 8, -30, 30, color=BLACK, edge=1.8, smooth=True, part="Push Bar", **cop)
    m.pair("Push Bar Upright", "Box", xf + 8, xf + 12, ys - 2, yt + 2, 18, 24, color=BLACK, edge=1.8, smooth=True, part="Push Bar", **cop)
    m.span("Push Bar Top", "Box", xf + 8, xf + 12, yt - 3, yt + 2, -24, 24, color=BLACK, edge=1.8, smooth=True, part="Push Bar", **cop)
    zs = prof.side_z(prof.top(xa - 6))
    m.add("Spotlight", "Round", (xa - 6, prof.top(xa - 6) + 5, zs + 1), (8, 10, 8), color=CHROME, rot=(0, 0, 90), smooth=True, **cop)
    m.span("Taxi Sign", "Box", -30, -6, yrt - 0.5, yrt + 11.5, -20, 20, color=(0.98, 0.85, 0.20), finish=LIGHT, edge=3, smooth=True,
           part="Taxi Sign", only=["Taxi"])
    def push_bar_bolts(mm, part):  # one on the front of each upright, at bumper height
        out = []
        for side in ("Left", "Right"):
            lo, hi = part_box(mm, part, [f"{side} Push Bar Upright"])
            out += face(lo, hi, 0, 1, [(0.25, 0.5)])
        return out
    g.update(bolt_counts={"Police Light Bar": 2, "Push Bar": 2, "Taxi Sign": 1}, extra_bolts={"Push Bar": push_bar_bolts})
    return finish_car(m, g, d, shell=shell + ["Left Side Molding", "Right Side Molding"],
                      parts={**parts, "Rear Panel": "Tail Lights"})


def jeep_wrangler():
    """2007 Jeep Wrangler: kept square on purpose (flat upright windshield, flat sides, black flares), with
    softened edges: a lightly crowned hood, rounded tub corners, a crowned hard top."""
    m = Model("2007 Jeep Wrangler")
    m.engine = "v6_modern"
    L, W = 253, 110
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 78, -77, 25.5, 17
    ys, yb, yr = G + 28, G + 72, G + 115
    xa = 54
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 2, nose_drop=1.5, nose_r=4, nose_flat=0.88, tail_r=4,
                   tail_flat=0.85, lean=0.6)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Tub", prof=prof, lips=False,
                   rocker=False, nose_tuck=1, tail_tuck=1, end_rnd=0.1,
                   doors=[("Door", -12, axf - R - ARCH), ("Tub Side", axr + R + ARCH, -12)])
    m.wheels(axf, axr, z, 2 * R, tw, hub=GREY)
    top = G + 2 * R
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, top + 1, W / 2 - tw - 6, W / 2 + 6)
    lid_shell(m, "Hood", prof, xa, xf + 1.5, rise=3, crown=3, inset=3, end_drop=0.5)
    # flat, nearly upright windshield, black hard top
    gh = greenhouse(m, xa=xa, xrf=xa - 12, xrr=xr + 3, xc=xr + 2, yb=yb, yr=yr, Wc=W - 4, b_pillars=[-12], prof=prof,
                    tumble=1.5, roof_arc=0.3, ws_bow=0.0, inset=2.0, pillar_color=BLACK, roof_color=BLACK, roof_crown=3,
                    roof_over=1.5)
    yt = prof.top(xf)
    # seven-slot grille between round headlights
    for i, zz in enumerate(range(-24, 25, 8)):
        front(m, prof, f"Grille Slot {i + 1}", zz - 2.2, zz + 2.2, yt - 26, yt - 5, proud=0.8, depth=1.8, n=1, pair=False, color=BLACK)
    x0, _ = prof.end_x(38)
    m.pair_at("Headlight", "Round", (x0 + 1, yt - 15, 38), (17, 3, 17), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    zt = prof.side_z(top + 3)
    m.pair_at("Turn Signal", "Box", (xf - 4, top + 3, W / 2 + 3), (6, 4, 4), color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 8, ys - 6, ys + 8, -(W / 2 + 4), W / 2 + 4, color=BLACK, edge=2, steps=2, smooth=True)
    step_bumper(m, "Rear Bumper", xr - 6, xr, ys - 6, ys + 6, W / 2 + 2, color=BLACK, edge=2, steps=2, smooth=True)
    back(m, prof, "Tail Light", 45.5, 53.5, yb - 22, yb - 4, proud=0.8, n=2, color=RED, finish=LIGHT)
    m.add("Spare Tire", "Wheel", (xr - 10, yb - 8, 0), (2 * R, 2 * R, tw), color=GREY, rot=(0, 90, 0))
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 14, yb + 6, zm + 3.5), (6, 10, 7), color=BLACK)
    m.pair_at("Windshield Hinge", "Box", (xa - 1, yb + 2, W / 2 - 4), (5, 4, 4), color=BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 2, axr, 30, -26, ys + 18, 24, rwd=True, scale=s, x_tail=xr)
    door_handles(m, [("Door", -12, axf - R - ARCH)], yb - 8, 0, color=BLACK, prof=prof)
    wipers(m, xa, yb + 3, W / 2 - 8)
    hz = (W - 4) / 2
    g = dict(kind="suv", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=W / 2, core=W / 2 - tw - 4,
             roof=gh["roof"], dice=(xa - 12 - 7, gh["under"](xa - 19) - 0.6), cb=(xr + 8, yb, W / 2 - 8), side_pipes=True,
             y_side_pipes=ys - 4, rollbar=(-26 - 30, yb, gh["under"](-56) - 2.5, hz - 6),
             doors=["Left Door", "Right Door"], bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=["Tub", "Front End", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Left Tub Side", "Right Tub Side"],
                      parts={"Left Mirror": "Left Door", "Right Mirror": "Right Door", "*Windshield Hinge": "Windshield",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Rear Quarter Panel", "Right Rear Fender Flare*": "Right Rear Quarter Panel",
                             "Left Turn Signal": "Left Front Fender", "Right Turn Signal": "Right Front Fender"})


def ford_f150():
    """2004 Ford F-150 SuperCrew: the tall truck, softened: a rounded nose shell, a crowned hood, leaning
    sides with round flared arches, a lofted crew cab greenhouse, big chrome three-bar grille."""
    m = Model("2004 Ford F-150")
    m.engine = "v8_modern"
    L, W = 344, 128
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 113, -123, 24.5, 16
    ys, yb, yr = G + 24, G + 80, G + 119
    s = tw + 4
    hw = W / 2
    cab_back, bed_front = -63, -65
    xa = 89
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=cab_back, nose_drop=4, hood_curve=1.8, nose_r=8,
                   nose_flat=0.66, tail_r=0, lean=1.5)
    m.prof = prof
    z, doors, gh = truck_cab(m, prof=prof, axf=axf, axr=axr, R=R, tw=tw, cab_back=cab_back, bed_front=bed_front, xa=xa,
                             xrf=58, yr=yr, b_pillar=-14, rear_door=-14, lip=3.0, tumble=6, crown=6,
                             bed_floor=G + 54, tailgate_bottom=ys + 4)
    yt = prof.top(xf)
    # front: big chrome three-bar grille, tall headlights, chrome bumper
    front(m, prof, "Grille", -34, 34, yt - 30, yt - 2, proud=1.0, pair=False, color=DARK, finish=GRILLE)
    for i, y in enumerate((yt - 26, yt - 16, yt - 6)):
        front(m, prof, f"Grille Bar {i + 1}", -34, 34, y - 2.5, y + 2.5, proud=3.6, depth=2.6, pair=False, color=CHROME)
    front(m, prof, "Grille Surround", -36, 36, yt - 2.5, yt, proud=2.0, depth=2.2, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Low", -36, 36, yt - 32, yt - 29.5, proud=2.0, depth=2.2, pair=False, color=CHROME)
    front(m, prof, "Grille Surround Side", 33.5, 36, yt - 32, yt, proud=2.0, depth=2.2, n=1, color=CHROME)
    front(m, prof, "Headlight", 37, 60, yt - 28, yt - 6, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 12, depth=7, wrap=6, rnd=0.35, out=2.0, color=CHROME)
    step_bumper(m, "Rear Bumper", xr - 8, xr, ys - 4, ys + 10, hw + 1, color=CHROME, edge=3, steps=2, smooth=True)
    zt = prof.side_z(yb - 16)
    m.pair("Tail Light", "Box", xr - 1.5, xr + 0.5, yb - 30, yb - 2, hw - s + 2, zt - 1.2, color=RED, finish=LIGHT)
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 10, zm + 4.4), (6, 14, 10), color=BLACK)
    zr = prof.side_z(ys - 4)
    m.pair("Running Board", "Box", cab_back + 4, axf - R - 6, ys - 6, ys - 2, zr - 5, zr + 6, color=BLACK, edge=1.5, steps=1,
           smooth=True)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 4, axr, 36, 0, ys + 20, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, doors, yb - 10, 0, prof=prof)
    wipers(m, xa, prof.top(xa) + 3, hw - 8)
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=gh["roof"], dice=(58 - 7, gh["under"](51) - 0.6), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 10, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"], radiator_cover=["Grille"])
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall",
                                      "Left Running Board", "Right Running Board", "Left Cab Corner", "Right Cab Corner"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door",
                             "Left Bed Rail Cap": "Left Bed Side", "Right Bed Rail Cap": "Right Bed Side",
                             "Grille Surround Low": "Grille", "Left Grille Surround Side": "Grille",
                             "Right Grille Surround Side": "Grille"})


def ford_econoline():
    """2003 Ford E-150 van: a short rounded nose and crowned hood ahead of a tall slab-sided box, the sides
    leaning in a little, the roof crowned with rounded edges, round wheel arches with lips."""
    m = Model("2003 Ford E-150 Van")
    m.engine = "v8_modern"
    L, W = 344, 129
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 111, -114, 23.5, 15
    ys, yh, yb, yr = G + 22, G + 74, G + 82, G + 133
    s = tw + 4
    hw = W / 2
    xa = axf - R - ARCH       # windshield base / end of the short hood
    xb = 30                   # B pillar: the cargo box starts here
    top = yr - 4
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yh, xa=xa, xc=xr, nose_drop=4, hood_curve=1.5, nose_r=10, nose_flat=0.6,
                   tail_r=3, tail_flat=0.9, lean=1.0, y_wide=ys + 0.3 * (yb - ys))
    m.prof = prof
    belt = lambda x: yb
    m.span("Engine Bay", "Box", xa, axf + R + ARCH, ys, yh - 1, -(hw - s), hw - s, paint=True)
    m.span("Body", "Box", axr - R - 2, xa, ys, yb, -(hw - s), hw - s, paint=True)
    end_shell(m, "Front End", prof, axf + R + ARCH, front=True, tuck=2.0, rnd=0.12, paint=True)
    end_shell(m, "Rear End", prof, axr - R - ARCH, front=False, top=belt, tuck=1.5, rnd=0.1, paint=True)
    side_panel(m, "Front Fender", xa, axf + R + ARCH, prof, depth=s, cuts=[(axf, G + R, R + AG)], paint=True)
    side_panel(m, "Rear Quarter Panel", axr - R - ARCH, axr + R + ARCH, prof, top=belt, depth=s, cuts=[(axr, G + R, R + AG)],
               paint=True)
    side_panel(m, "Front Door", xb, xa, prof, top=belt, depth=s, paint=True, c=2.5)
    side_panel(m, "Side Panel", axr + R + ARCH, xb, prof, top=belt, depth=s, paint=True, c=2.5)
    wheel_arch(m, "Front Wheel", axf, R, prof, hw - s, part="Front Fender", lip=2.6)
    wheel_arch(m, "Rear Wheel", axr, R, prof, hw - s, part="Rear Quarter Panel", lip=2.6)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=3, crown=6, inset=2)
    m.span("Cowl", "Box", xa - 4, xa + 6, yh, yb, -(hw - 2), hw - 2, color=BLACK, finish=GRILLE)
    z = flush_z(prof, R, tw, (axf, axr), hw - s / 2)
    m.wheels(axf, axr, z, 2 * R, tw)
    # the tall cargo box behind the cab, glass only in the cab; one leaning plane with the body side below
    zb, zt = prof.side_z(yb - 1), prof.side_z(top)
    shell(m, "Cargo Box", [(xr, yb - 1, top, zb, zt, 0.22), (xb - 2.5, yb - 1, top, zb, zt, 0.22)], smooth=False, paint=True)
    gz = lambda y: prof.side_z(y) - 2.5  # cab glass a little in from the body side
    xw = xa - 42
    secs = []
    for u in (0.0, 0.34, 0.67, 1.0):
        x = xa + (xw - xa) * u
        t = yb + 0.6 + (top + 0.8 - yb - 0.6) * min(1.0, u + 0.16 * u * (1 - u))
        secs.append((x, yb - 2, t, gz(yb - 2), gz(t), 0.06))
    shell(m, "Windshield", secs, color=GLASS, finish=GLASSF)
    shell(m, "Side Windows", [(xb - 2.5, yb - 2, top + 1, gz(yb - 2), gz(top + 1), 0.06), (xw, yb - 2, top + 1, gz(yb - 2),
                                                                                         gz(top + 1), 0.06)],
          smooth=False, color=GLASS, finish=GLASSF)
    w0 = zt + 0.8
    shell(m, "Roof", [(xr, top - 1, yr - 1, w0, w0 - 4, 1.0), (xr + 3, top - 1, yr, w0, w0 - 4, 1.0),
                      (xw - 3, top - 1, yr, w0, w0 - 4, 1.0), (xw + 1.5, top - 1, yr - 2.2, w0 - 1.5, w0 - 5.5, 1.0)], paint=True)
    bar3d_pair(m, "A Pillar", (xa - 1, yb + 0.3, gz(yb) + 0.5), (xw + 0.5, top + 0.8, gz(top) + 0.5), 4, 2.2, paint=True)
    bar3d_pair(m, "B Pillar", (xb - 2.5, yb - 0.5, gz(yb) + 1.2), (xb - 2.5, top + 0.8, gz(top) + 1.2), 5, 2.6, paint=True)
    zc = lean_pos(prof, (ys + top) / 2, 0.5) + 0.6
    m.outline("Right Cargo Door", corner_box(-40, xb - 7, ys + 4, top - 6, 2.0), -(zc + 0.5), -(zc - 0.5),
              rot=(prof.lean, 0, 0), smooth=True, paint=True)
    zh = prof.side_z(yb - 4.5)
    m.span("Right Cargo Door Handle", "Box", xb - 16, xb - 10, yb - 6, yb - 3, -(zh + 2.2), -(zh + 1.0), color=BLACK)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Rear Door", "Box", xr - 1, xr, ys + 4, top - 4, *sorted((sz * 0.5, sz * (hw - 3))), paint=True)
        m.span(f"{side} Rear Door Window", "Box", xr - 2, xr - 1, yb + 6, top - 14, *sorted((sz * 5, sz * (hw - 9))), color=GLASS, finish=GLASSF)
    # front: dark grille, square lamps, grey bumpers
    yt = prof.top(xf)
    front(m, prof, "Grille", -30, 30, yt - 19, yt - 2, proud=0.8, pair=False, color=DARK, finish=GRILLE)
    x0, _ = prof.end_x(0)
    m.add("Grille Badge", "Round", (x0 + 1.4, yt - 10.5, 0), (4, 1, 16), color=(0.15, 0.25, 0.70), rot=(0, 0, 90))
    front(m, prof, "Headlight", 32, 52, yt - 17, yt - 4, proud=0.9, color=WHITE, finish=LIGHT)
    front(m, prof, "Turn Signal", 52, 61, yt - 17, yt - 4, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 10, depth=7, wrap=5, rnd=0.3, out=1.5, color=GREY)
    step_bumper(m, "Rear Bumper", xr - 7, xr, ys - 4, ys + 8, hw + 1, color=GREY, edge=2.5, steps=2, smooth=True)
    back(m, prof, "Tail Light", 57, 63.5, yb - 26, yb + 10, proud=0.8, n=2, color=RED, finish=LIGHT)
    zm = prof.side_z(yb + 16)
    m.pair_at("Mirror", "Box", (xa - 14, yb + 16, zm + 5.5), (5, 18, 10), color=BLACK)
    sc = engine_scale(ys, yh)
    d = m.drivetrain(axf - 10, ys + 2, axr, 40, 10, ys + 26, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, [("Front Door", xb, xa)], yb - 8, 0, color=BLACK, prof=prof)
    wipers(m, xa, yh + 3, hw - 8)

    def rear_door_bolts(mm, part):
        lo, hi = part_box(mm, part, [part])
        v = 0.92 if (lo[2] + hi[2]) > 0 else 0.08
        return face(lo, hi, 0, -1, [(0.2, v), (0.8, v)])
    g = dict(kind="van", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=(xr, xw + 1, yr, w0 - 4), dice=(xw - 7, top - 0.6),
             cb=(xw - 10, surface_y(m, ["Roof"], xw - 10, hw - 12) - 0.3, hw - 12), side_pipes=True,
             doors=["Left Front Door", "Right Front Door", "Right Cargo Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"],
             extra_bolts={"Left Rear Door": rear_door_bolts, "Right Rear Door": rear_door_bolts})
    return finish_car(m, g, d, shell=["Engine Bay", "Body", "Front End", "Rear End", "Cowl", "Cargo Box", "Roof", "A Pillar",
                                      "Left A Pillar", "Right A Pillar", "Left B Pillar", "Right B Pillar"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door",
                             "Right Cargo Door Handle": "Right Cargo Door", "Left Rear Door Window": "Left Rear Door",
                             "Right Rear Door Window": "Right Rear Door", "Grille Badge": "Grille"})


CARS = [("scion_xb", scion_xb), ("crown_victoria", crown_victoria), ("jeep_wrangler", jeep_wrangler),
        ("ford_f150_2004", ford_f150), ("ford_e150_van", ford_econoline)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
