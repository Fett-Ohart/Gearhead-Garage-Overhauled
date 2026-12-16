"""Builds the official parts LIBRARY and the MOUNT SPOTS of every official car from the shipped parts kits.

Usage: python3 -I tools/parts/make_library.py <assets/out> [repo data/parts]
  <assets/out>: an asset pack with the official cars (and their remodels); the kits are read from data/parts/cars.

Writes
  data/parts/library/<id>/part.json + part.gltf + part.bin + its pictures: one library part per kit part type (the
      Radiator, Battery, Headers, Fuzzy Dice...), its mesh moved into the part's own space (origin = the middle of
      its mount spot), bolts likewise, rules by ROLE (part names) instead of a car's ids.
  data/parts/cars/<car>/mounts.json for all official cars: named spots (pos = middle, size = box, rot, mirror).
      Cars with a kit: each spot is the box of the kit part that sits there (exact); wheels, exhausts, hood, trunk
      and roof come from the car's own nodes. Other cars: a guess from the same spot on a kit car, carried over by
      an anchor (engine block, hood, trunk, roof, windows or the whole car) scaled to this car's anchor.
  data/parts/library/spots.json: the guesses' recipe (anchor + place inside it), so the game can guess spots for
      cars that have no mounts.json (the player's own).
The tire and rim parts in the same folder are made by make_wheels.py and left as they are.
Fitting a library part back onto the car it came from gives the kit part again (same mesh, bolts, rules)."""
import json, os, shutil, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from carmesh import CarMesh, _acc   # noqa: E402

KIT_CARS = ['Mustang', 'torino', 'tbird', 'cammod', 'f150']   # first one that has a part type is its source

