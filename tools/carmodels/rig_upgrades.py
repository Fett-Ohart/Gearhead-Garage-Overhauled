"""Catalog upgrade parts for the semis, campers and RVs (plan items sa_*, ca_*, ra_*).

apply(m) adds custom pieces to a finished model: swaps (a stock part and the upgrade that takes its place, one
mutex bit each) and add-ons (bolted on where nothing was). rigkit.rules_with calls it before the rules are made,
and rigkit.save_kind calls finish_deps so an upgrade comes off and goes on in the same order as the stock part.
PERF gives each upgrade its HP / handling / looks (comfort for inside parts); ship_rigs.py writes it to car.json.
Paint schemes (sa/ca/ra retro paint, polished Airstream skin) are paint styles, not parts: the paint shop's
zones and finishes cover them."""
import copy

from parts import BODY, ENGINE, GEAR, BLACK, CHROME, WHITE, AMBER, LIGHT, GLASSF, piece_box

WOOD = (0.50, 0.32, 0.18)
MINT = (0.62, 0.86, 0.76)
LED_WHITE = (0.86, 0.93, 1.0)
LED_RED = (1.0, 0.08, 0.06)
SOLAR = (0.10, 0.14, 0.30)
GEN_RED = (0.72, 0.10, 0.08)

# upgrade -> (HP share, handling, looks); inside parts' looks count as comfort
PERF = {
    "Chrome Front Bumper": (0, 0, 4), "Stainless Drop Visor": (0, 0, 3), "Bull Bar": (0, -1, 3),
    "Cab Light Bar": (0, 0, 3), "Big Chrome Stacks": (0.02, 0, 4), "Chrome Air Cleaners": (0.01, 0, 3),
    "Left Polished Fuel Tank": (0, 0, 2), "Right Polished Fuel Tank": (0, 0, 2), "Stainless Quarter Fenders": (0, 0, 2),
    "Chrome Mud Flaps": (0, 0, 2), "Custom Bar Grille": (0, 0, 3), "Train Horns": (0, 0, 2), "Air Horns": (0, 0, 2), "Deck Lights": (0, 0, 1),
    "Tall Sleeper Top": (0, 0, 2), "Performance Turbo": (0.15, 0, 0), "High-Flow Exhaust": (0.04, 0, 1),
    "Air-Ride Seats": (0, 1, 2), "LED Headlights": (0, 1, 2),
    "Solar Panel": (0, 0, 1), "Roof Air Conditioner": (0, 0, 2), "Power Awning": (0, 0, 2), "LED Tail Lights": (0, 0, 1),
    "Chrome Moon Caps": (0, 0, 2), "Electric Tongue Jack": (0, 0, 1), "Electric Stabilizer Jacks": (0, 0, 1),
    "Electric Landing Jacks": (0, 0, 1), "Electric Camper Jacks": (0, 0, 1), "Hydraulic Leveling Jacks": (0, 1, 1), "Bike Rack": (0, 0, 1), "Generator": (0, 0, 1), "Portable Generator": (0, 0, 1),
    "Retro Fridge": (0, 0, 4), "Wood Cabinets": (0, 0, 5), "Off-Road Axle": (0, 3, 2),
    "Tow Bar": (0, 0, 1), "Satellite Dish": (0, 0, 1), "Solar Panels": (0, 0, 1), "Chrome Wheel Liners": (0, 0, 3),
    "Roof Cargo Box": (0, -1, 1), "Performance Exhaust": (0.05, 0, 1),
    "Lug Nut Covers": (0, 0, 2), "Hub Caps": (0, 0, 2), "Bug Deflector": (0, 0, 1), "CB Antennas": (0, 0, 1),
    "Sleeper Fridge": (0, 0, 1), "Sleeper TV": (0, 0, 1), "Sleeper Microwave": (0, 0, 1), "Painted Frame": (0, 0, 2),
}
for _s in ("Left", "Right"):
    PERF[f"{_s} Steer Polished Wheel"] = (0, 1, 2)
    PERF[f"{_s} Chrome Wheel"] = PERF[f"{_s} Chrome Wheels"] = (0, 0, 2)
    for _a in ("Front", "Rear"):
        PERF[f"{_s} {_a} Drive Polished Wheels"] = (0, 1, 2)
        PERF[f"{_s} {_a} Drive Super Single"] = (0.01, 2, 1)

PRICES = {
    "Chrome Front Bumper": (300, 1800), "Stainless Drop Visor": (150, 900), "Bull Bar": (250, 1500),
    "Cab Light Bar": (80, 600), "Big Chrome Stacks": (200, 1400), "Chrome Air Cleaners": (120, 800),
    "Left Polished Fuel Tank": (300, 1600), "Right Polished Fuel Tank": (300, 1600),
    "Stainless Quarter Fenders": (150, 900), "Chrome Mud Flaps": (60, 400), "Custom Bar Grille": (200, 1300),
    "Train Horns": (150, 900), "Air Horns": (100, 600), "Deck Lights": (40, 300), "Tall Sleeper Top": (900, 5200),
    "Performance Turbo": (600, 3200), "High-Flow Exhaust": (200, 1200), "Air-Ride Seats": (300, 1600),
    "LED Headlights": (120, 800),
    "Solar Panel": (60, 500), "Roof Air Conditioner": (150, 900), "Power Awning": (150, 900),
    "LED Tail Lights": (20, 160), "Chrome Moon Caps": (20, 160), "Electric Tongue Jack": (40, 300), "Electric Stabilizer Jacks": (60, 450),
    "Electric Landing Jacks": (120, 900), "Electric Camper Jacks": (150, 1100), "Hydraulic Leveling Jacks": (300, 2200),
    "Bike Rack": (30, 220), "Generator": (150, 1100), "Portable Generator": (150, 1000), "Retro Fridge": (120, 800), "Wood Cabinets": (150, 1000),
    "Off-Road Axle": (250, 1500), "Tow Bar": (100, 700), "Satellite Dish": (80, 600), "Solar Panels": (150, 1000),
    "Chrome Wheel Liners": (60, 400), "Roof Cargo Box": (60, 450), "Performance Exhaust": (200, 1200),
    "Lug Nut Covers": (40, 260), "Hub Caps": (60, 400), "Bug Deflector": (60, 380), "CB Antennas": (30, 220),
    "Sleeper Fridge": (120, 700), "Sleeper TV": (80, 500), "Sleeper Microwave": (50, 300), "Painted Frame": (300, 1800),
}
for _s in ("Left", "Right"):
    PRICES[f"{_s} Steer Polished Wheel"] = (200, 1100)
    PRICES[f"{_s} Chrome Wheel"] = PRICES[f"{_s} Chrome Wheels"] = (30, 240)
    for _a in ("Front", "Rear"):
        PRICES[f"{_s} {_a} Drive Polished Wheels"] = (350, 1900)
        PRICES[f"{_s} {_a} Drive Super Single"] = (300, 1700)

