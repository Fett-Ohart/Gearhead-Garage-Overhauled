"""Service parts on semis and RVs for the quick service jobs (gap check N4, src/service.cpp matches these names):
Oil Filter, Engine Oil (filler cap + dipstick), Coolant (overflow tank), Wiper Blades, and brake linings: Front/Rear
Brake Pads on RVs, Front/Rear Brake Shoes on the semis' air drums. Placed from the parts each model already has
(engine block, radiator, windshield, brakes), so every builder gets them without its own code. Campers and trailers
get none. Called from rigkit.rules_with before the rules are made."""
from parts import ENGINE, GEAR, BODY, BLACK, DARK, part_of, part_box  # noqa: E402

PRICES = {"Engine Oil": (8, 60), "Coolant": (6, 45), "Wiper Blades": (4, 30), "Oil Filter": (5, 40),
          "Front Brake Pads": (15, 120), "Rear Brake Pads": (15, 120),
          "Front Brake Shoes": (25, 220), "Rear Brake Shoes": (25, 220)}
BOLTS = {k: 2 for k in PRICES}
YELLOW = (0.85, 0.70, 0.15)
COOLANT = (0.92, 0.92, 0.88)


def _box(m, part):
    try:
        return part_box(m, part)
    except KeyError:
        return None


def _parts(m):
    return {part_of(p) for p in m.pieces} - {None}


def add(m, kind):
    if kind not in ("rig", "rv"):
        return []
    have = _parts(m)
    added = []
    eng = _box(m, "Engine Block")
    if eng:
        lo, hi = eng
        cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
        L, W = hi[0] - lo[0], hi[2] - lo[2]
        if "Engine Oil" not in have:
            m.add("Oil Filler Cap", "Round", (cx + L * 0.25, hi[1] + 1.5, cz + W * 0.15), (5, 3, 5), YELLOW,
                  region=ENGINE, part="Engine Oil", smooth=True)
            m.add("Oil Dipstick", "Round", (cx - L * 0.2, hi[1] - 6, hi[2] + 1.2), (1.4, 16, 1.4), YELLOW,
                  region=ENGINE, part="Engine Oil")
            m.add("Dipstick Handle", "Round", (cx - L * 0.2, hi[1] + 2.5, hi[2] + 1.2), (3.5, 1.5, 3.5), YELLOW,
                  region=ENGINE, part="Engine Oil")
            added.append("Engine Oil")
        if "Oil Filter" not in have:
            m.add("Oil Filter", "Round", (cx, lo[1] + 6, lo[2] - 4), (7, 10, 7), (0.15, 0.25, 0.55), region=ENGINE,
                  part="Oil Filter", smooth=True)
            added.append("Oil Filter")
    rad = _box(m, "Radiator")
    if rad and "Coolant" not in have:
        lo, hi = rad
        m.add("Coolant Overflow Tank", "Box", (lo[0] - 7, hi[1] - 9, hi[2] - 7), (8, 12, 7), COOLANT,
              region=ENGINE, part="Coolant", edge=1.5)
        m.add("Coolant Cap", "Round", (lo[0] - 7, hi[1] - 2, hi[2] - 7), (3.5, 2, 3.5), BLACK, region=ENGINE,
              part="Coolant")
        added.append("Coolant")
    ws = _box(m, "Windshield") or _box(m, "Front Window")
    if ws and "Wiper Blades" not in have:
        old = [p for p in m.pieces if part_of(p) in ("Wipers", "Wiper")]
        if old:  # a builder's own wipers become the service part
            for p in old:
                p["part"] = "Wiper Blades"
        else:
            lo, hi = ws
            W = hi[2] - lo[2]
            for sz in (-1, 1):
                m.add(f"{'Left' if sz > 0 else 'Right'} Wiper Blade", "Box", (hi[0] + 0.6, lo[1] + 2.5, sz * W * 0.2),
                      (1.6, 1.2, W * 0.36), BLACK, region=BODY, part="Wiper Blades")
        added.append("Wiper Blades")
    # brake linings, one small piece inside each brake (hidden in the drum or caliper, real all the same)
    shoes = kind == "rig"
    front = "Front Brake Shoes" if shoes else "Front Brake Pads"
    rear = "Rear Brake Shoes" if shoes else "Rear Brake Pads"
    for part in sorted(have):
        low = part.lower()
        if "brake" not in low or "engine brake" in low or "pad" in low or "shoe" in low or "big brake" in low:
            continue
        if not ("left" in low or "right" in low):
            continue
        is_front = "steer" in low or ("front" in low and not shoes)
        name = front if is_front else rear
        if name in have:
            continue
        lo, hi = part_box(m, part)
        c = [(a + b) / 2 for a, b in zip(lo, hi)]
        inward = -1 if c[2] > 0 else 1
        m.add(f"{part} Lining", "Box", (c[0], c[1], c[2] + inward * 1.0), (max(0.5, (hi[0] - lo[0]) * 0.5), max(0.5, (hi[1] - lo[1]) * 0.25), 1.2),
              DARK, region=GEAR, part=name)
        if name not in added:
            added.append(name)
    return added
