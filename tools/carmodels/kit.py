"""The parts set every new car carries (the list the owner approved for all cars, where each part fits), and how the
parts work in the workshop, written into the model file's "rules" for MAKE CAR:

- stock: radiator, battery, 4 brakes, fuel tank, fuel pump, water pump, spark plug wires, headlights, tail lights,
  front/rear bumpers, seats, steering wheel (hidden ones sit behind other parts and need those off first)
- upgrades that swap a stock part (mutex): headers, side pipes, performance radiator, hood scoop, sport wheels,
  window tint, chrome bumpers, bucket seats, lift kit (trucks/SUVs); add-ons: rear spoiler, roll bar, light bar
  (trucks/SUVs), fuzzy dice, CB antenna, tow hitch, roof rack
- bolts at real spots (hinges, fender tops, lug nuts, engine tops...), counted so a job is as long as on the
  official cars (their stock parts carry 30-73 bolts)
- the parts library's tires and rims (tools/parts/wheels.py: 5 tire types and 5 rim styles a wheel, any tire on any
  rim, the pair swapping with the car's own wheel), listed in the model's "library" so MAKE CAR (gh_remodel car)
  fits the same parts the official kit cars carry; g["tyres_rims"] = False leaves them out
"""
import re
import os
import sys
from parts import *  # noqa: F401,F403
from dress import dress  # noqa: E402
from depth import depth, flush_lamps  # noqa: E402
from under import under  # noqa: E402
import cabin  # noqa: E402
import holiday_kit  # noqa: E402
import tuner  # noqa: E402
import service  # noqa: E402
import duty_kits  # noqa: E402
import era_kits  # noqa: E402
from parts import ENGINE, GEAR, BODY, G, ARCH, GRAY, DARK, BLACK, CHROME, RED, WHITE, AMBER, GLASS, GLASSF, LIGHT, GRILLE  # noqa

TINT = (0.10, 0.12, 0.14)
GUNMETAL = (0.24, 0.24, 0.27)
ALLOY = (0.72, 0.74, 0.78)
YELLOW = (0.95, 0.78, 0.10)
WHEELS = [f"{s} {w} Wheel" for w in ("Front", "Rear") for s in ("Left", "Right")]

# Prices (min, max) like the official parts of the same kind.
PRICES = {
    "Engine Block": (100, 420), "Left Cylinder Head": (25, 180), "Right Cylinder Head": (25, 180), "Air Filter": (1, 12),
    "Cylinder Head": (35, 240), "Intake Manifold": (15, 140),
    "Fan": (8, 85), "Starter": (5, 45), "Alternator": (10, 65), "Radiator": (15, 150), "Battery": (10, 90),
    "Water Pump": (8, 70), "Spark Plug Wires": (2, 30), "Exhaust Manifold": (15, 120), "Driveshaft": (15, 110),
    "Rear Axle": (25, 160), "Exhaust Pipe": (10, 80), "Muffler": (10, 100), "Fuel Tank": (15, 160), "Fuel Pump": (8, 90),
    "Front Shocks": (15, 80), "Rear Shocks": (15, 80), "Hood": (20, 160), "Trunk Lid": (15, 140), "Tailgate": (20, 180),
    "Windshield": (1, 110), "Side Windows": (1, 120), "Rear Window": (1, 100), "Left T-Top": (40, 380), "Right T-Top": (40, 380), "Grille": (8, 75), "Headlights": (5, 90),
    "Tail Lights": (5, 70), "Front Bumper": (15, 150), "Rear Bumper": (15, 150), "Seats": (15, 160),
    "Steering Wheel": (5, 60), "Spare Tire": (10, 100),
    # aftermarket
    "Headers": (40, 375), "Side Pipes": (40, 260), "Performance Radiator": (40, 260), "Hood Scoop": (40, 240),
    "Rear Spoiler": (8, 120), "Window Tint": (15, 150), "Front Chrome Bumper": (30, 220), "Rear Chrome Bumper": (30, 220),
    "Bucket Seats": (40, 300), "Lift Kit": (60, 450), "Roll Bar": (25, 160), "Light Bar": (15, 120), "Fuzzy Dice": (1, 6),
    "CB Antenna": (5, 45), "Tow Hitch": (10, 90), "Roof Rack": (5, 60), "Trunk Rack": (5, 75),
    "Front Carbon Bumper": (30, 260), "Rear Carbon Bumper": (30, 260), "Bug Deflector": (5, 55),
    "Nitrous Bottle": (28, 215), "Nitrous Lines": (5, 45),  # the official library's nitrous kit (torino)
    "Transmission": (50, 700), "Oil Pan": (20, 150),  # like the official cars' (Mustang)
    "Liftgate": (25, 180), "Back Door": (25, 180), "Sliding Door": (25, 180), "Spare Tire Carrier": (10, 70),
}
PRICES.update(cabin.PRICES)
PRICES.update(tuner.PRICES)
PRICES.update(service.PRICES)
PRICES.update(duty_kits.PRICES)
PRICES.update(era_kits.PRICES)
for _w in WHEELS:
    PRICES[_w] = (20, 180)
    PRICES[_w.replace(" Wheel", " Big Brake")] = (45, 320)
    PRICES[_w.replace(" Wheel", " Sport Wheel")] = (25, 230)
    PRICES[_w.replace(" Wheel", " Brake")] = (10, 90)
for _k in ("Door", "Front Door", "Rear Door"):
    PRICES["Left " + _k] = PRICES["Right " + _k] = (20, 150)
for _k in ("Front Fender",):
    PRICES["Left " + _k] = PRICES["Right " + _k] = (15, 140)
for _k in ("Rear Quarter Panel", "Bed Side", "Tub Side", "Side Panel"):
    PRICES["Left " + _k] = PRICES["Right " + _k] = (20, 200)


def copy_piece(m, src, name, **changes):
    p = dict(piece(m, src))
    p = {k: (list(v) if isinstance(v, list) else v) for k, v in p.items()}
    p["name"] = name
    p.pop("node", None)
    p.pop("part", None)
    p.update(changes)
    assert not has(m, name), name
    m.pieces.append(p)
    return p


def top(p):
    return p["pos"][1] + p["size"][1] / 2


# ---- stock parts the official cars lack: brakes, fuel tank and pump, shocks ----

def brakes(m, g):
    R, wz, tw = g["R"], g["wz"], g["tw"]
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            zc = sz * (wz - tw * 0.2)
            part = f"{side} {where} Brake"
            m.add(f"{part} Disc", "Round", (ax, G + R, zc), (R * 1.2, 2, R * 1.2), GRAY, region=GEAR, rot=(90, 0, 0), part=part)
            m.add(f"{part} Caliper", "Box", (ax - R * 0.38, G + R * 1.22, zc), (7, 8, 5), RED, region=GEAR, part=part,
                  edge=1, steps=1, smooth=True)
            # the spindle it sits on, from inside the body out to the disc (stays on the car)
            zi = g["core"] - 8
            m.add(f"{side} {where} Spindle", "Round", (ax, G + R, sz * (abs(zc) + zi) / 2), (5, abs(zc) - zi, 5), DARK,
                  region=GEAR, rot=(90, 0, 0), node=FRAME)


def fuel_tank(m, g):
    """Under the floor ahead of the rear axle, left side (the exhaust runs down the right), half hidden in the body."""
    x0 = g["axr"] + g["R"] + 4
    x1 = x0 + g.get("tank_len", 44)
    y0 = g["ys"] - g.get("tank_drop", 5)
    zin, zout = 6, min(g["core"] - 3, 40)
    m.span("Fuel Tank", "Box", x0, x1, y0, y0 + 12, zin, zout, color=(0.20, 0.20, 0.22), region=GEAR, edge=2, steps=1, smooth=True)
    # inline pump on the frame beside the tank, filter-style
    m.add("Fuel Pump", "Round", ((x0 + x1) / 2, y0 + 4, zout + 3.5), (6, 14, 6), (0.55, 0.55, 0.58), region=GEAR,
          rot=(0, 0, 90))


