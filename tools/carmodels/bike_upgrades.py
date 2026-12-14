"""Full parts range for bikes (Fett, 2026-12-13: no vehicle ships missing a sensible part).

complete(m) runs on a built bike (rules already set by its builder) before styling. For every item of the bike
standard (data/kinds/bike.json "standard") the bike still lacks, it adds one sensible upgrade that fits what that
bike is: a slip-on, a performance air filter, a custom seat, rearsets or billet pegs, a flyscreen, auxiliary lights,
a rack, tail bag or top case, sliders, an engine guard or a skid plate, sport or knobby tires. Items a bike can't
sensibly have (no lights on a motocross bike, no rear suspension on a rigid minibike) go to m.kit_skip with a reason,
which the ship scripts write into car.json "kit_skip" (tools/kitcheck.py reads it).

Swapped upgrades are recolored copies of the stock part (they swap with it: one new mutex bit) and only where no
other part needs the stock one fitted first (rules have no AMEA, so a swap there would block that part); otherwise
the upgrade is a bolt-on. Bolts: tools/parts/bolt_standard.py enforce, run later by the ship scripts.
"""
import copy
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from parts import part_of, part_box, BLACK, CHROME, LIGHT, GLASS, GLASSF, BODY, GEAR, ENGINE, WHITE  # noqa: E402
import kitcheck  # noqa: E402

CARBON = (0.12, 0.12, 0.13)
RED_POD = (0.75, 0.12, 0.10)
ALLOY = (0.72, 0.74, 0.78)
SEAT_BROWN = (0.24, 0.14, 0.08)
SMOKE = (0.22, 0.24, 0.27)
LAMP = (1.0, 0.97, 0.88)

PRICES = {"Slip-on Exhaust": (60, 420), "Performance Expansion Chamber": (60, 380), "Performance Air Filter": (15, 90),
          "Custom Seat": (40, 320), "Gel Seat Pad": (20, 120), "Rearsets": (60, 380), "Billet Footpegs": (20, 140),
          "Highway Pegs": (25, 160), "Billet Grips": (10, 60), "Flyscreen": (25, 150), "Auxiliary Lights": (40, 260), "Rear Rack": (25, 160),
          "Tail Bag": (30, 180), "Top Case": (50, 300), "Leather Saddlebags": (90, 600), "Frame Sliders": (30, 180),
          "Engine Guard": (50, 300), "Saddlebag Guards": (40, 240), "Skid Plate": (30, 200), "Crash Bars": (40, 240),
          "Front Sport Tire": (40, 220), "Rear Sport Tire": (50, 260), "Front Knobby Tire": (30, 180),
          "Rear Knobby Tire": (40, 220)}


def _standard():
    j = json.load(open(os.path.join(kitcheck.ROOT, "data", "kinds", "bike.json")))
    return j["standard"]


def _parts(m):
    out = []
    for p in m.pieces:
        q = part_of(p)
        if q and q not in out and not q.startswith("_"):
            out.append(q)
    return out


def _records(m):
    return [(p, bool(m.rules.get(p, {}).get("custom"))) for p in _parts(m)]


def _missing(m, std, skip):
    missing, _, _ = kitcheck.check_parts("bike", _records(m), std, skip)
    return missing


def _has(m, part):
    return any(part_of(p) == part for p in m.pieces)


def _stock(m, *names):
    for n in names:
        if _has(m, n) and not m.rules.get(n, {}).get("custom"):
            return n
    return None


def _kind(m):
    """dirt / sport / scooter / cruiser / standard, from the parts the builder gave it."""
    stock = {p for p in _parts(m) if not m.rules.get(p, {}).get("custom")}
    if {"Leg Shield", "Floor Panel", "Engine Cowl"} & stock:
        return "scooter"
    if {"Skid Plate", "Radiator Shrouds", "License Plates", "Recoil Starter", "Engine Shroud"} & stock or "Expansion Chamber" in stock:
        return "dirt"
    if {"Upper Fairing", "Belly Pan", "Seat Cowl"} & stock or "Clip-ons" in stock:
        return "sport"
    if {"Floorboards", "Primary Cover", "Pushrod Tubes", "Batwing Fairing"} & stock:
        return "cruiser"
    return "standard"


def _free_bit(m):
    used = 0
    for r in m.rules.values():
        used |= int(r.get("mutex", 0))
    for b in range(64):
        if not used >> b & 1:
            return b
    raise RuntimeError("no free mutex bit")


def _needed_by_others(m, part):
    return any(part in r.get("attach", []) for n, r in m.rules.items() if n != part)