# part type -> (library id, spot, scale, universal id or None)
TYPES = {
    'Radiator': ('radiator', 'radiator', 'fit', None),
    'Performance Radiator': ('performance_radiator', 'radiator', 'fit', None),
    'Battery': ('battery', 'battery', 'uniform', None),
    'Fuel Pump': ('fuel_pump', 'fuel_pump', 'uniform', None),
    'Water Pump': ('water_pump', 'water_pump', 'uniform', None),
    'Spark Plug Wires': ('spark_plug_wires', 'plug_wires', 'fit', None),
    '4-Barrel Carb': ('four_barrel_carb', 'carb', 'uniform', None),
    'Headers': ('headers', 'headers', 'fit', None),
    'Nitrous Bottle': ('nitrous_bottle', 'trunk_floor', 'uniform', None),
    'Nitrous Lines': ('nitrous_lines', 'nitrous_lines', 'fit', None),
    'Fuel Tank': ('fuel_tank', 'fuel_tank', 'fit', None),
    'Front Left Brake': ('front_left_brake', 'wheel_fl', 'uniform', None),
    'Front Right Brake': ('front_right_brake', 'wheel_fr', 'uniform', None),
    'Back Left Brake': ('back_left_brake', 'wheel_bl', 'uniform', None),
    'Back Right Brake': ('back_right_brake', 'wheel_br', 'uniform', None),
    'Front Left Disc Brake': ('front_left_disc_brake', 'wheel_fl', 'uniform', None),
    'Front Right Disc Brake': ('front_right_disc_brake', 'wheel_fr', 'uniform', None),
    'Back Left Disc Brake': ('back_left_disc_brake', 'wheel_bl', 'uniform', None),
    'Back Right Disc Brake': ('back_right_disc_brake', 'wheel_br', 'uniform', None),
    'Front Left Wheel Sport': ('front_left_wheel_sport', 'wheel_fl', 'fit', None),
    'Front Right Wheel Sport': ('front_right_wheel_sport', 'wheel_fr', 'fit', None),
    'Back Left Wheel Sport': ('back_left_wheel_sport', 'wheel_bl', 'fit', None),
    'Back Right Wheel Sport': ('back_right_wheel_sport', 'wheel_br', 'fit', None),
    'Lift Kit': ('lift_kit', 'suspension', 'fit', None),
    'Side Pipes': ('side_pipes', 'side_pipes', 'fit', None),
    'Headlights': ('headlights', 'headlights', 'fit', None),
    'Tail Lights': ('tail_lights', 'taillights', 'fit', None),
    'Front Bumper': ('front_bumper', 'bumper_f', 'fit', None),
    'Rear Bumper': ('rear_bumper', 'bumper_r', 'fit', None),
    'Chrome Front Bumper': ('chrome_front_bumper', 'bumper_f', 'fit', None),
    'Chrome Rear Bumper': ('chrome_rear_bumper', 'bumper_r', 'fit', None),
    'Front Seats': ('front_seats', 'seats_front', 'fit', None),
    'Front Seat': ('front_bench_seat', 'seats_front', 'fit', None),
    'Back Seat': ('back_seat', 'seats_back', 'fit', None),
    'Racing Seats': ('racing_seats', 'seats_front', 'fit', None),
    'Bucket Seats': ('bucket_seats', 'seats_front', 'fit', None),
    'Steering Wheel': ('steering_wheel', 'dash', 'uniform', None),
    'Hood Scoop': ('hood_scoop', 'hood_top', 'uniform', None),
    'Rear Spoiler': ('rear_spoiler', 'trunk_lid', 'fit', None),
    'Front Windshield Tinted': ('front_windshield_tinted', 'windshield_f', 'fit', None),
    'Back Windshield Tinted': ('back_windshield_tinted', 'windshield_r', 'fit', None),
    'Roll Bar': ('roll_bar', 'bed', 'fit', None),
    'Light Bar': ('light_bar', 'light_bar', 'fit', None),
    'Fuzzy Dice': ('fuzzy_dice', 'mirror', 'uniform', 180),
    'CB Antenna': ('cb_antenna', 'antenna', 'uniform', 181),
    'Roof Rack': ('roof_rack', 'roof', 'fit', 182),
    'Tow Hitch': ('tow_hitch', 'hitch', 'uniform', 1080),
    # cab trinkets (parts pick O6): every type with a cab takes them through the library (fits car = any 4-wheel kind)
    'Bobblehead': ('bobblehead', 'dash', 'uniform', None),
    'Hula Girl': ('hula_girl', 'dash', 'uniform', None),
    'Pine Tree Air Freshener': ('air_freshener', 'mirror', 'uniform', None),
    # holiday bolt-ons (holiday picks P1-P6, tools/parts/holiday_parts.py): for the player's own cars too
    'Reindeer Antlers': ('reindeer_antlers', 'roof', 'fit', None),
    'Roof String Lights': ('roof_string_lights', 'roof', 'fit', None),
    'Bunny Ears': ('bunny_ears', 'roof', 'uniform', None),
    'Reindeer Nose': ('reindeer_nose', 'radiator', 'uniform', None),
    'Grille Wreath': ('grille_wreath', 'radiator', 'uniform', None),
    'Pumpkin Hood Ornament': ('pumpkin_hood_ornament', 'hood_top', 'uniform', None),
    'Cupid Hood Ornament': ('cupid_hood_ornament', 'hood_top', 'uniform', None),
    'Cobweb': ('cobweb', 'windshield_r', 'fit', None),
    'Heart Lights': ('heart_lights', 'windshield_r', 'fit', None),
    'Parade Flags': ('parade_flags', 'bumper_f', 'fit', None),
    'Bunny Tail': ('bunny_tail', 'bumper_r', 'uniform', None),
}
# Spots made from a kit part's box: the part type that marks it (first found on the car) and the anchor used to
# carry it over to cars without that kit part.
KIT_SPOTS = {
    'radiator': (['Radiator', 'Performance Radiator'], 'block'),
    'battery': (['Battery'], 'block'),
    'fuel_pump': (['Fuel Pump'], 'block'),
    'water_pump': (['Water Pump'], 'block'),
    'plug_wires': (['Spark Plug Wires'], 'block'),
    'carb': (['4-Barrel Carb'], 'carb'),
    'headers': (['Headers'], 'block'),
    'trunk_floor': (['Nitrous Bottle'], 'car'),
    'nitrous_lines': (['Nitrous Lines'], 'car'),
    'fuel_tank': (['Fuel Tank'], 'car'),
    'suspension': (['Lift Kit'], 'car'),
    'side_pipes': (['Side Pipes'], 'car'),
    'headlights': (['Headlights'], 'car'),
    'taillights': (['Tail Lights'], 'car'),
    'bumper_f': (['Front Bumper', 'Chrome Front Bumper'], 'car'),
    'bumper_r': (['Rear Bumper', 'Chrome Rear Bumper'], 'car'),
    'seats_front': (['Front Seats', 'Front Seat', 'Racing Seats'], 'car'),
    'seats_back': (['Back Seat'], 'car'),
    'dash': (['Steering Wheel'], 'car'),
    'hood_top': (['Hood Scoop'], 'hood'),
    'trunk_lid': (['Rear Spoiler'], 'trunk'),
    'antenna': (['CB Antenna'], 'trunk'),
    'windshield_f': (['Front Windshield Tinted'], 'fwindow'),
    'windshield_r': (['Back Windshield Tinted'], 'bwindow'),
    'bed': (['Roll Bar'], 'trunk'),
    'light_bar': (['Light Bar'], 'trunk'),
    'mirror': (['Fuzzy Dice'], 'roof'),
    'roof': (['Roof Rack'], 'roof'),
    'hitch': (['Tow Hitch'], 'car'),
}
# Spots that are a node of the car itself (every car that has the node).
NODE_SPOTS = {'wheel_fl': 'wheel_fl', 'wheel_fr': 'wheel_fr', 'wheel_bl': 'wheel_bl', 'wheel_br': 'wheel_br',
              'exhaust_l': 'exhaust_l', 'exhaust_r': 'exhaust_r', 'hood': 'hood', 'trunk': 'trunk', 'engine': 'block',
              'cab_roof': 'roof'}
