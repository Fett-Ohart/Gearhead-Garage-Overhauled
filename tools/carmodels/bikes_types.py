"""Bike types for batches 2-6: one builder per kind of bike (cruiser, standard, sport, dirt, scooter, plus the
three-wheelers), grown from the four pilots in bikes_batch1.py. Each bike in a batch file is a shape() (real sizes)
and a few options; the builder adds the stock parts that kind of bike has and the upgrades from its list in the plan.
"""
import math

from bikekit import BikeModel, shape, frame, fix, wheel, brakes, fork, swingarm, twin_shocks, mono_shock, chain, pegs, \
    floorboards, kickstand, bars, master_cylinder, headlight, mirrors, tail, tank, seat, fender, side_covers, engine_vtwin, \
    engine_inline4, engine_single2t, add_rules, common_deps, parts_list, fork_point, lerp, finned_cylinder, PAINT, ALLOY, \
    SILVER, TIRE, GOLDEN  # noqa: F401
from parts import G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, ENGINE, BODY, GEAR, GLASSF, LIGHT, FRAME  # noqa: F401

BLUE = (0.10, 0.25, 0.85)
SMOKE = (0.30, 0.34, 0.38)


def tally(m):
    stock = [p for p, r in m.rules.items() if not r["custom"]]
    custom = [p for p, r in m.rules.items() if r["custom"]]
    return (len(stock), sum(len(m.rules[p]["bolts"]) for p in stock), len(custom), sum(len(m.rules[p]["bolts"]) for p in custom))


def running_gear(m, s, *, shocks="twin", chain_cover=False, rear_pegs=False, fork_color=GRAY, upside_down=False):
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
    wheel(m, s, "Front", tyre_part="Front Whitewall Tire", white=True, part="_ww_front")
    wheel(m, s, "Rear", tyre_part="Rear Whitewall Tire", white=True, part="_ww_rear")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_ww_front", "_ww_rear")]


def sport_tyres(m, s):
    wheel(m, s, "Front", tyre_part="Front Sport Tire", part="_sp_f")
    wheel(m, s, "Rear", tyre_part="Rear Sport Tire", part="_sp_r")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_sp_f", "_sp_r")]
    for p in m.pieces:
        if p.get("part") in ("Front Sport Tire", "Rear Sport Tire"):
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
              "Chrome Primary Cover", "Front Whitewall Tire", "Rear Whitewall Tire", "Performance Air Cleaner", "Crash Bars",
              "Spotlights"}
    if bags:
        custom.discard("Saddlebags")
    if windshield or batwing:
        custom.discard("Windshield")
    swaps = [(["Exhaust Headers", "Mufflers", "Muffler"], ["Drag Pipes"]), (["Mufflers", "Muffler"], ["Fishtail Mufflers"]),
             ("Drag Pipes", ["Fishtail Mufflers"]), ("Handlebars", ["Ape Hangers"]), ("Seat", ["Solo Seat"]),
             ("Primary Cover", ["Chrome Primary Cover"]), ("Front Tire", ["Front Whitewall Tire"]),
             ("Rear Tire", ["Rear Whitewall Tire"]), ("Air Cleaner", ["Performance Air Cleaner"]),
             ("Engine Guard", ["Crash Bars"]), ("Tour Pack", ["Sissy Bar"]), ("Backrest", ["Sissy Bar"])]
    deps = [("Fishtail Mufflers", "attach", ["Exhaust Headers"]), ("Windshield", "attach", ["Batwing Fairing"]),
            ("Batwing Fairing", "remove", ["Windshield", "Headlight", "Mirrors"]), ("Headlight", "attach", ["Batwing Fairing"]),
            ("Tour Pack", "attach", ["Rear Fender"]), ("Police Lights", "attach", ["Radio Box"]),
            ("Radio Box", "remove", ["Police Lights"]), ("Radio Box", "attach", ["Rear Fender"])]
    # a dresser's bags, trunk and fairing come off with quick-release mounts: fewer bolts than a bolted-on part
    light = {"Saddlebags": 4, "Tour Pack": 4, "Batwing Fairing": 6, "Floorboards": 2, "Radio Box": 2, "Police Lights": 2} \
        if batwing else None
    return finish_rules(m, swaps, deps, custom, bolts=light)


# ------------------------------------------------------------------------------------------------------------------
# Standards, nakeds, cafe racers and British twins (the CB750's builder)

def standard(name, engine, s, *, motor="i4", exhaust="four", fenders="chrome", covers=True, cafe=False, trellis=False,
             half_fairing=False, police=False, peashooter=False):
    """motor: i4 (air-cooled four), i4liquid, ltwin (90-degree L-twin), ptwin (upright British-style twin).
    exhaust: four (4 pipes, 4 mufflers), 4into2, 4into1, twin (two pipes, two mufflers), 2into1."""
    from bikekit import engine_ptwin
    m = BikeModel(name, engine)
    running_gear(m, s, shocks=s.get("shocks", "twin"), chain_cover=motor in ("i4", "ptwin"), rear_pegs=cafe,
                 upside_down=s.get("usd", False))
    ex, ey = s["crank"]
    if motor in ("i4", "i4liquid"):
        (hx_, hy_), _ = engine_inline4(m, s, liquid=motor == "i4liquid")
        ports = [(hx_ + 6, hy_ - 2, z) for z in (-10.5, -4, 4, 10.5)]
    elif motor == "ltwin":
        heads = engine_vtwin(m, s, angles=(-68, 18), pushrods=False, oil_tank=False)
        f, r = heads["Front "], heads["Rear "]
        ports = [(f[0] + 3, f[1] - 4, -3), (r[0] - 2, r[1] - 3, -6)]
        if s.get("liquid"):
            hx, hy = s["head"]
            m.add("Radiator Core", "Box", (hx - 3, hy - 22, 0), (2.5, 14, 18), DARK, region=ENGINE, rot=(0, 0, -16), part="Radiator")
            m.tube("Radiator Hose", [(hx - 4, hy - 28, -7), (f[0] + 1, f[1] - 3, -7)], 1.8, BLACK, region=ENGINE, part="Coolant Hoses")
    else:
        (hx_, hy_), _ = engine_ptwin(m, s)
        ports = [(hx_ + 6, hy_ - 2, 6), (hx_ + 6, hy_ - 2, -6)]
    # ---- exhaust ----
    def header(i, p, end, thick=2.6):
        side = 1 if p[2] > 0 else -1
        m.tube(f"Header {i + 1}", [p, (p[0] + 5, p[1] - 10, p[2] * 1.05), (ex + 14, G + 10, side * (9 + abs(p[2]) * 0.2)), end], thick,
               CHROME, region=ENGINE, part="Exhaust Headers")
    if exhaust == "four":
        for i, p in enumerate(ports):
            side = 1 if p[2] > 0 else -1
            lift = 6 if abs(p[2]) < 6 else 0
            header(i, p, (ex - 8, G + 10 + lift, side * 12.5))
            m.add(f"Muffler {i + 1}", "Round", (-30, G + 14 + lift, side * 13), (5, 34, 5), CHROME, region=ENGINE, rot=(0, 0, 84),
                  smooth=True, part="Mufflers")
    elif exhaust in ("4into2", "twin"):
        for i, p in enumerate(ports):
            side = 1 if p[2] > 0 else -1
            if motor == "ltwin":
                side = -1 if i == 0 else 1
            header(i, p, (ex - 8, G + 12, side * 12.5), 3.0)
        for side in (1, -1):
            up = 8 if peashooter else 0
            m.add(f"{'Left' if side > 0 else 'Right'} Muffler", "Round", (-32, G + 14 + up, side * 13), (5.6 if not peashooter else 5,
                  34, 5.6 if not peashooter else 5), CHROME, region=ENGINE, rot=(0, 0, 84 - up), smooth=True, part="Mufflers")
    else:  # 4into1 / 2into1: one can on the right
        for i, p in enumerate(ports):
            m.tube(f"Header {i + 1}", [p, (p[0] + 5, p[1] - 10, p[2] * 0.7), (ex + 12, G + 9, p[2] * 0.2), (ex - 6, G + 9, -6)], 2.6,
                   CHROME if motor != "i4liquid" else SILVER, region=ENGINE, part="Exhaust Headers")
        m.tube("Collector", [(ex - 6, G + 9, -6), (-18, G + 14, -12)], 3.8, CHROME if motor != "i4liquid" else SILVER,
               region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Can", "Round", (-34, G + 20, -12.5), (6.5, 26, 6.5), SILVER, region=ENGINE, rot=(0, 0, 72), smooth=True,
              part="Muffler")
    tank(m, s)
    seat(m, s)
    if covers:
        side_covers(m, s)
    chrome = fenders == "chrome"
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 8.5, 30, 140, paint=not chrome, color=CHROME if chrome else PAINT)
    if fenders == "hugger":  # modern naked: short painted front, plastic hugger at the back
        fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 9, 70, 140, thick=1.2, gap=1.6, paint=False, color=BLACK)
    else:
        fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 11, 15, 172, paint=not chrome, color=CHROME if chrome else PAINT)
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    hx, hy = s["head"]
    if half_fairing or police:
        x, y = fork_point(s, 0.86)
        m.shell("Half Fairing Shell", (x + 9, y + 2, 0), [(-6, -11, 9, 13, 10, 0.7), (4, -11, 9, 13, 9, 0.7), (9, -7, 6, 8, 6, 0.8)],
                paint=True, region=BODY, part="Upper Fairing")
        m.add("Fairing Headlight", "Round", (x + 17, y + 1, 0), (8, 1.2, 8), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -90),
              smooth=True, part="Headlight")
        m.add("Windshield Glass", "Box", (x + 6, y + 14, 0), (1, 10 if not police else 16, 18), SMOKE if not police else GLASS,
              region=BODY, finish=GLASSF, rot=(0, 0, 28), edge=0.6, part="Windshield")
        m.add("Speedometer", "Round", (x + 1, y + 8, 0), (6, 3, 6), CHROME, region=BODY, rot=(0, 0, -25), smooth=True)
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Front Signal", "Ball", (x + 12, y - 4, z * 11), (4, 3, 3), AMBER, region=BODY, finish=LIGHT, smooth=True,
                  part="Turn Signals")
    else:
        headlight(m, s)
    mirrors(m, s, grips)
    sx, sy = s["seat"]
    tail(m, s, s["axr"] - 18, s["yr"] + 17)
    if police:  # California highway patrol: fairing, bags, lights, siren, radio box
        for side, z in (("Left", 1), ("Right", -1)):
            m.shell(f"{side} Saddlebag", (s["axr"] + 2, s["yr"] + 10, z * 13), [(-13, -9, 7, 4, 4, 0.8), (0, -10, 8, 4.5, 4.5, 0.8),
                                                                                (13, -9, 7, 4, 4, 0.8)], color=WHITE,
                    region=BODY, part="Saddlebags")
        x, y = fork_point(s, 0.86)
        for side, z, c in (("Left", 1, RED), ("Right", -1, BLUE)):
            m.add(f"{side} Pursuit Light", "Round", (x + 12, y + 6, z * 12), (4, 4, 4), c, region=BODY, finish=LIGHT, smooth=True,
                  part="Police Lights")
        m.add("Siren Horn", "Round", (ex + 16, ey + 2, 14), (6, 6, 5), CHROME, region=BODY, rot=(90, 0, 0), smooth=True,
              part="Siren")
        m.add("Radio Box Case", "Box", (s["axr"] - 2, sy + 8, 0), (10, 9, 9), WHITE, region=BODY, edge=1.2, part="Radio Box")
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Engine Guard", [(hx - 8, hy - 24, z * 3), (ex + 18, ey + 6, z * 18), (ex + 14, G + 10, z * 6)], 2.2,
                   CHROME, region=BODY, part="Engine Guard")
    # ---- upgrades (naked, standard and cafe list) ----
    x, y = fork_point(s, 0.86)
    if not (half_fairing or police):
        m.shell("Cafe Fairing Shell", (x + 9, y + 2, 0), [(-6, -9, 9, 11, 9, 0.7), (4, -9, 9, 11, 8, 0.7), (9, -6, 6, 7, 5, 0.8)],
                paint=True, region=BODY, part="Cafe Fairing")
        m.add("Cafe Fairing Screen", "Box", (x + 5, y + 13, 0), (1, 6, 16), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 30),
              edge=0.6, part="Cafe Fairing")
    if s["bars"] != "clipon":
        clip = bars(m, s, style="clipon", part="Clip-ons")
    else:
        clip = ends
    if s["seat_style"] != "cafe":
        seat(m, s, style="cafe", name="Bum-Stop Seat Pad", part="Bum-Stop Seat")
    if not cafe:
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Rearset", [(ex - 16, ey + 2, z * 9), (ex - 16, ey + 2, z * 16)], 2.0, ALLOY, part="Rearsets")
            m.add(f"{side} Rearset Bracket", "Box", (ex - 14, ey + 6, z * 9), (8, 10, 1), ALLOY, region=GEAR, edge=0.8,
                  part="Rearsets")
    for side in (1, -1):
        m.add(f"{'Left' if side > 0 else 'Right'} Megaphone", "Round", (-32, G + 16, side * 13), (6, 36, 4.6), CHROME,
              region=ENGINE, rot=(0, 0, 86), smooth=True, part="Megaphone Mufflers")
    if exhaust != "4into1" and exhaust != "2into1":
        for i, p in enumerate(ports):
            m.tube(f"Race Pipe {i + 1}", [p, (p[0] + 5, p[1] - 10, p[2] * 0.7), (ex + 14, G + 12, p[2] * 0.2)], 2.4, CHROME,
                   region=ENGINE, part="4-into-1 Exhaust")
        m.tube("Race Collector", [(ex + 12, G + 9, 0), (ex - 6, G + 9, -6), (-18, G + 12, -12)], 3.8, CHROME, region=ENGINE,
               part="4-into-1 Exhaust")
        m.add("Race Muffler", "Round", (-36, G + 16, -12.5), (6.5, 30, 6.5), CHROME, region=ENGINE, rot=(0, 0, 80), smooth=True,
              part="4-into-1 Exhaust")
    else:
        m.add("Sport Can", "Round", (-35, G + 21, -12.5), (7, 24, 7), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 72),
              smooth=True, part="Slip-on Exhaust")
    for side in (1, -1):
        z = abs(clip[2]) * side
        m.add(f"{'Left' if side > 0 else 'Right'} Bar-End Mirror", "Round", (clip[0] - 2, clip[1] + 1, z + 4 * side), (4.5, 1.2, 4.5),
              CHROME, region=BODY, rot=(0, 90, 0), smooth=True, part="Bar-End Mirrors")
        a, b = fork_point(s, 0.32), fork_point(s, 0.55)
        m.tube(f"{'Left' if side > 0 else 'Right'} Fork Gaiter", [(a[0], a[1], side * (s["wf"] / 2 + 2.6)), (b[0], b[1], side * (s["wf"] / 2 + 2.6))],
               4.6, BLACK, part="Fork Gaiters")
    if motor in ("i4", "ptwin"):
        for i, p in enumerate(ports):
            m.add(f"Velocity Stack {i + 1}", "Round", (p[0] - 24, p[1] - 1, p[2]), (4.5, 4, 4.5), CHROME, region=ENGINE,
                  rot=(0, 0, 80), smooth=True, part="Velocity Stacks")
    custom = {"Cafe Fairing", "Clip-ons", "Bum-Stop Seat", "Rearsets", "Megaphone Mufflers", "4-into-1 Exhaust", "Slip-on Exhaust",
              "Bar-End Mirrors", "Fork Gaiters", "Velocity Stacks"}
    swaps = [("Handlebars", ["Clip-ons"]), ("Seat", ["Bum-Stop Seat"]), ("Footpegs", ["Rearsets"]),
             (["Mufflers", "Muffler"], ["Megaphone Mufflers"]), (["Exhaust Headers", "Mufflers"], ["4-into-1 Exhaust"]),
             ("Megaphone Mufflers", ["4-into-1 Exhaust"]), ("Muffler", ["Slip-on Exhaust"]), ("Mirrors", ["Bar-End Mirrors"]),
             ("Air Cleaner", ["Velocity Stacks"])]
    deps = [("Bar-End Mirrors", "attach", ["Clip-ons"]), ("Cafe Fairing", "attach", ["Headlight"]),
            ("Velocity Stacks", "attach", ["Carburetor"]), ("Police Lights", "attach", ["Upper Fairing"]),
            ("Upper Fairing", "remove", ["Police Lights"]), ("Radio Box", "attach", ["Rear Fender"])]
    bolts = {"Cylinder Head": 8, "Valve Cover": 4, "Cylinders": 4} if motor == "ptwin" else {}
    if motor == "i4liquid":
        bolts.update({"Oil Pan": 8, "Valve Cover": 6})
    if police:  # quick-release bags and accessory mounts
        bolts.update({"Saddlebags": 4, "Radio Box": 2, "Police Lights": 2, "Engine Guard": 2})
    if trellis:
        for p in m.pieces:
            if p.get("node") == FRAME:
                p["color"] = list(RED)
    return finish_rules(m, swaps, deps, custom, bolts=bolts)


