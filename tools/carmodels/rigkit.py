"""Shared pieces for the semi tractors (kind "rig"), campers (kind "camper") and RVs (kind "rv").

Built on parts.py / kit.py like the 2002-2010 cars: 64 game units a meter, +x front, +z the left side, y up from the
ground G. A rig is about 7.5 m long (480 units): it fits the workshop bay, a lot space and the auction turntable,
which all size themselves from the model (tested Dec 2026, data/kinds/rig.json "length").

Workshop parts follow the approved semi parts list (plan page, Dec 13 2026): engine (block, head, turbo, charge air
cooler, radiator, water pump, starter and batteries, air compressor and dryer, injection pump, oil filter, air
cleaners, manifold, engine brake), body (hood with grille, bumper, lights, fenders, cab, doors, windshield, sleeper,
mirrors, visor, air horns, steps, tanks, boxes, seats, fairings) and running gear (frame, steer axle and springs,
tandem axles, air ride, transmission, driveshafts, air brakes, air tanks, fifth wheel, 10 wheels, mud flaps).
"""
import re
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: F401,F403
from parts import ENGINE, GEAR, BODY, G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, GLASSF, LIGHT, GRILLE, HUB  # noqa
import kit  # noqa: E402

ALU = (0.80, 0.81, 0.84)       # polished aluminum (tanks, wheels)
STEEL = (0.38, 0.39, 0.41)
RUBBER = (0.07, 0.07, 0.08)
VINYL = (0.32, 0.22, 0.16)

# Prices (min, max): a semi part costs about 2-4x a car part of the same kind (rig.json "prices": "car" keeps the
# car price curve; these are the factory ranges MAKE CAR writes).
RIG_PRICES = {
    "Engine Block": (900, 4200), "Cylinder Head": (300, 1600), "Turbocharger": (250, 1400),
    "Charge Air Cooler": (150, 900), "Radiator": (150, 1100), "Fan": (40, 300), "Water Pump": (60, 380),
    "Alternator": (60, 420), "Starter": (60, 380), "Batteries": (80, 520), "Air Compressor": (150, 900),
    "Air Dryer": (60, 420), "Injection Pump": (300, 2200), "Fuel Filters": (8, 60), "Oil Filter": (6, 40),
    "Air Cleaners": (30, 260), "Exhaust Manifold": (80, 500), "Engine Brake": (200, 1300), "Exhaust Stacks": (60, 600),
    "Hood": (175, 1400), "Grille": (36, 400), "Front Bumper": (55, 500), "Headlights": (20, 260),
    "Cab Marker Lights": (5, 60), "Left Front Fender": (30, 250), "Right Front Fender": (30, 250),
    "Left Door": (66, 525), "Right Door": (66, 525), "Windshield": (40, 450), "Door Windows": (20, 260),
    "Sleeper Windows": (15, 200), "Wipers": (4, 40), "Left Mirror": (15, 150), "Right Mirror": (15, 150),
    "Sun Visor": (40, 400), "Air Horns": (30, 280), "Left Steps": (20, 220), "Right Steps": (20, 220),
    "Deck Plate": (30, 260), "Left Fuel Tank": (150, 1100), "Right Fuel Tank": (150, 1100), "Battery Box": (30, 260),
    "Tool Box": (30, 260), "Seats": (62, 560), "Steering Wheel": (20, 200), "Dash": (30, 300), "Bunk": (40, 400),
    "Roof Fairing": (100, 900), "Steer Axle": (300, 2000), "Front Springs": (80, 600), "Front Shocks": (30, 220),
    "Front Drive Axle": (500, 3200), "Rear Drive Axle": (500, 3200), "Air Ride": (120, 900),
    "Transmission": (700, 4800), "Driveshafts": (80, 600), "Air Tanks": (40, 320), "Fifth Wheel": (250, 1800),
    "Mud Flaps": (10, 120), "Quarter Fenders": (30, 300), "Gladhands": (5, 50), "Tail Lights": (10, 120),
    "Exhaust Pipe": (40, 300), "Muffler": (31, 350), "Fuel Pump": (60, 420), "Grab Handles": (5, 60),
}
for _s in ("Left", "Right"):
    RIG_PRICES[f"{_s} Steer Wheel"] = (120, 700)
    for _a in ("Front", "Rear"):
        RIG_PRICES[f"{_s} {_a} Drive Wheels"] = (200, 1300)
        RIG_PRICES[f"{_s} {_a} Brakes"] = (40, 300)
    RIG_PRICES[f"{_s} Steer Brakes"] = (40, 300)