INSIDE = ["Air-Ride Seats", "Retro Fridge", "Wood Cabinets"]
# INTERIOR tab set on the semis (cabin.add_semi): a big rig's trim costs about three times a car's
PRICES.update({"Gauges": (30, 260), "Stereo": (25, 200), "Carpet": (30, 240), "Headliner": (25, 180),
               "Door Panels": (40, 260), "Sport Gauges": (120, 780), "Custom Stereo": (100, 700),
               "Plush Carpet": (80, 480), "Suede Headliner": (80, 450), "Custom Door Panels": (120, 720),
               "Sheepskin Seat Covers": (60, 360), "Tuck & Roll Seat Covers": (100, 600),
               "Saddle Blanket Seat Covers": (45, 270)})
PERF.update({"Sport Gauges": (0, 0, 2), "Custom Stereo": (0, 0, 3), "Plush Carpet": (0, 0, 2), "Suede Headliner": (0, 0, 2),
             "Custom Door Panels": (0, 0, 3), "Sheepskin Seat Covers": (0, 0, 2), "Tuck & Roll Seat Covers": (0, 0, 3),
             "Saddle Blanket Seat Covers": (0, 0, 2)})


# -- helpers --

def kpart(p):
    return p.get("part") or p["name"]


def pieces_of(m, part):
    return [p for p in m.pieces if kpart(p) == part]


def has_part(m, part):
    return any(kpart(p) == part for p in m.pieces)


def box(pcs):
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in pcs:
        a, b = piece_box(p)
        lo = [min(x, y) for x, y in zip(lo, a)]
        hi = [max(x, y) for x, y in zip(hi, b)]
    return lo, hi


def _name(m, base):
    names = {p["name"] for p in m.pieces}
    n, k = base, 2
    while n in names:
        n, k = f"{base} {k}", k + 1
    return n


def shiny(p):
    """CHROME unless the piece is rubber/black, glass or a lamp (those keep their look)."""
    c = p["color"]
    if p.get("finish") in (LIGHT, GLASSF) or p["shape"] == "Wheel" and False:
        return None
    if max(c) < 0.16:
        return None
    return list(CHROME)


class Up:
    def __init__(self, m):
        self.m = m
        self.swaps = []      # (stock, [upgrades])
        self.addons = {}     # name -> bolts

    def clone(self, stock, up, prefix, recolor=shiny, edit=None):
        """Copy every piece of the stock part as part `up`; recolor(p) -> color or None (keep), edit(src, new)."""
        src = pieces_of(self.m, stock)
        if not src:
            return []
        out = []
        for p in src:
            q = copy.deepcopy(p)
            q.pop("node", None)
            q["name"] = _name(self.m, f"{prefix} {p['name']}")
            q["part"] = up
            c = recolor(p) if recolor else None
            if c is not None:
                q["color"] = list(c)
                q["paint"] = False
            if edit:
                edit(p, q)
            assert all(s >= 1 for s in q["size"]), (q["name"], q["size"])
            self.m.pieces.append(q)
            out.append(q)
        return out

    def swap(self, stock, up):
        for s in self.swaps:
            if s[0] == stock:
                s[1].append(up)
                return
        self.swaps.append((stock, [up]))

    def add(self, name, shape, pos, size, color, part, **kw):
        same = pieces_of(self.m, part)  # one part, one region (MAKE CAR splits a part across regions)
        kw.setdefault("region", same[0].get("region", BODY) if same else BODY)
        self.m.add(_name(self.m, name), shape, pos, size, color, part=part, **kw)


def _scale(q, sx=1, sy=1, sz=1, keep_top=False, keep_bottom=False):
    if q["shape"] in ("Outline", "Shell"):
        return
    oy = q["size"][1]
    q["size"] = [round(max(1, q["size"][0] * sx), 2), round(max(1, q["size"][1] * sy), 2), round(max(1, q["size"][2] * sz), 2)]
    if keep_top:
        q["pos"][1] = round(q["pos"][1] - (q["size"][1] - oy) / 2, 2)
    if keep_bottom:
        q["pos"][1] = round(q["pos"][1] + (q["size"][1] - oy) / 2, 2)


def roof_y(m, x, z):
    best = None
    for p in m.pieces:
        if not p.get("paint") or p.get("region", BODY) != BODY:
            continue
        lo, hi = piece_box(p)
        if lo[0] <= x <= hi[0] and lo[2] <= z <= hi[2]:
            best = hi[1] if best is None else max(best, hi[1])
    return best


def roof_spot(m, xs, z, dx, dz, taken=()):
    """First x in xs where a dx * dz footprint at (x, z) sits on the roof clear of the things already up there."""
    for x in xs:
        y = min((roof_y(m, x + o, z + w) or -1e9) for o in (-dx / 2, 0, dx / 2) for w in (-dz / 2, dz / 2))
        if y < 0:
            continue
        clear = True
        for p in list(m.pieces) + list(taken):
            lo, hi = piece_box(p)
            if hi[1] < y - 1 or lo[1] < y - 8:
                continue
            if lo[0] < x + dx / 2 + 2 and hi[0] > x - dx / 2 - 2 and lo[2] < z + dz / 2 + 2 and hi[2] > z - dz / 2 - 2:
                clear = False
                break
        if clear:
            return x, y
    return None