# ------------------------------------------------------------------------------------------------------------------
# Sport bikes (the Ninja 250R's builder, grown up to the 600s and liter bikes)

def sport(name, engine, s, *, nose="sharp", underseat=False, twin_can=False, ram_air=False):
    """nose: sharp (2000s), round (Hayabusa, 90s), boxy (1980s). underseat: the can sits under the tail."""
    m = BikeModel(name, engine)
    running_gear(m, s, shocks="mono", rear_pegs=True, upside_down=s.get("usd", False))
    (hx_, hy_), _ = engine_inline4(m, s, liquid=True)
    ex, ey = s["crank"]
    sx, sy = s["seat"]
    hx, hy = s["head"]
    m.tube("Header Pipes", [(hx_ + 6, hy_ - 4, 0), (hx_ + 10, hy_ - 14, 0), (ex + 8, G + 7, -2), (ex - 14, G + 8, -4)], 3.6, SILVER,
           region=ENGINE, part="Exhaust Headers")
    if underseat:
        m.tube("Mid Pipe", [(ex - 14, G + 8, -4), (-14, G + 14, 0), (s["axr"] + 6, sy - 2, 0)], 3.6, SILVER, region=ENGINE,
               part="Exhaust Headers")
        for side, z in (("Left", 1), ("Right", -1)) if twin_can else (("Center", 0),):
            m.add(f"{side} Underseat Can", "Box", (s["axr"] - 4, sy + 3, z * 4.5), (16, 6, 4 if twin_can else 9), SILVER,
                  region=ENGINE, rot=(0, 0, 14), edge=2, part="Muffler")
    else:
        m.tube("Link Pipe", [(ex - 14, G + 8, -4), (-20, G + 14, -10)], 3.6, SILVER, region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Can", "Round", (-34, G + 22, -11), (7.5, 28, 7.5), SILVER, region=ENGINE, rot=(0, 0, 65), smooth=True,
              part="Muffler")
    tank(m, s)
    seat(m, s)
    m.shell("Seat Cowl Shell", (sx - 16, sy + 6, 0), [(-14, -3, 3, 4, 3, 0.8), (-2, -5, 3, 7, 6, 0.8), (10, -6, 2, 8, 7, 0.8)],
            paint=True, region=BODY, part="Seat Cowl")
    if nose == "round":
        secs = [(-12, -16, 9, 13, 10, 0.5), (0, -15, 9, 12, 9, 0.5), (10, -11, 7, 9, 7, 0.55), (16, -6, 3, 5, 3.5, 0.6)]
    elif nose == "boxy":
        secs = [(-10, -14, 9, 13, 10, 0.85), (2, -13, 9, 12, 9, 0.85), (10, -9, 7, 10, 7, 0.9), (13, -5, 3, 7, 4, 0.95)]
    else:
        secs = [(-10, -13, 8, 12, 9, 0.6), (2, -12, 9, 11, 8, 0.6), (10, -8, 6, 8, 5, 0.7), (15, -4, 2, 4, 2.5, 0.8)]
    m.shell("Upper Fairing Nose", (hx + 9, hy - 4, 0), secs, paint=True, region=BODY, part="Upper Fairing")
    nx = hx + (22 if nose == "round" else 19 if nose == "boxy" else 21)
    if nose == "round":  # stacked headlights in a pointed nose
        m.add("Upper Headlight", "Box", (nx, hy - 3, 0), (2, 4, 6), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -40), edge=0.8,
              part="Headlight")
        m.add("Lower Headlight", "Box", (nx - 1, hy - 8, 0), (2, 4, 7), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -40), edge=0.8,
              part="Headlight")
    elif nose == "boxy":
        m.add("Square Headlight", "Box", (nx, hy - 5, 0), (1.6, 6, 12), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -12), edge=0.6,
              part="Headlight")
    else:
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Headlight", "Box", (nx, hy - 5, z * 4.5), (2, 4, 6), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -30),
                  edge=0.8, part="Headlight")
    if ram_air:
        m.add("Ram Air Duct", "Box", (nx + 1, hy - 11, 0), (2, 3, 5), BLACK, region=BODY, rot=(0, 0, -30), edge=0.8,
              part="Upper Fairing")
    for side, z in (("Left", 1), ("Right", -1)):
        m.shell(f"{side} Side Fairing", (hx - 12, hy - 24, z * 13.5), [(-14, -4, 6, 1.2, 1.2, 0.8), (-4, -14, 10, 2, 1.6, 0.7),
                                                                     (6, -16, 12, 2.4, 2, 0.7), (14, -9, 13, 2, 1.6, 0.8)],
                paint=True, region=BODY, part="Side Fairings")
    m.shell("Belly Pan Shell", (ex + 2, G + 8, 0), [(-12, -2, 3, 6, 9, 0.6), (8, -3, 4, 8, 11, 0.6), (14, 0, 6, 6, 10, 0.7)],
            color=BLACK, region=BODY, part="Belly Pan")
    m.add("Windshield Glass", "Box", (hx + 8, hy + 9, 0), (1, 12, 16), SMOKE, region=BODY, finish=GLASSF, rot=(0, 0, 50),
          edge=0.8, part="Windshield")
    m.add("Instrument Pod", "Box", (hx + 1, hy + 4, 0), (4, 4, 9), BLACK, region=BODY, rot=(0, 0, -30), edge=1, part="Speedometer")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Front Signal", "Ball", (hx + 12, hy - 6, z * 12), (4, 2.5, 2.5), AMBER, region=BODY, finish=LIGHT,
              smooth=True, part="Turn Signals")
        m.tube(f"{side} Mirror Stem", [(hx + 6, hy + 2, z * 13), (hx + 4, hy + 6, z * 15)], 0.9, BLACK, region=BODY, part="Mirrors")
        m.add(f"{side} Mirror Head", "Ball", (hx + 4, hy + 7, z * 16.5), (4, 3, 6), BLACK, region=BODY, smooth=True, part="Mirrors")
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 9, 40, 140, thick=1.4, gap=1.0)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 8, 70, 150, thick=1.2, gap=1.6, paint=False, color=BLACK)
    clip = bars(m, s)
    master_cylinder(m, s, (clip[0], clip[1], -abs(clip[2])))
    tail(m, s, s["axr"] - 12, sy + 8)
    # ---- upgrades (sport list) ----
    if underseat:
        m.add("Slip-on Can", "Box", (s["axr"] - 6, sy + 4, 0), (17, 6.5, 10), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 14),
              edge=2.5, part="Slip-on Exhaust")
    else:
        m.add("Slip-on Can", "Round", (-36, G + 24, -11.5), (6, 22, 7.5), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 70),
              smooth=True, part="Slip-on Exhaust")
        m.add("Slip-on Tip", "Round", (-46, G + 28, -11.5), (5, 2, 5), CHROME, region=ENGINE, rot=(0, 0, 70), smooth=True,
              part="Slip-on Exhaust")
    m.shell("Double-Bubble Glass", (hx + 7, hy + 11, 0), [(-6, -3, 3, 7, 7, 0.9), (0, -4, 6, 8, 8, 0.9), (6, -4, 1, 8, 7, 0.9)],
            color=SMOKE, finish=GLASSF, region=BODY, part="Double-Bubble Screen")
    m.add("Fender Eliminator Plate", "Box", (s["axr"] - 6, sy + 1, 0), (0.6, 6, 10), WHITE, region=BODY, rot=(0, 0, 30), part="Fender Eliminator")
    m.add("Fender Eliminator Bracket", "Box", (s["axr"] - 4, sy + 4, 0), (6, 1, 8), BLACK, region=BODY, part="Fender Eliminator")
    for side, z in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Frame Slider", [(ex + 4, ey + 16, z * 14), (ex + 4, ey + 16, z * 19)], 2.6, BLACK, region=BODY,
               part="Frame Sliders")
    tx, ty = fork_point(s, 1.0)
    m.tube("Steering Damper Body", [(tx - 3, ty + 1, 3), (tx - 14, ty, 6)], 1.6, GOLDEN, part="Steering Damper")
    sport_tyres(m, s)
    m.add("Performance Filter", "Round", (hx_ - 16, hy_ + 3, 0), (7, 9, 7), RED, region=ENGINE, rot=(0, 0, 80), smooth=True,
          part="Performance Air Filter")
    custom = {"Slip-on Exhaust", "Double-Bubble Screen", "Fender Eliminator", "Frame Sliders", "Steering Damper", "Front Sport Tire",
              "Rear Sport Tire", "Performance Air Filter"}
    swaps = [("Muffler", ["Slip-on Exhaust"]), ("Windshield", ["Double-Bubble Screen"]), ("License Plate Bracket", ["Fender Eliminator"]),
             ("Front Tire", ["Front Sport Tire"]), ("Rear Tire", ["Rear Sport Tire"]), ("Air Cleaner", ["Performance Air Filter"])]
    deps = [("Frame Sliders", "remove", []), ("Side Fairings", "remove", ["Frame Sliders"]), ("Frame Sliders", "attach", ["Side Fairings"])]
    return finish_rules(m, swaps, deps, custom,
                        bolts={"Oil Pan": 8, "Valve Cover": 6, "Rear Fender": 3, "Side Fairings": 8, "Clutch Cover": ("ring", 8)})