def flat_bolts(n):
    """n bolts spread on the part's outward face (kit.bolts_for's bolt_counts)."""
    return n


def lug_wheel(m, name, x, z, dia, width, *, inner=None, hub=HUB, part=None):
    """A truck wheel: tire + polished rim (the Wheel shape draws the hub) and a raised hub cap with lug studs."""
    y = G + dia / 2
    sz = 1 if z > 0 else -1
    m.add(name, "Wheel", (x, y, z), (dia, dia, width), color=hub, region=GEAR, part=part or name, smooth=True)
    if inner is not None:
        m.add(name + " Inner", "Wheel", (x, y, inner), (dia, dia, width), color=hub, region=GEAR, part=part or name,
              smooth=True)
    m.add(name + " Hub", "Round", (x, y, z + sz * (width / 2 + 1.2)), (dia * 0.2, 3, dia * 0.2), color=ALU,
          region=GEAR, rot=(90, 0, 0), part=part or name, smooth=True)


def save_kind(m, path, kind, interior=()):
    """Save a model with its vehicle type and the pieces of the INTERIOR tab (kinds with "interior": true)."""
    import rig_upgrades
    inside = set(interior) | set(rig_upgrades.INSIDE)
    if getattr(m, "rules", None):
        rig_upgrades.finish_deps(m, m.rules)
    for p in m.pieces:
        if p["name"] in inside or kit_part(p) in inside:
            p["interior"] = True
    one_region_per_part(m)
    left_hand_drive(m)
    import mounts   # a bracket for any part that would hang in the air (after the side swap: final spots)
    mounts.attach_floating(m)
    if getattr(m, "rules", None) and os.environ.get("GH_BOLT_STANDARD", "1") != "0":
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
        import bolt_standard   # bolts the side swap left on the other side, or on a box face: back onto their part
        bolt_standard.resnap(m, rules=m.rules)
    doc = m.save(path)
    doc["kind"] = kind
    import json
    with open(path, "w") as f:
        json.dump(doc, f, indent=1)
    return doc


def _key(p, flip):
    z = -p["pos"][2] if flip else p["pos"][2]
    r = p.get("rot", [0, 0, 0])
    rr = (-r[0], -r[1], r[2]) if flip else tuple(r)
    return (p["shape"], tuple(round(v, 1) for v in p["size"]), round(p["pos"][0], 1), round(p["pos"][1], 1),
            round(z, 1))


SWAP = re.compile(r"\b(Left|Right)\b")


def swap_lr(s):
    return SWAP.sub(lambda mm: "Right" if mm.group(1) == "Left" else "Left", s)


def one_region_per_part(m):
    """A part whose pieces sit in two tabs (an exhaust from the engine down to the frame, tape on the body and on the
    bumper) would become two parts of the same name sharing one bolt list: all its pieces join the tab most of
    them are in. Returns the parts changed."""
    from collections import Counter
    by = {}
    for p in m.pieces:
        if not p.get("hidden"):
            by.setdefault(kit_part(p), []).append(p)
    prefix = {1: "#", 2: "$", 3: "^"}
    changed = []
    for part, ps in by.items():
        regs = Counter(p.get("region", 1) for p in ps)
        if len(regs) < 2:
            continue
        top = max(regs, key=lambda r: (regs[r], -[p.get("region", 1) for p in ps].index(r)))
        for p in ps:
            p["region"] = top
            if p.get("node") and p["node"][:1] in "#$^" and p["node"][1:] == part:
                p["node"] = prefix.get(top, p["node"][:1]) + part
        changed.append(part)
    return changed


def _mirror_mesh_z(mesh):
    """Mirrors a piece's own mesh across its local z (positions and normals), keeping the faces outward."""
    for key, k in (("pos", 3), ("normal", 3), ("uv", 2)):
        v = mesh.get(key)
        if not v:
            continue
        tri = [v[i:i + 3 * k] for i in range(0, len(v), 3 * k)]
        out = []
        for t in tri:
            a, b, c = t[:k], t[k:2 * k], t[2 * k:3 * k]
            if key != "uv":
                a, b, c = ([x[0], x[1], -x[2]] for x in (a, b, c))
            out += a + c + b
        mesh[key] = out


