#!/usr/bin/env python3
"""Convert a 3D Studio .3ds scene (from Scenes.dat) to glTF + PNG textures + scene.json.

Usage: convert_3ds.py scene.3ds out_dir

- Geometry is written in the same layout as the car converter (non-indexed, one primitive per material),
  turned from 3ds Z-up to glTF Y-up.
- Helper objects are not drawn but kept in scene.json as markers (bounding box, position):
  car_NN (parking slots), play_NN, CamFocus, BoundBox.
- Cameras (position, target, lens) and omni lights go to scene.json too.
- Objects are placed where the keyframer puts them at frame 0 (pivot, position, rotation, scale), not
  where the mesh data alone says: some (the car lot's asphalt) only line up that way.
- Texture files (BMP/JPG beside the .3ds, names in any case) are saved as PNG.
"""
import json
import math
import os
import struct
import sys

from PIL import Image

MARKER_PREFIXES = ('car_', 'play_', 'camfocus', 'boundbox')


def yup(v):
    """3ds (x, y, z) with Z up -> glTF (x, z, -y) with Y up."""
    return (v[0], v[2], -v[1])


def chunks(d, p, end):
    while p + 6 <= end:
        cid, ln = struct.unpack_from('<HI', d, p)
        if ln < 6 or p + ln > end:
            raise ValueError(f'bad chunk {cid:#x} at {p}')
        yield cid, p + 6, p + ln
        p += ln


def cstr(d, p):
    e = d.index(b'\0', p)
    return d[p:e].decode('latin1'), e + 1


def color(d, p, end):
    for cid, q, e in chunks(d, p, end):
        if cid == 0x11 or cid == 0x12:
            return [round(c / 255, 4) for c in d[q:q + 3]]
        if cid == 0x10 or cid == 0x13:
            return [round(c, 4) for c in struct.unpack_from('<3f', d, q)]
    return [0.7, 0.7, 0.7]


def read_material(d, p, end):
    m = {'name': '', 'color': [0.7, 0.7, 0.7], 'map': None, 'uscale': 1.0, 'vscale': 1.0,
         'uoffset': 0.0, 'voffset': 0.0}
    for cid, q, e in chunks(d, p, end):
        if cid == 0xA000:
            m['name'] = cstr(d, q)[0]
        elif cid == 0xA020:
            m['color'] = color(d, q, e)
        elif cid == 0xA200:
            for c2, q2, e2 in chunks(d, q, e):
                if c2 == 0xA300:
                    m['map'] = cstr(d, q2)[0]
                elif c2 == 0xA354:
                    m['uscale'] = struct.unpack_from('<f', d, q2)[0]
                elif c2 == 0xA356:
                    m['vscale'] = struct.unpack_from('<f', d, q2)[0]
                elif c2 == 0xA358:
                    m['uoffset'] = struct.unpack_from('<f', d, q2)[0]
                elif c2 == 0xA35A:
                    m['voffset'] = struct.unpack_from('<f', d, q2)[0]
    return m


def read_mesh(d, p, end):
    mesh = {'verts': [], 'uvs': [], 'faces': [], 'facemats': [], 'smooth': [], 'matrix': None}
    for cid, q, e in chunks(d, p, end):
        if cid == 0x4110:
            n = struct.unpack_from('<H', d, q)[0]
            mesh['verts'] = [struct.unpack_from('<3f', d, q + 2 + i * 12) for i in range(n)]
        elif cid == 0x4160:
            mesh['matrix'] = struct.unpack_from('<12f', d, q)
        elif cid == 0x4140:
            n = struct.unpack_from('<H', d, q)[0]
            mesh['uvs'] = [struct.unpack_from('<2f', d, q + 2 + i * 8) for i in range(n)]
        elif cid == 0x4120:
            n = struct.unpack_from('<H', d, q)[0]
            mesh['faces'] = [struct.unpack_from('<3H', d, q + 2 + i * 8) for i in range(n)]
            for c2, q2, e2 in chunks(d, q + 2 + n * 8, e):
                if c2 == 0x4130:
                    name, r = cstr(d, q2)
                    k = struct.unpack_from('<H', d, r)[0]
                    mesh['facemats'].append((name, struct.unpack_from('<%dH' % k, d, r + 2)))
                elif c2 == 0x4150:
                    mesh['smooth'] = list(struct.unpack_from('<%dI' % n, d, q2))
    return mesh


def read_keyframes(d, p, end):
    """Frame-0 placement of each object node: name -> pivot, position, rotation (angle, axis), scale."""
    out = {}
    for cid, q, e in chunks(d, p, end):
        if cid != 0xB002:
            continue
        k = {'pivot': (0, 0, 0), 'pos': (0, 0, 0), 'rot': (0, 0, 0, 1), 'scl': (1, 1, 1)}
        name = None
        for c2, q2, e2 in chunks(d, q, e):
            if c2 == 0xB010:
                name = cstr(d, q2)[0]
            elif c2 == 0xB013:
                k['pivot'] = struct.unpack_from('<3f', d, q2)
            elif c2 in (0xB020, 0xB021, 0xB022) and e2 - q2 >= 20:
                # track header: flags u16, 2 x u32, key count u32; then key: frame u32, flags u16, values
                count = struct.unpack_from('<I', d, q2 + 10)[0]
                if count:
                    n = {0xB020: 3, 0xB021: 4, 0xB022: 3}[c2]
                    v = struct.unpack_from('<%df' % n, d, q2 + 20)
                    k[{0xB020: 'pos', 0xB021: 'rot', 0xB022: 'scl'}[c2]] = v
        if name and name not in out:
            out[name] = k
    return out


