"""Full-range pass, K3 (2026-12-14): service-duty kits as bolt-ons for the cars they fit.
Police (4-door cars, SUVs): Police Light Bar, Push Bar, Spotlight, Partition.
Taxi (4-door cars, minivans): Taxi Sign, Taxi Meter, Partition.
Fire chief (4-door cars, SUVs): Fire Chief Light Bar, Siren Speaker, Push Bar.
Ambulance (full-size vans): Ambulance Light Bar, Siren Speaker, Rear Step.
Tow truck (pickups with a bed): Wrecker Boom, Wheel Lift.
The roof pieces (the light bars, the taxi sign, the roof rack and the truck light bar) take one roof spot: they swap
with each other (ROOF, one mutex bit in kit.add_rules). A part the builder already draws (the Crown Victoria's
police and taxi trims) is left alone. Run after cabin.add (the taxi meter sits on the dash)."""
import math
from parts import *  # noqa: F401,F403
from parts import BLACK, CHROME, DARK, RED, WHITE, AMBER, LIGHT, GLASSF, BODY, GEAR  # noqa: E402

BLUE = (0.15, 0.25, 0.85)
YELLOW = (0.98, 0.85, 0.20)
STEEL = (0.45, 0.46, 0.48)

PRICES = {"Police Light Bar": (40, 450), "Push Bar": (25, 280), "Spotlight": (10, 120), "Partition": (20, 260),
          "Taxi Sign": (10, 90), "Taxi Meter": (15, 150), "Fire Chief Light Bar": (40, 420), "Siren Speaker": (15, 160),
          "Ambulance Light Bar": (45, 480), "Rear Step": (10, 90), "Wrecker Boom": (120, 1500), "Wheel Lift": (80, 900)}
CUSTOM = set(PRICES)
ROOF = ["Police Light Bar", "Fire Chief Light Bar", "Ambulance Light Bar", "Taxi Sign", "Roof Rack", "Light Bar"]
# a bolt-on comes off before the stock part it is fixed to
ON = {"Push Bar": "Front Bumper", "Siren Speaker": "Front Bumper", "Rear Step": "Rear Bumper", "Wheel Lift": "Rear Bumper",
      "Taxi Meter": "Dash"}
BUMPER_SWAPS = {"Front Bumper": ["Front Chrome Bumper", "Front Carbon Bumper"],
                "Rear Bumper": ["Rear Chrome Bumper", "Rear Carbon Bumper"]}
PACKAGES = {"police": ["Police Light Bar", "Push Bar", "Spotlight", "Partition"],
            "taxi": ["Taxi Sign", "Taxi Meter", "Partition"],
            "fire_chief": ["Fire Chief Light Bar", "Siren Speaker", "Push Bar"],
            "ambulance": ["Ambulance Light Bar", "Siren Speaker", "Rear Step"],
            "tow": ["Wrecker Boom", "Wheel Lift"]}
MINIVANS = ("Odyssey", "Sienna", "Caravan", "Town & Country", "Quest", "Freestar", "Uplander", "Sedona", "Element")
SKIP = ("Prowler", "Hummer H1")   # show cars and the like: no duty kits


def duties(m, g):
    """Which duty kits this car gets."""
    if any(k in m.name for k in SKIP) or g.get("classic") or g.get("duty") is False:
        return []
    kind = g.get("kind", "car")
    roof = bool(g.get("roof"))
    four = len([d for d in g.get("doors", []) if d.startswith("Left ")]) >= 2
    mini = any(k in m.name for k in MINIVANS)
    out = []
    if roof and ((kind == "car" and four) or kind == "suv"):
        out += ["police", "fire_chief"]
    if roof and ((kind == "car" and four) or mini):
        out.append("taxi")
    if kind == "van" and roof and not mini:
        out.append("ambulance")
    if kind == "truck" and has(m, "Bed Floor"):
        out.append("tow")
    return out


def _roof_bar(m, g, part, lamps):
    x0, x1, yt, half = g["roof"]
    xl = x0 + (x1 - x0) * 0.62
    w = min(half - 6, 34)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} {part} Foot", "Box", (xl, yt + 1.2, sz * (w - 5)), (5, 2.4, 3), BLACK, part=part)
    m.add(f"{part} Base", "Box", (xl, yt + 3.4, 0), (8, 2.2, 2 * w), DARK, part=part, edge=1, steps=1, smooth=True)
    n = len(lamps)
    for i, col in enumerate(lamps):
        z0 = -w + 1 + i * (2 * w - 2) / n
        m.add(f"{part} Lamp {i + 1}", "Box", (xl, yt + 6.3, z0 + (2 * w - 2) / n / 2), (7.4, 3.6, (2 * w - 2) / n - 0.6), col,
              finish=LIGHT, part=part, edge=1.2, steps=1, smooth=True)


