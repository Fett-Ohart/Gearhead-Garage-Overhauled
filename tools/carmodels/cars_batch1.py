"""Batch 1 of the 2002-2010 cars (from the approved candidate list): Chrysler 300, Chevrolet Impala, Chevrolet
Silverado, Honda Civic, Chevrolet Cobalt. Run: python3 -I cars_batch1.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402

GOLD = (0.85, 0.68, 0.20)
SHELL = ["Body", "Front End", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar", "Right B Pillar",
         "Left C Pillar", "Right C Pillar"]


def sedan(name, *, L, W, axf, axr, R, tw, ys, yb, yr, xa, xrf, xrr, xc, bx, four_doors=True, rwd=True, eng_dx=-20,
          cab_x=-10, hood_rise=2, deck_rise=2, glass_inset=12, pillar=BLACK, side_pipes=False, spoiler="trunk"):
    """The shared sedan / coupe body: lower body with arches and doors, hood, trunk lid, greenhouse, drivetrain,
    mirrors, handles, wipers. Front and back details are each car's own. Returns (model, g, d, shell)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    a0, a1 = axr + R + ARCH, axf - R - ARCH
    if four_doors:
        doors = [("Front Door", bx, a1), ("Rear Door", a0, bx)]
    else:
        doors = [("Door", bx, a1)]
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, doors=doors)
    shell = list(SHELL)
    if not four_doors:  # the side behind a long coupe door, up to the rear arch
        m.pair("Quarter Skin", "Box", a0, bx, ys, yb, hw - tw - 4, hw, paint=True, edge=2, smooth=True)
        shell += ["Left Quarter Skin", "Right Quarter Skin"]
    m.wheels(axf, axr, z, 2 * R, tw)
    m.span("Hood", "Box", xa, xf - 1, yb, yb + hood_rise, -(hw - 1.5), hw - 1.5, paint=True)
    m.span("Trunk Lid", "Box", xr + 1, xc, yb, yb + deck_rise, -(hw - 1.5), hw - 1.5, paint=True)
    greenhouse(m, xa=xa, xrf=xrf, xrr=xrr, xc=xc, yb=yb, yr=yr, Wc=W - glass_inset, b_pillars=[bx] if four_doors else [],
               pillar_color=pillar)
    m.pair_at("Mirror", "Box", (xa - 8, yb + 6, hw + 3), (9, 7, 6), color=BLACK if pillar == BLACK else GREY, paint=pillar != BLACK)
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf + eng_dx, ys + 2, axr, 32, cab_x, ys + 18, 26, rwd=rwd, scale=s, x_tail=xr)
    door_handles(m, doors, yb - 7, hw)
    wipers(m, xa, yb + hood_rise, hw - 8)
    hz = (W - glass_inset) / 2
    door_parts = [f"{sd} {n}" for n, _, _ in doors for sd in ("Left", "Right")]
    front_door = "Front Door" if four_doors else "Door"
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=(xrr - 1, xrf + 1, yr, hz + 1), dice=(xrf - 7, yr - 4), cb=(xr + 12, yb + deck_rise, hw - 14),
             spoiler=spoiler, trunk="Trunk Lid", side_pipes=side_pipes, doors=door_parts,
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    parts = {"Left Mirror": f"Left {front_door}", "Right Mirror": f"Right {front_door}"}
    return m, g, d, shell, parts


