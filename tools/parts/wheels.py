"""Tires and rims (Enhanced): the shared tire + rim system of the parts library.

A wheel position (front left ... back right on cars; front / rear on bikes later) takes EITHER the car's own wheel
(stock, custom or sport: tire and rim in one part) OR a rim + a tire bought separately, any rim with any tire:

  rim   swaps with the position's wheel (shares its mutex bit, so the stock wheel and every other rim are out),
        needs the position's brake (the hub it bolts to), 5 lug nuts. The Steel Hubcap Rim is the pair's anchor:
        the other rims stand in for it (stands_for), so a tire that needs "a rim" needs it.
  tire  needs the rim (the anchor role; any rim meets it), covers every rim of its position (the rim waits for the
        tire to come off), one mutex bit per position shared by its 5 types, no bolts (it sits on the rim).
Both are aftermarket ("custom"), so stock part and bolt counts stay as they are. Ids: the running gear wheel range
1100-1139, position p (fl 0, fr 1, bl 2, br 3): rims 1100 + 10p + style, tires 1105 + 10p + type.

Meshes are built in PART SPACE for a wheel spot of the reference size (48 x 48 x 18 units; origin = the wheel's
middle, outer face at -z on the left, +z on the right) and fitted per axis to each vehicle's wheel_* spot, so the
diameter and width follow the car. Every tire seats on the same bead radius (BEAD) and every rim's lip sits there,
so any tire goes on any rim.

Used by tools/parts/make_wheels.py (writes the library parts), make_kit.py (fits them into the 5 kits through the
library fitting, fitlib.py) and tools/carmodels/kit.py (the same choices on the code-made cars)."""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from kitlib import Kit, box, cyl, lathe, obox, rot, torus, tube, xf

# ---------------------------------------------------------------- catalog

POSITIONS = [  # code, part-name prefix, library id prefix, spot, side (-1 left: outer face at -z)
    ('fl', 'Front Left', 'front_left', 'wheel_fl', -1),
    ('fr', 'Front Right', 'front_right', 'wheel_fr', 1),
    ('bl', 'Back Left', 'back_left', 'wheel_bl', -1),
    ('br', 'Back Right', 'back_right', 'wheel_br', 1),
]
# key, name, price factor (of the tire / rim share of the official aftermarket wheel median)
TIRES = [('whitewall', 'Whitewall Tire', 1.0), ('letters', 'Raised Letter Tire', 1.15),
         ('allterrain', 'All-Terrain Tire', 1.3), ('slick', 'Drag Slick Tire', 1.7), ('lowpro', 'Low-Profile Tire', 1.4)]
RIMS = [('steel', 'Steel Hubcap Rim', 0.8), ('chrome5', 'Chrome 5-Spoke', 1.7), ('wire', 'Wire Rim', 1.9),
        ('mag', 'Slotted Mag Rim', 1.25), ('alloy', 'Alloy Rim', 1.35)]
ANCHOR_RIM = 'Steel Hubcap Rim'
TYRE_SHARE, RIM_SHARE = 0.45, 0.55
REF = (48.0, 48.0, 18.0)          # the spot size the meshes are made for
R, W = REF[1] / 2, REF[2]         # tire radius, width
BEAD = 0.6 * R                    # where every tire seats and every rim's lip is
LUG_R = 3.8                       # lug circle (the kit brakes' studs)
WHEEL_ID0 = 1100


def tyre_id(p, t): return WHEEL_ID0 + 10 * p + 5 + t
def rim_id(p, r): return WHEEL_ID0 + 10 * p + r


def lib_id(pos, kind, key):
    """front_left_tyre_whitewall, back_right_rim_wire."""
    return f'{pos[2]}_{kind}_{key}'


def mesh_name(pos, kind, key):
    return f'^{pos[0]}{kind}_{key}'