def _rule(m, name, attach=(), remove_from=()):
    r = {"custom": True, "cost": list(PRICES.get(name, (20, 150))), "bolts": []}
    r["attach"] = [a for a in attach if a in m.rules]
    m.rules[name] = r
    for host in remove_from:  # the host part can't come off while this sits on it
        if host in m.rules:
            lst = m.rules[host].setdefault("remove", [])
            if name not in lst:
                lst.append(name)
    return r


def _swap_copy(m, stock, up, color, move=(0, 0, 0), finish=None):
    """A recolored copy of the stock part that swaps with it (one new mutex bit), standing where it stood."""
    src = [p for p in m.pieces if part_of(p) == stock]
    if not src or _has(m, up):
        return False
    for p in src:
        q = copy.deepcopy(p)
        q["name"] = f"{up} {p['name']}" if p["name"] != stock else up
        q.pop("node", None)
        q["part"] = up
        q["pos"] = [round(q["pos"][i] + move[i], 2) for i in range(3)]
        if color is not None:
            q["color"] = list(color)
            q["paint"] = False
        if finish is not None:
            q["finish"] = finish
        m.pieces.append(q)
    st = m.rules[stock]
    bit = _free_bit(m)
    st["mutex"] = int(st.get("mutex", 0)) | 1 << bit
    r = _rule(m, up, attach=st.get("attach", []))
    r["mutex"] = 1 << bit
    for n, other in m.rules.items():  # parts the stock one blocks block the copy too
        if n not in (stock, up) and stock in other.get("remove", []) and up not in other["remove"]:
            other["remove"].append(up)
    r["remove"] = [x for x in st.get("remove", []) if x != up]
    return True


def _box(m, part):
    try:
        return part_box(m, part)
    except KeyError:
        return None


def _add(m, name, shape, pos, size, color, part, region=BODY, **kw):
    p = {"name": name, "shape": shape, "region": region, "pos": [round(v, 2) for v in pos], "rot": [round(v, 2) for v in kw.pop("rot", (0, 0, 0))],
         "size": [round(max(v, 0.25), 2) for v in size], "color": list(color), "paint": False, "finish": kw.pop("finish", 0), "special": 0,
         "part": part}
    p.update(kw)
    m.pieces.append(p)
    return p


# ---- one maker per standard item: return True when it added a part ----------------------------------------------

def exhaust_up(m, kind):
    stock = _stock(m, "Muffler", "Mufflers")
    if stock:
        return _swap_copy(m, stock, "Slip-on Exhaust", CARBON, finish=12)
    stock = _stock(m, "Expansion Chamber")
    if stock:
        return _swap_copy(m, stock, "Performance Expansion Chamber", CHROME)
    return False


def intake_up(m, kind):
    stock = _stock(m, "Air Cleaner", "Air Filter")
    if stock and not _needed_by_others(m, stock):
        return _swap_copy(m, stock, "Performance Air Filter", RED_POD)
    return False


def seat_up(m, kind):
    stock = _stock(m, "Seat")
    if not stock:
        return False
    if not _needed_by_others(m, stock):
        return _swap_copy(m, stock, "Custom Seat", SEAT_BROWN)
    lo, hi = _box(m, stock)
    L = (hi[0] - lo[0]) * 0.45
    _add(m, "Gel Seat Pad", "Box", (hi[0] - L / 2 - 1, hi[1] + 0.4, 0), (L, 0.8, (hi[2] - lo[2]) * 0.8), (0.10, 0.10, 0.11), "Gel Seat Pad", edge=0.6)
    _rule(m, "Gel Seat Pad", attach=[stock], remove_from=[stock])
    return True


def bars_up(m, kind):
    stock = _stock(m, "Footpegs")
    if stock and not _needed_by_others(m, stock):
        if kind == "sport":
            return _swap_copy(m, stock, "Rearsets", ALLOY, move=(-9, 6, 0))
        return _swap_copy(m, stock, "Billet Footpegs", CHROME)
    if _stock(m, "Floorboards", "Engine Guard"):
        host = _stock(m, "Engine Guard", "Floorboards")
        lo, hi = _box(m, host)
        x, y = hi[0] - 1, (lo[1] + hi[1]) / 2
        for side, z in (("Left", 1), ("Right", -1)):
            _add(m, f"{side} Highway Peg", "Tube", (x + 2, y, z * (hi[2] + 3)), (2, 2, 7), CHROME, "Highway Pegs", region=GEAR,
                 path=[[0, 0, -z * 3], [0, 0, z * 3]], thick=2.0, smooth=True)
        _rule(m, "Highway Pegs", attach=[host], remove_from=[host])
        return True
    bars = _stock(m, "Handlebars")
    grips = [p for p in m.pieces if part_of(p) == bars and "Grip" in p["name"]] if bars else []
    if grips and not _has(m, "Billet Grips"):  # minibikes: no pegs to change, so ribbed billet grips over the stock ones
        for p in grips:
            q = copy.deepcopy(p)
            q["name"] = "Billet Grips " + p["name"].replace("Handlebars ", "")
            q.pop("node", None)
            q["part"] = "Billet Grips"
            q["size"] = [round(v * 1.12, 2) for v in q["size"]]
            q["color"] = list(ALLOY)
            q["paint"] = False
            m.pieces.append(q)
        _rule(m, "Billet Grips", attach=[bars], remove_from=[bars])
        return True
    return False