def car_box(m):
    return box(m.pieces)


def kind_of(m):
    if has_part(m, "Kingpin"):
        return "semi_trailer"
    if has_part(m, "Fifth Wheel"):
        return "rig"
    if has_part(m, "Engine Block"):
        return "rv"
    return "camper"


# -- semis --

def semi(u):
    m = u.m
    if has_part(m, "Front Bumper"):
        def deeper(p, q):
            if "Face" in p["name"]:
                _scale(q, sy=1.3, keep_top=True)
        u.clone("Front Bumper", "Chrome Front Bumper", "Chrome", edit=deeper)
        u.swap("Front Bumper", "Chrome Front Bumper")
    if has_part(m, "Sun Visor"):
        new = u.clone("Sun Visor", "Stainless Drop Visor", "Stainless")
        for q in list(new):
            if q["shape"] == "Box":
                (x, y, z), (sx, sy, sz) = q["pos"], q["size"]
                u.add("Drop Visor Lip", "Box", (x + sx / 2 - 1, y - 5, z), (2, 10, sz), CHROME, "Stainless Drop Visor",
                      rot=q["rot"])
        u.swap("Sun Visor", "Stainless Drop Visor")
    if has_part(m, "Exhaust Stacks"):
        def big(p, q):
            if "Pipe" in p["name"]:
                _scale(q, 1.25, 1, 1.25)
                q["size"][1] += 20
                q["pos"][1] += 10
            elif "Tip" in p["name"]:
                _scale(q, 1.25, 1.4, 1.25)
                q["pos"][1] += 22
                q["rot"] = [q["rot"][0], q["rot"][1], -35]
        u.clone("Exhaust Stacks", "Big Chrome Stacks", "Big", edit=big)
        u.swap("Exhaust Stacks", "Big Chrome Stacks")
    for stock, up, pre in (("Air Cleaners", "Chrome Air Cleaners", "Chrome"),
                           ("Quarter Fenders", "Stainless Quarter Fenders", "Stainless"),
                           ("Left Fuel Tank", "Left Polished Fuel Tank", "Polished"),
                           ("Right Fuel Tank", "Right Polished Fuel Tank", "Polished")):
        if has_part(m, stock):
            u.clone(stock, up, pre)
            u.swap(stock, up)
    # wheels: polished, and super singles in place of the drive duals
    for side in ("Left", "Right"):
        for stock in (f"{side} Steer Wheel", f"{side} Front Drive Wheels", f"{side} Rear Drive Wheels"):
            if not has_part(m, stock):
                continue
            up = stock.replace(" Wheel", " Polished Wheel")
            u.clone(stock, up, "Polished", recolor=lambda p: list(CHROME))
            u.swap(stock, up)
            wheels = [p for p in pieces_of(m, stock) if p["shape"] == "Wheel"]
            if len(wheels) == 2:
                outer, inner = sorted(wheels, key=lambda p: -abs(p["pos"][2]))
                zo, zi, w = outer["pos"][2], inner["pos"][2], outer["size"][2]
                sgn = 1 if zo > 0 else -1
                width = (abs(zo - zi) + w) * 0.86
                zc = zo - sgn * width / 2 + sgn * w / 2
                single = stock.replace(" Wheels", " Super Single")
                d = outer["size"][0]
                u.add(f"{single}", "Wheel", (outer["pos"][0], outer["pos"][1], zc), (d, d, width), CHROME, single,
                      region=GEAR, smooth=True)
                u.add(f"{single} Hub", "Round", (outer["pos"][0], outer["pos"][1], zc + sgn * (width / 2 + 1.2)),
                      (d * 0.3, 3, d * 0.3), CHROME, single, region=GEAR, rot=(90, 0, 0), smooth=True)
                u.swap(stock, single)
    if has_part(m, "Mud Flaps"):
        new = u.clone("Mud Flaps", "Chrome Mud Flaps", "Chrome")
        for q in list(new):
            if q["name"].endswith("Mud Flap"):
                (x, y, z), (sx, sy, sz) = q["pos"], q["size"]
                u.add(q["name"] + " Weight", "Box", (x - 0.5, y - sy / 2 + 3, z), (3, 4, sz * 0.8), CHROME,
                      "Chrome Mud Flaps")
        u.swap("Mud Flaps", "Chrome Mud Flaps")
    if has_part(m, "Grille"):
        def bars(p, q):
            if "Bar" in p["name"]:
                q["color"], q["paint"] = list(CHROME), False
                _scale(q, 1, 1.5, 1)
            elif "Mesh" in p["name"]:
                q["color"], q["paint"] = list(BLACK), False
        u.clone("Grille", "Custom Bar Grille", "Custom", recolor=None, edit=bars)
        u.swap("Grille", "Custom Bar Grille")
    if has_part(m, "Air Horns"):
        u.clone("Air Horns", "Train Horns", "Train", edit=lambda p, q: _scale(q, 1.5, 1.45, 1.5))
        u.swap("Air Horns", "Train Horns")
    if has_part(m, "Turbocharger"):
        u.clone("Turbocharger", "Performance Turbo", "Performance",
                recolor=lambda p: list(CHROME) if "Inlet" in p["name"] else None,
                edit=lambda p, q: _scale(q, 1.12, 1.12, 1.12) if "Housing" in p["name"] else None)
        u.swap("Turbocharger", "Performance Turbo")
    if has_part(m, "Muffler"):
        u.clone("Muffler", "High-Flow Exhaust", "High-Flow",
                edit=lambda p, q: _scale(q, 0.9, 1.05, 0.9) if "Muffler" in p["name"] else None)
        u.swap("Muffler", "High-Flow Exhaust")
    if has_part(m, "Seats"):
        u.clone("Seats", "Air-Ride Seats", "Air-Ride", recolor=lambda p: [0.13, 0.13, 0.14],
                edit=lambda p, q: _scale(q, 1, 1.25, 1) if "Base" in p["name"] else None)
        u.swap("Seats", "Air-Ride Seats")
    if has_part(m, "Headlights"):
        def led(p, q):
            if p.get("finish") == LIGHT or p["name"].endswith("Headlight"):
                q["color"], q["finish"] = list(LED_WHITE), LIGHT
            elif "Bucket" in p["name"]:
                q["color"], q["paint"] = list(BLACK), False
        u.clone("Headlights", "LED Headlights", "LED", recolor=None, edit=led)
        u.swap("Headlights", "LED Headlights")
    # add-ons
    face = [p for p in pieces_of(m, "Front Bumper") if "Face" in p["name"]]
    if face:
        f = face[0]
        xf = f["pos"][0] + f["size"][0] / 2
        ytop = f["pos"][1] + f["size"][1] / 2
        mesh = [p for p in pieces_of(m, "Grille") if "Mesh" in p["name"]]
        hz = min((mesh[0]["size"][2] / 2 + 12) if mesh else 40, f["size"][2] / 2 - 14)
        lamps = [p for p in pieces_of(m, "Headlights")]
        ytop2 = max(ytop + 30, min((p["pos"][1] for p in lamps), default=ytop + 36))
        h = ytop2 - ytop
        for side, s in (("Left", 1), ("Right", -1)):
            u.add(f"{side} Bull Bar Post", "Round", (xf + 6, ytop + h / 2, s * hz), (4, h, 4), CHROME, "Bull Bar")
            u.add(f"{side} Bull Bar Foot", "Box", (xf + 3, ytop - 3, s * hz), (8, 6, 5), CHROME, "Bull Bar")
        u.add("Bull Bar Top Rail", "Round", (xf + 6, ytop2, 0), (4, 2 * hz + 4, 4), CHROME, "Bull Bar", rot=(90, 0, 0))
        u.add("Bull Bar Mid Rail", "Round", (xf + 6, ytop + h * 0.45, 0), (3.5, 2 * hz, 3.5), CHROME, "Bull Bar",
              rot=(90, 0, 0))
        u.addons["Bull Bar"] = 4
        # cab light bar + chicken lights along the bumper's bottom edge
        yb = f["pos"][1] - f["size"][1] / 2 + 2
        for i, zz in enumerate((-0.8, -0.48, -0.16, 0.16, 0.48, 0.8)):
            u.add(f"Chicken Light {i + 1}", "Round", (xf + 0.6, yb, zz * f["size"][2] / 2), (3, 1.2, 3), AMBER,
                  "Cab Light Bar", rot=(0, 0, 90), finish=LIGHT)
    visor = [p for p in pieces_of(m, "Sun Visor") if p["shape"] == "Box"]
    markers = [p for p in pieces_of(m, "Cab Marker Lights") if p["name"].startswith("Cab Marker")]
    if visor or markers:
        if visor:
            v = visor[0]
            xl, yl, wl = v["pos"][0] + v["size"][0] / 2 - 4, v["pos"][1] + 3.5, v["size"][2] / 2 - 6
        else:
            xl = markers[0]["pos"][0] - 4
            yl = markers[0]["pos"][1] + 3.5
            wl = 50
        u.add("Cab Light Bar Rail", "Box", (xl, yl, 0), (4, 3, 2 * wl), CHROME, "Cab Light Bar", edge=1, smooth=True)
        for i in range(7):
            zz = -wl + 6 + i * (2 * wl - 12) / 6
            u.add(f"Cab Light Bar Lamp {i + 1}", "Round", (xl + 1, yl + 3.5, zz), (4, 4, 4), AMBER, "Cab Light Bar",
                  finish=LIGHT, smooth=True)
        u.addons["Cab Light Bar"] = 3
    back = [p for p in m.pieces if p["name"] in ("Sleeper Box", "Cab Upper")]
    if back:
        sb = sorted(back, key=lambda p: piece_box(p)[0][0])[0]
        lo, hi = piece_box(sb)
        xb, yt = lo[0] - 1.5, hi[1] - 12
        for side, s in (("Left", 1), ("Right", -1)):
            u.add(f"{side} Deck Light Housing", "Box", (xb, yt, s * 30), (3, 8, 10), BLACK, "Deck Lights")
            u.add(f"{side} Deck Light", "Round", (xb - 1.7, yt, s * 30), (6.5, 1, 6.5), WHITE, "Deck Lights",
                  rot=(0, 0, 90), finish=LIGHT)
        u.addons["Deck Lights"] = 2
    sroof = [p for p in m.pieces if p["name"] == "Sleeper Roof"]
    croof = [p for p in m.pieces if p["name"] == "Roof"]
    if sroof and croof:
        sr = sroof[0]
        slo, shi = piece_box(sr)
        chi = piece_box(croof[0])[1]
        if shi[1] - chi[1] < 25:
            cx, sx, sz = sr["pos"][0], sr["size"][0], sr["size"][2]
            u.add("Tall Sleeper Top", "Box", (cx, shi[1] + 13, 0), (sx - 6, 28, sz - 6), list(sr["color"]),
                  "Tall Sleeper Top", paint=True, edge=6, steps=2, smooth=True)
            for side, s in (("Left", 1), ("Right", -1)):
                u.add(f"{side} Tall Sleeper Window", "Box", (cx, shi[1] + 14, s * (sz / 2 - 2.6)), (16, 8, 1.4),
                      (0.25, 0.35, 0.42), "Tall Sleeper Top", finish=GLASSF)
                u.add(f"{side} Tall Sleeper Lamp", "Box", (cx - sx / 2 + 6, shi[1] + 22, s * (sz / 2 - 2.4)), (4, 3, 2),
                      AMBER, "Tall Sleeper Top", finish=LIGHT)
            u.addons["Tall Sleeper Top"] = 6


