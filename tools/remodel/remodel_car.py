"""Remodel of an official car (option C) on a Model Creator remodel file. Generic rules plus per-car extras (CONFIG).
In:  model file from `gh_remodel export` (one 'Original' mesh piece per draw part, car space = piece mesh + pos)
Out: the same model with the outer panels rebuilt dense and sculpted, round tyres and rims, and Model Creator
     detail 2 on the rest. Node names, parts, colours, paint flags, pivots and spin axes are untouched, so
     write_remodel keeps every part, rule and bolt.
Usage: python3 -I remodel_car.py <in.json> <out.json> [car folder]"""
import json, math, sys
import numpy as np

src, dst = sys.argv[1], sys.argv[2]
doc = json.load(open(src))
pieces = doc['pieces']
byname = {p['name']: p for p in pieces}
CAR = sys.argv[3] if len(sys.argv) > 3 else doc.get('remodel', '')
CONFIG = {   # per-car extras on top of the generic rules
    'Mustang': {'bodyline': 12.0, 'scoop': True, 'louvers': True, 'trunk_lip': True},
    'cab': {'crease': 50.0},   # wavy old hood facets read as dents at 35
}
CFG = dict(CONFIG.get(CAR, {}))
import os as _os
CFG.update(json.loads(_os.environ.get('CFGJSON', '{}')))

def world(p):
    return np.array(p['mesh']['pos'], float).reshape(-1, 3) + np.array(p['pos'], float)
def uvs(p): return np.array(p['mesh']['uv'], float).reshape(-1, 2)
def set_mesh(p, P, N, U):
    c = np.array(p['pos'], float)
    p['mesh'] = {'pos': (P - c).ravel().round(4).tolist(), 'normal': N.ravel().round(4).tolist(), 'uv': U.ravel().round(5).tolist()}

# spare nodes that are exact copies of a closed node (tinted-glass doors, windows): found before anything changes
COPY_OF = {}
_nodes = {}
for p in pieces: _nodes.setdefault(p.get('node', ''), []).append(p)
for n, ps in _nodes.items():
    if not all(p.get('spare') for p in ps) or n == 'model': continue
    for m, qs in _nodes.items():
        if m == n or any(q.get('spare') for q in qs) or len(qs) != len(ps): continue
        if all(world(a).shape == world(b).shape and np.abs(world(a) - world(b)).max() < 0.02 for a, b in zip(ps, qs)):
            COPY_OF[n] = m; break
_all = np.concatenate([world(p) for p in pieces if not p.get('spare') and p.get('node') != 'model'])
ZC = float((_all[:, 2].min() + _all[:, 2].max()) / 2)   # the car's middle (left side is -z)
HALFW = float((_all[:, 2].max() - _all[:, 2].min()) / 2)
XMIN, XMAX = float(_all[:, 0].min()), float(_all[:, 0].max())

