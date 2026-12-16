"""Period speed parts for the official cars (2026-12-14, parts pick N1): 60s-70s hop-up swaps made from the car's own
part, recolored, so they sit exactly where the stock one does: Aluminum Intake (Intake Manifold), Chrome Air Cleaner
(Air Filter), Electronic Ignition (Distributor), Electric Fan (Cooling Fan), Chrome Valve Cover (Valve Cover) and
Tri-Power Carbs (three smaller carbs in a row where the Carb sits). Each swaps with its stock part (shares its mutex
bit), stands in for it (stands_for, so the parts on top still go on), takes its attach/remove lists and bolts, and
the parts that wait for the stock one wait for it too. Ids 2310-2319. A car without the stock part gets no copy."""
import json, os
import numpy as np
import fitlib

SKIP = ("santa", "Indycar", "dbuggy")
# (stock name, new name, id, color, chrome look, price (min, max))
COPIES = [("Intake Manifold", "Aluminum Intake", 2310, (0.78, 0.79, 0.81), False, (60, 420)),
          ("Air Filter", "Chrome Air Cleaner", 2311, (0.86, 0.86, 0.88), True, (15, 110)),
          ("Distributor", "Electronic Ignition", 2312, (0.80, 0.12, 0.10), False, (30, 220)),
          ("Cooling Fan", "Electric Fan", 2313, (0.08, 0.08, 0.09), False, (35, 240)),
          ("Valve Cover", "Chrome Valve Cover", 2314, (0.86, 0.86, 0.88), True, (25, 160)),
          ("Carb", "Tri-Power Carbs", 2315, (0.70, 0.71, 0.73), False, (90, 650))]
NAMES = [c[1] for c in COPIES]


def _official_records(ctx):
    cj = json.load(open(os.path.join(ctx.assets, 'cars', ctx.car, 'car.json')))
    out = {}
    for p in cj['parts']:
        r = {}
        for e in p['record']: r.setdefault(e['tag'], []).append(e['value'])
        ints = lambda v: list(v.get('ints', [])) if isinstance(v, dict) else []
        out[r[300][0]] = {'name': r[301][0].strip(), 'region': r[303][0], 'mesh': r.get(304, [''])[0],
                          'attach': ints(r.get(307, [{}])[0]), 'remove': ints(r.get(308, [{}])[0]),
                          'mutex': r.get(309, [0])[0], 'bolts': [list(b['floats']) for b in r.get(313, [])]}
    return out


def _tri_power(T):
    """Three smaller copies of the carb in a row along the car (x), centered where the one carb was."""
    V = T.reshape(-1, 3)
    lo, hi = V.min(0), V.max(0)
    c = (lo + hi) / 2
    k = 0.72
    step = (hi[0] - lo[0]) * k * 1.04
    out = []
    for i in (-1, 0, 1):
        W = (V - c) * k + c + np.array([i * step, -(hi[1] - lo[1]) * (1 - k) / 2, 0])
        out.append(W)
    return np.concatenate(out)


def add(kit, ctx):
    if ctx.car in SKIP:
        return []
    recs = _official_records(ctx)
    by_name = {}
    for pid, r in recs.items():
        by_name.setdefault(r['name'], pid)
    have = {p['name'] for p in kit.parts} | {r['name'] for r in recs.values()}
    made = []
    for stock, name, pid, rgb, chrome, cost in COPIES:
        sid = by_name.get(stock)
        if sid is None or name in have:
            continue
        r = recs[sid]
        node = r['mesh']
        if node not in ctx.cm.nodes or not len(ctx.cm.nodes[node]):
            continue
        T = np.asarray(ctx.cm.nodes[node], float).reshape(-1, 3, 3)
        if name == "Tri-Power Carbs":
            T = _tri_power(T)
        mat = kit.material(name.replace(' ', ''), rgb, env=chrome)
        mesh = '$' + name.lower().replace(' ', '_').replace('-', '')
        kit.mesh(mesh, [(T.reshape(-1, 3), mat, 0.05)])
        bit = r['mutex'] & -r['mutex'] if r['mutex'] else 0
        if not bit:   # the stock part swaps with nothing yet: give the pair a free bit
            bit = fitlib.free_mutex_bit(fitlib.car_parts(ctx, kit))
            if not bit:
                continue
            kit.patch(sid, mutex=bit)
        bolts = r['bolts']
        if name == "Tri-Power Carbs" and bolts:   # one on the top of each carb, on its surface
            V = T.reshape(-1, 3)
            n = len(V) // 3
            bolts = []
            for k in range(3):
                C = V[k * n:(k + 1) * n]
                lo, hi = C.min(0), C.max(0)
                want = np.array([(lo[0] + hi[0]) / 2, hi[1], (lo[2] + hi[2]) / 2])
                bolts.append([float(v) for v in C[np.argmin(((C - want) ** 2).sum(1))]])
        kit.part(pid, name, r['region'], mesh, cost, custom=True, mutex=bit, attach=r['attach'], remove=r['remove'],
                 bolts=bolts, stands_for=[sid])
        S = np.asarray(ctx.cm.nodes[node], float).reshape(-1, 3)
        slo, shi = S.min(0) - 1.0, S.max(0) + 1.0
        on = []
        for a in r['attach']:   # mounted on what the stock part actually sits against
            mm = recs[a]['mesh'] if a in recs else ''
            if mm in ctx.cm.nodes and len(ctx.cm.nodes[mm]):
                A = np.asarray(ctx.cm.nodes[mm], float).reshape(-1, 3)
                if (A.min(0) <= shi).all() and (A.max(0) >= slo).all():
                    on.append(mm)
        if name == "Tri-Power Carbs":   # the three sit where the one carb sat (its intake under them)
            on = [node]
        ctx.mount(mesh, *(on or [node]))
        for oid, o in recs.items():   # whatever waits for the stock part to come off waits for this one too
            if sid in o['remove']:
                kit.patch(oid, remove_dep=[pid])
        made.append(name)
    return made