# Role names: car-specific names -> the general role
ROLE = {'v8 block': 'Engine Block', '351 v8 block': 'Engine Block', '302 v8 block': 'Engine Block', 'block': 'Engine Block',
        'left muffler': 'Left Exhaust', 'right muffler': 'Right Exhaust', 'rear windshield': 'Back Windshield',
        'front seat': 'Front Seats', 'flatbed': 'Trunk'}


def role(name):
    n = ' '.join(name.lower().split())
    return ROLE.get(n, name.strip())


def recs(parts):
    out = []
    for p in parts:
        r = {}
        for e in p['record']: r.setdefault(e['tag'], []).append(e['value'])
        ids = lambda t: (r[t][0].get('ints', []) if isinstance(r.get(t, [{}])[0], dict) else [])
        out.append({'id': r[300][0], 'name': r[301][0].strip(), 'custom': bool(r[302][0]), 'region': r[303][0],
                    'mesh': r.get(304, [''])[0], 'cost': (r[305][0], r[306][0]), 'attach': ids(307), 'remove': ids(308),
                    'mutex': r.get(309, [0])[0] or 0, 'special': r.get(312, [0])[0] or 0,
                    'bolts': [b['floats'] for b in r.get(313, [])], 'stands_for': p.get('stands_for', [])})
    return out


def car_gltf(assets, car):
    remodel = os.path.join(assets, 'remodel', 'cars', car, car + '.gltf')
    return remodel if os.path.exists(remodel) else os.path.join(assets, 'cars', car, car + '.gltf')