# ---------------- mesh helpers ----------------
def weld(P, U):
    keys = {}; V = []; UV = []; F = []
    for t in range(len(P) // 3):
        f = []
        for c in range(3):
            k = tuple(np.round(P[3 * t + c], 2))
            if k not in keys: keys[k] = len(V); V.append(P[3 * t + c]); UV.append(U[3 * t + c])
            f.append(keys[k])
        if len(set(f)) == 3: F.append(f)
    return np.array(V), np.array(UV), np.array(F)

def edge_faces(F):
    E = {}
    for fi, f in enumerate(F):
        for c in range(3): E.setdefault(tuple(sorted((f[c], f[(c + 1) % 3]))), []).append(fi)
    return E

def loop_subdivide(V, UV, F):
    E = edge_faces(F); nV = len(V)
    bnd = set(v for e, fs in E.items() if len(fs) == 1 for v in e)
    nbr = [set() for _ in range(nV)]
    for (a, b) in E: nbr[a].add(b); nbr[b].add(a)
    eidx = {}; NV = list(V); NU = list(UV)
    for (a, b), fs in E.items():
        if len(fs) == 2:
            o = [x for f in fs for x in F[f] if x not in (a, b)]
            p = 3 / 8 * (V[a] + V[b]) + 1 / 8 * (V[o[0]] + V[o[1]])
        else:
            p = (V[a] + V[b]) / 2
        eidx[(a, b)] = len(NV); NV.append(p); NU.append((UV[a] + UV[b]) / 2)
    out = np.array(NV)
    for v in range(nV):
        if v in bnd or not nbr[v]: continue
        n = len(nbr[v]); beta = 3 / 16 if n == 3 else 3 / (8 * n)
        out[v] = (1 - n * beta) * V[v] + beta * sum(V[u] for u in nbr[v])
    NF = []
    for a, b, c in F:
        ab = eidx[tuple(sorted((a, b)))]; bc = eidx[tuple(sorted((b, c)))]; ca = eidx[tuple(sorted((c, a)))]
        NF += [[a, ab, ca], [ab, b, bc], [ca, bc, c], [ab, bc, ca]]
    return out, np.array(NU), np.array(NF)

def boundary_loops(F):
    E = edge_faces(F); nxt = {}
    for f in F:
        for c in range(3):
            a, b = f[c], f[(c + 1) % 3]
            if len(E[tuple(sorted((a, b)))]) == 1: nxt[a] = b
    loops, seen = [], set()
    for s in list(nxt):
        if s in seen: continue
        loop = [s]; seen.add(s)
        while nxt.get(loop[-1]) is not None and nxt[loop[-1]] != s and nxt[loop[-1]] not in seen:
            loop.append(nxt[loop[-1]]); seen.add(loop[-1])
        loops.append(loop)
    return loops

def vnormals(V, F):
    fn = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    N = np.zeros_like(V)
    for c in range(3): np.add.at(N, F[:, c], fn)
    return N / (np.linalg.norm(N, axis=1, keepdims=True) + 1e-12)

def relax(V, F, fixed, iters, lam=0.5):
    nb = [[] for _ in range(len(V))]
    for f in F:
        for c in range(3): nb[f[c]] += [f[(c + 1) % 3], f[(c + 2) % 3]]
    free = np.array([v not in fixed and len(nb[v]) > 0 for v in range(len(V))])
    for _ in range(iters):
        avg = np.array([V[n].mean(0) if n else V[i] for i, n in enumerate(nb)])
        V = np.where(free[:, None], V + lam * (avg - V), V)
    return V

def gauss(d, w): return np.exp(-(np.asarray(d) / w) ** 2)
def smoothstep(a, b, x):
    t = np.clip((np.asarray(x) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

def unindex(V, UV, F, crease=0.8):
    fn = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    fn /= np.linalg.norm(fn, axis=1, keepdims=True) + 1e-12
    N = vnormals(V, F)[F]
    dots = np.einsum('fcd,fd->fc', N, fn)
    N = np.where((dots < crease)[..., None], fn[:, None, :], N)
    return V[F].reshape(-1, 3), N.reshape(-1, 3), UV[F].reshape(-1, 2)

# ---------------- wheels ----------------
def wheel_nodes():
    nodes = {}
    for p in pieces:
        n = p.get('node', '')
        if n.startswith('^') and ('wh' in n.lower() or 'wwl' in n.lower()) and p.get('mesh'):
            nodes.setdefault(n, []).append(p)
    return nodes
WHEEL_NODES = wheel_nodes()

def ext(p):
    P = world(p); return P.max(0) - P.min(0)

def round_xy(e, tol=0.12): return abs(e[0] - e[1]) <= tol * max(e[0], e[1])

def tyre_and_rim(ps):
    """The node's dark plain tyre and its flat textured rim face, when they can be rebuilt round."""
    tyres = [p for p in ps if p.get('texture', -1) < 0 and max(p['color']) < 0.45 and round_xy(ext(p))]
    if not tyres: return None, None
    tyre = max(tyres, key=lambda p: ext(p)[0])
    te = ext(tyre)
    # a textured piece as big as the tyre: its lettered sidewalls (flat faces both sides); the dark piece is the tread
    big = [p for p in ps if p is not tyre and p.get('texture', -1) >= 0 and abs(ext(p)[0] - te[0]) < 0.1 * te[0]]
    if big:
        P3 = world(big[0]).reshape(-1, 3, 3); fn = np.cross(P3[:, 1] - P3[:, 0], P3[:, 2] - P3[:, 0])
        flat = np.abs(fn[:, 2]).sum() / (np.linalg.norm(fn, axis=1).sum() + 1e-9)
        if flat > 0.85: return tyre, ('walls', big[0])   # lettered sidewalls (flat faces both sides)
        return None, None                                 # a textured tread: left as it is
    rims = [p for p in ps if p is not tyre and p.get('texture', -1) >= 0 and round_xy(ext(p)) and ext(p)[2] < 0.45 * ext(p)[0]]
    return tyre, (max(rims, key=lambda p: ext(p)[0]) if rims else None)

def main_wheels():
    """Centre and radius of the four wheels the car normally stands on."""
    out = []
    for n, ps in WHEEL_NODES.items():
        if all(p.get('spare') for p in ps): continue
        P = np.concatenate([world(p) for p in ps]); lo, hi = P.min(0), P.max(0)
        out.append(((lo + hi) / 2, (hi[0] - lo[0] + hi[1] - lo[1]) / 4))
    return out
WHEELS = main_wheels()
ARCH_PTS = np.zeros((0, 3))

def build_tyre(p, rim):
    P = world(p); lo, hi = P.min(0), P.max(0); c = (lo + hi) / 2
    R = (hi[0] - lo[0] + hi[1] - lo[1]) / 4
    if rim is not None:
        RP = world(rim); r_in = (RP.max(0)[0] - RP.min(0)[0]) / 2 * 0.98
    else:
        r_in = R * 0.55
    z0, z1 = lo[2], hi[2]; w = z1 - z0; sh = min(4.0, w * 0.25)
    # cross-section (radius, z) going round the tyre: inner bead -> sidewall -> rounded shoulder -> tread -> back
    prof = [(r_in, z0 + 1.0)]
    for k in range(5):  # shoulder 1
        a = k / 4 * math.pi / 2
        prof.append((R - sh + sh * math.sin(a), z0 + sh - sh * math.cos(a)))
    for k in range(5):  # shoulder 2
        a = k / 4 * math.pi / 2
        prof.append((R - sh + sh * math.cos(a), z1 - sh + sh * math.sin(a)))
    prof.append((r_in, z1 - 1.0))
    SEG = 48; V = []; F = []
    for i in range(SEG):
        a = 2 * math.pi * i / SEG
        for (r, z) in prof:
            V.append([c[0] + r * math.cos(a), c[1] + r * math.sin(a), z])
    m = len(prof)
    for i in range(SEG):
        j = (i + 1) % SEG
        for k in range(m - 1):
            a, b, cc, d = i * m + k, j * m + k, j * m + k + 1, i * m + k + 1
            F += [[a, b, cc], [a, cc, d]]
    V = np.array(V); F = np.array(F)
    # facing out: the tyre's outward normals should point away from the axle
    test = vnormals(V, F)[m * 0 + 6]; radial = V[6] - np.array([c[0], c[1], V[6][2]])
    if test @ radial < 0: F = F[:, ::-1]
    UV = np.zeros((len(V), 2))
    Pn, Nn, Un = unindex(V, UV, F, 0.5)
    set_mesh(p, Pn, Nn, Un)

def build_band(p):
    P = world(p); lo, hi = P.min(0), P.max(0); c = (lo + hi) / 2
    R = (hi[0] - lo[0] + hi[1] - lo[1]) / 4; z0, z1 = lo[2], hi[2]; e = min(1.5, (z1 - z0) * 0.1)
    prof = [(R - e, z0), (R - e * 0.3, z0 + e * 0.3), (R, z0 + e), (R, z1 - e), (R - e * 0.3, z1 - e * 0.3), (R - e, z1)]
    SEG = 48; V = []; F = []
    for i in range(SEG):
        a = 2 * math.pi * i / SEG
        for (r, z) in prof: V.append([c[0] + r * math.cos(a), c[1] + r * math.sin(a), z])
    m = len(prof)
    for i in range(SEG):
        j = (i + 1) % SEG
        for k in range(m - 1):
            a_, b_, cc, d = i * m + k, j * m + k, j * m + k + 1, i * m + k + 1
            F += [[a_, b_, cc], [a_, cc, d]]
    V = np.array(V); F = np.array(F)
    radial = V[2] - np.array([c[0], c[1], V[2][2]])
    if vnormals(V, F)[2] @ radial < 0: F = F[:, ::-1]
    Pn, Nn, Un = unindex(V, np.zeros((len(V), 2)), F, 0.5)
    set_mesh(p, Pn, Nn, Un)

def build_rim(p, tyre_p, split=False):
    if split:   # two flat faces (one each side): rebuild each with its own picture mapping
        P = world(p); U = uvs(p); mid = (P[:, 2].min() + P[:, 2].max()) / 2
        cz = P.reshape(-1, 3, 3)[:, :, 2].mean(1)
        out = []
        for sel in (cz > mid, cz <= mid):
            idx = np.repeat(sel, 3)
            if idx.sum() < 9: continue
            q = dict(p); q['mesh'] = {'pos': (P[idx] - np.array(p['pos'])).ravel().tolist(), 'normal': [0.0] * (idx.sum() * 3),
                                      'uv': U[idx].ravel().tolist()}
            build_rim(q, tyre_p); out.append(q['mesh'])
        p['mesh'] = {k: sum((m[k] for m in out), []) for k in ('pos', 'normal', 'uv')}
        return
    P = world(p); U = uvs(p)
    tyre = world(tyre_p); c2 = (tyre.min(0) + tyre.max(0)) / 2
    # UV is a flat projection of the face: fit u, v = A [x, y, 1]
    X = np.c_[P[:, 0], P[:, 1], np.ones(len(P))]
    A, *_ = np.linalg.lstsq(X, U, rcond=None)
    r = np.hypot(P[:, 0] - c2[0], P[:, 1] - c2[1])
    # radial profile: the face's depth (z) at each distinct radius
    rings = {}
    for ri, zi in zip(np.round(r, 1), P[:, 2]): rings.setdefault(ri, []).append(zi)
    rs = sorted(rings)
    prof = [(ri, float(np.median(rings[ri]))) for ri in rs]
    if prof[0][0] > 0.05: prof.insert(0, (0.0, prof[0][1]))   # a flat face with no centre point: close it
    SEG = 48; V = []; F = []
    for i in range(SEG):
        a = 2 * math.pi * i / SEG
        for (ri, zi) in prof: V.append([c2[0] + ri * math.cos(a), c2[1] + ri * math.sin(a), zi])
    m = len(prof)
    for i in range(SEG):
        j = (i + 1) % SEG
        for k in range(m - 1):
            a, b, cc, d = i * m + k, j * m + k, j * m + k + 1, i * m + k + 1
            if prof[k][0] < 0.05: F.append([a, cc, d])
            else: F += [[a, b, cc], [a, cc, d]]
    V = np.array(V); F = np.array(F)
    outward = 1 if (P[:, 2].mean() - ZC) > 0 else -1
    if vnormals(V, F)[:, 2].mean() * outward < 0: F = F[:, ::-1]
    UV = np.c_[V[:, 0], V[:, 1], np.ones(len(V))] @ A
    Pn, Nn, Un = unindex(V, UV, F, 0.6)
    set_mesh(p, Pn, Nn, Un)

# ---------------- outer panels ----------------
GROUPS = {}   # painted body panels, one surface per node (the node's painted pieces merged)
for p in pieces:
    if p.get('paint') and not p.get('spare') and not p.get('hidden') and p.get('node', '').startswith('$') and p.get('mesh'):
        GROUPS.setdefault(p['node'], []).append(p['name'])
GROUPS = {k: v for k, v in GROUPS.items() if sum(len(byname[n]['mesh']['pos']) // 9 for n in v) >= 2}
remodelled = set(n for g in GROUPS.values() for n in g)

# outline points shared with pieces we don't remodel stay pinned (their displacement fades to 0 near them)
other_pts = np.concatenate([world(p) for p in pieces if p['name'] not in remodelled and not p.get('spare')
                            and p['name'] not in ('model',)])

_tris = np.concatenate([world(p).reshape(-1, 3, 3) for p in pieces if p['name'] not in remodelled and not p.get('spare') and p['name'] != 'model'])
OTHER_SEG = (np.concatenate([_tris[:, 0], _tris[:, 1], _tris[:, 2]]), np.concatenate([_tris[:, 1], _tris[:, 2], _tris[:, 0]]))
def touching(O):
    d = np.full(len(O), 1e9)
    A, Bv = OTHER_SEG
    for k in range(0, len(A), 3000):
        a = A[k:k + 3000]; ab = Bv[k:k + 3000] - a
        t = np.clip(np.einsum('osd,sd->os', O[:, None] - a[None], ab) / (np.einsum('sd,sd->s', ab, ab) + 1e-9), 0, 1)
        q = a[None] + t[..., None] * ab[None]
        d = np.minimum(d, np.linalg.norm(O[:, None] - q, axis=2).min(1))
    return d < 0.6

def pinned_weight(V, outline_ids):
    if not len(outline_ids): return np.ones(len(V))
    O = V[outline_ids]
    # outline points lying on an edge of a non-remodelled piece
    d = np.full(len(O), 1e9)
    A, Bv = OTHER_SEG
    for k in range(0, len(A), 3000):
        a = A[k:k + 3000]; ab = Bv[k:k + 3000] - a
        t = np.clip(np.einsum('osd,sd->os', O[:, None] - a[None], ab) / (np.einsum('sd,sd->s', ab, ab) + 1e-9), 0, 1)
        q = a[None] + t[..., None] * ab[None]
        d = np.minimum(d, np.linalg.norm(O[:, None] - q, axis=2).min(1))
    pins = O[d < 0.6]
    if not len(pins): return np.ones(len(V))
    dist = np.full(len(V), 1e9)
    for k in range(0, len(pins), 500):
        dist = np.minimum(dist, np.linalg.norm(V[:, None] - pins[None, k:k + 500], axis=2).min(1))
    return smoothstep(0.0, 5.0, dist)

def kind_of(node):
    n = node.lower()
    if 'hood' in n: return 'hood'
    if 'trunk' in n or 'tail' in n or 'payload' in n: return 'trunk'
    if 'roof' in n or n in ('$top', '$ftop', '$btop'): return 'roof'
    return 'side'

def sculpt(group, V, N, edge_dist=None):
    """Displacement (vector) for each vertex, in car space; the same rules on every panel so seams line up."""
    x, y, z = V[:, 0], V[:, 1], V[:, 2]
    side = np.sign(z - ZC)
    D = np.zeros_like(V)
    inner = HALFW - 16
    sidew = smoothstep(0.55, 0.85, np.abs(N[:, 2])) * smoothstep(inner - 10, inner, np.abs(z - ZC))  # the car's sides
    topw = smoothstep(0.5, 0.8, N[:, 1])
    along = smoothstep(XMIN + 3, XMIN + 20, x) * (1 - smoothstep(XMAX - 20, XMAX - 3, x))
    out_n = N * np.sign(N[:, 2:3] * side[:, None] + 1e-9)          # surface normal, facing out of the car
    near_arch = np.zeros(len(V))
    for c, R in WHEELS:
        near_arch = np.maximum(near_arch, 1 - smoothstep(R + 4, R + 14, np.hypot(x - c[0], y - c[1])))
    lowest = min(c[1] for c, R in WHEELS) if WHEELS else y.min()
    s_out = np.zeros(len(V))
    if 'bodyline' in CFG:   # a body line the whole length of the car, with a soft shadow under it
        h = CFG['bodyline']
        sidel = smoothstep(0.3, 0.6, np.abs(N[:, 2])) * smoothstep(inner - 10, inner, np.abs(z - ZC))
        s_out += (0.8 * gauss(y - h, 1.6) - 0.4 * gauss(y - (h - 3), 1.9)) * along * sidel
    if CFG.get('rollunder', True) and WHEELS:   # the lower body rolls under
        s_out += -1.2 * (1 - smoothstep(lowest - 3, lowest + 9, y)) * (1 - near_arch) * sidew
    if CFG.get('scoop'):   # 1967 side scoop on the rear quarter, in front of the rear wheel
        sx = (x - 52) / 30; sy = (y - (-3.5)) / 7.5
        cove = np.clip(1 - np.maximum(np.abs(sx - 0.5) * 2, np.abs(sy)), 0, 1)
        cove = np.clip(cove * 4, 0, 1) * smoothstep(0.0, 0.35, sx) * ('fend' in group and 'b' in group[1:3])
        s_out += -1.5 * cove * sidew
    D += out_n * s_out[:, None]
    if CFG.get('lips', True) and len(ARCH_PTS):   # wheel arch lips: only along the panel's own arch edge
        dist = np.full(len(V), 1e9)
        for k0 in range(0, len(ARCH_PTS), 400):
            dist = np.minimum(dist, np.linalg.norm(V[:, None] - ARCH_PTS[None, k0:k0 + 400], axis=2).min(1))
        D += out_n * (sidew * 1.0 * gauss(np.maximum(dist - 1.5, 0), 3.0))[:, None]
    k = kind_of(group)
    W = max(np.abs(z - ZC).max(), 1.0)
    inset = smoothstep(0.0, 14.0, edge_dist) if edge_dist is not None else 1.0   # tops rise away from every edge
    if k == 'hood':
        xmin, xmax = x.min(), x.max()
        front_lo = xmin if abs(xmin - XMIN) < abs(xmax - XMAX) else xmax   # the hood edge at the car's end
        up = 1.4 * np.clip(1 - ((z - ZC) / W) ** 2, 0, 1) * smoothstep(0, 8, np.abs(x - front_lo))
        up *= inset
        up += -0.8 * gauss(x - front_lo, 4.5)
        if CFG.get('louvers'):
            up += 0.45 * gauss(z - ZC, 2.5) * smoothstep(xmin, xmin + 10, x)
            for sgn in (-1, 1):   # twin louver pods by the windscreen, 4 slats each
                cx, cz, hx, hz = xmax - 16, ZC + sgn * 15, 9, 3.2
                ins = np.clip(1 - np.maximum(np.abs(x - cx) / hx, np.abs(z - cz) / hz), 0, 1)
                pod = np.clip(ins * 5, 0, 1)
                slat = (np.abs(((x - cx + hx) / (2 * hx) * 5) % 1 - 0.5) < 0.17) & (np.abs(x - cx) < hx * 0.8)
                up += -1.3 * pod * (1 - 0.85 * slat)
        D[:, 1] += up * topw
    elif k == 'trunk':
        xmin, xmax = x.min(), x.max()
        up = 0.9 * np.clip(1 - ((z - ZC) / W) ** 2, 0, 1)
        up *= inset
        if CFG.get('trunk_lip'): up += 0.9 * smoothstep(xmax - 10, xmax, x)
        D[:, 1] += up * topw
    elif k == 'roof':
        D[:, 1] += 1.2 * np.clip(1 - ((z - ZC) / W) ** 2, 0, 1) * topw * inset
    return D

# one shared normal per corner position over every remodelled panel, so curved seams between them line up
def _gnorm():
    G = {}
    for n in remodelled:
        P = world(byname[n]); P3 = P.reshape(-1, 3, 3)
        fn = np.cross(P3[:, 1] - P3[:, 0], P3[:, 2] - P3[:, 0])
        for t in range(len(P3)):
            for c in range(3):
                k = tuple(np.round(P3[t, c], 2)); G[k] = G.get(k, 0) + fn[t]
    return G
GNORM = _gnorm()
OTHER_KEYS = set(tuple(np.round(q, 2)) for q in other_pts)

def tessellate(P, U, L, alpha=0.55, crease_keys=frozenset()):
    pts = [(i, j) for i in range(L + 1) for j in range(L + 1 - i)]
    idx = {q: k for k, q in enumerate(pts)}
    B = np.array([[(L - i - j) / L, i / L, j / L] for i, j in pts])
    sub = []
    for i in range(L):
        for j in range(L - i):
            sub.append((idx[(i, j)], idx[(i + 1, j)], idx[(i, j + 1)]))
            if i + j < L - 1: sub.append((idx[(i + 1, j)], idx[(i + 1, j + 1)], idx[(i, j + 1)]))
    sub = np.array(sub)
    T = len(P) // 3; P3 = P.reshape(T, 3, 3); U3 = U.reshape(T, 3, 2)
    N3 = np.zeros_like(P3); W = np.ones((T, 3))
    for t in range(T):
        for c in range(3):
            k = tuple(np.round(P3[t, c], 2)); g = GNORM[k]; N3[t, c] = g / (np.linalg.norm(g) + 1e-12)
            if k in OTHER_KEYS or k in crease_keys: W[t, c] = 0.0   # meets a piece we don't rebuild, or a sharp crease: straight
    flat = np.einsum('sk,tkd->tsd', B, P3)
    proj = np.zeros_like(flat)
    for c in range(3):
        d = np.einsum('tsd,td->ts', flat - P3[:, None, c], N3[:, c])
        proj += B[None, :, c, None] * (flat - W[:, None, c, None] * d[..., None] * N3[:, None, c])
    Pn = (1 - alpha) * flat + alpha * proj
    Un = np.einsum('sk,tkd->tsd', B, U3)
    tri = (sub[None] + (np.arange(T) * len(pts))[:, None, None]).reshape(-1, 3)
    return weld_indexed(Pn.reshape(-1, 3), Un.reshape(-1, 2), tri)

def weld_indexed(V, UV, F):
    keys = {}; remap = np.zeros(len(V), int); NV = []; NU = []
    for i, q in enumerate(V):
        k = tuple(np.round(q, 2))
        if k not in keys: keys[k] = len(NV); NV.append(q); NU.append(UV[i])
        remap[i] = keys[k]
    F = remap[F]; F = F[(F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])]
    return np.array(NV), np.array(NU), F

def crease_segments(P):
    """Edges of the original panel where its faces meet at a sharp angle (kept sharp: trucks, boxy cars)."""
    V, UV, F = weld(P, np.zeros((len(P), 2)))
    fn = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); fn /= np.linalg.norm(fn, axis=1, keepdims=True) + 1e-12
    E = edge_faces(F); segs = []; keys = set()
    lim = math.cos(math.radians(CFG.get('crease', 35)))
    for (a, b), fs in E.items():
        if len(fs) == 2 and fn[fs[0]] @ fn[fs[1]] < lim:
            segs.append((V[a], V[b])); keys.add(tuple(np.round(V[a], 2))); keys.add(tuple(np.round(V[b], 2)))
    return segs, keys

TARGET_EDGE = 2.2
SPARE_PASS = False   # spare panels: no extra-dense louvered hood (they are bought parts, kept lighter)
SPARE_CAP = 10
CAP = 14
CLAMP = CFG.get('clamp', 2.0)
def remodel_group(names):
    P = np.concatenate([world(byname[n]) for n in names]); U = np.concatenate([uvs(byname[n]) for n in names])
    P3 = P.reshape(-1, 3, 3)
    longest = np.max(np.linalg.norm(P3 - np.roll(P3, 1, axis=1), axis=2))
    hoodish = CFG.get('louvers') and kind_of(names[0]) == 'hood' and not SPARE_PASS
    L = int(np.clip(math.ceil(longest / (1.4 if hoodish else TARGET_EDGE)), 2, 24 if hoodish else SPARE_CAP if SPARE_PASS else CAP))
    # long thin triangles don't need L everywhere; one L per panel keeps it simple and seam-safe
    segs, ckeys = crease_segments(P)
    V, UV, F = tessellate(P, U, min(L, 40), crease_keys=ckeys)
    on_crease = np.zeros(len(V), bool)
    for a, b in segs:
        ab = b - a; t = np.clip((V - a) @ ab / (ab @ ab + 1e-12), 0, 1)
        on_crease |= np.linalg.norm(V - (a + t[:, None] * ab), axis=1) < 0.05
    loops = boundary_loops(F); outline = sorted(set(v for l in loops for v in l))
    # round wheel arch: outline points near a wheel go onto a circle around it
    import os
    global ARCH_PTS
    ARCH_PTS = np.zeros((0, 3))
    for c, R in (WHEELS if os.environ.get('NOARCH') != '1' and CFG.get('arch', True) else []):
        if np.sign(V[:, 2].mean() - ZC) != np.sign(c[2] - ZC): continue
        rel = V[outline][:, :2] - c[:2]; r = np.linalg.norm(rel, axis=1)
        sel = (r < R + 12) & (V[outline][:, 1] < c[1] + R + 10)
        if sel.sum() >= 3:
            Ra = np.median(r[sel])
            ids = np.array(outline)[sel]
            V[ids, 0] = c[0] + rel[sel, 0] / r[sel] * Ra; V[ids, 1] = c[1] + rel[sel, 1] / r[sel] * Ra
            if sel.sum() >= 8 and Ra < R + 14: ARCH_PTS = np.vstack([ARCH_PTS, V[ids]])   # an open arch, not a skirt
    N = vnormals(V, F)
    import os
    it = int(os.environ.get('TAUBIN', '60'))
    if it:   # non-shrinking smoothing: irons out the old facets, outline stays put
        nb = [[] for _ in range(len(V))]
        for f in F:
            for c in range(3): nb[f[c]] += [f[(c + 1) % 3], f[(c + 2) % 3]]
        nb = [list(set(n)) for n in nb]
        fixed = on_crease.copy(); fixed[outline] = True
        V0 = V.copy()
        for _ in range(it):
            for lam in ((0.5,) if os.environ.get('PLAIN', '1') == '1' else (0.5, -0.53)):
                avg = np.array([V[n].mean(0) if n else V[i] for i, n in enumerate(nb)])
                V = np.where(fixed[:, None], V, V + lam * (avg - V))
        mv = V - V0; ln = np.linalg.norm(mv, axis=1, keepdims=True)
        V = V0 + mv * np.minimum(1.0, CLAMP / (ln + 1e-9))     # irons facets, never flattens a bulge away
        N = vnormals(V, F)
    w = pinned_weight(V, outline) if os.environ.get('NOPIN') != '1' else np.ones(len(V))
    if os.environ.get('NOSCULPT') == '1': w = w * 0
    O = V[outline]; ed = np.full(len(V), 1e9)
    for k0 in range(0, len(O), 400): ed = np.minimum(ed, np.linalg.norm(V[:, None] - O[None, k0:k0 + 400], axis=2).min(1))
    V = V + sculpt(names[0], V, N, ed) * w[:, None]
    # turned-in edges, except along outlines that meet another panel we rebuilt (doors, quarters, fenders)
    N = vnormals(V, F); cen = V.mean(0)
    NV = list(V); NU = list(UV); NF = list(F)
    touch = dict(zip(outline, touching(V[outline]))) if len(outline) else {}
    for loop in loops:
        base = len(NV)
        for v in loop:
            to_c = cen - V[v]; to_c -= N[v] * (to_c @ N[v]); to_c /= np.linalg.norm(to_c) + 1e-9
            NV.append(V[v] - N[v] * 1.6 + to_c * 0.6); NU.append(UV[v])
        for i in range(len(loop)):
            a, b = loop[i], loop[(i + 1) % len(loop)]
            if touch.get(a) and touch.get(b): continue   # meets glass, trim or a part we keep: no turned-in edge
            NF += [[b, a, base + i], [b, base + i, base + (i + 1) % len(loop)]]
    V, UV, F = np.array(NV), np.array(NU), np.array(NF)
    Pn, Nn, Un = unindex(V, UV, F, 0.8)
    main = byname[names[0]]
    set_mesh(main, Pn, Nn, Un); main['detail'] = 0
    for n in names[1:]: byname[n]['hidden'] = True
    return len(F)

total = 0
for gname, names in GROUPS.items():
    t = remodel_group(names); total += t
    print(f'{gname}: {t} triangles')
rebuilt = set()
for n, ps in WHEEL_NODES.items():
    tyre, rim = tyre_and_rim(ps)
    if tyre is None: print(f'{n}: wheel kept (not a plain round tyre)'); continue
    if isinstance(rim, tuple):   # tread band + lettered sidewalls
        build_band(tyre); build_rim(rim[1], tyre, split=True); rebuilt.update((tyre['name'], rim[1]['name']))
        continue
    build_tyre(tyre, rim); rebuilt.add(tyre['name'])
    if rim is not None: build_rim(rim, tyre); rebuilt.add(rim['name'])
# spare body panels (custom hoods, roofs, wings...): rebuilt like the closed panels; a spare that is an exact copy
# of a closed node (tinted-glass doors and windows) takes that node's rebuilt pieces as they are
SPARE_PASS = True
SPARE_GROUPS = {}
for p in pieces:
    if p.get('paint') and p.get('spare') and not p.get('hidden') and p.get('node', '').startswith('$') and p.get('mesh') \
            and p.get('node') not in COPY_OF:
        SPARE_GROUPS.setdefault(p['node'], []).append(p['name'])
SPARE_GROUPS = {k: v for k, v in SPARE_GROUPS.items() if sum(len(byname[n]['mesh']['pos']) // 9 for n in v) >= 2}
for gname, names in SPARE_GROUPS.items():
    for n in names:   # their own corner normals where the closed car has none
        P3 = world(byname[n]).reshape(-1, 3, 3); fn = np.cross(P3[:, 1] - P3[:, 0], P3[:, 2] - P3[:, 0])
        own = {}
        for t in range(len(P3)):
            for c in range(3):
                k = tuple(np.round(P3[t, c], 2)); own[k] = own.get(k, 0) + fn[t]
        for k, v in own.items(): GNORM.setdefault(k, v)
    t = remodel_group(names); total += t; remodelled.update(names)
    print(f'{gname} (spare): {t} triangles')

# everything else (engine, running gear, interior, glass, trim, spares, the photo model): smoothed where round,
# crisp at real creases, per node (smooth_parts.py)
sys.path.insert(0, _os.path.dirname(_os.path.abspath(__file__)))
import smooth_parts
# plain engine and running-gear nodes become parts-library parts (library_parts.py); they skip the smoothing
LIBNODES = set()
if CFG.get('parts_library', True) and _os.environ.get('GH_PARTS_LIBRARY', '1') != '0':
    import library_parts
    LIBNODES = library_parts.apply(doc, CAR)   # spare nodes (and so their copies) are never replaced
    print('library parts:', ' '.join(sorted(LIBNODES)))
rest = {}
for p in pieces:
    if p.get('_lib'): continue
    if p['name'] in remodelled or p['name'] in rebuilt or p.get('hidden') or not p.get('mesh'): continue
    if p.get('node') in COPY_OF: continue
    rest.setdefault(p.get('node', ''), []).append(p)
if CFG.get('smooth_rest', True):
    for node, ps in rest.items():
        P = np.concatenate([world(p).reshape(-1, 3, 3) for p in ps]); U = np.concatenate([uvs(p).reshape(-1, 3, 2) for p in ps])
        owner = np.concatenate([np.full(len(world(p)) // 3, i) for i, p in enumerate(ps)])
        style = smooth_parts.node_style(node)
        P2, N2, U2, SRC = smooth_parts.smooth_surface(P, U, style, tol=CFG.get('tol', smooth_parts.TOL))
        for i, p in enumerate(ps):
            sel = owner[SRC] == i
            if not sel.any(): continue   # only degenerate triangles: leave the piece as it was
            set_mesh(p, P2[sel].reshape(-1, 3), N2[sel].reshape(-1, 3), U2[sel].reshape(-1, 2)); p['detail'] = 0
        print(f'{node}: {len(P)} -> {len(P2)} triangles')
else:
    for ps in rest.values():
        for p in ps: p['detail'] = CFG.get('detail_rest', 0)
for n, m in COPY_OF.items():   # exact copies take the closed node's result
    for a, b in zip(_nodes[n], _nodes[m]):
        a['mesh'] = {'pos': (world(b) - np.array(a['pos'], float)).ravel().round(4).tolist(),
                     'normal': list(b['mesh']['normal']), 'uv': list(b['mesh']['uv'])}
        a['hidden'] = b.get('hidden', False); a['detail'] = b.get('detail', 0)
    print(f'{n}: copy of {m}')
doc['name'] = (CAR or 'Car') + ' remodel'
json.dump(doc, open(dst, 'w'))
print('remodelled panels:', total, 'triangles')
