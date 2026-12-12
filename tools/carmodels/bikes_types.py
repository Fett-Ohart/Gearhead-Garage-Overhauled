"""Bike types for batches 2-6: one builder per kind of bike (cruiser, standard, sport, dirt, scooter, plus the
three-wheelers), grown from the four pilots in bikes_batch1.py. Each bike in a batch file is a shape() (real sizes)
and a few options; the builder adds the stock parts that kind of bike has and the upgrades from its list in the plan.
"""
import math

from bikekit import BikeModel, shape, frame, fix, wheel, brakes, fork, swingarm, twin_shocks, mono_shock, chain, pegs, \
    floorboards, kickstand, bars, master_cylinder, headlight, mirrors, tail, tank, seat, fender, side_covers, engine_vtwin, \
    engine_inline4, engine_single2t, add_rules, common_deps, parts_list, fork_point, lerp, finned_cylinder, PAINT, ALLOY, \
    SILVER, TYRE, GOLDEN  # noqa: F401
from parts import G, BLACK, DARK, GREY, CHROME, WHITE, RED, AMBER, GLASS, ENGINE, BODY, GEAR, GLASSF, LIGHT, FRAME  # noqa: F401

BLUE = (0.10, 0.25, 0.85)
SMOKE = (0.30, 0.34, 0.38)


def tally(m):
    stock = [p for p, r in m.rules.items() if not r["custom"]]
    custom = [p for p, r in m.rules.items() if r["custom"]]
    return (len(stock), sum(len(m.rules[p]["bolts"]) for p in stock), len(custom), sum(len(m.rules[p]["bolts"]) for p in custom))


def running_gear(m, s, *, shocks="twin", chain_cover=False, rear_pegs=False, fork_color=GREY, upside_down=False):
    frame(m, s)
    wheel(m, s, "Front")
    wheel(m, s, "Rear")
    brakes(m, s)
    fork(m, s, color=fork_color, upside_down=upside_down)
    swingarm(m, s, color=s.get("swingarm_color", BLACK))
    if shocks == "twin":
        twin_shocks(m, s)
    elif shocks == "mono":
        mono_shock(m, s)
    elif shocks == "hidden":  # softail: two shocks lying under the gearbox, the frame looks rigid
        px, py = s["pivot"]
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Hidden Shock", [(px - 2, G + 12, z * 4.5), (px + 22, G + 11, z * 4.5)], 2.8, DARK, part="Rear Shocks")
    chain(m, s, cover=chain_cover)
    if not s.get("floorboards"):
        pegs(m, s, rear=rear_pegs)
    kickstand(m, s)


def grips_of(ends):
    return [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]


def whitewalls(m, s):
    wheel(m, s, "Front", tyre_part="Front Whitewall Tyre", white=True, part="_ww_front")
    wheel(m, s, "Rear", tyre_part="Rear Whitewall Tyre", white=True, part="_ww_rear")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_ww_front", "_ww_rear")]


def sport_tyres(m, s):
    wheel(m, s, "Front", tyre_part="Front Sport Tyre", part="_sp_f")
    wheel(m, s, "Rear", tyre_part="Rear Sport Tyre", part="_sp_r")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_sp_f", "_sp_r")]
    for p in m.pieces:
        if p.get("part") in ("Front Sport Tyre", "Rear Sport Tyre"):
            p["color"] = [0.10, 0.10, 0.11]


def finish_rules(m, swaps, extra_deps, custom, bolts=None):
    """custom: the upgrade names; only those present count, and a part this bike has stock is never an upgrade."""
    present = set(parts_list(m))
    add_rules(m, swaps, common_deps(m) + extra_deps, {c for c in custom if c in present}, bolts=bolts)
    return m


# ------------------------------------------------------------------------------------------------------------------
# Cruisers, choppers, baggers and police bikes (the Super Glide's builder)

