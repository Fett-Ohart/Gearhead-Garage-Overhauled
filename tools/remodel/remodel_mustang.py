"""Mustang pilot remodel (option C) on a Model Creator remodel file.
In:  model file from `gh_remodel export` (one 'Original' mesh piece per draw part, car space = piece mesh + pos)
Out: the same model with the outer panels rebuilt dense and sculpted, round tyres and rims, and Model Creator
     detail 2 on the rest. Node names, parts, colours, paint flags, pivots and spin axes are untouched, so
     write_remodel keeps every part, rule and bolt.
Usage: python3 -I remodel_mustang.py <in.json> <out.json>"""
import json, math, sys
import numpy as np

src, dst = sys.argv[1], sys.argv[2]
doc = json.load(open(src))
pieces = doc['pieces']
byname = {p['name']: p for p in pieces}
ZC = -3.977          # the car's middle (left side is -z)

def world(p):
    return np.array(p['mesh']['pos'], float).reshape(-1, 3) + np.array(p['pos'], float)
def uvs(p): return np.array(p['mesh']['uv'], float).reshape(-1, 2)
def set_mesh(p, P, N, U):
    c = np.array(p['pos'], float)
    p['mesh'] = {'pos': (P - c).ravel().round(4).tolist(), 'normal': N.ravel().round(4).tolist(), 'uv': U.ravel().round(5).tolist()}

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
def wheel_info(name):
    P = world(byname[name + ' 2'])           # tyre
    lo, hi = P.min(0), P.max(0); c = (lo + hi) / 2
    return c, (hi[0] - lo[0]) / 2, lo[2], hi[2]

WHEELS = {'fl': wheel_info('flwheel'), 'fr': wheel_info('frwheel'), 'bl': wheel_info('blwheel'), 'br': wheel_info('brwheel')}
ARCH = {'flfender&': 'fl', 'frfender&': 'fr', 'blfender&': 'bl', 'brfender&': 'br'}

def build_tyre(name):
    p = byname[name + ' 2']; rim = byname[name]
    P = world(p); lo, hi = P.min(0), P.max(0); c = (lo + hi) / 2
    R = (hi[0] - lo[0] + hi[1] - lo[1]) / 4
    RP = world(rim); r_in = (RP.max(0)[0] - RP.min(0)[0]) / 2 * 0.98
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

def build_rim(name):
    p = byname[name]; P = world(p); U = uvs(p)
    tyre = world(byname[name + ' 2']); c2 = (tyre.min(0) + tyre.max(0)) / 2
    # UV is a flat projection of the face: fit u, v = A [x, y, 1]
    X = np.c_[P[:, 0], P[:, 1], np.ones(len(P))]
    A, *_ = np.linalg.lstsq(X, U, rcond=None)
    r = np.hypot(P[:, 0] - c2[0], P[:, 1] - c2[1])
    # radial profile: the face's depth (z) at each distinct radius
    rings = {}
    for ri, zi in zip(np.round(r, 1), P[:, 2]): rings.setdefault(ri, []).append(zi)
    rs = sorted(rings)
    prof = [(ri, float(np.median(rings[ri]))) for ri in rs]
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
GROUPS = {   # node pieces merged into one surface (the others are then left out)
    'hood': ['hood'], 'flfender&': ['flfender&'], 'frfender&': ['frfender&'],
    'ldoor&': ['ldoor&', 'ldoor& 3'], 'rdoor&': ['rdoor&', 'rdoor& 3'],
    'blfender&': ['blfender&'], 'brfender&': ['brfender&'], 'trunk': ['trunk'],
    'cabroof 3': ['cabroof 2', 'cabroof 3'], 'cabroof 5': ['cabroof 4', 'cabroof 5'],
}
remodelled = set(n for g in GROUPS.values() for n in g)

# outline points shared with pieces we don't remodel stay pinned (their displacement fades to 0 near them)
other_pts = np.concatenate([world(p) for p in pieces if p['name'] not in remodelled and not p.get('spare')
                            and p['name'] not in ('model',)])

_tris = np.concatenate([world(p).reshape(-1, 3, 3) for p in pieces if p['name'] not in remodelled and not p.get('spare') and p['name'] != 'model'])
OTHER_SEG = (np.concatenate([_tris[:, 0], _tris[:, 1], _tris[:, 2]]), np.concatenate([_tris[:, 1], _tris[:, 2], _tris[:, 0]]))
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