def semi_extras(u):
    """Parts audit O5 (Fett's pick): lug nut covers and hub caps, bug deflector, CB antennas, sleeper fridge / TV /
    microwave, painted frame."""
    m = u.m
    hubs = [p for p in m.pieces if p["name"].endswith(" Hub") and kpart(p).endswith(("Wheel", "Wheels"))
            and "Polished" not in kpart(p) and p["shape"] == "Round"]
    for h in hubs:
        (x, y, z), d = h["pos"], h["size"][0]
        s = 1 if z > 0 else -1
        r = d * 0.62
        for k in range(8):
            import math
            a = k * math.pi / 4
            u.add(f"{kpart(h)} Lug Cover {k + 1}", "Round", (x + r * math.cos(a), y + r * math.sin(a), z + s * 2.2),
                  (2.2, 3, 2.2), CHROME, "Lug Nut Covers", region=GEAR, rot=(90, 0, 0), smooth=True)
        if "Steer" in kpart(h):
            u.add(f"{kpart(h)} Hub Cap", "Ball", (x, y, z + s * 2.5), (d * 0.9, d * 0.9, 6), CHROME, "Hub Caps",
                  region=GEAR, smooth=True)
        else:
            u.add(f"{kpart(h)} Hub Cap", "Round", (x, y, z + s * 2.4), (d * 0.75, 3, d * 0.75), CHROME, "Hub Caps",
                  region=GEAR, rot=(90, 0, 0), smooth=True)
    if hubs:
        u.addons["Lug Nut Covers"] = 0
        u.addons["Hub Caps"] = 0
    hood = [p for p in m.pieces if p["name"] == "Hood Body"]
    if hood:
        lo, hi = piece_box(hood[0])
        w = (hi[2] - lo[2]) * 0.82
        u.add("Bug Deflector", "Box", (hi[0] - 16, hi[1] + 1.5, 0), (14, 2, w), (0.12, 0.12, 0.14), "Bug Deflector",
              rot=(0, 0, 18), finish=GLASSF, edge=1, smooth=True)
        u.addons["Bug Deflector"] = 2
    arms = [p for p in m.pieces if p["name"].endswith("Mirror Arm Top")]
    for a in arms:
        (x, y, z), sy = a["pos"], a["size"][1]
        side = "Left" if z > 0 else "Right"
        u.add(f"{side} CB Spring", "Round", (x, y + sy / 2 + 3, z), (2.6, 6, 2.6), BLACK, "CB Antennas")
        u.add(f"{side} CB Whip", "Round", (x, y + sy / 2 + 36, z), (1.2, 60, 1.2), (0.85, 0.85, 0.2), "CB Antennas")
    if arms:
        u.addons["CB Antennas"] = 2
    bunk = [p for p in m.pieces if p["name"] == "Bunk Mattress"]
    sbox = [p for p in m.pieces if p["name"] == "Sleeper Box"]
    if bunk and sbox:
        (bx, by, bz), (bsx, bsy, bsz) = bunk[0]["pos"], bunk[0]["size"]
        slo, shi = piece_box(sbox[0])
        xb = slo[0] + 9
        zw = bsz / 2 - 14
        u.add("Sleeper Fridge Body", "Box", (bx + bsx / 2 - 12, by - 14, zw), (20, 18, 20), WHITE, "Sleeper Fridge",
              edge=1.5, smooth=True)
        u.add("Sleeper Fridge Handle", "Box", (bx + bsx / 2 - 1.6, by - 12, zw), (1.2, 8, 2), (0.3, 0.3, 0.32), "Sleeper Fridge")
        u.add("Sleeper TV Screen", "Box", (xb, by + 34, -zw + 4), (2, 15, 24), (0.06, 0.06, 0.07), "Sleeper TV", finish=GLASSF)
        u.add("Sleeper TV Mount", "Box", (xb - 2, by + 34, -zw + 4), (2, 6, 6), BLACK, "Sleeper TV")
        u.add("Sleeper Microwave Box", "Box", (xb + 2, by + 36, zw - 2), (12, 10, 18), (0.85, 0.85, 0.87), "Sleeper Microwave",
              edge=1, smooth=True)
        u.add("Sleeper Microwave Door", "Box", (xb + 8.4, by + 36, zw - 4), (1, 8, 12), (0.1, 0.1, 0.12), "Sleeper Microwave",
              finish=GLASSF)
        u.addons.update({"Sleeper Fridge": 2, "Sleeper TV": 2, "Sleeper Microwave": 2})
    if not has_part(m, "Air Horns"):  # trucks built without roof horns get them as a bolt-on
        roof = [p for p in m.pieces if p["name"] == "Roof" and p["shape"] == "Shell"]
        fairing = any(p["name"] == "Roof Fairing" for p in m.pieces)
        doors = [p for p in m.pieces if kpart(p) in ("Left Door", "Right Door")]
        spot = None
        if roof and not fairing:  # on the cab roof, behind the marker lights
            rlo, rhi = piece_box(roof[0])
            spot = (rhi[0] - 32, rhi[1] - 0.5, (12, 22), 1)
        elif fairing:  # aero cabs: on the sleeper roof, just behind the fairing
            sr = [p for p in m.pieces if p["name"] == "Sleeper Roof"]
            if sr:
                slo, shi = piece_box(sr[0])
                spot = (shi[0] - 34, shi[1] - 0.5, (12, 22), 1)
        if spot:
            x, y, zs, up = spot
            for k, (ln, dz) in enumerate(zip((30, 22), zs)):
                u.add(f"Air Horn {k + 1}", "Round", (x + 14 - ln / 2, y + 3, dz), (5, ln, 5), CHROME, "Air Horns",
                      rot=(0, 0, 90), smooth=True)
                u.add(f"Air Horn Bell {k + 1}", "Round", (x + 14, y + 3, dz), (2, 7, 7), CHROME, "Air Horns",
                      rot=(0, 0, 90), smooth=True)
            u.add("Air Horn Bracket", "Box", (x + 4, y + (0.5 if up > 0 else 5.5), sum(zs) / 2), (16, 1.5, abs(zs[1] - zs[0]) + 4),
                  BLACK, "Air Horns")
            u.addons["Air Horns"] = 2
    rails = [p for p in m.pieces if p["name"].endswith("Frame Rail") and p["shape"] == "Box"]
    for r_ in rails:
        (x, y, z), (sx, sy, sz) = r_["pos"], r_["size"]
        u.add(f"Painted {r_['name']}", "Box", (x, y, z), (sx - 2, sy + 0.6, sz + 0.6), (0.55, 0.08, 0.06), "Painted Frame",
              region=GEAR, paint=True)
    if rails:
        u.addons["Painted Frame"] = 4


