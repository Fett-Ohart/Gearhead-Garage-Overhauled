"""Full-range pass, part 4a (2026-12-13): bolt-on upgrades that sit on top of the stock car (no swap, so no mutex
bit; most new cars already use all 32): N2 strut tower brace + ECU tune chip, N3 turbo kit (with its intercooler)
or a centrifugal supercharger, N5 fog lights, N8 oil cooler, transmission cooler and auxiliary battery (trucks,
SUVs, vans). Placed from the engine layout drivetrain() returns (block at e, floor b, scale s; radiator front at
e + 52s). A part whose pieces would stand up through the hood is left off the car."""
import sys
from parts import *  # noqa: F401,F403
from parts import ENGINE, GEAR, BLACK, CHROME, DARK, RED, LIGHT, GRILLE  # noqa: E402

ALLOY = (0.72, 0.74, 0.78)
BLUE = (0.15, 0.30, 0.80)

PRICES = {
    "Strut Tower Brace": (20, 150), "ECU Tune Chip": (25, 250), "Turbo Kit": (150, 1400), "Supercharger": (180, 1600),
    "Fog Lights": (10, 90), "Oil Cooler": (15, 120), "Transmission Cooler": (15, 110), "Auxiliary Battery": (15, 110),
}
CUSTOM = set(PRICES)

# Big-engine cars take the supercharger; the rest the turbo kit (matched on the model name, so trims follow).
BLOWN = ("Coachman", "Statesman", "Mustang", "Camaro", "Corvette", "GTO", "Charger", "Challenger", "Chrysler 300", "Magnum", "SSR", "Firebird",
         "Trans Am", "Impala SS", "Thunderbird", "Prowler", "Silverado", "Ram", "F-150", "Tundra", "Titan", "Hummer",
         "Escalade", "Tahoe", "Suburban", "Durango", "Expedition", "Navigator", "Grand Marquis", "Crown Victoria")
MINIVANS = ("Odyssey", "Sienna", "Caravan", "Town & Country", "Quest", "Freestar", "Uplander", "Sedona", "Element")


def _part_pieces(m, part):
    return [p for p in m.pieces if part_of(p) == part]


def _through_hood(m, names, gap=0.3):
    hood = [p["name"] for p in m.pieces if part_of(p) == "Hood"]
    if not hood:
        return False
    for p in m.pieces:
        if p["name"] not in names:
            continue
        lo, hi = piece_box(p)
        for fx, fz in ((0.5, 0.5), (0.2, 0.5), (0.8, 0.5), (0.5, 0.2), (0.5, 0.8)):
            x, z = lo[0] + (hi[0] - lo[0]) * fx, lo[2] + (hi[2] - lo[2]) * fz
            yh = surface_y(m, hood, x, z)
            if yh is not None and hi[1] > yh - gap:
                return True
    return False


def _keep_if_clear(m, part):
    names = {p["name"] for p in _part_pieces(m, part)}
    if names and _through_hood(m, names):
        m.pieces[:] = [p for p in m.pieces if p["name"] not in names]
        print(f"  {m.name}: no room under the hood for the {part}, left off", file=sys.stderr)


def strut_brace(m, d):
    e, b, s = d["e"], d["b"], d["s"]
    x, y, half = e + 23 * s, b + 51 * s, 31 * s
    m.add("Strut Brace Bar", "Round", (x, y, 0), (3.2, 2 * half - 6 * s, 3.2), RED, region=ENGINE, rot=(90, 0, 0),
          part="Strut Tower Brace")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Strut Brace Plate", "Box", (x, y - 0.6, sz * (half - 3 * s)), (9 * s, 1.6, 7 * s), DARK, region=ENGINE,
              part="Strut Tower Brace", edge=0.6, steps=1, smooth=True)
    _keep_if_clear(m, "Strut Tower Brace")


def ecu_chip(m, d):
    """On the radiator support, right of the fan (the battery sits on the left)."""
    e, b, s = d["e"], d["b"], d["s"]
    x, y, z = e + 43 * s - 2.5, b + 33 * s, -27.5 * s
    m.add("ECU Box", "Box", (x, y, z), (12 * s, 4 * s, 13 * s), (0.30, 0.31, 0.33), region=ENGINE, part="ECU Tune Chip",
          edge=0.8, steps=1, smooth=True)
    m.add("Tune Chip", "Box", (x, y + 2 * s + 0.6, z), (5 * s, 1.2, 6 * s), (0.10, 0.55, 0.20), region=ENGINE,
          part="ECU Tune Chip")
    _keep_if_clear(m, "ECU Tune Chip")


