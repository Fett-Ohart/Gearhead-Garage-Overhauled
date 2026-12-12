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
    m = Model("2004 Scion xB")
    L, W = 253, 108
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 75, -82, 19.5, 12
    ys, yb, yr = G + 10, G + 63, G + 105
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb,
                   doors=[("Front Door", -8, axf - R - ARCH), ("Rear Door", axr + R + ARCH, -8)])
    m.wheels(axf, axr, z, 2 * R, tw)
    xa = 72
    m.span("Hood", "Box", xa, xf, yb, yb + 2, -(W / 2 - 1), W / 2 - 1, paint=True)
    greenhouse(m, xa=xa, xrf=38, xrr=xr + 4, xc=xr + 1, yb=yb, yr=yr, Wc=W - 6, b_pillars=[-8], pillar_color=BLACK)
    # front: big headlights at the corners, small grille, wide lower intake
    m.span("Grille", "Box", xf, xf + 1.5, yb - 14, yb - 3, -22, 22, color=BLACK, finish=GRILLE)
    m.pair("Headlight", "Box", xf, xf + 1.5, yb - 16, yb - 2, 26, 50, color=WHITE, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 4, ys, ys + 16, -(W / 2 - 1), W / 2 - 1, paint=True)
    m.span("Lower Grille", "Box", xf + 4, xf + 5, ys + 3, ys + 12, -30, 30, color=BLACK, finish=GRILLE)
    # back: tall tail lights up the corners, flat hatch, bumper
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 22, yb + 8, 42, 53, color=RED, finish=LIGHT)
    m.span("Rear Hatch Handle", "Box", xr - 1.2, xr, yb - 12, yb - 8, -14, 14, color=CHROME)
    m.span("Rear Bumper", "Box", xr - 4, xr, ys, ys + 16, -(W / 2 - 1), W / 2 - 1, paint=True)
    m.pair_at("Mirror", "Box", (xa - 6, yb + 8, W / 2 + 3), (8, 8, 6), color=BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf + 6, ys + 2, axr, 30, -10, ys + 22, 24, rwd=False, scale=s, x_tail=xr)
    door_handles(m, [("Front Door", -8, axf - R - ARCH), ("Rear Door", axr + R + ARCH, -8)], yb - 8, W / 2)
    wipers(m, xa, yb + 2, W / 2 - 6)
    hz = (W - 6) / 2
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=W / 2, core=W / 2 - tw - 4,
             roof=(xr + 3, 39, yr, hz + 1), dice=(38 - 7, yr - 4), cb=(xr + 14, yr, -(hz - 8)), spoiler="roof",
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=SHELL + ["Rear Hatch Handle"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door", "Lower Grille": "Front Bumper"})


def crown_victoria():
    m = Model("2003 Ford Crown Victoria")
    L, W = 345, 127
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 109, -77, 22, 14
    ys, yb, yr = G + 12, G + 58, G + 92
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb,
                   doors=[("Front Door", -2, axf - R - ARCH), ("Rear Door", axr + R + ARCH, -2)])
    m.wheels(axf, axr, z, 2 * R, tw)
    xa, xc = 70, -98
    m.span("Hood", "Box", xa, xf, yb, yb + 2, -(W / 2 - 1), W / 2 - 1, paint=True)
    m.span("Trunk Lid", "Box", xr, xc, yb, yb + 2, -(W / 2 - 1), W / 2 - 1, paint=True)
    greenhouse(m, xa=xa, xrf=32, xrr=-62, xc=xc, yb=yb, yr=yr, Wc=W - 12, b_pillars=[-2], pillar_color=BLACK)
    # front: chrome grille between square headlights, body-colour bumper with a rub strip
    m.span("Grille", "Box", xf, xf + 2, yb - 16, yb - 2, -30, 30, color=CHROME, finish=GRILLE)
    m.pair("Headlight", "Box", xf, xf + 1.5, yb - 14, yb - 3, 33, 52, color=WHITE, finish=LIGHT)
    m.pair("Turn Signal", "Box", xf - 6, xf + 1, yb - 14, yb - 3, 52, 62, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 6, ys, ys + 16, -(W / 2 - 2), W / 2 - 2, paint=True)
    m.span("Front Rub Strip", "Box", xf + 6, xf + 7, ys + 6, ys + 10, -(W / 2 - 4), W / 2 - 4, color=BLACK)
    # back: wide red tail-light band across the trunk panel
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 15, yb - 3, 22, 61, color=RED, finish=LIGHT)
    m.span("Rear Panel", "Box", xr - 1.2, xr, yb - 15, yb - 3, -22, 22, color=(0.45, 0.08, 0.07), finish=LIGHT)
    m.span("Rear Bumper", "Box", xr - 6, xr, ys, ys + 16, -(W / 2 - 2), W / 2 - 2, paint=True)
    m.span("Rear Rub Strip", "Box", xr - 7, xr - 6, ys + 6, ys + 10, -(W / 2 - 4), W / 2 - 4, color=BLACK)
    m.pair("Side Molding", "Box", axr + R + 4, axf - R - 4, ys + 16, ys + 20, W / 2, W / 2 + 1, color=BLACK)
    m.pair_at("Mirror", "Box", (xa - 8, yb + 8, W / 2 + 3), (8, 7, 6), color=BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 20, ys + 2, axr, 34, -10, ys + 20, 28, rwd=True, scale=s, x_tail=xr)
    door_handles(m, [("Front Door", -2, axf - R - ARCH), ("Rear Door", axr + R + ARCH, -2)], yb - 8, W / 2)
    wipers(m, xa, yb + 2, W / 2 - 8)
    # trims: the same car as a sedan, a police car and a taxi
    m.trims = ["Sedan", "Police", "Taxi"]
    cop = {"only": ["Police"]}
    m.span("Police Light Bar", "Box", -40, -24, yr, yr + 6, -40, 40, color=DARK, edge=2, smooth=True, part="Police Light Bar", **cop)
    m.span("Police Light Bar Red", "Box", -39, -25, yr + 1, yr + 7, 4, 38, color=RED, finish=LIGHT, edge=1.5, smooth=True, part="Police Light Bar", **cop)
    m.span("Police Light Bar Blue", "Box", -39, -25, yr + 1, yr + 7, -38, -4, color=(0.15, 0.25, 0.85), finish=LIGHT, edge=1.5, smooth=True, part="Police Light Bar", **cop)
    m.span("Push Bar", "Box", xf + 7, xf + 11, ys - 2, yb - 6, -34, 34, color=BLACK, edge=1.5, smooth=True, part="Push Bar", **cop)
    m.pair("Push Bar Upright", "Box", xf + 7, xf + 11, ys - 2, yb + 2, 18, 24, color=BLACK, edge=1.5, smooth=True, part="Push Bar", **cop)
    m.add("Spotlight", "Round", (xa - 6, yb + 10, W / 2 + 2), (8, 10, 8), color=CHROME, rot=(0, 0, 90), smooth=True, **cop)
    m.span("Taxi Sign", "Box", -30, -6, yr, yr + 12, -20, 20, color=(0.98, 0.85, 0.20), finish=LIGHT, edge=3, smooth=True,
           part="Taxi Sign", only=["Taxi"])
    hz = (W - 12) / 2
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=W / 2, core=W / 2 - tw - 4,
             roof=(-63, 33, yr, hz + 1), dice=(32 - 7, yr - 4), cb=(xr + 12, yb + 2, W / 2 - 14), spoiler="trunk",
             trunk="Trunk Lid", side_pipes=True,
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"],
             bolt_counts={"Police Light Bar": 2, "Push Bar": 2, "Taxi Sign": 1})
    return finish_car(m, g, d, shell=SHELL + ["Left Side Molding", "Right Side Molding"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door", "Rear Panel": "Tail Lights"})


def jeep_wrangler():
    m = Model("2007 Jeep Wrangler")
    L, W = 253, 110
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 78, -77, 25.5, 17
    ys, yb, yr = G + 28, G + 72, G + 115
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Tub",
                   doors=[("Door", -12, axf - R - ARCH), ("Tub Side", axr + R + ARCH, -12)])
    m.wheels(axf, axr, z, 2 * R, tw, hub=GREY)
    top = G + 2 * R
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, top + 1, W / 2 - tw - 6, W / 2 + 6)
    xa = 54
    m.span("Hood", "Box", xa, xf + 2, yb, yb + 3, -(W / 2 - 3), W / 2 - 3, paint=True)
    # flat, nearly upright windshield, black hard top
    greenhouse(m, xa=xa, xrf=xa - 12, xrr=xr + 3, xc=xr + 2, yb=yb, yr=yr, Wc=W - 4, b_pillars=[-12],
               pillar_color=BLACK, roof_color=BLACK)
    # seven-slot grille between round headlights
    for i, zz in enumerate(range(-24, 25, 8)):
        m.span(f"Grille Slot {i + 1}", "Box", xf, xf + 1, yb - 26, yb - 5, zz - 2.2, zz + 2.2, color=BLACK)
    m.pair_at("Headlight", "Round", (xf + 1, yb - 15, 38), (17, 3, 17), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    m.pair_at("Turn Signal", "Box", (xf - 4, top + 3, W / 2 + 3), (6, 4, 4), color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 8, ys - 6, ys + 8, -(W / 2 + 4), W / 2 + 4, color=BLACK)
    m.span("Rear Bumper", "Box", xr - 6, xr, ys - 6, ys + 6, -(W / 2 + 2), W / 2 + 2, color=BLACK)
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 22, yb - 4, 46, 54, color=RED, finish=LIGHT)
    m.add("Spare Tire", "Wheel", (xr - 10, yb - 8, 0), (2 * R, 2 * R, tw), color=GREY, rot=(0, 90, 0))
    m.pair_at("Mirror", "Box", (xa - 14, yb + 6, W / 2 + 4), (6, 10, 7), color=BLACK)
    m.pair_at("Windshield Hinge", "Box", (xa - 1, yb + 2, W / 2 - 4), (5, 4, 4), color=BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 2, axr, 30, -26, ys + 18, 24, rwd=True, scale=s, x_tail=xr)
    door_handles(m, [("Door", -12, axf - R - ARCH)], yb - 8, W / 2, color=BLACK)
    wipers(m, xa, yb + 3, W / 2 - 8)
    hz = (W - 4) / 2
    g = dict(kind="suv", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=W / 2, core=W / 2 - tw - 4,
             roof=(xr + 2, xa - 11, yr, hz + 1), dice=(xa - 12 - 7, yr - 4), cb=(xr + 8, yb, W / 2 - 8), side_pipes=True,
             y_side_pipes=ys - 4, rollbar=(-26 - 30, yb, yr - 4 - 2.5, hz - 6),
             doors=["Left Door", "Right Door"], bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=["Tub", "Front End", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Left Tub Side", "Right Tub Side"],
                      parts={"Left Mirror": "Left Door", "Right Mirror": "Right Door", "*Windshield Hinge": "Windshield",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Rear Quarter Panel", "Right Rear Fender Flare*": "Right Rear Quarter Panel",
                             "Left Turn Signal": "Left Front Fender", "Right Turn Signal": "Right Front Fender"})


def ford_f150():
    m = Model("2004 Ford F-150")
    L, W = 344, 128
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 113, -123, 24.5, 16
    ys, yb, yr = G + 24, G + 80, G + 119
    s = tw + 4
    hw = W / 2
    cab_back = -63
    bed_front = -65
    # cab and front end
    m.span("Cab Floor", "Box", cab_back, axf + R + ARCH, ys, yb, -(hw - s), hw - s, paint=True)
    m.span("Front End", "Box", axf + R + ARCH, xf, ys, yb, -hw, hw, paint=True, edge=6, smooth=True)
    arch_panel(m, "Front Fender", axf - R - ARCH, axf + R + ARCH, ys, yb, axf, R, hw - s, hw)
    m.pair("Front Door", "Box", -14, axf - R - ARCH, ys, yb, hw - s, hw, paint=True)
    m.pair("Rear Door", "Box", cab_back, -14, ys, yb, hw - s, hw, paint=True)
    xa = 89
    m.span("Hood", "Box", xa, xf, yb, yb + 3, -(hw - 1), hw - 1, paint=True)
    greenhouse(m, xa=xa, xrf=58, xrr=cab_back, xc=cab_back - 1, yb=yb, yr=yr, Wc=W - 10, b_pillars=[-14], pillar_color=BLACK)
    # the bed
    m.span("Bed Floor", "Box", xr + 4, bed_front, G + 54, G + 58, -(hw - s), hw - s, color=DARK)
    m.span("Frame", "Box", xr + 10, bed_front, ys, G + 54, -(hw - s - 6), hw - s - 6, color=BLACK)
    m.span("Bed Front Wall", "Box", bed_front - 3, bed_front, G + 58, yb, -(hw - s), hw - s, paint=True)
    arch_panel(m, "Bed Side", xr, bed_front, ys, yb, axr, R, hw - s, hw)
    m.span("Tailgate", "Box", xr, xr + 4, ys + 4, yb, -(hw - s), hw - s, paint=True)
    m.pair("Bed Rail Cap", "Box", xr, bed_front, yb, yb + 2, hw - s, hw, color=BLACK)
    z = hw - s / 2
    m.wheels(axf, axr, z, 2 * R, tw)
    # front: big chrome three-bar grille, tall headlights, chrome bumper
    m.span("Grille", "Box", xf, xf + 2, yb - 30, yb - 2, -34, 34, color=DARK, finish=GRILLE)
    for i, y in enumerate((yb - 26, yb - 16, yb - 6)):
        m.span(f"Grille Bar {i + 1}", "Box", xf + 2, xf + 4, y - 2.5, y + 2.5, -34, 34, color=CHROME)
    m.span("Grille Surround", "Box", xf + 2, xf + 3, yb - 32, yb, -36, 36, color=CHROME)
    m.pair("Headlight", "Box", xf, xf + 1.5, yb - 28, yb - 6, 37, 60, color=WHITE, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 8, ys - 4, ys + 12, -(hw + 1), hw + 1, color=CHROME)
    m.span("Rear Bumper", "Box", xr - 8, xr, ys - 4, ys + 10, -(hw + 1), hw + 1, color=CHROME)
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 30, yb - 2, hw - s + 2, hw - 2, color=RED, finish=LIGHT)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 12, hw + 5), (6, 14, 10), color=BLACK)
    m.pair("Running Board", "Box", cab_back + 4, axf - R - 6, ys - 6, ys - 2, hw - 4, hw + 6, color=BLACK)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 4, axr, 36, 0, ys + 20, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, [("Front Door", -14, axf - R - ARCH), ("Rear Door", cab_back, -14)], yb - 10, hw)
    wipers(m, xa, yb + 3, hw - 8)
    hz = (W - 10) / 2
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=(cab_back - 1, 59, yr, hz + 1), dice=(58 - 7, yr - 4), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 10, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"], radiator_cover=["Grille"])
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall",
                                      "Left Running Board", "Right Running Board"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door",
                             "Left Bed Rail Cap": "Left Bed Side", "Right Bed Rail Cap": "Right Bed Side"})