# -- campers and RVs --

POPUPS = ("Pop-up Roof", "Canvas", "Roof Panels", "Top Section", "Lift System", "Pop-top", "Hard Walls")


def _roof_items(u, kind):
    m = u.m
    lo, hi = car_box(m)
    L = hi[0] - lo[0]
    half = min(abs(lo[2]), hi[2])
    if any(has_part(m, p) for p in POPUPS) or half < 28:
        poptop = True
    else:
        poptop = False
    if kind == "rv":
        xs = [lo[0] + L * f for f in (0.30, 0.22, 0.38, 0.45, 0.15, 0.52)]
    else:
        xs = [lo[0] + L * f for f in (0.5, 0.38, 0.62, 0.3, 0.7)]
    if not has_part(m, "High Top") and poptop:
        return
    if kind == "camper" and not has_part(m, "Air Conditioner"):
        s = roof_spot(m, xs, 0, 30, 28)
        if s:
            x, y = s
            u.add("Roof AC Shroud", "Box", (x, y + 6.5, 0), (30, 13, 28), WHITE, "Roof Air Conditioner", edge=4,
                  steps=2, smooth=True)
            u.add("Roof AC Grille", "Box", (x - 15.2, y + 6, 0), (1, 6, 20), (0.6, 0.6, 0.62), "Roof Air Conditioner",
                  finish=1)
            u.addons["Roof Air Conditioner"] = 4
    zs = 0.42 * half
    name = "Solar Panels" if kind == "rv" else "Solar Panel"
    # two panels on an RV, one on a camper; a busy roof (pop-top, vents, AC) takes one, or one small panel
    for n, pw, pd, zz in ((2, 34, 26, zs), (1, 34, 26, zs), (1, 34, 26, -zs), (1, 24, 18, zs), (1, 24, 18, -zs), (1, 24, 18, 0)):
        if kind != "rv" and n == 2:
            continue
        s = roof_spot(m, xs, zz, (pw + 1) * n + 1, pd)
        if s:
            x, y = s
            for i in range(n):
                xi = x + (i - (n - 1) / 2) * (pw + 1)
                u.add(f"Solar Frame {i + 1}", "Box", (xi, y + 2, zz), (pw, 2, pd), (0.75, 0.76, 0.78), name)
                u.add(f"Solar Cells {i + 1}", "Box", (xi, y + 3.2, zz), (pw - 2, 1, pd - 2), SOLAR, name, finish=GLASSF)
            u.addons[name] = 2 * n
            break
    if kind == "rv" and not has_part(m, "Pop-top"):
        s = roof_spot(m, list(reversed(xs)), -zs, 26, 26)
        if s:
            x, y = s
            u.add("Dish Mount", "Round", (x, y + 3, -zs), (10, 6, 10), (0.2, 0.2, 0.22), "Satellite Dish")
            u.add("Dish Dome", "Ball", (x, y + 9, -zs), (24, 9, 24), WHITE, "Satellite Dish", smooth=True)
            u.addons["Satellite Dish"] = 2
        s = roof_spot(m, xs, 0, 50, 30)
        if s:
            x, y = s
            u.add("Cargo Box Shell", "Box", (x, y + 7, 0), (50, 14, 30), (0.08, 0.08, 0.09), "Roof Cargo Box", edge=6,
                  steps=2, smooth=True)
            for side, sz in (("Left", 1), ("Right", -1)):
                u.add(f"{side} Cargo Box Rail", "Box", (x, y + 1, sz * 12), (56, 2, 2.4), (0.25, 0.25, 0.27),
                      "Roof Cargo Box")
            u.addons["Roof Cargo Box"] = 4