def shocks(m, g):
    R, wz, tw = g["R"], g["wz"], g["tw"]
    zc = wz - tw / 2 - 3
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} {where} Shock", "Round", (ax + R * 0.45, G + R * 1.45, sz * zc), (4, R * 1.1, 4), (0.85, 0.75, 0.10),
                  region=GEAR, part=f"{where} Shocks")


def perf_brakes(m, g):
    """Big brake kit (aftermarket): a bigger drilled disc and a big caliper in the car's brake color, at each corner;
    swaps the stock brake. Clearly bigger and brighter than stock, seen through the rims."""
    R, wz, tw = g["R"], g["wz"], g["tw"]
    col = g.get("brake_color", (0.95, 0.75, 0.05))
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            zc = sz * (wz - tw * 0.2)
            part = f"{side} {where} Big Brake"
            m.add(f"{part} Disc", "Round", (ax, G + R, zc), (R * 1.45, 2.4, R * 1.45), (0.70, 0.70, 0.72), region=GEAR,
                  rot=(90, 0, 0), part=part)
            m.add(f"{part} Caliper", "Box", (ax - R * 0.46, G + R * 1.28, zc), (10, 11, 6.5), col, region=GEAR, part=part,
                  edge=1, steps=1, smooth=True)
            if not hasattr(m, "lib_bolts"):
                m.lib_bolts = {}
            # the caliper's two mounting bolts, on its outer face (a round disc's edge is not where a bolt goes)
            m.lib_bolts[part] = [[round(ax - R * 0.46, 2), round(G + R * 1.28 + dy, 2), round(zc + sz * 3.6, 2)] for dy in (-3.0, 3.0)]


def transmission_oilpan(m, d):
    """Every car's gearbox and oil pan (the official cars all have both): the oil pan under the block, the gearbox
    behind it (rear drive: in line, the driveshaft runs on from its tail; front drive: a transaxle across the car)."""
    e, b, s = d["e"], d["b"], d["s"]
    m.add("Oil Pan", "Box", (e + 2 * s, b + 1 * s - 3.5 * s, 0), (52 * s, 7 * s, 34 * s), (0.22, 0.22, 0.24), region=ENGINE,
          edge=1, steps=1, smooth=True)
    if d.get("rwd", True):
        m.add("Transmission", "Box", (e - 32 * s - 15 * s, b + 11 * s, 0), (30 * s, 20 * s, 22 * s), (0.62, 0.62, 0.60),
              region=GEAR, edge=2, steps=1, smooth=True)
    else:
        m.add("Transmission", "Box", (e - 32 * s - 8 * s, b + 13 * s, 0), (16 * s, 22 * s, 40 * s), (0.62, 0.62, 0.60),
              region=GEAR, edge=2, steps=1, smooth=True)


# ---- upgrades ----

def headers(m, d):
    e, b, s = d["e"], d["b"], d["s"]
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * (22 * s + 3)
        for i, xx in enumerate((-16, 0, 16)):
            m.add(f"{side} Header Tube {i + 1}", "Round", (e + xx * s - 2 * s, b + 27 * s, z), (4, 9 * s, 4), CHROME, region=ENGINE,
                  part="Headers")
        m.add(f"{side} Header Collector", "Round", (e - 2 * s, b + 22.5 * s, z), (5.5, 42 * s, 5.5), CHROME, region=ENGINE,
              rot=(0, 0, 90), part="Headers")


def side_pipes(m, g):
    x0, x1 = g["axr"] + g["R"] + ARCH + 3, g["axf"] - g["R"] - ARCH - 3
    y = g.get("y_side_pipes", g["ys"] - 2)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Side Pipe", "Round", ((x0 + x1) / 2, y, sz * (g["hw"] + 3)), (6, x1 - x0, 6), CHROME, region=GEAR,
              rot=(0, 0, 90), part="Side Pipes")
        m.add(f"{side} Side Pipe Bracket", "Box", (x1 - 6, y + 4.5, sz * (g["hw"] + 1)), (4, 4, 4), DARK, region=GEAR,
              part="Side Pipes")


def perf_radiator(m):
    copy_piece(m, "Radiator", "Performance Radiator", color=list(ALLOY), region=ENGINE)


def hood_scoop(m, g):
    h = piece(m, "Hood")
    copy_piece(m, "Hood", "Scoop Hood", part="Hood Scoop")
    cx = h["pos"][0] - h["size"][0] * 0.05
    t = top(h) if h["shape"] != "Shell" else surface_y(m, ["Hood"], cx, 0) - 0.4
    L = min(36, h["size"][0] * 0.42)
    m.add("Scoop", "Box", (cx, t + 3, 0), (L, 6, min(34, h["size"][2] * 0.32)), paint=True, part="Hood Scoop",
          edge=2.5, steps=2, smooth=True)
    m.add("Scoop Mouth", "Box", (cx + L / 2 + 0.4, t + 3.2, 0), (1, 3.6, min(28, h["size"][2] * 0.26)), color=BLACK,
          finish=GRILLE, part="Hood Scoop")


def rear_spoiler(m, g):
    where = g.get("spoiler")
    hw = g["hw"]
    if where == "trunk":
        t = piece(m, g["trunk"])
        y0 = top(t)
        x = t["pos"][0] - t["size"][0] / 2 + 7
        zp = hw - 18
        if t["shape"] == "Shell":  # posts stand on the lid's surface (in from a narrow, rounded tail), the wing level
            yl, zp = surface_y_in(m, [g["trunk"]], x, hw - 18)
            yr, _ = surface_y_in(m, [g["trunk"]], x, -zp)
            y0 = max(yl, yr) - 0.5
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Spoiler Post", "Box", (x, y0 + 4, sz * zp), (6, 8, 3), paint=True, part="Rear Spoiler",
                  edge=1, steps=1, smooth=True)
        m.add("Spoiler Wing", "Box", (x - 1, y0 + 9, 0), (13, 2.5, 2 * hw - 16), paint=True, part="Rear Spoiler",
              rot=(0, 0, -6), edge=1.1, steps=2, smooth=True)
    elif where == "roof":
        x0, x1, yt, half = g["roof"]
        m.add("Spoiler Wing", "Box", (x0 + 2, yt - 1.5, 0), (14, 3, 2 * half - 4), paint=True, part="Rear Spoiler",
              edge=1.2, steps=2, smooth=True)


def sport_wheels(m):
    for w in WHEELS:
        # (a spoked stock wheel, the rare old cars': the sport wheel is a solid one, its lugs on a real hub)
        copy_piece(m, w, w.replace(" Wheel", " Sport Wheel"), color=list(GUNMETAL),
                   **({"spokes": 0} if piece(m, w).get("spokes") else {}))


def window_tint(m):
    names = []
    for src in ("Side Windows", "Rear Window"):
        if has(m, src):
            copy_piece(m, src, src + " Tinted", color=list(TINT), part="Window Tint")
            names.append(src)
    return names


# Full-range pass (2026-12-13): modern cars get carbon bumpers instead of chrome (chrome stays on trucks, vans,
# SUVs and the retro/muscle cars); roadsters get a trunk rack instead of a roof rack; minivans a bug deflector
# instead of a hood scoop. Matched on the model name so trims follow.
CHROME_OK = ("Mustang", "Charger", "Challenger", "Camaro", "GTO", "Firebird", "Crown Victoria", "Chrysler 300",
             "PT Cruiser", "HHR", "SSR", "Thunderbird", "Prowler", "Impala")
ROADSTERS = ("MX-5", "Prowler", "Thunderbird", "Corvette", "Ford GT", "Chevrolet SSR")
MINIVANS = ("Grand Caravan", "Odyssey", "Sienna", "Freestar", "Uplander", "Sedona")
CARBON = (0.13, 0.13, 0.15)


