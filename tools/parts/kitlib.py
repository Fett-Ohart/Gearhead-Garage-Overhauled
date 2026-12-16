"""Parts kit builder: shapes in the Enhanced look (rounded edges, smooth shading with ~50 degree creases),
materials, and the writer for a car's kit (parts/cars/<car>/parts.json + parts.gltf + parts.bin + textures).

Shapes are triangle soups (N,3,3) in car space (x along the car, front negative; y up; z sideways, left
negative; 64 units = 1 m). Normals are worked out when written: corners within the crease angle share one
averaged normal, sharper edges stay sharp, so rounded bevels shade smooth and real corners stay crisp."""
import json, math, os, struct
import numpy as np

# ---------------------------------------------------------------- transforms

def rot(axis, ang):
    c, s = math.cos(ang), math.sin(ang)
    if axis == 'x': return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
    if axis == 'y': return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def xf(tris, R=None, t=(0, 0, 0), pivot=(0, 0, 0)):
    """Rotate about pivot by matrix R, then move by t."""
    P = np.asarray(tris, float).reshape(-1, 3) - pivot
    if R is not None: P = P @ np.asarray(R).T
    return (P + pivot + np.asarray(t, float)).reshape(-1, 3, 3)


def mirror_z(tris, zc):
    """Mirror across the plane z = zc (left <-> right), keeping the winding outward."""
    T = np.asarray(tris, float).copy()
    T[..., 2] = 2 * zc - T[..., 2]
    return T[:, ::-1]


def frame(axis):
    """Two unit vectors perpendicular to axis."""
    a = np.asarray(axis, float); a = a / np.linalg.norm(a)
    h = np.array([0, 1, 0]) if abs(a[1]) < 0.9 else np.array([1, 0, 0])
    u = np.cross(a, h); u /= np.linalg.norm(u)
    return a, u, np.cross(a, u)


def grid_tris(G, flip=False):
    """Quad grid (rows, cols, 3) -> triangles."""
    a, b, c, d = G[:-1, :-1], G[1:, :-1], G[1:, 1:], G[:-1, 1:]
    t1 = np.stack([a, b, c], -2).reshape(-1, 3, 3); t2 = np.stack([a, c, d], -2).reshape(-1, 3, 3)
    T = np.concatenate([t1, t2])
    return T[:, ::-1] if flip else T


def clean(T):
    T = np.asarray(T, float).reshape(-1, 3, 3)
    area = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1)
    return T[area > 1e-9]

# ---------------------------------------------------------------- shapes

def lathe(profile, base=(0, 0, 0), axis=(0, 1, 0), segs=24, a0=0.0, a1=2 * math.pi):
    """Revolve a profile [(radius, height), ...] (listed bottom to top, outside surface) about axis through base.
    Radius 0 at the ends closes the shape. a0..a1 limits the sweep (a partial lathe)."""
    ax, u, v = frame(axis)
    full = abs(a1 - a0 - 2 * math.pi) < 1e-6
    n = segs if full else max(2, int(segs * (a1 - a0) / (2 * math.pi)))
    angs = np.linspace(a0, a1, n + 1)
    G = np.array([[np.asarray(base) + ax * h + (u * math.cos(a) + v * math.sin(a)) * r for a in angs] for r, h in profile])
    return clean(grid_tris(G, flip=True))


def round_profile(r, h0, h1, fillet, steps=4, top=True, bottom=True):
    """Cylinder profile from h0 to h1 with rounded rims (fillet) and flat closed caps."""
    pts = [(0, h0)]
    f = min(fillet, r * 0.9, (h1 - h0) / 2)
    if bottom and f > 0:
        for k in range(steps + 1):
            a = math.pi / 2 * k / steps
            pts.append((r - f + f * math.sin(a), h0 + f - f * math.cos(a)))
    else:
        pts.append((r, h0))
    if top and f > 0:
        for k in range(steps + 1):
            a = math.pi / 2 * k / steps
            pts.append((r - f + f * math.cos(a), h1 - f + f * math.sin(a)))
    else:
        pts.append((r, h1))
    pts.append((0, h1))
    return pts


def cyl(base, axis, r, length, fillet=0.0, segs=20, r2=None):
    """Closed cylinder (or cone with r2) from base along axis; fillet rounds both rims."""
    if r2 is None:
        return lathe(round_profile(r, 0, length, fillet), base, axis, segs)
    return lathe([(0, 0), (r, 0), (r2, length), (0, length)], base, axis, segs)