def shaft_drive(m, s):
    """Shaft drive in place of the chain: a tube inside the right swingarm and the final drive at the wheel."""
    px, py = s["pivot"]
    z = -(s["wr"] / 2 + 2.5)
    m.tube("Drive Shaft Tube", [(px, py, z), (s["axr"] + 6, s["yr"] + 0.5, z)], 4.2, BLACK, part="Drive Shaft")
    m.add("Final Drive Case", "Ball", (s["axr"], s["yr"], z - 1), (11, 11, 6), SILVER, region=GEAR, smooth=True, part="Final Drive")


# ------------------------------------------------------------------------------------------------------------------
# Dirt, dual-sport, motocross, supermoto and adventure bikes (the DT250's builder)

def dirt(name, engine, s, *, motor="2t", mx=False, supermoto=False, half_fairing=False, adventure=False):
    """motor: 2t (two-stroke single), 4t (air-cooled thumper), 4tliquid, boxer. mx: motocross plastics (number
    plates, shrouds, no lights). supermoto: street wheels and tires on a dirt bike. adventure: boxer GS style."""
    from bikekit import engine_single4t, engine_boxer
    m = BikeModel(name, engine)
    frame(m, s)
    wheel(m, s, "Front")
    wheel(m, s, "Rear")
    brakes(m, s)
    fork(m, s, color=s.get("fork_color", GRAY), upside_down=s.get("usd", False))
    swingarm(m, s, color=s.get("swingarm_color", BLACK))
    (mono_shock if s.get("shocks") == "mono" else twin_shocks)(m, s)
    if motor == "boxer":
        shaft_drive(m, s)
    else:
        chain(m, s)
    pegs(m, s)
    kickstand(m, s)
    ex, ey = s["crank"]
    sx, sy = s["seat"]
    pc = s.get("plastic", WHITE)
    if motor == "2t":
        hd, (ux, uy) = engine_single2t(m, s)
        port = (hd[0] - ux * 14 + 5, hd[1] - uy * 14)
        m.tube("Expansion Chamber Pipe", [(port[0], port[1], -2), (port[0] + 6, port[1] - 4, -6), (ex + 8, ey + 10, -10),
                                          (ex - 10, ey + 16, -11), (-24, sy - 6, -10)], 5.0, (0.55, 0.56, 0.58) if mx else BLACK,
               region=ENGINE, part="Expansion Chamber")
        m.add("Chamber Belly", "Ball", (ex - 2, ey + 13, -11), (22, 9, 9), (0.55, 0.56, 0.58) if mx else BLACK, region=ENGINE,
              rot=(0, 0, -16), smooth=True, part="Expansion Chamber")
        m.add("Muffler", "Round", (-36, sy - 4, -9.5), (4.6, 20, 4.6), GRAY, region=ENGINE, rot=(0, 0, 80), smooth=True,
              part="Expansion Chamber")
    elif motor == "boxer":
        heads = engine_boxer(m, s)
        for k, (x, y, z) in enumerate(heads):
            m.tube(f"Header {k + 1}", [(x, y, z), (x + 4, y - 6, z * 0.9), (ex + 6, G + 9, z * 0.3), (ex - 10, G + 10, -6)], 3.0, SILVER,
                   region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Can", "Round", (-30, G + 24, -12), (8, 26, 8), SILVER, region=ENGINE, rot=(0, 0, 62), smooth=True,
              part="Muffler")
        m.tube("Link Pipe", [(ex - 10, G + 10, -6), (-20, G + 18, -12)], 3.6, SILVER, region=ENGINE, part="Exhaust Headers")
    else:
        hd, port = engine_single4t(m, s, liquid=motor == "4tliquid")
        m.tube("Header Pipe", [(port[0], port[1], -2), (port[0] + 5, port[1] - 6, -6), (ex + 8, ey + 8, -9), (ex - 10, ey + 14, -10),
                               (-22, sy - 6, -10)], 3.6, SILVER if not mx else (0.55, 0.56, 0.58), region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Can", "Round", (-36, sy - 3, -10), (6, 24, 6), SILVER if not supermoto else (0.25, 0.25, 0.28),
              region=ENGINE, rot=(0, 0, 76), smooth=True, part="Muffler")
    tank(m, s)
    seat(m, s)
    hx, hy = s["head"]
    if mx or supermoto:  # plastic fenders, side license plates, radiator shrouds
        fx, fy = fork_point(s, 0.98)
        fender(m, "Front Fender", fx + 4, fy - 4, 6, 7.5, 200, 340, thick=1.4, gap=0, paint=False, color=pc)
        fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 9, 40, 120, thick=1.2, gap=6, paint=False, color=pc)
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} License Plate", "Ball", (sx - 4, sy - 8, z * 8.5), (18, 12, 1.4), pc, region=BODY, smooth=True,
                  part="License Plates")
            m.shell(f"{side} Radiator Shroud", (hx - 16, hy - 12, z * 9), [(-8, -8, 4, 1.4, 1.2, 0.8), (4, -10, 6, 1.6, 1.2, 0.8),
                                                                          (10, -6, 5, 1.2, 1, 0.8)], paint=True, region=BODY,
                    part="Radiator Shrouds")
        m.add("Front License Plate", "Ball", (fork_point(s, 0.9)[0] + 6, fork_point(s, 0.9)[1], 0), (2, 12, 14), pc, region=BODY,
              smooth=True, part="Headlight" if supermoto else "License Plates")
    elif adventure:  # beak fender high under the nose, a low hugger on the wheel
        fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 8, 40, 130, thick=1.3, gap=1.0)
        hx2, hy2 = fork_point(s, 0.9)
        m.add("Beak", "Box", (hx2 + 8, hy2 - 4, 0), (14, 3, 8), PAINT, paint=True, region=BODY, rot=(0, 0, -18), edge=1,
              part="Front Fender")
        fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 9, 70, 140, thick=1.2, gap=1.6, paint=False, color=BLACK)
    else:
        fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 7.5, 35, 150, thick=1.3, gap=1.4, paint=False,
               color=s.get("fender_color", WHITE))
        fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 9, 30, 165, thick=1.4, gap=3.0, paint=False,
               color=s.get("fender_color", WHITE))
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Side Cover", "Ball", (sx + 6, sy - 10, z * 8.5), (16, 12, 1.4), pc, region=BODY, smooth=True,
                  part="Side Covers")
    m.add("Skid Plate Body", "Box", (ex + 2, G + 10, 0), (22, 1.2, 12 if motor != "boxer" else 18), ALLOY, region=BODY,
          rot=(0, 0, -6), edge=0.5, part="Skid Plate")
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    if half_fairing or adventure:
        x, y = fork_point(s, 0.88)
        m.shell("Half Fairing Shell", (x + 8, y + 2, 0), [(-6, -10, 8, 12, 9, 0.7), (4, -10, 8, 12, 8, 0.7), (8, -6, 5, 7, 5, 0.8)],
                paint=True, region=BODY, part="Upper Fairing")
        m.add("Fairing Headlight", "Box", (x + 15, y, 0), (1.5, 5, 9), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -15), edge=0.6,
              part="Headlight")
        m.add("Windshield Glass", "Box", (x + 6, y + 14, 0), (1, 14, 16), SMOKE, region=BODY, finish=GLASSF, rot=(0, 0, 24), edge=0.6,
              part="Windshield")
        m.add("Speedometer", "Round", (x + 1, y + 8, 0), (5, 3, 5), BLACK, region=BODY, rot=(0, 0, -25), smooth=True)
    elif not mx and not supermoto:
        headlight(m, s)
    elif supermoto:
        m.add("Speedometer", "Round", (fork_point(s, 0.95)[0], fork_point(s, 0.95)[1] + 3, 0), (5, 3, 5), BLACK, region=BODY,
              rot=(0, 0, -25), smooth=True)
    if not mx:
        mirrors(m, s, grips)
        tail(m, s, s["axr"] - 14, s["yr"] + 22)
    # ---- upgrades (dirt and dual-sport list) ----
    if motor == "2t":
        port2 = port
        m.tube("Pro Chamber Pipe", [(port2[0], port2[1], -2), (port2[0] + 7, port2[1] - 3, -6), (ex + 9, ey + 12, -11),
                                    (ex - 10, ey + 19, -12), (-24, sy - 4, -11)], 5.6, (0.55, 0.56, 0.58), region=ENGINE,
               part="Performance Expansion Chamber")
        m.add("Pro Chamber Belly", "Ball", (ex - 1, ey + 15, -12), (26, 10.5, 10.5), (0.55, 0.56, 0.58), region=ENGINE,
              rot=(0, 0, -14), smooth=True, part="Performance Expansion Chamber")
    else:
        m.add("Sport Muffler", "Round", (-37, sy - 1, -11), (7, 22, 7), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 74),
              smooth=True, part="Slip-on Exhaust")
    if s["bars"] != "mx":
        mx_ = bars(m, s, style="mx", part="Motocross Bars")
        m.add("Bar Pad", "Round", ((ends[0] + mx_[0]) / 2 + 2, mx_[1] - 1, 0), (2.8, 10, 2.8), RED, region=GEAR, rot=(90, 0, 0),
              smooth=True, part="Motocross Bars")
    for side, z in (("Left", 1), ("Right", -1)):
        m.shell(f"{side} Hand Guard", (ends[0] + 1, ends[1] + 1, z * (abs(ends[2]) + 1)), [(-4, -2, 2, 1, 1, 0.8), (3, -3, 3, 1.5, 1, 0.8)],
                color=WHITE, region=BODY, part="Hand Guards")
    if s["tank"] != "bigdirt" and not adventure:
        tank(m, s, style="bigdirt", name="Big Tank Shell", part="Big Tank")
        for p in m.pieces:
            if p.get("part") == "Big Tank" and p["shape"] == "Shell":
                p["paint"], p["color"] = False, [0.92, 0.90, 0.80]
    if not (mx or supermoto):
        fx, fy = fork_point(s, 0.98)
        fender(m, "High Fender Blade", fx + 4, fy - 4, 6, 7.5, 200, 340, thick=1.4, gap=0, paint=False, color=WHITE,
               part="High Front Fender")
    if not mx:
        if adventure:
            for side, z in (("Left", 1), ("Right", -1)):
                m.add(f"{side} Aluminum Case", "Box", (s["axr"] + 2, s["yr"] + 12, z * 16), (22, 18, 9), ALLOY, region=BODY, edge=1,
                      part="Aluminum Cases")
                m.tube(f"{side} Crash Bar", [(ex + 14, ey + 18, z * 10), (ex + 12, ey + 6, z * 26), (ex + 2, G + 12, z * 12)], 2.0,
                       BLACK, region=BODY, part="Crash Bars")
            m.add("Adventure Screen Glass", "Box", (fork_point(s, 0.88)[0] + 6, fork_point(s, 0.88)[1] + 18, 0), (1, 20, 18),
                  GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 18), edge=0.6, part="Adventure Screen")
        else:
            m.add("Rear Rack Plate", "Box", (s["axr"] - 6, sy + 4, 0), (20, 1.2, 12), BLACK, region=BODY, edge=0.5,
                  part="Rack and Panniers")
            for side, z in (("Left", 1), ("Right", -1)):
                m.add(f"{side} Pannier", "Box", (s["axr"] - 4, sy - 6, z * 11), (16, 12, 5), (0.30, 0.24, 0.16), region=BODY,
                      edge=1.5, part="Rack and Panniers")
    if supermoto:
        wheel(m, s, "Front", tyre_part="Knobby Front Tire", tread="knobby", spokes=36, part="_k_f")
        wheel(m, s, "Rear", tyre_part="Knobby Rear Tire", tread="knobby", spokes=36, part="_k_r")
        m.pieces = [p for p in m.pieces if p.get("part") not in ("_k_f", "_k_r")]
        for p in m.pieces:
            if p.get("part") in ("Knobby Front Tire", "Knobby Rear Tire"):
                p["part"] = "Knobby Tires"
    elif s["tread"] == "knobby" and not mx:
        wheel(m, s, "Front", tyre_part="Supermoto Front", spokes=5, part="_s_f", size=(19.2, 7.5))
        wheel(m, s, "Rear", tyre_part="Supermoto Rear", spokes=5, part="_s_r", size=(19.8, 10))
        for p in m.pieces:
            if p.get("part") in ("_s_f", "_s_r", "Supermoto Front", "Supermoto Rear"):
                p["part"] = "Supermoto Wheels"
    if mx:  # works-bike bits: guards over the shrouds, a damper on the top clamp
        hx3, hy3 = s["head"]
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Radiator Guard", "Box", (hx3 - 14, hy3 - 22, z * 10.6), (12, 10, 0.6), ALLOY, region=BODY, edge=0.3,
                  part="Radiator Guards")
        m.add("Steering Damper Body", "Round", (hx3 - 6, hy3 + 1, 0), (2.2, 10, 2.2), GOLDEN, region=GEAR, rot=(90, 0, 0),
              smooth=True, part="Steering Damper")
    m.add("Fork Brace Plate", "Box", (fork_point(s, 0.5)[0] + 1, fork_point(s, 0.5)[1], 0), (5, 1.6, s["wf"] + 8), ALLOY,
          region=GEAR, rot=(0, 0, -s["rake"]), edge=0.5, part="Fork Brace")
    custom = {"Performance Expansion Chamber", "Slip-on Exhaust", "Hand Guards", "Big Tank", "Rack and Panniers",
              "High Front Fender", "Motocross Bars", "Aluminum Cases", "Crash Bars", "Adventure Screen", "Knobby Tires",
              "Supermoto Wheels", "Fork Brace", "Radiator Guards", "Steering Damper"}
    swaps = [("Expansion Chamber", ["Performance Expansion Chamber"]), ("Muffler", ["Slip-on Exhaust"]), ("Fuel Tank", ["Big Tank"]),
             ("Front Fender", ["High Front Fender"]), ("Handlebars", ["Motocross Bars"]), ("Windshield", ["Adventure Screen"]),
             (["Front Tire", "Rear Tire"], ["Knobby Tires"]), (["Front Wheel", "Rear Wheel", "Front Tire", "Rear Tire"], ["Supermoto Wheels"])]
    deps = [("Skid Plate", "remove", []), ("Crankcase", "remove", ["Skid Plate"]), ("Muffler", "attach", []),
            ("Knobby Tires", "attach", ["Front Wheel", "Rear Wheel"]), ("Front Wheel", "remove", ["Knobby Tires"]),
            ("Rear Wheel", "remove", ["Knobby Tires", "Drive Shaft"]), ("Supermoto Wheels", "attach", ["Fork Legs", "Swingarm"]),
            ("Final Drive", "attach", ["Rear Wheel"]), ("Rear Wheel", "remove", ["Final Drive"]),
            ("Drive Shaft", "attach", ["Swingarm"]), ("Swingarm", "remove", ["Drive Shaft"]),
            ("Radiator Shrouds", "attach", ["Radiator"]), ("Radiator", "remove", ["Radiator Shrouds"])]
    return finish_rules(m, swaps, deps, custom)


