"""Convert a Gearhead Garage .car file into glTF 2.0 + PNG textures + a readable JSON parts file.

.car layout: a tree of tagged records, each [u16 tag][u16 type][u32 length][data].
Types: 0x8000 container, 0x2000 int32, 0x4000 float32, 0x6000 string, 0x0000 raw bytes.
Known tags (see docs/formats.md):
  1 file > 100 car: 201 name, 202 texture, 203 material, 204 mesh, 205 shine overlay mesh, 206 part
  202 texture: 400 source name, 402 > 1000 width, 1001 height, 1002 bits, 1003 pixels, 1004 palette(s)
  203 material: 600 name, 601 colour (3 floats), 608 texture index (if textured)
  204 mesh: 700 name, 701 node index, 702 position, 703-705 rotation rows (vertices are local to the node), 706 vertex count, 707 face count,
            708 > 900 position, 901 normal; 709 face > 800-802 vertex indices, 803-805 uv (u, -v), 806 material
  206 part: 300 id, 301 name, 304 group, 305/306 numbers (weight/price?), 307 attached-to ids,
            308 holds ids, 313 bolt positions, 314 fasteners
Usage: python3 -I convert_car.py <file.car> <out_dir>
"""
import base64, json, os, struct, sys
from PIL import Image

T_C, T_I, T_F, T_S, T_B = 0x8000, 0x2000, 0x4000, 0x6000, 0x0000


def _strict(o):
    """Make data valid strict JSON: NaN and infinite floats (seen in some car part fields) become null."""
    if isinstance(o, float) and (o != o or o in (float('inf'), float('-inf'))):
        return None
    if isinstance(o, dict):
        return {k: _strict(v) for k, v in o.items()}
    if isinstance(o, (list, tuple)):
        return [_strict(v) for v in o]
    return o

def records(d, o, end):
    while o + 8 <= end:
        tag, typ, ln = struct.unpack_from('<HHI', d, o)
        yield tag, typ, o + 8, ln
        o += 8 + ln

