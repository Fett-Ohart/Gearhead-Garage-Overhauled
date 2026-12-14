"""Enhanced look, parts library step: the official cars' plain engine and running-gear pieces (1999 flat-colored
boxes and cans) become detailed parts from the shared parts library (tools/carmodels/partlib.py and friends), each
built inside the original node's box so the part, its tab, its bolts and the job stay the same. Only the Enhanced
remodel pack gets these (remodel_car.py calls apply() before smoothing the rest); Original mode keeps the 1999 meshes.

Each replaced node gets one 'Original' mesh piece per material, copying the old piece's node, part, region, pivot,
spare and spin settings; library pictures (chrome, cast iron, radiator core...) are embedded in the doc."""
import base64
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'carmodels'))
sys.path.insert(0, os.path.join(HERE, '..', 'parts'))
import partlib  # noqa: E402
from partlib import Mat, STYLE, CHROME, STEEL, DARK, BLACK, RUBBER, COPPER, ALU, metal  # noqa: E402
import partlib_bike  # noqa: E402
from partlib_bike import ALUC, ALUM, heads, ring_pts, unit  # noqa: E402
import partlib_rig  # noqa: E402
from kitlib import cyl, lathe, torus, tube, rbox, smooth_normals, box_uv, xf, rot as krot  # noqa: E402

# engine look per official car (layout and cylinders; the block keeps the car's own color)
CARS = {
    'Mustang': ('v8_classic', 8), 'torino': ('v8_classic', 8), 'tbird': ('v8_classic', 8), 'cammod': ('v8_classic', 8),
    'F350': ('v8_oldtruck', 8), 'bronco': ('v8_oldtruck', 8), 'f150': ('v8_oldtruck', 8), 'ecoline': ('six_oldcar', 6),
    'escort': ('four_small', 4), 'fairmont': ('four_small', 4), 'cab': ('six_oldcar', 6), 'Indycar': ('v8_classic', 8),
    'dbuggy': ('flat4_vw', 4), 'santa': ('v8_classic', 8),
}


def kind_of(node):
    """Library builder for an official node name, or None."""
    n = node.lstrip('#^$').rstrip('&').lower()
    if n.startswith('h') and n[1:] in ('alt', 'start', 'fan', 'fly', 'oilpan', 'carb', 'air', 'block', 'in'):
        n = n[1:]
    table = {'alt': 'alternator', 'starter': 'starter', 'start': 'starter', 'dist': 'distributor', 'carb': 'carb',
             'filter': 'air_cleaner', 'air': 'air_cleaner', 'airfilter': 'air_cleaner', 'pfilter': 'air_cleaner',
             'fan': 'fan', 'fly': 'flywheel', 'flyw': 'flywheel', 'flywheel': 'flywheel', 'oilpan': 'oil_pan',
             'oil': 'oil_pan', 'pump': 'water_pump', 'trans': 'transmission', 'lshock': 'shock', 'rshock': 'shock',
             'block': 'block', 'valcov': 'valve_cover', 'intake': 'intake', 'in': 'intake'}
    return table.get(n)


def world(p):
    return np.array(p['mesh']['pos'], float).reshape(-1, 3) + np.array(p['pos'], float)


def box_of(ps):
    P = np.concatenate([world(p) for p in ps])
    return P.min(0), P.max(0)


def mirror_x(P, xc):
    """Mirror built parts front to back (the builders put the front at +x)."""
    out = []
    for T, mt in P:
        T = np.asarray(T, float).reshape(-1, 3, 3).copy()
        T[..., 0] = 2 * xc - T[..., 0]
        out.append((T[:, ::-1], mt))
    return out


# ---------------------------------------------------------------- builders the car library lacks

