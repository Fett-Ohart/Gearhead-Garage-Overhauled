"""Enhanced look for every other original piece (engine, running gear, interior, spares, the photo model).
Used by remodel_car.py; numpy only.

Per node, the node's pieces are welded into one surface (UVs stay per corner, so texture seams are kept) and
tessellated with curved (Phong-style) triangles:
  * an edge whose faces meet at under CREASE degrees (or a long side edge of a thin round part, up to ROUND
    degrees) is smooth: it bends along the corner normals and is shaded smooth;
  * any other edge is a crease: shaded sharp, and kept straight, except where a crease line runs on through a
    vertex (the rim of a round part's end cap), where it is bent along the line (a round rim instead of a polygon);
  * open edges and edges shared by more than two faces stay straight, so every seam with other pieces stays closed.
Original vertices never move; every new point lies inside its own original triangle's curved patch. The patch of a
triangle is p(u) = sum u_i P_i + alpha * sum_edges u_i u_j E_ij, where E_ij depends only on the edge's two ends,
so neighbouring triangles always meet exactly. Each connected surface gets one split level L (L*L triangles per
original one), from how far its edges bend."""
import math
import numpy as np

ALPHA = 0.75          # Phong tessellation shape factor
CREASE = 50.0         # degrees: sharper is a crease
ROUND = 100.0         # degrees: thin round parts (hoses, shocks, pipes) smooth up to this on their long sides
DEVMAX = 0.7         # most an edge may bow out (car units): parts, wires and bolts placed on the old faces stay on top
DEVMAX_ROUND = 2.0   # ... except round parts (polygon rings and their rims), which need it to come out round
TOL = 0.05            # chord error allowed (car units) when picking the split level
LMAX = 3
TURN = 75.0          # degrees: a crease line bending less than this at a vertex runs on through it (round rims)

ROUND_WORDS = ('hose', 'pipe', 'muf', 'exh', 'shock', 'shk', 'strut', 'tank', 'filter', 'nitro', 'steer', 'tube',
               'cable', 'wire', 'bar', 'coil', 'spring', 'alt', 'start', 'dist', 'crank', 'flyw', 'fly', 'cyl',
               'axle', 'train', 'susp', 'header', 'roll', 'frame', 'spots', 'light', 'horn', 'boost', 'blow', 'stinger',
               'max', 'cov', 'dice', 'hat', 'gogg', 'heart', 'elf', 'man', 'model', 'trans', 'fan', 'carb', 'tc')
SOFT_WORDS = ('seat', 'cock', 'heart', 'hat', 'elf', 'man', 'model', 'dice', 'gogg', 'sled', 'para', 'pit')


def node_style(node):
    """(crease, round limit, long-side ratio needed for round, alpha) for a node."""
    n = node.lower().lstrip('$#^').rstrip('&')
    if n == 'model':
        return 85.0, 100.0, 1.2, 0.75      # the Model in Photo figure: organic, smooth all over
    if 'filter' in n or 'cleaner' in n:
        return 95.0, 100.0, 1.8, ALPHA     # air cleaners: a domed lid with a rolled edge
    if any(w in n for w in SOFT_WORDS):
        return 62.0, 100.0, 1.2, 0.75      # soft things (seats, figures): rounded all over, real corners stay
    if any(w in n for w in ROUND_WORDS):
        return CREASE, ROUND, 1.8, ALPHA
    return CREASE, ROUND, 3.0, ALPHA


class UF:
    def __init__(self, n): self.p = list(range(n))
    def find(self, a):
        p = self.p
        while p[a] != a:
            p[a] = p[p[a]]; a = p[a]
        return a
    def union(self, a, b):
        a, b = self.find(a), self.find(b)
        if a != b: self.p[b] = a