def aux_battery(m, d):
    e, b, s = d["e"], d["b"], d["s"]
    m.add("Auxiliary Battery", "Box", (e + 43 * s - 2.5, b + 36 * s, -27.5 * s), (18 * s, 15 * s, 15 * s), (0.85, 0.55, 0.10),
          region=ENGINE, part="Auxiliary Battery", edge=0.8, steps=1, smooth=True)
    m.add("Auxiliary Battery Cable", "Box", (e + 43 * s - 2.5, b + 44 * s, 0), (1.4, 1.4, 50 * s), (0.75, 0.10, 0.10),
          region=ENGINE, part="Auxiliary Battery")
    _keep_if_clear(m, "Auxiliary Battery")


def _front_core(m, d, name, part, y0, y1, color):
    """A thin cooler core in front of the radiator, between heights y0..y1 (in s units above the floor)."""
    e, b, s = d["e"], d["b"], d["s"]
    rad = piece(m, "Radiator")
    xf = rad["pos"][0] + rad["size"][0] / 2
    w = rad["size"][2] * 0.86
    m.add(name, "Box", (xf + 1.8, b + (y0 + y1) / 2 * s, 0), (2.6, (y1 - y0) * s, w), color, finish=GRILLE, region=ENGINE,
          part=part)


def oil_cooler(m, d):
    _front_core(m, d, "Oil Cooler Core", "Oil Cooler", 6, 15, ALLOY)
    e, b, s = d["e"], d["b"], d["s"]
    rad = piece(m, "Radiator")
    m.add("Oil Cooler Line", "Box", (rad["pos"][0] - 6, b + 10 * s, 24 * s), (14, 1.4, 1.4), BLACK, region=ENGINE,
          part="Oil Cooler")


def trans_cooler(m, d):
    _front_core(m, d, "Transmission Cooler Core", "Transmission Cooler", 36, 43, (0.55, 0.57, 0.60))


def turbo_kit(m, d):
    """The turbo low on the right beside the block, fed from the right manifold; its intercooler across the front of
    the radiator, joined by a charge pipe."""
    e, b, s = d["e"], d["b"], d["s"]
    zt = -(22 * s + 8)
    m.add("Turbo Housing", "Round", (e + 22 * s, b + 22 * s, zt), (13 * s, 9 * s, 13 * s), (0.55, 0.55, 0.58), region=ENGINE,
          rot=(90, 0, 0), part="Turbo Kit", smooth=True)
    m.add("Turbo Compressor", "Round", (e + 22 * s, b + 22 * s, zt + 6 * s), (10 * s, 4 * s, 10 * s), ALLOY, region=ENGINE,
          rot=(90, 0, 0), part="Turbo Kit")
    _front_core(m, d, "Intercooler Core", "Turbo Kit", 18, 33, (0.30, 0.31, 0.34))
    rad = piece(m, "Radiator")
    xf = rad["pos"][0] + rad["size"][0] / 2
    m.span("Charge Pipe", "Box", e + 22 * s, xf + 1, b + 22 * s - 1.6, b + 22 * s + 1.6, zt - 1.6, zt + 1.6, color=BLUE,
           region=ENGINE, part="Turbo Kit")
    m.add("Blow-Off Valve", "Round", ((e + 22 * s + xf) / 2, b + 22 * s + 2.6, zt), (3.6, 3, 3.6), BLUE, region=ENGINE,
          part="Turbo Kit")
    _keep_if_clear(m, "Turbo Kit")


def supercharger(m, d):
    """A centrifugal blower on the front of the block, low on the left, belt-driven off the crank."""
    e, b, s = d["e"], d["b"], d["s"]
    z = 29 * s
    m.add("Supercharger Head", "Round", (e + 24 * s, b + 16 * s, z), (12 * s, 8 * s, 12 * s), ALLOY, region=ENGINE,
          rot=(0, 0, 90), part="Supercharger", smooth=True)
    m.add("Supercharger Pulley", "Round", (e + 30 * s, b + 16 * s, z), (6 * s, 2 * s, 6 * s), BLACK, region=ENGINE,
          rot=(0, 0, 90), part="Supercharger")
    m.add("Supercharger Bracket", "Box", (e + 23 * s, b + 9 * s, z - 4 * s), (10 * s, 3 * s, 6 * s), DARK, region=ENGINE,
          part="Supercharger")
    _keep_if_clear(m, "Supercharger")