def sculpt(group, V, N):
    """Displacement (vector) for each vertex, in car space; the same rules on every panel so seams line up."""
    x, y, z = V[:, 0], V[:, 1], V[:, 2]
    side = np.sign(z - ZC)
    D = np.zeros_like(V)
    sidew = smoothstep(0.55, 0.85, np.abs(N[:, 2])) * smoothstep(40.0, 50.0, np.abs(z - ZC))  # sides (smoothed surface)
    topw = np.ones(len(V))                                    # tops: hood, roof and trunk rules only
    along = smoothstep(-142, -125, x) * (1 - smoothstep(158, 172, x))
    # body line the whole length of the car, with a soft shadow under it
    bl = 0.8 * gauss(y - 12.0, 1.6) - 0.4 * gauss(y - 9.0, 1.9)
    # lower body rolls under
    roll = -1.2 * (1 - smoothstep(-24, -12, y))
    # 1967 side scoop on the rear quarter, in front of the rear wheel: a cove that opens towards the front
    sx = (x - 52) / 30; sy = (y - (-3.5)) / 7.5
    cove = np.clip(1 - np.maximum(np.abs(sx - 0.5) * 2, np.abs(sy)), 0, 1)
    cove = np.clip(cove * 4, 0, 1) * smoothstep(0.0, 0.35, sx) * (group in ('blfender&', 'brfender&'))
    near_arch = np.zeros(len(V))
    for key in ('fl', 'fr', 'bl', 'br'):
        c, R, z0, z1 = WHEELS[key]
        near_arch = np.maximum(near_arch, 1 - smoothstep(R + 4, R + 14, np.hypot(x - c[0], y - c[1])))
    sidel = smoothstep(0.3, 0.6, np.abs(N[:, 2])) * smoothstep(40.0, 50.0, np.abs(z - ZC))
    s_out = bl * along * sidel + (roll * (1 - near_arch) - 1.5 * cove) * sidew
    out_n = N * np.sign(N[:, 2:3] * side[:, None] + 1e-9)          # surface normal, facing out of the car
    D += out_n * s_out[:, None]
    # wheel arch lips
    for key in ('fl', 'fr', 'bl', 'br'):
        c, R, z0, z1 = WHEELS[key]
        if np.sign(c[2] - ZC) == 0: continue
        near = (np.sign(z - ZC) == np.sign(c[2] - ZC))
        rr = np.hypot(x - c[0], y - c[1])
        D += out_n * (near * sidew * 1.0 * gauss(rr - (R + 4.5), 3.6) * (1 - smoothstep(c[1] + R - 2, c[1] + R + 4, y)))[:, None]
    # tops: crowned hood, roof and trunk
    if group == 'hood':
        xmin, xmax = x.min(), x.max(); W = 44
        up = 1.6 * (1 - ((z - ZC) / W) ** 2) * smoothstep(xmin, xmin + 8, x)
        up += 0.45 * gauss(z - ZC, 2.5) * smoothstep(xmin, xmin + 10, x)
        up += -1.4 * gauss(x - xmin, 4.5)
        for sgn in (-1, 1):   # twin louver pods by the windscreen, 4 slats each
            cx, cz, hx, hz = xmax - 16, ZC + sgn * 15, 9, 3.2
            ins = np.clip(1 - np.maximum(np.abs(x - cx) / hx, np.abs(z - cz) / hz), 0, 1)
            pod = np.clip(ins * 5, 0, 1)
            slat = (np.abs(((x - cx + hx) / (2 * hx) * 5) % 1 - 0.5) < 0.17) & (np.abs(x - cx) < hx * 0.8)
            up += -1.3 * pod * (1 - 0.85 * slat)
        D[:, 1] += up * topw
    elif group == 'trunk':
        xmin, xmax = x.min(), x.max()
        D[:, 1] += (1.0 * (1 - ((z - ZC) / 50) ** 2) + 0.9 * smoothstep(xmax - 10, xmax, x)) * topw
    elif group.startswith('cabroof'):
        D[:, 1] += 1.4 * np.clip(1 - ((z - ZC) / 52) ** 2, 0, 1) * topw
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