def upgrade_rings(V, F, fn, area, E, kind, crease_deg, round_deg):
    """Polygon rings (a 6-sided alternator, an 8-sided filter, half a pipe): flat facets in a row, each bent the same
    way by about the same angle around one axis. Their creases are made smooth so the part comes out round."""
    T = len(F)
    fuf = UF(T)
    cos_flat = math.cos(math.radians(3))
    for e, fs in E.items():
        if len(fs) == 2 and kind[e] != 'b' and fn[fs[0][0]] @ fn[fs[1][0]] >= cos_flat: fuf.union(fs[0][0], fs[1][0])
    fac = np.array([fuf.find(t) for t in range(T)])
    fnorm = {}
    for t in range(T): fnorm[fac[t]] = fnorm.get(fac[t], 0) + fn[t] * area[t]
    fnorm = {k: v / (np.linalg.norm(v) + 1e-12) for k, v in fnorm.items()}
    # facet pairs joined by crease edges: their shared edges
    pair = {}
    for e, fs in E.items():
        if kind[e] != 'c': continue
        A, B = fac[fs[0][0]], fac[fs[1][0]]
        if A == B: continue
        pair.setdefault((A, B), []).append(e); pair.setdefault((B, A), []).append(e)
    nbrs = {}
    for (A, B) in pair: nbrs.setdefault(A, []).append(B)
    def info(A, B):
        es = pair[(A, B)]
        d = sum((V[e[1]] - V[e[0]]) * (1 if (V[e[1]] - V[e[0]]) @ (V[es[0][1]] - V[es[0][0]]) >= 0 else -1) for e in es)
        d = d / (np.linalg.norm(d) + 1e-12)
        ang = math.degrees(math.acos(float(np.clip(fnorm[A] @ fnorm[B], -1, 1))))
        return d, ang
    lo, hi = crease_deg, round_deg
    done = set()
    for (A, B) in list(pair):
        if (A, B) in done: continue
        d0, a0 = info(A, B)
        if not (lo <= a0 <= hi): continue
        turn0 = np.cross(fnorm[A], fnorm[B]) @ d0     # which way the row bends round d0
        chain = [A, B]; closed = False
        for direction in (0, 1):
            prev, cur, d = (chain[-2], chain[-1], d0) if direction == 0 else (chain[1], chain[0], d0)
            sgn = 1 if direction == 0 else -1
            for _ in range(24):
                best, bd = None, None
                for C in nbrs.get(cur, []):
                    if C == prev: continue
                    dc, ac = info(cur, C)
                    if abs(ac - a0) > 18: continue
                    if dc @ d < 0: dc = -dc
                    if dc @ d < 0.8: continue
                    tc = np.cross(fnorm[cur], fnorm[C]) @ dc
                    if np.sign(tc) != np.sign(turn0) * sgn: continue
                    if best is None or dc @ d > bd @ d: best, bd = C, dc
                if best is None: break
                if best == (chain[0] if direction == 0 else chain[-1]): closed = True; break
                if best in chain: break
                if direction == 0: chain.append(best)
                else: chain.insert(0, best)
                prev, cur, d = cur, best, bd
            if closed: break
        n = len(chain)
        ok = (closed and n >= 5) or (not closed and n >= 5)
        if not ok: continue
        ring = chain + ([chain[0]] if closed else [])
        for X, Y in zip(ring, ring[1:]):
            done.add((X, Y)); done.add((Y, X))
            for e in pair.get((X, Y), []): kind[e] = 'r'


def unit(v):
    return v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)