def police_bar(m, g):
    _roof_bar(m, g, "Police Light Bar", [RED, RED, WHITE, BLUE, BLUE])


def fire_bar(m, g):
    _roof_bar(m, g, "Fire Chief Light Bar", [RED, RED, WHITE, RED, RED])


def ambulance_bar(m, g):
    _roof_bar(m, g, "Ambulance Light Bar", [RED, WHITE, AMBER, WHITE, RED])


def taxi_sign(m, g):
    x0, x1, yt, half = g["roof"]
    xl = x0 + (x1 - x0) * 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Taxi Sign Foot", "Box", (xl, yt + 1.2, sz * 9), (5, 2.4, 3), BLACK, part="Taxi Sign")
    m.add("Taxi Sign Box", "Box", (xl, yt + 7, 0), (7, 9, 26), YELLOW, finish=LIGHT, part="Taxi Sign", edge=2.5, steps=2,
          smooth=True)
    for side, sx in (("Front", 1), ("Back", -1)):
        m.add(f"Taxi Sign {side} Band", "Box", (xl + sx * 3.6, yt + 7, 0), (0.4, 3, 20), BLACK, part="Taxi Sign")


def push_bar(m):
    lo, hi = part_box(m, "Front Bumper")
    x = hi[0] + 2.5
    hw = min((hi[2] - lo[2]) / 2 * 0.55, 26)
    y0, y1 = lo[1] + 1, hi[1] + 12
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Push Bar Upright", "Box", (x, (y0 + y1) / 2, sz * (hw - 3)), (3.4, y1 - y0, 3.4), BLACK, part="Push Bar",
              edge=1.2, steps=1, smooth=True)
        m.add(f"{side} Push Bar Bracket", "Box", (x - 2.2, (lo[1] + hi[1]) / 2, sz * (hw - 3)), (2.6, 4, 4), DARK,
              part="Push Bar")
    for i, y in enumerate((y0 + 4, y1 - 1.6)):
        m.add(f"Push Bar Cross {i + 1}", "Box", (x, y, 0), (3.4, 3.2, 2 * hw), BLACK, part="Push Bar", edge=1.2, steps=1,
              smooth=True)


def siren(m):
    lo, hi = part_box(m, "Front Bumper")
    zc = (hi[2] - lo[2]) * 0.22
    yc = (lo[1] + hi[1]) / 2
    m.add("Siren Speaker Bracket", "Box", (hi[0] + 0.8, yc, zc), (1.6, 6, 7), DARK, part="Siren Speaker")
    m.add("Siren Speaker Horn", "Box", (hi[0] + 3.4, yc, zc), (3.6, 7, 8.5), BLACK, part="Siren Speaker", edge=1.2, steps=1,
          smooth=True)
    m.add("Siren Speaker Grille", "Box", (hi[0] + 5.3, yc, zc), (0.4, 5.6, 7), STEEL, part="Siren Speaker")


def spotlight(m, g):
    x0, x1, yt, half = g["roof"]
    x, z = x1 - 6, half - 5
    m.add("Spotlight Mount", "Round", (x, yt + 1.4, z), (3, 2.8, 3), BLACK, part="Spotlight")
    m.add("Spotlight Lamp", "Round", (x + 1, yt + 5.2, z), (6, 5, 6), CHROME, rot=(0, 0, 90), part="Spotlight", smooth=True)
    m.add("Spotlight Lens", "Round", (x + 3.6, yt + 5.2, z), (5, 0.4, 5), WHITE, finish=LIGHT, rot=(0, 0, 90),
          part="Spotlight")


def partition(m, g):
    seat = piece(m, "Left Seat")
    x0, x1, yt, half = g["roof"]
    xs = seat["pos"][0] - seat["size"][0] / 2 - 2.5
    floor = seat["pos"][1] - seat["size"][1] / 2
    top = yt - 4
    w = half - 4
    if top - floor < 10:
        return
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Partition Post", "Box", (xs, (floor + top) / 2, sz * (w - 1)), (1.6, top - floor, 2), BLACK,
              region=BODY, part="Partition")
    m.add("Partition Lower", "Box", (xs, floor + (top - floor) * 0.27, 0), (1.2, (top - floor) * 0.54, 2 * w - 4), DARK,
          region=BODY, part="Partition")
    m.add("Partition Window", "Box", (xs, floor + (top - floor) * 0.77, 0), (0.6, (top - floor) * 0.42, 2 * w - 4),
          (0.55, 0.62, 0.66), finish=GLASSF, region=BODY, part="Partition")