def _rear(u, kind):
    m = u.m
    bump = pieces_of(m, "Rear Bumper")
    if not bump:
        return
    lo, hi = box(bump)
    xr = lo[0]
    ytop = hi[1]
    zh = (hi[2] - lo[2]) / 2
    if kind == "camper" and zh > 24:
        zg = -zh * 0.5
        u.add("Generator Case", "Box", (xr + 8, ytop + 8, zg), (14, 16, 22), GEN_RED, "Generator", region=ENGINE,
              edge=3, steps=2, smooth=True)
        u.add("Generator Handle", "Box", (xr + 8, ytop + 17, zg), (3, 2, 16), BLACK, "Generator", region=ENGINE)
        u.addons["Generator"] = 2
    zb = zh * 0.45 if kind == "camper" else -zh * 0.45
    if zh > 20:
        u.add("Bike Rack Mast", "Round", (xr - 3, ytop + 16, zb), (3, 32, 3), BLACK, "Bike Rack")
        u.add("Bike Rack Base", "Box", (xr - 3, ytop + 1, zb), (8, 2, 8), BLACK, "Bike Rack")
        for i, dz in enumerate((-6, 6)):
            u.add(f"Bike Rack Arm {i + 1}", "Round", (xr - 10, ytop + 30, zb + dz), (2.5, 14, 2.5), BLACK, "Bike Rack",
                  rot=(0, 0, 90))
        u.addons["Bike Rack"] = 2
    if kind == "rv":
        yb = lo[1]
        u.add("Tow Bar Receiver", "Box", (xr - 5, yb + 2, 0), (12, 5, 5), BLACK, "Tow Bar")
        u.add("Tow Bar Head", "Box", (xr - 12, yb + 4, 0), (4, 8, 8), (0.3, 0.3, 0.32), "Tow Bar")
        for side, s in (("Left", 1), ("Right", -1)):
            u.add(f"{side} Tow Bar Arm", "Round", (xr - 13, yb + 18, s * 8), (3, 28, 3), (0.3, 0.3, 0.32), "Tow Bar",
                  rot=(s * 15, 0, 0))
        u.addons["Tow Bar"] = 2