def carbon_bumpers(m, g):
    return g["kind"] == "car" and not any(k in m.name for k in CHROME_OK)


def chrome_bumpers(m, g=None):
    if g is not None and carbon_bumpers(m, g):
        for where in ("Front", "Rear"):
            copy_piece(m, f"{where} Bumper", f"{where} Carbon Bumper", color=list(CARBON), paint=False,
                       part=f"{where} Carbon Bumper")
        return
    for where in ("Front", "Rear"):
        b = piece(m, f"{where} Bumper")
        if tuple(b["color"]) == CHROME and not b["paint"]:
            continue  # chrome already: nothing to swap to
        copy_piece(m, f"{where} Bumper", f"{where} Chrome Bumper", color=list(CHROME), paint=False, part=f"{where} Chrome Bumper")


def bucket_seats(m):
    for side in ("Left", "Right"):
        s = piece(m, f"{side} Seat")
        (x, y, z), (sx, sy, sz_) = s["pos"], s["size"]
        m.add(f"{side} Bucket Cushion", "Box", (x, y, z), (sx, sy + 1, sz_ - 4), BLACK, part="Bucket Seats", edge=3, steps=2, smooth=True)
        m.add(f"{side} Bucket Back", "Box", (x - 18, y + 20, z), (8, 38, sz_ - 4), BLACK, rot=(0, 0, 10), part="Bucket Seats",
              edge=3, steps=2, smooth=True)
        m.add(f"{side} Bucket Stripe", "Box", (x - 13.3, y + 20, z), (1.2, 30, 8), RED, rot=(0, 0, 10), part="Bucket Seats")


def lift_kit(m, g):
    R, wz, tw = g["R"], g["wz"], g["tw"]
    zc = wz - tw / 2 - 4
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} {where} Lift Spring", "Round", (ax + R * 0.45, G + R * 1.45, sz * zc), (7, R * 1.2, 7), YELLOW,
                  region=GEAR, part="Lift Kit")


def roll_bar(m, g):
    x, y0, y1, half = g["rollbar"]
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Roll Bar Hoop", "Round", (x, (y0 + y1) / 2, sz * half), (4.5, y1 - y0, 4.5), BLACK, part="Roll Bar")
    m.add("Roll Bar Top", "Round", (x, y1, 0), (4.5, 2 * half + 4.5, 4.5), BLACK, rot=(90, 0, 0), part="Roll Bar")


def light_bar(m, g):
    x0, x1, yt, half = g.get("light_bar") or g["roof"]   # (open cars give their own spot, e.g. the windshield top)
    xl = x1 - 10
    w = min(half - 8, 38)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Light Bar Foot", "Box", (xl, yt + 1.5, sz * (w - 6)), (4, 3, 3), BLACK, part="Light Bar")
    m.add("Light Bar Housing", "Box", (xl, yt + 5, 0), (6, 4, 2 * w), BLACK, part="Light Bar", edge=1.2, steps=1, smooth=True)
    for i, zz in enumerate((-0.75, -0.25, 0.25, 0.75)):
        m.add(f"Light Bar Lamp {i + 1}", "Round", (xl + 3.2, yt + 5, zz * w), (3.4, 1, 3.4), (1.0, 0.95, 0.75), finish=LIGHT,
              rot=(0, 0, 90), part="Light Bar")


def roof_rack(m, g):
    x0, x1, yt, half = g["roof"]
    a, b = x0 + 8, x1 - 16
    zr = half - 6
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Roof Rail", "Box", ((a + b) / 2, yt + 1.2, sz * zr), (b - a, 2.4, 2.4), BLACK, part="Roof Rack")
    for i, x in enumerate((a + 8, b - 8)):
        m.add(f"Roof Crossbar {i + 1}", "Box", (x, yt + 3.4, 0), (3, 2, 2 * zr + 4), (0.25, 0.25, 0.27), part="Roof Rack")


def trunk_rack(m, g):
    """Roadsters: a chrome luggage rack on the deck lid instead of roof rails."""
    lo, hi = part_box(m, g["trunk"])
    a, b = lo[0] + 4, hi[0] - 6
    half = min((hi[2] - lo[2]) / 2 - 8, 26)
    for side, sz in (("Left", 1), ("Right", -1)):
        y = surface_y(m, [g["trunk"]], (a + b) / 2, sz * half) - 0.3
        m.add(f"{side} Trunk Rack Rail", "Round", ((a + b) / 2, y + 2.2, sz * half), (1.6, b - a, 1.6), CHROME,
              rot=(0, 0, 90), part="Trunk Rack")
        for x in (a + 2, b - 2):
            m.add(f"{side} Trunk Rack Foot {int(x)}", "Box", (x, y + 1, sz * half), (2.4, 2, 2.4), BLACK, part="Trunk Rack")
    for i, x in enumerate((a + (b - a) * 0.3, a + (b - a) * 0.7)):
        y = surface_y(m, [g["trunk"]], x, 0) - 0.3
        m.add(f"Trunk Rack Slat {i + 1}", "Round", (x, y + 2.2, 0), (1.4, 2 * half, 1.4), CHROME, rot=(90, 0, 0),
              part="Trunk Rack")


def bug_deflector(m):
    """Minivans: a smoked shield along the hood's front edge (the scoop's place in the kit)."""
    h = piece(m, "Hood")
    lo, hi = part_box(m, "Hood")
    y = None
    for back in (3, 5, 8, 12, 16):
        x = hi[0] - back
        y = surface_y(m, ["Hood"], x, 0) if h["shape"] == "Shell" else hi[1]
        if y is not None:
            break
    if y is None:
        x, y = hi[0] - 3, hi[1]
    m.add("Bug Deflector", "Box", (x, y + 2.2, 0), (2, 4.4, (hi[2] - lo[2]) * 0.86), TINT, finish=GLASSF,
          rot=(0, 0, -25), part="Bug Deflector", edge=1, steps=1, smooth=True)


def fuzzy_dice(m, g):
    x, y = g["dice"]  # just behind the windshield's top edge, y = the roof's underside
    m.add("Dice String", "Box", (x, y - 3, 0), (1, 6, 1), WHITE, part="Fuzzy Dice", special=4)
    for i, (zz, rr) in enumerate(((1.8, 12), (-1.8, -20))):
        m.add(f"Fuzzy Die {i + 1}", "Box", (x, y - 8, zz), (3.6, 3.6, 3.6), (0.95, 0.35, 0.65), rot=(rr, rr * 0.6, 8),
              part="Fuzzy Dice", edge=1.2, steps=1, smooth=True, special=4)


def cb_antenna(m, g):
    x, y, z = g["cb"]  # where its base sits on the body
    m.add("CB Antenna Base", "Box", (x, y + 1, z), (4, 2, 4), BLACK, part="CB Antenna", special=4)
    m.add("CB Antenna Whip", "Round", (x, y + 2 + 24, z), (1.2, 48, 1.2), BLACK, part="CB Antenna", special=4)
    m.add("CB Antenna Coil", "Round", (x, y + 4.5, z), (2.4, 5, 2.4), (0.55, 0.55, 0.58), part="CB Antenna", special=4)


def tow_hitch(m, g):
    lo, hi = part_box(m, "Rear Bumper")
    y = lo[1] + 2.5
    xb = lo[0]
    m.add("Hitch Receiver", "Box", (xb + 2, y, 0), (16, 5, 5), BLACK, region=GEAR, part="Tow Hitch")
    m.add("Hitch Ball Mount", "Box", (xb - 8, y + 1.5, 0), (8, 2, 4), CHROME, region=GEAR, part="Tow Hitch")
    m.add("Hitch Ball", "Ball", (xb - 10, y + 4.5, 0), (4.5, 4.5, 4.5), CHROME, region=GEAR, part="Tow Hitch")