def fog_lights(m):
    if not has(m, "Front Bumper") or any("Fog" in p["name"] for p in m.pieces):  # some builders draw them stock
        return
    lo, hi = part_box(m, "Front Bumper")
    y = lo[1] + min(4.5, (hi[1] - lo[1]) * 0.35)
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * hi[2] * 0.62
        m.add(f"{side} Fog Light", "Round", (hi[0] - 1.0, y, z), (6.5, 2.4, 6.5), (1.0, 0.97, 0.82), finish=LIGHT,
              region=GEAR, rot=(0, 0, 90), part="Fog Lights")
        m.add(f"{side} Fog Light Housing", "Round", (hi[0] - 2.6, y, z), (7.6, 2.4, 7.6), BLACK, region=GEAR, rot=(0, 0, 90),
              part="Fog Lights")


def add(m, g, d):
    truck = g["kind"] in ("truck", "suv", "van")
    van = any(k in m.name for k in MINIVANS) or g["kind"] == "van"
    if not truck:
        strut_brace(m, d)
        if not g.get("classic"):  # a carbureted classic (the holiday cars) has no ECU to chip
            ecu_chip(m, d)
    else:
        aux_battery(m, d)
        trans_cooler(m, d)
    oil_cooler(m, d)
    if not van:
        if any(k in m.name for k in BLOWN):
            supercharger(m, d)
        else:
            turbo_kit(m, d)
    if not g.get("no_fog"):  # a bumper of bullets and lamps with no face for them (the holiday hearse)
        fog_lights(m)


def bolts(m, part, face, box):
    """Bolt spots of these parts (None: not one of them). face/box: kit.face and a part_box on named pieces."""
    if part == "Strut Tower Brace":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Strut Brace Plate"])
            out += face(lo, hi, 1, 1, [(0.5, 0.25), (0.5, 0.75)], inset=0.5)
        return out
    if part == "ECU Tune Chip":
        lo, hi = box(["ECU Box"])
        return face(lo, hi, 1, 1, [(0.15, 0.15), (0.85, 0.85)], inset=0.5)
    if part == "Auxiliary Battery":
        lo, hi = box(["Auxiliary Battery"])
        return face(lo, hi, 1, 1, [(0.2, 0.5), (0.8, 0.5)], inset=0.5)
    if part in ("Oil Cooler", "Transmission Cooler"):
        lo, hi = box([part + " Core"])
        return face(lo, hi, 0, 1, [(0.08, 0.5), (0.92, 0.5)], inset=0.4)
    if part == "Turbo Kit":
        lo, hi = box(["Turbo Housing"])
        out = face(lo, hi, 1, 1, [(0.3, 0.5), (0.7, 0.5)], inset=0.5)
        lo, hi = box(["Intercooler Core"])
        return out + face(lo, hi, 0, 1, [(0.08, 0.5), (0.92, 0.5)], inset=0.4)
    if part == "Supercharger":
        lo, hi = box(["Supercharger Bracket"])
        return face(lo, hi, 1, 1, [(0.2, 0.5), (0.8, 0.5)], inset=0.5) + face(lo, hi, 0, 1, [(0.5, 0.5)], inset=0.5)
    if part == "Fog Lights":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Fog Light Housing"])
            out += face(lo, hi, 1, -1, [(0.5, 0.3), (0.5, 0.7)], inset=0.5)
        return out
    return None