def torus(center, axis, R, r, segs=28, rsegs=10):
    prof = [(R + r * math.cos(a), r * math.sin(a)) for a in np.linspace(-math.pi, math.pi, rsegs + 1)]
    return lathe(prof, center, axis, segs)


def sphere(c, r, segs=16):
    prof = [(r * math.sin(a), -r * math.cos(a)) for a in np.linspace(0, math.pi, segs // 2 + 1)]
    return lathe(prof, c, (0, 1, 0), segs)


def _axis_samples(lo, hi, r, steps):
    if r <= 0: return np.array([lo, hi])
    arc = [r * (1 - math.cos(math.pi / 2 * k / steps)) for k in range(steps + 1)]
    s = [lo + a for a in arc] + [hi - a for a in reversed(arc)]
    return np.array(sorted(set(np.round(s, 6))))


def rbox(lo, hi, r=1.0, steps=2):
    """Box lo..hi with every edge rounded by radius r."""
    lo = np.asarray(lo, float); hi = np.asarray(hi, float)
    r = min(r, *(0.49 * (hi - lo)))
    S = [_axis_samples(lo[i], hi[i], r, steps) for i in range(3)]
    inner_lo, inner_hi = lo + r, hi - r
    out = []
    for ax in range(3):
        o = [i for i in range(3) if i != ax]
        for side, val in ((0, lo[ax]), (1, hi[ax])):
            A, B = np.meshgrid(S[o[0]], S[o[1]], indexing='ij')
            G = np.zeros(A.shape + (3,)); G[..., ax] = val; G[..., o[0]] = A; G[..., o[1]] = B
            if r > 0:
                c = np.clip(G, inner_lo, inner_hi); d = G - c
                nrm = np.linalg.norm(d, axis=-1, keepdims=True); nrm[nrm == 0] = 1
                G = c + d / nrm * r
            flip = (side == 0) != (ax == 1)
            out.append(grid_tris(G, flip))
    return clean(np.concatenate(out))


def box(lo, hi):
    return rbox(lo, hi, 0)


def obox(center, size, R, r=1.0):
    """Rounded box of the given size centered on center, turned by matrix R."""
    s = np.asarray(size, float) / 2
    return xf(rbox(-s, s, r), R, center)


def catmull(points, per=6):
    P = np.asarray(points, float)
    if len(P) < 3: return np.linspace(P[0], P[-1], per + 1)
    P = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]])
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for t in np.linspace(0, 1, per, endpoint=False):
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(P[-2])
    return np.array(out)


def tube(points, r, segs=10, per=4, caps=True, smooth=True):
    """A round tube (hose, wire, pipe, rod) through the points; smooth bends (Catmull-Rom) when smooth."""
    C = catmull(points, per) if smooth else np.asarray(points, float)
    T = np.gradient(C, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]
    _, u, _ = frame(T[0])
    rings = []
    for i in range(len(C)):
        u = u - T[i] * np.dot(u, T[i]); u /= np.linalg.norm(u)   # parallel transport
        v = np.cross(T[i], u)
        rr = r(i / (len(C) - 1)) if callable(r) else r
        rings.append([C[i] + (u * math.cos(a) + v * math.sin(a)) * rr for a in np.linspace(0, 2 * math.pi, segs + 1)])
    G = np.array(rings)
    out = [grid_tris(G, flip=True)]
    if caps:
        for k, sgn in ((0, 1), (len(C) - 1, -1)):
            ring = G[k]
            fan = np.array([[C[k], ring[j + 1], ring[j]] if sgn > 0 else [C[k], ring[j], ring[j + 1]] for j in range(segs)])
            out.append(fan)
    return clean(np.concatenate(out))


