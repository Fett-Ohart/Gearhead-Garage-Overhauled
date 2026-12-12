"""Batch 4 of the 2002-2010 cars (from the approved candidate list): 2008 Dodge Grand Caravan, 2006 Chevrolet HHR,
2005 Toyota Tacoma Double Cab, 2002 Volkswagen Jetta, 2002 Subaru Impreza WRX. Run: python3 -I cars_batch4.py <out dir>
Scale: 64 game units per metre; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402
from cars_batch3 import crosshair  # noqa: E402

GOLD = (0.80, 0.65, 0.22)
GUN = (0.20, 0.20, 0.22)


def grand_caravan():
    """2008 Dodge Grand Caravan: the square minivan. A short sloping nose with the crosshair grille, a long raked
    windshield, a long flat roof, upright slab sides with the sliding door's track line, a near-vertical
    liftgate with the tail lamps up the D pillars."""
    L, W = 329, 125
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 66, G + 112
    axf, axr, R = 101, -96, 22
    a0, a1 = axr + R + ARCH, axf - R - ARCH
    m, g, d, shl, parts, prof = two_box(
        "2008 Dodge Grand Caravan", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=88, xrf=36,
        xrr=xr + 7, xc=xr + 3, doors=[("Front Door", 18, a1), ("Sliding Door", -52, 18), ("Side Panel", a0, -52)],
        rwd=False, kind="van", eng_dx=6, cab_x=6, hood_rise=2.0, hood_crown=6, pillar=BLACK, seat_dy=22, seat_z=30,
        exhaust_z=34, mirror=(7, 10, 8), body_line=(yb - 10, yb - 8), b_pillars=[18, -52],
        belt_rise=2, nose_drop=12, hood_curve=1.3, tail_drop=0.5, nose_r=14, nose_flat=0.45, tail_r=6, tail_flat=0.75,
        lean=2.0, glass=dict(tumble=6, roof_arc=0.8, ws_bow=0.08, rw_bow=0.02, inset=3, c_thick=8, roof_crown=4))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    grp = crosshair(m, prof, 24, yt - 15, yt - 1, proud=1.2, bar=2.0)
    front(m, prof, "Grille Badge", -4, 4, yt - 10, yt - 6, proud=3.6, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 28, 56, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=9, paint=True)
    front(m, prof, "Front Lower Grille", -30, 30, ys + 2, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    # the sliding door's track along the quarter, behind the door
    zt = prof.side_z(yb - 4)
    m.pair("Slider Track", "Box", -78, -52, yb - 5, yb - 3, zt - 0.8, zt + 0.6, color=BLACK, rot=(-prof.lean, 0, 0))
    zh = prof.side_z(yb - 9)
    m.pair("Sliding Door Handle", "Box", 7, 15, yb - 10.2, yb - 7.8, zh - 0.3, zh + 1.3, color=CHROME, edge=0.6, steps=1,
           smooth=True)
    back(m, prof, "Tail Light", 50, 60, yb - 14, yb + 22, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -12, 12, yb - 10, yb - 6, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 18, front=False, depth=5, wrap=8, paint=True)
    g.update(spoiler="roof", rollbar=None, bolt_counts={"Liftgate": 2, "Left Side Panel": 0, "Right Side Panel": 0})
    return finish_car(m, g, d, shell=shl + ["Left Slider Track", "Right Slider Track", "Left Side Panel", "Right Side Panel",
                                            "Left Side Panel Line", "Right Side Panel Line"],
                      parts={**parts, **grp, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate",
                             "Left Sliding Door Handle": "Left Sliding Door", "Right Sliding Door Handle": "Right Sliding Door"})


def chevrolet_hhr():
    """2006 Chevrolet HHR: the retro panel-truck wagon (after the 1949 Suburban). A high belt under low chopped glass,
    pontoon fenders bulging out over all four wheels, a flat upright grille with the wide chrome bar and bowtie, an
    upright tailgate, a flat roof."""
    L, W = 286, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 72, G + 106
    axf, axr, R = 87, -81, 20.5
    a1 = axf - R - ARCH
    xa = 58
    m, g, d, shl, parts, prof = two_box(
        "2006 Chevrolet HHR", L=L, W=W, axf=axf, axr=axr, R=R, tw=13, ys=ys, yb=yb, yr=yr, xa=xa, xrf=22, xrr=xr + 8,
        xc=xr + 4, doors=[("Front Door", -16, a1), ("Rear Door", axr + R + ARCH, -16)], rwd=False, kind="car",
        eng_dx=4, cab_x=-4, hood_rise=2.0, hood_crown=8, hood_inset=2, pillar=BLACK, seat_dy=22, seat_z=24,
        belt_rise=1, nose_drop=7, hood_curve=1.5, tail_drop=1.5, nose_r=14, nose_flat=0.5, tail_r=7, tail_flat=0.72,
        lean=2.0, glass=dict(tumble=6, roof_arc=1.0, ws_bow=0.08, rw_bow=0.02, inset=3.5, c_thick=8, roof_crown=4))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the pontoon fenders: standing well out over the wheels, the front ones running on to the nose with the big round
    # headlamps in their fronts
    x_front = xf - 4
    pod = dict(z_in=hw - 12, z_out=hw + 7, y_low=ys + 8, thick=11, n=6, flat=0.5, fall=0.0012, paint=True)
    pod_fender(m, "Fender Pod", axf, R, prof, x_back=axf - R - 14, x_front=x_front, part="Front Fender", **pod)
    pod_fender(m, "Rear Fender Pod", axr, R, prof, x_back=axr - R - 16, x_front=axr + R + 12, part="Rear Quarter Panel",
               **pod)
    dx = x_front - axf  # the pod's front end (as pod_fender makes it)
    y_end_top = max(pod["y_low"] + pod["thick"], G + R + R + 3.5 + pod["thick"] - pod["fall"] * dx * dx) - pod["thick"] * 0.5
    zc = (pod["z_in"] + pod["z_out"]) / 2
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight", "Round", (x_front + 0.6, y_end_top - 6.5, sz * zc), (12, 2.4, 12),
              color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    front(m, prof, "Grille", -24, 24, yt - 17, yt - 2, proud=1.0, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Bar", -30, 30, yt - 12, yt - 7, proud=2.2, depth=2.6, pair=False, color=CHROME, n=8)
    front(m, prof, "Grille Bowtie", -5, 5, yt - 11.5, yt - 7.5, proud=3.0, depth=1.2, pair=False, color=GOLD, part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 17, depth=5, wrap=7, rnd=0.6, paint=True)
    front(m, prof, "Front Lower Grille", -24, 24, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    back(m, prof, "Tail Light", 36, 48, ytr - 20, ytr - 2, proud=1.0, n=2, color=RED, finish=LIGHT)
    back(m, prof, "Liftgate Handle", -12, 12, ytr - 10, ytr - 6, proud=1.6, depth=1.2, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 16, front=False, depth=4.5, wrap=7, rnd=0.6, paint=True)
    g.update(rollbar=None)
    return finish_car(m, g, d, shell=shl + ["Grille Bar"],
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Liftgate Handle": "Liftgate"})


def toyota_tacoma():
    """2005 Toyota Tacoma Double Cab 4x4: a mid-size pickup, the nose sloping down to a honeycomb grille between
    swept lamps, the bonnet scoop, bulging flares over big tyres, a four-door cab and a short bed."""
    m = Model("2005 Toyota Tacoma Double Cab")
    m.engine = "v6_modern"
    L, W = 338, 121
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 111, -97, 24.5, 16
    ys, yb, yr = G + 28, G + 80, G + 114
    s = tw + 4
    hw = W / 2
    cab_back, bed_front = -50, -52
    xa = 76
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=cab_back, nose_drop=10, hood_curve=1.3, nose_r=12,
                   nose_flat=0.5, tail_r=0, lean=2.0)
    z, doors, gh = truck_cab(m, prof=prof, axf=axf, axr=axr, R=R, tw=tw, cab_back=cab_back, bed_front=bed_front, xa=xa,
                             xrf=40, yr=yr, b_pillar=-6, rear_door=-6, lip=4.0, tumble=7, crown=6, hood_rise=2.5,
                             bed_floor=G + 58, tailgate_bottom=ys + 4)
    # the bonnet scoop (stock on the V6)
    xs_ = 112
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.4, 0), (24, 5, 26), paint=True, part="Hood", edge=2.0, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 12.2, ysc + 2.6, 0), (1, 2.8, 20), color=BLACK, finish=GRILLE, part="Hood")
    yt = prof.top(xf)
    front(m, prof, "Grille", -26, 26, yt - 18, yt - 2, proud=1.0, pair=False, color=GUN, finish=GRILLE)
    front(m, prof, "Grille Surround", -28, 28, yt - 3, yt - 0.5, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -6, 6, yt - 12, yt - 6, proud=2.4, depth=1.2, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 29, 54, yt - 13, yt - 1, proud=0.9, color=WHITE, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 6, ys + 12, depth=6, wrap=7, rnd=0.45, out=1.5, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys - 3, ys + 6, proud=6.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} Fender Flare", ax, R, G + 2 * R + 3, hw - s + 2, hw + 3.5, color=GUN)
    m.span("Rear Bumper", "Box", xr - 8, xr, ys - 4, ys + 9, -(hw + 1), hw + 1, color=CHROME, edge=3, steps=2, smooth=True)
    zt = prof.side_z(yb - 16)
    m.pair("Tail Light", "Box", xr - 1.5, xr + 0.5, yb - 30, yb - 2, hw - s + 2, zt - 1.2, color=RED, finish=LIGHT)
    m.span("Tailgate Handle", "Box", xr - 1, xr, yb - 6, yb - 3, -8, 8, color=BLACK, part="Tailgate")
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 10, yb + 8, zm + 4.0), (6, 12, 9), color=BLACK)
    sc = engine_scale(ys, yb)
    d = m.drivetrain(axf - 18, ys + 4, axr, 34, 4, ys + 18, 28, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, doors, yb - 10, prof.side_z(yb - 10) - 0.3, color=BLACK)
    wipers(m, xa, prof.top(xa) + 3, hw - 8)
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=gh["roof"], dice=(40 - 7, gh["under"](33) - 0.6), cb=(bed_front - 10, yb + 2, hw - s / 2), side_pipes=True,
             y_side_pipes=ys - 6, rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2),
             doors=["Left Front Door", "Right Front Door", "Left Rear Door", "Right Rear Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    return finish_car(m, g, d, shell=["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar",
                                      "Right B Pillar", "Left C Pillar", "Right C Pillar", "Bed Floor", "Frame", "Bed Front Wall",
                                      "Left Cab Corner", "Right Cab Corner", "Grille Surround"],
                      parts={"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door",
                             "Left Bed Rail Cap": "Left Bed Side", "Right Bed Rail Cap": "Right Bed Side",
                             "Front Lower Grille": "Front Bumper",
                             "Left Front Fender Flare*": "Left Front Fender", "Right Front Fender Flare*": "Right Front Fender",
                             "Left Rear Fender Flare*": "Left Bed Side", "Right Rear Fender Flare*": "Right Bed Side"})


def vw_jetta():
    """2002 Volkswagen Jetta (Mk4): a compact, crisp sedan. An arched domed roof and greenhouse, a short upright
    chrome-framed grille with the badge, twin round lamps behind clear lenses, round wheel arches, a tall short deck
    with wide tail lamps."""
    L, W = 280, 111
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 60, G + 93
    m, g, d, shl, parts, prof = sedan(
        "2002 Volkswagen Jetta", L=L, W=W, axf=84, axr=-77, R=19.5, tw=13, ys=ys, yb=yb, yr=yr, xa=68, xrf=22, xrr=-48,
        xc=-92, bx=-12, rwd=False, eng_dx=2, cab_x=-10, crown=6, body_line=(yb - 6, yb - 5),
        belt_rise=3, nose_drop=7, hood_curve=1.6, tail_drop=2, nose_r=10, nose_flat=0.55, tail_r=8, tail_flat=0.62,
        lean=3.0, glass=dict(tumble=10, roof_arc=4.0, ws_bow=0.16, rw_bow=0.18, inset=3, c_thick=9, roof_crown=6))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    front(m, prof, "Grille", -15, 15, yt - 11, yt - 1, proud=1.0, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Frame", -16, 16, yt - 1.8, yt, proud=1.8, depth=2, pair=False, color=CHROME)
    front(m, prof, "Grille Badge", -4, 4, yt - 9, yt - 2.5, proud=2.2, depth=1, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 17, 49, yt - 11, yt - 1, proud=0.9, color=(0.85, 0.88, 0.92), finish=LIGHT)
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, zz in enumerate((24, 39)):
            x, _ = prof.end_x(zz)
            m.add(f"{side} Headlamp {i + 1}", "Round", (x + 1.6, yt - 6, sz * zz), (8, 1, 8), color=WHITE, finish=LIGHT,
                  rot=(0, 0, 90), part="Headlights")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 18, depth=5, wrap=8, paint=True)
    front(m, prof, "Front Lower Grille", -26, 26, ys + 3, ys + 11, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    back(m, prof, "Tail Light", 20, 53, ytr - 13, ytr + 1, proud=0.9, color=RED, finish=LIGHT)
    back(m, prof, "Trunk Badge", -3.5, 3.5, ytr - 8, ytr - 2, proud=1.2, depth=1, pair=False, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, paint=True)
    zm = prof.side_z(ys + 18)
    m.pair("Side Molding", "Box", -50, 60, ys + 16, ys + 20, zm - 0.3, zm + 1.0, color=BLACK, rot=(-prof.lean, 0, 0))
    return finish_car(m, g, d, shell=shl + ["Grille Frame", "Trunk Badge", "Left Side Molding", "Right Side Molding"],
                      parts={**parts, "Front Lower Grille": "Front Bumper"})


def subaru_wrx():
    """2002 Subaru Impreza WRX sedan (the bug-eye): a small rally sedan, round headlamps in a rounded nose, the big
    stock bonnet scoop, a tall boot wing, gold wheels, fog lamps in the bumper's corners."""
    L, W = 285, 111
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 58, G + 92
    m, g, d, shl, parts, prof = sedan(
        "2002 Subaru Impreza WRX", L=L, W=W, axf=84, axr=-77, R=20, tw=14, ys=ys, yb=yb, yr=yr, xa=72, xrf=20, xrr=-50,
        xc=-94, bx=-14, rwd=True, eng_dx=-6, cab_x=-12, crown=6, body_line=(yb - 8, yb - 6), exhaust_z=28,
        belt_rise=3, nose_drop=9, hood_curve=1.4, tail_drop=2, nose_r=14, nose_flat=0.45, tail_r=9, tail_flat=0.58,
        lean=3.0, glass=dict(tumble=9, roof_arc=3.0, ws_bow=0.14, rw_bow=0.16, inset=3, c_thick=8, roof_crown=5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    for p in m.pieces:  # gold wheels
        if p["shape"] == "Wheel" and p["name"].endswith(" Wheel"):
            p["color"] = list(GOLD)
    # the big stock bonnet scoop
    xs_ = 104
    ysc = surface_y(m, ["Hood"], xs_, 0) - 0.4
    m.add("Bonnet Scoop", "Box", (xs_, ysc + 2.6, 0), (26, 5.4, 30), paint=True, part="Hood", edge=2.2, steps=2, smooth=True)
    m.add("Bonnet Scoop Mouth", "Box", (xs_ + 13.2, ysc + 2.8, 0), (1, 3.2, 24), color=BLACK, finish=GRILLE, part="Hood")
    # round bug-eye lamps, small grille between them
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(38)
        m.add(f"{side} Headlamp", "Round", (x - 0.5, yt - 7, sz * 38), (13, 3, 13), color=WHITE, finish=LIGHT, rot=(0, 0, 90),
              part="Headlights")
    front(m, prof, "Grille", -16, 16, yt - 9, yt - 2, proud=0.9, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Grille Badge", -4, 4, yt - 7, yt - 3.5, proud=1.6, depth=1, pair=False, color=CHROME, part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 19, depth=5, wrap=8, paint=True)
    front(m, prof, "Front Lower Grille", -22, 22, ys + 3, ys + 12, proud=5.6, depth=2, pair=False, color=BLACK, finish=GRILLE)
    for side, sz in (("Left", 1), ("Right", -1)):
        x, _ = prof.end_x(42)
        m.add(f"{side} Fog Light", "Round", (x + 5.2, ys + 8, sz * 42), (7, 1, 7), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    back(m, prof, "Tail Light", 22, 53, ytr - 11, ytr + 1, proud=0.9, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 17, front=False, depth=5, wrap=8, paint=True)
    # the tall boot wing (stock), standing on the lid
    xw = xr + 14
    yl = max(surface_y(m, ["Trunk Lid"], xw, hw - 16), surface_y(m, ["Trunk Lid"], xw, -(hw - 16))) - 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Boot Wing Post", "Box", (xw, yl + 5, sz * (hw - 16)), (7, 10, 3), paint=True, part="Trunk Lid",
              edge=1, steps=1, smooth=True)
    m.add("Boot Wing", "Box", (xw - 1, yl + 11, 0), (14, 2.5, 2 * hw - 18), paint=True, part="Trunk Lid", rot=(0, 0, -5),
          edge=1.1, steps=2, smooth=True)
    g.update(spoiler=None)
    return finish_car(m, g, d, shell=shl,
                      parts={**parts, "Front Lower Grille": "Front Bumper", "Left Fog Light": "Front Bumper",
                             "Right Fog Light": "Front Bumper"})


CARS = [("dodge_grand_caravan_2008", grand_caravan), ("chevrolet_hhr", chevrolet_hhr), ("toyota_tacoma_2005", toyota_tacoma),
        ("vw_jetta_2002", vw_jetta), ("subaru_wrx_2002", subaru_wrx)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
