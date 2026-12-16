"""Extra aftermarket parts for bikes and the off-road line-up (parts audit O1-O4, Fett's picks Dec 13).

On top of the full standard range (bike_upgrades.complete), each vehicle gets the extras that suit it where it has
the stock part to build on:
  bikes        LED Headlight (swaps with the headlight), Braided Brake Lines (master cylinder to front brake),
               Sprocket Kit (swaps with the sprockets)
  quads, SxS   Beadlock Rings (all four wheels), Clutch Kit (swaps with the CVT or clutch cover), Snorkel (air cleaner
               up to the bars)
  karts        Disc Brake Kit (swaps with the rear brakes), Torque Converter Kit (swaps with a plain clutch)
  buggies      Spare Tire Mount (a spare lying on the hood), Sun Top (canvas over the roll cage)
Every maker returns quietly when the vehicle lacks the part to build on, so nothing floats. Bolts come later from
tools/parts/bolt_standard.py (the ship scripts run it).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import part_of, BLACK, CHROME, LIGHT, GEAR, ENGINE  # noqa: E402
from bike_upgrades import PRICES, LAMP, ALLOY, _stock, _has, _needed_by_others, _swap_copy, _box, _add, _rule  # noqa: E402

GOLD = (0.86, 0.66, 0.18)
ANOD_RED = (0.72, 0.10, 0.08)
CANVAS = (0.10, 0.10, 0.11)
TIRE = (0.09, 0.09, 0.10)

PRICES.update({"LED Headlight": (40, 260), "Braided Brake Lines": (15, 110), "Sprocket Kit": (30, 190),
               "Beadlock Rings": (40, 280), "Clutch Kit": (50, 340), "Snorkel": (25, 170),
               "Disc Brake Kit": (40, 220), "Torque Converter Kit": (50, 300),
               "Spare Tire Mount": (30, 200), "Sun Top": (40, 260)})


def _cost(m, name):
    if name in m.rules:
        m.rules[name]["cost"] = list(PRICES[name])


def _swap(m, stock, up, color, **kw):
    if not stock or _has(m, up) or _needed_by_others(m, stock):
        return False
    ok = _swap_copy(m, stock, up, color, **kw)
    _cost(m, up)
    return ok


def _overlay(m, stock, up, color, pick=lambda p: True, scale=1.04, finish=None):
    """When other parts need the stock part fitted (so a swap would block them): a bolt-on shell over it instead."""
    import copy
    src = [p for p in m.pieces if part_of(p) == stock and pick(p)]
    if not src or _has(m, up):
        return False
    for p in src:
        q = copy.deepcopy(p)
        q.pop("node", None)
        q["name"] = f"{up} {p['name']}"
        q["part"] = up
        q["size"] = [round(v * scale, 2) for v in q["size"]]
        q["color"] = list(color)
        q["paint"] = False
        if finish is not None:
            q["finish"] = finish
        m.pieces.append(q)
    _rule(m, up, attach=[stock], remove_from=[stock])
    _cost(m, up)
    return True


# ---- bikes ---------------------------------------------------------------------------------------------------------

def led_headlight(m):
    hl = _stock(m, "Headlight")
    return _swap(m, hl, "LED Headlight", LAMP, finish=LIGHT) or bool(hl) and _overlay(
        m, hl, "LED Headlight", LAMP, pick=lambda p: p.get("finish") == LIGHT, scale=1.03, finish=LIGHT)


def braided_lines(m):
    mc, fb = _stock(m, "Master Cylinder"), _stock(m, "Front Brake")
    if not mc or not fb or _has(m, "Braided Brake Lines"):
        return False
    (alo, ahi), (blo, bhi) = _box(m, mc), _box(m, fb)
    a = [(alo[i] + ahi[i]) / 2 for i in range(3)]
    b = [(blo[i] + bhi[i]) / 2 for i in range(3)]
    z = max(abs(a[2]), abs(b[2]), 1.0) * (1 if (a[2] + b[2]) >= 0 else -1)
    a[2] = b[2] = z
    d = [b[i] - a[i] for i in range(3)]
    mid = [(a[i] + b[i]) / 2 for i in range(3)]
    _add(m, "Braided Brake Line", "Tube", mid, (max(abs(d[0]), 1), max(abs(d[1]), 1), 1), CHROME, "Braided Brake Lines", region=GEAR,
         path=[[-d[0] / 2, -d[1] / 2, 0], [d[0] * 0.1, d[1] * 0.1 + 2, 0], [d[0] / 2, d[1] / 2, 0]], thick=0.7, smooth=True)
    _rule(m, "Braided Brake Lines", attach=[fb], remove_from=[fb, mc])
    _cost(m, "Braided Brake Lines")
    return True


def sprocket_kit(m):
    sp = _stock(m, "Sprockets")
    return _swap(m, sp, "Sprocket Kit", GOLD) or bool(sp) and _overlay(m, sp, "Sprocket Kit", GOLD)


def bike(m):
    return [f.__name__ for f in (led_headlight, braided_lines, sprocket_kit) if f(m)]


# ---- quads and side-by-sides ---------------------------------------------------------------------------------------

WHEELS = ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel")


def beadlocks(m):
    wheels = [w for w in WHEELS if _stock(m, w)]
    if len(wheels) < 4 or _has(m, "Beadlock Rings"):
        return False
    for w in wheels:
        lo, hi = _box(m, w)
        cx, cy, cz = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
        out = hi[2] + 0.3 if cz >= 0 else lo[2] - 0.3
        d = (hi[1] - lo[1]) * 0.72
        _add(m, f"{w[:-6]} Beadlock Ring", "Round", (cx, cy, out), (d, 0.8, d), ANOD_RED, "Beadlock Rings", region=GEAR,
             rot=(90, 0, 0), smooth=True)
    _rule(m, "Beadlock Rings", attach=wheels, remove_from=wheels)
    _cost(m, "Beadlock Rings")
    return True


def clutch_kit(m):
    return _swap(m, _stock(m, "CVT Cover", "Clutch Cover"), "Clutch Kit", ANOD_RED)


def snorkel(m):
    ac, bars = _stock(m, "Air Cleaner"), _stock(m, "Handlebars", "Steering Wheel", "Roll Cage")
    if not ac or not bars or _has(m, "Snorkel"):
        return False
    lo, hi = _box(m, ac)
    top = _box(m, bars)[1][1] + 2
    h = max(top - hi[1], 6.0)
    x, z = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    _add(m, "Snorkel Tube", "Tube", (x, hi[1] + h / 2, z), (2.5, h, 2.5), BLACK, "Snorkel", region=ENGINE,
         path=[[0, -h / 2, 0], [0, h / 2, 0]], thick=1.4, smooth=True)
    _add(m, "Snorkel Cap", "Round", (x, hi[1] + h + 0.8, z), (3.6, 1.8, 3.6), BLACK, "Snorkel", region=ENGINE, smooth=True)
    _rule(m, "Snorkel", attach=[ac], remove_from=[ac])
    _cost(m, "Snorkel")
    return True


def atv(m):
    return [f.__name__ for f in (beadlocks, clutch_kit, snorkel) if f(m)]


# ---- karts and buggies ---------------------------------------------------------------------------------------------

def disc_brake(m):
    return _swap(m, _stock(m, "Rear Brakes"), "Disc Brake Kit", CHROME)


def torque_converter(m):
    if _stock(m, "Torque Converter"):
        return False
    return _swap(m, _stock(m, "Clutch"), "Torque Converter Kit", ALLOY)


def kart(m):
    return [f.__name__ for f in (disc_brake, torque_converter) if f(m)]


def spare_tire(m):
    hood = _stock(m, "Hood")
    tire = _stock(m, "Left Rear Tire", "Right Rear Tire")
    if not hood or not tire or _has(m, "Spare Tire Mount"):
        return False
    lo, hi = _box(m, hood)
    tlo, thi = _box(m, tire)
    d = min((thi[1] - tlo[1]) * 0.85, (hi[0] - lo[0]) * 0.9, (hi[2] - lo[2]) * 0.9)
    w = max((thi[2] - tlo[2]) * 0.8, 3.0)
    cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    _add(m, "Spare Tire", "Round", (cx, hi[1] + w / 2 + 0.6, cz), (d, w, d), TIRE, "Spare Tire Mount", region=GEAR, smooth=True)
    _add(m, "Spare Tire Hub", "Round", (cx, hi[1] + w + 0.7, cz), (d * 0.45, 0.8, d * 0.45), CHROME, "Spare Tire Mount", region=GEAR, smooth=True)
    _add(m, "Spare Tire Bracket", "Box", (cx, hi[1] + 0.3, cz), (d * 0.6, 0.6, 2), BLACK, "Spare Tire Mount", region=GEAR)
    _rule(m, "Spare Tire Mount", attach=[hood], remove_from=[hood])
    _cost(m, "Spare Tire Mount")
    return True


def sun_top(m):
    cage = "Full Roll Cage" if _has(m, "Full Roll Cage") else _stock(m, "Roll Cage")
    if not cage or _has(m, "Sun Top"):
        return False
    lo, hi = _box(m, cage)
    _add(m, "Sun Top Canvas", "Box", ((lo[0] + hi[0]) / 2, hi[1] + 0.5, (lo[2] + hi[2]) / 2),
         ((hi[0] - lo[0]) * 0.9, 0.8, (hi[2] - lo[2]) * 0.96), CANVAS, "Sun Top", edge=0.4)
    _rule(m, "Sun Top", attach=[cage], remove_from=[cage])
    _cost(m, "Sun Top")
    return True


def buggy(m):
    return [f.__name__ for f in (spare_tire, sun_top) if f(m)]


def apply(m, kind):
    """The extras for a vehicle of this kind ("bike", "atv", "kart", "car" for the buggies). Returns what it added."""
    return {"bike": bike, "atv": atv, "kart": kart, "car": buggy}.get(kind, lambda _m: [])(m)