class Car:
    def __init__(self, assets, kits, car):
        self.car = car
        self.cm = CarMesh(car_gltf(assets, car))
        self.official = recs(json.load(open(os.path.join(assets, 'cars', car, 'car.json')))['parts'])
        kdir = os.path.join(kits, car)
        self.kit = None
        if os.path.exists(os.path.join(kdir, 'parts.json')):
            self.kitdoc = json.load(open(os.path.join(kdir, 'parts.json')))
            self.kit = recs(self.kitdoc['parts'])
            self.km = CarMesh(os.path.join(kdir, 'parts.gltf'))
            self.kdir = kdir
        self.names = {p['id']: p['name'] for p in self.official + (self.kit or [])}

    def node_box(self, node):
        for cm in ([self.km] if self.kit else []) + [self.cm]:
            if node in cm.nodes and len(cm.nodes[node]):
                P = cm.nodes[node].reshape(-1, 3)
                return P.min(0), P.max(0)
        return None

    def part_mesh(self, *names):
        """Mesh of the first official part with one of these names (lower case, exact)."""
        for n in names:
            for p in self.official:
                if p['name'].lower() == n and p['mesh'] and not p['custom']: return p['mesh']
        return None

    def anchor(self, a):
        if a == 'car':
            T = [self.cm.nodes[n].reshape(-1, 3) for n in self.cm.nodes if n not in ('model', 'Ground') and len(self.cm.nodes[n])]
            P = np.concatenate(T)
            return P.min(0), P.max(0)
        mesh = None
        if a == 'block':
            for p in self.official:
                if p['region'] == 1 and 'block' in p['name'].lower() and p['mesh']: mesh = p['mesh']; break
        elif a == 'carb': mesh = self.part_mesh('carb')
        elif a == 'hood': mesh = self.part_mesh('hood')
        elif a == 'trunk': mesh = self.part_mesh('trunk', 'flatbed', 'bed', 'hatchback')
        elif a == 'roof': mesh = self.part_mesh('cab roof', 'roof')
        elif a == 'fwindow': mesh = self.part_mesh('front windshield')
        elif a == 'bwindow': mesh = self.part_mesh('back windshield', 'rear windshield')
        elif a.startswith('wheel_'):
            side = {'fl': 'front left', 'fr': 'front right', 'bl': 'back left', 'br': 'back right'}[a[6:]]
            mesh = self.part_mesh(side + ' wheel', side + ' wheels', side + ' tire')
            if not mesh and '^' + a[6:] + 'wheel' in self.cm.nodes: mesh = '^' + a[6:] + 'wheel'
        elif a.startswith('exhaust_'):
            s = 'left' if a.endswith('l') else 'right'
            mesh = self.part_mesh(s + ' exhaust', s + ' muffler')
            if not mesh:
                for n in ('^' + s[0] + 'muffler', '^' + s[0] + 'exhaust'):
                    if n in self.cm.nodes: mesh = n; break
        if a == 'carb' and not mesh: return self.anchor('block')
        return self.node_box(mesh) if mesh else None

    def kit_part(self, name):
        for p in self.kit or []:
            if p['name'] == name: return p
        return None


def spot_entry(name, lo, hi, src):
    c = (lo + hi) / 2
    return {'name': name, 'pos': [round(float(v), 3) for v in c], 'rot': [0, 0, 0],
            'size': [round(max(float(v), 0.5), 3) for v in hi - lo], 'mirror': False, 'from': src}


def kit_spots(car):
    """The spots of a kit car that its kit parts mark (exact boxes)."""
    out = {}
    for spot, (types, _) in KIT_SPOTS.items():
        for t in types:
            p = car.kit_part(t)
            if p is None: continue
            b = car.node_box(p['mesh'])
            if b is not None: out[spot] = spot_entry(spot, b[0], b[1], 'kit ' + t); break
    return out


def node_spots(car):
    out = {}
    for spot, a in NODE_SPOTS.items():
        b = car.anchor(a)
        if b is not None: out[spot] = spot_entry(spot, b[0], b[1], 'node')
    return out


def recipe(cars):
    """For each kit spot: its place inside its anchor on the first kit car that has both (the guess recipe)."""
    out = {}
    for spot, (_, anchor) in KIT_SPOTS.items():
        for car in cars:
            s = car.spots.get(spot)
            a = car.anchor(anchor)
            if s is None or a is None or not s['from'].startswith('kit'): continue
            lo, hi = a; size = np.maximum(hi - lo, 1e-3)
            out[spot] = {'anchor': anchor, 'from': car.car,
                         'rel_pos': [round(float(v), 4) for v in (np.array(s['pos']) - lo) / size],
                         'rel_size': [round(float(v), 4) for v in np.array(s['size']) / size]}
            break
    return out


def guess(car, rec):
    out = {}
    for spot, r in rec.items():
        a = car.anchor(r['anchor'])
        if a is None: continue
        lo, hi = a; size = hi - lo
        pos = lo + np.array(r['rel_pos']) * size; sz = np.array(r['rel_size']) * size
        out[spot] = spot_entry(spot, pos - sz / 2, pos + sz / 2, 'guess from ' + r['from'] + ' by ' + r['anchor'])
    return out

# ------------------------------------------------------------------ library parts