def _rot(angle, x, y, z):
    l = math.sqrt(x * x + y * y + z * z) or 1.0
    x, y, z = x / l, y / l, z / l
    a = -angle  # 3ds stores the keyframer angle the other way round
    c, s, t = math.cos(a), math.sin(a), 1 - math.cos(a)
    return ((t * x * x + c, t * x * y - s * z, t * x * z + s * y),
            (t * x * y + s * z, t * y * y + c, t * y * z - s * x),
            (t * x * z - s * y, t * y * z + s * x, t * z * z + c))


def _inv3(m):
    (a, b, c), (d, e, f), (g, h, i) = m
    det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    if abs(det) < 1e-12:
        return None
    return ((( e * i - f * h) / det, -(b * i - c * h) / det, ( b * f - c * e) / det),
            (-(d * i - f * g) / det, ( a * i - c * g) / det, -(a * f - c * d) / det),
            (( d * h - e * g) / det, -(a * h - b * g) / det, ( a * e - b * d) / det))


def place(verts, matrix, k):
    """Mesh vertices (world space of the mesh matrix) -> where the keyframer puts them."""
    if not matrix or not k:
        return verts
    rows = (matrix[0:3], matrix[3:6], matrix[6:9])   # local axis i in world = rows[i]
    t0 = matrix[9:12]
    inv = _inv3(rows)
    if inv is None:
        return verts
    r = _rot(*k['rot'])
    out = []
    for v in verts:
        w = [v[i] - t0[i] for i in range(3)]
        loc = [sum(w[j] * inv[j][i] for j in range(3)) for i in range(3)]   # row vector * inverse
        loc = [(loc[i] - k['pivot'][i]) * k['scl'][i] for i in range(3)]
        out.append(tuple(sum(r[i][j] * loc[j] for j in range(3)) + k['pos'][i] for i in range(3)))
    return out