def left_hand_drive(m):
    """The builders took +z as the vehicle's left, but in game +z is its RIGHT side (glTF is right-handed).
    Pieces with a mirror twin stay where they are and swap their Left/Right names; pieces without one (the
    steering wheel, a single stack, the entry door...) move to the other side and keep their names.
    Returns the names of the moved pieces."""
    have = {}
    for p in m.pieces:
        have.setdefault(_key(p, False), []).append(p)
    moved = []
    for p in m.pieces:
        if abs(p["pos"][2]) < 0.05 and not any(abs(v) > 0.01 for v in p.get("rot", [0, 0, 0])[:2]) and "path" not in p:
            continue
        if _key(p, True) in have:
            continue
        moved.append(p)
    moved_ids = {id(p) for p in moved}
    from parts import piece_box
    boxes = {id(p): piece_box(p) for p in m.pieces}
    for p in moved:
        p["pos"][2] = round(-p["pos"][2], 2)
        r = p.get("rot", [0, 0, 0])
        p["rot"] = [round(-r[0], 2), round(-r[1], 2), r[2]]
        if "path" in p:
            p["path"] = [[q[0], q[1], round(-q[2], 3)] for q in p["path"]]
        if p.get("mesh"):   # a library part's own triangles: mirror them too (moving alone would turn its face inward)
            _mirror_mesh_z(p["mesh"])
    # parts: a part whose pieces all moved keeps its name and its bolts move; otherwise it swaps Left/Right
    by_part = {}
    for p in m.pieces:
        by_part.setdefault(p.get("part") or p["name"], []).append(p)
    rename = {}
    for part, ps in by_part.items():
        mv = [id(p) in moved_ids for p in ps]
        if all(mv):
            rule = m.rules.get(part)
            if rule and rule.get("bolts"):
                rule["bolts"] = [[b[0], b[1], round(-b[2], 2)] for b in rule["bolts"]]
        else:
            if any(mv):
                rule = m.rules.get(part)
                if rule and rule.get("bolts"):   # bolts on a moved piece (and on no kept one) move with it
                    def inside(b, p, pad=1.5):
                        lo, hi = boxes[id(p)]
                        return all(lo[a] - pad <= b[a] <= hi[a] + pad for a in range(3))
                    rule["bolts"] = [[b[0], b[1], round(-b[2], 2)]
                                     if any(inside(b, p) for p in ps if id(p) in moved_ids)
                                     and not any(inside(b, p) for p in ps if id(p) not in moved_ids) else b
                                     for b in rule["bolts"]]
            if not SWAP.search(part):
                continue
            rename[part] = swap_lr(part)
    for p in m.pieces:
        if (p.get("part") or p["name"]) in rename and p.get("node"):   # library pieces name their mesh after the part
            p["node"] = swap_lr(p["node"])
        if id(p) not in moved_ids:
            p["name"] = swap_lr(p["name"])
        if p.get("part") in rename:
            p["part"] = rename[p["part"]]
    # names are unique again? (a moved "Left X" and a kept "Right X" -> "Left X" would clash)
    names = [p["name"] for p in m.pieces]
    assert len(names) == len(set(names)), [n for n in names if names.count(n) > 1][:5]

    def fix(v):
        if isinstance(v, str):
            return rename.get(v, v)
        if isinstance(v, list):
            return [fix(x) for x in v]
        if isinstance(v, dict):
            return {k: fix(x) for k, x in v.items()}
        return v
    m.rules = {rename.get(k, k): fix(v) for k, v in m.rules.items()}
    return [p["name"] for p in moved]


def kit_part(p):
    return p.get("part") or p["name"]


def _spread(m, part, n):
    """n bolts on the part's face that looks out of the vehicle (as kit.bolts_for's bolt_counts)."""
    if n <= 0:
        return []
    lo, hi = part_box(m, part)
    clo, chi = kit.car_box(m)
    best, axis, sign = -1, 1, 1
    for a in range(3):
        c, cc, ch = (lo[a] + hi[a]) / 2, (clo[a] + chi[a]) / 2, max((chi[a] - clo[a]) / 2, 1)
        if abs(c - cc) / ch > best:
            best, axis, sign = abs(c - cc) / ch, a, (1 if c >= cc else -1)
    ua = (axis + 1) % 3
    long_u = (hi[ua] - lo[ua]) >= (hi[(axis + 2) % 3] - lo[(axis + 2) % 3])
    fr = [((k + 0.5) / n, 0.5) if long_u else (0.5, (k + 0.5) / n) for k in range(n)]
    return kit.face(lo, hi, axis, sign, fr)


