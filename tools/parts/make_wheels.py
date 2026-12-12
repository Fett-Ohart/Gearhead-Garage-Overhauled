"""Writes the tyre and rim parts of the official parts LIBRARY (data/parts/library/<id>/), 5 tyre types and 5 rim
styles for each wheel position of a car (40 parts). See wheels.py for the rules and the shapes.

Usage: python3 -I tools/parts/make_wheels.py <assets/out> [data/parts/library]
  <assets/out>: an asset pack with the official cars (the prices come from their aftermarket wheels).
Then make_kit.py fits them into the 5 kits (fitlib.py) and make_library.py leaves them alone.
Prints each part's triangle count; fails if a tyre + rim pair would pass MAX_TRIS."""
import json, os, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wheels                      # noqa: E402
from kitlib import Kit             # noqa: E402
from make_kit import official_parts   # noqa: E402

MAX_TRIS = 3000   # one tyre + one rim


def write_part(lib, part, base):
    d = os.path.join(lib, part['id'])
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    k = Kit(part['name'], d)
    wheels.build(part, k, d)
    tris = k.write()
    os.rename(os.path.join(d, 'parts.bin'), os.path.join(d, 'part.bin'))
    g = json.load(open(os.path.join(d, 'parts.gltf')))
    g['buffers'][0]['uri'] = 'part.bin'
    g['asset']['generator'] = 'tools/parts/make_wheels.py'
    json.dump(g, open(os.path.join(d, 'part.gltf'), 'w'), indent=0)
    os.remove(os.path.join(d, 'parts.gltf'))
    os.remove(os.path.join(d, 'parts.json'))
    info = {'format': 1, 'id': part['id'], 'name': part['name'], 'tab': 'running_gear', 'price': wheels.price_of(part, base),
            'aftermarket': True, 'fits': 'car', 'spot': part['spot'], 'size': list(wheels.REF), 'scale': 'fit',
            'mesh': part['mesh'], 'id_hint': part['id_hint'], 'universal': False, 'special': 0,
            'from': 'tools/parts/make_wheels.py', 'needs': part['needs'], 'off_first': part['off_first'],
            'swaps': part['swaps'], 'blocked_by': part['blocked_by'], 'covers': part['covers'],
            'bolts': wheels.lug_bolts(part['side'], part['key']) if part['kind'] == 'rim' else []}
    json.dump(info, open(os.path.join(d, 'part.json'), 'w'), indent=1)
    return tris, info


def main():
    assets = sys.argv[1]
    lib = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, '..', '..', 'data', 'parts', 'library'))
    base, n = wheels.prices(official_parts(assets))
    print(f'aftermarket wheel median {base[0]:.0f}-{base[1]:.0f} (of {n} official wheels)')
    tris = {}
    for part in wheels.all_parts():
        t, info = write_part(lib, part, base)
        tris[part['id']] = t
        print(f'{part["id"]:34s} {part["name"]:32s} {info["price"][0]:4d}-{info["price"][1]:<4d} {len(info["bolts"])} bolts {t:5d} tris')
    worst = max(tris[a] + tris[b] for a in tris if '_tyre_' in a for b in tris if '_rim_' in b)
    print(f'{len(tris)} parts; heaviest tyre + rim {worst} triangles')
    sys.exit(0 if worst <= MAX_TRIS else 1)


if __name__ == '__main__':
    main()