def write_part(out_dir, info, car, p, spot):
    """The kit part's node moved into spot space, written as part.gltf + part.bin with its pictures."""
    os.makedirs(out_dir, exist_ok=True)
    g = car.km.g
    buf = open(os.path.join(car.kdir, g['buffers'][0]['uri']), 'rb').read()
    node = next(n for n in g['nodes'] if n.get('name') == p['mesh'] and 'mesh' in n)
    c = np.array(spot['pos'])
    out = {'asset': {'version': '2.0', 'generator': 'tools/parts/make_library.py'}, 'scene': 0,
           'scenes': [{'name': info['name'], 'nodes': [0]}], 'nodes': [], 'meshes': [], 'accessors': [], 'bufferViews': [],
           'materials': [], 'textures': [], 'images': [], 'buffers': []}
    data = bytearray(); mat_map = {}; tex_map = {}

    def view(arr, comps):
        arr = np.asarray(arr, '<f4').reshape(-1, comps)
        while len(data) % 4: data.append(0)
        off = len(data); data.extend(arr.tobytes())
        out['bufferViews'].append({'buffer': 0, 'byteOffset': off, 'byteLength': arr.nbytes, 'target': 34962})
        a = {'bufferView': len(out['bufferViews']) - 1, 'componentType': 5126, 'count': len(arr), 'type': {2: 'VEC2', 3: 'VEC3'}[comps]}
        if comps == 3: a['min'] = arr.min(0).tolist(); a['max'] = arr.max(0).tolist()
        out['accessors'].append(a)
        return len(out['accessors']) - 1

    prims = []
    for pr in g['meshes'][node['mesh']]['primitives']:
        P = _acc(g, buf, pr['attributes']['POSITION']).astype(float) - c
        N = _acc(g, buf, pr['attributes']['NORMAL']).astype(float)
        U = _acc(g, buf, pr['attributes']['TEXCOORD_0']).astype(float)
        mi = pr.get('material', -1)
        if mi not in mat_map and mi >= 0:
            m = json.loads(json.dumps(g['materials'][mi]))
            t = m.get('pbrMetallicRoughness', {}).get('baseColorTexture')
            if t is not None:
                img = g['images'][g['textures'][t['index']]['source']]['uri']
                if img not in tex_map:
                    shutil.copy(os.path.join(car.kdir, img), os.path.join(out_dir, img))
                    out['images'].append({'uri': img}); out['textures'].append({'source': len(out['images']) - 1})
                    tex_map[img] = len(out['textures']) - 1
                t['index'] = tex_map[img]
            out['materials'].append(m); mat_map[mi] = len(out['materials']) - 1
        prim = {'attributes': {'POSITION': view(P, 3), 'NORMAL': view(N, 3), 'TEXCOORD_0': view(U, 2)}}
        if mi >= 0: prim['material'] = mat_map[mi]
        prims.append(prim)
    out['meshes'].append({'name': p['mesh'], 'primitives': prims})
    out['nodes'].append({'name': p['mesh'], 'mesh': 0})
    out['buffers'].append({'uri': 'part.bin', 'byteLength': len(data)})
    for k in ('textures', 'images'):
        if not out[k]: del out[k]
    open(os.path.join(out_dir, 'part.bin'), 'wb').write(bytes(data))
    json.dump(out, open(os.path.join(out_dir, 'part.gltf'), 'w'), indent=0)
    info['bolts'] = [[round(float(v), 4) for v in np.array(b) - c] for b in p['bolts']]
    json.dump(info, open(os.path.join(out_dir, 'part.json'), 'w'), indent=1)