def ford_econoline():
    m = Model("2003 Ford E-150 Van")
    L, W = 344, 129
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 111, -114, 23.5, 15
    ys, yh, yb, yr = G + 22, G + 74, G + 82, G + 133
    s = tw + 4
    hw = W / 2
    xa = axf - R - ARCH       # windshield base / end of the short hood
    xb = 30                   # B pillar: the cargo box starts here
    m.span("Engine Bay", "Box", xa, axf + R + ARCH, ys, yh, -(hw - s), hw - s, paint=True)
    m.span("Body", "Box", axr - R - 2, xa, ys, yb, -(hw - s), hw - s, paint=True)
    m.span("Front End", "Box", axf + R + ARCH, xf, ys, yh, -hw, hw, paint=True, edge=6, smooth=True)
    m.span("Rear End", "Box", xr, axr - R - ARCH, ys, yb, -hw, hw, paint=True, edge=4, smooth=True)
    arch_panel(m, "Front Fender", xa, axf + R + ARCH, ys, yh, axf, R, hw - s, hw)
    arch_panel(m, "Rear Quarter Panel", axr - R - ARCH, axr + R + ARCH, ys, yb, axr, R, hw - s, hw)
    m.pair("Front Door", "Box", xb, xa, ys, yb, hw - s, hw, paint=True)
    m.pair("Side Panel", "Box", axr + R + ARCH, xb, ys, yb, hw - s, hw, paint=True)
    m.span("Hood", "Box", xa, xf, yh, yh + 3, -(hw - 2), hw - 2, paint=True)
    m.span("Cowl", "Box", xa - 4, xa + 6, yh, yb, -(hw - 2), hw - 2, color=BLACK, finish=GRILLE)
    z = hw - s / 2
    m.wheels(axf, axr, z, 2 * R, tw)
    # the tall cargo box behind the cab, glass only in the cab
    top = yr - 4
    m.span("Cargo Box", "Box", xr, xb - 2.5, yb, top, -hw, hw, paint=True)
    m.span("Windshield", "Wedge", xa - 42, xa, yb, top, -(hw - 3), hw - 3, color=GLASS, finish=GLASSF)
    m.span("Side Windows", "Box", xb - 2.5, xa - 42, yb, top, -(hw - 3), hw - 3, color=GLASS, finish=GLASSF)
    m.span("Roof", "Box", xr, xa - 41, top, yr, -(hw - 1), hw - 1, paint=True)
    slope_bar(m, "A Pillar", xa - 42, top, xa, yb, hw - 3, paint=True)
    m.pair("B Pillar", "Box", xb - 5, xb, yb, top, hw - 4, hw, paint=True)
    m.span("Right Cargo Door", "Box", -40, xb - 7, ys + 4, top - 6, -(hw + 1), -hw, paint=True)
    m.span("Right Cargo Door Handle", "Box", xb - 16, xb - 10, yb - 6, yb - 3, -(hw + 2), -(hw + 1), color=BLACK)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Rear Door", "Box", xr - 1, xr, ys + 4, top - 4, *sorted((sz * 0.5, sz * (hw - 3))), paint=True)
        m.span(f"{side} Rear Door Window", "Box", xr - 2, xr - 1, yb + 6, top - 14, *sorted((sz * 5, sz * (hw - 9))), color=GLASS, finish=GLASSF)
    # front: dark grille, square lamps, grey bumpers
    m.span("Grille", "Box", xf, xf + 1.5, yh - 22, yh - 5, -30, 30, color=DARK, finish=GRILLE)
    m.add("Grille Badge", "Round", (xf + 2, yh - 13.5, 0), (4, 1, 16), color=(0.15, 0.25, 0.70), rot=(0, 0, 90))
    m.pair("Headlight", "Box", xf, xf + 1.5, yh - 20, yh - 7, 32, 54, color=WHITE, finish=LIGHT)
    m.pair("Turn Signal", "Box", xf, xf + 1.5, yh - 20, yh - 7, 54, 62, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 7, ys - 4, ys + 10, -(hw + 1), hw + 1, color=GREY)
    m.span("Rear Bumper", "Box", xr - 7, xr, ys - 4, ys + 8, -(hw + 1), hw + 1, color=GREY)
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 26, yb + 10, hw - 7, hw - 1, color=RED, finish=LIGHT)
    m.pair_at("Mirror", "Box", (xa - 14, yb + 16, hw + 6), (5, 18, 10), color=BLACK)
    sc = engine_scale(ys, yh)
    d = m.drivetrain(axf - 10, ys + 2, axr, 40, 10, ys + 26, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, [("Front Door", xb, xa)], yb - 8, hw, color=BLACK)
    wipers(m, xa, yh + 3, hw - 8)

    def rear_door_bolts(mm, part):
        lo, hi = part_box(mm, part, [part])
        v = 0.92 if (lo[2] + hi[2]) > 0 else 0.08
        return face(lo, hi, 0, -1, [(0.2, v), (0.8, v)])
    g = dict(kind="van", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=(xr, xa - 41, yr, hw - 1), dice=(xa - 42 - 7, yr - 4), cb=(xa - 40 - 10, yr, hw - 10), side_pipes=True,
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
