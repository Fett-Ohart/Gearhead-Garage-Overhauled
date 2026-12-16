"""Builds the Enhanced parts kit of one official car: data/parts/cars/<car>/ (parts.json, parts.gltf, parts.bin,
textures). build_assets copies data/parts into the pack (parts/cars/<car>/); the game merges it while Enhanced is on.

Usage: python3 -I tools/parts/make_kit.py <assets/out> <car folder> [out dir]
  needs numpy + Pillow; the car's spec is tools/parts/spec_<car>.py (build(kit, ctx)).
After the spec, official LIBRARY parts are fitted into the kit by the library fitting (fitlib.py, like the game's
fit_part): the tires and rims of wheels.py on every kit car, or the spec's own LIBRARY list of library ids. They use
the car's mount spots (mounts.json, from make_library.py), so run make_wheels.py first.
Checks (printed, non-zero exit on failure): every part touches what it is mounted on, every bolt sits on its
part, ids in the kit ranges and not used by the car, prices and bolt totals against the official cars."""
import importlib.util, json, os, statistics, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from carmesh import CarMesh, nearest_dist, uv_from      # noqa: E402
from kitlib import Kit                                  # noqa: E402
import kitlib, textures                                 # noqa: E402
import fitlib, wheels                                   # noqa: E402
import interior                                         # noqa: E402
import service_parts                                    # noqa: E402
import period_parts                                     # noqa: E402
import duty_era_parts                                   # noqa: E402
import theme_parts                                      # noqa: E402
import holiday_parts                                    # noqa: E402

TOUCH = 0.8    # a part counts as touching its mount within this distance (units; 64 = 1 m)
BOLT = 1.8     # a bolt must sit this close to its part's surface


def official_parts(assets):
    rows = []
    idx = json.load(open(os.path.join(assets, 'cars', 'index.json')))
    for c in idx:
        cj = json.load(open(os.path.join(assets, 'cars', c['folder'], 'car.json')))
        for p in cj['parts']:
            r = {}
            for e in p['record']: r.setdefault(e['tag'], []).append(e['value'])
            rows.append({'car': c['folder'], 'id': r[300][0], 'name': r[301][0].strip(), 'custom': bool(r[302][0]),
                         'region': r[303][0], 'mesh': r.get(304, [''])[0], 'cost': (r[305][0], r[306][0]),
                         'bolts': len(r.get(313, [])), 'mutex': r.get(309, [0])[0]})
    return rows


class Ctx:
    def __init__(self, assets, car, out):
        self.assets, self.car, self.out = assets, car, out
        remodel = os.path.join(assets, 'remodel', 'cars', car, car + '.gltf')
        self.gltf = remodel if os.path.exists(remodel) else os.path.join(assets, 'cars', car, car + '.gltf')
        self.cm = CarMesh(self.gltf)
        self.official = official_parts(assets)
        self.car_parts = [r for r in self.official if r['car'] == car]
        self.tex = textures.all_textures(out)
        self.mounts = {}      # kit node -> [base or kit nodes it must touch]
        self.uv_from = lambda nodes: uv_from(self.cm, nodes)

    def price(self, *names, scale=1.0, custom=None):
        """Median (cost_min, cost_max) of the official parts with these names (any car), times scale."""
        rows = [r for r in self.official if r['name'] in names and (custom is None or r['custom'] == custom)]
        assert rows, names
        lo = statistics.median(r['cost'][0] for r in rows); hi = statistics.median(r['cost'][1] for r in rows)
        return (round(lo * scale), round(max(lo, hi) * scale))

    def mount(self, node, *on):
        self.mounts[node] = list(on)

    def node(self, name):
        return self.cm.nodes[name]

    def top_y(self, x, z, names=None, skip=(), start=120.0):
        h = self.cm.ray((x, start, z), (0, -1, 0), names=names, skip=skip)
        return None if h is None else float(h[1][1])

    def bottom_y(self, x, z, names=None, skip=(), start=-120.0):
        h = self.cm.ray((x, start, z), (0, 1, 0), names=names, skip=skip)
        return None if h is None else float(h[1][1])

    def hit_x(self, y, z, from_x, names=None, skip=()):
        h = self.cm.ray((from_x, y, z), (1 if from_x < 0 else -1, 0, 0), names=names, skip=skip)
        return None if h is None else float(h[1][0])


