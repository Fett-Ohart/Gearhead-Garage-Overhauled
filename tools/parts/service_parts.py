"""Service parts on the official cars' kits (2026-12-13, gap check N4: the quick service jobs in src/service.*
match these stock part names): Oil Filter on the side of the block, Engine Oil (filler cap on the block top),
Coolant (overflow bottle beside the radiator), Front/Rear Brake Pads (in the kit's brakes). Ids 2300-2309.
Called from make_kit.main after the spec; a part whose spot can't be found is left out. They need the parts
in front of them off (the wheels for the pads) but never hold up the official parts' own order."""
import numpy as np
import kitparts as kp
from kitlib import cyl, rbox

OIL_FILTER, ENGINE_OIL, COOLANT, FRONT_PADS, REAR_PADS = 2300, 2301, 2302, 2303, 2304
SKIP = ("santa", "Indycar", "dbuggy")   # the sleigh; the racer's and buggy's crews do their own service


def _box(T):
    V = T.reshape(-1, 3)
    return V.min(0), V.max(0)


def _kit_tris(kit, node):
    for n, pcs in kit.nodes:
        if n == node:
            return np.concatenate([t.reshape(-1, 3, 3) for t, *_ in pcs])
    return None


def _ray(T, o, d):
    """Nearest hit of a ray on triangles T (n,3,3): the point, or None."""
    o = np.asarray(o, float); d = np.asarray(d, float)
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    e1, e2 = b - a, c - a
    p = np.cross(d, e2); det = (e1 * p).sum(1)
    ok = np.abs(det) > 1e-9
    inv = np.where(ok, 1.0 / np.where(ok, det, 1), 0)
    t0 = o - a
    u = (t0 * p).sum(1) * inv
    q = np.cross(t0, e1)
    v = (q * d).sum(1) * inv
    t = (e2 * q).sum(1) * inv
    hit = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0)
    if not hit.any():
        return None
    return o + d * t[hit].min()


def _part(kit, *names):
    for p in kit.parts:
        if p['name'] in names:
            return p
    return None