def distributor(lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    c = (lo + hi) / 2
    H = hi[1] - lo[1]
    r = min(hi[0] - lo[0], hi[2] - lo[2]) / 2
    y0 = lo[1]
    P = [(cyl((c[0], y0, c[2]), (0, 1, 0), r * 0.35, H * 0.45, segs=14), ALUC),                     # shank
         (cyl((c[0], y0 + H * 0.40, c[2]), (0, 1, 0), r * 0.75, H * 0.22, fillet=r * 0.1, segs=20), ALUC),   # body
         (lathe([(0, 0), (r * 0.95, 0), (r, H * 0.08), (r * 0.9, H * 0.22), (0, H * 0.25)], (c[0], y0 + H * 0.60, c[2]), (0, 1, 0), 24),
          Mat((0.10, 0.10, 0.11)))]                                                               # cap
    for k in range(8):   # plug towers
        a = 2 * math.pi * k / 8
        q = (c[0] + r * 0.7 * math.cos(a), y0 + H * 0.78, c[2] + r * 0.7 * math.sin(a))
        P.append((cyl(q, (0, 1, 0), r * 0.12, H * 0.2, segs=8), Mat((0.10, 0.10, 0.11))))
        P.append((cyl((q[0], q[1] + H * 0.18, q[2]), (0, 1, 0), r * 0.09, H * 0.04, segs=8), Mat((0.75, 0.20, 0.10))))
    P.append((cyl((c[0], y0 + H * 0.85, c[2]), (0, 1, 0), r * 0.15, H * 0.15, segs=8), Mat((0.10, 0.10, 0.11))))  # coil tower
    P.append((cyl((c[0] + r * 0.75, y0 + H * 0.5, c[2]), (1, 0, 0), r * 0.18, r * 0.5, segs=10), DARK))  # vacuum advance
    for s in (-1, 1):
        P.append((obox_t((c[0], y0 + H * 0.68, c[2] + s * r * 0.95), (r * 0.25, H * 0.06, r * 0.18)), STEEL))   # cap clips
    return P


def obox_t(c, s):
    c, s = np.asarray(c, float), np.asarray(s, float)
    return rbox(tuple(c - s / 2), tuple(c + s / 2), min(s) * 0.25)


def carb(lo, hi, st):
    """A down-draft carb (two- or four-barrel by its shape): base plate, body, float bowls fore and aft, the barrels
    on top, choke plate, throttle linkage and fuel line."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    L, H, W = x1 - x0, y1 - y0, z1 - z0
    xc, zc = (x0 + x1) / 2, (z0 + z1) / 2
    body = Mat((0.72, 0.66, 0.42))   # gold zinc-dichromate look
    P = [(rbox((x0 + L * 0.05, y0, z0 + W * 0.05), (x1 - L * 0.05, y0 + H * 0.12, z1 - W * 0.05), 0.3), ALUC),     # base plate
         (rbox((x0 + L * 0.18, y0 + H * 0.1, z0 + W * 0.12), (x1 - L * 0.18, y1 - H * 0.06, z1 - W * 0.12), min(L, W) * 0.08), body),
         (rbox((x0 + L * 0.02, y0 + H * 0.2, z0 + W * 0.18), (x0 + L * 0.2, y0 + H * 0.75, z1 - W * 0.18), min(L, W) * 0.08), body),  # bowls
         (rbox((x1 - L * 0.2, y0 + H * 0.2, z0 + W * 0.18), (x1 - L * 0.02, y0 + H * 0.75, z1 - W * 0.18), min(L, W) * 0.08), body)]
    four = L > W * 1.1 or W > L * 1.1 or min(L, W) > 6
    pts = [(xc + dx * L * 0.15, zc + dz * W * 0.17) for dx in ((-1, 1) if four else (0,)) for dz in (-1, 1)]
    for (x, z) in pts:
        r = min(L, W) * 0.11
        P.append((cyl((x, y1 - H * 0.08, z), (0, 1, 0), r * 1.15, H * 0.08, segs=16), ALUC))
        P.append((cyl((x, y1 - 0.02, z), (0, 1, 0), r * 0.85, 0.05, segs=16), BLACK))
    P.append((tube([(x1 - L * 0.1, y0 + H * 0.5, z1 - W * 0.08), (x1 + L * 0.1, y0 + H * 0.55, z1), (x1 + L * 0.15, y0 + H * 0.4, z1 + W * 0.1)], 0.3, segs=6), STEEL))
    P.append((tube([(xc, y0 + H * 0.3, z1 - W * 0.1), (xc - L * 0.1, y0 + H * 0.25, z1 + W * 0.05)], 0.35, segs=6), STEEL))   # linkage
    P += heads([np.array((x0 + L * 0.1, y0 + H * 0.12, z)) for z in (z0 + W * 0.1, z1 - W * 0.1)] +
               [np.array((x1 - L * 0.1, y0 + H * 0.12, z)) for z in (z0 + W * 0.1, z1 - W * 0.1)], (0, 1, 0), 0.4, 0.3)
    return P


def flywheel(lo, hi):
    """Flywheel / flexplate: a disc with a ring gear of teeth round its rim and the crank bolts."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    c = (lo + hi) / 2
    ext = hi - lo
    k = int(np.argmin(ext))
    a = np.eye(3)[k]
    r = min([ext[i] for i in range(3) if i != k]) / 2
    t = ext[k]
    b0 = c - a * t / 2
    P = [(lathe([(0, 0), (r * 0.9, 0), (r * 0.9, t * 0.8), (r * 0.5, t), (0, t)], tuple(b0), tuple(a), 32), Mat((0.32, 0.32, 0.33), "lib_iron", 0.06))]
    n = 36
    ring = lathe([(r * 0.88, 0), (r, 0), (r, t * 0.6), (r * 0.88, t * 0.6)], tuple(b0 + a * t * 0.05), tuple(a), 72)
    P.append((ring, STEEL))
    for q in range(n):   # teeth as small bumps round the ring
        ang = 2 * math.pi * q / n
        e1 = np.eye(3)[(k + 1) % 3]; e2 = np.eye(3)[(k + 2) % 3]
        d = e1 * math.cos(ang) + e2 * math.sin(ang)
        P.append((cyl(tuple(b0 + a * t * 0.05 + d * r * 0.99), tuple(a), r * 0.035, t * 0.6, segs=4), STEEL))
    bolts = [b0 + a * t + q for q in ring_pts(np.zeros(3), a, r * 0.18, 6)]
    P += heads(bolts, a, max(0.3, r * 0.04), 0.3)
    return P


def transmission(lo, hi, front_x):
    """Bell housing toward the engine, ribbed case, tail shaft housing to the back."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1 = lo[0], hi[0]
    c = (lo + hi) / 2
    L = x1 - x0
    r = min(hi[1] - lo[1], hi[2] - lo[2]) / 2
    sgn = 1 if front_x > c[0] else -1   # the engine side
    xf_ = x1 if sgn > 0 else x0
    ax = np.array([-sgn, 0, 0.0])        # from the engine back
    base = np.array([xf_, c[1], c[2]])
    P = [(cyl(tuple(base), tuple(ax), r * 0.98, L * 0.3, segs=28, r2=r * 0.72), ALUC),                       # bell
         (cyl(tuple(base + ax * L * 0.28), tuple(ax), r * 0.72, L * 0.42, fillet=r * 0.1, segs=24), ALUC),     # case
         (cyl(tuple(base + ax * L * 0.68), tuple(ax), r * 0.42, L * 0.32, segs=18, r2=r * 0.3), ALUC)]        # tail shaft
    for t in np.linspace(0.32, 0.66, 5):
        P.append((torus(tuple(base + ax * L * t), tuple(ax), r * 0.72, r * 0.05, segs=24, rsegs=4), ALUC))
    P.append((rbox(tuple(base + ax * L * 0.35 + np.array([0, -r * 0.9, -r * 0.5])), tuple(base + ax * L * 0.6 + np.array([0, -r * 0.62, r * 0.5])), 0.3), ALUC))  # pan
    bolts = [base + ax * 0.2 + q for q in ring_pts(np.zeros(3), ax, r * 0.9, 6)]
    P += heads(bolts, -ax, 0.45, 0.3)
    return P


def block(lo, hi, st, ncyl, color, covers=True):
    """Block with its heads (the official block node holds both): lower block from the car library, a head and
    valve cover on each bank (or one for an inline engine)."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    H = hi[1] - lo[1]
    W = hi[2] - lo[2]
    st = dict(st)
    P, _ = partlib.engine_block(lo, (hi[0], lo[1] + H * (0.72 if covers else 1.0), hi[2]), st)
    main = Mat(color)
    P = [(T, main if mt.color == metal(st['block']).color else mt) for T, mt in P]
    if covers:
        yb = lo[1] + H * 0.62
        if st['layout'] == 'vee':
            for s in (-1, 1):
                z0, z1 = (lo[2], lo[2] + W * 0.42) if s < 0 else (hi[2] - W * 0.42, hi[2])
                q, _ = partlib.valve_cover((lo[0] + 0.5, yb, z0), (hi[0] - 0.5, hi[1], z1), st, ncyl // 2, side=s, filler=(s > 0))
                P += [(T, main if mt.color == metal(st['head']).color else mt) for T, mt in q]
        else:
            zc = (lo[2] + hi[2]) / 2
            q, _ = partlib.valve_cover((lo[0] + 0.5, yb, zc - W * 0.3), (hi[0] - 0.5, hi[1], zc + W * 0.3), st, ncyl, filler=True)
            P += [(T, main if mt.color == metal(st['head']).color else mt) for T, mt in q]
    return P


def intake_vee(lo, hi, color):
    """V8 intake between the banks: a dual-plane runner box with eight runners out to the heads, the carb pad on
    top, a thermostat housing and water neck at the front, bolts along both rails."""
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    x0, x1, y0, y1, z0, z1 = lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]
    L, H, W = x1 - x0, y1 - y0, z1 - z0
    xc, zc = (x0 + x1) / 2, (z0 + z1) / 2
    mt = Mat(color)
    P = [(rbox((x0 + L * 0.08, y0, zc - W * 0.22), (x1 - L * 0.08, y0 + H * 0.75, zc + W * 0.22), min(H, W) * 0.15), mt),
         (rbox((xc - L * 0.14, y0 + H * 0.7, zc - W * 0.16), (xc + L * 0.14, y1, zc + W * 0.16), 0.3), mt)]   # carb pad
    for s in (-1, 1):
        for k in range(4):
            xk = x0 + L * (0.14 + 0.24 * k)
            P.append((tube([(xk, y0 + H * 0.55, zc + s * W * 0.15), (xk, y0 + H * 0.45, zc + s * W * 0.32), (xk, y0 + H * 0.2, zc + s * W * 0.48)],
                           min(L * 0.06, H * 0.18), segs=10), mt))
        P.append((rbox((x0 + L * 0.05, y0, zc + s * W * 0.42 - W * 0.05), (x1 - L * 0.05, y0 + H * 0.15, zc + s * W * 0.42 + W * 0.05), 0.2), mt))  # rail
    P.append((cyl((x1 - L * 0.05, y0 + H * 0.45, zc), (1, 0, 0), H * 0.22, L * 0.08, segs=16), ALUC))   # thermostat housing
    P.append((tube([(x1 + L * 0.02, y0 + H * 0.5, zc), (x1 + L * 0.08, y0 + H * 0.7, zc)], H * 0.12, segs=10), RUBBER))
    P += heads([np.array((x0 + L * f, y0 + H * 0.15, zc + s * W * 0.42)) for f in (0.12, 0.5, 0.88) for s in (-1, 1)], (0, 1, 0), 0.4, 0.3)
    return P


# ---------------------------------------------------------------- apply

def _pieces_for(template, P, center, ext):
    groups = {}
    for T, mt in P:
        if T is None:
            continue
        groups.setdefault((mt.color, mt.picture, mt.uv, getattr(mt, 'finish', 0)), []).append((T, mt))
    out = []
    for k, (key, lst) in enumerate(groups.items()):
        T = np.concatenate([np.asarray(t, float).reshape(-1, 3, 3) for t, _ in lst])
        N = smooth_normals(T, 50.0)
        V = T.reshape(-1, 3)
        U = box_uv(V, N, key[2] or 0.08)
        q = dict(template)
        q.update({'name': f"{template['name']} lib{k + 1}", 'shape': 'Original', 'pos': [float(v) for v in center],
                  'size': [float(max(v, 0.02)) for v in ext], 'base': [float(max(v, 0.02)) for v in ext], 'rot': [0.0, 0.0, 0.0],
                  'color': [float(c) for c in key[0]], 'texture': -1, 'paint': False, 'finish': int(key[3] or 0), 'detail': 0,
                  'mesh': {'pos': (V - center).ravel().round(4).tolist(), 'normal': N.ravel().round(4).tolist(), 'uv': U.ravel().round(5).tolist()},
                  '_lib': True})
        if key[1]:
            q['picture'] = key[1]
            q['uv'] = 0
        else:
            q.pop('picture', None)
        out.append(q)
    return out


def apply(doc, car):
    """Replaces the matching nodes' pieces in doc['pieces'] (in place); returns the set of replaced node names."""
    pieces = doc['pieces']
    look, ncyl = CARS.get(car, ('v8_classic', 8))
    st = STYLE[look]
    nodes = {}
    for p in pieces:
        if p.get('mesh') and not p.get('hidden'):
            nodes.setdefault(p.get('node', ''), []).append(p)
    # which way is the front: the fan / alternator / water pump sit ahead of the flywheel
    def cx(names):
        for n in names:
            if n in nodes:
                lo, hi = box_of(nodes[n])
                return (lo[0] + hi[0]) / 2
        return None
    fx = cx(['#fan', '#hfan', '#alt', '#halt', '#pump'])
    bx = cx(['#flywheel', '#fly', '#flyw', '#hfly', '#trans', '^trans'])
    front_plus = True if fx is None or bx is None else fx > bx
    front_x = fx if fx is not None else 1e9
    has_valcov = '#valcov' in nodes
    done = set()
    used_pics = set()
    for node, ps in list(nodes.items()):
        kind = kind_of(node)
        if kind is None or any(p.get('spare') for p in ps):
            continue
        if car == 'dbuggy' and kind in ('block', 'fan'):
            continue   # the VW flat four keeps its own shapes
        lo, hi = box_of(ps)
        ext = hi - lo
        if min(ext) < 0.3:
            continue
        color = tuple(ps[0].get('color', (0.6, 0.6, 0.6)))
        P = None
        if kind == 'alternator':
            P, _ = partlib.alternator(lo, hi, st)
        elif kind == 'starter':
            ax = int(np.argmax(ext))
            if ax == 0:
                P, _ = partlib.starter(lo, hi, st)
            else:   # lying across the car or standing: the oriented builder along its long side
                rot = [[0, 0, 0], [0, 0, 0], [90, 0, 0]][ax] if ax != 1 else [0, 0, 0]
                r = min(e for i, e in enumerate(ext) if i != ax)
                size = [r, float(ext[ax]), r]
                P, _ = partlib_bike.starter_motor({'pos': list((lo + hi) / 2), 'size': size, 'rot': rot, 'shape': 'Round'})
        elif kind == 'water_pump':
            P, _ = partlib.water_pump(lo, hi, st)
        elif kind == 'distributor':
            P = distributor(lo, hi)
        elif kind == 'carb':
            P = carb(lo, hi, st)
        elif kind == 'air_cleaner':
            P, _ = partlib.air_cleaner(lo, hi, dict(st, chrome_cover=True))
        elif kind == 'fan':
            R = min(ext[1], ext[2]) / 2
            T = partlib.fan_local(R, ext[0] * 0.9)
            M = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]], float)   # local z -> car x
            c = (lo + hi) / 2
            P = [(xf(t, M, c), mt) for t, mt in T]
        elif kind == 'flywheel':
            P = flywheel(lo, hi)
        elif kind == 'oil_pan':
            pc = {'name': node, 'shape': 'Box', 'pos': list((lo + hi) / 2), 'size': list(ext * np.array([1, 0.8, 1])), 'rot': [0, 0, 0],
                  'color': list(color)}
            P, _ = partlib_rig.oil_pan(pc)
        elif kind == 'transmission':
            P = transmission(lo, hi, front_x if front_plus else -1e9)
        elif kind == 'shock':
            if ext[1] < max(ext[0], ext[2]):
                continue   # lying shocks keep their shape
            P, _ = partlib.shock(lo, hi)
        elif kind == 'block':
            if ext[1] < 4 or ext[0] < 4:
                continue
            P = block(lo, hi, st, ncyl, color, covers=not has_valcov)
        elif kind == 'intake':
            if st['layout'] != 'vee' or ext[2] < ext[0] * 0.3:
                continue
            P = intake_vee(lo, hi, color)
        elif kind == 'valve_cover':
            P, _ = partlib.valve_cover(lo, hi, st, ncyl)
        if not P:
            continue
        P = [(T, mt) for T, mt in P if T is not None]
        if kind in ('alternator', 'starter', 'water_pump', 'fan') and not front_plus:
            P = mirror_x(P, (lo[0] + hi[0]) / 2)
        allT = np.concatenate([np.asarray(t, float).reshape(-1, 3) for t, _ in P])
        blo, bhi = allT.min(0), allT.max(0)
        center, bext = (blo + bhi) / 2, bhi - blo
        new = _pieces_for(ps[0], P, center, bext)
        idx = pieces.index(ps[0])
        for p in ps:
            pieces.remove(p)
        pieces[idx:idx] = new
        used_pics |= {q['picture'] for q in new if q.get('picture')}
        done.add(node)
    if used_pics:
        pics = partlib.pictures()
        lst = doc.setdefault('pictures', [])
        have = {e['name'] for e in lst}
        for k in sorted(used_pics - have):
            lst.append({'name': k, 'png': base64.b64encode(pics[k]).decode()})
    return done
