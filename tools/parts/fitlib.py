"""The library fitting (src/partlib.cpp fit_part) for the kit pipeline: fits official library parts
(data/parts/library/<id>/) into a car's shipped kit while make_kit.py builds it, the same way the game fits them into
a player's overlay: kind check, the mount spot, mesh and bolts moved by the spot (scaled to its size), roles -> the
car's ids, an id from the kit ranges (id_hint first), swaps / blocked_by -> shared mutex bits (a new bit patched onto
a part that has none), covers -> the covered parts wait for this one, needs -> attach deps (missing = not fitted).

Keep in step with partlib.cpp (role_words, find_role, alloc_kit_id, free_mutex_bit, fit_scale, fit_point, fit_part);
the C++ unit test partlib_wheels_fit_like_the_kit fits the same parts in the game and compares."""
import json, math, os

import numpy as np

from carmesh import _acc

FILLER = {'the', 'a', 'of', 'stock', 'v8', 'v6', 'v12', 'cyl', 'inline'}
SAME = {'rear': 'back', 'muffler': 'exhaust', 'mufflers': 'exhaust', 'exhausts': 'exhaust', 'bonnet': 'hood', 'silencer': 'exhaust', 'silencers': 'exhaust',
        'windscreen': 'windshield', 'flatbed': 'trunk', 'boot': 'trunk', 'tyre': 'tire', 'tyres': 'tire', 'tires': 'tire'}
KIT_RANGES = {1: (60, 100), 2: (160, 200), 3: (1060, 1100)}
WHEEL_RANGE = (1100, 1140)   # running gear: tires and rims


def role_words(name):
    words, cur = [], ''
    def flush(x):
        if not x or x.isdigit() or x in FILLER: return
        if x in SAME: x = SAME[x]
        elif len(x) > 3 and x[-1] == 's' and x[-2] != 's': x = x[:-1]
        if x not in words: words.append(x)
    for c in name.lower():
        if c.isascii() and c.isalnum(): cur += c
        else: flush(cur); cur = ''
    flush(cur)
    if 'block' in words: return ['block']
    return sorted(words)


def find_role(parts, role, skip_id=-1):
    for alt in role.split('|'):
        want = role_words(alt)
        best, best_extra, best_custom = -1, 1 << 20, True
        if want:
            for p in parts:
                if p['id'] == skip_id: continue
                have = role_words(p['name'])
                if not set(want) <= set(have): continue
                extra = len(have) - len(want)
                if best < 0 or extra < best_extra or (extra == best_extra and best_custom and not p['custom']):
                    best, best_extra, best_custom = p['id'], extra, p['custom']
        if best >= 0: return best
    return -1


def in_universal(i):
    return 180 <= i < 190 or 1080 <= i < 1090


def alloc_kit_id(parts, region, universal, hint=-1):
    used = {p['id'] for p in parts}
    lo, hi = KIT_RANGES[region]
    def ok(i):
        inr = lo <= i < hi or (region == 3 and WHEEL_RANGE[0] <= i < WHEEL_RANGE[1])
        return inr and i not in used and (universal or not in_universal(i))
    if hint >= 0 and ok(hint): return hint
    if universal and region != 1:
        for i in range(lo + 20, lo + 30):
            if ok(i): return i
    for i in range(lo, hi):
        if ok(i) and not in_universal(i): return i
    if region == 3:
        for i in range(*WHEEL_RANGE):
            if ok(i): return i
    if universal:
        for i in range(lo, hi):
            if ok(i): return i
    return -1


def free_mutex_bit(parts):
    used = 0
    for p in parts: used |= p['mutex']
    for b in range(32):
        if not used & (1 << b): return 1 << b
    return 0


def rotate_deg(v, deg):
    k = math.pi / 180
    x, y, z = v
    c, s = math.cos(deg[0] * k), math.sin(deg[0] * k); y, z = c * y - s * z, s * y + c * z
    c, s = math.cos(deg[1] * k), math.sin(deg[1] * k); x, z = c * x + s * z, -s * x + c * z
    c, s = math.cos(deg[2] * k), math.sin(deg[2] * k); x, y = c * x - s * y, s * x + c * y
    return np.array([x, y, z])


