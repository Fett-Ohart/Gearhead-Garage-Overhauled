"""Model Creator starters for the new types: a stock machine of each, no upgrades, written as data/kinds/*.model.json
(the NEW list's "ATV: Quad", "ATV: Side-by-side", "Go-kart: Yard kart" and "Bike: Minibike" rows).
Run: python3 -I ship_offroad.py --starters <data/kinds dir>"""
import os

from offroad_types import atv, atv_rules, sxs, sxs_rules
from offroad_karts import kart, kart_rules
from offroad_minis import minibike, mini_rules
from offroadkit import SILVER


def starters():
    q = atv("Quad", "vtwin", dict(wb=80, R=19.5, engine="single4t", liquid=False, style="utility"))
    atv_rules(q, [])
    u = sxs("Side-by-side", "vtwin", dict(engine="vtwin", seats="bench"))
    sxs_rules(u, [])
    k = kart("Yard kart", "scooter", dict(style="yard"))
    kart_rules(k, [])
    b = minibike("Minibike", "scooter", dict(fork="tele", fenders="chrome", lights=True))
    mini_rules(b, [])
    return {"atv.model.json": q, "sxs.model.json": u, "kart.model.json": k, "minibike.model.json": b}


def write_all(out):
    os.makedirs(out, exist_ok=True)
    for f, m in starters().items():
        m.save(os.path.join(out, f))
        print(f, len(m.pieces), "pieces", m.kind)