def near_tris(M, T, pad):
    """The triangles of M whose box comes within pad of T's box (keeps the distance checks quick)."""
    if M is None: return None
    lo, hi = T.reshape(-1, 3).min(0) - pad, T.reshape(-1, 3).max(0) + pad
    keep = np.all((M.max(1) >= lo) & (M.min(1) <= hi), axis=1)
    return M[keep]


def inside_any(Q, T, n=400):
    """True if any of the points (subsampled) lies inside the closed triangle soup T (odd ray crossings)."""
    lo, hi = T.reshape(-1, 3).min(0), T.reshape(-1, 3).max(0)
    Q = Q[np.all((Q > lo) & (Q < hi), axis=1)]
    if not len(Q): return False
    if len(Q) > n: Q = Q[np.random.default_rng(2).choice(len(Q), n, replace=False)]
    a, b, c = T[:, 0], T[:, 1], T[:, 2]; e1, e2 = b - a, c - a
    d = np.array([0.31, 0.93, 0.19]); d /= np.linalg.norm(d)
    p = np.cross(d, e2); det = np.einsum('td,td->t', e1, p); ok = np.abs(det) > 1e-12
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
    for q in Q:
        s = q - a; u = np.einsum('td,td->t', s, p) * inv; qq = np.cross(s, e1); v = (qq @ d) * inv
        t = np.einsum('td,td->t', e2, qq) * inv
        if np.count_nonzero(ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0)) % 2: return True
    return False


def check(kit, ctx):
    ok = True
    meshes = {n: np.concatenate([kitlib.clean(t) for t, *_ in pcs]) for n, pcs in kit.nodes}
    def tris_of(name):
        return meshes[name] if name in meshes else ctx.cm.nodes.get(name)
    used = {r['id'] for r in ctx.car_parts}
    print(f'{"id":>5} {"part":28s} {"price":>11} bolts  touches')
    for p in kit.parts:
        T = tris_of(p['mesh'])
        if T is None:
            print('  no mesh', p['mesh']); ok = False; continue
        msg = []
        if p['id'] in used or not (60 <= p['id'] < 100 or 160 <= p['id'] < 200 or 1060 <= p['id'] < 1100 or 1100 <= p['id'] < 1140 or 2100 <= p['id'] < 2200 or 2300 <= p['id'] < 2360):
            msg.append('BAD ID'); ok = False
        V = T.reshape(-1, 3)
        if len(V) > 4000: V = V[np.random.default_rng(1).choice(len(V), 4000, replace=False)]
        for m in ctx.mounts.get(p['mesh'], []):
            M = near_tris(tris_of(m), T, 3.0)
            d = float(nearest_dist(V, M).min()) if M is not None and len(M) else np.inf
            if d > TOUCH and M is not None and len(M) and inside_any(M.reshape(-1, 3), T):
                d = 0.0   # the mount reaches into the part (an axle end inside a drum)
            good = d <= TOUCH
            ok &= good
            msg.append(f'{m} {d:.2f}' + ('' if good else ' FLOATING'))
        if p['mesh'] in meshes and p['mesh'] not in ctx.mounts:
            msg.append('NO MOUNT LISTED'); ok = False
        for b in p['bolts']:
            d = float(nearest_dist(np.array([b]), near_tris(T, np.array([[b, b, b]]), BOLT + 1))[0])
            if d > BOLT:
                msg.append(f'bolt {np.round(b, 1)} {d:.1f} off'); ok = False
        print(f'{p["id"]:5d} {p["name"]:28s} {p["cost"][0]:4.0f}-{p["cost"][1]:<5.0f} {len(p["bolts"]):3d}   ' + ', '.join(msg))
    stock = [r for r in ctx.car_parts if not r['custom']]
    kit_stock = [p for p in kit.parts if not p['custom']]
    n = len(stock) + len(kit_stock); b = sum(r['bolts'] for r in stock) + sum(len(p['bolts']) for p in kit_stock)
    print(f'stock parts {len(stock)} -> {n}, stock bolts {sum(r["bolts"] for r in stock)} -> {b}')
    return ok