def screen_up(m, kind):
    hl = _stock(m, "Headlight")
    if not hl:
        return False
    lo, hi = _box(m, hl)
    w = max(10.0, (hi[2] - lo[2]) * 1.2)
    _add(m, "Flyscreen", "Box", (hi[0] - 3, hi[1] + 4, 0), (0.8, 9, w), SMOKE, "Flyscreen", finish=GLASSF, rot=(0, 0, 28), edge=0.4)
    _rule(m, "Flyscreen", attach=[hl], remove_from=[hl])
    return True


def lights_up(m, kind):
    hl = _stock(m, "Headlight")
    if not hl:
        return False
    lo, hi = _box(m, hl)
    host = _stock(m, "Fork Legs", "Triple Clamp") or hl
    hz = max(hi[2], 5.0)
    for side, z in (("Left", 1), ("Right", -1)):
        _add(m, f"{side} Auxiliary Light", "Round", (hi[0] - 2, lo[1] - 3, z * (hz + 3)), (4.5, 1.6, 4.5), LAMP, "Auxiliary Lights",
             finish=LIGHT, rot=(0, 0, -90), smooth=True)
        _add(m, f"{side} Auxiliary Light Can", "Round", (hi[0] - 3.5, lo[1] - 3, z * (hz + 3)), (5, 2.5, 5), BLACK, "Auxiliary Lights",
             rot=(0, 0, -90), smooth=True)
    _rule(m, "Auxiliary Lights", attach=[host], remove_from=[host])
    return True


def luggage_up(m, kind):
    seat = _stock(m, "Seat")
    fender = _stock(m, "Rear Fender", "Seat Cowl", "Rear Body", "Body Panels")
    if not seat:
        return False
    slo, shi = _box(m, seat)
    if kind == "sport":
        _add(m, "Tail Bag", "Box", (slo[0] + 7, shi[1] + 4, 0), (12, 8, 13), (0.08, 0.08, 0.09), "Tail Bag", edge=2)
        _rule(m, "Tail Bag", attach=[seat], remove_from=[seat])
        return True
    x0 = slo[0] - 3
    if kind == "scooter":
        _add(m, "Top Case Box", "Box", (x0 - 2, shi[1] + 8, 0), (15, 12, 17), (0.14, 0.14, 0.15), "Top Case", edge=3)
        _add(m, "Top Case Lens", "Box", (x0 - 9.6, shi[1] + 7, 0), (0.4, 2.4, 9), (0.75, 0.08, 0.08), "Top Case", finish=LIGHT)
        _rule(m, "Top Case", attach=[fender or seat], remove_from=[fender or seat])
        return True
    y = shi[1] - 1
    _add(m, "Rear Rack Plate", "Box", (x0 - 6, y, 0), (14, 0.8, 11), BLACK, "Rear Rack", edge=0.3)
    for side, z in (("Left", 1), ("Right", -1)):
        _add(m, f"{side} Rear Rack Rail", "Box", (x0 - 6, y + 0.8, z * 5.2), (15, 1.4, 1.2), BLACK, "Rear Rack", edge=0.4)
        _add(m, f"{side} Rear Rack Strut", "Box", (x0 + 1, y - 3, z * 5.2), (1.2, 6, 1.2), BLACK, "Rear Rack", edge=0.3)
    _rule(m, "Rear Rack", attach=[fender or seat], remove_from=[fender or seat])
    return True