def extrude(outline, z0, z1, R=None, t=(0, 0, 0), bevel=0.0):
    """A flat shape: 2D outline (x, y) counter-clockwise, pushed out from z0 to z1 (then turned/moved).
    bevel rounds the front and back rims a little (one chamfer step)."""
    O = np.asarray(outline, float)
    if _area(O) < 0: O = O[::-1]
    n = len(O)
    def ring(z, inset):
        if inset == 0: return np.column_stack([O, np.full(n, z)])
        c = O.mean(0); d = O - c; l = np.linalg.norm(d, axis=1)[:, None]
        return np.column_stack([c + d * (1 - inset / np.maximum(l, 1e-6)), np.full(n, z)])
    rings = [ring(z0, bevel), ring(z0 + bevel, 0), ring(z1 - bevel, 0), ring(z1, bevel)] if bevel > 0 else [ring(z0, 0), ring(z1, 0)]
    G = np.array([np.vstack([r, r[:1]]) for r in rings])
    out = [grid_tris(G, flip=True)]
    # caps by ear clipping
    idx = list(range(n)); tris = []
    def area2(a, b, c): return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        for k in range(len(idx)):
            i0, i1, i2 = idx[k - 1], idx[k], idx[(k + 1) % len(idx)]
            a, b, c = O[i0], O[i1], O[i2]
            if area2(a, b, c) <= 0: continue
            if any(area2(a, b, O[j]) > 0 and area2(b, c, O[j]) > 0 and area2(c, a, O[j]) > 0 for j in idx if j not in (i0, i1, i2)):
                continue
            tris.append((i0, i1, i2)); idx.pop(k); break
    tris.append(tuple(idx))
    b, f = rings[0], rings[-1]
    out.append(np.array([[f[i], f[j], f[k]] for i, j, k in tris]))
    out.append(np.array([[b[i], b[k], b[j]] for i, j, k in tris]))
    T = clean(np.concatenate(out))
    return xf(T, R, t)


def _area(O):
    O = np.asarray(O, float)
    return 0.5 * np.sum(O[:, 0] * np.roll(O[:, 1], -1) - np.roll(O[:, 0], -1) * O[:, 1])


def rounded_rect(w, h, r, steps=4, cx=0.0, cy=0.0):
    pts = []
    for (sx, sy, a0) in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        ccx = cx + sx * (w / 2 - r); ccy = cy + sy * (h / 2 - r)
        for k in range(steps + 1):
            a = math.radians(a0 + 90 * k / steps)
            pts.append((ccx + r * math.cos(a), ccy + r * math.sin(a)))
    return pts

# ---------------------------------------------------------------- normals and uvs

def smooth_normals(T, crease=50.0):
    """Per-corner normals: faces meeting at a corner within the crease angle share an area-weighted average."""
    T = np.asarray(T, float)
    fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    area = np.linalg.norm(fn, axis=1)
    fu = fn / np.maximum(area, 1e-12)[:, None]
    keys = np.round(T.reshape(-1, 3) / 1e-3).astype(np.int64)
    _, inv = np.unique(keys, axis=0, return_inverse=True)
    inv = inv.ravel()
    nc = len(inv)
    face_of = np.repeat(np.arange(len(T)), 3)
    order = np.argsort(inv, kind='stable')
    sv = inv[order]
    starts = np.flatnonzero(np.r_[True, sv[1:] != sv[:-1]])
    sizes = np.diff(np.r_[starts, nc])
    cosc = math.cos(math.radians(crease))
    N = np.zeros((nc, 3))
    for k in np.unique(sizes):
        gs = starts[sizes == k]
        C = order[gs[:, None] + np.arange(k)[None, :]]          # (groups, k) corner ids
        F = fu[face_of[C]]; W = fn[face_of[C]]                  # (groups, k, 3)
        D = np.einsum('gid,gjd->gij', F, F) >= cosc             # (groups, k, k)
        S = np.einsum('gij,gjd->gid', D.astype(float), W)
        L = np.linalg.norm(S, axis=-1, keepdims=True)
        S = np.where(L > 1e-12, S / np.maximum(L, 1e-12), F)
        N[C.ravel()] = S.reshape(-1, 3)
    return N


def box_uv(P, N, scale):
    """Planar UVs by each corner's main normal axis, `scale` texture repeats per unit."""
    ax = np.argmax(np.abs(N), axis=1)
    U = np.zeros((len(P), 2))
    for a in range(3):
        o = [i for i in range(3) if i != a]
        m = ax == a
        U[m] = P[m][:, o] * scale
    return U

# ---------------------------------------------------------------- kit writer