def chrysler_300():
    """2005 Chrysler 300: tall flat sides, high belt line, low chopped glass, big upright grille."""
    L, W = 321, 120
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 66, G + 95
    m, g, d, shell, parts = sedan("2005 Chrysler 300", L=L, W=W, axf=99, axr=-96, R=23, tw=15, ys=ys, yb=yb, yr=yr,
                                  xa=66, xrf=24, xrr=-70, xc=-104, bx=-12, rwd=True, eng_dx=-20, side_pipes=True,
                                  glass_inset=14)
    hw = W / 2
    # the upright egg-crate grille in a thick chrome frame, rectangular headlights wide of it
    m.span("Grille", "Box", xf, xf + 2, ys + 18, yb - 2, -25, 25, color=(0.16, 0.16, 0.18), finish=GRILLE)
    m.span("Grille Frame Top", "Box", xf + 1.5, xf + 3.5, yb - 4, yb, -27, 27, color=CHROME)
    m.span("Grille Frame Bottom", "Box", xf + 1.5, xf + 3.5, ys + 16, ys + 19, -27, 27, color=CHROME)
    m.pair("Grille Frame Side", "Box", xf + 1.5, xf + 3.5, ys + 16, yb, 24, 27, color=CHROME)
    for i, zz in enumerate((-12.5, 0, 12.5)):
        m.span(f"Grille Bar {i + 1}", "Box", xf + 2, xf + 3, ys + 19, yb - 4, zz - 0.8, zz + 0.8, color=CHROME)
    m.add("Grille Badge", "Box", (xf + 3.6, yb - 1, 0), (1, 3, 14), color=CHROME, part="Grille")
    m.pair("Headlight", "Box", xf - 1, xf + 1.5, yb - 15, yb - 3, 29, 54, color=WHITE, finish=LIGHT)
    m.pair("Turn Signal", "Box", xf - 3, xf + 1, yb - 15, yb - 9, 54, 58.5, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 5, ys, ys + 16, -(hw - 2), hw - 2, paint=True)
    m.span("Front Lower Grille", "Box", xf + 5, xf + 6, ys + 3, ys + 11, -24, 24, color=BLACK, finish=GRILLE)
    m.pair("Fog Light", "Box", xf + 4.5, xf + 6, ys + 4, ys + 10, 36, 46, color=WHITE, finish=LIGHT)
    # back: tall tail lamps at the corners, chrome strip across the trunk, dual chrome tips
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 18, yb + 1, 36, 58, color=RED, finish=LIGHT)
    m.span("Trunk Chrome", "Box", xr - 1.6, xr, yb - 8, yb - 5, -36, 36, color=CHROME)
    m.span("Rear Bumper", "Box", xr - 5, xr, ys, ys + 16, -(hw - 2), hw - 2, paint=True)
    m.span("Rear Bumper Strip", "Box", xr - 6, xr - 5, ys + 7, ys + 10, -(hw - 6), hw - 6, color=BLACK)
    m.pair("Side Molding", "Box", -78, 76, ys + 14, ys + 17, hw - 0.2, hw + 1, color=CHROME)
    g["cb"] = (xr + 12, yb + 2, hw - 14)
    return finish_car(m, g, d, shell=shell + ["Left Side Molding", "Right Side Molding", "Trunk Chrome"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper", "Rear Bumper Strip": "Rear Bumper",
                             "Left Grille Frame Side": "Grille", "Right Grille Frame Side": "Grille"})