def all_parts():
    """Every tire and rim library part: dicts with the part.json fields (without bolts and prices) + build info.
    Rims first, the anchor rim first of all (fitting order: a tire needs a rim, the other rims stand for the anchor)."""
    out = []
    for pi, pos in enumerate(POSITIONS):
        code, pre, _, spot, side = pos
        for ri, (key, name, f) in enumerate(RIMS):
            swaps = [f'{pre} Wheel'] + ([] if name == ANCHOR_RIM else [f'{pre} {ANCHOR_RIM}'])
            out.append({'id': lib_id(pos, 'rim', key), 'name': f'{pre} {name}', 'kind': 'rim', 'key': key, 'factor': f,
                        'spot': spot, 'side': side, 'mesh': mesh_name(pos, 'rim', key), 'id_hint': rim_id(pi, ri),
                        'swaps': swaps, 'needs': [f'{pre} Brake'], 'blocked_by': [], 'off_first': [], 'covers': [], 'pos': pi})
        for ti, (key, name, f) in enumerate(TIRES):
            first = TIRES[0][1]
            out.append({'id': lib_id(pos, 'tyre', key), 'name': f'{pre} {name}', 'kind': 'tyre', 'key': key, 'factor': f,  # american-spelling: keep (library ids and node names say tyre)
                        'spot': spot, 'side': side, 'mesh': mesh_name(pos, 'tyre', key), 'id_hint': tyre_id(pi, ti),  # american-spelling: keep (library ids and node names say tyre)
                        'swaps': [], 'needs': [f'{pre} {ANCHOR_RIM}'],
                        'blocked_by': [] if ti == 0 else [f'{pre} {first}'], 'off_first': [],
                        'covers': [f'{pre} {n}' for _, n, _ in RIMS], 'pos': pi})
    return out


def prices(official_rows):
    """(tire base, rim base) from the median of the official aftermarket wheels (tire + rim in one part)."""
    import statistics
    import re
    rows = [r for r in official_rows if r['custom'] and re.fullmatch(r'(Front|Back) (Left|Right) Wheel( \w+)?|Classic (Front|Back) (Left|Right) Wheel', r['name'])]
    lo = statistics.median(r['cost'][0] for r in rows)
    hi = statistics.median(r['cost'][1] for r in rows)
    return (lo, hi), len(rows)


def price_of(part, base):
    share = TYRE_SHARE if part['kind'] == 'tyre' else RIM_SHARE  # american-spelling: keep (library ids and node names say tyre)
    return [round(base[0] * share * part['factor']), round(base[1] * share * part['factor'])]


# where each rim's lug nuts are undone (h of the bolt spot, outboard of the wheel's middle): on the nuts, or on the
# hubcap / spinner hiding them
BOLT_H = {'steel': W / 2 + 2.0, 'chrome5': W / 2 + 1.4, 'wire': W / 2 + 0.3, 'mag': W / 2 + 1.9, 'alloy': W / 2 + 1.7}


def lug_bolts(side, key):
    """5 lug nuts on the rim (part space)."""
    h = BOLT_H[key]
    return [[round(LUG_R * math.cos(a), 4), round(LUG_R * math.sin(a), 4), round(side * h, 4)]
            for a in (2 * math.pi * i / 5 + math.pi / 2 for i in range(5))]

# ---------------------------------------------------------------- textures (written beside each part)

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
RUBBER_RGB = (26, 26, 28)


def _noise(a, amount, seed):
    rng = np.random.default_rng(seed)
    return np.clip(a + rng.normal(0, amount, a.shape[:2] + (1,)), 0, 255).astype(np.uint8)


