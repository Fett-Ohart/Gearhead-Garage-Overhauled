"""Cozy extras for Santa's Sleigh (full parts rule, holiday thread 2026-12-13): a plaid blanket draped over Santa's lap
and a red velvet cushion under him. Both carry "Seat" in their names, so interior.py's only_mark puts them on the
INTERIOR tab, and the comfort score counts them. Called last from spec_santa.build (ids after the naughty sets).
Car space (x front negative, y up, z sideways)."""
import numpy as np
import fitlib
from kitlib import sweep, rbox, tube

PRICES = {"Plaid Seat Blanket": (4.0, 30.0), "Velvet Seat Cushion": (5.0, 40.0)}


def _band(path, z0, z1, t0, t1):
    """A thin strip across the drape's path between z0 and z1, from t0 to t1 above it."""
    return sweep([(z0, t0), (z1, t0), (z1, t1), (z0, t1)], path, up=(0, 1, 0), smooth=True)


def build(k, c):
    cm = c.cm
    pit = cm.nodes['$pit'].reshape(-1, 3)
    santa = cm.nodes['$santa'].reshape(-1, 3)
    ftop = cm.nodes['$ftop'].reshape(-1, 3)
    red = k.material('Plaid Red', (0.62, 0.05, 0.07))
    green = k.material('Plaid Green', (0.05, 0.30, 0.12))
    cream = k.material('Plaid Cream', (0.92, 0.88, 0.74))
    velvet = k.material('Red Velvet', (0.55, 0.02, 0.06))
    gold = k.material('Gold', (0.86, 0.66, 0.16), env=True)
    made = []

    # ---- Plaid Seat Blanket: over the front panel's lip, down over Santa's knees (the drape runs along +x)
    lip_x, lip_y = float(ftop[:, 0].max()), float(ftop[:, 1].max())
    sx0 = float(santa[:, 0].min())
    knee_y = float(np.percentile(santa[np.abs(santa[:, 0] - (sx0 + 9)) < 2.0][:, 1], 92))
    hw = min(11.0, float(np.abs(santa[:, 2]).max()) + 0.6)
    path = [(lip_x - 3.0, lip_y - 2.0, 0), (lip_x - 1.0, lip_y + 0.6, 0), (lip_x + 2.0, lip_y + 0.9, 0),
            (sx0 + 6.0, knee_y + 0.9, 0), (sx0 + 13.0, knee_y + 0.4, 0), (sx0 + 17.0, knee_y - 1.6, 0)]
    P = [(_band(path, -hw, hw, 0.0, 0.5), red, None)]
    for zc in (-hw * 0.62, 0.0, hw * 0.62):   # the green bars of the plaid along the drape
        P.append((_band(path, zc - 1.4, zc + 1.4, 0.5, 0.62), green, None))
    for zc in (-hw * 0.31, hw * 0.31):        # thin cream lines between them
        P.append((_band(path, zc - 0.35, zc + 0.35, 0.5, 0.64), cream, None))
    for s in (-1, 1):                          # the fringed edges hang a little over each side
        P.append((_band(path, s * hw - 0.25 if s > 0 else -hw, hw if s > 0 else -hw + 0.25, -0.7, 0.5), cream, None))
    k.mesh('$cozy_blanket', P)
    c.mount('$cozy_blanket', '$ftop')
    pid = fitlib.alloc_kit_id(fitlib.car_parts(c, k), 2, False)
    if pid >= 0:
        k.part(pid, "Plaid Seat Blanket", 2, '$cozy_blanket', PRICES["Plaid Seat Blanket"], custom=True)
        made.append(pid)

    # ---- Velvet Seat Cushion: on the sled floor under Santa, gold piping round its top edge
    floor = float(pit[:, 1].min())
    x0, x1 = sx0 + 6.0, float(santa[:, 0].max()) - 1.0
    cz = hw + 0.4
    y0, y1 = floor + 0.4, floor + 4.0
    P = [(rbox((x0, y0, -cz), (x1, y1, cz), 1.6, steps=3), velvet, None)]
    edge = [(x0 + 0.8, y1 - 0.3, -cz + 0.8), (x1 - 0.8, y1 - 0.3, -cz + 0.8), (x1 - 0.8, y1 - 0.3, cz - 0.8),
            (x0 + 0.8, y1 - 0.3, cz - 0.8), (x0 + 0.8, y1 - 0.3, -cz + 0.8)]
    P.append((tube(edge, 0.35, segs=8, smooth=False), gold, None))
    for zc in (-cz * 0.5, cz * 0.5):           # two tufting buttons
        P.append((rbox(((x0 + x1) / 2 - 0.6, y1 - 0.2, zc - 0.6), ((x0 + x1) / 2 + 0.6, y1 + 0.3, zc + 0.6), 0.3), gold, None))
    k.mesh('$cozy_cushion', P)
    c.mount('$cozy_cushion', '$pit')
    pid = fitlib.alloc_kit_id(fitlib.car_parts(c, k), 2, False)
    if pid >= 0:
        k.part(pid, "Velvet Seat Cushion", 2, '$cozy_cushion', PRICES["Velvet Seat Cushion"], custom=True)
        made.append(pid)
    return made