def chevrolet_impala():
    """2006 Chevrolet Impala: long plain sedan, front drive, split grille with the bowtie bar, tall trunk."""
    L, W = 326, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 60, G + 95
    m, g, d, shell, parts = sedan("2006 Chevrolet Impala", L=L, W=W, axf=95, axr=-85, R=21.5, tw=14, ys=ys, yb=yb, yr=yr,
                                  xa=72, xrf=28, xrr=-62, xc=-102, bx=-14, rwd=False, eng_dx=0, deck_rise=4)
    hw = W / 2
    # body-colour bar with the gold bowtie between an upper and a lower grille, wide headlights
    m.span("Grille", "Box", xf, xf + 1.5, yb - 9, yb - 2, -24, 24, color=BLACK, finish=GRILLE)
    m.span("Grille Bar", "Box", xf, xf + 2.5, yb - 14, yb - 9, -30, 30, paint=True)
    m.add("Grille Bowtie", "Box", (xf + 2.8, yb - 11.5, 0), (1, 4, 11), color=GOLD, part="Grille")
    m.span("Grille Lower", "Box", xf, xf + 1.5, ys + 17, yb - 14, -26, 26, color=BLACK, finish=GRILLE, part="Grille")
    m.pair("Headlight", "Box", xf - 3, xf + 1, yb - 13, yb - 2, 30, 56, color=WHITE, finish=LIGHT)
    m.pair("Turn Signal", "Box", xf - 7, xf - 2, yb - 13, yb - 7, 55, 58.2, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 5, ys, ys + 17, -(hw - 2), hw - 2, paint=True)
    m.span("Front Air Dam", "Box", xf + 3, xf + 5.5, ys + 2, ys + 9, -30, 30, color=BLACK, finish=GRILLE)
    # back: wide tail lights with round lamps inside, plate recess between
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 12, yb + 3, 26, 57, color=RED, finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Tail Lamp Ring", "Round", (xr - 1.8, yb - 4.5, sz * 44), (9, 1, 9), color=(0.95, 0.25, 0.20), finish=LIGHT,
              rot=(0, 0, 90), part="Tail Lights")
    m.span("License Recess", "Box", xr - 1.2, xr, yb - 12, yb - 2, -14, 14, color=DARK)
    m.span("Rear Bumper", "Box", xr - 5, xr, ys, ys + 17, -(hw - 2), hw - 2, paint=True)
    m.pair("Side Molding", "Box", -62, 72, ys + 15, ys + 18, hw - 0.2, hw + 1, color=BLACK)
    return finish_car(m, g, d, shell=shell + ["Left Side Molding", "Right Side Molding", "License Recess", "Grille Bar"],
                      parts={**parts, "Front Air Dam": "Front Bumper"})


