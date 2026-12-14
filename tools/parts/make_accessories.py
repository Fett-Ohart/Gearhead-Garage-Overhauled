"""Writes the class accessories of the official parts LIBRARY (data/parts/library/acc_<key>/, ids 1200-1299) and the
vehicle class table (data/parts/library/classes.json). See accessories.py for the parts, their classes and slots.

Usage: python3 -I tools/parts/make_accessories.py [data/parts/library] [--only key,key]
Then the asset build fits them to every shipped vehicle whose class they suit (gh_remodel accessories, after the
new cars, bikes and rigs are made). Prints each part's triangle count; fails if one passes MAX_TRIS."""
import json, os, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import accessories as acc          # noqa: E402
import acc_textures                # noqa: E402
import textures                    # noqa: E402
from kitlib import Kit             # noqa: E402

MAX_TRIS = 8000   # a pair of racing seats is the heaviest


def tex_files(tmp):
    t = acc_textures.all_textures(tmp)
    t['chrome'] = textures.chrome(tmp)
    t['headlight_lens'] = textures.headlight_lens(tmp)
    t['vinyl'] = textures.vinyl(tmp)
    return t


def write_part(lib, e, tex, tmp):
    pid = 'acc_' + e['key']
    d = os.path.join(lib, pid)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    k = Kit(e['name'], d)
    m = acc.Mats(k, tex)
    S = acc.REF[e['spot']]
    pieces, bolts = e['build'](m, S)
    node = ('^' if e['tab'] == 'running_gear' else '$') + pid
    k.mesh(node, pieces)
    tris = k.write()
    os.rename(os.path.join(d, 'parts.bin'), os.path.join(d, 'part.bin'))
    g = json.load(open(os.path.join(d, 'parts.gltf')))
    g['buffers'][0]['uri'] = 'part.bin'
    g['asset']['generator'] = 'tools/parts/make_accessories.py'
    json.dump(g, open(os.path.join(d, 'part.gltf'), 'w'), indent=0)
    os.remove(os.path.join(d, 'parts.gltf'))
    if os.path.exists(os.path.join(d, 'parts.json')): os.remove(os.path.join(d, 'parts.json'))
    for img in g.get('images', []):
        shutil.copy(os.path.join(tmp, img['uri']), os.path.join(d, img['uri']))
    info = {'format': 1, 'id': pid, 'name': e['name'], 'tab': e['tab'], 'price': [float(e['price'][0]), float(e['price'][1])],
            'aftermarket': True, 'fits': e['fits'], 'spot': e['spot'], 'size': [float(x) for x in S], 'scale': e['scale'],
            'mesh': node, 'id_hint': e['id'], 'universal': False, 'special': 0, 'from': 'tools/parts/make_accessories.py',
            'needs': e['needs'], 'off_first': [], 'swaps': e['swaps'], 'blocked_by': [], 'covers': e['covers'],
            'bolts': [[round(float(c), 3) for c in b] for b in bolts], 'classes': e['classes']}
    if e['slot']: info['slot'] = e['slot']
    if e['clashes']: info['clashes'] = e['clashes']
    if e['slot_with']: info['slot_with'] = e['slot_with']
    if e['conform']:
        info['conform'] = e['conform']
        info['conform_band'] = float(e['band'])
    json.dump(info, open(os.path.join(d, 'part.json'), 'w'), indent=1)
    return tris, info


def talk_classes():
    """folder -> (year, class) from data/talk/vehicles.txt (the customers' table: bikes, rigs and campers too)."""
    out = {}
    for line in open(os.path.join(HERE, '..', '..', 'data', 'talk', 'vehicles.txt'), encoding='utf-8'):
        f = [x.strip() for x in line.split('|')]
        if line.startswith(';') or len(f) < 3 or not f[1].isdigit(): continue
        out[f[0]] = (f[1], f[2])
    return out


def classes_table():
    vehicles = {}
    talk = talk_classes()
    table = {k: (y, c) for k, (y, c) in talk.items()}
    for k, (y, tags) in acc.V.items():
        c = talk.get(k, ('', ''))[1]
        table[k] = (y, ' '.join(dict.fromkeys(tags.split() + c.split())))
    for folder, (year, tags) in sorted(table.items()):
        e = {'year': int(year), 'classes': tags.split()}
        if folder in acc.NOT: e['not'] = ['*' if k == '*' else 'acc_' + k for k in acc.NOT[folder]]
        vehicles[folder] = e
    for folder in acc.NOT:
        if folder not in vehicles: vehicles[folder] = {'not': ['*' if k == '*' else 'acc_' + k for k in acc.NOT[folder]]}
    return {'format': 1, 'about': 'Classes of the shipped vehicles for the class accessories (tools/parts/accessories.py). '
                                  'A vehicle also has its car.json class and tags, its type and its era by year.',
            'kinds': acc.KINDS, 'vehicles': vehicles}


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    only = None
    if '--only' in sys.argv: only = set(sys.argv[sys.argv.index('--only') + 1].split(','))
    args = [a for a in args if not only or a not in only and ',' not in a]
    lib = os.path.abspath(args[0] if args else os.path.join(HERE, '..', '..', 'data', 'parts', 'library'))
    ids = [e['id'] for e in acc.CATALOG]
    assert len(ids) == len(set(ids)) and all(1200 <= i < 1300 for i in ids), 'class accessory ids: 1200-1299, unique'
    assert len({e['key'] for e in acc.CATALOG}) == len(acc.CATALOG)
    tmp = tempfile.mkdtemp(prefix='acc_tex_')
    try:
        tex = tex_files(tmp)
        worst, bad = 0, []
        for e in acc.CATALOG:
            if only and e['key'] not in only: continue
            t, info = write_part(lib, e, tex, tmp)
            worst = max(worst, t)
            if t > MAX_TRIS: bad.append(e['key'])
            print(f'{info["id"]:26s} {e["id"]} {e["name"]:26s} {info["price"][0]:5.0f}-{info["price"][1]:<5.0f} '
                  f'{len(info["bolts"]):2d} bolts {t:5d} tris  {" ".join(e["classes"])}')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    if not only:
        json.dump(classes_table(), open(os.path.join(lib, 'classes.json'), 'w'), indent=1)
    import library_bolt_pass
    library_bolt_pass.run(lib)   # bolt standard (data/parts/bolt_standard.json)
    print(f'{len(acc.CATALOG)} class accessories; heaviest {worst} triangles' + (f'; over {MAX_TRIS}: {bad}' if bad else ''))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