def nitrous(m, g, d):
    """Muscle cars: the nitrous kit (like the official library's, from the Torino kit): a bottle lying across the
    cabin floor behind the front seats, strapped down, and the feed line along the tunnel, through the firewall and
    forward to the air filter."""
    xb, yb_, zb = g["nitrous"]  # the bottle's middle; yb_ = the floor it lies on
    L, dia = 24.0, 7.5
    m.add("Nitrous Bottle", "Round", (xb, yb_ + dia / 2, zb), (dia, L, dia), RED, region=ENGINE, rot=(90, 0, 0),
          part="Nitrous Bottle")
    m.add("Nitrous Valve", "Round", (xb, yb_ + dia / 2, zb + L / 2 + 1.5), (3.2, 3, 3.2), CHROME, region=ENGINE, rot=(90, 0, 0),
          part="Nitrous Bottle")
    for i, zz in enumerate((-L * 0.3, L * 0.3)):
        m.add(f"Nitrous Strap {i + 1}", "Box", (xb, yb_ + dia / 2, zb + zz), (dia + 1.2, dia + 1.2, 2), BLACK, region=ENGINE,
              part="Nitrous Bottle")
    # the line: from the valve along the floor to the firewall, up, forward over the engine to the air filter
    e, b, s = d["e"], d["b"], d["s"]
    xf_wall = g["firewall"]
    zl = zb + L / 2 + 3.5
    yl = yb_ + 0.8
    ya = b + 55 * s  # air filter middle
    xa_end = e - 18 * s + 1
    blue = (0.20, 0.30, 0.90)
    m.span("Nitrous Line Valve", "Box", xb - 0.8, xb + 0.8, yl - 0.8, yb_ + dia / 2 + 0.8, zb + L / 2 + 2.5, zl + 0.8,
           color=blue, region=ENGINE, part="Nitrous Lines")
    m.span("Nitrous Line Floor", "Box", xb - 0.8, xf_wall + 0.8, yl - 0.8, yl + 0.8, zl - 0.8, zl + 0.8, color=blue, region=ENGINE,
           part="Nitrous Lines")
    m.span("Nitrous Line Riser", "Box", xf_wall - 0.8, xf_wall + 0.8, min(yl, ya) - 0.8, max(yl, ya) + 0.8, zl - 0.8, zl + 0.8,
           color=blue, region=ENGINE, part="Nitrous Lines")
    m.span("Nitrous Line Engine", "Box", xf_wall - 0.8, xa_end, ya - 0.8, ya + 0.8, zl - 0.8, zl + 0.8, color=blue,
           region=ENGINE, part="Nitrous Lines")
    m.span("Nitrous Line Nozzle", "Box", xa_end - 0.5, xa_end + 1.5, ya - 0.8, ya + 0.8, 0, zl + 0.8, color=blue,
           region=ENGINE, part="Nitrous Lines")


# Full-range pass (2026-12-13): sport compacts, tuner and sports cars get the nitrous kit too (muscle cars set
# g["nitrous"] in their builders). Matched on the model name so trims follow.
NITROUS_TOO = ("Honda Civic", "Cobalt", "Impreza WRX", "MINI Cooper", "Corvette", "Dodge Caliber", "Mazda3",
               "Nissan Sentra", "Focus ZX3", "Volkswagen Jetta", "Scion xB", "Prowler", "MX-5", "Chevrolet SSR",
               "Thunderbird", "Pontiac Sunfire", "Chevrolet Impala", "Chrysler 300")


def nitrous_spot(m, g, d):
    """Where the bottle goes on a car whose builder didn't say: across the floor just behind the front seat backs
    (the rear footwell, or the shelf behind a two-seater's seats); the line's firewall step sits ahead of the seats."""
    sb = piece(m, "Left Seat Back")
    cu = piece(m, "Left Seat")
    x = sb["pos"][0] - sb["size"][0] / 2 - 9
    y = cu["pos"][1] - cu["size"][1] / 2
    g["nitrous"] = (x, y, 0)
    if "firewall" not in g:
        g["firewall"] = min(cu["pos"][0] + cu["size"][0] / 2 + 34, d["e"] - 18 * d["s"] - 12)


# ---- the whole set ----

def add_kit(m, g, d):
    """g: the car's shape (axles, wheel size, body sizes, roof, kind...), d: what drivetrain() returned."""
    kind = g["kind"]
    truck = kind in ("truck", "suv", "van")
    brakes(m, g)
    fuel_tank(m, g)
    transmission_oilpan(m, d)
    service.add(m, g, d)   # oil filter, oil, coolant, plugs, brake pads (service.py)
    perf_brakes(m, g)
    shocks(m, g)  # every car: struts or shocks at each corner (trucks: the lift kit swaps them)
    headers(m, d)
    if g.get("side_pipes"):
        side_pipes(m, g)
    perf_radiator(m)
    if any(k in m.name for k in MINIVANS):
        bug_deflector(m)
    else:
        hood_scoop(m, g)
    if g.get("spoiler"):
        rear_spoiler(m, g)
    if not g.get("nitrous") and any(k in m.name for k in NITROUS_TOO):
        nitrous_spot(m, g, d)
    if g.get("nitrous"):
        nitrous(m, g, d)
    sport_wheels(m)
    window_tint(m)
    chrome_bumpers(m, g)
    bucket_seats(m)
    if truck:
        lift_kit(m, g)
        if g.get("rollbar"):
            roll_bar(m, g)
        light_bar(m, g)
    fuzzy_dice(m, g)
    cb_antenna(m, g)
    tow_hitch(m, g)
    if (any(k in m.name for k in ROADSTERS) or not g.get("roof")) and g.get("trunk"):  # open cars: a trunk rack
        trunk_rack(m, g)
    elif g.get("roof") is not None or not g.get("own_rack"):
        roof_rack(m, g)   # (own_rack: the car carries its own period rack, e.g. a running-board carrier, rarekit.py)
    tuner.add(m, g, d)   # bolt-on tuner and heavy-duty parts (tuner.py)
    tuner.add_swaps(m, g, d)   # HID lights, billet grilles, cold air intake, LSD... (copies of the stock part)
    cabin.add(m, g, d)   # the INTERIOR tab parts (cabin.py)
    era_kits.add(m, g, d)   # K2 50s/70s/80s/2000s looks (era_kits.py)
    duty_kits.add(m, g, d)   # K3 police, taxi, fire chief, ambulance and tow kits (duty_kits.py)
    holiday_kit.add_holiday(m, g)  # holiday picks P1-P6


SWAPS = [("Radiator", ["Performance Radiator"]), ("Exhaust Manifold", ["Headers"]), ("Muffler", ["Side Pipes"]),
         ("Hood", ["Hood Scoop"]), ("Front Bumper", ["Front Chrome Bumper"]), ("Rear Bumper", ["Rear Chrome Bumper"]),
         ("Front Bumper", ["Front Carbon Bumper"]), ("Rear Bumper", ["Rear Carbon Bumper"]),
         ("Seats", ["Bucket Seats"]), ("Side Windows", ["Window Tint"]), ("Rear Window", ["Window Tint"]),
         ("Front Shocks", ["Lift Kit"]), ("Rear Shocks", ["Lift Kit"])] + \
        [(w, [w.replace(" Wheel", " Sport Wheel")]) for w in WHEELS] + \
        [(w.replace(" Wheel", " Brake"), [w.replace(" Wheel", " Big Brake")]) for w in WHEELS] + cabin.SWAPS + holiday_kit.SWAPS + \
        tuner.swap_pairs()