# ------------------------------------------------------------------------------------------------------------------
# Full-fairing tourers (Gold Wing, R1200RT): a big fairing, hard bags, a trunk, shaft drive

def tourer(name, engine, s, *, motor="boxer", trunk=True, screen_h=18):
    from bikekit import engine_boxer
    m = BikeModel(name, engine)
    frame(m, s)
    wheel(m, s, "Front")
    wheel(m, s, "Rear")
    brakes(m, s)
    fork(m, s)
    swingarm(m, s, color=SILVER)
    mono_shock(m, s)
    shaft_drive(m, s)
    pegs(m, s)
    kickstand(m, s)
    ex, ey = s["crank"]
    sx, sy = s["seat"]
    hx, hy = s["head"]
    heads = engine_boxer(m, s)
    for k, (x, y, z) in enumerate(heads):
        m.tube(f"Header {k + 1}", [(x, y, z), (x + 4, y - 6, z * 0.9), (ex + 6, G + 9, z * 0.4), (ex - 10, G + 10, z * 0.5)], 3.0,
               SILVER if motor == "boxer" else CHROME, region=ENGINE, part="Exhaust Headers")
    for side, z in (("Left", 1), ("Right", -1)) if motor == "flat6" else (("Right", -1),):
        m.add(f"{side} Muffler Can", "Round", (-30, G + 18, z * 13), (8, 30, 8), CHROME if motor == "flat6" else SILVER,
              region=ENGINE, rot=(0, 0, 80), smooth=True, part="Mufflers")
    if motor == "flat6":  # the Gold Wing's flat six: a third cylinder pair hidden under covers, chrome engine covers
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Engine Cover", "Ball", (ex + 2, ey + 4, z * 18), (26, 14, 4), CHROME, region=ENGINE, smooth=True,
                  part="Lower Fairings")
    tank(m, s)
    seat(m, s)
    m.add("Backrest Pad", "Box", (sx - 18, sy + 12, 0), (2.5, 10, 12), BLACK, region=BODY, rot=(0, 0, 10), edge=1, part="Backrest")
    # big fairing: nose, wide sides down to the engine, a tall screen
    m.shell("Fairing Nose", (hx + 8, hy - 6, 0), [(-14, -18, 10, 18, 14, 0.7), (-2, -17, 10, 17, 13, 0.7), (8, -13, 8, 13, 9, 0.75),
                                                  (14, -7, 3, 7, 4, 0.8)], paint=True, region=BODY, part="Upper Fairing")
    for side, z in (("Left", 1), ("Right", -1)):
        m.shell(f"{side} Side Fairing", (hx - 14, hy - 26, z * 15), [(-12, -4, 6, 1.2, 1.2, 0.8), (-2, -16, 10, 2.4, 1.8, 0.7),
                                                                     (8, -18, 12, 2.8, 2, 0.7), (14, -10, 13, 2, 1.6, 0.8)],
                paint=True, region=BODY, part="Side Fairings")
        m.add(f"{side} Headlight", "Box", (hx + 20, hy - 8, z * 5), (2, 5, 8), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -25),
              edge=0.8, part="Headlight")
        m.add(f"{side} Mirror Head", "Ball", (hx + 6, hy + 6, z * 19), (6, 4, 7), PAINT, paint=True, region=BODY, smooth=True,
              part="Mirrors")
        m.add(f"{side} Front Signal", "Ball", (hx + 10, hy + 4, z * 20), (3, 2, 3), AMBER, region=BODY, finish=LIGHT, smooth=True,
              part="Turn Signals")
        m.shell(f"{side} Saddlebag", (s["axr"] + 4, s["yr"] + 10, z * 15), [(-14, -9, 8, 5, 5, 0.85), (0, -10, 9, 6, 6, 0.85),
                                                                             (13, -9, 7, 5, 5, 0.85)], paint=True, region=BODY,
                part="Saddlebags")
    m.add("Windshield Glass", "Box", (hx + 10, hy + 10, 0), (1.2, screen_h, 24), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 32),
          edge=1, part="Windshield")
    m.add("Instrument Pod", "Box", (hx + 2, hy + 4, 0), (4, 5, 14), BLACK, region=BODY, rot=(0, 0, -30), edge=1, part="Speedometer")
    if trunk:
        m.shell("Trunk Box", (s["axr"] - 6, sy + 14, 0), [(-10, -8, 8, 13, 13, 0.85), (0, -9, 9, 14, 14, 0.85), (9, -8, 7, 12, 12, 0.85)],
                paint=True, region=BODY, part="Trunk")
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 10, 20, 150, thick=1.5, gap=1.2)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 11, 40, 160, thick=1.4, gap=1.6, paint=False, color=BLACK)
    ends = bars(m, s)
    master_cylinder(m, s, (ends[0], ends[1], -abs(ends[2])))
    tail(m, s, s["axr"] - 22, sy + 4)
    # ---- upgrades (touring list) ----
    m.add("Tall Screen Glass", "Box", (hx + 9, hy + 14, 0), (1.2, screen_h + 10, 26), GLASS, region=BODY, finish=GLASSF,
          rot=(0, 0, 28), edge=1, part="Adventure Screen")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Fog Light", "Round", (ex + 18, ey + 6, z * 12), (5, 3, 5), CHROME, region=BODY, rot=(0, 0, -90), smooth=True,
              part="Fog Lights")
        m.add(f"{side} Heated Grip", "Round", (ends[0] - 1.2, ends[1], z * (abs(ends[2]) + 2.8)), (3.2, 6.5, 3.2), DARK, region=GEAR,
              rot=(90, 0, 0), smooth=True, part="Heated Grips")
        m.tube(f"{side} Crash Bar", [(ex + 16, ey + 18, z * 12), (ex + 14, ey + 6, z * 26), (ex + 2, G + 12, z * 14)], 2.0, CHROME,
               region=BODY, part="Crash Bars")
    m.add("Sport Exhaust Can", "Round", (-32, G + 20, -14), (7, 26, 7), (0.25, 0.25, 0.28), region=ENGINE, rot=(0, 0, 76),
          smooth=True, part="Sport Exhaust")
    for k, (x, y, z) in enumerate(heads):
        m.add(f"Chrome Valve Cover {k + 1}", "Box", (x - 5, y + 1, z * 1.22), (10.5, 9.5, 2.6), CHROME, region=ENGINE, edge=1,
              part="Chrome Package")
    custom = {"Adventure Screen", "Fog Lights", "Heated Grips", "Crash Bars", "Sport Exhaust", "Chrome Package"}
    swaps = [("Windshield", ["Adventure Screen"]), (["Mufflers"], ["Sport Exhaust"]), ("Valve Cover", ["Chrome Package"])]
    deps = [("Windshield", "attach", ["Upper Fairing"]), ("Upper Fairing", "remove", ["Windshield", "Adventure Screen", "Mirrors"]),
            ("Adventure Screen", "attach", ["Upper Fairing"]), ("Trunk", "attach", ["Rear Fender"]),
            ("Final Drive", "attach", ["Rear Wheel"]), ("Rear Wheel", "remove", ["Final Drive"]),
            ("Drive Shaft", "attach", ["Swingarm"]), ("Swingarm", "remove", ["Drive Shaft"]),
            ("Heated Grips", "attach", ["Handlebars"]), ("Sport Exhaust", "attach", ["Exhaust Headers"])]
    return finish_rules(m, swaps, deps, custom, bolts={"Saddlebags": 4, "Trunk": 4, "Side Fairings": 6, "Oil Pan": 8, "Lower Fairings": 4,
                                                                  "Rear Fender": 4, "Final Drive": 4})


