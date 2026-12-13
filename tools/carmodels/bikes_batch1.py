"""Bike batch 1 (pilots, one per engine type): Harley-Davidson Shovelhead Super Glide (V-twin cruiser), Honda CB750
Four (air-cooled inline-four), Kawasaki Ninja 250R (sport, liquid-cooled parallel twin), Yamaha DT250 (two-stroke
trail bike). Real sizes. Run: python3 -I bikes_batch1.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikekit import *  # noqa: E402,F401,F403
from bikekit import BikeModel, shape, frame, fix, wheel, brakes, fork, swingarm, twin_shocks, mono_shock, chain, pegs, \
    floorboards, kickstand, bars, master_cylinder, headlight, mirrors, tail, tank, seat, fender, side_covers, engine_vtwin, \
    engine_inline4, engine_single2t, add_rules, common_deps, parts_list, fork_point, lerp, PAINT, ALLOY, SILVER, TIRE  # noqa: E402
from parts import G, BLACK, DARK, GRAY, CHROME, WHITE, RED, GLASS, ENGINE, BODY, GEAR, GLASSF, LIGHT, part_box  # noqa: E402


def tally(m):
    stock = [p for p, r in m.rules.items() if not r["custom"]]
    custom = [p for p, r in m.rules.items() if r["custom"]]
    return (len(stock), sum(len(m.rules[p]["bolts"]) for p in stock), len(custom), sum(len(m.rules[p]["bolts"]) for p in custom))


def running_gear(m, s, *, shocks="twin", chain_cover=False, rear_pegs=False):
    frame(m, s)
    wheel(m, s, "Front")
    wheel(m, s, "Rear")
    brakes(m, s)
    fork(m, s)
    swingarm(m, s)
    (twin_shocks if shocks == "twin" else mono_shock)(m, s)
    chain(m, s, cover=chain_cover)
    pegs(m, s, rear=rear_pegs)
    kickstand(m, s)


def shovelhead():
    """1974 Harley-Davidson FX Super Glide (Shovelhead): 1200 cc 45-degree twin, wire wheels 19/16 in., fat bob
    tank, kick and electric start, floorboards, twin shorty mufflers on the right. Wheelbase 1.59 m."""
    s = shape(axf=52, axr=-50, Rf=21.4, Rr=21.5, wf=6, wr=9, head=(31, G + 73), rake=30, seat=(-28, G + 57),
              pivot=(-14, G + 24), crank=(2, G + 26), spokes=(40, 40), front_brake="disc", rear_brake="disc",
              tank="fatbob", fenders="valanced", bars="pullback", chrome_oil=True)
    m = BikeModel("1974 Harley-Davidson Super Glide", "vtwin")
    running_gear(m, s, rear_pegs=False)
    # passenger pegs are the Footpegs part on a bike with floorboards: move them back
    for p in m.pieces:
        if p.get("part") == "Footpegs":
            p["pos"][0] -= 30
            p["pos"][1] += 8
    floorboards(m, s)
    heads = engine_vtwin(m, s)
    # exhaust: both heads down the right side to two stacked shorty mufflers
    f, r = heads["Front "], heads["Rear "]
    m.tube("Front Header Pipe", [(f[0] + 4, f[1] - 2, -6), (f[0] + 7, f[1] - 10, -11), (s["crank"][0] + 4, G + 12, -12), (-34, G + 12, -12)],
           3.4, CHROME, region=ENGINE, part="Exhaust Headers")
    m.tube("Rear Header Pipe", [(r[0] - 3, r[1] - 2, -7), (r[0] - 5, r[1] - 8, -12), (-20, G + 20, -12.5), (-34, G + 19, -12.5)],
           3.4, CHROME, region=ENGINE, part="Exhaust Headers")
    m.add("Lower Muffler", "Round", (-46, G + 12, -12.5), (5.6, 26, 5.6), CHROME, region=ENGINE, rot=(0, 0, 92), smooth=True,
          part="Mufflers")
    m.add("Upper Muffler", "Round", (-46, G + 19, -13), (5.6, 26, 5.6), CHROME, region=ENGINE, rot=(0, 0, 92), smooth=True,
          part="Mufflers")
    tank(m, s)
    seat(m, s)
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 10, 20, 150)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 13, 5, 178)
    for side, z in (("Left", 1), ("Right", -1)):  # fender struts, part of the rear fender
        m.tube(f"{side} Fender Strut", [(s["axr"] + 2, s["yr"] + 4, z * 7.5), (s["axr"] - 6, s["yr"] + 20, z * 7.5)], 1.6, CHROME,
               region=BODY, part="Rear Fender")
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    headlight(m, s)
    mirrors(m, s, grips)
    tail(m, s, s["axr"] - 20, s["yr"] + 18)
    # ---- upgrades (cruisers and choppers list) ----
    m.tube("Drag Pipe Upper", [(f[0] + 4, f[1] - 2, -6), (f[0] + 8, f[1] - 9, -11), (-20, G + 24, -12), (-66, G + 24, -12)], 3.6,
           BLACK, region=ENGINE, part="Drag Pipes")
    m.tube("Drag Pipe Lower", [(r[0] - 3, r[1] - 2, -7), (r[0] - 6, r[1] - 10, -12.5), (-20, G + 16, -12.5), (-64, G + 16, -12.5)],
           3.6, BLACK, region=ENGINE, part="Drag Pipes")
    for nm, y in (("Lower", 12), ("Upper", 19)):
        m.add(f"Fishtail {nm}", "Round", (-48, G + y, -12.5), (5.2, 30, 5.2), CHROME, region=ENGINE, rot=(0, 0, 90), smooth=True,
              part="Fishtail Mufflers")
        m.add(f"Fishtail {nm} Tip", "Ball", (-64, G + y, -12.5), (6, 7.5, 2.2), CHROME, region=ENGINE, smooth=True,
              part="Fishtail Mufflers")
    bars(m, s, style="ape", part="Ape Hangers")
    seat(m, s, style="solo", name="Solo Seat Pad", part="Solo Seat")
    sx, sy = s["seat"]
    m.tube("Sissy Bar Hoop", [(s["axr"] - 2, sy - 2, 7), (s["axr"] - 6, sy + 26, 6), (s["axr"] - 7, sy + 30, 0),
                              (s["axr"] - 6, sy + 26, -6), (s["axr"] - 2, sy - 2, -7)], 1.8, CHROME, region=BODY, part="Sissy Bar")
    m.add("Sissy Bar Pad", "Box", (s["axr"] - 4, sy + 18, 0), (2.5, 10, 9), BLACK, region=BODY, edge=1, part="Sissy Bar")
    for side, z in (("Left", 1), ("Right", -1)):
        m.shell(f"{side} Saddlebag", (s["axr"] + 2, s["yr"] + 12, z * 12), [(-12, -8, 6, 3.5, 3.5, 0.8), (0, -9, 7, 4, 4, 0.8),
                                                                             (12, -8, 6, 3.5, 3.5, 0.8)], color=BLACK,
                region=BODY, part="Saddlebags")
    tx, ty = fork_point(s, 1.0)
    m.add("Windshield Glass", "Box", (tx + 2, ty + 18, 0), (1.2, 24, 26), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 12),
          edge=1, part="Windshield")
    m.add("Chrome Primary", "Round", (s["crank"][0] - 13, s["crank"][1] - 1, 10.2), (31, 2.8, 14), CHROME, region=ENGINE,
          rot=(90, 0, 0), smooth=True, part="Chrome Primary Cover")
    for p in list(m.pieces):  # the stock primary cover is black on a Super Glide: the chrome one is the upgrade
        if p["name"] == "Primary Cover":
            p["color"] = list(DARK)
    wheel(m, s, "Front", tyre_part="Front Whitewall Tire", white=True, part="_ww_front")
    wheel(m, s, "Rear", tyre_part="Rear Whitewall Tire", white=True, part="_ww_rear")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_ww_front", "_ww_rear")]  # only the tires
    m.add("Performance Air Cleaner Body", "Ball", (s["crank"][0], s["crank"][1] + 21, -12), (16, 12, 4), CHROME, region=ENGINE,
          smooth=True, part="Performance Air Cleaner")
    custom = {"Drag Pipes", "Fishtail Mufflers", "Ape Hangers", "Solo Seat", "Sissy Bar", "Saddlebags", "Windshield",
              "Chrome Primary Cover", "Front Whitewall Tire", "Rear Whitewall Tire", "Performance Air Cleaner"}
    swaps = [(["Exhaust Headers", "Mufflers"], ["Drag Pipes"]), ("Mufflers", ["Fishtail Mufflers"]),
             ("Drag Pipes", ["Fishtail Mufflers"]), ("Handlebars", ["Ape Hangers"]), ("Seat", ["Solo Seat"]),
             ("Primary Cover", ["Chrome Primary Cover"]), ("Front Tire", ["Front Whitewall Tire"]),
             ("Rear Tire", ["Rear Whitewall Tire"]), ("Air Cleaner", ["Performance Air Cleaner"])]
    add_rules(m, swaps, common_deps(m) + [("Fishtail Mufflers", "attach", ["Exhaust Headers"])], custom)
    return m


def cb750():
    """1970 Honda CB750 Four: 736 cc air-cooled SOHC inline-four, four pipes and four mufflers, front disc and rear
    drum, wire wheels 19/18 in. Wheelbase 1.455 m."""
    s = shape(axf=48, axr=-45, Rf=21, Rr=21, wf=6, wr=7.5, head=(30, G + 75), rake=27, seat=(-26, G + 60),
              pivot=(-12, G + 26), crank=(5, G + 27), spokes=(36, 40), front_brake="disc", rear_brake="drum",
              tank="box", bars="flat")
    m = BikeModel("1970 Honda CB750 Four", "inline4")
    running_gear(m, s, chain_cover=True)
    (hx_, hy_), (ux, uy) = engine_inline4(m, s)
    ex, ey = s["crank"]
    for k, z in enumerate((-10.5, -4, 4, 10.5)):
        side = 1 if z > 0 else -1
        m.tube(f"Header {k + 1}", [(hx_ + 6, hy_ - 2, z), (hx_ + 11, hy_ - 12, z * 1.05), (ex + 14, G + 10, side * (9 + abs(z) * 0.2)),
                                   (ex - 8, G + 10 + (abs(z) < 6) * 6, side * (12.5 + (abs(z) < 6) * 0.5))], 2.6, CHROME,
               region=ENGINE, part="Exhaust Headers")
        lift = 6 if abs(z) < 6 else 0
        m.add(f"Muffler {k + 1}", "Round", (-30, G + 12 + lift + 2, side * 13), (5, 34, 5), CHROME, region=ENGINE,
              rot=(0, 0, 84), smooth=True, part="Mufflers")
    tank(m, s)
    seat(m, s)
    side_covers(m, s)
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 8.5, 30, 140, paint=False, color=CHROME)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 11, 15, 172, paint=False, color=CHROME)
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    headlight(m, s)
    mirrors(m, s, grips)
    tail(m, s, s["axr"] - 18, s["yr"] + 17)
    # ---- upgrades (naked, standard and cafe list) ----
    x, y = fork_point(s, 0.86)
    m.shell("Cafe Fairing Shell", (x + 9, y + 2, 0), [(-6, -9, 9, 11, 9, 0.7), (4, -9, 9, 11, 8, 0.7), (9, -6, 6, 7, 5, 0.8)],
            paint=True, region=BODY, part="Cafe Fairing")
    m.add("Cafe Fairing Screen", "Box", (x + 5, y + 13, 0), (1, 6, 16), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 30), edge=0.6,
          part="Cafe Fairing")
    clip = bars(m, s, style="clipon", part="Clip-ons")
    seat(m, s, style="cafe", name="Bum-Stop Seat Pad", part="Bum-Stop Seat")
    for side, z in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Rearset", [(ex - 16, ey + 2, z * 9), (ex - 16, ey + 2, z * 16)], 2.0, ALLOY, part="Rearsets")
        m.add(f"{side} Rearset Bracket", "Box", (ex - 14, ey + 6, z * 9), (8, 10, 1), ALLOY, region=GEAR, edge=0.8, part="Rearsets")
    for k, z in enumerate((-13, 13)):
        side = 1 if z > 0 else -1
        for j, lift in enumerate((0, 6)):
            m.add(f"Megaphone {k * 2 + j + 1}", "Round", (-32, G + 14 + lift, side * 13), (6, 36, 4.6), CHROME, region=ENGINE,
                  rot=(0, 0, 86), smooth=True, part="Megaphone Mufflers")
    m.tube("Four Into One Collector", [(hx_ + 6, hy_ - 2, 0), (hx_ + 11, hy_ - 12, 0), (ex + 12, G + 9, 0), (ex - 6, G + 9, -6),
                                       (-18, G + 12, -12)], 3.8, CHROME, region=ENGINE, part="4-into-1 Exhaust")
    for k, z in enumerate((-10.5, -4, 4, 10.5)):
        m.tube(f"Four Into One Pipe {k + 1}", [(hx_ + 6, hy_ - 2, z), (hx_ + 11, hy_ - 10, z * 0.7), (ex + 14, G + 12, z * 0.2)], 2.4,
               CHROME, region=ENGINE, part="4-into-1 Exhaust")
    m.add("Four Into One Muffler", "Round", (-36, G + 16, -12.5), (6.5, 30, 6.5), CHROME, region=ENGINE, rot=(0, 0, 80),
          smooth=True, part="4-into-1 Exhaust")
    for side, e in zip(("Left", "Right"), (clip, clip)):
        z = abs(e[2]) * (1 if side == "Left" else -1)
        m.add(f"{side} Bar-End Mirror", "Round", (e[0] - 2, e[1] + 1, z + (4 if z > 0 else -4)), (4.5, 1.2, 4.5), CHROME,
              region=BODY, rot=(0, 90, 0), smooth=True, part="Bar-End Mirrors")
    for side, z in (("Left", 1), ("Right", -1)):
        a, b = fork_point(s, 0.32), fork_point(s, 0.55)
        m.tube(f"{side} Fork Gaiter", [(a[0], a[1], z * (s["wf"] / 2 + 2.6)), (b[0], b[1], z * (s["wf"] / 2 + 2.6))], 4.6, BLACK,
               part="Fork Gaiters")
    custom = {"Cafe Fairing", "Clip-ons", "Bum-Stop Seat", "Rearsets", "Megaphone Mufflers", "4-into-1 Exhaust",
              "Bar-End Mirrors", "Fork Gaiters"}
    swaps = [("Handlebars", ["Clip-ons"]), ("Seat", ["Bum-Stop Seat"]), ("Footpegs", ["Rearsets"]),
             ("Mufflers", ["Megaphone Mufflers"]), (["Exhaust Headers", "Mufflers"], ["4-into-1 Exhaust"]),
             ("Megaphone Mufflers", ["4-into-1 Exhaust"]), ("Mirrors", ["Bar-End Mirrors"])]
    add_rules(m, swaps, common_deps(m) + [("Bar-End Mirrors", "attach", ["Clip-ons"]), ("Cafe Fairing", "attach", ["Headlight"])],
              custom)
    return m


def ninja250r():
    """2008 Kawasaki Ninja 250R: 249 cc liquid-cooled parallel twin, full fairing, 17 in. cast wheels (110/70, 130/70),
    discs front and rear, single shock, one muffler on the right. Wheelbase 1.40 m."""
    s = shape(axf=46, axr=-44, Rf=18.7, Rr=19.6, wf=7, wr=8.3, head=(30, G + 70), rake=26, seat=(-24, G + 57),
              pivot=(-12, G + 27), crank=(6, G + 25), wheels="cast", spokes=(5, 5), front_brake="disc", rear_brake="disc",
              frame="diamond", frame_color=DARK, tank="sport", seat_style="sport", bars="clipon")
    m = BikeModel("2008 Kawasaki Ninja 250R", "ptwin")
    running_gear(m, s, shocks="mono", rear_pegs=True)
    (hx_, hy_), _ = engine_inline4(m, s, liquid=True)
    ex, ey = s["crank"]
    m.tube("Header Pipes", [(hx_ + 6, hy_ - 4, 0), (hx_ + 10, hy_ - 14, 0), (ex + 8, G + 7, -2), (ex - 14, G + 8, -6),
                            (-20, G + 14, -10)], 3.2, SILVER, region=ENGINE, part="Exhaust Headers")
    m.add("Muffler Can", "Round", (-34, G + 22, -11), (6.5, 24, 6.5), SILVER, region=ENGINE, rot=(0, 0, 65), smooth=True,
          part="Muffler")
    tank(m, s)
    seat(m, s)
    sx, sy = s["seat"]
    m.shell("Seat Cowl Shell", (sx - 16, sy + 6, 0), [(-14, -3, 3, 4, 3, 0.8), (-2, -5, 3, 7, 6, 0.8), (10, -6, 2, 8, 7, 0.8)],
            paint=True, region=BODY, part="Seat Cowl")
    hx, hy = s["head"]
    m.shell("Upper Fairing Nose", (hx + 9, hy - 4, 0), [(-10, -13, 8, 12, 9, 0.6), (2, -12, 9, 11, 8, 0.6), (10, -8, 6, 8, 5, 0.7),
                                                        (14, -4, 2, 4, 2.5, 0.8)], paint=True, region=BODY, part="Upper Fairing")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight", "Box", (hx + 21, hy - 5, z * 4.5), (2, 4, 6), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -30),
              edge=0.8, part="Headlight")
        m.shell(f"{side} Side Fairing", (hx - 12, hy - 22, z * 10), [(-12, -4, 6, 1.2, 1.2, 0.8), (-4, -12, 9, 2, 1.6, 0.7),
                                                                     (6, -14, 11, 2.4, 2, 0.7), (13, -8, 12, 2, 1.6, 0.8)],
                paint=True, region=BODY, part="Side Fairings")
    m.shell("Belly Pan Shell", (ex + 2, G + 8, 0), [(-12, -2, 3, 6, 9, 0.6), (8, -3, 4, 8, 11, 0.6), (14, 0, 6, 6, 10, 0.7)],
            color=BLACK, region=BODY, part="Belly Pan")
    m.add("Windshield Glass", "Box", (hx + 8, hy + 9, 0), (1, 12, 16), (0.30, 0.34, 0.38), region=BODY, finish=GLASSF,
          rot=(0, 0, 50), edge=0.8, part="Windshield")
    x, y = fork_point(s, 0.86)
    m.add("Instrument Pod", "Box", (hx + 1, hy + 4, 0), (4, 4, 9), BLACK, region=BODY, rot=(0, 0, -30), edge=1, part="Speedometer")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Front Signal", "Ball", (hx + 12, hy - 6, z * 12), (4, 2.5, 2.5), (0.95, 0.5, 0.1), region=BODY,
              finish=LIGHT, smooth=True, part="Turn Signals")
        m.tube(f"{side} Mirror Stem", [(hx + 6, hy + 2, z * 13), (hx + 4, hy + 6, z * 15)], 0.9, BLACK, region=BODY, part="Mirrors")
        m.add(f"{side} Mirror Head", "Ball", (hx + 4, hy + 7, z * 16.5), (4, 3, 6), BLACK, region=BODY, smooth=True, part="Mirrors")
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 9, 40, 140, thick=1.4, gap=1.0)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 8, 70, 150, thick=1.2, gap=1.6, paint=False, color=BLACK)
    clip = bars(m, s)
    master_cylinder(m, s, (clip[0], clip[1], -abs(clip[2])))
    tail(m, s, s["axr"] - 12, sy + 8)
    # ---- upgrades (sport list) ----
    m.add("Slip-on Can", "Round", (-36, G + 24, -11.5), (6, 20, 7.5), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 70), smooth=True,
          part="Slip-on Exhaust")
    m.add("Slip-on Tip", "Round", (-45, G + 27.5, -11.5), (5, 2, 5), CHROME, region=ENGINE, rot=(0, 0, 70), smooth=True,
          part="Slip-on Exhaust")
    m.shell("Double-Bubble Glass", (hx + 7, hy + 11, 0), [(-6, -3, 3, 7, 7, 0.9), (0, -4, 6, 8, 8, 0.9), (6, -4, 1, 8, 7, 0.9)],
            color=(0.25, 0.28, 0.32), finish=GLASSF, region=BODY, part="Double-Bubble Screen")
    m.add("Fender Eliminator Plate", "Box", (s["axr"] - 6, sy + 1, 0), (0.6, 6, 10), WHITE, region=BODY, rot=(0, 0, 30), part="Fender Eliminator")
    m.add("Fender Eliminator Bracket", "Box", (s["axr"] - 4, sy + 4, 0), (6, 1, 8), BLACK, region=BODY, part="Fender Eliminator")
    for side, z in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Frame Slider", [(ex + 4, ey + 16, z * 11), (ex + 4, ey + 16, z * 16)], 2.6, BLACK, region=BODY,
               part="Frame Sliders")
    tx, ty = fork_point(s, 1.0)
    m.tube("Steering Damper Body", [(tx - 3, ty + 1, 3), (tx - 14, ty, 6)], 1.6, GOLDEN_RGB, part="Steering Damper")
    wheel(m, s, "Front", tyre_part="Front Sport Tire", part="_sp_f")
    wheel(m, s, "Rear", tyre_part="Rear Sport Tire", part="_sp_r")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_sp_f", "_sp_r")]
    for p in m.pieces:
        if p.get("part") in ("Front Sport Tire", "Rear Sport Tire"):
            p["color"] = [0.10, 0.10, 0.11]
    m.add("Performance Filter", "Round", (hx_ - 16, hy_ + 3, 0), (7, 9, 7), RED, region=ENGINE, rot=(0, 0, 80), smooth=True,
          part="Performance Air Filter")
    custom = {"Slip-on Exhaust", "Double-Bubble Screen", "Fender Eliminator", "Frame Sliders", "Steering Damper", "Front Sport Tire",
              "Rear Sport Tire", "Performance Air Filter"}
    swaps = [("Muffler", ["Slip-on Exhaust"]), ("Windshield", ["Double-Bubble Screen"]), ("License Plate Bracket", ["Fender Eliminator"]),
             ("Front Tire", ["Front Sport Tire"]), ("Rear Tire", ["Rear Sport Tire"]), ("Air Cleaner", ["Performance Air Filter"])]
    add_rules(m, swaps, common_deps(m) + [("Frame Sliders", "remove", []), ("Side Fairings", "remove", ["Frame Sliders"]),
                                          ("Frame Sliders", "attach", ["Side Fairings"])], custom,
              bolts={"Cylinder Head": 8, "Valve Cover": 4, "Cylinders": 4, "Oil Pan": 8, "Rear Fender": 3, "Side Fairings": 8,
                     "Clutch Cover": ("ring", 7)})  # a parallel twin: fewer than a four
    return m


GOLDEN_RGB = (0.80, 0.62, 0.22)


def dt250():
    """1974 Yamaha DT250: 246 cc two-stroke single, kick start only, upswept expansion chamber, 21/18 in. wire wheels
    with knobby tires, drum brakes, license plates and a skid plate. Wheelbase 1.415 m."""
    s = shape(axf=46, axr=-45, Rf=22.7, Rr=21.4, wf=5.5, wr=7, head=(30, G + 80), rake=29, seat=(-26, G + 64),
              pivot=(-12, G + 29), crank=(4, G + 31), spokes=(36, 36), tread="knobby", front_brake="drum",
              rear_brake="drum", tank="dirt", seat_style="dirt", bars="mx", kick=True, starter=False)
    m = BikeModel("1974 Yamaha DT250", "twostroke")
    running_gear(m, s)
    hd, (ux, uy) = engine_single2t(m, s)
    ex, ey = s["crank"]
    # expansion chamber: out of the front of the barrel, down, back along the right side and up under the seat
    port = (hd[0] - ux * 14 + 5, hd[1] - uy * 14)
    m.tube("Expansion Chamber Pipe", [(port[0], port[1], -2), (port[0] + 6, port[1] - 4, -6), (ex + 8, ey + 10, -10),
                                      (ex - 10, ey + 16, -11), (-24, s["seat"][1] - 6, -10)], 5.0, BLACK, region=ENGINE,
           part="Expansion Chamber")
    m.add("Chamber Belly", "Ball", (ex - 2, ey + 13, -11), (22, 9, 9), BLACK, region=ENGINE, rot=(0, 0, -16), smooth=True,
          part="Expansion Chamber")
    m.add("Muffler", "Round", (-36, s["seat"][1] - 4, -9.5), (4.6, 20, 4.6), GRAY, region=ENGINE, rot=(0, 0, 80), smooth=True,
          part="Expansion Chamber")
    tank(m, s)
    seat(m, s)
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 7.5, 35, 150, thick=1.3, gap=1.4, paint=False, color=CHROME)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 9, 30, 165, thick=1.4, gap=3.0, paint=False, color=CHROME)
    sx, sy = s["seat"]
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} License Plate", "Ball", (sx + 6, sy - 10, z * 8.5), (16, 12, 1.4), WHITE, region=BODY, smooth=True,
              part="License Plates")
    m.add("Skid Plate Body", "Box", (ex + 2, G + 10, 0), (22, 1.2, 12), ALLOY, region=BODY, rot=(0, 0, -6), edge=0.5,
          part="Skid Plate")
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    headlight(m, s)
    mirrors(m, s, grips)
    tail(m, s, s["axr"] - 14, s["yr"] + 22)
    # ---- upgrades (dirt and dual-sport list) ----
    m.tube("Pro Chamber Pipe", [(port[0], port[1], -2), (port[0] + 7, port[1] - 3, -6), (ex + 9, ey + 12, -11),
                                (ex - 10, ey + 19, -12), (-24, sy - 4, -11)], 5.6, (0.55, 0.56, 0.58), region=ENGINE,
           part="Performance Expansion Chamber")
    m.add("Pro Chamber Belly", "Ball", (ex - 1, ey + 15, -12), (26, 10.5, 10.5), (0.55, 0.56, 0.58), region=ENGINE,
          rot=(0, 0, -14), smooth=True, part="Performance Expansion Chamber")
    m.add("Pro Muffler", "Round", (-38, sy - 2, -10.5), (5.2, 22, 5.2), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 78),
          smooth=True, part="Performance Expansion Chamber")
    mx = bars(m, s, style="mx", part="Motocross Bars")
    m.add("Bar Pad", "Round", ((ends[0] + mx[0]) / 2 + 2, mx[1] - 1, 0), (2.8, 10, 2.8), RED, region=GEAR, rot=(90, 0, 0),
          smooth=True, part="Motocross Bars")
    for side, z in (("Left", 1), ("Right", -1)):
        m.shell(f"{side} Hand Guard", (ends[0] + 1, ends[1] + 1, z * (abs(ends[2]) + 1)), [(-4, -2, 2, 1, 1, 0.8), (3, -3, 3, 1.5, 1, 0.8)],
                color=WHITE, region=BODY, part="Hand Guards")
    tank(m, s, style="bigdirt", name="Big Tank Shell", part="Big Tank")
    for p in m.pieces:
        if p.get("part") == "Big Tank" and p["shape"] == "Shell":
            p["paint"], p["color"] = False, [0.92, 0.90, 0.80]  # translucent-look white desert tank
    fx, fy = fork_point(s, 0.98)
    fender(m, "High Fender Blade", fx + 4, fy - 4, 6, 7.5, 200, 340, thick=1.4, gap=0, paint=False, color=WHITE,
           part="High Front Fender")
    m.add("Rear Rack Plate", "Box", (s["axr"] - 6, sy + 4, 0), (20, 1.2, 12), BLACK, region=BODY, edge=0.5, part="Rack and Panniers")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Pannier", "Box", (s["axr"] - 4, sy - 6, z * 11), (16, 12, 5), (0.30, 0.24, 0.16), region=BODY, edge=1.5,
              part="Rack and Panniers")
    custom = {"Performance Expansion Chamber", "Hand Guards", "Big Tank", "Rack and Panniers", "High Front Fender", "Motocross Bars"}
    swaps = [("Expansion Chamber", ["Performance Expansion Chamber"]), ("Fuel Tank", ["Big Tank"]),
             ("Front Fender", ["High Front Fender"]), ("Handlebars", ["Motocross Bars"])]
    add_rules(m, swaps, common_deps(m) + [("Skid Plate", "remove", []), ("Crankcase", "remove", ["Skid Plate"]),
                                          ("Muffler", "attach", [])], custom)
    return m


BIKES = [("hd_super_glide", shovelhead), ("honda_cb750", cb750), ("kawasaki_ninja_250r", ninja250r), ("yamaha_dt250", dt250)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