CUSTOM = {"Performance Radiator", "Headers", "Side Pipes", "Hood Scoop", "Front Chrome Bumper", "Rear Chrome Bumper",
          "Bucket Seats", "Window Tint", "Lift Kit", "Rear Spoiler", "Roll Bar", "Light Bar", "Fuzzy Dice", "CB Antenna",
          "Tow Hitch", "Roof Rack", "Nitrous Bottle", "Nitrous Lines", "Front Carbon Bumper", "Rear Carbon Bumper",
          "Trunk Rack", "Bug Deflector"} | {w.replace(" Wheel", " Sport Wheel") for w in WHEELS} | \
         {w.replace(" Wheel", " Big Brake") for w in WHEELS} | \
         cabin.CUSTOM | tuner.CUSTOM | duty_kits.CUSTOM | era_kits.CUSTOM | \
         set(holiday_kit.PARTS)
PRICES.update(holiday_kit.PRICES)


def parts_of(m):
    out = []
    for p in m.pieces:
        q = part_of(p)
        if q and q not in out:
            out.append(q)
    return out


# -- bolt spots --

def face(lo, hi, axis, sign, fracs, inset=2.5):
    """Points on one face of a box (0.5 out from it): fracs are (u, v) along the face's other two axes (0..1),
    kept inset from the edges."""
    ua, va = (axis + 1) % 3, (axis + 2) % 3
    out = []
    for fu, fv in fracs:
        p = [0.0, 0.0, 0.0]
        p[axis] = (hi[axis] + 0.5) if sign > 0 else (lo[axis] - 0.5)
        for a, f in ((ua, fu), (va, fv)):
            ins = min(inset, (hi[a] - lo[a]) * 0.3)
            p[a] = lo[a] + ins + (hi[a] - lo[a] - 2 * ins) * f
        out.append([round(v, 2) for v in p])
    return out


def outward(lo, hi):
    return 1 if (lo[2] + hi[2]) / 2 >= 0 else -1


def lug_ring(m, name, n=5):
    p = piece(m, name)
    (x, y, z), (dia, _, w) = p["pos"], p["size"]
    if p["rot"][1] in (90, -90):  # a spare on the back: faces backwards
        xo = x - w * 0.52 - 0.4
        return [[round(xo, 2), round(y + dia * 0.15 * math.sin(2 * math.pi * k / n), 2), round(z + dia * 0.15 * math.cos(2 * math.pi * k / n), 2)]
                for k in range(n)]
    zo = z + (1 if z >= 0 else -1) * (w * 0.52 + 0.4)
    return [[round(x + dia * 0.15 * math.cos(2 * math.pi * k / n + 0.3), 2), round(y + dia * 0.15 * math.sin(2 * math.pi * k / n + 0.3), 2),
             round(zo, 2)] for k in range(n)]


def bolts_for(m, g, part):
    """Where the bolts of one part go (an empty list: none, like the official cars' glass and trim)."""
    inside = getattr(m, "cabin_bolts", {}).get(part)   # INTERIOR tab parts (cabin.py)
    if inside is not None:
        return [list(b) for b in inside]
    doors = g.get("doors", [])
    fenders = g.get("bolted_panels", [])  # front fenders, bed sides...
    n_override = g.get("bolt_counts", {})
    if part in n_override and n_override[part] == 0:
        return []
    lib = getattr(m, "lib_bolts", {}).get(part)
    if lib:  # a parts library part (partlib.py) knows its own mounting spots
        return [list(map(float, b)) for b in lib]
    box = lambda names=None: part_box(m, part, names)
    if part in WHEELS or part.endswith("Sport Wheel"):
        return lug_ring(m, part)
    if part == "Spare Tire":
        return lug_ring(m, part, 3)
    if part.endswith(" Brake") and has(m, part + " Caliper"):
        lo, hi = part_box(m, part, [part + " Caliper"])
        return face(lo, hi, 2, outward(lo, hi), [(0.5, 0.5)])
    if part in ("Left Cylinder Head", "Right Cylinder Head", "Alternator"):
        lo, hi = box()
        return face(lo, hi, 1, 1, [(0.5, 0.2), (0.5, 0.8)])  # y face: u = z, v = x
    if part in ("Air Filter", "Battery", "Starter"):
        lo, hi = box()
        return face(lo, hi, 1, 1, [(0.5, 0.5)])
    if part in ("Radiator", "Performance Radiator"):
        lo, hi = box()
        return face(lo, hi, 1, 1, [(0.12, 0.5), (0.88, 0.5)])
    if part == "Fan":
        lo, hi = box()
        return face(lo, hi, 0, 1, [(0.5, 0.5)])
    if part == "Water Pump":
        lo, hi = box()
        return face(lo, hi, 0, 1, [(0.25, 0.5), (0.75, 0.5)])
    if part == "Exhaust Manifold":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Exhaust Manifold"])
            out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.5)])
        return out
    if part == "Headers":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Header Collector"])
            out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.25), (0.5, 0.75)])
        return out
    if part in doors:
        lo, hi = box([part])
        return face(lo, hi, 2, outward(lo, hi), [(0.95, 0.3), (0.95, 0.72)], inset=4)  # z face: u = x, v = y (front edge)
    if part in fenders:
        lo, hi = box([part])
        return face(lo, hi, 1, 1, [(0.5, 0.35), (0.5, 0.65)])  # y face: u = z, v = x
    if part in ("Hood", "Hood Scoop"):
        nm = "Hood" if part == "Hood" else "Scoop Hood"
        lo, hi = box([nm])
        return face(lo, hi, 1, 1, [(0.1, 0.06), (0.9, 0.06)])  # rear corners (hinges)
    if part == "Trunk Lid":
        lo, hi = box([part])
        return face(lo, hi, 1, 1, [(0.1, 0.94), (0.9, 0.94)])  # front corners (hinges)
    if part == "Tailgate":
        lo, hi = box([part])
        return face(lo, hi, 0, -1, [(0.12, 0.1), (0.12, 0.9)])  # x face: u = y, v = z (bottom hinges)
    if part in ("Front Bumper", "Rear Bumper", "Front Chrome Bumper", "Rear Chrome Bumper", "Front Carbon Bumper",
                "Rear Carbon Bumper"):
        lo, hi = box([part])
        sign = 1 if "Front" in part else -1
        return face(lo, hi, 0, sign, [(0.5, 0.22), (0.5, 0.78)])
    if part in ("Seats", "Bucket Seats"):
        out = []
        for side in ("Left", "Right"):
            nm = f"{side} Seat" if part == "Seats" else f"{side} Bucket Cushion"
            lo, hi = box([nm])
            out += face(lo, hi, 1, 1, [(0.5, 0.75)])
        return out
    if part == "Steering Wheel":
        p = piece(m, part)
        R = rotation(p["rot"])
        ax = [R[i][2] for i in range(3)]
        if ax[0] > 0:
            ax = [-v for v in ax]
        off = p["size"][2] * 0.52 + 0.4
        return [[round(p["pos"][i] + ax[i] * off, 2) for i in range(3)]]
    if part == "Fuel Tank":
        lo, hi = box()
        return face(lo, hi, 1, -1, [(0.5, 0.15), (0.5, 0.85)])  # under the car (strap bolts)
    if part == "Fuel Pump":
        lo, hi = box()
        return face(lo, hi, 1, -1, [(0.5, 0.5)])
    if part == "Muffler":
        lo, hi = box(["Muffler"])
        return face(lo, hi, 1, -1, [(0.5, 0.5)])
    if part == "Oil Pan":
        lo, hi = box()
        return face(lo, hi, 1, -1, [(0.15, 0.15), (0.85, 0.15), (0.15, 0.85), (0.85, 0.85), (0.5, 0.1), (0.5, 0.9)])
    if part == "Transmission":
        lo, hi = box()
        return face(lo, hi, 1, -1, [(0.25, 0.25), (0.75, 0.25), (0.25, 0.75), (0.75, 0.75)])
    if part == "Driveshaft":
        lo, hi = box()
        return face(lo, hi, 1, -1, [(0.5, 0.04)])
    if part in ("Front Shocks", "Rear Shocks"):
        out = []
        w = part.split()[0]
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} {w} Shock"])
            out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.8)], inset=0.5)
        return out
    if part == "Lift Kit":
        out = []
        for w in ("Front", "Rear"):
            for side in ("Left", "Right"):
                lo, hi = box([f"{side} {w} Lift Spring"])
                out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.8)], inset=0.5)
        return out
    if part == "Side Pipes":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Side Pipe Bracket"])
            out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.5)], inset=0.5)
        return out
    if part == "Rear Spoiler":
        if has(m, "Left Spoiler Post"):
            out = []
            for side in ("Left", "Right"):
                lo, hi = box([f"{side} Spoiler Post"])
                out += face(lo, hi, 2, outward(lo, hi), [(0.5, 0.3)], inset=1)
            return out
        lo, hi = box()
        return face(lo, hi, 1, 1, [(0.15, 0.5), (0.85, 0.5)])
    if part == "Roll Bar":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Roll Bar Hoop"])
            out += face(lo, hi, 0, -1, [(0.08, 0.5)], inset=0.5)
        return out
    if part == "Light Bar":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Light Bar Foot"])
            out += face(lo, hi, 0, -1, [(0.5, 0.5)], inset=0.5)
        return out
    if part == "Trunk Rack":
        out = []
        for side in ("Left", "Right"):
            for p in m.pieces:
                if p["name"].startswith(f"{side} Trunk Rack Foot"):
                    lo, hi = box([p["name"]])
                    out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.5)
        return out
    if part == "Bug Deflector":
        lo, hi = box(["Bug Deflector"])
        return face(lo, hi, 0, 1, [(0.5, 0.15), (0.5, 0.85)], inset=0.5)
    if part == "Roof Rack":
        out = []
        for i in (1, 2):
            lo, hi = box([f"Roof Crossbar {i}"])
            out += face(lo, hi, 1, 1, [(0.04, 0.5), (0.96, 0.5)], inset=1)
        return out
    if part == "Nitrous Bottle":
        out = []
        for i in (1, 2):
            lo, hi = box([f"Nitrous Strap {i}"])
            out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.5)
        return out
    if part == "Nitrous Lines":
        lo, hi = box(["Nitrous Line Floor"])
        a = face(lo, hi, 1, 1, [(0.5, 0.1)], inset=0.3)
        lo, hi = box(["Nitrous Line Nozzle"])
        return a + face(lo, hi, 0, 1, [(0.5, 0.3)], inset=0.3)
    if part == "CB Antenna":
        lo, hi = box(["CB Antenna Base"])
        return face(lo, hi, 0, 1, [(0.5, 0.5)], inset=0.5)
    if part == "Tow Hitch":
        lo, hi = box(["Hitch Receiver"])
        return face(lo, hi, 2, 1, [(0.75, 0.5)], inset=0.5) + face(lo, hi, 2, -1, [(0.75, 0.5)], inset=0.5)
    eb = era_kits.bolts(m, part, face, box)
    if eb is not None:
        return eb
    db = duty_kits.bolts(m, part, face, box)
    if db is not None:
        return db
    sb = service.bolts(m, part, face, box)
    if sb is not None:
        return sb
    if part in tuner.SWAP_OF:   # a copy of the stock part: the stock part's bolt spots
        return bolts_for(m, g, tuner.SWAP_OF[part])
    tb = tuner.bolts(m, part, face, box)
    if tb is not None:
        return tb
    extra = g.get("extra_bolts", {}).get(part)
    if extra:
        return extra(m, part)
    n = n_override.get(part, 0)
    if n:  # n spots spread on the face that looks out of the car
        lo, hi = box()
        clo, chi = car_box(m)
        best, axis, sign = -1, 1, 1
        for a in range(3):
            c, cc, ch = (lo[a] + hi[a]) / 2, (clo[a] + chi[a]) / 2, max((chi[a] - clo[a]) / 2, 1)
            if abs(c - cc) / ch > best:
                best, axis, sign = abs(c - cc) / ch, a, (1 if c >= cc else -1)
        ua = (axis + 1) % 3
        long_u = (hi[ua] - lo[ua]) >= (hi[(axis + 2) % 3] - lo[(axis + 2) % 3])
        fr = [((k + 0.5) / n, 0.5) if long_u else (0.5, (k + 0.5) / n) for k in range(n)]
        return face(lo, hi, axis, sign, fr)
    return []