def smooth_surface(P, U, style, tol=TOL, lmax=LMAX):
    """P (T,3,3) world triangles, U (T,3,2) their UVs -> (P', N', U', src) new triangles and the source triangle of each."""
    crease_deg, round_deg, ratio_need, alpha = style
    T = len(P)
    keys = {}
    F = np.zeros((T, 3), int)
    for t in range(T):
        for c in range(3):
            k = (round(float(P[t, c, 0]), 2), round(float(P[t, c, 1]), 2), round(float(P[t, c, 2]), 2))
            F[t, c] = keys.setdefault(k, len(keys))
    V = np.zeros((len(keys), 3))   # exact original positions (first corner using each vertex)
    first = {}
    for t in range(T):
        for c in range(3): first.setdefault(F[t, c], (t, c))
    for i, (t, c) in first.items(): V[i] = P[t, c]
    good = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])
    fn_raw = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    area = np.linalg.norm(fn_raw, axis=1) / 2
    good &= area > 1e-6
    fn = unit(fn_raw)

    # edges: key (a, b) sorted -> list of (face, corner c where the edge is c -> c+1)
    E = {}
    for t in np.nonzero(good)[0]:
        for c in range(3):
            a, b = F[t, c], F[t, (c + 1) % 3]
            E.setdefault((min(a, b), max(a, b)), []).append((t, c))
    kind = {}   # 's' smooth, 'c' crease, 'b' open / non-manifold
    cos_c, cos_r = math.cos(math.radians(crease_deg)), math.cos(math.radians(round_deg))
    for e, fs in E.items():
        if len(fs) != 2: kind[e] = 'b'; continue
        (f, c), (g, d) = fs
        if F[f, c] == F[g, d]: kind[e] = 'b'; continue           # wound the same way: a fold, keep straight
        dot = float(fn[f] @ fn[g])
        if dot >= cos_c: kind[e] = 's'; continue
        if dot >= cos_r:
            L2 = float(np.sum((V[e[0]] - V[e[1]]) ** 2))
            r = min(L2 / (2 * area[f]), L2 / (2 * area[g]))        # edge length over the face's height across it
            if r >= ratio_need: kind[e] = 's'; continue
        kind[e] = 'c'

    upgrade_rings(V, F, fn, area, E, kind, crease_deg, round_deg)

    # smoothing groups: corners (face, corner) joined across smooth edges
    uf = UF(T * 3)
    for e, fs in E.items():
        if kind[e] not in ('s', 'r'): continue
        (f, c), (g, d) = fs
        # f: a=F[f,c], b=F[f,c+1]; g has the edge reversed: F[g,d]=b, F[g,d+1]=a
        uf.union(f * 3 + c, g * 3 + (d + 1) % 3)
        uf.union(f * 3 + (c + 1) % 3, g * 3 + d)
    # angle-weighted group normals
    ang = np.zeros((T, 3))
    for c in range(3):
        u = unit(V[F[:, (c + 1) % 3]] - V[F[:, c]]); w = unit(V[F[:, (c + 2) % 3]] - V[F[:, c]])
        ang[:, c] = np.arccos(np.clip(np.einsum('td,td->t', u, w), -1, 1))
    root = np.array([uf.find(i) for i in range(T * 3)])
    gsum = {}
    for t in np.nonzero(good)[0]:
        for c in range(3):
            r = root[t * 3 + c]; gsum[r] = gsum.get(r, 0) + fn[t] * ang[t, c]
    CN = np.zeros((T, 3, 3))
    for t in np.nonzero(good)[0]:
        for c in range(3):
            g = gsum[root[t * 3 + c]]; CN[t, c] = g / (np.linalg.norm(g) + 1e-12)

    # crease lines running on through a vertex: tangent there
    cedges = {}
    for e, k in kind.items():
        if k == 'c':
            cedges.setdefault(e[0], []).append(e[1]); cedges.setdefault(e[1], []).append(e[0])
    tang = {}
    cos_turn = math.cos(math.radians(TURN))
    for v, nb in cedges.items():
        if len(nb) != 2: continue
        a, b = nb
        d1 = unit(V[v] - V[a]); d2 = unit(V[b] - V[v])
        if d1 @ d2 >= cos_turn: tang[v] = unit(V[b] - V[a])

    # edge bend vectors
    EV = {}
    for e, k in kind.items():
        if k == 'b': continue
        i, j = e; d = V[j] - V[i]; ln = np.linalg.norm(d)
        if k in ('s', 'r'):
            (f, c), _ = E[e]
            ni = CN[f, c] if F[f, c] == i else CN[f, (c + 1) % 3]
            nj = CN[f, (c + 1) % 3] if F[f, c] == i else CN[f, c]
            ev = -((d @ ni) * ni + ((-d) @ nj) * nj)
        else:
            dpi = d - (d @ tang[i]) * tang[i] if i in tang else np.zeros(3)
            dpj = d - (d @ tang[j]) * tang[j] if j in tang else np.zeros(3)
            ev = dpj - dpi
        m = np.linalg.norm(ev)
        roundish = k == 'r' or (k == 'c' and (i in tang or j in tang))
        cap = min(0.5 * ln, 4 * (DEVMAX_ROUND if roundish else DEVMAX) / alpha)      # never bulge more than a gentle arc, nor bury what sits on it
        if m > cap: ev *= cap / m; m = cap
        if m > 1e-6: EV[e] = ev

    # connected surfaces and their split level
    cuf = UF(len(V))
    for e in E: cuf.union(e[0], e[1])
    need = {}
    for e, ev in EV.items():
        dev = alpha * np.linalg.norm(ev) / 4
        n = int(math.ceil(math.sqrt(dev / tol))) if dev > tol else 1
        r = cuf.find(e[0]); need[r] = max(need.get(r, 1), n)
    Lof = lambda t: min(lmax, need.get(cuf.find(F[t, 0]), 1))

    # tessellate
    grids = {}
    def grid(L):
        if L in grids: return grids[L]
        pts = [(i, j) for i in range(L + 1) for j in range(L + 1 - i)]
        idx = {q: k for k, q in enumerate(pts)}
        B = np.array([[(L - i - j) / L, i / L, j / L] for i, j in pts])
        sub = []
        for i in range(L):
            for j in range(L - i):
                sub.append((idx[(i, j)], idx[(i + 1, j)], idx[(i, j + 1)]))
                if i + j < L - 1: sub.append((idx[(i + 1, j)], idx[(i + 1, j + 1)], idx[(i, j + 1)]))
        grids[L] = (np.array(pts), B, np.array(sub)); return grids[L]

    outP, outU, outSrc, outLab, outVid = [], [], [], [], []
    vkeys = {}
    NE = len(E); eid = {e: n for n, e in enumerate(E)}
    G = T * 3
    for t in range(T):
        if not good[t]:
            continue
        L = Lof(t); pts, B, sub = grid(L)
        Pt = V[F[t]]
        p = B @ Pt
        for c in range(3):   # edge c: corner c -> c+1 ; weights B[:, c] * B[:, c+1]
            a, b = F[t, c], F[t, (c + 1) % 3]
            ev = EV.get((min(a, b), max(a, b)))
            if ev is not None: p = p + alpha * (B[:, c] * B[:, (c + 1) % 3])[:, None] * ev
        uv = B @ U[t]
        # labels for shading: original corner -> its group; on an edge -> the edge (one per side if sharp); inside -> face
        lab = np.zeros(len(pts), int)
        for s, bb in enumerate(B):
            nz = [c for c in range(3) if bb[c] > 1e-9]
            if len(nz) == 1:
                lab[s] = root[t * 3 + nz[0]]
            elif len(nz) == 2:
                c0, c1 = nz
                c = c0 if (c0 + 1) % 3 == c1 else c1
                a, b = F[t, c], F[t, (c + 1) % 3]
                e = (min(a, b), max(a, b))
                lab[s] = G + 2 * eid[e] + (0 if kind[e] in ('s', 'r') or E[e][0][0] == t else 1)
            else:
                lab[s] = G + 2 * NE + t
        vid = np.zeros(len(pts), int)
        for s in range(len(pts)):
            k = (round(float(p[s, 0]), 3), round(float(p[s, 1]), 3), round(float(p[s, 2]), 3), int(lab[s]))
            if k not in vkeys: vkeys[k] = len(vkeys)
            vid[s] = vkeys[k]
        outP.append(p[sub]); outU.append(uv[sub]); outVid.append(vid[sub]); outSrc.append(np.full(len(sub), t))
    if not outP:
        return np.zeros((0, 3, 3)), np.zeros((0, 3, 3)), np.zeros((0, 3, 2)), np.zeros(0, int)
    P2 = np.concatenate(outP); U2 = np.concatenate(outU); VID = np.concatenate(outVid); SRC = np.concatenate(outSrc)
    # one exact position per shading vertex AND per position (no hairline cracks between neighbours)
    pos_first = {}
    for tt in range(len(P2)):
        for c in range(3):
            k = (round(float(P2[tt, c, 0]), 3), round(float(P2[tt, c, 1]), 3), round(float(P2[tt, c, 2]), 3))
            if k in pos_first: P2[tt, c] = pos_first[k]
            else: pos_first[k] = P2[tt, c].copy()
    # normals: angle-weighted face normals summed per shading vertex
    f2 = unit(np.cross(P2[:, 1] - P2[:, 0], P2[:, 2] - P2[:, 0]))
    a2 = np.zeros((len(P2), 3))
    for c in range(3):
        u = unit(P2[:, (c + 1) % 3] - P2[:, c]); w = unit(P2[:, (c + 2) % 3] - P2[:, c])
        a2[:, c] = np.arccos(np.clip(np.einsum('td,td->t', u, w), -1, 1))
    acc = np.zeros((len(vkeys), 3))
    for c in range(3): np.add.at(acc, VID[:, c], f2 * a2[:, c:c + 1])
    N2 = unit(acc[VID])
    # a corner whose summed normal points away from its own face (thin folds): use the face's own
    bad = np.einsum('tcd,td->tc', N2, f2) < 0.2
    N2 = np.where(bad[..., None], f2[:, None, :], N2)
    return P2, N2, U2, SRC