# ------------------------------------------------------------------------------------------------------------------
# Scooters and step-throughs (Vespa, Ruckus, Super Cub)

def _wheel_at(m, name, x, y, z, R, w, n, rim=ALLOY, tread_knobby=False, wheel_part=None, tyre_part=None):
    from bikekit import TREAD, PLAIN
    m.add(f"{name} Rim", "Wheel", (x, y, z), (2 * R, 2 * R, w), rim, region=GEAR, spokes=n, tire=2, part=wheel_part)
    m.add(f"{name} Rubber", "Wheel", (x, y, z), (2 * R, 2 * R, w), TIRE, region=GEAR, spokes=n, tire=1,
          finish=TREAD if tread_knobby else PLAIN, part=tyre_part)


def _fender_at(m, name, x, y, r, w, a0, a1, z, thick=1.6, gap=1.6, paint=True, color=PAINT, part=None, n=16):
    ro, ri = r + gap + thick, r + gap
    pts = [(x + ro * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + ro * math.sin(math.radians(a0 + (a1 - a0) * i / n)))
           for i in range(n + 1)]
    pts += [(x + ri * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + ri * math.sin(math.radians(a0 + (a1 - a0) * i / n)))
            for i in range(n, -1, -1)]
    kw = dict(paint=paint, smooth=True, region=BODY, color=color)
    if part:
        kw["part"] = part
    m.outline(name, pts[::-1], z - w / 2, z + w / 2, **kw)