def _nearest(q, T):
    """The point of the triangles T nearest to q."""
    import numpy as np
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    n = np.cross(b - a, c - a)
    n = n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)
    d = np.einsum("td,td->t", q - a, n)
    p = q - d[:, None] * n
    ins = (np.einsum("td,td->t", np.cross(b - a, p - a), n) >= 0) & (np.einsum("td,td->t", np.cross(c - b, p - b), n) >= 0) & \
          (np.einsum("td,td->t", np.cross(a - c, p - c), n) >= 0)
    best = np.where(ins[:, None], p, np.inf)
    for u, v in ((a, b), (b, c), (c, a)):
        uv = v - u
        t = np.clip(np.einsum("td,td->t", q - u, uv) / (np.einsum("td,td->t", uv, uv) + 1e-12), 0, 1)
        s = u + t[:, None] * uv
        cur = np.linalg.norm(q - np.where(np.isfinite(best), best, 1e9), axis=1)
        use = ~ins & (np.linalg.norm(q - s, axis=1) < cur)
        best[use] = s[use]
    i = int(np.linalg.norm(q - best, axis=1).argmin())
    return best[i], n[i]


def snap_bolts(m, part, bolts, gap=0.5):
    """Bolts placed on a part's box faces, moved onto its real surface when the part has curved or turned pieces
    (shells, outlines, turned boxes): to the nearest surface point, `gap` out from it."""
    import numpy as np
    pcs = [p for p in m.pieces if part_of(p) == part and p["shape"] in ("Box", "Shell", "Outline", "Original")]
    if not bolts or not any(p["shape"] != "Box" or any(abs(r) > 1e-6 for r in p["rot"]) for p in pcs):
        return bolts
    T = np.concatenate([piece_tris(p) for p in pcs])
    out = []
    for b in bolts:
        q = np.array(b, float)
        s, n = _nearest(q, T)
        d = q - s
        ln = float(np.linalg.norm(d))
        dirn = d / ln if ln > 0.05 else n
        out.append([round(float(v), 2) for v in s + gap * dirn])
    return out


def car_box(m):
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in m.pieces:
        a, b = piece_box(p)
        lo = [min(x, y) for x, y in zip(lo, a)]
        hi = [max(x, y) for x, y in zip(hi, b)]
    return lo, hi