def rules_with(m, g, prices):
    """kit.add_rules with these prices and the rig/camper bolt rules (g["extra_bolts"], then g["bolt_counts"])."""
    import rig_upgrades
    import rig_service
    service = rig_service.add(m, rig_upgrades.kind_of(m))  # oil, coolant, wipers, brake linings (quick service jobs)
    up = rig_upgrades.apply(m)
    if g.get("parts_library", True) and os.environ.get("GH_PARTS_LIBRARY", "1") != "0":
        import partlib_rig  # detailed library parts in place of the plain stand-ins (their own bolt spots)
        partlib_rig.detail_rig(m, g.get("kind", "rig"))
    if not getattr(m, "holiday_done", False) and rig_upgrades.kind_of(m) in __import__("holiday_kit").RIG_PARTS:  # holiday picks P1-P6: the bolt-ons that suit this rig, after its upgrades
        import holiday_kit
        k = rig_upgrades.kind_of(m)
        roof = holiday_kit.rig_roof(m, k)
        holiday_kit.add_holiday(m, dict(g, roof=roof) if roof else {k_: v for k_, v in g.items() if k_ != "roof"},
                                holiday_kit.RIG_PARTS[k], by_part=True)
        m.holiday_done = True
    saved = dict(kit.PRICES)
    saved_swaps = list(kit.SWAPS)
    kit.PRICES.update({k: v for k, v in rig_service.PRICES.items() if k in service})
    kit.PRICES.update(prices)
    kit.PRICES.update({k: v for k, v in rig_upgrades.PRICES.items() if k not in prices})
    kit.SWAPS.extend((stock, list(ups)) for stock, ups in up.swaps)
    car_bolts = kit.bolts_for

    def bolts(mm, gg, part):
        # a rig's own parts: its lug rings and counts first (the car rules look for car pieces by name)
        extra = gg.get("extra_bolts", {}).get(part)
        if extra:
            return extra(mm, part)
        lib = getattr(mm, "lib_bolts", {}).get(part)
        if lib:
            return [tuple(b) for b in lib]
        if part in gg.get("bolt_counts", {}):
            return _spread(mm, part, gg["bolt_counts"][part])
        return car_bolts(mm, gg, part)
    kit.bolts_for = bolts
    try:
        g = dict(g)
        g.setdefault("kind", "rig")
        g["custom"] = set(g.get("custom", ())) | {u for _, ups in up.swaps for u in ups} | set(up.addons)
        g["bolt_counts"] = dict({k: rig_service.BOLTS[k] for k in service}, **dict(g.get("bolt_counts", {}), **up.addons))
        rules = kit.add_rules(m, g)
        for stock, ups in up.swaps:  # an upgrade bolts on where the stock part did
            for u in ups:
                if stock in rules and u in rules and rules[stock].get("bolts"):
                    rules[u]["bolts"] = [list(b) for b in rules[stock]["bolts"]]
    finally:
        kit.SWAPS[:] = saved_swaps
        kit.bolts_for = car_bolts
        kit.PRICES.clear()
        kit.PRICES.update(saved)
    lug_nuts(m, rules)
    return rules


def lug_nuts(m, rules):
    """A lug nut on each wheel bolt, so the Air Ratchet's marks sit on real nuts (wheel parts drawn with the Wheel shape)."""
    wheels = {}
    for p in m.pieces:
        if p.get("shape") == "Wheel":
            wheels.setdefault(p.get("part", p["name"]), p)
    have = {p["name"] for p in m.pieces}
    for part, p in wheels.items():
        bolts = (rules.get(part) or {}).get("bolts") or []
        dia, w, z = p["size"][0], p["size"][2], p["pos"][2]
        if not bolts or p["rot"][1] in (90, -90):
            continue
        sz = 1 if z >= 0 else -1
        nut = max(1.6, dia * 0.045)
        for k, (bx, by, bz) in enumerate(bolts):
            name = f"{part} Lug Nut {k + 1}"
            if name in have or abs(bz - z) > w:
                continue
            m.add(name, "Round", (bx, by, z + sz * (w / 2 + 1.4)), (nut, 3.4, nut), color=STEEL, region=p.get("region"),
                  rot=(90, 0, 0), part=part, smooth=True)