def _swing_engine(m, s, cowl_color=BLACK, cylinder_fins=False):
    """A scooter's swing-arm engine: crankcase low in front of the rear wheel, the cylinder lying forward, the CVT
    case on the left reaching back to the axle, carb and air box above, muffler on the right."""
    ex, ey = s["crank"]
    ax, ay = s["axr"], s["yr"]
    m.add("Crankcase Body", "Ball", (ex, ey, -1), (16, 13, 13), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.add("CVT Case", "Ball", ((ex + ax) / 2 - 2, ay, 7), (ex - ax + 14, 12, 4.5), SILVER, region=ENGINE, smooth=True,
          part="CVT Cover")
    if cylinder_fins:
        for k in range(6):
            m.add(f"Barrel Fin {k + 1}", "Round", (ex + 9 + k * 1.8, ey - 2, 0), (11, 0.8, 11), SILVER, region=ENGINE,
                  rot=(0, 0, 90), smooth=True, part="Cylinder")
    m.add("Barrel Core", "Round", (ex + 13, ey - 2, 0), (8.5, 12, 8.5), DARK if cylinder_fins else SILVER, region=ENGINE,
          rot=(0, 0, 90), smooth=True, part="Cylinder")
    m.add("Head Core", "Box", (ex + 21, ey - 2, 0), (5, 10, 10), SILVER, region=ENGINE, edge=1.2, part="Cylinder Head")
    m.add("Valve Cover", "Box", (ex + 24.5, ey - 2, 0), (2.4, 8, 8), DARK, region=ENGINE, edge=0.8)
    m.add("Spark Plug", "Round", (ex + 21, ey + 4, 0), (1.5, 3, 1.5), WHITE, region=ENGINE, part="Spark Plugs")
    m.add("Fan Shroud", "Ball", (ex + 10, ey + 1, -7.5), (18, 12, 4), cowl_color, region=ENGINE, smooth=True, part="Engine Cowl")
    m.add("Carburetor Body", "Round", (ex + 6, ey + 9, 0), (4.5, 6, 4.5), ALLOY, region=ENGINE, rot=(0, 0, 70), smooth=True,
          part="Carburetor")
    m.add("Air Box", "Box", (ax + 12, ay + 12, 6), (18, 7, 6), BLACK, region=ENGINE, edge=1.5, part="Air Cleaner")
    m.tube("Intake Boot", [(ex + 4, ey + 11, 0), (ax + 20, ay + 12, 4)], 2.6, BLACK, region=ENGINE, part="Air Cleaner")
    m.add("Starter Motor", "Round", (ex - 2, ey + 8, -3), (4, 8, 4), DARK, region=ENGINE, special=2, rot=(90, 0, 0), smooth=True)
    m.add("Oil Filter", "Round", (ex + 2, ey - 6, -6), (3.5, 4, 3.5), (0.25, 0.25, 0.27), region=ENGINE, rot=(90, 0, 0), smooth=True)
    m.tube("Header Pipe", [(ex + 22, ey - 6, -1), (ex + 18, ey - 9, -4), (ex, ey - 8, -8), (ax + 12, ay - 3, -10)], 2.6, SILVER,
           region=ENGINE, part="Exhaust Headers")
    m.add("Muffler Can", "Round", (ax + 2, ay - 1, -11), (7, 22, 7), SILVER, region=ENGINE, rot=(0, 0, 82), smooth=True,
          part="Muffler")
    m.tube("Shock Body", [(ax + 2, ay + 4, -7), (ax + 10, ay + 22, -7)], 2.6, BLACK, region=GEAR, part="Rear Shocks")
    m.tube("Shock Spring", [(ax + 4, ay + 8, -7), (ax + 8, ay + 18, -7)], 4.0, RED if s.get("red_spring") else CHROME, region=GEAR,
           part="Rear Shocks")
    m.add("Rear Axle", "Round", (ax, ay, 0), (2, s["wr"] + 6, 2), CHROME, region=GEAR, rot=(90, 0, 0), part="Rear Wheel")
    m.add("Rear Brake Drum", "Round", (ax, ay, -(s["wr"] / 2 + 1)), (s["Rr"] * 0.9, 2.5, s["Rr"] * 0.9), ALLOY, region=GEAR,
          rot=(90, 0, 0), smooth=True, part="Rear Brake")


def scooter(name, engine, s, *, style="vespa"):
    """style vespa: steel body panels hide the engine; ruckus: bare frame, fat tires; cub: step-through underbone
    with a horizontal single, chain and swingarm."""
    m = BikeModel(name, engine)
    hx, hy = s["head"]
    sx, sy = s["seat"]
    ex, ey = s["crank"]
    ax, ay = s["axr"], s["yr"]
    c = s["frame_color"]
    first = len(m.pieces)
    m.add("Steering Head", "Round", (hx - 2, hy - 6, 0), (6, 14, 6), c, region=GEAR, rot=(0, 0, -s["rake"]), smooth=True)
    floor_y = s.get("floor", G + 18)
    if style == "ruckus":  # bare tube frame: a loop down to the floor rails, up to the seat, out to the back
        m.tube_pair("Floor Rail", [(hx - 3, hy - 10, 2), (hx - 10, floor_y + 2, 9), (sx + 14, floor_y, 10), (sx + 4, sy - 4, 8),
                                   (ax - 6, sy - 2, 6)], 3.0, color=c)
        m.tube("Front Loop", [(hx - 2, hy - 2, 0), (hx - 12, hy + 2, 0), (sx + 10, sy + 2, 0)], 3.0, c)
        m.tube_pair("Seat Post", [(sx + 10, sy + 1, 0.5), (sx + 4, sy - 4, 8)], 2.4, color=c)
    else:  # spine down through the step-through and back up under the seat (hidden by bodywork on a Vespa)
        m.tube("Spine", [(hx - 2, hy - 10, 0), (hx - 10, floor_y + 6, 0), (sx + 18, floor_y + 2, 0), (sx + 4, sy - 10, 0),
                         (ax - 4, sy - 6, 0)], 5.5 if style == "cub" else 4.0, c)
        m.tube_pair("Seat Rail", [(sx + 8, sy - 8, 3), (ax - 4, sy - 4, 4)], 2.2, color=c)
    fix(m, [p["name"] for p in m.pieces[first:]])
    n_f, n_r = s["spokes"]
    rim = s.get("rim", ALLOY if n_f <= 8 else CHROME)
    wheel(m, s, "Front", color=rim)
    wheel(m, s, "Rear", color=rim)
    fork(m, s, color=s.get("fork_color", GRAY))
    if s["front_brake"] == "disc":
        d = s["Rf"] * 1.2
        m.add("Front Brake Disc", "Wheel", (s["axf"], s["yf"], s["wf"] / 2 + 1.2), (d, d, 0.8), SILVER, region=GEAR, spokes=6)
        m.add("Front Brake Caliper", "Box", (s["axf"] - d * 0.36, s["yf"] + d * 0.32, s["wf"] / 2 + 2.8), (5, 7, 3), DARK,
              region=GEAR, edge=1, rot=(0, 0, 40), part="Front Brake")
    else:
        m.add("Front Brake Drum", "Round", (s["axf"], s["yf"], s["wf"] / 2 + 1), (s["Rf"] * 0.75, 3, s["Rf"] * 0.75), ALLOY,
              region=GEAR, rot=(90, 0, 0), smooth=True, part="Front Brake")
    if style == "cub":  # horizontal single in the frame, chain in a case, swingarm, twin shocks
        swingarm(m, s, color=BLACK)
        twin_shocks(m, s, spring=BLACK)
        chain(m, s, cover=True)
        pegs(m, s)
        kickstand(m, s)
        m.add("Crankcase Body", "Ball", (ex, ey, 0), (20, 15, 13), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
        m.add("Clutch Cover", "Round", (ex - 2, ey, -7), (12, 2, 12), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
        m.add("Stator Cover", "Round", (ex + 2, ey, 7), (9, 2, 9), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
        a = math.radians(12)
        for k in range(6):
            t = 8 + k * 1.8
            m.add(f"Barrel Fin {k + 1}", "Round", (ex + math.cos(a) * t, ey + 2 + math.sin(a) * t, 0), (11, 0.8, 11), SILVER,
                  region=ENGINE, rot=(0, 0, 78), smooth=True, part="Cylinder")
        m.add("Barrel Core", "Round", (ex + math.cos(a) * 12, ey + 2 + math.sin(a) * 12, 0), (8, 12, 8), DARK, region=ENGINE,
              rot=(0, 0, 78), smooth=True, part="Cylinder")
        hdx, hdy = ex + math.cos(a) * 21, ey + 2 + math.sin(a) * 21
        for k in range(3):
            m.add(f"Head Fin {k + 1}", "Round", (hdx + k * 1.6, hdy + k * 0.35, 0), (12 - k, 0.8, 12 - k), SILVER, region=ENGINE,
                  rot=(0, 0, 78), smooth=True, part="Cylinder Head")
        m.add("Head Core", "Round", (hdx + 1.5, hdy + 0.3, 0), (8, 5, 8), SILVER, region=ENGINE, rot=(0, 0, 78), smooth=True,
              part="Cylinder Head")
        m.add("Valve Cover", "Round", (hdx + 1, hdy + 5, 0), (5, 2, 5), SILVER, region=ENGINE, smooth=True)
        m.add("Spark Plug", "Round", (hdx, hdy - 4, -4), (1.4, 2.6, 1.4), WHITE, region=ENGINE, rot=(90, 0, 0), part="Spark Plugs")
        m.add("Carburetor Body", "Round", (ex + 4, ey + 11, 0), (4, 5, 4), ALLOY, region=ENGINE, rot=(0, 0, 80), smooth=True,
              part="Carburetor")
        m.add("Air Box", "Box", (sx + 14, sy - 12, 0), (10, 9, 10), BLACK, region=ENGINE, edge=1.5, part="Air Cleaner")
        m.tube("Intake Boot", [(ex + 1, ey + 12, 0), (sx + 18, sy - 14, 0)], 2.6, BLACK, region=ENGINE, part="Air Cleaner")
        m.tube("Kick Lever", [(ex - 4, ey + 2, -8), (ex - 10, ey + 5, -10), (ex - 16, ey + 6, -10.5)], 1.4, CHROME, region=ENGINE,
               special=2)
        m.tube("Header Pipe", [(hdx + 2, hdy - 4, -1), (hdx, hdy - 8, -4), (ex, G + 8, -6), (ax + 10, G + 10, -8)], 2.6, CHROME,
               region=ENGINE, part="Exhaust Headers")
        m.add("Muffler Can", "Round", (ax + 2, G + 11, -8.5), (6, 22, 6), CHROME, region=ENGINE, rot=(0, 0, 86), smooth=True,
              part="Muffler")
        m.add("Oil Filter", "Round", (ex + 6, ey - 6, 5), (3, 3, 3), SILVER, region=ENGINE, smooth=True)
    else:
        _swing_engine(m, s, cowl_color=PAINT if style == "vespa" else BLACK, cylinder_fins=style == "ruckus")
        m.tube("Center Stand Leg", [(ex - 4, G + 8, 7), (ex - 6, G + 1, 9), (ex - 6, G + 1, -9), (ex - 4, G + 8, -7)], 1.6, BLACK,
               region=GEAR, part="Center Stand")
    m.add("Ignition Coil", "Round", (sx + 18, sy - 14, 3), (3, 6, 3), BLACK, region=ENGINE, rot=(0, 0, 90), smooth=True)
    m.add("Battery", "Box", (sx + 10, sy - 10, -3), (5, 6, 6), BLACK, region=ENGINE, edge=1)
    m.add("Fuel Tank Body", "Box", (sx - 6, sy - 5, 0), (16, 5, 12), BLACK if style != "cub" else DARK, region=BODY, edge=1.5,
          part="Fuel Tank")
    # ---- body ----
    if style == "vespa":
        seat(m, s, style="dual")
        for side, z in (("Left", 1), ("Right", -1)):
            m.shell(f"{side} Side Cowl", (sx - 2, sy - 13, z * 9.5), [(-22, -10, 8, 3, 4, 0.85), (-10, -14, 11, 5.5, 6, 0.85),
                                                                       (6, -14, 11, 6, 6.5, 0.85), (18, -10, 9, 4, 5, 0.85),
                                                                       (22, -4, 6, 2, 3, 0.9)],
                    paint=True, region=BODY, part="Body Panels")
        m.shell("Tunnel Cover", ((hx - 10 + sx + 18) / 2, floor_y + 5, 0), [(-14, -3, 4, 5, 3, 0.8), (14, -3, 8, 5, 4, 0.8)],
                paint=True, region=BODY, part="Body Panels")
        m.shell("Leg Shield Panel", (hx - 8, (floor_y + hy - 6) / 2, 0), [(-4, -(hy - floor_y) / 2 + 2, (hy - floor_y) / 2 - 4, 16, 11, 0.55),
                                                                         (0, -(hy - floor_y) / 2 + 1, (hy - floor_y) / 2 - 3, 17, 12, 0.55),
                                                                         (3, -(hy - floor_y) / 2 + 2, (hy - floor_y) / 2 - 5, 15, 10, 0.6)],
                paint=True, region=BODY, part="Leg Shield")
        m.shell("Horn Grille Cover", (hx - 2, hy - 18, 0), [(-2, -5, 6, 4, 3, 0.8), (2, -4, 5, 3, 2, 0.8)], paint=True, region=BODY,
                part="Horn Cover")
        _fender_at(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 9, 20, 165, 0, thick=1.6, gap=1.6)
        m.add("Floor Mat", "Box", ((hx - 10 + sx + 18) / 2, floor_y, 0), (hx - sx - 28, 1.4, 24), BLACK, region=BODY, edge=0.6,
              part="Floor Panel")
        m.add("Radiator Core", "Box", (hx - 2, floor_y + 4, 0), (2, 8, 14), (0.15, 0.15, 0.16), region=ENGINE, edge=0.5, part="Radiator")
        m.tube("Coolant Hose", [(hx - 3, floor_y + 2, -5), (ex + 22, ey + 2, -4)], 1.6, BLACK, region=ENGINE, part="Coolant Hoses")
    elif style == "ruckus":
        m.shell("Solo Pad", (sx + 2, sy + 1.5, 0), [(-10, -1.5, 2, 6, 6, 0.9), (0, -2, 2.5, 7, 7, 0.9), (10, -1.5, 2, 6, 5, 0.9)],
                color=BLACK, region=BODY, part="Seat")
        m.add("Floor Grate", "Box", (sx + 30, floor_y + 1, 0), (24, 1.2, 18), DARK, region=BODY, edge=0.4, part="Floor Panel")
        m.shell("Nose Cowl", (hx - 4, hy - 12, 0), [(-6, -8, 6, 5, 4, 0.8), (2, -10, 7, 6, 5, 0.8), (6, -6, 4, 4, 3, 0.85)],
                color=BLACK, region=BODY, part="Body Panels")
        _fender_at(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 10, 30, 150, 0, thick=1.4, gap=1.8, paint=False, color=BLACK)
        _fender_at(m, "Rear Fender", ax, ay, s["Rr"], 10, 60, 150, 0, thick=1.4, gap=2.0, paint=False, color=BLACK)
    else:  # cub
        seat(m, s, style="solo")
        m.shell("Leg Shield Panel", (hx - 9, (floor_y + hy - 8) / 2, 0), [(-3, -(hy - floor_y) / 2 + 4, (hy - floor_y) / 2 - 6, 14, 10, 0.6),
                                                                         (2, -(hy - floor_y) / 2 + 4, (hy - floor_y) / 2 - 6, 15, 10, 0.6)],
                color=WHITE, region=BODY, part="Leg Shield")
        m.shell("Center Cover", (sx + 16, sy - 10, 0), [(-12, -6, 6, 5, 4, 0.85), (0, -7, 6, 6, 5, 0.85), (12, -5, 6, 5, 4, 0.85)],
                paint=True, region=BODY, part="Body Panels")
        _fender_at(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 7, 20, 160, 0, thick=1.4, gap=1.4)
        _fender_at(m, "Rear Fender", ax, ay, s["Rr"], 8, 10, 175, 0, thick=1.4, gap=1.8)
        m.add("Rack Plate", "Box", (ax + 2, sy + 1, 0), (20, 1.2, 12), BLACK, region=BODY, edge=0.4, part="Cargo Rack")
        m.tube_pair("Rack Strut", [(ax + 8, sy, 6), (ax - 2, ay + 18, 6)], 1.2, color=BLACK, region=BODY, part="Cargo Rack")
    # bars and headlight: a Vespa/Cub hides both in a painted headset; the Ruckus has a twin-lamp pod on the frame
    ends = bars(m, s)
    tx, ty = fork_point(s, 1.0)
    if style == "ruckus":
        m.add("Lamp Pod", "Box", (hx + 4, hy - 4, 0), (6, 6, 14), BLACK, region=BODY, edge=1, part="Headlight")
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Lamp Lens", "Box", (hx + 7.2, hy - 4, z * 3.5), (0.6, 4, 5), WHITE, region=BODY, finish=LIGHT, edge=0.3,
                  part="Headlight")
            m.add(f"{side} Front Signal", "Ball", (hx + 4, hy - 9, z * 8), (3, 2.4, 2.4), AMBER, region=BODY, finish=LIGHT, smooth=True,
                  part="Turn Signals")
        m.add("Speedometer", "Round", (tx - 2, ty + 8, 0), (5, 2.5, 5), BLACK, region=BODY, rot=(0, 0, -25), smooth=True)
    else:
        m.shell("Headset Cover", (tx, ty + 6, 0), [(-6, -3, 3, 7, 5, 0.85), (0, -4, 4, 9, 6, 0.85), (6, -3, 2, 6, 4, 0.85)],
                paint=True, region=BODY, part="Headset")
        m.add("Headlight Lens", "Round", (tx + 6.5, ty + 6, 0), (6.5, 1, 6.5), WHITE, region=BODY, finish=LIGHT, rot=(0, 0, -90),
              smooth=True, part="Headlight")
        m.add("Speedometer", "Round", (tx - 3, ty + 9.5, 0), (5, 1.6, 5), BLACK, region=BODY, rot=(0, 0, -20), smooth=True)
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Front Signal", "Ball", (tx + 4, ty + 6, z * 8), (3, 2.4, 2.4), AMBER, region=BODY, finish=LIGHT, smooth=True,
                  part="Turn Signals")
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    if s["front_brake"] == "disc":
        master_cylinder(m, s, grips[1])
    mirrors(m, s, grips)
    tail(m, s, ax - 6 if style != "vespa" else sx - 26, sy - 2 if style != "cub" else sy + 2)
    # ---- upgrades (scooter list) ----
    m.add("Fly Screen Glass", "Box", (tx + 3, ty + 15, 0), (1, 14, 16), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 18), edge=0.6,
          part="Windshield")
    m.add("Sport Can", "Round", (ax + 2, (ay if style != "cub" else G + 11) + 1, -12), (6.5, 20, 6.5), (0.25, 0.25, 0.28),
          region=ENGINE, rot=(0, 0, 80), smooth=True, part="Slip-on Exhaust")
    m.add("Big Bore Barrel", "Round", (ex + (13 if style != "cub" else 11.7), ey + (-2 if style != "cub" else 4.5), 0),
          (10, 12, 10), (0.80, 0.25, 0.20), region=ENGINE, rot=(0, 0, 90 if style != "cub" else 78), smooth=True, part="Big Bore Kit")
    m.add("Pod Filter", "Round", (ex + 2, ey + 13, 4), (5, 6, 5), RED, region=ENGINE, rot=(0, 0, 60), smooth=True,
          part="Performance Air Filter")
    if style == "cub":
        m.add("Basket Body", "Box", (tx + 9, ty - 6, 0), (10, 8, 14), (0.55, 0.56, 0.58), region=BODY, edge=0.6, part="Front Basket")
        wheel(m, s, "Front", tyre_part="Knobby Front Tire", tread="knobby", part="_k_f")
        wheel(m, s, "Rear", tyre_part="Knobby Rear Tire", tread="knobby", part="_k_r")
        m.pieces = [p for p in m.pieces if p.get("part") not in ("_k_f", "_k_r")]
        for p in m.pieces:
            if p.get("part") in ("Knobby Front Tire", "Knobby Rear Tire"):
                p["part"] = "Knobby Tires"
        extra = {"Front Basket", "Knobby Tires"}
    else:
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Spotlight", "Round", (hx + 2, hy - 14, z * 14), (5, 3, 5), CHROME, region=BODY, rot=(0, 0, -90),
                  smooth=True, part="Spotlights")
            m.tube(f"{side} Crash Bar", [(sx + 14, sy - 22, z * 13), (sx + 2, sy - 20, z * 17), (sx - 16, sy - 18, z * 14)], 1.6,
                   CHROME, region=BODY, part="Crash Bars")
        m.add("Backrest Pad", "Box", (sx - 22, sy + 8, 0), (2.5, 9, 11), BLACK, region=BODY, rot=(0, 0, 10), edge=1, part="Backrest")
        extra = {"Spotlights", "Crash Bars", "Backrest"}
        if style == "ruckus":
            mx_ = bars(m, s, style="ape", part="Ape Hangers")
            m.add("Rack Plate", "Box", (ax + 2, sy + 4, 0), (18, 1.2, 12), BLACK, region=BODY, edge=0.4, part="Cargo Rack")
            for p in m.pieces:
                if p.get("part") == "Rear Shocks" and p["name"] == "Shock Body":
                    pass
            m.tube("Low Shock Body", [(ax + 2, ay + 4, -9.5), (ax + 12, ay + 18, -9.5)], 2.6, BLACK, region=GEAR, part="Lowered Shocks")
            extra |= {"Ape Hangers", "Cargo Rack", "Lowered Shocks"}
    custom = {"Windshield", "Slip-on Exhaust", "Big Bore Kit", "Performance Air Filter"} | extra
    swaps = [("Muffler", ["Slip-on Exhaust"]), ("Cylinder", ["Big Bore Kit"]), ("Air Cleaner", ["Performance Air Filter"]),
             ("Handlebars", ["Ape Hangers"]), ("Rear Shocks", ["Lowered Shocks"]), (["Front Tire", "Rear Tire"], ["Knobby Tires"])]
    deps = [("Crankcase", "remove", ["Body Panels", "CVT Cover", "Rear Shocks", "Lowered Shocks", "Center Stand", "Engine Cowl",
                                     "Cylinder", "Big Bore Kit"]),
            ("Big Bore Kit", "attach", ["Crankcase"]), ("Cylinder", "remove", ["Cylinder Head", "Engine Cowl"]),
            ("Big Bore Kit", "remove", ["Cylinder Head", "Engine Cowl"]), ("Cylinder Head", "attach", ["Cylinder", "Big Bore Kit"]),
            ("Air Cleaner", "remove", ["Body Panels"]), ("Fuel Tank", "remove", ["Seat", "Body Panels"]),
            ("Rear Wheel", "remove", ["Muffler", "Slip-on Exhaust", "Rear Brake"]), ("Slip-on Exhaust", "attach", ["Exhaust Headers"]),
            ("Leg Shield", "remove", ["Horn Cover", "Floor Panel", "Spotlights", "Front Basket"]), ("Horn Cover", "attach", ["Leg Shield"]),
            ("Headlight", "attach", ["Headset"]), ("Headset", "remove", ["Headlight", "Speedometer", "Windshield"]),
            ("Handlebars", "remove", ["Headset"]), ("Windshield", "attach", ["Headset", "Handlebars"]),
            ("Crash Bars", "attach", ["Body Panels"]), ("Body Panels", "remove", ["Crash Bars"]), ("Backrest", "attach", ["Seat"]),
            ("Lowered Shocks", "attach", ["Crankcase"]), ("Rear Shocks", "attach", ["Crankcase"]),
            ("Radiator", "remove", ["Coolant Hoses", "Leg Shield"]), ("Front Basket", "attach", ["Leg Shield"]),
            ("Cargo Rack", "attach", ["Rear Fender"]), ("Knobby Tires", "attach", ["Front Wheel", "Rear Wheel"]),
            ("Front Wheel", "remove", ["Knobby Tires"]), ("Rear Wheel", "remove", ["Knobby Tires"])]
    return finish_rules(m, swaps, deps, custom)


