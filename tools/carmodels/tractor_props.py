#!/usr/bin/env python3
"""Farm implement props (tractor thread, pick M4): a two-bottom plow, a rotary cutter and a box blade, as ready-made
Model Creator props. The Model Creator lists them as "Farm prop: <name>" under OPEN; saved, they stand on the lot,
the auction stage or in the workshop like any prop (B17).
usage: tractor_props.py <out dir (data/props)>"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tractorkit import TractorModel, G, CAST, BLACK, CHROME, RUBBER  # noqa: E402

RED = (0.70, 0.12, 0.08)
YEL = (0.92, 0.72, 0.10)
ORANGE = (0.90, 0.45, 0.10)
STEEL = (0.62, 0.63, 0.66)


def hitch_mast(m, x, color):
    """The three-point hitch: an A-frame mast and two lower pins."""
    m.tube("Mast Left", [(x, G + 14, 10), (x + 4, G + 44, 0)], 1.8, color)
    m.tube("Mast Right", [(x, G + 14, -10), (x + 4, G + 44, 0)], 1.8, color)
    m.rnd("Top Pin", (x + 4, G + 44, 0), 2.4, 6, CHROME, axis="z")
    for z in (14, -14):
        m.rnd(f"Lower Pin {'L' if z > 0 else 'R'}", (x, G + 14, z), 2.2, 5, CHROME, axis="z")


def plow():
    m = TractorModel("Two-Bottom Plow", "", "car")
    m.box("Beam", (0, G + 22, 0), (90, 6, 6), RED, rot=(0, 25, 0))
    for k, (x, z) in enumerate(((-18, 8), (18, -10))):
        m.tube(f"Shank {k + 1}", [(x, G + 22, z), (x - 6, G + 8, z)], 2.4, RED)
        m.add(f"Moldboard {k + 1}", "Wedge", (x - 10, G + 6, z - 4), (22, 12, 10), STEEL, rot=(0, 30, 0))
        m.box(f"Share {k + 1}", (x - 2, G + 1, z), (12, 2, 9), CHROME, rot=(0, 30, 0))
        m.add(f"Coulter {k + 1}", "Wheel", (x + 10, G + 9, z + 2), (16, 16, 1.6), STEEL, rot=(0, 0, 0))
    m.add("Gauge Wheel", "Wheel", (-30, G + 9, -18), (18, 18, 5), RUBBER)
    hitch_mast(m, 40, RED)
    return m


def rotary_cutter():
    m = TractorModel("Rotary Cutter", "", "car")
    m.add("Deck", "Spin", (0, G + 10, 0), (100, 12, 100), ORANGE, points=[[0, 6], [48, 6], [50, 2], [50, -6], [0, -6]], sides=32)
    m.box("Gearbox", (0, G + 22, 0), (14, 12, 14), BLACK)
    m.rnd("Input Shaft", (14, G + 24, 0), 2.2, 22, CHROME, axis="x")
    m.box("Shaft Guard", (22, G + 24, 0), (16, 5, 5), YEL)
    m.box("Skid Left", (0, G + 3, 46), (70, 6, 3), CAST)
    m.box("Skid Right", (0, G + 3, -46), (70, 6, 3), CAST)
    m.tube("Tail Arm", [(-46, G + 16, 0), (-64, G + 12, 0)], 2.4, ORANGE)
    m.add("Tail Wheel", "Wheel", (-64, G + 8, 0), (16, 16, 6), RUBBER)
    m.box("Chain Guard", (-49, G + 6, 0), (3, 8, 70), CAST)
    hitch_mast(m, 46, ORANGE)
    return m


def box_blade():
    m = TractorModel("Box Blade", "", "car")
    m.box("Rear Blade", (-12, G + 12, 0), (4, 20, 96), YEL)
    m.box("Front Blade", (12, G + 10, 0), (4, 16, 96), YEL)
    m.box("Left Side", (0, G + 12, 47), (28, 22, 3), YEL)
    m.box("Right Side", (0, G + 12, -47), (28, 22, 3), YEL)
    m.box("Cutting Edge", (-12, G + 1.5, 0), (5, 3, 96), STEEL)
    m.box("Ripper Bar", (0, G + 20, 0), (6, 4, 90), BLACK)
    for k in range(5):
        z = -36 + k * 18
        m.tube(f"Ripper Tooth {k + 1}", [(0, G + 20, z), (2, G + 2, z)], 1.6, STEEL)
    hitch_mast(m, 20, YEL)
    return m


PROPS = {"plow": plow, "rotary_cutter": rotary_cutter, "box_blade": box_blade}


if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for spot, (stem, fn) in enumerate(PROPS.items()):
        m = fn()
        path = os.path.join(out, stem + ".json")
        doc = m.save(path)
        doc.pop("kind", None)
        doc["prop"] = {"place": "lot", "spot": spot, "turn": 0}
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
            f.write("\n")
        print(stem, len(m.pieces), "pieces")