def to_py(d, tag, typ, p, ln):
    raw = d[p:p + ln]
    if typ == T_C:
        return [{'tag': t, 'value': to_py(d, t, ty, pp, l)} for t, ty, pp, l in records(d, p, p + ln)]
    if typ == T_I and ln == 4:
        return struct.unpack('<i', raw)[0]
    if typ == T_F and ln == 4:
        return round(struct.unpack('<f', raw)[0], 6)
    if typ == T_S:
        return raw.split(b'\0')[0].decode('latin1')
    if ln and ln % 4 == 0 and ln <= 4096:  # part lists (dependencies, bolts, material switches)
        return {'ints': list(struct.unpack('<%di' % (ln // 4), raw)),
                'floats': [round(x, 6) for x in struct.unpack('<%df' % (ln // 4), raw)]}
    return {'bytes': ln}

def fields(d, p, ln):
    out = {}
    for t, ty, pp, l in records(d, p, p + ln):
        out.setdefault(t, []).append((ty, pp, l))
    return out

def geti(d, f, tag, default=0):
    return struct.unpack_from('<i', d, f[tag][0][1])[0] if tag in f else default

def gets(d, f, tag):
    ty, p, l = f[tag][0]
    return d[p:p + l].split(b'\0')[0].decode('latin1')

def texture_image(d, f):
    tf = fields(d, f[402][0][1], f[402][0][2])
    w, h, bits = geti(d, tf, 1000), geti(d, tf, 1001), geti(d, tf, 1002)
    px = d[tf[1003][0][1]:tf[1003][0][1] + tf[1003][0][2]]
    if bits == 16:
        img = Image.frombytes('RGB', (w, h), px, 'raw', 'BGR;16')      # RGB565 little-endian
    elif bits == 8:
        pal = d[tf[1004][0][1]:tf[1004][0][1] + 768] if 1004 in tf else bytes(range(256)) * 3
        img = Image.frombytes('P', (w, h), px); img.putpalette(pal); img = img.convert('RGB')
    elif bits == 24:
        img = Image.frombytes('RGB', (w, h), px, 'raw', 'BGR')
    elif bits == 32:
        img = Image.frombytes('RGBA', (w, h), px, 'raw', 'BGRA')
    else:
        raise ValueError(f'unknown texture depth {bits}')
    return img

def convert(path, out):
    d = open(path, 'rb').read()
    os.makedirs(out, exist_ok=True)
    base = os.path.splitext(os.path.basename(path))[0]
    root = next(records(d, 0, len(d)))
    car = next(r for r in records(d, root[2], root[2] + root[3]) if r[0] == 100)
    items = list(records(d, car[2], car[2] + car[3]))
    name = next((d[p:p + l].split(b'\0')[0].decode('latin1') for t, ty, p, l in items if t == 201), base)
    textures, materials, meshes, parts = [], [], [], []
    for t, ty, p, l in items:
        if t == 202:
            f = fields(d, p, l)
            try:
                img = texture_image(d, f)
                fn = f'tex{len(textures):02d}.png'; img.save(os.path.join(out, fn))
                textures.append({'file': fn, 'source': gets(d, f, 400)})
            except Exception as ex:
                textures.append({'file': None, 'source': gets(d, f, 400), 'error': str(ex)})
        elif t == 203:
            f = fields(d, p, l)
            col = struct.unpack_from('<3f', d, f[601][0][1]) if 601 in f else (0.7, 0.7, 0.7)
            materials.append({'name': gets(d, f, 600), 'color': [round(c, 4) for c in col],
                              'texture': geti(d, f, 608, -1) if 608 in f else -1})
        elif t in (204, 205):
            f = fields(d, p, l)
            verts = [struct.unpack_from('<3f', d, fields(d, pp, ll)[900][0][1]) for _, pp, ll in f.get(708, [])]
            norms = []
            for _, pp, ll in f.get(708, []):
                ff = fields(d, pp, ll)
                norms.append(struct.unpack_from('<3f', d, ff[901][0][1]) if 901 in ff else (0, 1, 0))
            faces = []
            for _, pp, ll in f.get(709, []):
                ff = fields(d, pp, ll)
                idx = [geti(d, ff, k) for k in (800, 801, 802)]
                uv = [struct.unpack_from('<2f', d, ff[k][0][1]) if k in ff and ff[k][0][2] == 8 else (0, 0)
                      for k in (803, 804, 805)]
                faces.append((idx, uv, geti(d, ff, 806)))
            tm = [struct.unpack_from('<3f', d, f[k][0][1]) if k in f else z for k, z in
                  ((703, (1, 0, 0)), (704, (0, 1, 0)), (705, (0, 0, 1)), (702, (0, 0, 0)))]
            matrix = [c for row in tm for c in (*row, 0.0)]; matrix[15] = 1.0   # rows of node TM = glTF columns
            meshes.append({'name': gets(d, f, 700) if 700 in f else '', 'kind': 'shine' if t == 205 else 'mesh',
                           'matrix': [round(x, 6) for x in matrix],
                           'node_index': geti(d, f, 701), 'verts': verts, 'norms': norms, 'faces': faces})
        elif t == 206:
            parts.append({'record': to_py(d, t, ty, p, l)})
    # --- glTF -------------------------------------------------------------
    binbuf = bytearray(); accessors = []; views = []; gmeshes = []; nodes = []
    def add_view(b, target):
        while len(binbuf) % 4: binbuf.append(0)
        views.append({'buffer': 0, 'byteOffset': len(binbuf), 'byteLength': len(b), 'target': target})
        binbuf.extend(b); return len(views) - 1
    def add_acc(data, comps, mins=None, maxs=None):
        v = add_view(struct.pack('<%df' % len(data), *data), 34962)
        a = {'bufferView': v, 'componentType': 5126, 'count': len(data) // comps,
             'type': {2: 'VEC2', 3: 'VEC3'}[comps]}
        if mins: a['min'], a['max'] = mins, maxs
        accessors.append(a); return len(accessors) - 1
    # PD_MULTIMAT (314): the materials a part's polygons really use. The mesh's own materials are mostly
    # placeholders ("Bug"); the game swaps them at load: MMAT_MATERIALINDEX (500) entries in order, and
    # MMAT_SWITCHPOLYLIST (501) = the polygon numbers where the next material starts (-1 ends the list).
    multimat = {}
    for part in parts:
        rec = {e['tag']: e['value'] for e in part['record'] if isinstance(e, dict)}
        mesh, mm = rec.get(304), rec.get(314)
        if not isinstance(mesh, str) or not isinstance(mm, list):
            continue
        mats = [e['value'] for e in mm if e.get('tag') == 500 and isinstance(e.get('value'), int)]
        sw = next((e['value'].get('ints', []) for e in mm if e.get('tag') == 501 and isinstance(e.get('value'), dict)), [])
        starts = [0] + [i for i in sw if isinstance(i, int) and i >= 0]
        if mats and len(starts) >= len(mats):
            multimat[mesh] = list(zip(starts[:len(mats)], mats))
    for m in meshes:
        if m['kind'] != 'mesh' or not m['faces']:
            continue
        bymat = {}
        ranges = multimat.get(m['name'])
        for fi, (idx, uv, mat) in enumerate(m['faces']):
            if ranges:
                mat = next(mt for st, mt in reversed(ranges) if fi >= st) if fi >= ranges[0][0] else mat
            if any(i < 0 or i >= len(m['verts']) for i in idx):
                continue
            bymat.setdefault(mat, []).append((idx, uv))
        prims = []
        for mat, fl in bymat.items():
            pos, nor, tex = [], [], []
            for idx, uv in fl:
                for i, (u, v) in zip(idx, uv):
                    pos += m["verts"][i]; nor += m["norms"][i]; tex += (u, v)  # stored v is already top-down (checked on texture atlases)
            mins = [min(pos[k::3]) for k in range(3)]; maxs = [max(pos[k::3]) for k in range(3)]
            prim = {'attributes': {'POSITION': add_acc(pos, 3, mins, maxs), 'NORMAL': add_acc(nor, 3),
                                   'TEXCOORD_0': add_acc(tex, 2)}}
            if 0 <= mat < len(materials):
                prim['material'] = mat
            prims.append(prim)
        if prims:
            gmeshes.append({'name': m['name'], 'primitives': prims})
            nodes.append({'name': m['name'], 'mesh': len(gmeshes) - 1, 'matrix': m['matrix'],
                          'extras': {'node_index': m['node_index']}})
    images = [{'uri': t['file']} for t in textures if t['file']]
    img_index = {}; k = 0
    for i, t in enumerate(textures):
        if t['file']:
            img_index[i] = k; k += 1
    gmats = []
    for m in materials:
        pbr = {'baseColorFactor': m['color'] + [1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.8}
        if m['texture'] in img_index:
            pbr['baseColorTexture'] = {'index': img_index[m['texture']]}
            pbr['baseColorFactor'] = [1, 1, 1, 1]
        gmats.append({'name': m['name'], 'pbrMetallicRoughness': pbr, 'doubleSided': True})
    gltf = {'asset': {'version': '2.0', 'generator': 'gearhead-rebuild convert_car.py'},
            'scene': 0, 'scenes': [{'name': name, 'nodes': list(range(len(nodes)))}], 'nodes': nodes,
            'meshes': gmeshes, 'materials': gmats, 'accessors': accessors, 'bufferViews': views,
            'buffers': [{'uri': base + '.bin', 'byteLength': len(binbuf)}],
            'images': images, 'textures': [{'source': i} for i in range(len(images))]}
    open(os.path.join(out, base + '.bin'), 'wb').write(binbuf)
    json.dump(_strict(gltf), allow_nan=False, fp=open(os.path.join(out, base + '.gltf'), 'w'))
    head = {t: to_py(d, t, ty, pp, l) for t, ty, pp, l in items if t in (200, 207, 208, 209, 210)}
    info = {'name': name, 'id': head.get(200, -1), 'min_skill': head.get(210, 0),
            'sounds': {k: head[t] for k, t in (('no_starter', 207), ('false_start', 208), ('ignition', 209))
                       if isinstance(head.get(t), str)},
            'source': os.path.basename(path), 'textures': textures, 'materials': materials,
            'meshes': [{'name': m['name'], 'kind': m['kind'], 'node_index': m['node_index'],
                        'vertices': len(m['verts']), 'faces': len(m['faces'])} for m in meshes],
            'parts': parts}
    json.dump(_strict(info), allow_nan=False, fp=open(os.path.join(out, 'car.json'), 'w'), indent=1)
    return name, len(textures), len(materials), len(meshes), len(parts)

if __name__ == '__main__':
    print(convert(sys.argv[1], sys.argv[2]))
