"""Reads a converted car (glTF from tools/convert_car.py or a remodel) as world-space triangles per mesh node,
and answers the questions the parts kit needs: ray hits, nearest surface distance, bounding boxes.
Car space: x along the car (front negative), y up, z sideways (left negative); 64 units = 1 m."""
import json, os
import numpy as np


def _acc(g, buf, i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]
    n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}[a['type']]
    dt = {5126: '<f4', 5123: '<u2', 5125: '<u4'}[a['componentType']]
    return np.frombuffer(buf, dt, a['count'] * n, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, n)


class CarMesh:
    def __init__(self, gltf_path):
        g = json.load(open(gltf_path))
        buf = open(os.path.join(os.path.dirname(gltf_path), g['buffers'][0]['uri']), 'rb').read()
        self.g = g
        self.nodes = {}       # name -> (T,3,3) triangles
        self.colors = {}      # name -> list of base colours / texture names per primitive
        self.uvs = {}         # name -> (T,3,2) texture coordinates
        for nd in g['nodes']:
            if 'mesh' not in nd: continue
            M = np.array(nd.get('matrix', np.eye(4).flatten()), float).reshape(4, 4)
            tris = []
            for p in g['meshes'][nd['mesh']]['primitives']:
                pos = _acc(g, buf, p['attributes']['POSITION']).astype(float)
                if 'indices' in p:
                    pos = pos[_acc(g, buf, p['indices']).ravel()]
                w = pos @ M[:3, :3] + M[3, :3]
                tris.append(w.reshape(-1, 3, 3))
                uv = _acc(g, buf, p['attributes']['TEXCOORD_0']).astype(float) if 'TEXCOORD_0' in p['attributes'] else np.zeros((len(pos), 2))
                if 'indices' in p: uv = uv[_acc(g, buf, p['indices']).ravel()]
                self.uvs[nd['name']] = np.concatenate([self.uvs[nd['name']], uv.reshape(-1, 3, 2)]) if nd['name'] in self.uvs else uv.reshape(-1, 3, 2)
                m = g['materials'][p['material']] if 'material' in p else {}
                self.colors.setdefault(nd['name'], []).append(m.get('pbrMetallicRoughness', {}).get('baseColorFactor'))
            T = np.concatenate(tris) if tris else np.zeros((0, 3, 3))
            name = nd.get('name', '')
            self.nodes[name] = np.concatenate([self.nodes[name], T]) if name in self.nodes else T

    def tris(self, names=None, skip=()):
        names = list(self.nodes) if names is None else names
        T = [self.nodes[n] for n in names if n in self.nodes and n not in skip and n != 'model']
        return np.concatenate(T) if T else np.zeros((0, 3, 3))

    def box(self, name):
        T = self.nodes[name].reshape(-1, 3)
        return T.min(0), T.max(0)

    def ray(self, origin, direction, names=None, skip=()):
        """First hit along the ray: (distance, point, node) or None."""
        o = np.asarray(origin, float); d = np.asarray(direction, float); d = d / np.linalg.norm(d)
        best = None
        for n in (names or list(self.nodes)):
            if n not in self.nodes or n in skip or n == 'model': continue
            T = self.nodes[n]
            if not len(T): continue
            a, b, c = T[:, 0], T[:, 1], T[:, 2]
            e1, e2 = b - a, c - a
            p = np.cross(d, e2); det = np.einsum('td,td->t', e1, p)
            ok = np.abs(det) > 1e-9
            inv = np.where(ok, 1.0 / np.where(ok, det, 1), 0)
            s = o - a; u = np.einsum('td,td->t', s, p) * inv
            q = np.cross(s, e1); v = np.einsum('d,td->t', d, q) * inv
            t = np.einsum('td,td->t', e2, q) * inv
            hit = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
            if hit.any():
                i = np.argmin(np.where(hit, t, np.inf)); tt = t[i]
                if best is None or tt < best[0]: best = (float(tt), o + d * tt, n)
        return best

    def nearest(self, points, names=None, skip=()):
        """Distance from each point to the nearest triangle of the given nodes."""
        T = self.tris(names, skip)
        return nearest_dist(np.asarray(points, float).reshape(-1, 3), T)