def tex_sidewall(kind):
    """Outer sidewall, u around (2 repeats a turn), v from the shoulder (0) to the bead (1)."""
    w, h = 1024, 64
    img = Image.new('RGB', (w, h), RUBBER_RGB)
    d = ImageDraw.Draw(img)
    if kind == 'whitewall':
        d.rectangle([0, int(h * 0.50), w, int(h * 0.82)], fill=(236, 234, 228))
        d.rectangle([0, int(h * 0.43), w, int(h * 0.46)], fill=(214, 212, 206))     # thin pin line outside the band
    elif kind == 'letters':
        font = ImageFont.truetype(FONT, 30)
        for x0, text in ((60, 'GEARHEAD'), (560, 'RADIAL G/T')):
            d.text((x0, 9), text, font=font, fill=(240, 238, 230))
        for x0 in (380, 880):  # small raised marks between the words
            d.text((x0, 18), '60', font=ImageFont.truetype(FONT, 18), fill=(240, 238, 230))
    elif kind == 'slick':
        font = ImageFont.truetype(FONT, 20)
        for x0 in (80, 580):
            d.text((x0, 20), 'DRAG ONLY', font=font, fill=(200, 200, 196))
    elif kind == 'lowpro':
        d.rectangle([0, int(h * 0.82), w, int(h * 0.86)], fill=(52, 52, 56))           # rim protector edge
        d.rectangle([0, int(h * 0.10), w, int(h * 0.14)], fill=(150, 24, 22))          # red performance stripe
        font = ImageFont.truetype(FONT, 16)
        for x0 in (40, 540):
            d.text((x0, 22), 'GEARHEAD  PERFORMANCE  45', font=font, fill=(150, 150, 152))
    img = img.filter(ImageFilter.GaussianBlur(0.5))
    return Image.fromarray(_noise(np.asarray(img, np.float32), 3, 11))


def tex_tread(kind):
    """Tread band, u around, v across the tread (tiles)."""
    w, h = 128, 64
    img = Image.new('RGB', (w, h), (30, 30, 32))
    d = ImageDraw.Draw(img)
    groove = (10, 10, 11)
    if kind == 'whitewall':      # classic ribs: sipes across each rib
        for x in range(0, w, 8):
            for y0 in (4, 20, 36, 52):
                d.line([(x, y0), (x + 3, y0 + 8)], fill=groove, width=1)
    elif kind == 'letters':      # staggered street blocks
        for x in range(0, w, 16):
            for row, y0 in enumerate((2, 18, 34, 50)):
                xo = x + (8 if row % 2 else 0)
                d.rectangle([xo, y0, xo + 2, y0 + 12], fill=groove)
            d.line([(x, 0), (x + 6, 63)], fill=groove, width=1)
    elif kind == 'lowpro':       # directional V grooves
        for x in range(-64, w + 64, 16):
            d.line([(x, 0), (x + 20, 32), (x, 63)], fill=groove, width=3)
    elif kind == 'slick':
        pass
    img = img.filter(ImageFilter.GaussianBlur(0.4))
    return Image.fromarray(_noise(np.asarray(img, np.float32), 3, 12))