def tessellate(P, U, L, alpha=0.55):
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
            if k in OTHER_KEYS: W[t, c] = 0.0          # meets a piece we don't rebuild: keep that edge straight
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

TARGET_EDGE = 2.2
CAP = 14
def remodel_group(names):
    P = np.concatenate([world(byname[n]) for n in names]); U = np.concatenate([uvs(byname[n]) for n in names])
    P3 = P.reshape(-1, 3, 3)
    longest = np.max(np.linalg.norm(P3 - np.roll(P3, 1, axis=1), axis=2))
    L = int(np.clip(math.ceil(longest / (1.4 if names[0] == 'hood' else TARGET_EDGE)), 2, 24 if names[0] == 'hood' else CAP))
    # long thin triangles don't need L everywhere; one L per panel keeps it simple and seam-safe
    V, UV, F = tessellate(P, U, min(L, 40))
    loops = boundary_loops(F); outline = sorted(set(v for l in loops for v in l))
    # round wheel arch: outline points near a wheel go onto a circle around it
    g = names[0] if names[0] in ARCH else None
    for key in ([ARCH[g]] if g else []):
        c, R, z0, z1 = WHEELS[key]
        rel = V[outline][:, :2] - c[:2]; r = np.linalg.norm(rel, axis=1)
        sel = (r < R + 12) & (V[outline][:, 1] < c[1] + R + 10)
        if sel.any():
            Ra = np.median(r[sel])
            ids = np.array(outline)[sel]
            V[ids, 0] = c[0] + rel[sel, 0] / r[sel] * Ra; V[ids, 1] = c[1] + rel[sel, 1] / r[sel] * Ra
    N = vnormals(V, F)
    import os
    it = int(os.environ.get('TAUBIN', '60'))
    if it:   # non-shrinking smoothing: irons out the old facets, outline stays put
        nb = [[] for _ in range(len(V))]
        for f in F:
            for c in range(3): nb[f[c]] += [f[(c + 1) % 3], f[(c + 2) % 3]]
        nb = [list(set(n)) for n in nb]
        fixed = np.zeros(len(V), bool); fixed[outline] = True
        for _ in range(it):
            for lam in ((0.5,) if os.environ.get('PLAIN', '1') == '1' else (0.5, -0.53)):
                avg = np.array([V[n].mean(0) if n else V[i] for i, n in enumerate(nb)])
                V = np.where(fixed[:, None], V, V + lam * (avg - V))
        N = vnormals(V, F)
    w = pinned_weight(V, outline) if os.environ.get('NOPIN') != '1' else np.ones(len(V))
    if os.environ.get('NOSCULPT') == '1': w = w * 0
    V = V + sculpt(names[0], V, N) * w[:, None]
    # turned-in edges, except along outlines that meet another panel we rebuilt (doors, quarters, fenders)
    N = vnormals(V, F); cen = V.mean(0)
    NV = list(V); NU = list(UV); NF = list(F)
    for loop in loops:
        base = len(NV)
        for v in loop:
            to_c = cen - V[v]; to_c -= N[v] * (to_c @ N[v]); to_c /= np.linalg.norm(to_c) + 1e-9
            NV.append(V[v] - N[v] * 1.6 + to_c * 0.6); NU.append(UV[v])
        for i in range(len(loop)):
            a, b = loop[i], loop[(i + 1) % len(loop)]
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
for w in ('flwheel', 'frwheel', 'blwheel', 'brwheel', 'flwheelS', 'frwheelS', 'blwheelS', 'brwheelS'):
    if w in byname and w + ' 2' in byname:
        build_tyre(w); build_rim(w)
# everything else: Model Creator detail 2 (engine bits 1), outlines and creases stay straight
for p in pieces:
    if p['name'] in remodelled or p.get('hidden') or p['name'].rstrip(' 2').endswith('wheel') or 'wheelS' in p['name']:
        continue
    if p['name'] == 'model': continue
    p['detail'] = 0 if p['node'].startswith('#') else 1
doc['name'] = 'Mustang remodel'
json.dump(doc, open(dst, 'w'))
print('remodelled panels:', total, 'triangles')
