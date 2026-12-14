"""Bolt standard (data/parts/bolt_standard.json) for an official car's Enhanced parts kit (data/parts/cars/<car>/):
kit parts with too few bolts get more on their own outward surface, too many are trimmed (same rules as
tools/remodel/bolt_pass.py for the car itself). Run by make_kit.py after it writes a kit; can be run on its own.
Usage: python3 -I tools/parts/kit_bolt_pass.py <assets/out> <car folder> [kit dir]"""
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'remodel'))
from carmesh import CarMesh  # noqa: E402
import bolt_pass             # noqa: E402


def run(assets, car, out):
    pj = os.path.join(out, 'parts.json')
    kit = json.load(open(pj))
    km = CarMesh(os.path.join(out, 'parts.gltf'))
    remodel = os.path.join(assets, 'remodel', 'cars', car, car + '.gltf')
    cm = CarMesh(remodel if os.path.exists(remodel) else os.path.join(assets, 'cars', car, car + '.gltf'))
    allp = np.concatenate([T.reshape(-1, 3) for T in cm.nodes.values()])
    mid = (allp.min(0) + allp.max(0)) / 2

    def tris(node):
        return km.nodes.get(node) if node in km.nodes else cm.nodes.get(node)
    added = 0
    for rec in kit['parts']:
        node = next((e['value'] for e in rec['record'] if e['tag'] == 304), None)
        if node:
            added += bolt_pass.fix(rec, lambda: tris(node), mid)
    if added:
        json.dump(kit, open(pj, 'w'), indent=1)
    print(f'{car} kit: {added:+d} bolts (bolt standard)')
    return added


if __name__ == '__main__':
    car = sys.argv[2]
    run(sys.argv[1], car, sys.argv[3] if len(sys.argv) > 3 else os.path.join(HERE, '..', '..', 'data', 'parts', 'cars', car))
