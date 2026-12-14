"""53 ft semi trailers' catalog upgrades (2026-12-13, full parts rule; the semis thread builds the trailers in
rigs_trailers.py, rig_upgrades.apply() calls apply(u) for kind "semi_trailer"). The class accessories (chrome ICC
bumper, LED marker kit, side skirts, chrome mud flaps, tool box, spare tire carrier, flatbed tarps) are the cars
thread's library parts (ids 1275-1299), so they are not here.

Swaps (copies of the stock part, recolored): polished wheels and disc brakes at each wheel position, two-speed
landing gear, LED tail lights; by type: air ride conversion (the 1965 van's leaf springs), aluminum headboard
(flatbeds, step deck, car hauler), electric tarp (end dump, hopper), high-output reefer unit, polished tank (dry
bulk), stainless rear doors (vans), oak deck (lowboy), polished catwalk (fuel tanker), stainless load gate
(livestock)."""
import rig_upgrades as ru
from rig_upgrades import has_part, shiny

SILVER = (0.78, 0.80, 0.84)
LED_RED = (0.95, 0.10, 0.08)
WHEELS = [f"{s} {a} Wheels" for a in ("Front", "Rear") for s in ("Left", "Right")]
BRAKES = [f"{s} {a} Brakes" for a in ("Front", "Rear") for s in ("Left", "Right")]

ru.PRICES.update({"Two-Speed Landing Gear": (120, 700), "LED Tail Lights": (40, 260), "Air Ride Conversion": (600, 3200),
                  "Aluminum Headboard": (150, 900), "Electric Tarp": (400, 2200), "High-Output Reefer Unit": (1500, 7000),
                  "Polished Tank": (900, 4500), "Left Stainless Rear Door": (250, 1400),
                  "Right Stainless Rear Door": (250, 1400), "Oak Deck": (400, 2400), "Polished Catwalk": (150, 900),
                  "Stainless Load Gate": (200, 1200)})
ru.PERF.update({"Two-Speed Landing Gear": (0, 0, 1), "Air Ride Conversion": (0, 2, 1), "Aluminum Headboard": (0, 0, 2),
                "Electric Tarp": (0, 0, 1), "High-Output Reefer Unit": (0, 0, 1), "Polished Tank": (0, 0, 4),
                "Left Stainless Rear Door": (0, 0, 2), "Right Stainless Rear Door": (0, 0, 2), "Oak Deck": (0, 0, 3),
                "Polished Catwalk": (0, 0, 2), "Stainless Load Gate": (0, 0, 2)})
for _w in WHEELS:
    ru.PRICES[_w.replace(" Wheels", " Polished Wheels")] = (350, 1900)
    ru.PERF[_w.replace(" Wheels", " Polished Wheels")] = (0, 1, 2)
for _b in BRAKES:
    ru.PRICES[_b.replace(" Brakes", " Disc Brakes")] = (150, 900)
    ru.PERF[_b.replace(" Brakes", " Disc Brakes")] = (0, 1, 0)


def _silver(p):
    return list(SILVER) if max(p["color"]) >= 0.16 else None


def apply(u):
    m = u.m
    for stock in WHEELS:   # polished rims; the tires stay black (shiny skips dark pieces)
        if has_part(m, stock):
            up = stock.replace(" Wheels", " Polished Wheels")
            u.clone(stock, up, "Polished", recolor=shiny)
            u.swap(stock, up)
    for stock in BRAKES:
        if has_part(m, stock):
            up = stock.replace(" Brakes", " Disc Brakes")
            u.clone(stock, up, "Disc", recolor=_silver)
            u.swap(stock, up)
    for stock, up, pre, color in (("Landing Gear", "Two-Speed Landing Gear", "Two-Speed", _silver),
                                  ("Tail Lights", "LED Tail Lights", "LED", lambda p: list(LED_RED)),
                                  ("Leaf Springs", "Air Ride Conversion", "Air Ride", _silver),
                                  ("Headboard", "Aluminum Headboard", "Aluminum", _silver),
                                  ("Tarp", "Electric Tarp", "Electric", lambda p: [0.10, 0.22, 0.12]),
                                  ("Reefer Unit", "High-Output Reefer Unit", "High-Output", _silver),
                                  ("Left Rear Door", "Left Stainless Rear Door", "Stainless", _silver),
                                  ("Right Rear Door", "Right Stainless Rear Door", "Stainless", _silver),
                                  ("Catwalk", "Polished Catwalk", "Polished", shiny),
                                  ("Load Gate", "Stainless Load Gate", "Stainless", _silver)):
        if has_part(m, stock):
            u.clone(stock, up, pre, recolor=color)
            u.swap(stock, up)
    if has_part(m, "Gooseneck") and has_part(m, "Deck"):   # the lowboy: a hardwood deck
        u.clone("Deck", "Oak Deck", "Oak", recolor=lambda p: [0.55, 0.38, 0.20])
        u.swap("Deck", "Oak Deck")
    if has_part(m, "Tank") and has_part(m, "Hoppers"):   # the dry bulk tanker (the fuel tanker is polished already)
        u.clone("Tank", "Polished Tank", "Polished", recolor=shiny)
        u.swap("Tank", "Polished Tank")