# ------------------------------------------------------------------------------------------------------------------
# Three-wheelers: the sidecar rig and the trike (stand on their own: "upright")

def sidecar_rig(name, engine, s):
    """Ural-style rig: an old boxer twin with shaft drive, round light, valanced fenders, and the sidecar on the right
    (body, frame, wheel, tire, fender are parts)."""
    from bikekit import engine_boxer
    m = BikeModel(name, engine)
    running_gear(m, s, shocks="twin")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("Chain", "Sprockets", "Kickstand")]
    shaft_drive(m, s)
    ex, ey = s["crank"]
    sx, sy = s["seat"]
    hx, hy = s["head"]
    heads = engine_boxer(m, s)
    for k, (x, y, z) in enumerate(heads):
        side = "Left" if z > 0 else "Right"
        m.tube(f"{side} Header", [(x, y, z), (x + 3, y - 7, z * 1.05), (ex - 4, G + 9, z * 0.6), (-26, G + 13, z * 0.62)], 2.8, CHROME,
               region=ENGINE, part="Exhaust Headers")
        m.add(f"{side} Muffler Can", "Round", (-34, G + 14, z * 0.62), (6, 20, 6), CHROME, region=ENGINE, rot=(0, 0, 84),
              smooth=True, part="Mufflers")
    tank(m, s)
    seat(m, s)
    fender(m, "Front Fender", s["axf"], s["yf"], s["Rf"], 9, 20, 160, thick=1.4, gap=1.4)
    fender(m, "Rear Fender", s["axr"], s["yr"], s["Rr"], 10, 10, 175, thick=1.4, gap=1.8)
    headlight(m, s)
    ends = bars(m, s)
    grips = [(ends[0], ends[1], abs(ends[2])), (ends[0], ends[1], -abs(ends[2]))]
    master_cylinder(m, s, grips[1])
    mirrors(m, s, grips)
    tail(m, s, s["axr"] - 16, s["yr"] + 16)
    # the sidecar, on the right (-z)
    zc, zw = -50, -66
    cx = s.get("car_x", -12)
    R, w = s["Rr"], s["wr"]
    m.tube("Sidecar Front Strut", [(ex + 14, G + 14, -6), (ex + 12, G + 16, -30), (cx + 34, G + 18, zc)], 3.0, BLACK, region=GEAR,
           part="Sidecar Frame")
    m.tube("Sidecar Rear Strut", [(s["pivot"][0] - 4, s["pivot"][1] + 6, -7), (cx - 20, G + 22, -30), (cx - 34, G + 20, zc)], 3.0,
           BLACK, region=GEAR, part="Sidecar Frame")
    m.tube("Sidecar Rail", [(cx + 38, G + 18, zc), (cx, G + 17, zc - 2), (cx - 40, G + 19, zc)], 3.2, BLACK, region=GEAR,
           part="Sidecar Frame")
    m.tube("Sidecar Axle Arm", [(cx - 10, G + 18, zc - 2), (cx, s["yr"], zw + w / 2 + 2)], 3.0, BLACK, region=GEAR, part="Sidecar Frame")
    m.add("Sidecar Axle", "Round", (cx, s["yr"], zw), (2, w + 6, 2), CHROME, region=GEAR, rot=(90, 0, 0), part="Sidecar Wheel")
    _wheel_at(m, "Sidecar Wheel", cx, s["yr"], zw, R, w, s["spokes"][1], rim=CHROME, wheel_part="Sidecar Wheel",
              tyre_part="Sidecar Tire")
    _fender_at(m, "Sidecar Fender", cx, s["yr"], R, w + 3, 20, 165, zw, thick=1.4, gap=1.8, part="Sidecar Fender")
    m.shell("Sidecar Tub", (cx - 2, G + 34, zc - 4), [(-40, -10, 8, 9, 11, 0.85), (-28, -12, 12, 12, 13, 0.85), (0, -13, 12, 13, 14, 0.85),
                                                      (22, -12, 10, 11, 12, 0.85), (36, -7, 5, 6, 6, 0.9)],
            paint=True, region=BODY, part="Sidecar Body")
    m.add("Sidecar Cushion", "Box", (cx - 10, G + 45, zc - 4), (18, 2.5, 18), BLACK, region=BODY, edge=1.2, part="Sidecar Body")
    m.add("Spare Wheel Tire", "Wheel", (cx - 46, G + 38, zc - 4), (30, 30, 6), TIRE, region=BODY, spokes=3, tire=1, rot=(0, 0, 0),
          part="Sidecar Body")
    # ---- upgrades (sidecar list) ----
    m.add("Sidecar Screen Glass", "Box", (cx + 18, G + 52, zc - 4), (1, 10, 22), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 30),
          edge=0.6, part="Sidecar Screen")
    m.add("Windshield Glass", "Box", (fork_point(s, 0.9)[0] + 5, fork_point(s, 0.9)[1] + 16, 0), (1, 18, 20), GLASS, region=BODY,
          finish=GLASSF, rot=(0, 0, 20), edge=0.6, part="Windshield")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Spotlight", "Round", (hx + 6, hy - 22, z * 9), (5, 3, 5), CHROME, region=BODY, rot=(0, 0, -90), smooth=True,
              part="Spotlights")
        m.tube(f"{side} Crash Bar", [(ex + 16, ey + 18, z * 10), (ex + 14, ey + 6, z * 27), (ex + 2, G + 12, z * 12)], 2.0, BLACK,
               region=BODY, part="Crash Bars")
        m.add(f"{side} Heated Grip", "Round", (ends[0] - 1.2, ends[1], z * (abs(ends[2]) + 2.8)), (3.2, 6.5, 3.2), DARK, region=GEAR,
              rot=(90, 0, 0), smooth=True, part="Heated Grips")
    wheel(m, s, "Front", tyre_part="Knobby Front Tire", tread="knobby", part="_k_f")
    wheel(m, s, "Rear", tyre_part="Knobby Rear Tire", tread="knobby", part="_k_r")
    m.pieces = [p for p in m.pieces if p.get("part") not in ("_k_f", "_k_r")]
    for p in m.pieces:
        if p.get("part") in ("Knobby Front Tire", "Knobby Rear Tire"):
            p["part"] = "Knobby Tires"
    for k, (x, y, z) in enumerate(heads):
        m.add(f"Big Bore Barrel {k + 1}", "Round", (x - 5, y + 1, z * 0.68), (11, 9, 11), (0.80, 0.25, 0.20), region=ENGINE,
              rot=(90, 0, 0), smooth=True, part="Big Bore Kit")
    custom = {"Sidecar Screen", "Windshield", "Spotlights", "Crash Bars", "Heated Grips", "Knobby Tires", "Big Bore Kit"}
    swaps = [(["Front Tire", "Rear Tire"], ["Knobby Tires"]), ("Cylinders", ["Big Bore Kit"])]
    deps = [("Sidecar Body", "attach", ["Sidecar Frame"]), ("Sidecar Frame", "remove", ["Sidecar Body", "Sidecar Wheel", "Sidecar Fender"]),
            ("Sidecar Wheel", "attach", ["Sidecar Frame"]), ("Sidecar Tire", "attach", ["Sidecar Wheel"]),
            ("Sidecar Wheel", "remove", ["Sidecar Tire", "Sidecar Fender"]), ("Sidecar Fender", "attach", ["Sidecar Frame"]),
            ("Sidecar Screen", "attach", ["Sidecar Body"]), ("Sidecar Body", "remove", ["Sidecar Screen"]),
            ("Final Drive", "attach", ["Rear Wheel"]), ("Rear Wheel", "remove", ["Final Drive"]),
            ("Drive Shaft", "attach", ["Swingarm"]), ("Swingarm", "remove", ["Drive Shaft"]),
            ("Knobby Tires", "attach", ["Front Wheel", "Rear Wheel"]), ("Front Wheel", "remove", ["Knobby Tires"]),
            ("Rear Wheel", "remove", ["Knobby Tires"]), ("Big Bore Kit", "attach", ["Crankcase"]),
            ("Cylinder Head", "attach", ["Cylinders", "Big Bore Kit"]), ("Big Bore Kit", "remove", ["Cylinder Head"]),
            ("Heated Grips", "attach", ["Handlebars"]), ("Windshield", "attach", ["Headlight"])]
    return finish_rules(m, swaps, deps, custom, bolts={"Rear Fender": 4, "Sidecar Body": 6, "Valve Cover": 4, "Cylinder Head": 8,
                                                       "Final Drive": 4})