def add(kit, ctx, spec=None):
    if ctx.car in SKIP:
        return
    m = kp.mats(kit, ctx.tex)
    orange = kit.material('Filter', (0.90, 0.45, 0.08))
    yellow = kit.material('Cap', (0.95, 0.80, 0.10))
    white = kit.material('Bottle', (0.90, 0.90, 0.86))
    block = next((n for n in ('#block', '#hblock') if n in ctx.cm.nodes), None)
    have = {p['name'] for p in kit.parts} | {r['name'] for r in ctx.car_parts}
    added = []
    if block and 'Oil Filter' not in have:
        lo, hi = _box(ctx.node(block))
        x = lo[0] + (hi[0] - lo[0]) * 0.55
        y = lo[1] + (hi[1] - lo[1]) * 0.30
        h = ctx.cm.ray((x, y, -200.0), (0, 0, 1), names=[block])
        if h is not None:
            z = float(h[1][2])
            P = [(cyl((x, y, z + 0.3), (0, 0, -1), 3.4, 6.0, fillet=0.6), orange, None),
                 (cyl((x, y, z + 0.3), (0, 0, -1), 3.6, 0.8), m.dark, None)]
            kit.mesh('#oilfilter', P); ctx.mount('#oilfilter', block)
            kit.part(OIL_FILTER, 'Oil Filter', 1, '#oilfilter', ctx.price('Air Filter', scale=1.2),
                     bolts=[(x, y + 2.6, z - 3.0), (x, y - 2.6, z - 3.0)])
            added.append('Oil Filter')
    if block and 'Engine Oil' not in have:
        lo, hi = _box(ctx.node(block))
        x = lo[0] + (hi[0] - lo[0]) * 0.30
        z = lo[2] + (hi[2] - lo[2]) * 0.25
        y = ctx.top_y(x, z, names=[block])
        if y is not None:
            P = [(cyl((x, y - 0.4, z), (0, 1, 0), 2.2, 2.4, fillet=0.4), yellow, None),
                 (cyl((x, y + 1.9, z), (0, 1, 0), 2.6, 0.6), m.black, None)]
            kit.mesh('#oilcap', P); ctx.mount('#oilcap', block)
            kit.part(ENGINE_OIL, 'Engine Oil', 1, '#oilcap', ctx.price('Air Filter', scale=1.5),
                     bolts=[(x + 1.6, y + 2.2, z), (x - 1.6, y + 2.2, z)])
            added.append('Engine Oil')
    rad = _part(kit, 'Radiator')
    if rad and 'Coolant' not in have:
        T = _kit_tris(kit, rad['mesh'])
        x0 = None
        if T is not None:
            lo, hi = _box(T)
            for fy, fz in ((0.75, 0.2), (0.75, 0.8), (0.6, 0.25), (0.6, 0.75), (0.5, 0.5)):
                yy, zz = lo[1] + (hi[1] - lo[1]) * fy, lo[2] + (hi[2] - lo[2]) * fz
                h = _ray(T, (hi[0] + 60.0, yy, zz), (-1, 0, 0))   # from behind onto the radiator's back
                if h is not None:
                    x0, y1, z = float(h[0]) - 0.3, yy + 4.0, zz
                    break
        if T is not None and x0 is not None:
            P = [(rbox((x0, y1 - 9.0, z - 3.0), (x0 + 5.0, y1 - 1.0, z + 3.0), 0.8), white, None),
                 (cyl((x0 + 2.5, y1 - 1.0, z), (0, 1, 0), 1.3, 1.2, fillet=0.3), m.black, None)]
            kit.mesh('#coolant', P); ctx.mount('#coolant', rad['mesh'])
            perf = _part(kit, 'Performance Radiator', 'Aluminum Radiator')
            kit.part(COOLANT, 'Coolant', 1, '#coolant', ctx.price('Air Filter', scale=1.3),
                     attach=[] if perf else [rad['id']],   # kit parts have no AMEA: with a swap radiator it just sits on
                     bolts=[(x0 + 2.5, y1 - 3.0, z - 3.0), (x0 + 2.5, y1 - 7.0, z - 3.0)])
            added.append('Coolant')
    for pid, axle, sides in ((FRONT_PADS, 'Front', ('Front Left', 'Front Right')),
                             (REAR_PADS, 'Rear', ('Back Left', 'Back Right'))):
        name = f'{axle} Brake Pads'
        brakes = [_part(kit, f'{s} Brake') for s in sides]
        if name in have or not all(brakes):
            continue
        P, bolts, nodes = [], [], []
        for b in brakes:
            T = _kit_tris(kit, b['mesh'])
            if T is None:
                break
            lo, hi = _box(T)
            c = (lo + hi) / 2
            r = (hi[1] - lo[1]) / 2
            zc = c[2]
            side = 1.0 if c[2] > 0 else -1.0
            h = _ray(T, (c[0], c[1] + r * 0.7, 0.0), (0, 0, side))   # from inside the car out: the brake's inner face
            dz = 1.6
            if h is not None:
                zc, dz = float(h[2]), 0.6   # thin, straddling the face, so its corners sit on it
            P.append((rbox((c[0] - 2.0, c[1] + r * 0.55, zc - dz), (c[0] + 2.0, c[1] + r * 0.85, zc + dz), 0.3), m.dark, None))
            bolts.append((c[0], c[1] + r * 0.85, zc))
            nodes.append(b['mesh'])
        if len(nodes) != 2:
            continue
        node = '#pads_' + axle.lower()
        kit.mesh(node, P); ctx.mount(node, *nodes)
        wheels = [q['id'] for q in kit.parts if q['name'] in (f'{s} Wheel' for s in sides)]
        kit.part(pid, name, 3, node, ctx.price('Air Filter', scale=2.0), attach=[b['id'] for b in brakes],
                 remove=[i for b in brakes for i in b.get('remove', [])], bolts=bolts)
        added.append(name)
    if added:
        print(f'service parts: {", ".join(added)}')