def add_rules(m, g):
    parts = parts_of(m)
    present = set(parts)
    rules = {}
    for p in parts:
        r = {"custom": p in CUSTOM or p in g.get("custom", ())}
        if p in PRICES:
            r["cost"] = list(PRICES[p])
        r["bolts"] = snap_bolts(m, p, bolts_for(m, g, p))
        rules[p] = r
    # mutex: one bit per swap that exists on this car
    bit = 0
    grouped = {}   # one bit per stock part: all its upgrades swap with it and with each other
    for stock, ups in SWAPS:
        grouped.setdefault(stock, [])
        grouped[stock] += [u for u in ups if u not in grouped[stock]]
    for stock, ups in grouped.items():
        ups = [u for u in ups if u in present]
        if stock not in present or not ups:
            continue
        rules[stock]["mutex"] = rules[stock].get("mutex", 0) | (1 << bit)
        for u in ups:
            rules[u]["mutex"] = rules[u].get("mutex", 0) | (1 << bit)
        bit += 1
    roof = [r for r in duty_kits.ROOF if r in present]   # one roof spot: light bars, taxi sign, racks
    if len(roof) > 1:
        for r in roof:
            rules[r]["mutex"] = rules[r].get("mutex", 0) | (1 << bit)
        bit += 1
    rocker = [r for r in era_kits.ROCKER if r in present]   # one rocker spot: lake pipes, ground effects, side pipes
    if len(rocker) > 1:
        for r in rocker:
            rules[r]["mutex"] = rules[r].get("mutex", 0) | (1 << bit)
        bit += 1
    covers = [cv for cv in cabin.COVERS if cv in present]   # the seat covers swap with each other (no stock one)
    if covers:
        for cv in covers:
            rules[cv]["mutex"] = rules[cv].get("mutex", 0) | (1 << bit)
        bit += 1
    assert bit <= 64

    def dep(part, kind, names):
        names = [n for n in names if n in present and n != part]
        if part in present and names:
            rules[part].setdefault(kind, []).extend(n for n in names if n not in rules[part].get(kind, []))
    heads = ["Left Cylinder Head", "Right Cylinder Head", "Cylinder Head"]  # inline engines (partlib): one head
    dep("Engine Block", "remove", heads + ["Intake Manifold", "Starter", "Alternator", "Water Pump", "Fan", "Exhaust Manifold", "Air Filter"])
    dep("Intake Manifold", "attach", ["Cylinder Head"])
    dep("Cylinder Head", "remove", ["Intake Manifold"])
    for h in heads:
        dep(h, "attach", ["Engine Block"])
        dep(h, "remove", ["Spark Plug Wires"])
    dep("Spark Plug Wires", "attach", heads)
    for p in ("Air Filter", "Fan", "Starter", "Alternator", "Exhaust Manifold", "Headers", "Water Pump"):
        dep(p, "attach", ["Engine Block"])
    dep("Water Pump", "remove", ["Fan"])
    cover = g.get("radiator_cover", ["Grille"])
    for p in ("Radiator", "Performance Radiator"):
        dep(p, "remove", cover)
    for w in WHEELS:
        b = w.replace(" Wheel", " Brake")
        dep(w, "attach", [b])
        dep(w.replace(" Wheel", " Sport Wheel"), "attach", [b])
        dep(b, "remove", [w])
        bb = w.replace(" Wheel", " Big Brake")
        dep(w, "attach", [bb])
        dep(w.replace(" Wheel", " Sport Wheel"), "attach", [bb])
        dep(bb, "remove", [w])
    dep("Fuel Pump", "attach", ["Fuel Tank"])
    dep("Fuel Tank", "remove", ["Fuel Pump"])
    dep("Muffler", "attach", ["Exhaust Pipe"])
    dep("Exhaust Pipe", "remove", ["Muffler"])
    dep("Nitrous Lines", "attach", ["Nitrous Bottle", "Air Filter"])
    dep("Nitrous Bottle", "remove", ["Nitrous Lines"])
    dep("Air Filter", "remove", ["Nitrous Lines"])
    dep("Oil Pan", "attach", ["Engine Block"])
    dep("Engine Block", "remove", ["Oil Pan"])
    dep("Transmission", "attach", ["Engine Block"])
    dep("Transmission", "remove", ["Driveshaft"])
    dep("Driveshaft", "attach", ["Transmission"])
    dep("Driveshaft", "attach", ["Rear Axle"])
    dep("Rear Axle", "remove", ["Driveshaft"])
    if g.get("spoiler") == "trunk":
        dep("Rear Spoiler", "attach", [g["trunk"]])
        dep(g["trunk"], "remove", ["Rear Spoiler"])
    tuner.deps(dep, g)
    tuner.swap_deps(dep)
    service.deps(dep, present)
    duty_kits.deps(dep)
    era_kits.deps(dep)
    for part, stock in holiday_kit.ON.items():  # a holiday bolt-on comes off before the part it clips onto
        if stock:
            dep(stock, "remove", [part])
            if stock == "Hood":
                dep("Hood Scoop", "remove", [part])
    for part, kind, names in list(g.get("deps", [])) + list(getattr(m, "cabin_deps", [])):
        dep(part, kind, names)
    # a swap copy stands where its stock part stood: the same parts before it and after it
    for up, stock in tuner.SWAP_OF.items():
        if up not in present or stock not in present:
            continue
        for kind in ("attach", "remove"):
            dep(up, kind, rules[stock].get(kind, []))
        for other, r in rules.items():
            if other == up:
                continue
            for kind in ("attach", "remove"):
                if stock in r.get(kind, []) and up not in r[kind]:
                    r[kind].append(up)
    m.rules = rules
    if g.get("bolt_standard", True):   # every part's bolt count in its range (data/parts/bolt_standard.json)
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
        import bolt_standard
        bolt_standard.enforce(m, g.get("kind", "car"), rules)
    return rules


def tally(m):
    """(stock parts, stock bolts, aftermarket parts, triangles estimate is left to gh_remodel)."""
    stock = [p for p, r in m.rules.items() if not r["custom"]]
    custom = [p for p, r in m.rules.items() if r["custom"]]
    return len(stock), sum(len(m.rules[p]["bolts"]) for p in stock), len(custom), sum(len(m.rules[p]["bolts"]) for p in custom)


def group(m, mapping):
    """Pieces into parts: mapping of piece name (or a name ending, given as '*ending') to its part."""
    for p in m.pieces:
        for k, v in mapping.items():
            if p["name"] == k or (k.startswith("*") and p["name"].endswith(k[1:])) or (k.endswith("*") and p["name"].startswith(k[:-1])):
                p["part"] = v(p["name"]) if callable(v) else v
                break


def tyres_rims(m, tires=None, rims=None):
    """Offer the library's tires and rims on this car: their ids go in the model's "library" list (fitted by MAKE
    CAR). tires / rims: the type / style keys to offer (default: all of them, as on the official kit cars). The car's
    wheels and brakes ("Left Front Wheel", "Left Front Brake"...) are the roles they swap with and bolt to."""
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'parts'))
    import wheels
    want_t = set(tires or [k for k, _, _ in wheels.TIRES])
    want_r = set(rims or [k for k, _, _ in wheels.RIMS]) | {wheels.RIMS[0][0]}   # the anchor rim tires need
    ids = [p['id'] for p in wheels.all_parts() if p['key'] in (want_t if p['kind'] == 'tyre' else want_r)]  # american-spelling: keep (library ids and node names say tyre)
    used = 0
    for r in m.rules.values():
        used |= r.get("mutex", 0)
    assert bin(used).count("1") + 4 <= 64, "no swap bits left for the tires"
    m.library = ids
    return ids


def hood_clear(m, gap=0.3):
    """Engine parts that stand up through the hood (a low nose over a tall engine) are a modeling mistake: say so
    (fix with the builder's eng_scale or eng_dx)."""
    if not has(m, "Hood"):
        return []
    bad = []
    hood = [p["name"] for p in m.pieces if part_of(p) == "Hood"]
    for p in m.pieces:
        if p["region"] != ENGINE or p.get("node", "").startswith("$0"):
            continue
        lo, hi = piece_box(p)
        for fx, fz in ((0.5, 0.5), (0.2, 0.5), (0.8, 0.5), (0.5, 0.2), (0.5, 0.8)):
            x, z = lo[0] + (hi[0] - lo[0]) * fx, lo[2] + (hi[2] - lo[2]) * fz
            yh = surface_y(m, hood, x, z)
            if yh is not None and hi[1] > yh - gap:
                bad.append(p["name"])
                break
    if bad:
        print(f"WARNING {m.name}: through the hood: {', '.join(bad)}", file=sys.stderr)
    return bad


# The official cars stand about 1.1x real size at 64 units a meter (wheelbases: Fairmont 1.16, Escort 1.13,
# Bronco 1.13, Mustang, Torino and Thunderbird 1.09-1.10, F150 1.02; their tires 47-50 units across), so a car
# drawn to its real size looked a size class smaller next to them (a 2002 Taurus shorter than a 1979 Fairmont).
OFFICIAL_SCALE = 1.10