def _wheel_parts(m):
    out = []
    for p in m.pieces:
        if p["shape"] == "Wheel" and p.get("region") == GEAR:
            k = kpart(p)
            if k not in out and "Spare" not in k:
                out.append(k)
    return out


def camper(u):
    m = u.m
    _roof_items(u, "camper")
    if has_part(m, "Awning"):
        _power_awning(u)
    if has_part(m, "Tail Lights"):
        u.clone("Tail Lights", "LED Tail Lights", "LED", recolor=None,
                edit=lambda p, q: q.update(color=list(LED_RED), finish=LIGHT) if q.get("finish") == LIGHT or max(q["color"]) > 0.5 and q["color"][0] > 0.5 > q["color"][1] else None)
        u.swap("Tail Lights", "LED Tail Lights")
    caps = has_part(m, "Hubcaps")
    for stock in ("Left Wheel", "Right Wheel", "Left Wheels", "Right Wheels"):
        if not has_part(m, stock):
            continue
        up = stock.replace("Wheel", "Chrome Wheel")
        new = u.clone(stock, up, "Chrome", recolor=lambda p: list(CHROME) if p["shape"] == "Wheel" or max(p["color"]) > 0.3 else None)
        if not caps:
            for q in [q for q in new if q["shape"] == "Wheel"][:2]:
                (x, y, z), d, w = q["pos"], q["size"][0], q["size"][2]
                s = 1 if z > 0 else -1
                u.add(q["name"] + " Moon Cap", "Ball", (x, y, z + s * (w / 2 + 1)), (d * 0.42, d * 0.42, 5), CHROME,
                      up, region=GEAR, smooth=True)
        u.swap(stock, up)
    if caps:
        u.clone("Hubcaps", "Chrome Moon Caps", "Moon", recolor=lambda p: list(CHROME))
        u.swap("Hubcaps", "Chrome Moon Caps")
    if has_part(m, "Tongue Jack"):
        new = u.clone("Tongue Jack", "Electric Tongue Jack", "Electric", recolor=None)
        lo, hi = box(new)
        u.add("Jack Motor", "Round", ((lo[0] + hi[0]) / 2, hi[1] + 4, (lo[2] + hi[2]) / 2), (7, 8, 7), BLACK,
              "Electric Tongue Jack", smooth=True)
        u.swap("Tongue Jack", "Electric Tongue Jack")
    _electric_jacks(u)
    _rear(u, "camper")
    for stock in ("Fridge", "Icebox"):
        if has_part(m, stock):
            u.clone(stock, "Retro Fridge", "Retro",
                    recolor=lambda p: list(MINT) if max(p["color"]) > 0.4 and p.get("finish") != LIGHT else None,
                    edit=lambda p, q: q.update(edge=max(q.get("edge", 0), 2.5), smooth=True) if q["shape"] == "Box" else None)
            u.swap(stock, "Retro Fridge")
            break
    if has_part(m, "Cabinets"):
        u.clone("Cabinets", "Wood Cabinets", "Wood",
                recolor=lambda p: list(WOOD) if p.get("finish") not in (LIGHT, GLASSF) and max(p["color"]) > 0.2 else None)
        u.swap("Cabinets", "Wood Cabinets")
    if has_part(m, "Galley Hatch") and has_part(m, "Axle"):
        new = u.clone("Axle", "Off-Road Axle", "Off-Road", recolor=lambda p: list(BLACK),
                      edit=lambda p, q: _scale(q, 1.3, 1.3, 1))
        lo, hi = box(new)
        for side, s in (("Left", 1), ("Right", -1)):
            z = hi[2] - 10 if s > 0 else lo[2] + 10
            u.add(f"{side} Off-Road Shock", "Round", ((lo[0] + hi[0]) / 2 + 6, hi[1] + 8, z), (4, 18, 4), AMBER,
                  "Off-Road Axle", region=GEAR, rot=(0, 0, 20))
        u.swap("Axle", "Off-Road Axle")


def _electric_jacks(u):
    """Power versions of whatever jacks the camper ships with (motor box on each jack leg)."""
    m = u.m
    for stock in ("Stabilizer Jacks", "Landing Jacks", "Camper Jacks"):
        if not has_part(m, stock):
            continue
        up = "Electric " + stock
        new = u.clone(stock, up, "Electric", recolor=None)
        legs = [q for q in new if "Bracket" not in q["name"] and "Crank" not in q["name"] and "Foot" not in q["name"]
                and q["size"][1] >= max(q["size"][0], q["size"][2])]
        for q in legs:
            (x, y, z), (sx, sy, sz) = q["pos"], q["size"]
            s = 1 if z > 0 else -1
            u.add(q["name"] + " Motor", "Round", (x, y + sy / 2 - 3, z + s * (sz / 2 + 3)), (5, 7, 5), BLACK, up,
                  region=GEAR, smooth=True)
        u.swap(stock, up)