def taxi_meter(m):
    lo, hi = part_box(m, "Dash")
    x = (lo[0] + hi[0]) / 2
    z = -(hi[2] - lo[2]) * 0.18
    y = surface_y(m, [p["name"] for p in m.pieces if part_of(p) == "Dash"], x, z)
    if y is None:
        y = hi[1]
    m.add("Taxi Meter Box", "Box", (x, y + 2.2, z), (5, 4.4, 8), BLACK, region=BODY, part="Taxi Meter", edge=0.8, steps=1,
          smooth=True)
    m.add("Taxi Meter Display", "Box", (x - 2.6, y + 2.6, z), (0.3, 1.6, 6), (0.95, 0.25, 0.15), finish=LIGHT,
          region=BODY, part="Taxi Meter")


def rear_step(m):
    lo, hi = part_box(m, "Rear Bumper")
    m.add("Rear Step Plate", "Box", (lo[0] - 4, lo[1] - 0.6, 0), (10, 1.6, (hi[2] - lo[2]) * 0.5), STEEL, part="Rear Step",
          edge=0.4)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Rear Step Arm", "Box", (lo[0] + 1, lo[1] - 0.6, sz * (hi[2] - lo[2]) * 0.2), (8, 1.6, 2.4), BLACK,
              part="Rear Step")


def wrecker_boom(m):
    lo, hi = piece_box(piece(m, "Bed Floor"))
    xb, y = lo[0] + 18, hi[1]
    body = (0.95, 0.70, 0.10)
    m.add("Wrecker Base", "Box", (xb, y + 5, 0), (16, 10, 28), (0.80, 0.10, 0.10), region=GEAR, part="Wrecker Boom",
          edge=1.2, steps=1, smooth=True)
    ym = y + 10 + 24
    m.add("Wrecker Mast", "Box", (xb, (y + 10 + ym) / 2, 0), (6, ym - y - 10, 7), body, region=GEAR, part="Wrecker Boom",
          edge=0.8, steps=1, smooth=True)
    xt, yt = lo[0] - 10, ym + 8
    ln = math.hypot(xb - xt, yt - ym)
    ang = math.degrees(math.atan2(yt - ym, xb - xt))
    m.add("Wrecker Arm", "Box", ((xb + xt) / 2, (ym + yt) / 2, 0), (ln, 5, 5), body, region=GEAR, rot=(0, 0, -ang),
          part="Wrecker Boom", edge=0.8, steps=1, smooth=True)
    m.add("Wrecker Winch", "Round", (xb + 5, y + 14, 0), (6, 14, 6), BLACK, region=GEAR, rot=(90, 0, 0), part="Wrecker Boom")
    m.add("Wrecker Sheave", "Round", (xt, yt, 0), (5, 3, 5), DARK, region=GEAR, rot=(90, 0, 0), part="Wrecker Boom")
    m.add("Wrecker Cable", "Box", (xt, yt - 9, 0), (0.6, 16, 0.6), BLACK, region=GEAR, part="Wrecker Boom")
    m.add("Wrecker Hook", "Box", (xt, yt - 18.5, 0), (3, 3.5, 1.4), CHROME, region=GEAR, part="Wrecker Boom")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Wrecker Lamp", "Round", (xb, ym + 2, sz * 4.5), (3, 3, 3), AMBER, finish=LIGHT, region=GEAR,
              part="Wrecker Boom")


def wheel_lift(m):
    lo, hi = part_box(m, "Rear Bumper")
    y = lo[1] - 1.5
    m.add("Wheel Lift Arm", "Box", (lo[0] - 6, y, 0), (20, 3, 5), (0.80, 0.10, 0.10), region=GEAR, part="Wheel Lift",
          edge=0.6)
    m.add("Wheel Lift Cross", "Box", (lo[0] - 15, y, 0), (3, 3, 40), DARK, region=GEAR, part="Wheel Lift")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Wheel Lift Fork", "Box", (lo[0] - 20, y, sz * 17), (8, 2.6, 2.6), DARK, region=GEAR, part="Wheel Lift")