def cruiser(name, engine, s, *, exhaust="shorty", fenders=((10, 20, 150), (13, 5, 178)), strut=True, radiator=False,
            fork_style="tele", batwing=False, bags=False, tour_pack=False, police=False, windshield=False, guard=False,
            backrest=False, oil_chrome=False, engine_color=None, belt=False):
    m = BikeModel(name, engine)
    running_gear(m, s, shocks=s.get("shocks", "twin"), upside_down=s.get("usd", False))
    if s.get("floorboards"):
        floorboards(m, s)
        for p in m.pieces:  # the pegs on a floorboard bike are the passenger's, further back
            if p.get("part") == "Footpegs":
                p["pos"][0] -= 30
                p["pos"][1] += 8
    heads = engine_vtwin(m, s)
    if engine_color:
        for p in m.pieces:
            if p.get("part") in ("Front Cylinder", "Rear Cylinder") or "Cylinder Fin" in p["name"]:
                p["color"] = list(engine_color)
    if oil_chrome:
        for p in m.pieces:
            if p["name"] == "Oil Tank":
                p["color"] = list(CHROME)
    if belt:  # final drive belt in place of the chain (same part names)
        for p in m.pieces:
            if p["name"] in ("Chain Top", "Chain Bottom"):
                p["color"], p["thick"] = [0.18, 0.18, 0.18], 1.6
    f, r = heads["Front "], heads["Rear "]
    ex, ey = s["crank"]
    ax = s["axr"]
    if exhaust in ("shorty", "staggered"):
        top = -34 if exhaust == "shorty" else -40
        m.tube("Front Header Pipe", [(f[0] + 4, f[1] - 2, -6), (f[0] + 7, f[1] - 10, -11), (ex + 4, G + 12, -12), (top, G + 12, -12)],
               3.4, CHROME, region=ENGINE, part="Exhaust Headers")
        m.tube("Rear Header Pipe", [(r[0] - 3, r[1] - 2, -7), (r[0] - 5, r[1] - 8, -12), (-20, G + 20, -12.5), (top, G + 19, -12.5)],
               3.4, CHROME, region=ENGINE, part="Exhaust Headers")
        ln = 26 if exhaust == "shorty" else 34
        m.add("Lower Muffler", "Round", (top - ln / 2 + 1, G + 12, -12.5), (5.6, ln, 5.6), CHROME, region=ENGINE, rot=(0, 0, 92),
              smooth=True, part="Mufflers")
        m.add("Upper Muffler", "Round", (top - ln / 2 + (4 if exhaust == "staggered" else 1), G + 19, -13), (5.6, ln, 5.6), CHROME,
              region=ENGINE, rot=(0, 0, 92), smooth=True, part="Mufflers")
    elif exhaust == "shotgun":  # two long parallel pipes low on the right, side by side
        for k, (hd, dz) in enumerate(((f, -11), (r, -14.5))):
            m.tube(f"Shotgun Header {k + 1}", [(hd[0] + (4 if k == 0 else -3), hd[1] - 2, -6.5), (hd[0] + (8 if k == 0 else -5), hd[1] - 10, dz),
                                               (ex - 6, G + 14 + k * 3, dz), (-30, G + 14 + k * 3, dz)], 3.4, CHROME, region=ENGINE,
                   part="Exhaust Headers")
            m.add(f"Shotgun Muffler {k + 1}", "Round", (-48, G + 14 + k * 3, dz), (5.4, 36, 5.4), CHROME, region=ENGINE,
                  rot=(0, 0, 90), smooth=True, part="Mufflers")
    else:  # "single": both heads into one muffler (small cruisers)
        m.tube("Front Header Pipe", [(f[0] + 4, f[1] - 2, -6), (f[0] + 7, f[1] - 10, -11), (ex + 4, G + 12, -12), (-26, G + 14, -12)],
               3.0, CHROME, region=ENGINE, part="Exhaust Headers")
        m.tube("Rear Header Pipe", [(r[0] - 3, r[1] - 2, -7), (r[0] - 5, r[1] - 8, -12), (-20, G + 16, -12)], 3.0, CHROME,
               region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Body", "Round", (-40, G + 15, -12.5), (6.2, 30, 6.2), CHROME, region=ENGINE, rot=(0, 0, 92), smooth=True,
              part="Muffler")
    if radiator:  # liquid-cooled cruiser: a radiator between the down tubes
        hx, hy = s["head"]
        m.add("Radiator Core", "Box", (hx - 8, hy - 30, 0), (3, 16, 18), DARK, region=ENGINE, rot=(0, 0, -14), part="Radiator")
        m.add("Radiator Shroud", "Box", (hx - 7, hy - 30, 0), (2, 18, 21), CHROME, region=ENGINE, rot=(0, 0, -14), edge=0.8,
              part="Radiator")
        m.tube("Radiator Hose", [(hx - 9, hy - 36, -7), (f[0] + 2, f[1] - 4, -7)], 2.0, BLACK, region=ENGINE, part="Coolant Hoses")
    tank(m, s)
    seat(m, s)
    (fw, fa0, fa1), (rw, ra0, ra1) = fenders
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], fw, fa0, fa1)
    fender(m, "Rear Fender", ax, s["yr"], s["Rr"], rw, ra0, ra1)
    if strut:
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Fender Strut", [(ax + 2, s["yr"] + 4, z * (rw / 2 + 1)), (ax - 6, s["yr"] + 20, z * (rw / 2 + 1))], 1.6,
                   CHROME, region=BODY, part="Rear Fender")
    if fork_style == "springer":  # springer front end: the visible front legs and springs are part of the fork
        for side, z in (("Left", 1), ("Right", -1)):
            zz = z * (s["wf"] / 2 + 2.6)
            a, b = fork_point(s, 0.1), fork_point(s, 0.95)
            m.tube(f"{side} Springer Leg", [(a[0] + 5, a[1], zz), (b[0] + 5, b[1], zz)], 2.2, CHROME, part="Fork Legs")
            c = fork_point(s, 0.86)
            m.tube(f"{side} Springer Spring", [(c[0] + 2, c[1] - 4, zz), (c[0] + 2, c[1] + 4, zz)], 3.6, CHROME, part="Fork Legs")
    ends = bars(m, s)
    grips = grips_of(ends)
    master_cylinder(m, s, grips[1])
    hx, hy = s["head"]
    sx, sy = s["seat"]
    tx, ty = fork_point(s, 1.0)
    if batwing:  # fork-mounted batwing fairing with its own windshield, the headlight sits in it
        x, y = fork_point(s, 0.9)
        m.shell("Batwing Shell", (x + 10, y + 1, 0), [(-6, -10, 8, 18, 14, 0.7), (2, -11, 9, 20, 15, 0.7), (8, -9, 6, 14, 10, 0.8)],
                paint=True, region=BODY, part="Batwing Fairing")
        m.add("Batwing Headlight", "Round", (x + 18.5, y + 1, 0), (9, 1.2, 9), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -90),
              smooth=True, part="Headlight")
        m.add("Batwing Windshield", "Box", (x + 9, y + 18, 0), (1.2, 14, 30), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 18),
              edge=1, part="Windshield")
        m.add("Speedometer", "Round", (x + 2, y + 9, 0), (6, 3, 6), CHROME, region=BODY, rot=(0, 0, -25), smooth=True)
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Front Signal", "Ball", (x + 12, y - 6, z * 13), (4, 3, 3), AMBER, region=BODY, finish=LIGHT, smooth=True,
                  part="Turn Signals")
        mirrors(m, s, [(x + 6, y + 6, 17), (x + 6, y + 6, -17)])
    else:
        headlight(m, s)
        mirrors(m, s, grips)
        if windshield:
            m.add("Windshield Glass", "Box", (tx + 2, ty + 18, 0), (1.2, 24, 26), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 12),
                  edge=1, part="Windshield")
    tail(m, s, ax - 20, s["yr"] + 18)
    if bags:  # hard saddlebags, painted
        for side, z in (("Left", 1), ("Right", -1)):
            m.shell(f"{side} Saddlebag", (ax + 2, s["yr"] + 10, z * 13), [(-14, -9, 7, 4, 4, 0.8), (0, -10, 8, 4.5, 4.5, 0.8),
                                                                          (14, -9, 7, 4, 4, 0.8)], paint=True, region=BODY,
                    part="Saddlebags")
    if tour_pack:
        m.shell("Tour Pack Box", (ax - 8, sy + 16, 0), [(-9, -7, 7, 11, 11, 0.8), (0, -8, 8, 12, 12, 0.8), (8, -7, 6, 10, 10, 0.8)],
                paint=True, region=BODY, part="Tour Pack")
        m.add("Tour Pack Pad", "Box", (ax + 2, sy + 18, 0), (2, 8, 12), BLACK, region=BODY, edge=1, part="Tour Pack")
    if backrest:
        m.add("Backrest Pad", "Box", (sx - 18, sy + 14, 0), (2.5, 10, 10), BLACK, region=BODY, rot=(0, 0, 10), edge=1,
              part="Backrest")
        m.tube("Backrest Post", [(sx - 16, sy + 2, 0), (sx - 18, sy + 10, 0)], 1.6, CHROME, region=BODY, part="Backrest")
    if guard:  # engine guard / highway bar
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Engine Guard", [(hx - 8, hy - 24, z * 3), (ex + 18, ey + 6, z * 17), (ex + 14, G + 10, z * 6)], 2.2,
                   CHROME, region=BODY, part="Engine Guard")
    if police:
        for side, z, c in (("Left", 1, RED), ("Right", -1, BLUE)):
            m.add(f"{side} Pursuit Light", "Round", (tx + 4, ty + 9, z * 9), (4, 4, 4), c, region=BODY, finish=LIGHT, smooth=True,
                  part="Police Lights")
            m.add(f"{side} Rear Pursuit Light", "Round", (ax - 8, sy + 26, z * 6), (3.5, 3.5, 3.5), c, region=BODY, finish=LIGHT,
                  smooth=True, part="Police Lights")
        m.tube("Pursuit Light Pole", [(ax - 6, sy + 10, 0), (ax - 8, sy + 24, 0)], 1.2, CHROME, region=BODY, part="Police Lights")
        m.add("Siren Horn", "Round", (ex + 18, ey + 4, 13), (6, 6, 5), CHROME, region=BODY, rot=(90, 0, 0), smooth=True, part="Siren")
        m.add("Radio Box Case", "Box", (ax - 2, sy + 8, 0), (10, 9, 9), WHITE, region=BODY, edge=1.2, part="Radio Box")
    # ---- upgrades (cruisers and choppers list) ----
    m.tube("Drag Pipe Upper", [(f[0] + 4, f[1] - 2, -6), (f[0] + 8, f[1] - 9, -11), (-20, G + 24, -12), (-66, G + 24, -12)], 3.6,
           BLACK, region=ENGINE, part="Drag Pipes")
    m.tube("Drag Pipe Lower", [(r[0] - 3, r[1] - 2, -7), (r[0] - 6, r[1] - 10, -12.5), (-20, G + 16, -12.5), (-64, G + 16, -12.5)],
           3.6, BLACK, region=ENGINE, part="Drag Pipes")
    if exhaust in ("shorty", "staggered", "shotgun"):
        for nm, y in (("Lower", 12), ("Upper", 19)):
            m.add(f"Fishtail {nm}", "Round", (-48, G + y, -12.5), (5.2, 30, 5.2), CHROME, region=ENGINE, rot=(0, 0, 90), smooth=True,
                  part="Fishtail Mufflers")
            m.add(f"Fishtail {nm} Tip", "Ball", (-64, G + y, -12.5), (6, 7.5, 2.2), CHROME, region=ENGINE, smooth=True,
                  part="Fishtail Mufflers")
    if s["bars"] != "ape":
        bars(m, s, style="ape", part="Ape Hangers")
    seat(m, s, style="solo", name="Solo Seat Pad", part="Solo Seat")
    if not tour_pack and not police:
        m.tube("Sissy Bar Hoop", [(ax - 2, sy - 2, 7), (ax - 6, sy + 26, 6), (ax - 7, sy + 30, 0), (ax - 6, sy + 26, -6),
                                  (ax - 2, sy - 2, -7)], 1.8, CHROME, region=BODY, part="Sissy Bar")
        m.add("Sissy Bar Pad", "Box", (ax - 4, sy + 18, 0), (2.5, 10, 9), BLACK, region=BODY, edge=1, part="Sissy Bar")
    if not bags:
        for side, z in (("Left", 1), ("Right", -1)):
            m.shell(f"{side} Leather Bag", (ax + 2, s["yr"] + 12, z * 12), [(-12, -8, 6, 3.5, 3.5, 0.8), (0, -9, 7, 4, 4, 0.8),
                                                                            (12, -8, 6, 3.5, 3.5, 0.8)], color=BLACK,
                    region=BODY, part="Saddlebags")
    if not windshield and not batwing:
        m.add("Windshield Glass", "Box", (tx + 2, ty + 18, 0), (1.2, 24, 26), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 12),
              edge=1, part="Windshield")
    m.add("Chrome Primary", "Round", (ex - 13, ey - 1, 10.2), (31, 2.8, 14), CHROME, region=ENGINE, rot=(90, 0, 0), smooth=True,
          part="Chrome Primary Cover")
    for p in list(m.pieces):  # a black stock primary cover makes the chrome one worth having
        if p["name"] == "Primary Cover":
            p["color"] = list(DARK)
    if not s.get("rim"):
        whitewalls(m, s)
    m.add("Performance Air Cleaner Body", "Ball", (ex, ey + 21, -12), (16, 12, 4), CHROME, region=ENGINE, smooth=True,
          part="Performance Air Cleaner")
    if not guard:
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Highway Bar", [(hx - 8, hy - 24, z * 3), (ex + 18, ey + 6, z * 17), (ex + 14, G + 10, z * 6)], 2.2,
                   CHROME, region=BODY, part="Crash Bars")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Spotlight", "Round", (tx + 6, ty - 12, z * 10), (5, 3, 5), CHROME, region=BODY, rot=(0, 0, -90), smooth=True,
              part="Spotlights")
    custom = {"Drag Pipes", "Fishtail Mufflers", "Ape Hangers", "Solo Seat", "Sissy Bar", "Saddlebags", "Windshield",
              "Chrome Primary Cover", "Front Whitewall Tyre", "Rear Whitewall Tyre", "Performance Air Cleaner", "Crash Bars",
              "Spotlights"}
    if bags:
        custom.discard("Saddlebags")
    if windshield or batwing:
        custom.discard("Windshield")
    swaps = [(["Exhaust Headers", "Mufflers", "Muffler"], ["Drag Pipes"]), (["Mufflers", "Muffler"], ["Fishtail Mufflers"]),
             ("Drag Pipes", ["Fishtail Mufflers"]), ("Handlebars", ["Ape Hangers"]), ("Seat", ["Solo Seat"]),
             ("Primary Cover", ["Chrome Primary Cover"]), ("Front Tyre", ["Front Whitewall Tyre"]),
             ("Rear Tyre", ["Rear Whitewall Tyre"]), ("Air Cleaner", ["Performance Air Cleaner"]),
             ("Engine Guard", ["Crash Bars"]), ("Tour Pack", ["Sissy Bar"]), ("Backrest", ["Sissy Bar"])]
    deps = [("Fishtail Mufflers", "attach", ["Exhaust Headers"]), ("Windshield", "attach", ["Batwing Fairing"]),
            ("Batwing Fairing", "remove", ["Windshield", "Headlight", "Mirrors"]), ("Headlight", "attach", ["Batwing Fairing"]),
            ("Tour Pack", "attach", ["Rear Fender"]), ("Police Lights", "attach", ["Radio Box"]),
            ("Radio Box", "remove", ["Police Lights"]), ("Radio Box", "attach", ["Rear Fender"])]
    # a dresser's bags, trunk and fairing come off with quick-release mounts: fewer bolts than a bolted-on part
    light = {"Saddlebags": 4, "Tour Pack": 4, "Batwing Fairing": 6, "Floorboards": 2, "Radio Box": 2, "Police Lights": 2} \
        if batwing else None
    return finish_rules(m, swaps, deps, custom, bolts=light)