def deps(dep, g):
    """Workshop order: the coolers and intercooler come off before the radiator; the turbo and blower before the
    block; the brace before the heads."""
    cover = g.get("radiator_cover", ["Grille"])
    for p in ("Oil Cooler", "Transmission Cooler", "Turbo Kit"):
        dep(p, "attach", ["Radiator", "Performance Radiator"])
        dep("Radiator", "remove", [p])
        dep("Performance Radiator", "remove", [p])
        dep(p, "remove", cover)
    for p in ("Turbo Kit", "Supercharger"):
        dep(p, "attach", ["Engine Block"])
        dep("Engine Block", "remove", [p])
    for h in ("Left Cylinder Head", "Right Cylinder Head"):
        dep(h, "remove", ["Strut Tower Brace"])
    fronts = ["Front Bumper", "Front Chrome Bumper", "Front Carbon Bumper"]
    dep("Fog Lights", "attach", fronts)
    for f in fronts:
        dep(f, "remove", ["Fog Lights"])


# ---- part 4b: swaps (each shares a mutex bit with its stock part; 64 bits since 2026-12-13) ----
# (stock part, upgrade, color or None to keep, kinds: "all" / "truck" / "car", needs rear drive)
SWAP_COPIES = [
    ("Headlights", "HID Headlights", (0.86, 0.92, 1.0), "all", False),
    ("Tail Lights", "Smoked Tail Lights", (0.28, 0.06, 0.07), "all", False),
    ("Tail Lights", "Clear Tail Lights", (0.90, 0.90, 0.93), "all", False),   # K2 2000s tuner look
    ("Grille", "Billet Grille", (0.80, 0.82, 0.86), "all", False),
    ("Grille", "Blacked-Out Grille", (0.06, 0.06, 0.07), "all", False),
    ("Air Filter", "Cold Air Intake", (0.85, 0.10, 0.10), "all", False),
    ("Alternator", "High-Output Alternator", (0.80, 0.82, 0.86), "all", False),
    ("Muffler", "Cat-Back Exhaust", (0.80, 0.82, 0.86), "all", False),
    ("Rear Axle", "Limited-Slip Rear Axle", (0.20, 0.30, 0.55), "all", True),
    ("Battery", "Heavy-Duty Battery", (0.10, 0.25, 0.55), "truck", False),
]
SWAP_OF = {up: stock for stock, up, _, _, _ in SWAP_COPIES}
PRICES.update({"HID Headlights": (30, 220), "Smoked Tail Lights": (15, 120), "Clear Tail Lights": (15, 130), "Billet Grille": (25, 200),
               "Blacked-Out Grille": (15, 140), "Cold Air Intake": (20, 180), "High-Output Alternator": (30, 220),
               "Cat-Back Exhaust": (60, 450), "Limited-Slip Rear Axle": (90, 650), "Heavy-Duty Battery": (20, 150)})
CUSTOM |= set(SWAP_OF)


def _copy_part(m, stock, up, color):
    import copy
    src = [p for p in m.pieces if part_of(p) == stock]
    if not src:
        return False
    for p in src:
        q = copy.deepcopy(p)
        q["name"] = f"{up} {p['name']}" if p["name"] != stock else up
        q.pop("node", None)
        q["part"] = up
        if color is not None:
            q["color"] = list(color)
        m.pieces.append(q)
    return True


def add_swaps(m, g, d):
    truck = g["kind"] in ("truck", "suv", "van")
    for stock, up, color, kinds, rwd in SWAP_COPIES:
        if kinds == "truck" and not truck:
            continue
        if rwd and not d.get("rwd", True):
            continue
        if has(m, up) or any(part_of(p) == up for p in m.pieces):
            continue
        _copy_part(m, stock, up, color)


def swap_pairs():
    """(stock, [upgrades]) for kit.SWAPS: one entry per stock part, so its upgrades share one bit."""
    out = {}
    for stock, up, _, _, _ in SWAP_COPIES:
        out.setdefault(stock, []).append(up)
    return list(out.items())


def swap_deps(dep):
    """The upgrades stand where the stock part stood: same attach/remove neighbors."""
    dep("Engine Block", "remove", ["High-Output Alternator"])
    dep("High-Output Alternator", "attach", ["Engine Block"])
    dep("Nitrous Lines", "attach", ["Cold Air Intake"])
    dep("Cold Air Intake", "remove", ["Nitrous Lines"])
    dep("Cat-Back Exhaust", "attach", ["Exhaust Pipe"])
    dep("Exhaust Pipe", "remove", ["Cat-Back Exhaust"])
    dep("Driveshaft", "attach", ["Limited-Slip Rear Axle"])
    dep("Limited-Slip Rear Axle", "remove", ["Driveshaft"])