def add(m, g, d=None):
    """Adds the duty kits that fit this car; returns the part names added."""
    made = []

    def make(part, fn, *a):
        if part in made or any(part_of(p) == part for p in m.pieces) or has(m, part):
            return
        if part in ROOF and not g.get("roof"):
            return
        need = {"Push Bar": "Front Bumper", "Siren Speaker": "Front Bumper", "Rear Step": "Rear Bumper",
                "Wheel Lift": "Rear Bumper", "Taxi Meter": "Dash", "Partition": "Left Seat"}.get(part)
        if need and not (has(m, need) or any(part_of(p) == need for p in m.pieces)):
            return
        before = len(m.pieces)
        fn(*a)
        if len(m.pieces) > before:
            made.append(part)

    for duty in duties(m, g):
        if duty == "police":
            make("Police Light Bar", police_bar, m, g)
            make("Push Bar", push_bar, m)
            make("Spotlight", spotlight, m, g)
            make("Partition", partition, m, g)
        elif duty == "taxi":
            make("Taxi Sign", taxi_sign, m, g)
            make("Taxi Meter", taxi_meter, m)
            make("Partition", partition, m, g)
        elif duty == "fire_chief":
            make("Fire Chief Light Bar", fire_bar, m, g)
            make("Siren Speaker", siren, m)
            make("Push Bar", push_bar, m)
        elif duty == "ambulance":
            make("Ambulance Light Bar", ambulance_bar, m, g)
            make("Siren Speaker", siren, m)
            make("Rear Step", rear_step, m)
        elif duty == "tow":
            make("Wrecker Boom", wrecker_boom, m)
            make("Wheel Lift", wheel_lift, m)
    return made


def bolts(m, part, face, box):
    """Bolt spots (None: not one of these parts)."""
    def feet(prefix):
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} {prefix} Foot"])
            out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.4)
        return out
    if part in ("Police Light Bar", "Fire Chief Light Bar", "Ambulance Light Bar", "Taxi Sign"):
        if not any(p["name"] == f"Left {part} Foot" for p in m.pieces):
            return None   # a builder's own (Crown Victoria trims)
        return feet(part)
    if part == "Push Bar" and any(p["name"] == "Left Push Bar Bracket" for p in m.pieces):
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Push Bar Bracket"])
            out += face(lo, hi, 1, 1, [(0.3, 0.5), (0.7, 0.5)], inset=0.4)
        return out
    if part == "Spotlight" and any(p["name"] == "Spotlight Mount" for p in m.pieces):
        lo, hi = box(["Spotlight Mount"])
        return face(lo, hi, 1, 1, [(0.3, 0.5), (0.7, 0.5)], inset=0.3)
    if part == "Partition":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Partition Post"])
            out += face(lo, hi, 0, -1, [(0.5, 0.15), (0.5, 0.85)], inset=0.3)
        return out
    if part == "Taxi Meter":
        lo, hi = box(["Taxi Meter Box"])
        return face(lo, hi, 2, 1, [(0.5, 0.5)], inset=0.3) + face(lo, hi, 2, -1, [(0.5, 0.5)], inset=0.3)
    if part == "Siren Speaker":
        lo, hi = box(["Siren Speaker Bracket"])
        return face(lo, hi, 0, 1, [(0.25, 0.5), (0.75, 0.5)], inset=0.3)
    if part == "Rear Step":
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} Rear Step Arm"])
            out += face(lo, hi, 1, -1, [(0.5, 0.3), (0.5, 0.75)], inset=0.3)
        return out
    if part == "Wrecker Boom":
        lo, hi = box(["Wrecker Base"])
        return face(lo, hi, 1, 1, [(0.15, 0.15), (0.15, 0.85), (0.85, 0.15), (0.85, 0.85)], inset=0.5)
    if part == "Wheel Lift":
        lo, hi = box(["Wheel Lift Arm"])
        return face(lo, hi, 1, 1, [(0.5, 0.75), (0.5, 0.92)], inset=0.4) + face(lo, hi, 1, -1, [(0.5, 0.75), (0.5, 0.92)], inset=0.4)
    return None


def deps(dep):
    for part, stock in ON.items():
        for s in [stock] + BUMPER_SWAPS.get(stock, []):   # on whichever bumper the car wears
            dep(s, "remove", [part])
            dep(part, "attach", [s])
    for s in ("Seats", "Bucket Seats"):
        dep("Partition", "attach", [s])
        dep(s, "remove", ["Partition"])