def chevrolet_silverado():
    """2007 Chevrolet Silverado 1500 regular cab, standard bed: square body, big chrome bowtie grille, stacked lamps."""
    m = Model("2007 Chevrolet Silverado")
    L, W = 334, 130
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 109, -84, 25, 16
    ys, yb, yr = G + 26, G + 84, G + 120
    s = tw + 4
    hw = W / 2
    cab_back = -36
    bed_front = -38
    a1 = axf - R - ARCH
    m.span("Cab Floor", "Box", cab_back, axf + R + ARCH, ys, yb, -(hw - s), hw - s, paint=True)
    m.span("Front End", "Box", axf + R + ARCH, xf, ys, yb, -hw, hw, paint=True, edge=6, smooth=True)
    arch_panel(m, "Front Fender", axf - R - ARCH, axf + R + ARCH, ys, yb, axf, R, hw - s, hw)
    m.pair("Door", "Box", cab_back + 2, a1, ys, yb, hw - s, hw, paint=True, edge=2, smooth=True)
    m.pair("Cab Corner", "Box", cab_back, cab_back + 2, ys, yb, hw - s, hw, paint=True)
    xa = 84
    m.span("Hood", "Box", xa, xf, yb, yb + 3, -(hw - 1), hw - 1, paint=True)
    greenhouse(m, xa=xa, xrf=52, xrr=cab_back, xc=cab_back - 1, yb=yb, yr=yr, Wc=W - 10, pillar_color=BLACK)
    # the bed
    m.span("Bed Floor", "Box", xr + 4, bed_front, G + 56, G + 60, -(hw - s), hw - s, color=DARK)
    m.span("Frame", "Box", xr + 10, bed_front, ys, G + 56, -(hw - s - 6), hw - s - 6, color=BLACK)
    m.span("Bed Front Wall", "Box", bed_front - 3, bed_front, G + 60, yb, -(hw - s), hw - s, paint=True)
    arch_panel(m, "Bed Side", xr, bed_front, ys, yb, axr, R, hw - s, hw)
    m.span("Tailgate", "Box", xr, xr + 4, ys + 6, yb, -(hw - s), hw - s, paint=True)
    m.add("Tailgate Bowtie", "Box", (xr - 0.6, yb - 10, 0), (1, 4, 12), color=GOLD, part="Tailgate")
    m.span("Tailgate Handle", "Box", xr - 1, xr, yb - 4, yb - 1.5, -8, 8, color=BLACK, part="Tailgate")
    m.pair("Bed Rail Cap", "Box", xr, bed_front, yb, yb + 2, hw - s, hw, color=BLACK)
    z = hw - s / 2
    m.wheels(axf, axr, z, 2 * R, tw)
    # front: chrome grille with the wide bar and gold bowtie, headlights stacked high and low
    m.span("Grille", "Box", xf, xf + 2, yb - 28, yb - 3, -34, 34, color=(0.14, 0.14, 0.15), finish=GRILLE)
    m.span("Grille Bar", "Box", xf + 2, xf + 4, yb - 18, yb - 11, -40, 40, color=CHROME)
    m.span("Grille Surround", "Box", xf + 1.5, xf + 3, yb - 30, yb - 1, -36, 36, color=CHROME)
    m.add("Grille Bowtie", "Box", (xf + 4.5, yb - 14.5, 0), (1, 6, 16), color=GOLD, part="Grille")
    m.pair("Headlight", "Box", xf, xf + 1.5, yb - 14, yb - 3, 38, 61, color=WHITE, finish=LIGHT)
    m.pair("Lower Lamp", "Box", xf, xf + 1.5, yb - 27, yb - 17, 40, 61, color=(0.95, 0.85, 0.6), finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 8, ys - 6, ys + 12, -(hw + 1), hw + 1, color=CHROME)
    m.span("Front Valance", "Box", xf - 6, xf + 2, ys - 9, ys - 4, -(hw - 6), hw - 6, color=BLACK)
    m.span("Rear Bumper", "Box", xr - 8, xr, ys - 4, ys + 8, -(hw + 1), hw + 1, color=CHROME)
    m.span("Rear Step", "Box", xr - 9, xr - 7, ys + 3, ys + 8, -18, 18, color=BLACK)
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 32, yb - 2, hw - s + 2, hw - 2, color=RED, finish=LIGHT)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 12, hw + 5), (6, 15, 11), color=BLACK)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 16, ys + 4, axr, 36, 0, ys + 20, 30, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, [("Door", cab_back + 2, a1)], yb - 10, hw, color=BLACK)
    wipers(m, xa, yb + 3, hw - 8)
    hz = (W - 10) / 2
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=(cab_back - 1, 53, yr, hz + 1), dice=(52 - 7, yr - 4), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 3, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Door", "Right Door"], bolted_panels=["Left Front Fender", "Right Front Fender", "Left Bed Side", "Right Bed Side"],
             bolt_counts={"Left Bed Side": 0, "Right Bed Side": 0})
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left C Pillar",
                                      "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall", "Left Cab Corner",
                                      "Right Cab Corner", "Front Valance", "Grille Bar", "Grille Surround"],
                      parts={"Left Mirror": "Left Door", "Right Mirror": "Right Door", "Left Bed Rail Cap": "Left Bed Side",
                             "Right Bed Rail Cap": "Right Bed Side", "Left Lower Lamp": "Headlights", "Right Lower Lamp": "Headlights",
                             "Rear Step": "Rear Bumper"})