def fit_scale(lp, spot):
    r = lambda a, b: min(max(a / max(b, 0.1), 0.2), 5.0)
    k = np.array([r(spot['size'][i], lp['size'][i]) for i in range(3)])
    if lp.get('scale', 'uniform') != 'fit':
        g = float(np.cbrt(k.prod())); k = np.array([g, g, g])
    return k


def fit_points(spot, k, P):
    P = np.asarray(P, float).reshape(-1, 3).copy()
    if spot.get('mirror'): P[:, 2] = -P[:, 2]
    P = P * k
    rot = spot.get('rot', [0, 0, 0])
    if any(rot): P = np.array([rotate_deg(p, rot) for p in P])
    return P + np.asarray(spot['pos'], float)


def load_library_part(lib, lid):
    d = os.path.join(lib, lid)
    lp = json.load(open(os.path.join(d, 'part.json')))
    lp['dir'] = d
    return lp


def library_pieces(lp):
    """The part's mesh: [(tris (n,3,3) part space, material dict, uv (n*3,2))] per primitive."""
    g = json.load(open(os.path.join(lp['dir'], 'part.gltf')))
    buf = open(os.path.join(lp['dir'], g['buffers'][0]['uri']), 'rb').read()
    out = []
    for node in g['nodes']:
        if 'mesh' not in node: continue
        for pr in g['meshes'][node['mesh']]['primitives']:
            P = _acc(g, buf, pr['attributes']['POSITION']).astype(float)
            U = _acc(g, buf, pr['attributes']['TEXCOORD_0']).astype(float)
            m = g['materials'][pr['material']] if 'material' in pr else {'name': 'Plain'}
            pbr = m.get('pbrMetallicRoughness', {})
            tex = None
            if 'baseColorTexture' in pbr:
                tex = g['images'][g['textures'][pbr['baseColorTexture']['index']]['source']]['uri']
            out.append((P.reshape(-1, 3, 3), {'name': m.get('name', 'Plain'), 'rgb': pbr.get('baseColorFactor', [0.7] * 3)[:3], 'tex': tex}, U))
    return out


def fit_part(lp, parts, mounts):
    """Fits library part lp (part.json dict) to a car whose parts so far are `parts` (dicts: id, name, custom,
    mutex, mesh, kit). Returns (part dict for Kit.part, patches [{id, mutex, remove_dep}], spot, scale) or raises."""
    kind = mounts.get('kind', 'car') or 'car'
    fits = lp.get('fits', 'car')
    if fits != 'both' and (fits == 'bike') != (kind == 'bike'):
        raise ValueError('a bike part, this is a car' if fits == 'bike' else 'a car part, this is a bike')
    spot = next((s for s in mounts['spots'] if s['name'] == lp['spot']), None)
    if spot is None: raise ValueError('no ' + lp['spot'] + ' spot')
    me = role_words(lp['name'])
    same = next((p for p in parts if role_words(p['name']) == me), None)
    if same and not same.get('kit'): raise ValueError('already has ' + same['name'])
    region = {'engine': 1, 'body': 2, 'running_gear': 3}[lp.get('tab', 'body')]
    defs = [dict(p) for p in parts]
    p = {'name': lp['name'], 'custom': lp.get('aftermarket', True), 'region': region, 'cost': lp['price'],
         'special': lp.get('special', 0), 'mutex': 0, 'attach': [], 'remove': [], 'stands_for': [], 'kit': True}
    if same:
        p['id'], p['mesh'], p['mutex'] = same['id'], same['mesh'], same['mutex']
    else:
        p['id'] = alloc_kit_id(defs, region, lp.get('universal', False), lp.get('id_hint', -1))
        if p['id'] < 0: raise ValueError('no free part number')
        base = lp.get('mesh') or ({1: '#', 2: '$', 3: '^'}[region] + lp['id'])
        nodes = {q['mesh'] for q in defs}
        p['mesh'], n = base, 2
        while p['mesh'] in nodes: p['mesh'] = base + str(n); n += 1
    for role in lp.get('needs', []):
        i = find_role(defs, role, p['id'])
        if i < 0: raise ValueError('needs ' + role.split('|')[0])
        if i not in p['attach']: p['attach'].append(i)
    for role in lp.get('off_first', []):
        i = find_role(defs, role, p['id'])
        if i >= 0 and i not in p['remove']: p['remove'].append(i)
    patches = {}
    def patch(i):
        return patches.setdefault(i, {'id': i, 'mutex': 0, 'remove_dep': []})
    def share_bit(i, stands):
        t = next((q for q in defs if q['id'] == i), None)
        if t is None: return
        if stands and i not in p['stands_for']: p['stands_for'].append(i)
        if t['mutex'] & p['mutex']: return
        if t['mutex']:
            bit = t['mutex'] & -t['mutex']
        else:
            bit = free_mutex_bit(defs + [p])
            if not bit: raise ValueError('no free swap group')
            t['mutex'] |= bit
            patch(i)['mutex'] |= bit
        p['mutex'] |= bit
    for role in lp.get('swaps', []):
        i = find_role(defs, role, p['id'])
        if i >= 0: share_bit(i, True)
    for role in lp.get('blocked_by', []):
        i = find_role(defs, role, p['id'])
        if i >= 0: share_bit(i, False)
    for role in lp.get('covers', []):
        i = find_role(defs, role, p['id'])
        if i >= 0: patch(i)['remove_dep'].append(p['id'])
    k = fit_scale(lp, spot)
    p['bolts'] = [list(map(float, b)) for b in fit_points(spot, k, lp.get('bolts', []))] if lp.get('bolts') else []
    return p, list(patches.values()), spot, k