class Kit:
    """Collects a car's kit: meshes (one node per part) and part records, then writes the add-on."""

    def __init__(self, car, out_dir):
        self.car = car; self.dir = out_dir
        self.nodes = []        # (name, [(tris, material key, uv)])
        self.materials = []    # dicts
        self.mat_index = {}
        self.textures = []     # file names
        self.parts = []
        self.patches = {}
        self.interior = []     # meshes on the Workshop's INTERIOR tab (parts.json "interior"; kit or the car's own)

    def material(self, name, rgb, tex=None, rubber=False, paint=False, env=False):
        """env: texture looked up by the surface normal (sky above, horizon, ground below): reads as chrome."""
        key = (name, tuple(np.round(rgb, 4)), tex, rubber, paint, env)
        if key not in self.mat_index:
            self.mat_index[key] = len(self.materials)
            self.materials.append({'name': 'Rubber' if rubber else ('MultiMatPaint' if paint else name), 'rgb': list(rgb), 'tex': tex,
                                   'env': env})
        return self.mat_index[key]

    def mesh(self, node, pieces):
        """pieces: [(tris, material, uv)] uv = None (box projection) | float scale | callable(P, N) -> (n,2)."""
        self.nodes.append((node, pieces))

    def part(self, pid, name, region, mesh, cost, custom=False, mutex=0, attach=(), remove=(), bolts=(),
             stands_for=(), special=0):
        assert not any(p['id'] == pid for p in self.parts), pid
        self.parts.append(dict(id=pid, name=name, region=region, mesh=mesh, cost=cost, custom=custom, mutex=mutex,
                               attach=list(attach), remove=list(remove), bolts=[list(map(float, b)) for b in bolts],
                               stands_for=list(stands_for), special=special))

    def patch(self, pid, mutex=0, remove_dep=(), amea=None):
        p = self.patches.setdefault(pid, {'id': pid})
        if mutex: p['mutex'] = p.get('mutex', 0) | mutex
        if remove_dep: p.setdefault('remove_dep', []).extend(remove_dep)
        if amea is not None: p['amea'] = amea

    # -- output
    def records(self):
        def ids(v):
            return {'ints': list(v), 'floats': [0.0] * len(v)} if v else {'bytes': 0}
        out = []
        for p in self.parts:
            rec = [{'tag': 300, 'value': p['id']}, {'tag': 301, 'value': p['name']}, {'tag': 302, 'value': 1 if p['custom'] else 0},
                   {'tag': 303, 'value': p['region']}, {'tag': 304, 'value': p['mesh']},
                   {'tag': 305, 'value': float(p['cost'][0])}, {'tag': 306, 'value': float(p['cost'][1])},
                   {'tag': 307, 'value': ids(p['attach'])}, {'tag': 308, 'value': ids(p['remove'])},
                   {'tag': 309, 'value': p['mutex']}, {'tag': 310, 'value': 0}, {'tag': 311, 'value': 1},
                   {'tag': 312, 'value': p['special']}]
            for b in p['bolts']:
                rec.append({'tag': 313, 'value': {'floats': [round(x, 4) for x in b]}})
            e = {'record': rec}
            if p['stands_for']: e['stands_for'] = p['stands_for']
            if p.get('unlock'): e['unlock'] = p['unlock']   # kept out of the game until open (story rewards: theme_parts.py)
            out.append(e)
        return out

    def write(self, crease=50.0):
        os.makedirs(self.dir, exist_ok=True)
        buf = bytearray(); g = {'asset': {'version': '2.0', 'generator': 'tools/parts/kitlib.py'},
                                'scene': 0, 'scenes': [{'name': self.car + ' parts kit', 'nodes': []}],
                                'nodes': [], 'meshes': [], 'accessors': [], 'bufferViews': [], 'materials': [],
                                'textures': [], 'images': [], 'buffers': []}
        tex_ids = {}
        for m in self.materials:
            mat = {'name': m['name'], 'pbrMetallicRoughness': {'baseColorFactor': [float(c) for c in m['rgb']] + [1.0],
                                                               'metallicFactor': 0.0, 'roughnessFactor': 0.8}}
            if m['tex']:
                if m['tex'] not in tex_ids:
                    g['images'].append({'uri': m['tex']}); g['textures'].append({'source': len(g['images']) - 1})
                    tex_ids[m['tex']] = len(g['textures']) - 1
                mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': tex_ids[m['tex']]}
            g['materials'].append(mat)

        def view(arr, comps):
            data = np.asarray(arr, '<f4').reshape(-1, comps)
            while len(buf) % 4: buf.append(0)
            off = len(buf); buf.extend(data.tobytes())
            g['bufferViews'].append({'buffer': 0, 'byteOffset': off, 'byteLength': data.nbytes, 'target': 34962})
            a = {'bufferView': len(g['bufferViews']) - 1, 'componentType': 5126, 'count': len(data), 'type': {2: 'VEC2', 3: 'VEC3'}[comps]}
            if comps == 3: a['min'] = data.min(0).tolist(); a['max'] = data.max(0).tolist()
            g['accessors'].append(a)
            return len(g['accessors']) - 1

        tri_count = 0
        for name, pieces in self.nodes:
            prims = []
            by_mat = {}
            for tris, mat, uv, *rest in pieces:
                cr = rest[0] if rest else crease
                T = clean(tris)
                if not len(T): continue
                N = smooth_normals(T, cr)
                P = T.reshape(-1, 3)
                if self.materials[mat].get('env'):
                    U = np.column_stack([0.5 + 0.2 * N[:, 0] + 0.1 * N[:, 2], np.clip(0.5 - 0.5 * N[:, 1] + 0.004 * P[:, 1], 0.02, 0.98)])
                elif uv is None: U = box_uv(P, N, 0.08)
                elif callable(uv): U = uv(P, N)
                else: U = box_uv(P, N, float(uv))
                by_mat.setdefault(mat, []).append((P, N, U))
                tri_count += len(T)
            for mat, chunks in by_mat.items():
                P = np.concatenate([c[0] for c in chunks]); N = np.concatenate([c[1] for c in chunks]); U = np.concatenate([c[2] for c in chunks])
                prims.append({'attributes': {'POSITION': view(P, 3), 'NORMAL': view(N, 3), 'TEXCOORD_0': view(U, 2)}, 'material': mat})
            g['meshes'].append({'name': name, 'primitives': prims})
            g['nodes'].append({'name': name, 'mesh': len(g['meshes']) - 1})
            g['scenes'][0]['nodes'].append(len(g['nodes']) - 1)
        g['buffers'].append({'uri': 'parts.bin', 'byteLength': len(buf)})
        open(os.path.join(self.dir, 'parts.bin'), 'wb').write(bytes(buf))
        json.dump(g, open(os.path.join(self.dir, 'parts.gltf'), 'w'), indent=0)
        doc = {'car': self.car, 'about': 'Enhanced parts kit, made by tools/parts/make_kit.py; merged by load_cardef while Enhanced is on',
               'parts': self.records(), 'patch': list(self.patches.values())}
        if self.interior:
            doc['interior'] = list(dict.fromkeys(self.interior))
        json.dump(doc, open(os.path.join(self.dir, 'parts.json'), 'w'), indent=1)
        return tri_count