def normals(verts, faces, smooth):
    """Per-corner normals: faces that share a vertex and a smoothing group are averaged."""
    fn = []
    for a, b, c in faces:
        pa, pb, pc = verts[a], verts[b], verts[c]
        u = [pb[i] - pa[i] for i in range(3)]
        v = [pc[i] - pa[i] for i in range(3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        fn.append(n)
    by_vert = {}
    for f, idx in enumerate(faces):
        for i in idx:
            by_vert.setdefault(i, []).append(f)
    out = []
    for f, idx in enumerate(faces):
        sg = smooth[f] if f < len(smooth) else 0
        corner = []
        for i in idx:
            s = list(fn[f])
            if sg:
                for g in by_vert[i]:
                    if g != f and (smooth[g] if g < len(smooth) else 0) & sg:
                        s = [s[k] + fn[g][k] for k in range(3)]
            ln = math.sqrt(sum(x * x for x in s)) or 1.0
            corner.append(tuple(x / ln for x in s))
        out.append(corner)
    return out


def find_file(folder, name):
    want = name.lower()
    for f in os.listdir(folder):
        if f.lower() == want:
            return os.path.join(folder, f)
    return None


def convert(path, out):
    d = open(path, 'rb').read()
    folder = os.path.dirname(path)
    base = os.path.splitext(os.path.basename(path))[0]
    os.makedirs(out, exist_ok=True)
    materials, objects, cameras, lights = [], [], [], []
    keys = {}
    for cid, p, e in chunks(d, 0, len(d)):
        if cid != 0x4D4D:
            continue
        for c1, p1, e1 in chunks(d, p, e):
            if c1 == 0xB000:
                keys = read_keyframes(d, p1, e1)
            if c1 != 0x3D3D:
                continue
            for c2, p2, e2 in chunks(d, p1, e1):
                if c2 == 0xAFFF:
                    materials.append(read_material(d, p2, e2))
                elif c2 == 0x4000:
                    name, q = cstr(d, p2)
                    for c3, p3, e3 in chunks(d, q, e2):
                        if c3 == 0x4100:
                            objects.append((name, read_mesh(d, p3, e3)))
                        elif c3 == 0x4700:
                            v = struct.unpack_from('<8f', d, p3)
                            cameras.append({'name': name, 'position': list(yup(v[0:3])),
                                            'target': list(yup(v[3:6])), 'bank': v[6], 'lens': v[7]})
                        elif c3 == 0x4600:
                            lights.append({'name': name, 'position': list(yup(struct.unpack_from('<3f', d, p3)))})

    # Textures
    tex_files, tex_of_map = [], {}
    for m in materials:
        mp = m['map']
        if not mp or mp.lower() in tex_of_map:
            continue
        src = find_file(folder, mp)
        if not src:
            tex_of_map[mp.lower()] = None
            continue
        fn = os.path.splitext(os.path.basename(src))[0].lower() + '.png'
        Image.open(src).convert('RGB').save(os.path.join(out, fn))
        tex_of_map[mp.lower()] = len(tex_files)
        tex_files.append(fn)
    mat_index = {m['name']: i for i, m in enumerate(materials)}

    # glTF
    binbuf = bytearray()
    accessors, views, gmeshes, nodes = [], [], [], []
    markers = []

    def add_acc(data, comps, mins=None, maxs=None):
        while len(binbuf) % 4:
            binbuf.append(0)
        b = struct.pack('<%df' % len(data), *data)
        views.append({'buffer': 0, 'byteOffset': len(binbuf), 'byteLength': len(b), 'target': 34962})
        binbuf.extend(b)
        a = {'bufferView': len(views) - 1, 'componentType': 5126, 'count': len(data) // comps,
             'type': {2: 'VEC2', 3: 'VEC3'}[comps]}
        if mins:
            a['min'], a['max'] = mins, maxs
        accessors.append(a)
        return len(accessors) - 1

    for name, mesh in objects:
        verts = [yup(v) for v in place(mesh['verts'], mesh['matrix'], keys.get(name))]
        if not verts or not mesh['faces']:
            continue
        if name.lower().startswith(MARKER_PREFIXES):
            lo = [min(v[k] for v in verts) for k in range(3)]
            hi = [max(v[k] for v in verts) for k in range(3)]
            markers.append({'name': name, 'min': [round(x, 4) for x in lo], 'max': [round(x, 4) for x in hi],
                            'center': [round((lo[k] + hi[k]) / 2, 4) for k in range(3)]})
            continue
        faces = [f for f in mesh['faces'] if all(i < len(verts) for i in f)]
        nrm = normals(verts, faces, mesh['smooth'])
        face_mat = [-1] * len(faces)
        for mname, idx in mesh['facemats']:
            for f in idx:
                if f < len(face_mat):
                    face_mat[f] = mat_index.get(mname, -1)
        bymat = {}
        for f in range(len(faces)):
            bymat.setdefault(face_mat[f], []).append(f)
        prims = []
        for mat, fl in bymat.items():
            m = materials[mat] if mat >= 0 else None
            pos, nor, tex = [], [], []
            for f in fl:
                for corner, i in enumerate(faces[f]):
                    pos += verts[i]
                    nor += nrm[f][corner]
                    u, v = mesh['uvs'][i] if i < len(mesh['uvs']) else (0.0, 0.0)
                    if m:
                        u = u * m['uscale'] + m['uoffset']
                        v = v * m['vscale'] + m['voffset']
                    tex += (u, 1.0 - v)
            mins = [min(pos[k::3]) for k in range(3)]
            maxs = [max(pos[k::3]) for k in range(3)]
            prim = {'attributes': {'POSITION': add_acc(pos, 3, mins, maxs), 'NORMAL': add_acc(nor, 3),
                                   'TEXCOORD_0': add_acc(tex, 2)}}
            if mat >= 0:
                prim['material'] = mat
            prims.append(prim)
        gmeshes.append({'name': name, 'primitives': prims})
        nodes.append({'name': name, 'mesh': len(gmeshes) - 1})

    gmats = []
    for m in materials:
        pbr = {'baseColorFactor': m['color'] + [1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.9}
        t = tex_of_map.get((m['map'] or '').lower())
        if t is not None:
            pbr['baseColorTexture'] = {'index': t}
            pbr['baseColorFactor'] = [1, 1, 1, 1]
        gmats.append({'name': m['name'], 'pbrMetallicRoughness': pbr, 'doubleSided': True})
    gltf = {'asset': {'version': '2.0', 'generator': 'gearhead-rebuild convert_3ds.py'},
            'scene': 0, 'scenes': [{'name': base, 'nodes': list(range(len(nodes)))}], 'nodes': nodes,
            'meshes': gmeshes, 'materials': gmats, 'accessors': accessors, 'bufferViews': views,
            'buffers': [{'uri': base + '.bin', 'byteLength': len(binbuf)}],
            'images': [{'uri': f} for f in tex_files],
            'textures': [{'source': i} for i in range(len(tex_files))]}
    open(os.path.join(out, base + '.bin'), 'wb').write(binbuf)
    with open(os.path.join(out, base + '.gltf'), 'w') as f:
        json.dump(gltf, f, allow_nan=False)
    info = {'name': base, 'source': os.path.basename(path), 'cameras': cameras, 'lights': lights,
            'markers': sorted(markers, key=lambda m: m['name'].lower()),
            'materials': [{'name': m['name'], 'color': m['color'], 'map': m['map']} for m in materials]}
    with open(os.path.join(out, 'scene.json'), 'w') as f:
        json.dump(info, f, indent=1, allow_nan=False)
    return base, len(nodes), len(markers), len(cameras), len(tex_files)


if __name__ == '__main__':
    print(convert(sys.argv[1], sys.argv[2]))