def add_to_kit(kit, ctx, lp, parts, mounts, mount_on=()):
    """Fits lp and puts it in the kit being built: part record, mesh (with its pictures copied into the kit folder),
    patches (onto kit parts directly, onto official parts as kit patches). parts grows. Returns the part dict."""
    import shutil
    p, patches, spot, k = fit_part(lp, parts, mounts)
    pieces = []
    for T, mat, U in library_pieces(lp):
        P = fit_points(spot, k, T.reshape(-1, 3)).reshape(-1, 3, 3)
        if spot.get('mirror'): P = P[:, ::-1]; U = U.reshape(-1, 3, 2)[:, ::-1].reshape(-1, 2)
        tex = mat['tex']
        if tex and not os.path.exists(os.path.join(kit.dir, tex)):
            shutil.copy(os.path.join(lp['dir'], tex), os.path.join(kit.dir, tex))
        name = mat['name']
        m = kit.material(name, mat['rgb'], tex=tex, rubber=name == 'Rubber', paint=name == 'MultiMatPaint',
                         env=name == 'Chrome')
        area = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
        keep = area > 1e-9   # Kit.write drops these too: keep the uv list in step
        Uk = U.reshape(-1, 3, 2)[keep].reshape(-1, 2)
        pieces.append((P[keep], m, (lambda Pp, Nn, Uk=Uk: Uk)))
    kit.mesh(p['mesh'], pieces)
    kit.part(p['id'], p['name'], p['region'], p['mesh'], p['cost'], custom=p['custom'], mutex=p['mutex'],
             attach=p['attach'], remove=p['remove'], bolts=p['bolts'], stands_for=p['stands_for'], special=p['special'])
    kit_ids = {q['id']: q for q in kit.parts}
    for pt in patches:
        tgt = next(q for q in parts if q['id'] == pt['id'])
        tgt['mutex'] |= pt['mutex']
        if pt['id'] in kit_ids:   # a kit part: change its record
            q = kit_ids[pt['id']]
            q['mutex'] |= pt['mutex']
            q['remove'] += [i for i in pt['remove_dep'] if i not in q['remove']]
        else:
            kit.patch(pt['id'], mutex=pt['mutex'], remove_dep=pt['remove_dep'])
    parts.append({'id': p['id'], 'name': p['name'], 'custom': p['custom'], 'mutex': p['mutex'], 'mesh': p['mesh'], 'kit': True})
    if ctx is not None: ctx.mount(p['mesh'], *mount_on)
    return p


def car_parts(ctx, kit):
    """The car's parts as the game merges them so far: official (with the kit's patches) + kit parts."""
    out = []
    for r in ctx.car_parts:
        out.append({'id': r['id'], 'name': r['name'], 'custom': r['custom'], 'mutex': r['mutex'] or 0, 'mesh': r['mesh'], 'kit': False})
    for pt in kit.patches.values():
        for q in out:
            if q['id'] == pt['id']: q['mutex'] |= pt.get('mutex', 0)
    for p in kit.parts:
        out.append({'id': p['id'], 'name': p['name'], 'custom': p['custom'], 'mutex': p['mutex'], 'mesh': p['mesh'], 'kit': True})
    return out