def honda_civic():
    """2006 Honda Civic sedan: compact, very fast windshield reaching far forward, short hood, high short deck."""
    L, W = 288, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 55, G + 92
    m, g, d, shell, parts = sedan("2006 Honda Civic", L=L, W=W, axf=85, axr=-88, R=19.5, tw=13, ys=ys, yb=yb, yr=yr,
                                  xa=80, xrf=22, xrr=-52, xc=-96, bx=-14, rwd=False, eng_dx=4, deck_rise=5, glass_inset=12,
                                  cab_x=-14)
    hw = W / 2
    # thin black grille between swept headlights, big lower opening in the bumper
    m.span("Grille", "Box", xf - 1, xf + 1, yb - 8, yb - 1, -20, 20, color=BLACK, finish=GRILLE)
    m.add("Grille Badge", "Box", (xf + 1.3, yb - 4.5, 0), (1, 4, 6), color=CHROME, part="Grille")
    m.pair("Headlight", "Box", xf - 6, xf, yb - 9, yb - 1, 20, 52, color=WHITE, finish=LIGHT)
    m.pair("Turn Signal", "Box", xf - 12, xf - 5, yb - 8, yb - 3, 50, 55.4, color=AMBER, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 5, ys, ys + 22, -(hw - 2), hw - 2, paint=True)
    m.span("Front Lower Grille", "Box", xf + 5, xf + 6, ys + 4, ys + 15, -26, 26, color=BLACK, finish=GRILLE)
    # back: tail lights wrapping onto the trunk lid, short high deck
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 8, yb + 5, 22, 54, color=RED, finish=LIGHT)
    m.span("Trunk Garnish", "Box", xr - 1.6, xr, yb - 6, yb - 2, -22, 22, color=CHROME)
    m.span("Rear Bumper", "Box", xr - 5, xr, ys, ys + 20, -(hw - 2), hw - 2, paint=True)
    m.span("Rear Reflector Strip", "Box", xr - 6, xr - 4.8, ys + 6, ys + 8, -36, 36, color=(0.55, 0.08, 0.06), finish=LIGHT)
    return finish_car(m, g, d, shell=shell + ["Trunk Garnish"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Rear Reflector Strip": "Rear Bumper"})


def chevrolet_cobalt():
    """2005 Chevrolet Cobalt coupe: small front-drive two-door, long doors, split grille with the bowtie bar."""
    L, W = 293, 110
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 56, G + 90
    m, g, d, shell, parts = sedan("2005 Chevrolet Cobalt Coupe", L=L, W=W, axf=88, axr=-80, R=20, tw=13, ys=ys, yb=yb, yr=yr,
                                  xa=70, xrf=24, xrr=-48, xc=-100, bx=-20, four_doors=False, rwd=False, eng_dx=0,
                                  deck_rise=3, glass_inset=12, cab_x=-8)
    hw = W / 2
    m.span("Grille", "Box", xf, xf + 1.5, yb - 8, yb - 2, -22, 22, color=BLACK, finish=GRILLE)
    m.span("Grille Bar", "Box", xf, xf + 2.5, yb - 13, yb - 8, -28, 28, paint=True)
    m.add("Grille Bowtie", "Box", (xf + 2.8, yb - 10.5, 0), (1, 4, 10), color=GOLD, part="Grille")
    m.span("Grille Lower", "Box", xf, xf + 1.5, ys + 16, yb - 13, -24, 24, color=BLACK, finish=GRILLE, part="Grille")
    m.pair("Headlight", "Box", xf - 3, xf + 1, yb - 12, yb - 2, 28, 52, color=WHITE, finish=LIGHT)
    m.span("Front Bumper", "Box", xf, xf + 5, ys, ys + 16, -(hw - 2), hw - 2, paint=True)
    m.pair_at("Fog Light", "Round", (xf + 5.2, ys + 7, 40), (6, 1, 6), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    # back: pairs of round lamps in each tail light
    m.pair("Tail Light", "Box", xr - 1.5, xr, yb - 12, yb + 2, 24, 53, color=(0.45, 0.07, 0.06), finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((32, 45)):
            m.add(f"{side} Tail Lamp {i + 1}", "Round", (xr - 1.8, yb - 5, sz * zz), (9, 1, 9), color=RED, finish=LIGHT,
                  rot=(0, 0, 90), part="Tail Lights")
    m.span("Rear Bumper", "Box", xr - 5, xr, ys, ys + 16, -(hw - 2), hw - 2, paint=True)
    m.span("Rear Diffuser", "Box", xr - 5.5, xr - 2, ys - 1, ys + 3, -30, 30, color=BLACK)
    return finish_car(m, g, d, shell=shell + ["Grille Bar"],
                      parts={**parts, "Left Fog Light": "Front Bumper", "Right Fog Light": "Front Bumper",
                             "Rear Diffuser": "Rear Bumper"})


CARS = [("chrysler_300", chrysler_300), ("chevrolet_impala", chevrolet_impala), ("chevrolet_silverado", chevrolet_silverado),
        ("honda_civic", honda_civic), ("chevrolet_cobalt", chevrolet_cobalt)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