def protection_up(m, kind):
    case = _stock(m, "Crankcase", "Engine Block")
    if not case:
        return False
    lo, hi = _box(m, case)
    cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    if kind == "dirt" and not _has(m, "Skid Plate"):
        _add(m, "Skid Plate", "Box", (cx, lo[1] - 1.2, 0), (hi[0] - lo[0] + 4, 1.2, max(8.0, hi[2] - lo[2])), ALLOY, "Skid Plate", region=GEAR, edge=0.4)
        _rule(m, "Skid Plate", remove_from=[case])
        return True
    if kind == "dirt":
        name = "Frame Guards"
        for side, z in (("Left", 1), ("Right", -1)):
            _add(m, f"{side} Frame Guard", "Box", (cx - 4, cy + 2, z * (hi[2] + 1)), (10, 4, 0.8), BLACK, name, region=GEAR, edge=0.3)
        _rule(m, name)
        return True
    if kind == "sport" and not _has(m, "Frame Sliders"):
        for side, z in (("Left", 1), ("Right", -1)):
            _add(m, f"{side} Frame Slider", "Round", (cx + 2, hi[1] - 2, z * (hi[2] + 3)), (3.2, 5, 3.2), BLACK, "Frame Sliders",
                 region=GEAR, rot=(90, 0, 0), smooth=True)
        _rule(m, "Frame Sliders")
        return True
    if kind in ("scooter",) or (kind == "sport"):
        name = "Crash Bars"
    else:
        name = "Saddlebag Guards" if _has(m, "Engine Guard") else "Engine Guard"
    if name == "Saddlebag Guards":
        r = _box(m, _stock(m, "Rear Shocks", "Rear Fender") or case)
        x0, y0, zz = r[0][0], (r[0][1] + r[1][1]) / 2, max(r[1][2], 8.0) + 3
        for side, z in (("Left", 1), ("Right", -1)):
            _add(m, f"{side} Saddlebag Guard", "Tube", (x0, y0, z * zz), (14, 10, 2), CHROME, name, region=GEAR,
                 path=[[6, -5, 0], [3, 5, 0], [-6, 5, 0], [-6, -5, 0]], thick=1.6, smooth=True)
        _rule(m, name)
        return True
    zz = max(hi[2], 7.0) + 4
    for side, z in (("Left", 1), ("Right", -1)):
        _add(m, f"{side} {name[:-1] if name.endswith('s') else name} Hoop", "Tube", (hi[0] + 2, cy + 2, z * zz), (6, 16, 2), CHROME, name,
             region=GEAR, path=[[-3, -8, 0], [3, -4, 0], [3, 4, 0], [-3, 8, 0]], thick=2.0, smooth=True)
    _rule(m, name)
    return True


def tires_up(m, kind):
    tires = [p for p in _parts(m) if p.endswith(" Tire") and not m.rules.get(p, {}).get("custom") and not _needed_by_others(m, p)]
    if not tires:
        return False
    word = "Knobby" if kind == "dirt" else "Sport"
    done = False
    for t in tires:
        up = t[:-len("Tire")] + word + " Tire"
        if _has(m, up):
            continue
        done |= _swap_copy(m, t, up, (0.10, 0.10, 0.11))
        PRICES.setdefault(up, (40, 220))
        m.rules[up]["cost"] = list(PRICES[up])
    return done


MAKERS = {"Exhaust upgrade": exhaust_up, "Intake upgrade": intake_up, "Seat upgrade": seat_up, "Bars or controls": bars_up,
          "Screen or fairing": screen_up, "Lights": lights_up, "Luggage or rack": luggage_up, "Protection": protection_up,
          "Tires or wheels": tires_up}

# Things a bike of this sort can't sensibly have (kitcheck skip reasons).
NO_LIGHTS = "a race or trail machine with no lights"
SKIPS = {
    "dirt_nolights": {"Headlight": NO_LIGHTS, "Tail light": NO_LIGHTS, "Lights": NO_LIGHTS, "Screen or fairing": NO_LIGHTS,
                      "Luggage or rack": "a motocross racer carries nothing"},
    "rigid": {"Rear suspension": "a rigid frame: no rear suspension"},
}


def complete(m):
    """Adds the missing standard upgrades; sets m.kit_skip ({label: reason}) for what can't sensibly be added."""
    std = _standard()
    kind = _kind(m)
    skip = {}
    stock = set(p for p in _parts(m) if not m.rules.get(p, {}).get("custom"))
    if not any(re.search("headlight", p, re.I) for p in stock):  # minibikes and motocross racers: no lights at all
        skip.update({k: v for k, v in SKIPS["dirt_nolights"].items() if k != "Luggage or rack" or "License Plates" in stock})
    if not any(re.search(r"shock|swingarm|suspension", p, re.I) for p in stock):
        skip.update(SKIPS["rigid"])
    for label in [x for x in _missing(m, std, skip)]:
        if label.startswith("upgrade: "):
            fn = MAKERS.get(label[len("upgrade: "):])
            if fn:
                fn(m, kind)
    # still short of min_upgrades: add the remaining makers that apply, in order, until the count is met
    for fn in MAKERS.values():
        left = _missing(m, std, skip)
        if not any(x.startswith("only ") for x in left):
            break
        fn(m, kind)
    m.kit_skip = skip
    return [x for x in _missing(m, std, skip)]
