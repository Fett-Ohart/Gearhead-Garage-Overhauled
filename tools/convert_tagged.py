"""Dump any Gearhead Garage tagged-tree file (.dpk decals, .jpk jobs, .mek mechanics, .car) to readable JSON.

Every record is [u16 tag][u16 type][u32 length][data] (same as .car, see docs/formats.md).
Any container holding 1000 width / 1001 height / 1002 bits / 1003 pixels is saved as a PNG next to
the JSON and replaced by {"image": "<file>.png"}. Big raw blobs are summarised by size.
Usage: python3 -I convert_tagged.py <file> <out_dir>
"""
import json, os, struct, sys
from PIL import Image

T_C, T_I, T_F, T_S = 0x8000, 0x2000, 0x4000, 0x6000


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

def image_from(d, kids):
    f = {t: (ty, p, l) for t, ty, p, l in kids}
    w, h, bits = (struct.unpack_from('<i', d, f[k][1])[0] for k in (1000, 1001, 1002))
    px = d[f[1003][1]:f[1003][1] + f[1003][2]]
    if bits == 24:
        return Image.frombytes('RGB', (w, h), px, 'raw', 'BGR')
    if bits == 16:
        return Image.frombytes('RGB', (w, h), px, 'raw', 'BGR;16')
    if bits == 32:
        return Image.frombytes('RGBA', (w, h), px, 'raw', 'BGRA')
    if bits == 8:
        pal = d[f[1004][1]:f[1004][1] + 768] if 1004 in f else bytes(i // 3 for i in range(768))
        im = Image.frombytes('P', (w, h), px); im.putpalette(pal); return im.convert('RGB')
    raise ValueError(f'{bits}-bit image')

def convert(path, out):
    d = open(path, 'rb').read()
    os.makedirs(out, exist_ok=True)
    count = [0]
    def node(tag, typ, p, ln):
        raw = d[p:p + ln]
        if typ == T_C:
            kids = list(records(d, p, p + ln))
            tags = {k[0] for k in kids}
            if {1000, 1001, 1002, 1003} <= tags:
                fn = f'img{count[0]:03d}.png'; count[0] += 1
                try:
                    image_from(d, kids).save(os.path.join(out, fn)); return {'image': fn}
                except Exception as ex:
                    return {'image': None, 'error': str(ex)}
            return [{'tag': t, 'value': node(t, ty, pp, l)} for t, ty, pp, l in kids]
        if typ == T_I and ln == 4:
            return struct.unpack('<i', raw)[0]
        if typ == T_F and ln == 4:
            return round(struct.unpack('<f', raw)[0], 6)
        if typ == T_S:
            return raw.split(b'\0')[0].decode('latin1')
        if ln % 4 == 0 and ln <= 64:
            return {'ints': list(struct.unpack('<%di' % (ln // 4), raw)),
                    'floats': [round(x, 6) for x in struct.unpack('<%df' % (ln // 4), raw)]}
        return {'bytes': ln}
    tree = [{'tag': t, 'value': node(t, ty, p, l)} for t, ty, p, l in records(d, 0, len(d))]
    json.dump(_strict(tree), allow_nan=False, fp=open(os.path.join(out, os.path.basename(path) + '.json'), 'w'), indent=1)
    return count[0]

if __name__ == '__main__':
    print(convert(sys.argv[1], sys.argv[2]), 'images')