def fit_library(kit, ctx, lib_ids, lib=None):
    """Fits official library parts into the kit (fitlib.py): each is mounted on the parts it needs."""
    lib = lib or os.path.join(HERE, '..', '..', 'data', 'parts', 'library')
    mounts = json.load(open(os.path.join(ctx.out, 'mounts.json')))
    parts = fitlib.car_parts(ctx, kit)
    for lid in lib_ids:
        lp = fitlib.load_library_part(lib, lid)
        needs = [fitlib.find_role(parts, r) for r in lp.get('needs', [])]
        on = [q['mesh'] for q in parts if q['id'] in needs and q['mesh']]
        fitlib.add_to_kit(kit, ctx, lp, parts, mounts, on)
    if lib_ids: print(f'library: {len(lib_ids)} parts fitted')


def main():
    assets, car = sys.argv[1], sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(HERE, '..', '..', 'data', 'parts', 'cars', car)
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):
        if f != 'mounts.json': os.remove(os.path.join(out, f))   # mount spots: tools/parts/make_library.py
    ctx = Ctx(assets, car, out)
    spec_path = os.path.join(HERE, f'spec_{car}.py')
    spec = importlib.util.spec_from_file_location('spec', spec_path); mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    kit = Kit(car, out)
    ctx.hide = list(getattr(mod, 'HIDE', []))
    mod.build(kit, ctx)
    lib_ids = getattr(mod, 'LIBRARY', None)
    fit_library(kit, ctx, [p['id'] for p in wheels.all_parts()] if lib_ids is None else lib_ids)
    service_parts.add(kit, ctx)   # oil filter, engine oil, coolant, brake pads (service_parts.py)
    made = period_parts.add(kit, ctx)   # N1 period speed parts: copies of the stock part (period_parts.py)
    if made: print(f'period: {", ".join(made)}')
    interior.add(kit, ctx, getattr(mod, 'CABIN', None))   # the INTERIOR tab parts (interior.py)
    mpath = os.path.join(out, 'mounts.json')
    if os.path.exists(mpath):   # holiday picks P1-P6: after everything else, so earlier ids and swap bits stay put
        made = holiday_parts.add(kit, ctx, json.load(open(mpath)))
        if made: print(f'holiday: {len(made)} parts ({", ".join(made)})')
        made = duty_era_parts.add(kit, ctx, json.load(open(mpath)))   # K2/K3 duty and era kits (duty_era_parts.py)
        if made: print(f'duty/era: {", ".join(made)}')
        made = theme_parts.add(kit, ctx, json.load(open(mpath)))   # K4 themed kits, story unlocks (theme_parts.py)
        if made: print(f'theme: {", ".join(made)}')
    tris = kit.write()
    interior.prune(out)
    import kit_bolt_pass
    kit_bolt_pass.run(assets, car, out)   # bolt standard (data/parts/bolt_standard.json)
    for p, rec in zip(kit.parts, json.load(open(os.path.join(out, 'parts.json')))['parts']):
        p['bolts'] = [e['value']['floats'][:3] for e in rec['record'] if e['tag'] == 313]
    good = check(kit, ctx)
    print(f'{car}: {len(kit.parts)} parts, {tris} triangles, written to {out}')
    sys.exit(0 if good else 1)


if __name__ == '__main__':
    main()