def rules(cars, name):
    """Rules by role, from every kit car with this part type: needs / off_first / covers / swaps / blocked_by.
    Where the cars name a rule's part differently, the roles are joined with | (first one found on a car wins)."""
    per = []
    for car in cars:
        p = car.kit_part(name)
        if p is None: continue
        allp = car.official + car.kit
        nm = lambda ids: sorted({role(car.names[i]) for i in ids if i in car.names})
        sf = set(p['stands_for'])
        kit_ids = {q['id'] for q in car.kit}
        blocked = [q['id'] for q in allp if q['id'] != p['id'] and q['mutex'] & p['mutex'] and q['id'] not in sf and
                   q['id'] not in kit_ids]
        # patches: an official part whose remove list gets this kit part; kit parts naming it in their remove list
        covers = [pt['id'] for pt in car.kitdoc.get('patch', []) if p['id'] in pt.get('remove_dep', [])]
        per.append({'needs': nm(p['attach']), 'off_first': nm(p['remove']), 'swaps': nm(sf), 'blocked_by': nm(blocked),
                    'covers': nm(covers)})
    out = {}
    for k in per[0]:
        lists = [r[k] for r in per]
        if all(l == lists[0] for l in lists) or any(len(l) != len(lists[0]) for l in lists):
            out[k] = lists[0]
            continue
        joined = []
        for i in range(len(lists[0])):
            alts = []
            for l in lists:
                if l[i] not in alts: alts.append(l[i])
            joined.append('|'.join(alts))
        out[k] = joined
    return out


def main():
    assets = sys.argv[1]
    data = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, '..', '..', 'data', 'parts'))
    kits = os.path.join(data, 'cars')
    index = json.load(open(os.path.join(assets, 'cars', 'index.json')))
    cars = {c['folder']: Car(assets, kits, c['folder']) for c in index}
    kit_cars = [cars[c] for c in KIT_CARS if c in cars and cars[c].kit]
    for car in cars.values():
        car.spots = node_spots(car)
        if car.kit: car.spots.update(kit_spots(car))
    rec = recipe(kit_cars)
    for car in cars.values():
        if not car.kit:
            for k, v in guess(car, rec).items(): car.spots.setdefault(k, v)
        else:
            for k, v in guess(car, rec).items(): car.spots.setdefault(k, v)   # spots its own kit doesn't mark
    # mounts.json per car
    for name, car in cars.items():
        d = os.path.join(kits, name)
        os.makedirs(d, exist_ok=True)
        doc = {'car': name, 'kind': 'car',
               'about': 'Mount spots (tools/parts/make_library.py): pos = middle, size = box, rot = degrees about x, y, z; '
                        'kit = the box of the kit part there, node = a node of the car, guess = carried over from a kit car',
               'spots': [car.spots[k] for k in sorted(car.spots)]}
        json.dump(doc, open(os.path.join(d, 'mounts.json'), 'w'), indent=1)
    # library
    lib = os.path.join(data, 'library')
    os.makedirs(lib, exist_ok=True)
    for lid, *_ in TYPES.values():   # only its own parts: the tires and rims are make_wheels.py's
        shutil.rmtree(os.path.join(lib, lid), ignore_errors=True)
    json.dump({'about': 'How make_library.py guesses a spot on a car without a kit: the box of the anchor (engine block, '
                        'carb, hood, trunk, roof, fwindow, bwindow or the whole car), rel_pos / rel_size inside it',
               'spots': rec}, open(os.path.join(lib, 'spots.json'), 'w'), indent=1)
    made = []
    for tname, (lid, spot, scale, uni) in TYPES.items():
        src = None
        for car in kit_cars:
            p = car.kit_part(tname)
            if p and p['mesh'] in car.km.nodes and spot in car.spots: src = (car, p); break
        if src is None:
            print('  no source for', tname); continue
        car, p = src
        sp = car.spots[spot]
        info = {'format': 1, 'id': lid, 'name': tname, 'tab': {1: 'engine', 2: 'body', 3: 'running_gear'}[p['region']],
                'price': [p['cost'][0], p['cost'][1]], 'aftermarket': p['custom'], 'fits': 'car', 'spot': spot,
                'size': sp['size'], 'scale': scale, 'mesh': p['mesh'], 'id_hint': uni if uni else p['id'],
                'universal': uni is not None, 'special': p['special'], 'from': car.car + ' kit'}
        info.update(rules(kit_cars, tname))
        write_part(os.path.join(lib, lid), info, car, p, sp)
        made.append(f'{lid} ({car.car})')
    print(f'library: {len(made)} parts: ' + ', '.join(made))
    import library_bolt_pass
    library_bolt_pass.run(lib)   # bolt standard (data/parts/bolt_standard.json)
    print('mounts: ' + ', '.join(f'{n} {len(c.spots)}' for n, c in cars.items()))


if __name__ == '__main__':
    main()