def _levelling_jacks(u):
    """Stock screw-down Leveling Jacks -> Hydraulic Leveling Jacks (silver rams, wide black pads, a pump)."""
    m = u.m
    if not has_part(m, "Leveling Jacks"):
        return
    up = "Hydraulic Leveling Jacks"
    new = u.clone("Leveling Jacks", up, "Hydraulic", recolor=lambda p: [0.78, 0.78, 0.80])
    lo, hi = box(new)
    for q in list(new):
        (x, y, z), (sx, sy, sz) = q["pos"], q["size"]
        u.add(q["name"] + " Pad", "Box", (x, y - sy / 2 - 1, z), (14, 2, 14), BLACK, up, region=GEAR)
    import rvkit
    spot = None
    for px in [lo[0] + 20 + 6 * k for k in range(int((hi[0] - lo[0] - 40) / 6) + 1)]:
        for zz in (0, 14, -14):
            for py in (hi[1] - 4, hi[1] - 8, hi[1] - 12):
                if rvkit._clear(m, (px - 6, py - 4, zz - 5), (px + 6, py + 4, zz + 5)):
                    spot = (px, py, zz)
                    break
            if spot:
                break
        if spot:
            break
    if spot:
        u.add("Leveling Pump", "Box", spot, (12, 8, 10), (0.15, 0.15, 0.16), up, region=GEAR, edge=1.5)
    u.swap("Leveling Jacks", up)

def _power_awning(u):
    new = u.clone("Awning", "Power Awning", "Power", recolor=None)
    lo, hi = box(new)
    u.add("Awning Motor", "Round", (hi[0] + 2.5, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2), (6, 5, 6), BLACK,
          "Power Awning", rot=(0, 0, 90), smooth=True)
    u.swap("Awning", "Power Awning")


def rv(u):
    m = u.m
    _roof_items(u, "rv")
    if "Solar Panels" not in u.addons and pieces_of(m, "Rear Bumper"):
        # no room for panels (a pop-top or a rounded roof): a portable generator on a rear bumper tray instead
        lo, hi = box(pieces_of(m, "Rear Bumper"))
        zg = -(hi[2] - lo[2]) * 0.25
        u.add("Generator Tray", "Box", (lo[0] - 6, hi[1] + 0.8, zg), (14, 1.6, 24), BLACK, "Portable Generator", region=ENGINE)
        u.add("Portable Generator Case", "Box", (lo[0] - 6, hi[1] + 9, zg), (12, 15, 20), GEN_RED, "Portable Generator", region=ENGINE,
              edge=3, steps=2, smooth=True)
        u.add("Portable Generator Handle", "Box", (lo[0] - 6, hi[1] + 17.5, zg), (3, 2, 14), BLACK, "Portable Generator", region=ENGINE)
        u.addons["Portable Generator"] = 2
    if has_part(m, "Awning"):
        _power_awning(u)
    if has_part(m, "Headlights"):
        def led(p, q):
            if q.get("finish") == LIGHT:
                q["color"] = list(LED_WHITE)
        u.clone("Headlights", "LED Headlights", "LED", recolor=None, edit=led)
        u.swap("Headlights", "LED Headlights")
    if has_part(m, "Muffler"):
        u.clone("Muffler", "Performance Exhaust", "Performance", edit=lambda p, q: _scale(q, 0.9, 1.05, 0.9))
        u.swap("Muffler", "Performance Exhaust")
    # chrome liners on every outer wheel
    n = 0
    for part in _wheel_parts(m):
        ws = [p for p in pieces_of(m, part) if p["shape"] == "Wheel"]
        outer = sorted(ws, key=lambda p: -abs(p["pos"][2]))[0]
        (x, y, z), d, w = outer["pos"], outer["size"][0], outer["size"][2]
        s = 1 if z > 0 else -1
        u.add(f"{part} Liner", "Round", (x, y, z + s * (w / 2 + 0.8)), (d * 0.6, 1.4, d * 0.6), CHROME,
              "Chrome Wheel Liners", region=GEAR, rot=(90, 0, 0), smooth=True)
        n += 1
    if n:
        u.addons["Chrome Wheel Liners"] = 0
    _levelling_jacks(u)
    _rear(u, "rv")


def apply(m):
    if getattr(m, "upgrades", None) is not None:
        return m.upgrades
    u = Up(m)
    k = kind_of(m)
    if k == "semi_trailer":  # the parts-range thread's trailer catalog (trailer_upgrades.py), once it exists
        try:
            import trailer_upgrades
            trailer_upgrades.apply(u)
        except ImportError:
            pass
    else:
        {"rig": semi, "camper": camper, "rv": rv}[k](u)
    if k == "rig":
        semi_extras(u)
        semi_interior(u)
    m.upgrades = u
    return u


def finish_deps(m, rules):
    """An upgrade comes off and goes on like the part it replaces: same attach list, and anything that had to come
    off before the stock part also has to come off before the upgrade."""
    u = getattr(m, "upgrades", None)
    if u is None:
        return
    for stock, ups in u.swaps:
        if stock not in rules:
            continue
        for up in ups:
            if up not in rules:
                continue
            for key in ("attach", "remove"):
                for n in rules[stock].get(key, []):
                    if n not in rules[up].setdefault(key, []):
                        rules[up][key].append(n)
            # what had to come off before the stock part must also wait for the upgrade (an attach on the stock
            # part is met by the upgrade through AMEA, set in ship_rigs.py: attach lists are all-of)
            for other, r in rules.items():
                if stock in r.get("remove", []) and up not in r["remove"] and other not in ups and other != up:
                    r["remove"].append(up)
        for up in ups:
            for key in ("attach", "remove"):
                if up in rules and not rules[up].get(key):
                    rules[up].pop(key, None)


def semi_interior(u):
    """INTERIOR tab (Fett's pick B5, interior thread): dash gauges as their own part, stereo + CB, carpet, headliner,
    door panels, and the upgrades Sport Gauges, Custom Stereo, Plush Carpet, Suede Headliner, Custom Door Panels and
    three seat covers (cabin.add_semi; prices, swaps and custom flags come from cabin.py through kit.py)."""
    import cabin
    added = cabin.add_semi(u.m)
    for p in added:
        if p not in INSIDE:
            INSIDE.append(p)
    for p in ("Seats", "Air-Ride Seats", "Steering Wheel", "Dash", "Sleeper Fridge", "Sleeper TV", "Sleeper Microwave"):
        if p not in INSIDE:
            INSIDE.append(p)
    return added