def tex_cap(kind):
    """Center caps: a disc picture (u, v across the cap)."""
    s = 64
    img = Image.new('RGB', (s, s), (210, 212, 216))
    d = ImageDraw.Draw(img)
    if kind == 'alloy':
        img = Image.new('RGB', (s, s), (30, 30, 34))
        d = ImageDraw.Draw(img)
        d.ellipse([6, 6, s - 7, s - 7], outline=(200, 200, 204), width=3)
        d.text((s // 2 - 9, s // 2 - 12), 'G', font=ImageFont.truetype(FONT, 22), fill=(200, 30, 30))
    return img


TEXTURES = {
    'sw_whitewall': lambda: tex_sidewall('whitewall'), 'sw_letters': lambda: tex_sidewall('letters'),
    'sw_slick': lambda: tex_sidewall('slick'), 'sw_lowpro': lambda: tex_sidewall('lowpro'),
    'tr_whitewall': lambda: tex_tread('whitewall'), 'tr_letters': lambda: tex_tread('letters'),
    'tr_lowpro': lambda: tex_tread('lowpro'), 'cap_alloy': lambda: tex_cap('alloy'),
}


def write_texture(name, out_dir):
    fn = f'wheel_{name}.png'
    TEXTURES[name]().save(os.path.join(out_dir, fn))
    return fn

# ---------------------------------------------------------------- uv helpers (part space: wheel axis = z)


def _unwrap(U, period):
    """Per triangle: no u jump across the seam (u wraps with this period; the texture repeats)."""
    T = U.reshape(-1, 3, 2).copy()
    u = T[:, :, 0]
    jump = (u.max(1) - u.min(1)) > period / 2
    u[jump] = np.where(u[jump] < period / 2, u[jump] + period, u[jump])
    return T.reshape(-1, 2)


def ring_uv(side, r_out, r_in, turns=2.0):
    """u around (turns repeats a turn, reading clockwise from outside), v = 0 at r_out .. 1 at r_in."""
    def f(P, N):
        th = np.arctan2(P[:, 1], P[:, 0])
        u = (th if side < 0 else -th) / (2 * math.pi) * turns
        u = np.mod(u, turns)
        r = np.hypot(P[:, 0], P[:, 1])
        v = np.clip((r_out - r) / (r_out - r_in), 0.0, 1.0)
        return _unwrap(np.column_stack([u, v]), turns)
    return f


def band_uv(side, reps, w0, w1):
    """Tread band: u around (reps tiles a turn), v across the width (z from w0 to w1)."""
    def f(P, N):
        th = np.arctan2(P[:, 1], P[:, 0])
        u = np.mod((th if side < 0 else -th) / (2 * math.pi) * reps, reps)
        v = (P[:, 2] * side - w0) / (w1 - w0)
        return _unwrap(np.column_stack([u, v]), reps)
    return f


def disc_uv(radius):
    def f(P, N):
        return np.column_stack([0.5 + P[:, 0] / (2 * radius), 0.5 - P[:, 1] / (2 * radius)])
    return f

# ---------------------------------------------------------------- shapes in part space


def lathe_w(profile, side, segs, a0=0.0, a1=2 * math.pi):
    """lathe about the wheel axis; profile [(r, h)], h > 0 = outboard (z = side * h). Walking the profile, the
    surface faces (dh, -dr): listed like round_profile (axis, out, up, back to the axis) it faces out."""
    return lathe(profile, (0, 0, 0), _axv(side), segs, a0, a1)


def _frame_at(theta, side):
    """Columns: radial, tangent, outboard axis (part space)."""
    rad = np.array([math.cos(theta), math.sin(theta), 0.0])
    tan = np.array([-math.sin(theta), math.cos(theta), 0.0])
    ax = np.array([0.0, 0.0, -1.0 if side < 0 else 1.0])
    return rad, tan, ax


def at(theta, r, h, side):
    rad, _, ax = _frame_at(theta, side)
    return rad * r + ax * h


class Mats:
    def __init__(self, k, out_dir):
        self.k, self.out = k, out_dir
        self.tex = {}

    def tex_of(self, name):
        if name not in self.tex: self.tex[name] = write_texture(name, self.out)
        return self.tex[name]

    def rubber(self, tex=None):
        return self.k.material('Rubber', (1, 1, 1) if tex else (0.09, 0.09, 0.095), tex=self.tex_of(tex) if tex else None, rubber=True)

    def chrome(self):
        from textures import chrome
        if 'chrome' not in self.tex: self.tex['chrome'] = chrome(self.out)
        return self.k.material('Chrome', (1, 1, 1), tex=self.tex['chrome'], env=True)

    def plain(self, name, rgb, tex=None):
        return self.k.material(name, rgb, tex=self.tex_of(tex) if tex else None)


# ---- tires

def tyre_profile(kind):
    """(inner sidewall, crown, outer sidewall) profiles [(r, h)], h outboard; inner from the bead up, crown across
    from inboard to outboard, outer from the shoulder down to the bead."""
    hw = W / 2
    if kind == 'slick':                      # wide, soft round shoulders, smooth
        b, sh, cw = 1.2, 4.0, hw + 1.2
        side_in = [(BEAD, -hw + 0.3), (BEAD + 2, -hw - 0.6), (R * 0.75, -hw - b - 0.4), (R - sh, -cw - 0.2), (R - 1.4, -cw + 0.6)]
        crown = [(R - 1.4, -cw + 0.6), (R - 0.4, -cw + 2.2), (R, -cw + 4.0), (R, cw - 4.0), (R - 0.4, cw - 2.2), (R - 1.4, cw - 0.6)]
    elif kind == 'lowpro':                   # straight sidewall, sharp square shoulder, flat wide tread
        b, sh = 0.2, 1.2
        side_in = [(BEAD, -hw + 0.2), (BEAD + 1.0, -hw - 0.5), (R * 0.82, -hw - b), (R - sh, -hw - 0.05), (R - 0.3, -hw + 0.25)]
        crown = [(R - 0.3, -hw + 0.25), (R, -hw + 0.9), (R, hw - 0.9), (R - 0.3, hw - 0.25)]
    elif kind == 'allterrain':               # carcass under the blocks (blocks added on top)
        b = 0.9
        side_in = [(BEAD, -hw + 0.3), (BEAD + 1.6, -hw - 0.5), (R * 0.78, -hw - b), (R - 3.2, -hw - 0.4), (R - 1.9, -hw + 0.6)]
        crown = [(R - 1.9, -hw + 0.6), (R - 1.5, -hw + 2.0), (R - 1.4, -hw + 3.0), (R - 1.4, hw - 3.0), (R - 1.5, hw - 2.0), (R - 1.9, hw - 0.6)]
    else:                                    # whitewall / letters: round-shouldered street tires with grooves
        b = 0.8 if kind == 'whitewall' else 0.6
        sh = 2.6 if kind == 'whitewall' else 2.0
        side_in = [(BEAD, -hw + 0.3), (BEAD + 1.6, -hw - 0.5), (R * 0.79, -hw - b), (R - sh, -hw - 0.3), (R - 0.7, -hw + 0.9)]
        g = [-0.22, 0.0, 0.22] if kind == 'whitewall' else [-0.15, 0.15]   # groove centers (of the width)
        crown = [(R - 0.7, -hw + 0.9), (R - 0.15, -hw + 2.0)]
        for c in g:
            z = c * W
            crown += [(R, z - 0.9), (R - 0.9, z - 0.45), (R - 0.9, z + 0.45), (R, z + 0.9)]
        crown += [(R - 0.15, hw - 2.0), (R - 0.7, hw - 0.9)]
    side_out = [(r, -h) for r, h in reversed(side_in)]
    return side_in, crown, side_out


def build_tyre(kind, side, M, segs=36):
    """[(tris, material, uv)] of one tire (part space)."""
    side_in, crown, side_out = tyre_profile(kind)
    hw = W / 2
    out = []
    if kind == 'allterrain': segs = 30   # mostly under the blocks
    out.append((lathe_w(side_in, side, segs), M.rubber(), None))
    tread_tex = {'whitewall': 'tr_whitewall', 'letters': 'tr_letters', 'lowpro': 'tr_lowpro'}.get(kind)
    c0, c1 = crown[0][1], crown[-1][1]
    out.append((lathe_w(crown, side, 64 if kind == 'slick' else segs), M.rubber(tread_tex),
                band_uv(side, 24, c0, c1) if tread_tex else None))
    sw_tex = {'whitewall': 'sw_whitewall', 'letters': 'sw_letters', 'slick': 'sw_slick', 'lowpro': 'sw_lowpro'}.get(kind)
    r_top = side_out[0][0]
    out.append((lathe_w(side_out, side, segs), M.rubber(sw_tex), ring_uv(side, r_top, BEAD) if sw_tex else None))
    if kind == 'allterrain':
        out += allterrain_blocks(side, M)
    if kind == 'lowpro':   # rim protector ridge just above the bead
        out.append((lathe_w([(BEAD + 0.9, hw + 0.45), (BEAD + 1.5, hw + 0.95), (BEAD + 2.3, hw + 0.75), (BEAD + 2.6, hw + 0.4)], side, segs), M.rubber(), None))
    return out


def allterrain_blocks(side, M, n=20):
    """Big staggered tread blocks: 2 center rows + shoulder blocks running down onto the sidewall."""
    T = []
    hw = W / 2
    for i in range(n):
        th = 2 * math.pi * i / n
        for row, (hc, wid, ln, stag) in enumerate(((-2.4, 3.8, 4.0, 0.0), (2.4, 3.8, 4.0, 0.5))):
            t = th + stag * 2 * math.pi / n
            rad, tan, ax = _frame_at(t, side)
            Rm = np.column_stack([rad, tan, ax])
            c = rad * (R - 0.85) + ax * hc
            T.append(xf(box((-0.85, -ln / 2, -wid / 2), (0.85, ln / 2, wid / 2)), Rm, c))
        for sgn, stag in ((-1, 0.5), (1, 0.0)):   # shoulder lugs
            t = th + stag * 2 * math.pi / n
            rad, tan, ax = _frame_at(t, side)
            Rm = np.column_stack([rad, tan, ax])
            c = rad * (R - 1.7) + ax * sgn * (hw - 1.1)
            T.append(xf(box((-1.75, -2.2, -1.6), (1.75, 2.2, 1.6)), Rm, c))
    return [(np.concatenate(T), M.rubber(), None, 20.0)]

# ---- rims


def rim_base(side, M, lip_mat, face_h, segs=32, barrel=None):
    """Barrel (dark, inside the tire), lip (at the bead, standing out past the tire a little) and the hidden hub
    pad that bolts to the brake (reaches back to the brake on every car)."""
    hw = W / 2
    out = []
    bar = barrel if barrel is not None else M.plain('RimBarrel', (0.20, 0.20, 0.22))
    # barrel: inside surface seen through the spokes (normals inward: profile listed outboard -> inboard)
    out.append((lathe_w([(BEAD - 0.6, hw + 0.2), (BEAD - 1.2, hw - 2.0), (BEAD - 0.6, -hw + 0.2)], side, 24), bar, None))
    # lip: a rolled edge from inside the bead to just outside it, standing proud of the tire
    lip = [(BEAD - 0.9, hw - 0.2), (BEAD - 0.6, hw + 0.75), (BEAD + 0.2, hw + 1.05), (BEAD + 0.95, hw + 0.6), (BEAD + 0.5, hw - 0.6)][::-1]
    out.append((lathe_w(lip, side, segs), lip_mat, None))
    # inner lip (inboard edge of the barrel)
    out.append((lathe_w([(BEAD + 0.5, -hw + 0.4), (BEAD + 0.2, -hw - 0.3), (BEAD - 0.6, -hw + 0.2)][::-1], side, 24), bar, None))
    # hub pad: from the face back through the brake's hat (hidden behind the face)
    out.append((cyl((0, 0, -side * 0.35 * W), _axv(side), 6.6, face_h + 0.35 * W, segs=12), bar, None))
    return out


def _axv(side):
    return (0, 0, -1.0 if side < 0 else 1.0)


def lug_nuts(side, M, h, mat=None):
    T = []
    for a in (2 * math.pi * i / 5 + math.pi / 2 for i in range(5)):
        c = at(a, LUG_R, h, side)
        T.append(cyl(tuple(c), _axv(side), 0.62, 1.0, segs=6))
    return [(np.concatenate(T), mat if mat is not None else M.chrome(), None)]


def spoke(p0, p1, w0, w1, t, side):
    """A tapered flat spoke from p0 to p1 (width w0 -> w1, thickness t along the axis)."""
    p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
    d = p1 - p0
    L = np.linalg.norm(d)
    dirv = d / L
    ax = np.array(_axv(side))
    sidev = np.cross(ax, dirv); sidev /= np.linalg.norm(sidev)
    up = np.cross(dirv, sidev)
    corners = []
    for s_, w in ((0, w0), (1, w1)):
        c = p0 + d * s_
        for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            corners.append(c + sidev * a * w / 2 + up * b * t / 2)
    C = np.array(corners)
    quads = [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    T = []
    for a, b, c, dd in quads:
        T += [[C[a], C[b], C[c]], [C[a], C[c], C[dd]]]
    T = np.array(T)
    # outward winding check: the box center must be behind each face
    cen = C.mean(0)
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    flip = np.einsum('ij,ij->i', n, T[:, 0] - cen) < 0
    T[flip] = T[flip][:, ::-1]
    return T


def build_rim(key, side, M):
    hw = W / 2
    chrome = M.chrome()
    out = []
    if key == 'steel':
        steel = M.plain('SteelWheel', (0.10, 0.10, 0.11))
        out += rim_base(side, M, steel, hw + 0.2)
        # pressed steel face: a dished disc with 8 small vent holes suggested by dark dimples, and a full chrome hubcap
        out.append((lathe_w([(BEAD - 0.6, hw + 0.2), (BEAD - 2.0, hw + 0.1), (BEAD - 3.2, hw - 0.4), (0.0, hw - 0.4)], side, 32), steel, None))
        cap = [(0.0, hw + 2.2), (4.0, hw + 2.0), (7.2, hw + 1.4), (8.0, hw + 1.25), (8.4, hw + 1.6), (10.4, hw + 0.8),
               (BEAD - 2.6, hw + 0.15), (BEAD - 2.7, hw - 0.2)]
        out.append((lathe_w(list(reversed(cap)), side, 36), chrome, None))
        for i in range(8):   # trim slots in the outer ring of the cap
            a = 2 * math.pi * (i + 0.5) / 8
            rad, tan, ax = _frame_at(a, side)
            c = rad * (BEAD - 4.4) + ax * (hw + 0.55)
            out.append((xf(box((-0.6, -1.3, -0.25), (0.6, 1.3, 0.25)), np.column_stack([rad, tan, ax]), c), M.plain('Dark', (0.06, 0.06, 0.07)), None))
    elif key == 'chrome5':
        out += rim_base(side, M, chrome, hw + 0.2)
        # shallow dish behind the spokes (dark), hub, 5 wide tapered spokes, center cap, chrome lug nuts
        out.append((lathe_w([(BEAD - 1.2, hw - 1.6), (6.0, hw - 1.4), (0.0, hw - 1.4)], side, 32), M.plain('RimBarrel', (0.20, 0.20, 0.22)), None))
        out.append((lathe_w([(0, hw - 1.0), (6.2, hw - 1.0), (6.6, hw - 0.2), (6.4, hw + 0.4), (0, hw + 0.4)], side, 32), chrome, None))
        for i in range(5):
            a = 2 * math.pi * i / 5 + math.pi / 2 + math.pi / 5
            out.append((spoke(at(a, 5.6, hw + 0.1, side), at(a, BEAD - 0.6, hw + 0.4, side), 3.2, 4.6, 1.4, side), chrome, None))
        out.append((lathe_w([(0, hw + 1.6), (1.6, hw + 1.5), (2.4, hw + 0.9), (2.5, hw + 0.3)][::-1], side, 20), chrome, None))
        out += lug_nuts(side, M, hw + 0.4)
    elif key == 'wire':
        out += rim_base(side, M, chrome, hw + 0.2)
        hub0, hub1 = hw - 3.2, hw + 0.6
        out.append((lathe_w([(0, hub0), (4.2, hub0), (4.4, hub1 - 0.6), (3.2, hub1), (0, hub1)], side, 24), chrome, None))
        # laced spokes: 3 layers, crossing (tangential lacing), thin round wires
        n = 20
        T = []
        for layer, (h_hub, h_rim, cross) in enumerate(((hub0 + 0.6, hw - 0.4, 1), (hub0 + 0.6, hw - 0.4, -1), (hub1 - 0.8, hw + 0.2, 0))):
            for i in range(n if layer < 2 else 10):
                a = 2 * math.pi * (i + 0.5 * layer) / (n if layer < 2 else 10)
                p0 = at(a, 3.9, h_hub, side)
                p1 = at(a + cross * 0.42, BEAD - 1.0, h_rim, side)
                T.append(tube([p0, p1], 0.22, segs=4, caps=False, smooth=False))
        out.append((np.concatenate(T), chrome, None))
        # knock-off spinner: 3 ears
        out.append((lathe_w([(0, hub1 - 0.2), (2.4, hub1 - 0.2), (2.4, hub1 + 0.9), (1.8, hub1 + 1.3), (0, hub1 + 1.3)], side, 16), chrome, None))
        for i in range(3):
            a = 2 * math.pi * i / 3 + math.pi / 2
            out.append((spoke(at(a, 1.6, hub1 + 0.9, side), at(a, 5.4, hub1 + 0.5, side), 1.6, 0.9, 0.8, side), chrome, None))
    elif key == 'mag':
        mag = M.plain('Magnesium', (0.60, 0.61, 0.63))
        out += rim_base(side, M, chrome, hw + 0.2)
        out.append((lathe_w([(BEAD - 1.1, hw - 1.6), (0.0, hw - 1.6)], side, 30), M.plain('Dark', (0.06, 0.06, 0.07)), None))   # seen through the slots
        # cast face: full center disc and outer ring, 5 slotted sectors between them (the slots show the dark barrel)
        n_slots = 5
        r_in, r_out = 7.2, BEAD - 2.0
        out.append((lathe_w([(0, hw - 0.2), (r_in + 0.3, hw - 0.2), (r_in + 0.3, hw + 0.4), (r_in - 0.6, hw + 0.9), (0, hw + 0.9)], side, 30), mag, None))
        out.append((lathe_w([(r_out - 0.2, hw - 0.4), (r_out - 0.2, hw + 0.4), (BEAD - 0.7, hw + 0.5), (BEAD - 0.7, hw - 0.4)][::-1], side, 40), mag, None))
        slot = 2 * math.pi / n_slots * 0.42
        for i in range(n_slots):
            a0 = 2 * math.pi * i / n_slots + slot / 2
            a1 = 2 * math.pi * (i + 1) / n_slots - slot / 2
            prof = [(r_in, hw - 0.6), (r_in, hw + 0.4), (r_out, hw + 0.3), (r_out, hw - 0.6)][::-1]
            sector = lathe_w(prof, side, 30, a0, a1)
            out.append((sector, mag, None))
            for a in (a0, a1):   # close the slot walls
                rad, tan, ax = _frame_at(a, side)
                q = [rad * r_in + ax * (hw - 0.6), rad * r_out + ax * (hw - 0.6), rad * r_out + ax * (hw + 0.3), rad * r_in + ax * (hw + 0.4)]
                wall = np.array([[q[0], q[1], q[2]], [q[0], q[2], q[3]]])
                if (a == a0) == (side < 0): wall = wall[:, ::-1]
                out.append((wall, mag, None))
        out.append((lathe_w([(0, hw + 1.6), (1.8, hw + 1.5), (2.6, hw + 1.0), (2.7, hw + 0.8)][::-1], side, 20), chrome, None))
        out += lug_nuts(side, M, hw + 0.9)
    elif key == 'alloy':
        alu = M.plain('Alloy', (0.74, 0.76, 0.80))
        out += rim_base(side, M, alu, hw + 0.2, barrel=M.plain('RimBarrel', (0.26, 0.26, 0.28)))
        # 5 twin spokes (10), slight concave: spokes run from the hub out and forward to the lip
        out.append((lathe_w([(0, hw - 0.6), (5.8, hw - 0.6), (6.2, hw + 0.2), (5.6, hw + 0.7), (0, hw + 0.7)], side, 30), alu, None))
        for i in range(5):
            a = 2 * math.pi * i / 5 + math.pi / 2
            for d in (-0.13, 0.13):
                out.append((spoke(at(a + d * 0.6, 5.4, hw + 0.2, side), at(a + d, BEAD - 0.5, hw + 0.75, side), 1.8, 1.4, 1.1, side), alu, None))
        out.append((cyl((0, 0, side * (hw + 0.7)), _axv(side), 2.6, 0.5, segs=20), M.plain('CapAlloy', (1, 1, 1), 'cap_alloy'), disc_uv(2.6)))
        out += lug_nuts(side, M, hw + 0.7, M.plain('Alloy', (0.74, 0.76, 0.80)))
    return out


def build(part, k, out_dir):
    """Meshes of one library part into Kit k (node part['mesh'])."""
    M = Mats(k, out_dir)
    pieces = build_tyre(part['key'], part['side'], M) if part['kind'] == 'tyre' else build_rim(part['key'], part['side'], M)  # american-spelling: keep (library ids and node names say tyre)
    k.mesh(part['mesh'], pieces)
    return pieces