TRIKE_DROP = {"Rear Wheel", "Rear Tire", "Rear Fender", "Swingarm", "Rear Shocks", "Chain", "Sprockets", "Rear Brake",
              "Rear Brake Disc", "Saddlebags", "Kickstand", "Sissy Bar", "Rear Whitewall Tire", "Tour Pack", "Backrest", "Mufflers",
              "Muffler", "Drag Pipes", "Fishtail Mufflers", "Tail Light", "License Plate Bracket", "Turn Signals"}


def trike(name, engine, s):
    """Factory trike (Tri Glide style): an Electra Glide's front half, a car-like rear body with a trunk, a solid
    rear axle with two car-size wheels and tires."""
    from bikekit import add_rules as _ar  # noqa: F401
    base = cruiser(name, engine, s, exhaust="shotgun", fenders=((11, 5, 170), (14, 0, 180)), batwing=True, bags=False,
                   tour_pack=False, guard=True)
    m = base
    m.pieces = [p for p in m.pieces if (p.get("part") or p["name"]) not in TRIKE_DROP]
    ex, ey = s["crank"]
    sx, sy = s["seat"]
    ax, ay = s["axr"], s["yr"]
    R, w, tz = s["Rr"], s["wr"], s["track"] / 2
    m.add("Rear Axle Tube", "Round", (ax, ay, 0), (5, 2 * tz - w, 5), DARK, region=GEAR, rot=(90, 0, 0), smooth=True, part="Rear Axle")
    m.add("Differential", "Ball", (ax, ay, 0), (12, 12, 12), SILVER, region=GEAR, smooth=True, part="Rear Axle")
    m.tube("Drive Belt", [(ex - 14, ey, 6), (ax + 4, ay + 2, 6)], 1.6, (0.18, 0.18, 0.18), region=GEAR, part="Belt Drive")
    for side, z in (("Left", 1), ("Right", -1)):
        _wheel_at(m, f"{side} Rear Wheel", ax, ay, z * tz, R, w, 6, rim=CHROME, wheel_part=f"{side} Rear Wheel",
                  tyre_part=f"{side} Rear Tire")
        m.add(f"{side} Rear Brake Disc", "Wheel", (ax, ay, z * (tz - w / 2 - 1.5)), (R * 1.1, R * 1.1, 0.8), SILVER, region=GEAR, spokes=6,
              part="Rear Brake")
        m.tube(f"{side} Trailing Arm", [(s["pivot"][0], s["pivot"][1], z * 7), (ax + 8, ay + 1, z * (tz - w / 2 - 4))], 3.2, BLACK,
               region=GEAR, part="Rear Shocks")
        m.tube(f"{side} Axle Shock", [(ax + 4, ay + 3, z * (tz - w / 2 - 5)), (ax + 14, ay + 20, z * 14)], 3.0, CHROME, region=GEAR,
               part="Rear Shocks")
        m.add(f"{side} Muffler Tip", "Round", (ax - 30, G + 15, z * 13), (5, 8, 5), CHROME, region=ENGINE, rot=(0, 0, 90), smooth=True,
              part="Mufflers")
        m.add(f"{side} Tail Lamp", "Box", (ax - 37.5, ay + 14, z * (tz - 6)), (1.2, 4, 8), RED, region=BODY, finish=LIGHT, edge=0.5,
              part="Tail Light")
        m.add(f"{side} Front Signal", "Ball", (s["head"][0] + 10, s["head"][1] - 8, z * 13), (3.5, 3, 3), AMBER, region=BODY,
              finish=LIGHT, smooth=True, part="Turn Signals")
    m.tube("Muffler Crossover", [(ex - 10, G + 10, -6), (ax - 20, G + 13, -13), (ax - 26, G + 15, -13)], 3.2, CHROME, region=ENGINE,
           part="Mufflers")
    m.tube("Muffler Crossover L", [(ex - 10, G + 10, 4), (ax - 20, G + 13, 13), (ax - 26, G + 15, 13)], 3.2, CHROME, region=ENGINE,
           part="Mufflers")
    # rear body: a wide tub over both wheels with fenders molded in, the trunk lid on top
    m.shell("Rear Tub", (ax - 6, ay + 10, 0), [(-32, -10, 6, tz - 2, tz - 4, 0.8), (-22, -14, 10, tz + 5, tz + 1, 0.8),
                                               (0, -15, 12, tz + 7, tz + 3, 0.8), (18, -13, 9, tz + 5, tz, 0.8),
                                               (30, -6, 4, 14, 12, 0.85)],
            paint=True, region=BODY, part="Rear Body")
    m.shell("Trunk Lid Shell", (ax - 14, ay + 23, 0), [(-14, -1, 2, 14, 13, 0.85), (0, -1, 3, 16, 15, 0.85), (12, -1, 2, 13, 12, 0.85)],
            paint=True, region=BODY, part="Trunk Lid")
    m.add("License Plate", "Box", (ax - 38, ay + 4, 0), (0.6, 7, 11), WHITE, region=BODY, part="License Plate Bracket")
    m.add("Passenger Backrest", "Box", (sx - 24, sy + 14, 0), (3, 12, 14), BLACK, region=BODY, rot=(0, 0, 12), edge=1.5,
          part="Backrest")
    # rebuild the rules for the trike's parts (the cruiser's front-half upgrades stay)
    custom = {"Ape Hangers", "Solo Seat", "Windshield", "Chrome Primary Cover", "Front Whitewall Tire", "Performance Air Cleaner",
              "Crash Bars", "Spotlights"}
    swaps = [("Handlebars", ["Ape Hangers"]), ("Seat", ["Solo Seat"]), ("Primary Cover", ["Chrome Primary Cover"]),
             ("Front Tire", ["Front Whitewall Tire"]), ("Air Cleaner", ["Performance Air Cleaner"]), ("Engine Guard", ["Crash Bars"])]
    deps = [("Windshield", "attach", ["Batwing Fairing"]), ("Batwing Fairing", "remove", ["Windshield", "Headlight", "Mirrors"]),
            ("Headlight", "attach", ["Batwing Fairing"]), ("Rear Body", "attach", ["Rear Axle"]),
            ("Rear Body", "remove", ["Trunk Lid", "Tail Light", "License Plate Bracket"]), ("Trunk Lid", "attach", ["Rear Body"]),
            ("Tail Light", "attach", ["Rear Body"]), ("Rear Axle", "remove", ["Rear Body", "Left Rear Wheel", "Right Rear Wheel",
                                                                                "Rear Brake", "Belt Drive"]),
            ("Left Rear Wheel", "attach", ["Rear Axle"]), ("Right Rear Wheel", "attach", ["Rear Axle"]),
            ("Left Rear Tire", "attach", ["Left Rear Wheel"]), ("Right Rear Tire", "attach", ["Right Rear Wheel"]),
            ("Left Rear Wheel", "remove", ["Left Rear Tire"]), ("Right Rear Wheel", "remove", ["Right Rear Tire"]),
            ("Rear Brake", "attach", ["Rear Axle"]), ("Belt Drive", "attach", ["Rear Axle"]), ("Rear Shocks", "remove", ["Rear Axle"]),
            ("Rear Axle", "attach", ["Rear Shocks"]), ("Mufflers", "attach", ["Exhaust Headers"]), ("Backrest", "attach", ["Seat"])]
    light = {"Batwing Fairing": 6, "Floorboards": 2, "Rear Body": 8, "Trunk Lid": 4, "Rear Axle": 6, "Rear Shocks": 4}
    return finish_rules(m, swaps, deps, custom, bolts=light)