def sweep(profile, path, up=(0, 1, 0), per=1, caps=True, smooth=False):
    """Sweep a closed 2D profile [(n, u), ...] (counter-clockwise seen with the path coming at you) along a path.
    Local axes at each path point: u = `up` made square to the path, n = u x tangent (the outward side for a
    path running toward -z on the car's front, toward +z at the back)."""
    C = catmull(path, per) if smooth else np.asarray(path, float)
    T = np.gradient(C, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]
    Pr = np.asarray(profile, float)
    if _area(Pr) > 0: Pr = Pr[::-1]
    rings = []
    for i in range(len(C)):
        u = np.asarray(up, float) - T[i] * np.dot(up, T[i]); u /= np.linalg.norm(u)
        n = np.cross(u, T[i])
        rings.append(np.vstack([C[i] + n * a + u * b for a, b in np.vstack([Pr, Pr[:1]])]))
    G = np.array(rings)
    out = [grid_tris(G)]
    if caps:
        for k, sgn in ((0, 1), (len(C) - 1, -1)):
            ring = G[k][:-1]; c = ring.mean(0)
            out.append(np.array([[c, ring[j], ring[(j + 1) % len(ring)]] if sgn > 0 else [c, ring[(j + 1) % len(ring)], ring[j]]
                                 for j in range(len(ring))]))
    return clean(np.concatenate(out))


def offset_shell(T, d):
    """The same triangles pushed out by d along their smoothed normals (a thicker copy of an existing panel)."""
    T = np.asarray(T, float)
    N = smooth_normals(T, 80.0).reshape(-1, 3, 3)
    return T + N * d