def scale_model(m, k=OFFICIAL_SCALE):
    """Scale the whole car about the ground under its middle (pieces, outlines, shells, rounding, bolts)."""
    def pt(v):
        return [round(v[0] * k, 3), round(G + (v[1] - G) * k, 3), round(v[2] * k, 3)]
    for p in m.pieces:
        p["pos"] = pt(p["pos"])
        p["size"] = [round(v * k, 3) for v in p["size"]]
        if "points" in p:
            p["points"] = [[round(a * k, 3), round(b * k, 3)] for a, b in p["points"]]
        if "cuts" in p:
            p["cuts"] = [[round(a * k, 3), round(b * k, 3), round(r * k, 3)] for a, b, r in p["cuts"]]
        if "sections" in p:
            p["sections"] = [[round(v * k, 3) for v in sec[:5]] + list(sec[5:]) for sec in p["sections"]]
        if "edge" in p:
            p["edge"] = round(p["edge"] * k, 3)
        if "shoulder" in p:  # the line y = y0 + slope x, scaled about the ground (12.32)
            p["shoulder"][0] = round(G + (p["shoulder"][0] - G) * k, 3)
        if "path" in p:  # tubes (12.32 shut lines)
            p["path"] = [[round(v * k, 3) for v in q] for q in p["path"]]
            p["thick"] = round(p["thick"] * k, 3)
        for f in ("bulge", "bow"):
            if f in p:
                p[f] = round(p[f] * k, 3)
        for f in ("bulge_y", "bow_x"):
            if f in p:
                p[f] = [round(v * k, 3) for v in p[f]]
    for r in m.rules.values():
        r["bolts"] = [pt(b) for b in r.get("bolts", [])]


def finish_car(m, g, d, shell=(), parts=None):
    """The kit, the Model Creator 2 finish and the rules, on a car whose body is built: shell pieces join the fixed
    body (no workshop part), parts groups pieces into parts."""
    group(m, {"Left Headlight": "Headlights", "Right Headlight": "Headlights", "Left Turn Signal": "Headlights",
              "Right Turn Signal": "Headlights", "Left Tail Light": "Tail Lights", "Right Tail Light": "Tail Lights",
              "Front Rub Strip": "Front Bumper", "Rear Rub Strip": "Rear Bumper", "Wiper*": "Wiper Blades"})
    if parts:
        group(m, parts)
    frame(m, *shell)
    depth(m, g)  # 12.33: lamp housings, grille surrounds and bars, black lower valances (depth.py)
    curve_sides(m)
    follow_side(m)
    rake_face(m)
    flush_lamps(m)  # 12.36: lamps set into the body, not standing out of it (depth.py)
    open_bay(m)  # 12.37: before the kit, so parts set on the body (flags, scoops) find the real surface
    dress(m, g)
    hood_clear(m)
    add_kit(m, g, d)
    under(m, g, d)  # 12.36: engine bay and running gear detail on the parts they belong to (under.py)
    modernize(m)
    crisp(m, g)
    if g.get("parts_library", True):
        import partlib
        partlib.detail_engine(m, g)  # 12.13 parts remake: the engine bay in the library's detailed parts
        partlib.detail_running(m, g)
        partlib.detail_interior(m, g)
        partlib.refresh_swap_copies(m)   # tuner upgrades copied from a stock part get its detailed look too
    add_rules(m, g)
    cabin.mark(m)
    if g.get("tyres_rims", True):
        tyres_rims(m)
    swap_sides(m)
    scale_model(m, g.get("scale", OFFICIAL_SCALE))
    return m


def open_bay(m):
    """12.37: the body core (and a truck's Engine Bay box) ran solid up to the hood, so with the hood off the engine
    sat under a painted lid. Under the hood's own length the body drops to a floor just under the engine block; the
    steps at the hood's ends are the firewalls. Works for a rear engine cover too (Ford GT). A cab-over (no Hood
    part) keeps its engine under the cab."""
    hood = [p for p in m.pieces if part_of(p) == "Hood"]
    block = [p for p in m.pieces if p["name"] == "Engine Block"]
    if not hood or not block:
        return
    main = max(hood, key=lambda p: p["size"][0] * p["size"][2])  # the lid itself, not its vents or slats
    hx0, hx1 = piece_box(main)[0][0], piece_box(main)[1][0]
    blo = [piece_box(p) for p in block]
    bx = sum(lo[0] + hi[0] for lo, hi in blo) / (2 * len(blo))
    if not hx0 < bx < hx1:
        return  # the engine is not under the hood (the hood is a trunk lid)
    floor = min(lo[1] for lo, hi in blo) - 1.0
    ex0, ex1 = min(lo[0] for lo, hi in blo), max(hi[0] for lo, hi in blo)
    for p in m.pieces:
        if not p.get("node", "").startswith("$0") or p["shape"] not in ("Shell", "Box") or any(p.get("rot") or [0]):
            continue
        lo, hi = piece_box(p)
        if not (lo[0] < ex1 and hi[0] > ex0 and lo[2] < 0 < hi[2] and hi[1] > floor + 2):
            continue
        cx, cy = p["pos"][0], p["pos"][1]
        fy = floor - cy
        if p["shape"] == "Box":
            if lo[0] < hx0 - 2 or hi[0] > hx1 + 2:
                continue  # a box running past the hood is not a bay
            y0 = lo[1]
            p["size"][1] = round(max(1.0, floor - y0), 3)
            p["pos"][1] = round(y0 + p["size"][1] / 2, 3)
            continue
        c0, c1 = hx0 + 0.5 - cx, hx1 - 0.5 - cx
        inside = lambda x: c0 <= x <= c1
        secs = [list(s) for s in p["sections"]]
        if not any(inside(s[0]) for s in secs) and not any(a[0] < c0 and b_[0] > c1 for a, b_ in zip(secs, secs[1:])):
            continue

        def at(x):
            for a, b_ in zip(secs, secs[1:]):
                if a[0] <= x <= b_[0]:
                    t = (x - a[0]) / max(1e-6, b_[0] - a[0])
                    return [round(a[k] + (b_[k] - a[k]) * t, 3) for k in range(6)] + list(a[6:])
            return None

        def low(s):
            s = list(s)
            s[2] = round(max(s[1] + 1.0, min(s[2], fy)), 3)
            return s
        out = []
        for x_edge, inward in ((c0, 1), (c1, -1)):
            full, cut = at(x_edge - inward * 1.0), at(x_edge)
            if full is not None and cut is not None:
                full[0], cut[0] = round(x_edge - inward * 1.0, 3), round(x_edge, 3)
                out += [full, low(cut)]
        out += [low(s) if inside(s[0]) else s for s in secs]
        out.sort(key=lambda s: s[0])
        p["sections"] = out


_SIDE = re.compile(r"\b(Left|Right)\b")


def _swap(v):
    if isinstance(v, str):
        return _SIDE.sub(lambda k: "Right" if k.group(1) == "Left" else "Left", v)
    if isinstance(v, list):
        return [_swap(x) for x in v]
    if isinstance(v, dict):
        return {_swap(a): _swap(b) for a, b in v.items()}
    return v


def swap_sides(m):
    """12.36: the builders put "Left" pieces on +z, which the game (right-handed glTF) shows on the car's RIGHT; so
    every Left / Right in piece, part and rule names swaps here, at the end, and each name says the side it is seen
    on. The geometry stays: the driver's seat (Steering Wheel, parts.drivetrain) is on -z, the car's left."""
    for p in m.pieces:
        for key in ("name", "part", "node", "picture"):
            if isinstance(p.get(key), str):
                p[key] = _swap(p[key])
    m.rules = _swap(m.rules)
    if getattr(m, "pictures", None):
        m.pictures = {_swap(a): b for a, b in m.pictures.items()}
