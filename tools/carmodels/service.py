"""Service parts (2026-12-13, gap check N4, for the quick service jobs in src/service.*): the wear parts a shop
changes most, as stock parts every new car carries: Oil Filter, Engine Oil (the filler cap and dipstick), Coolant
(the overflow bottle), Spark Plugs (under the plug wires), Front/Rear Brake Pads (in the calipers) and Wiper Blades
(the wipers, grouped out of the windshield in kit.finish_car). Names are what service::of() matches."""
from parts import *  # noqa: F401,F403
from parts import ENGINE, GEAR, BLACK, DARK, CHROME  # noqa: E402

PRICES = {"Oil Filter": (2, 15), "Engine Oil": (3, 30), "Coolant": (3, 25), "Spark Plugs": (2, 24),
          "Front Brake Pads": (5, 45), "Rear Brake Pads": (5, 45), "Wiper Blades": (2, 20)}
WHEELS = [f"{s} {w} Wheel" for w in ("Front", "Rear") for s in ("Left", "Right")]
ORANGE = (0.90, 0.45, 0.08)


def add(m, g, d):
    e, b, s = d["e"], d["b"], d["s"]
    m.add("Oil Filter", "Round", (e + 10 * s, b + 8 * s, -(22 * s + 3.5)), (8 * s, 10 * s, 8 * s), ORANGE, region=ENGINE,
          rot=(90, 0, 0), smooth=True)
    m.add("Oil Filler Cap", "Round", (e - 20 * s, b + 49 * s + 1.0, -17 * s), (5 * s, 2.0, 5 * s), (0.95, 0.80, 0.10),
          region=ENGINE, part="Engine Oil")
    m.add("Oil Dipstick", "Round", (e - 8 * s, b + 44 * s, -(22 * s + 1.5)), (1.6, 12 * s, 1.6), (0.95, 0.80, 0.10),
          region=ENGINE, part="Engine Oil")
    m.add("Coolant Bottle", "Box", (e + 24 * s, b + 36 * s, 30 * s), (10 * s, 12 * s, 7 * s), (0.92, 0.92, 0.88),
          region=ENGINE, part="Coolant", edge=1.0, steps=1, smooth=True)
    m.add("Coolant Cap", "Round", (e + 24 * s, b + 42 * s + 0.8, 30 * s), (3.5 * s, 1.6, 3.5 * s), BLACK, region=ENGINE,
          part="Coolant")
    for side, sz in (("Left", 1), ("Right", -1)):
        for i, xx in enumerate((-18, 0, 18)):
            m.add(f"{side} Spark Plug {i + 1}", "Round", (e + xx * s, b + 41 * s, sz * (24 * s)), (2.0, 4 * s, 2.0),
                  (0.85, 0.85, 0.82), region=ENGINE, rot=(90, 0, 0), part="Spark Plugs")
    R, wz, tw = g["R"], g["wz"], g["tw"]
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            zc = sz * (wz - tw * 0.2)
            m.add(f"{side} {where} Brake Pad", "Box", (ax - R * 0.38 + 3.0, G + R * 1.22 - 2.0, zc), (2.0, 6, 4.4), DARK,
                  region=GEAR, part=f"{where} Brake Pads")


def deps(dep, present):
    dep("Oil Filter", "attach", ["Engine Block"])
    dep("Engine Block", "remove", ["Oil Filter", "Engine Oil", "Spark Plugs"])
    dep("Engine Oil", "attach", ["Engine Block"])
    dep("Coolant", "attach", ["Radiator", "Performance Radiator"])
    for r in ("Radiator", "Performance Radiator"):
        dep(r, "remove", ["Coolant"])
    for h in ("Left Cylinder Head", "Right Cylinder Head"):
        dep(h, "remove", ["Spark Plugs"])
    dep("Spark Plugs", "attach", ["Left Cylinder Head", "Right Cylinder Head"])
    dep("Spark Plugs", "remove", ["Spark Plug Wires"])
    for where in ("Front", "Rear"):
        pads = f"{where} Brake Pads"
        wheels = [w for w in WHEELS if where in w]
        brakes = [w.replace(" Wheel", " Brake") for w in wheels] + [w.replace(" Wheel", " Big Brake") for w in wheels]
        dep(pads, "attach", brakes)
        dep(pads, "remove", wheels + [w.replace(" Wheel", " Sport Wheel") for w in wheels] +
            [p for p in present if any(p.startswith(w.replace(" Wheel", "")) and (p.endswith(" Rim") or p.endswith(" Tire"))
                                       for w in wheels)])
        for br in brakes:
            dep(br, "remove", [pads])
    dep("Windshield", "remove", ["Wiper Blades"])
    dep("Wiper Blades", "attach", ["Windshield"])


def bolts(m, part, face, box):
    if part == "Oil Filter":
        lo, hi = box(["Oil Filter"])
        return face(lo, hi, 2, -1, [(0.3, 0.5), (0.7, 0.5)], inset=0.5)
    if part == "Engine Oil":
        lo, hi = box(["Oil Filler Cap"])
        a = face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.3)
        lo, hi = box(["Oil Dipstick"])
        return a + face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.3)
    if part == "Coolant":
        lo, hi = box(["Coolant Bottle"])
        return face(lo, hi, 2, 1, [(0.25, 0.5), (0.75, 0.5)], inset=0.5)
    if part == "Spark Plugs":
        out = []
        for side in ("Left", "Right"):
            for i in (1, 3):
                lo, hi = box([f"{side} Spark Plug {i}"])
                out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.3)
        return out
    if part in ("Front Brake Pads", "Rear Brake Pads"):
        where = part.split()[0]
        out = []
        for side in ("Left", "Right"):
            lo, hi = box([f"{side} {where} Brake Pad"])
            out += face(lo, hi, 1, 1, [(0.5, 0.5)], inset=0.3)
        return out
    if part == "Wiper Blades":
        lo, hi = box()
        return face(lo, hi, 1, 1, [(0.2, 0.5), (0.8, 0.5)], inset=0.3)
    return None