def dep_adder(rules):
    present = set(rules)

    def dep(part, kind_, names):
        names = [n for n in names if n in present and n != part]
        if part in present and names:
            rules[part].setdefault(kind_, []).extend(n for n in names if n not in rules[part].get(kind_, []))
    return dep


def rig_rules(m, g):
    """Rules for a semi: prices from RIG_PRICES, bolts spread on each part's outer face (counts from g["bolt_counts"]),
    and the take-apart order (heads before the block, wheels before the brakes, tanks before their straps...)."""
    rules = rules_with(m, g, RIG_PRICES)
    present = set(rules)

    def dep(part, kind_, names):
        names = [n for n in names if n in present and n != part]
        if part in present and names:
            rules[part].setdefault(kind_, []).extend(n for n in names if n not in rules[part].get(kind_, []))
    dep("Engine Block", "remove", ["Cylinder Head", "Turbocharger", "Starter", "Alternator", "Water Pump", "Fan",
                                   "Exhaust Manifold", "Air Compressor", "Injection Pump", "Oil Filter"])
    for p in ("Cylinder Head", "Turbocharger", "Starter", "Alternator", "Water Pump", "Fan", "Exhaust Manifold",
              "Air Compressor", "Injection Pump", "Oil Filter"):
        dep(p, "attach", ["Engine Block"])
    dep("Cylinder Head", "remove", ["Engine Brake", "Exhaust Manifold"])
    dep("Engine Brake", "attach", ["Cylinder Head"])
    dep("Exhaust Manifold", "remove", ["Turbocharger"])
    dep("Turbocharger", "attach", ["Exhaust Manifold"])
    dep("Water Pump", "remove", ["Fan"])
    dep("Radiator", "remove", ["Grille", "Charge Air Cooler"])
    dep("Charge Air Cooler", "remove", ["Grille"])
    dep("Air Dryer", "attach", ["Air Compressor"])
    dep("Air Compressor", "remove", ["Air Dryer"])
    dep("Fuel Filters", "attach", ["Injection Pump"])
    dep("Injection Pump", "remove", ["Fuel Filters"])
    dep("Transmission", "remove", ["Driveshafts"])
    dep("Driveshafts", "attach", ["Transmission", "Front Drive Axle"])
    dep("Front Drive Axle", "remove", ["Driveshafts", "Left Front Drive Wheels", "Right Front Drive Wheels"])
    dep("Rear Drive Axle", "remove", ["Left Rear Drive Wheels", "Right Rear Drive Wheels"])
    dep("Steer Axle", "remove", ["Left Steer Wheel", "Right Steer Wheel"])
    for s in ("Left", "Right"):
        dep(f"{s} Steer Wheel", "attach", [f"{s} Steer Brakes"])
        dep(f"{s} Steer Brakes", "remove", [f"{s} Steer Wheel"])
        for a in ("Front", "Rear"):
            dep(f"{s} {a} Drive Wheels", "attach", [f"{s} {a} Brakes"])
            dep(f"{s} {a} Brakes", "remove", [f"{s} {a} Drive Wheels"])
        dep(f"{s} Fuel Tank", "remove", [f"{s} Steps"])
        dep(f"{s} Front Fender", "attach", ["Hood"])
        dep("Hood", "remove", [f"{s} Front Fender"])
    dep("Grille", "attach", ["Hood"])
    dep("Hood", "remove", ["Grille", "Headlights"])
    dep("Headlights", "attach", ["Hood"])
    dep("Muffler", "attach", ["Exhaust Pipe"])
    dep("Exhaust Pipe", "remove", ["Muffler"])
    dep("Exhaust Stacks", "attach", ["Muffler"])
    dep("Muffler", "remove", ["Exhaust Stacks"])
    dep("Batteries", "attach", ["Battery Box"])
    dep("Battery Box", "remove", ["Batteries"])
    dep("Air Ride", "attach", ["Rear Drive Axle"])
    m.rules = rules
    return rules