def uv_from(cm, names):
    """UV function for kitlib: each corner takes the texture coordinate of the closest point on the named nodes
    (a painted add-on wears the paint of the panel it sits on, so sprays and decals carry over)."""
    T = np.concatenate([cm.nodes[n] for n in names]); UV = np.concatenate([cm.uvs[n] for n in names])
    C = T.mean(1)
    def f(P, N):
        out = np.zeros((len(P), 2))
        for s in range(0, len(P), 512):
            q = P[s:s + 512]
            d = ((q[:, None, :] - C[None]) ** 2).sum(-1)
            idx = np.argsort(d, axis=1)[:, :8]
            for k, p in enumerate(q):
                best = None
                for ti in idx[k]:
                    a, b, c = T[ti]
                    n = np.cross(b - a, c - a); nn = np.dot(n, n)
                    if nn < 1e-12: continue
                    pp = p - n * np.dot(p - a, n) / nn
                    w1 = np.dot(np.cross(c - b, pp - b), n) / nn; w2 = np.dot(np.cross(a - c, pp - c), n) / nn
                    w = np.clip([w1, w2, 1 - w1 - w2], 0, 1); w /= w.sum()
                    cp = w[0] * a + w[1] * b + w[2] * c; dd = np.sum((cp - p) ** 2)
                    if best is None or dd < best[0]: best = (dd, w @ UV[ti])
                out[s + k] = best[1] if best else UV[idx[k][0]].mean(0)
        return out
    return f


def nearest_dist(Q, T, chunk=256):
    """Distance from each point in Q (N,3) to the triangle soup T (M,3,3)."""
    if not len(T): return np.full(len(Q), np.inf)
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    out = np.empty(len(Q))
    for s in range(0, len(Q), chunk):
        q = Q[s:s + chunk][:, None, :]
        # closest point on triangle (Ericson), vectorised over points x triangles
        ab, ac = b - a, c - a
        ap = q - a; d1 = (ab * ap).sum(-1); d2 = (ac * ap).sum(-1)
        bp = q - b; d3 = (ab * bp).sum(-1); d4 = (ac * bp).sum(-1)
        cp = q - c; d5 = (ab * cp).sum(-1); d6 = (ac * cp).sum(-1)
        va = d3 * d6 - d5 * d4; vb = d5 * d2 - d1 * d6; vc = d1 * d4 - d3 * d2
        denom = va + vb + vc; denom = np.where(np.abs(denom) < 1e-12, 1e-12, denom)
        v = vb / denom; w = vc / denom
        res = a + ab * v[..., None] + ac * w[..., None]
        # edge and vertex regions
        def seg(p0, p1):
            e = p1 - p0; t = np.clip(((q - p0) * e).sum(-1) / np.maximum((e * e).sum(-1), 1e-12), 0, 1)
            return p0 + e * t[..., None]
        inside = (va >= 0) & (vb >= 0) & (vc >= 0)
        cand = [np.where(inside[..., None], res, np.inf)]
        for p0, p1 in ((a, b), (b, c), (c, a)):
            cand.append(seg(np.broadcast_to(p0, res.shape), np.broadcast_to(p1, res.shape)))
        dmin = np.min([np.linalg.norm(q - x, axis=-1) for x in cand], axis=0)
        out[s:s + chunk] = dmin.min(1)
    return out


if __name__ == '__main__':
    import sys
    cm = CarMesh(sys.argv[1])
    for n, T in cm.nodes.items():
        P = T.reshape(-1, 3)
        print(f'{n:14s} {len(T):6d} tris  lo {P.min(0).round(1)}  hi {P.max(0).round(1)}')
