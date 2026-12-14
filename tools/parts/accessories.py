"""The class accessories of the parts library: one part per accessory that fits a whole class of vehicles (a hood
scoop for every muscle car, a tonneau cover for every pickup, a bull bar for every truck and SUV...).

Each entry of CATALOG is built here in its own space (x to the back, y up, z to the right; 64 units = 1 m; origin =
the middle of its mount spot) at the reference size of its spot (REF), and make_accessories.py writes it to
data/parts/library/acc_<key>/. The game fits it to each vehicle (src/partlib.cpp fit_part): the spot is measured on
the vehicle's own body (add_body_spots), the part scaled to it ("fit" stretches to the box, "uniform" keeps its
shape, "axles" puts each half on its axle and each side on its side, "pairs" puts the left half on the spot's left
end and the right half on the right), and "conform" bends it onto the body's top or side surface.

Ids 1200-1299 (the class accessories' kit range, any tab): CATALOG ids never change once shipped (saves refer to
them). Classes: any one of the vehicle's classes / tags (src/partlib.cpp vehicle_classes: car.json class and tags,
type, era by year, and VEHICLES below written to parts/library/classes.json). Slots: parts of one slot never go on
the same vehicle together (one hood scoop, one front bar...); clashes: other slots it can't share with."""
import math

import numpy as np

from kitlib import box, rbox, cyl, lathe, torus, sphere, tube, sweep, extrude, rounded_rect, xf, rot, obox, grid_tris, clean

# ---------------------------------------------------------------- spots: the reference size each part is made for

REF = {
    'hood_center': (32, 10, 34), 'hood_rear': (28, 10, 56), 'hood_front': (26, 10, 110), 'cowl': (8, 8, 130),
    'front_bar': (12, 66, 125), 'chin': (18, 4, 120), 'nose': (10, 28, 130), 'tail': (14, 46, 113),
    'tail_low': (16, 5, 118), 'deck_rear': (11, 12, 100), 'rear_window': (26, 22, 104), 'roof_top': (80, 8, 80),
    'roof_front': (16, 8, 100), 'roof_rear': (14, 8, 90), 'roof_center': (10, 8, 10), 'visor': (14, 4, 120),
    'mirrors': (14, 16, 140), 'snorkel': (56, 50, 10), 'dash_cam': (5, 5, 5), 'gauge_pod': (8, 10, 7),
    'rockers': (220, 50, 130), 'wheels': (220, 50, 140), 'arches': (220, 50, 140), 'under_front': (75, 4, 80),
    'bed_box': (106, 26, 90), 'bed_front': (12, 26, 90), 'front_seats': (45, 42, 100), 'seat_backs': (6, 27, 100),
    'cabin': (110, 80, 105), 'console': (14, 16, 8), 'steering': (3.4, 26.4, 26.4), 'under_dash': (10, 4, 14),
    'bike_front': (12, 11, 30), 'bike_bars': (18, 6, 44),
    # semi trailers (src/partlib.cpp add_body_spots, kind semi_trailer)
    'tr_bumper': (10, 40, 140), 'tr_flaps': (4, 50, 154), 'tr_kingpin': (16, 8, 16), 'tr_markers': (990, 9, 160),
    'tr_skirts': (400, 60, 152), 'tr_under': (60, 26, 60), 'tr_box': (70, 24, 30), 'tr_tail': (40, 240, 150),
    'tr_deck': (900, 16, 156), 'cab_back': (24, 24, 72),
}

# ---------------------------------------------------------------- materials (made when first used, so a part's
# file only lists the pictures it draws)

PALETTE = {
    'chrome': ('Chrome', (1, 1, 1), 'chrome', dict(env=True)),
    'black': ('Black', (0.07, 0.07, 0.08), None, {}),
    'satin': ('Satin', (0.13, 0.13, 0.14), None, {}),
    'dark': ('Dark', (0.20, 0.21, 0.22), None, {}),
    'steel': ('Steel', (0.56, 0.57, 0.59), None, {}),
    'alu': ('Alu', (0.80, 0.82, 0.85), None, {}),
    'rubber': ('Rubber', (0.09, 0.09, 0.095), None, dict(rubber=True)),
    'paint': ('MultiMatPaint', (1.0, 0.99, 0.17), None, dict(paint=True)),
    'red': ('Red', (0.72, 0.08, 0.06), None, {}),
    'orange': ('Orange', (0.95, 0.42, 0.06), None, {}),
    'olive': ('Olive', (0.30, 0.34, 0.20), None, {}),
    'yellow': ('Yellow', (0.95, 0.76, 0.12), None, {}),
    'glass': ('Glass', (0.60, 0.70, 0.76), None, {}),
    'mirror': ('Mirror', (0.78, 0.84, 0.90), None, {}),
    'lamp': ('Lamp', (1.0, 0.97, 0.82), None, {}),
    'fog': ('Lamp', (1.0, 0.86, 0.36), None, {}),
    'lens_red': ('TailLens', (0.80, 0.06, 0.05), None, {}),
    'blue': ('Blue', (0.08, 0.22, 0.62), None, {}),
    'hlens': ('HeadLens', (1, 1, 1), 'headlight_lens', {}),
    'carbon': ('Carbon', (1, 1, 1), 'carbon', {}),
    'liner': ('Liner', (1, 1, 1), 'liner', {}),
    'tonneau': ('Vinyl', (1, 1, 1), 'tonneau', {}),
    'diamond': ('TreadPlate', (1, 1, 1), 'diamond', {}),
    'ribs': ('Rubber', (1, 1, 1), 'ribs', dict(rubber=True)),
    'led': ('LedLens', (1, 1, 1), 'led', {}),
    'amber': ('AmberLens', (1, 1, 1), 'amber', {}),
    'cover': ('LampCover', (1, 1, 1), 'lamp_cover', {}),
    'canvas': ('Canvas', (1, 1, 1), 'canvas', {}),
    'sidewall': ('Rubber', (1, 1, 1), 'sidewall', dict(rubber=True)),
    'tread': ('Rubber', (1, 1, 1), 'tread', dict(rubber=True)),
    'gauges': ('Gauges', (1, 1, 1), 'gauges', {}),
    'cbface': ('RadioFace', (1, 1, 1), 'cb_face', {}),
    'wood': ('Wood', (1, 1, 1), 'wood', {}),
    'leather': ('Leather', (1, 1, 1), 'leather', {}),
    'ball8': ('EightBall', (1, 1, 1), 'eight_ball', {}),
    'webbing': ('Webbing', (1, 1, 1), 'webbing', {}),
    'suede': ('Cloth', (1, 1, 1), 'suede', {}),
    'cloth': ('Cloth', (1, 1, 1), 'suede', {}),
    'vinyl': ('Vinyl', (1, 1, 1), 'vinyl', {}),
    'mudflap': ('Rubber', (1, 1, 1), 'mudflap', dict(rubber=True)),
    'bra': ('Vinyl', (1, 1, 1), 'bra', {}),
    'kayak': ('Kayak', (1, 1, 1), 'kayak', {}),
}


class Mats:
    """m.chrome, m.black...: each a Kit material, registered on first use. tex: picture name -> file name."""

    def __init__(self, kit, tex):
        self._k, self._t, self._made = kit, tex, {}

    def __getattr__(self, key):
        if key.startswith('_'): raise AttributeError(key)
        if key not in self._made:
            name, rgb, tex, kw = PALETTE[key]
            self._made[key] = self._k.material(name, rgb, tex=self._t[tex] if tex else None, **kw)
        return self._made[key]


# ---------------------------------------------------------------- uv helpers

def puv(au, av, size_u, size_v, ou=0.0, ov=0.0):
    """Planar uv from two axes (0 x, 1 y, 2 z) over the given sizes."""
    return lambda P, N: np.column_stack([(P[:, au] - ou) / size_u + 0.5, (P[:, av] - ov) / size_v + 0.5])


def disc(center, axis, radius):
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    h = np.array([0, 1, 0]) if abs(a[1]) < 0.9 else np.array([1, 0, 0])
    u = np.cross(a, h); u /= np.linalg.norm(u); v = np.cross(a, u)
    c = np.asarray(center, float)
    return lambda P, N: np.column_stack([0.5 + (P - c) @ u / (2 * radius), 0.5 + (P - c) @ v / (2 * radius)])


# ---------------------------------------------------------------- shared shapes

def hexhead(m, p, axis, r=0.75, h=0.55, mat=None):
    """A hex bolt head standing on p along axis; returns (piece, the bolt point on its top)."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    P = cyl(tuple(p), tuple(a), r, h, segs=6)
    return (P, mat if mat is not None else m.steel, None), tuple(np.asarray(p, float) + a * h)


def bolts_on(m, pts, axis=(0, 1, 0), r=0.75, mat=None):
    pieces, out = [], []
    for p in pts:
        pc, b = hexhead(m, p, axis, r, mat=mat)
        pieces.append(pc); out.append(b)
    return pieces, out


def round_lamp(m, c, facing, r, depth, lens='lamp', housing='black', ring='chrome', cover=False):
    """A round lamp facing `facing` (unit axis) with its back at c: housing can, chrome ring, lens, optional cover."""
    f = np.asarray(facing, float); f /= np.linalg.norm(f)
    c = np.asarray(c, float)
    P = [(lathe([(0, 0), (r * 0.7, 0), (r, depth * 0.45), (r, depth), (0, depth)], tuple(c), tuple(f), 22),
          getattr(m, housing), None),
         (torus(tuple(c + f * depth), tuple(f), r * 0.93, r * 0.12, segs=26, rsegs=6), getattr(m, ring), None)]
    face = c + f * (depth + 0.02)
    lens_mat = getattr(m, 'cover' if cover else lens)
    P.append((lathe([(0, 0.25 * r), (r * 0.86, 0.05 * r), (r * 0.86, 0)], tuple(face), tuple(f), 22), lens_mat,
              disc(face, f, r * 0.86)))
    return P


def tire(m, c, axis, r, w, rim=0.62):
    """A tire with a steel wheel (for spares): lathed rubber with the sidewall picture, tread band."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    c = np.asarray(c, float)
    prof = [(r * rim, -w / 2), (r * 0.92, -w / 2), (r, -w * 0.32), (r, w * 0.32), (r * 0.92, w / 2), (r * rim, w / 2)]
    body = lathe(prof, tuple(c), tuple(a), 32)
    P = [(body, m.tread, lambda P_, N_: np.column_stack([np.arctan2(*(P_ - c)[:, [0, 1]].T) / math.pi * 4, (P_ - c) @ a / w + 0.5]))]
    for s in (-1, 1):
        face = c + a * s * w / 2
        ring = lathe([(r * rim, 0), (r * 0.94, 0)], tuple(face), tuple(a * s), 32)
        P.append((ring, m.sidewall, disc(face, a * s, r)))
        P.append((lathe([(0, 0.0), (r * rim, 0.0)], tuple(face - a * s * 0.6), tuple(a * s), 24), m.sidewall,
                  disc(face, a * s, r)))
    return P


def arch_band(cx, cy, r0, r1, z0, z1, a0=0.15, a1=math.pi - 0.15, n=16):
    """A flat arch band (a flare's lip) round (cx, cy) from radius r0 to r1, angles a0..a1 measured from the front
    (-x) over the top, pushed out from z0 to z1."""
    pts = [(cx - r1 * math.cos(a), cy + r1 * math.sin(a)) for a in np.linspace(a0, a1, n)]
    pts += [(cx - r0 * math.cos(a), cy + r0 * math.sin(a)) for a in np.linspace(a1, a0, n)]
    return extrude(pts, z0, z1, bevel=min(0.5, abs(z1 - z0) * 0.3))


def shell_grid(fx, nx, nz, x0, x1, z0, z1):
    """A surface y = fx(x, z) over a grid, as triangles facing up."""
    xs = np.linspace(x0, x1, nx); zs = np.linspace(z0, z1, nz)
    G = np.array([[(x, fx(x, z), z) for z in zs] for x in xs])
    return grid_tris(G, flip=False)


def slab(fx, nx, nz, x0, x1, z0, z1, t):
    """A thin plate following y = fx(x, z), t thick, edges closed."""
    xs = np.linspace(x0, x1, nx); zs = np.linspace(z0, z1, nz)
    top = np.array([[(x, fx(x, z), z) for z in zs] for x in xs])
    bot = top.copy(); bot[..., 1] -= t
    out = [grid_tris(top, flip=False), grid_tris(bot, flip=True)]
    for edge_t, edge_b, fl in ((top[0], bot[0], True), (top[-1], bot[-1], False), (top[:, 0], bot[:, 0], False),
                               (top[:, -1], bot[:, -1], True)):
        out.append(grid_tris(np.array([edge_t, edge_b]), flip=fl))
    return clean(np.concatenate(out))


def mirror_pieces(pieces):
    """The same pieces mirrored left <-> right (z -> -z), winding kept outward."""
    out = []
    for T, mat, uv in pieces:
        M = np.asarray(T, float).copy(); M[..., 2] = -M[..., 2]
        out.append((M[:, ::-1], mat, uv))
    return out


def both_sides(build):
    """build() makes the right-hand (+z) pieces and bolts; returns them with their mirror on the left."""
    P, B = build()
    return P + mirror_pieces(P), B + [(b[0], b[1], -b[2]) for b in B]


# ================================================================= builders: (m, S) -> (pieces, bolts), S = REF size

# ---- hood

def shaker(m, S):
    """Shaker scoop: a painted scoop on the air cleaner, standing up through a hole in the hood on a rubber seal."""
    L, H, W = S
    y0 = -H / 2
    P = [(lathe([(0, 0), (10.5, 0), (10.5, 1.0), (9.5, 1.3), (0, 1.3)], (0, y0 - 0.4, 0), (0, 1, 0), 28), m.rubber, None),
         (cyl((0, y0 + 0.8, 0), (0, 1, 0), 9.2, 1.4, fillet=0.4, segs=28), m.chrome, None)]
    body = rbox((-10, y0 + 2.0, -8.5), (11, y0 + 8.6, 8.5), 2.8, steps=3)
    P.append((body, m.paint, puv(0, 2, 22, 18)))
    # the inlet facing forward: a dark mouth with a chrome lip
    mouth = rbox((-11.2, y0 + 3.4, -6.8), (-9.0, y0 + 7.4, 6.8), 1.4)
    P.append((mouth, m.black, None))
    lip = [(-11.3, y0 + 3.2 + 4.4 * (0.5 + 0.5 * math.sin(a)), 7.0 * math.cos(a)) for a in np.linspace(0, 2 * math.pi, 33)]
    P.append((tube(lip, 0.35, segs=6, smooth=False, caps=False), m.chrome, None))
    P.append((rbox((-4, y0 + 8.4, -1.2), (9, y0 + 8.9, 1.2), 0.25), m.black, None))   # the stripe on top
    pc, b = hexhead(m, (3.5, y0 + 8.6, 0), (0, 1, 0), r=1.4, h=0.9, mat=m.chrome)       # the wing nut
    P.append(pc)
    P.append((cyl((3.5, y0 + 9.4, 0), (1, 0, 0), 0.4, 3.0), m.chrome, None))
    sp, sb = bolts_on(m, [(-6, y0 + 2.15, 7.0), (8, y0 + 2.15, -7.0)])
    return P + sp, [b] + sb


def cowl_scoop(m, S):
    """Cowl induction scoop: a raised duct along the hood's back half, open toward the windshield."""
    L, H, W = S
    y0 = -H / 2
    secs = []
    for t in np.linspace(0, 1, 12):
        x = -L / 2 + t * L
        h = 0.6 + 4.4 * min(1.0, t * 1.4)
        w = 14 - 3 * t
        secs.append([(x, y0 + ph * h, pz * w) for pz, ph in
                     [(-1, 0), (-0.96, 0.6), (-0.8, 0.95), (-0.5, 1.0), (0.5, 1.0), (0.8, 0.95), (0.96, 0.6), (1, 0)]])
    G = np.array(secs)
    P = [(grid_tris(G), m.paint, puv(0, 2, L, 30))]
    back = G[-1]
    mouth = np.array([[back[j], back[j + 1], (back[0] + back[-1]) / 2 + (0, 0.3, 0)] for j in range(len(back) - 1)])
    P.append((clean(mouth[:, ::-1]), m.black, None))
    for k in range(4):   # grille bars across the opening
        y = y0 + 1.0 + k * 0.95
        P.append((cyl((L / 2 - 0.2, y, -9.5), (0, 0, 1), 0.22, 19.0, segs=6), m.chrome, None))
    sp, sb = bolts_on(m, [(-L / 2 + 4, y0 + 0.62, -12.0), (-L / 2 + 4, y0 + 0.62, 12.0), (L / 2 - 4, y0 + 0.5, -10.4),
                          (L / 2 - 4, y0 + 0.5, 10.4)])
    return P + sp, sb


def ram_air(m, S):
    """Ram-air scoop: a low pad with two rounded nostrils facing forward, black mesh in each."""
    L, H, W = S
    y0 = -H / 2
    P = [(rbox((-12, y0 - 0.2, -13), (12, y0 + 1.6, 13), 1.2, steps=3), m.paint, puv(0, 2, 24, 26))]
    for zc in (-6.0, 6.0):
        secs = []
        for t in np.linspace(0, 1, 10):
            x = -11 + t * 20
            h = 4.2 * (1 - t * 0.75)
            w = 4.8 * (1 - t * 0.35)
            secs.append([(x, y0 + 1.4 + h * (0.5 + 0.5 * math.sin(a)), zc + w * math.cos(a)) for a in np.linspace(0, math.pi, 9)])
        G = np.array(secs)
        P.append((grid_tris(G, flip=True), m.paint, puv(0, 2, 24, 26)))
        front = G[0]
        P.append((clean(np.array([[front[j], front[j + 1], front.mean(0) + (0.8, 0, 0)] for j in range(len(front) - 1)])), m.black, None))
        P.append((tube([tuple(p) for p in front], 0.3, segs=6, smooth=False, caps=False), m.chrome, None))
    sp, sb = bolts_on(m, [(-9, y0 + 1.62, -11), (-9, y0 + 1.62, 11), (9, y0 + 1.62, -11), (9, y0 + 1.62, 11)], r=0.6)
    return P + sp, sb


def naca(m, S):
    """NACA duct: a thin flush plate with the curved-wall duct sunk into it."""
    L, H, W = S
    y0 = -H / 2
    plate = extrude(rounded_rect(26, 16, 3.0, steps=4), -0.5, 0.5)    # in x-y, pushed along z: turn it flat
    plate = xf(plate, rot('x', -math.pi / 2), (0, y0 + 0.5, 0))
    P = [(plate, m.paint, puv(0, 2, 26, 16))]
    # duct outline: narrow at the front, curving wide at the back (the classic NACA planform)
    out = []
    for t in np.linspace(0, 1, 14):
        x = -10 + t * 18
        out.append((x, 1.0 + 5.0 * t ** 1.8))
    duct = [(x, -w) for x, w in out] + [(x, w) for x, w in reversed(out)]
    floor = extrude([(p[0], p[1]) for p in duct], -0.15, 0.15)
    floor = xf(floor, rot('x', -math.pi / 2), (0, y0 + 1.05, 0))
    P.append((floor, m.black, None))
    rim = [(x, y0 + 1.25, w) for x, w in out] + [(x, y0 + 1.25, -w) for x, w in reversed(out)]
    P.append((tube(rim, 0.22, segs=6, smooth=False, caps=False), m.dark, None))
    sp, sb = bolts_on(m, [(-11, y0 + 1.0, -6), (-11, y0 + 1.0, 6), (11, y0 + 1.0, -6), (11, y0 + 1.0, 6)], r=0.5, mat=m.chrome)
    return P + sp, sb


def hood_pins(m, S):
    """Hood pins: a chrome pin through each front corner of the hood, the flip clip on its lanyard."""
    L, H, W = S
    y0 = -H / 2

    def right():
        z = W / 2 - 12
        P = [(rbox((-1.7, y0 - 0.1, z - 1.3), (1.7, y0 + 0.35, z + 1.3), 0.15), m.chrome, None),
             (cyl((0, y0 + 0.35, z), (0, 1, 0), 0.35, 1.6), m.chrome, None),
             (torus((0, y0 + 1.4, z), (1, 0, 0), 0.7, 0.12, segs=16, rsegs=5), m.chrome, None),
             (tube([(0, y0 + 1.4, z + 0.7), (0.9, y0 + 0.6, z + 1.1), (1.8, y0 + 0.45, z + 0.4)], 0.08, segs=5), m.red, None)]
        pcs, bs = bolts_on(m, [(-1.15, y0 + 0.35, z), (1.15, y0 + 0.35, z)], r=0.3, mat=m.chrome)
        return P + pcs, bs
    return both_sides(right)


def hood_bra(m, S):
    """Hood bra: black vinyl over the hood's front edge, the hem curling down over the nose, a V cut at the back."""
    L, H, W = S
    y0 = -H / 2
    x0, x1 = -L / 2 - 1.0, L / 2

    def back_edge(z):
        return x1 - 6.0 * (abs(z) / (W / 2)) ** 1.5 - 3.0
    nx, nz = 10, 24
    zs = np.linspace(-W / 2, W / 2, nz)
    rows = []
    for i, t in enumerate(np.linspace(0, 1, nx)):
        rows.append([(x0 + (back_edge(z) - x0) * t, y0 + 0.35, z) for z in zs])
    top = np.array(rows)
    lip = np.array([[(x0 - 0.6 * math.sin(a), y0 + 0.35 - 4.0 * a / (math.pi / 2), z) for z in zs]
                    for a in np.linspace(math.pi / 2, 0.05, 5)])
    G = np.concatenate([lip, top])
    under = G.copy(); under[..., 1] -= 0.3
    T = np.concatenate([grid_tris(G), grid_tris(under, flip=True)])
    P = [(T, m.bra, puv(0, 2, 30, 30))]
    clips = [(x0 + 3, y0 + 0.35, -W / 2 + 6), (x0 + 3, y0 + 0.35, W / 2 - 6), (back_edge(W / 2 - 8) - 2, y0 + 0.35, -W / 2 + 8),
             (back_edge(W / 2 - 8) - 2, y0 + 0.35, W / 2 - 8)]
    sp, sb = bolts_on(m, clips, r=0.6, mat=m.black)
    return P + sp, sb


def hood_ornament(m, S):
    """Hood ornament: a chrome jet-age bird leaping from a round base at the hood's front."""
    L, H, W = S
    y0 = -H / 2
    x = -L / 2 + 4
    P = [(lathe([(0, 0), (2.2, 0), (2.2, 0.4), (1.6, 1.1), (0.7, 1.6), (0, 1.7)], (x, y0, 0), (0, 1, 0), 20), m.chrome, None)]
    body = [(x + 0.6, y0 + 1.4, 0), (x - 0.6, y0 + 3.4, 0), (x - 3.4, y0 + 5.6, 0), (x - 7.0, y0 + 6.4, 0)]
    P.append((tube(body, lambda t: 0.75 * (1 - t) + 0.15, segs=10, per=6), m.chrome, None))
    for s in (-1, 1):   # swept wings
        wing = extrude([(0, 0), (3.6, 0.4), (5.2, 1.6), (1.4, 0.6)], -0.12, 0.12)
        wing = xf(wing, rot('y', s * 1.15) @ rot('x', -math.pi / 2 * s * 0.25), (x - 2.0, y0 + 4.4, 0))
        P.append((wing, m.chrome, None))
    pc, b = hexhead(m, (x + 1.2, y0 + 0.4, 0), (0, 1, 0), r=0.45, h=0.3, mat=m.chrome)
    return P + [pc], [b]


# ---- roof

def sun_visor(m, S):
    """Exterior sun visor: a smoked panel shading the windshield's top, on three brackets at the roof edge."""
    L, H, W = S
    y0 = -H / 2
    fx = lambda x, z: y0 + 3.0 + (x - L / 2) * 0.18 - 0.6 * (z / (W / 2)) ** 2
    P = [(slab(fx, 6, 22, -L / 2 - 2, L / 2 - 1, -W / 2, W / 2, 0.5), m.paint, puv(0, 2, 20, W))]
    P.append((tube([(-L / 2 - 2, fx(-L / 2 - 2, z), z) for z in np.linspace(-W / 2, W / 2, 22)], 0.4, segs=6), m.chrome, None))
    bolts = []
    for z in (-W / 2 + 8, 0, W / 2 - 8):
        P.append((rbox((L / 2 - 6, y0 - 0.5, z - 1.2), (L / 2 - 1, fx(L / 2 - 3, z), z + 1.2), 0.4), m.chrome, None))
        pcs, bs = bolts_on(m, [(L / 2 - 4.5, y0 - 0.5 + 0.0, z)], axis=(0, -1, 0), r=0.5, mat=m.chrome)
        P += pcs; bolts += bs
        P.append((rbox((L / 2 - 6.4, y0 - 0.9, z - 1.8), (L / 2 - 0.6, y0 - 0.4, z + 1.8), 0.2), m.chrome, None))
    return P, bolts


def roof_spoiler(m, S):
    """Roof spoiler: a painted lip over the hatch / tailgate glass, tucked under the roof's back edge."""
    L, H, W = S
    y0 = -H / 2
    prof = [(-6.5, 0.0), (2.0, 0.2), (7.5, 1.0), (8.2, 2.4), (5.0, 2.6), (-6.0, 1.0)]
    P = [(sweep([(p[1], p[0]) for p in prof], [(0, y0 + 0.2, W / 2), (0, y0 + 0.2, -W / 2)], up=(1, 0, 0)), m.paint, puv(0, 2, 16, W))]
    for s in (-1, 1):
        P.append((obox((2.0, y0 + 1.4, s * W / 2), (14.5, 2.6, 0.8), np.eye(3), 0.35), m.paint, None))
    sp, sb = bolts_on(m, [(-4.0, y0 + 0.3, z) for z in (-W / 3, -W / 9, W / 9, W / 3)], r=0.5)
    return P + sp, sb


def louvers(m, S):
    """Rear window louvers: black slats over the sloped back glass, hinged at the top."""
    L, H, W = S
    a = np.array([-L / 2, H / 2 + 1.5]); b = np.array([L / 2, -H / 2 + 1.5])
    d = b - a; n = np.array([d[1], -d[0]]); n = -n / np.linalg.norm(n)
    P = []
    for s in (-1, 1):   # side rails
        P.append((tube([(a[0], a[1], s * W / 2 * 0.95), (b[0], b[1], s * W / 2 * 0.95)], 0.9, segs=8, smooth=False), m.black, None))
    for t in np.linspace(0.08, 0.92, 9):
        p = a + d * t
        prof = [(0, 0), (2.6, 0.9), (2.8, 1.3), (0.2, 0.5)]
        sl = extrude(prof, -W / 2 * 0.95, W / 2 * 0.95)
        ang = math.atan2(d[1], d[0])
        sl = xf(sl, rot('z', ang), (p[0], p[1], 0))
        P.append((sl, m.black, None))
    P.append((tube([(a[0], a[1], -W / 2 * 0.95), (a[0], a[1], W / 2 * 0.95)], 0.8, segs=8, smooth=False), m.black, None))
    sp, sb = bolts_on(m, [(a[0] - 0.8, a[1], -W / 3), (a[0] - 0.8, a[1], W / 3)], axis=(-1, 0, 0), r=0.55)
    sp2, sb2 = bolts_on(m, [(b[0] + 0.9, b[1], -W / 2 * 0.95), (b[0] + 0.9, b[1], W / 2 * 0.95)], axis=(1, 0, 0), r=0.55)
    return P + sp + sp2, sb + sb2


def _feet(m, S, xs, zs, top):
    """Rack towers: a rubber pad on the roof and a black tower up to the bar height `top`."""
    L, H, W = S
    y0 = -H / 2
    P, bolts = [], []
    for x in xs:
        for z in zs:
            P.append((rbox((x - 3.2, y0 - 0.3, z - 2.0), (x + 3.2, y0 + 0.4, z + 2.0), 0.3), m.rubber, None))
            P.append((rbox((x - 2.4, y0 + 0.4, z - 1.6), (x + 2.4, top, z + 1.6), 0.8), m.black, None))
            pc, b = hexhead(m, (x, top, z + (1.6 if z > 0 else -1.6) * 0), (0, 1, 0), r=0.55, h=0.35)
            P.append(pc); bolts.append(b)
    return P, bolts


def _bars(m, xs, y, W, r=1.1):
    P = []
    for x in xs:
        bar = sweep([(0, -r * 1.6), (r * 0.8, -r * 0.9), (r, 0), (r * 0.8, r * 1.0), (0, r * 1.7), (-r * 0.8, r * 1.0),
                     (-r, 0), (-r * 0.8, -r * 0.9)], [(x, y, -W / 2), (x, y, W / 2)], up=(1, 0, 0))
        P.append((bar, m.black, None))
        for s in (-1, 1):
            P.append((rbox((x - 1.8, y - 1.0, s * W / 2 - 0.4), (x + 1.8, y + 1.0, s * W / 2 + 0.4), 0.4), m.dark, None))
    return P


def crossbars(m, S):
    """Crossbar roof rack: two aero bars on four towers."""
    L, H, W = S
    y0 = -H / 2
    xs = (-L * 0.28, L * 0.28)
    P, B = _feet(m, S, xs, (-W / 2 + 4, W / 2 - 4), y0 + 4.2)
    P += _bars(m, xs, y0 + 5.0, W + 4)
    return P, B


def cargo_basket(m, S):
    """Cargo basket: a steel tube tray with a wind fairing at the front, on its own towers."""
    L, H, W = S
    y0 = -H / 2
    xs = (-L * 0.3, L * 0.3)
    P, B = _feet(m, S, xs, (-W / 2 + 5, W / 2 - 5), y0 + 4.0)
    P += _bars(m, xs, y0 + 4.8, W - 2, r=0.9)
    yb, yt = y0 + 6.0, y0 + 10.5
    x0, x1, z0, z1 = -L * 0.42, L * 0.42, -W / 2 + 3, W / 2 - 3
    for y in (yb, yt):
        P.append((tube([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1), (x0, y, z0)], 0.6, segs=8, smooth=False, caps=False), m.black, None))
    for x in np.linspace(x0, x1, 9):
        for z in (z0, z1):
            P.append((cyl((x, yb, z), (0, 1, 0), 0.4, yt - yb, segs=6), m.black, None))
    for z in np.linspace(z0, z1, 7)[1:-1]:
        P.append((cyl((x0, yb, z), (1, 0, 0), 0.4, x1 - x0, segs=6), m.black, None))
    fair = [(x0 - 3.5, yb, z0), (x0 - 3.5, yb, z1)]
    P.append((sweep([(0, 0), (3.6, 0.6), (3.8, 1.2), (0, 4.6), (-0.4, 4.4)][::-1], [(x0 - 0.5, yb, z1), (x0 - 0.5, yb, z0)], up=(0, 1, 0)), m.black, None))
    del fair
    return P, B


def roof_tent(m, S):
    """Rooftop tent, folded: a platform with a canvas travel cover, the ladder strapped along one side."""
    L, H, W = S
    y0 = -H / 2
    xs = (-L * 0.3, L * 0.3)
    P, B = _feet(m, S, xs, (-W / 2 + 4, W / 2 - 4), y0 + 4.0)
    P += _bars(m, xs, y0 + 4.8, W, r=0.9)
    P.append((rbox((-L * 0.48, y0 + 5.9, -W / 2 + 1), (L * 0.48, y0 + 7.4, W / 2 - 1), 0.6), m.dark, None))
    cover = rbox((-L * 0.47, y0 + 7.2, -W / 2 + 1.4), (L * 0.47, y0 + 17.5, W / 2 - 1.4), 3.0, steps=3)
    P.append((cover, m.canvas, puv(0, 1, L, 22)))
    for x in np.linspace(-L * 0.36, L * 0.36, 4):   # straps
        strap = [(x, y0 + 7.2, -W / 2 + 1.2), (x, y0 + 17.7, -W / 2 + 4), (x, y0 + 17.7, W / 2 - 4), (x, y0 + 7.2, W / 2 - 1.2)]
        P.append((tube(strap, 0.35, segs=5), m.black, None))
    z = W / 2 + 0.6   # the ladder folded on the right side
    for x in (-L * 0.38, L * 0.38):
        P.append((tube([(x, y0 + 8, z), (x, y0 + 16, z)], 0.55, segs=8, smooth=False), m.alu, None))
    for x in np.linspace(-L * 0.38, L * 0.38, 2):
        pass
    for y in np.linspace(y0 + 9, y0 + 15, 3):
        P.append((tube([(-L * 0.38, y, z), (L * 0.38, y, z)], 0.45, segs=6, smooth=False), m.alu, None))
    return P, B


def _bicycle(m, base, length=110.0, color='red'):
    """A road bicycle standing along x with its wheels' bottoms at base (x, y, z)."""
    bx, by, bz = base
    k = length / 110.0
    R = 21.0 * k
    rear, front = np.array([bx + 34 * k, by + R, bz]), np.array([bx - 34 * k, by + R, bz])
    crank = np.array([bx + 6 * k, by + R * 0.95, bz])
    seat = np.array([bx + 14 * k, by + R + 34 * k, bz])
    head = np.array([bx - 24 * k, by + R + 32 * k, bz])
    col = getattr(m, color)
    P = []
    for c in (rear, front):
        P.append((torus(tuple(c), (0, 0, 1), R - 1.0 * k, 1.0 * k, segs=28, rsegs=6), m.rubber, None))
        P.append((torus(tuple(c), (0, 0, 1), R - 2.4 * k, 0.45 * k, segs=24, rsegs=4), m.alu, None))
        for a in np.linspace(0, math.pi, 4, endpoint=False):
            d = np.array([math.cos(a), math.sin(a), 0]) * (R - 2.4 * k)
            P.append((tube([c - d, c + d], 0.12 * k, segs=4, smooth=False), m.steel, None))
        P.append((cyl(tuple(c - (0, 0, 1.2 * k)), (0, 0, 1), 1.0 * k, 2.4 * k, segs=10), m.alu, None))
    tubes = [(rear, crank), (rear, seat), (crank, seat), (crank, head), (seat + (0, -3 * k, 0), head + (0, -2 * k, 0)),
             (head, front)]
    for a_, b_ in tubes:
        P.append((tube([a_, b_], 0.85 * k, segs=8, smooth=False), col, None))
    P.append((rbox(tuple(seat + (-3.5 * k, 2.0 * k, -1.4 * k)), tuple(seat + (4.0 * k, 3.6 * k, 1.4 * k)), 0.8 * k), m.black, None))
    bar = [head + (0, 3 * k, -6 * k), head + (-1.5 * k, 3 * k, 0), head + (0, 3 * k, 6 * k)]
    P.append((tube([head, head + (0, 3 * k, 0)], 0.7 * k, segs=6, smooth=False), m.alu, None))
    P.append((tube(bar, 0.6 * k, segs=6), m.black, None))
    P.append((cyl(tuple(crank - (0, 0, 2.5 * k)), (0, 0, 1), 3.2 * k, 0.5 * k, segs=16), m.steel, None))
    return P


def roof_bikes(m, S):
    """Roof bike rack: two crossbars with a bike tray and a road bicycle held by the down tube."""
    L, H, W = S
    y0 = -H / 2
    xs = (-L * 0.28, L * 0.28)
    P, B = _feet(m, S, xs, (-W / 2 + 4, W / 2 - 4), y0 + 4.2)
    P += _bars(m, xs, y0 + 5.0, W + 4)
    z = W * 0.22
    P.append((rbox((-L * 0.55, y0 + 6.0, z - 1.6), (L * 0.55, y0 + 7.0, z + 1.6), 0.4), m.alu, None))
    P += _bicycle(m, (0, y0 + 7.0, z), length=min(110.0, L * 1.35))
    P.append((tube([(-L * 0.05, y0 + 7.0, z), (-L * 0.05, y0 + 22.0, z), (-L * 0.1, y0 + 27.0, z)], 0.7, segs=6), m.black, None))
    return P, B


def kayak_rack(m, S):
    """Kayak rack: J-cradles on two crossbars and an orange touring kayak strapped in on its side."""
    L, H, W = S
    y0 = -H / 2
    xs = (-L * 0.28, L * 0.28)
    P, B = _feet(m, S, xs, (-W / 2 + 4, W / 2 - 4), y0 + 4.2)
    P += _bars(m, xs, y0 + 5.0, W + 4)
    z = W * 0.18
    for x in xs:
        cradle = [(x, y0 + 6.0, z - 6), (x, y0 + 6.0, z + 2), (x, y0 + 9.0, z + 5.5), (x, y0 + 18.0, z + 6.5)]
        P.append((tube(cradle, 0.7, segs=8), m.black, None))
    kl, kw, kh = max(L * 2.2, 150.0), 7.0, 4.0
    secs = []
    for t in np.linspace(0, 1, 18):
        x = -kl / 2 + t * kl
        s = math.sin(t * math.pi) ** 0.6
        secs.append([(x, y0 + 13.0 + kw * s * math.sin(a), z + 1.0 + kh * s * math.cos(a)) for a in np.linspace(0, 2 * math.pi, 15)])
    G = np.array(secs)
    P.append((grid_tris(G, flip=True), m.kayak, lambda P_, N_: np.column_stack([(P_[:, 0] + kl / 2) / kl, (np.arctan2(P_[:, 1] - y0 - 13, P_[:, 2] - z - 1) / (2 * math.pi)) + 0.5])))
    for x in xs:
        P.append((torus((x, y0 + 13.0, z + 1.0), (1, 0, 0), 7.6, 0.25, segs=20, rsegs=4), m.black, None))
    return P, B


# ---- aero

def ducktail(m, S):
    """Ducktail spoiler: the trunk lid's back edge kicked up into a painted lip."""
    L, H, W = S
    y0 = -H / 2
    fx = lambda x, z: y0 + 0.3 + max(0.0, (x + L / 2) / L) ** 2.2 * 3.8
    P = [(slab(fx, 9, 26, -L / 2, L / 2 + 1.5, -W / 2 * 0.96, W / 2 * 0.96, 0.6), m.paint, puv(0, 2, L, W))]
    sp, sb = bolts_on(m, [(-L / 2 + 2.0, fx(-L / 2 + 2.0, 0) + 0.0, z) for z in (-W / 3, -W / 9, W / 9, W / 3)], r=0.45, mat=m.black)
    return P + sp, sb


def gt_wing(m, S):
    """GT wing: a carbon airfoil on two uprights over the trunk, end plates at the tips."""
    L, H, W = S
    y0 = -H / 2
    yw = y0 + 10.5
    span = W * 0.96
    foil = [(-5.0, 0.3), (-3.0, 1.2), (0.0, 1.5), (3.5, 1.0), (6.0, 0.6), (6.4, 0.9), (6.2, 0.2), (2.0, -0.4), (-3.5, -0.4), (-5.2, 0.0)]
    P = [(sweep([(p[1], p[0]) for p in foil], [(0, yw, span / 2), (0, yw, -span / 2)], up=(1, 0, 0)), m.carbon, puv(2, 0, 30, 12))]
    for s in (-1, 1):
        P.append((obox((0.8, yw + 0.8, s * span / 2), (13.0, 6.0, 0.6), np.eye(3), 0.4), m.carbon, puv(0, 1, 13, 6)))
    bolts = []
    for s in (-1, 1):
        z = s * W * 0.28
        upright = extrude([(-2.0, 0), (2.0, 0), (1.2, yw - y0 - 0.2), (-1.6, yw - y0 - 0.2)], z - 0.5, z + 0.5)
        P.append((xf(upright, None, (0, y0, 0)), m.black, None))
        P.append((rbox((-3.2, y0 - 0.2, z - 2.0), (3.2, y0 + 0.5, z + 2.0), 0.3), m.black, None))
        pcs, bs = bolts_on(m, [(-2.2, y0 + 0.5, z - 1.3), (2.2, y0 + 0.5, z + 1.3)], r=0.45)
        P += pcs; bolts += bs
    return P, bolts


def whale_tail(m, S):
    """Whale tail: a broad flat deck spoiler with a black rubber lip all round."""
    L, H, W = S
    y0 = -H / 2
    yt = y0 + 5.0
    plate = slab(lambda x, z: yt + (x - L / 2) * 0.12 - 0.5 * (z / (W / 2)) ** 2, 6, 22, -L / 2 - 3, L / 2 + 4, -W * 0.44, W * 0.44, 1.0)
    P = [(plate, m.paint, puv(0, 2, L, W))]
    edge = [(L / 2 + 4, yt + 4 * 0.12 + 0.1, z) for z in np.linspace(-W * 0.44, W * 0.44, 18)]
    P.append((tube(edge, 0.9, segs=8), m.rubber, None))
    for s in (-1, 1):
        z = s * W * 0.36
        P.append((extrude([(-L / 2 - 2, y0), (L / 2 + 2, y0), (L / 2 + 3, yt - 0.6), (-L / 2 - 2, yt - 0.6)], z - 1.0, z + 1.0), m.paint, None))
    sp, sb = bolts_on(m, [(-L / 2 + 1, y0, s * W * 0.36 + d) for s in (-1, 1) for d in (-1.0, 1.0)], axis=(0, 1, 0), r=0.4)
    return P + sp, sb


def chin_spoiler(m, S):
    """Chin spoiler: a black rubber air dam under the front bumper, angled down and forward."""
    L, H, W = S
    prof = [(0.0, 2.0), (0.6, 2.0), (-1.6, -2.2), (-2.4, -2.2)]   # (x, y) section, swept across
    path = [(-L / 2 + 4 + 2.0 * (z / (W / 2)) ** 2, 0, z) for z in np.linspace(-W / 2, W / 2, 22)]
    P = [(sweep([(p[1], p[0]) for p in prof], path, up=(1, 0, 0)), m.black, None)]
    sp, sb = bolts_on(m, [(-L / 2 + 4.2 + 2.0 * (z / (W / 2)) ** 2, 2.0, z) for z in (-W * 0.38, -W * 0.13, W * 0.13, W * 0.38)], r=0.45)
    return P + sp, sb


def front_lip(m, S):
    """Front lip: a thin flat black lip following the bumper's bottom edge, a little proud of it."""
    L, H, W = S
    path = [(-L / 2 + 6 + 3.0 * (z / (W / 2)) ** 2, 1.2, z) for z in np.linspace(-W / 2, W / 2, 22)]
    prof = [(0.0, 0.6), (0.0, -0.4), (-0.4, -1.6), (-0.9, -1.6)]
    P = [(sweep([(p[0], p[1]) for p in [(a, b) for b, a in prof]], path, up=(1, 0, 0)), m.carbon, puv(2, 0, 30, 10))]
    sp, sb = bolts_on(m, [(-L / 2 + 6.1 + 3.0 * (z / (W / 2)) ** 2, 1.85, z) for z in (-W * 0.35, 0.0, W * 0.35)], r=0.4)
    return P + sp, sb


def splitter(m, S):
    """Splitter: a flat carbon plate jutting out under the nose, held up by two adjustable stays."""
    L, H, W = S
    out = [(-L / 2 - 3.0 + 4.0 * (z / (W / 2)) ** 2, z) for z in np.linspace(-W / 2, W / 2, 20)]
    poly = [(x, z) for x, z in out] + [(L / 2 - 2, W / 2 * 0.9), (L / 2 - 2, -W / 2 * 0.9)]
    plate = extrude([(p[0], p[1]) for p in poly], -0.45, 0.45)
    plate = xf(plate, rot('x', math.pi / 2), (0, 0.0, 0))
    P = [(plate, m.carbon, puv(0, 2, 30, 30))]
    bolts = []
    for s in (-1, 1):
        z = s * W * 0.3
        P.append((tube([(-L / 2 + 1.0, 0.4, z), (-L / 2 + 4.0, 2.2 + 3.0, z)], 0.3, segs=6, smooth=False), m.steel, None))
        P.append((cyl((-L / 2 + 1.0, 0.45, z), (0, 1, 0), 0.8, 0.4, segs=8), m.alu, None))
        bolts.append((-L / 2 + 1.0, 0.85, z))
    sp, sb = bolts_on(m, [(L / 2 - 4, 0.45, z) for z in (-W * 0.3, 0.0, W * 0.3)], r=0.45)
    return P + sp, bolts + sb


def side_skirts(m, S):
    """Side skirts: painted panels along both rockers between the wheel arches, a flick outward at the bottom."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.12, L / 2 - R * 1.12
        z = W / 2
        prof = [(-0.2, 8.5), (0.6, 8.5), (1.0, 4.0), (2.4, 0.6), (2.0, 0.0), (-0.2, 0.0)]   # (out, up)
        path = [(x, -R, z) for x in np.linspace(x0, x1, 12)]
        P = [(sweep([(b, -a) for a, b in prof], path, up=(0, 1, 0)), m.paint, puv(0, 1, L / 2, 10))]
        pcs, bs = bolts_on(m, [(x, -R + 0.2, z + 0.6) for x in np.linspace(x0 + 6, x1 - 6, 3)], axis=(0, -1, 0), r=0.4, mat=m.black)
        return P + pcs, bs
    return both_sides(right)


def diffuser(m, S):
    """Rear diffuser: a black plate under the back bumper with five fins, kicking up toward the back."""
    L, H, W = S
    fx = lambda x, z: 1.6 + (x + L / 2) / L * 1.6
    P = [(slab(fx, 6, 18, -L / 2, L / 2, -W * 0.42, W * 0.42, 0.5), m.carbon, puv(0, 2, 16, 40))]
    for z in np.linspace(-W * 0.32, W * 0.32, 5):
        fin = extrude([(-L / 2 + 2, 1.2), (L / 2, 1.8), (L / 2, -1.6), (-L / 2 + 6, 1.1)], z - 0.3, z + 0.3)
        P.append((fin, m.black, None))
    sp, sb = bolts_on(m, [(-L / 2 + 2, fx(-L / 2 + 2, 0), z) for z in (-W * 0.36, -W * 0.12, W * 0.12, W * 0.36)], r=0.45)
    return P + sp, sb


def canards(m, S):
    """Canards: two small carbon dive planes on each front bumper corner."""
    L, H, W = S

    def right():
        P, B = [], []
        for k, y in enumerate((-H * 0.18, H * 0.05)):
            blade = extrude([(0, 0), (4.5, 0.8), (6.0, 2.2), (0.6, 1.4)], -0.25, 0.25)
            blade = xf(blade, rot('x', math.pi / 2) @ rot('z', -0.25 - 0.1 * k), (-L / 2 - 0.5, y, W / 2 - 9.0))
            P.append((blade, m.carbon, None))
        pcs, bs = bolts_on(m, [(-L / 2 - 0.2, -H * 0.18 + 0.25, W / 2 - 7.5)], axis=(0, 1, 0), r=0.3)
        return P + pcs, bs
    return both_sides(right)


# ---- lights

def roof_lightbar(m, S):
    """Roof light bar: a black LED bar across the roof's front edge on two brackets."""
    L, H, W = S
    y0 = -H / 2
    span = W * 0.86
    yb = y0 + 5.0
    P = [(rbox((-2.8, yb - 2.0, -span / 2), (2.8, yb + 2.2, span / 2), 1.2, steps=3), m.black, None),
         (rbox((-3.0, yb - 1.4, -span / 2 + 2), (-2.6, yb + 1.6, span / 2 - 2), 0.3), m.led, puv(2, 1, span - 4, 3.0))]
    bolts = []
    for s in (-1, 1):
        z = s * (span / 2 - 4)
        P.append((extrude([(-2, y0), (2.5, y0), (1.2, yb - 1.8), (-1.2, yb - 1.8)], z - 0.6, z + 0.6), m.black, None))
        P.append((rbox((-3.5, y0 - 0.3, z - 2.4), (4.0, y0 + 0.4, z + 2.4), 0.3), m.rubber, None))
        pcs, bs = bolts_on(m, [(-2.4, y0 + 0.4, z), (2.9, y0 + 0.4, z)], r=0.45)
        P += pcs; bolts += bs
    return P, bolts


def bumper_lightbar(m, S):
    """Bumper light bar: a slim LED bar set in front of the lower bumper."""
    L, H, W = S
    span = W * 0.42
    y = -H * 0.12
    x = -L / 2 - 1.8
    P = [(rbox((x - 1.6, y - 1.6, -span / 2), (x + 2.0, y + 1.6, span / 2), 0.9, steps=3), m.black, None),
         (rbox((x - 1.8, y - 1.1, -span / 2 + 1.2), (x - 1.4, y + 1.1, span / 2 - 1.2), 0.2), m.led, puv(2, 1, span - 2.4, 2.2))]
    bolts = []
    for s in (-1, 1):
        z = s * (span / 2 - 3)
        P.append((rbox((x + 2.0, y - 0.8, z - 0.8), (L / 2 - 2, y + 0.8, z + 0.8), 0.3), m.black, None))
        bolts.append((x + 1.0, y + 1.6, z))
    return P, bolts


def ditch_lights(m, S):
    """Ditch lights: a small square LED pod on a bracket at each back corner of the hood."""
    L, H, W = S
    y0 = -H / 2

    def right():
        z = W / 2 - 4.0
        P = [(rbox((-1.5, y0 - 0.2, z - 1.0), (1.5, y0 + 0.3, z + 1.0), 0.15), m.black, None),
             (tube([(0, y0 + 0.3, z), (0, y0 + 2.6, z + 0.6)], 0.32, segs=6, smooth=False), m.black, None),
             (rbox((-1.8, y0 + 2.2, z - 1.2), (1.4, y0 + 5.0, z + 2.0), 0.6), m.black, None),
             (rbox((-2.0, y0 + 2.6, z - 0.8), (-1.7, y0 + 4.6, z + 1.6), 0.15), m.led, puv(2, 1, 2.4, 2.0))]
        pcs, bs = bolts_on(m, [(-0.9, y0 + 0.3, z), (0.9, y0 + 0.3, z)], r=0.3)
        return P + pcs, bs
    return both_sides(right)


def offroad_lamps(m, S):
    """Off-road lamps: two big round lamps on stalks on top of the front bumper, clip-on covers on."""
    L, H, W = S
    yt = H / 2

    def right():
        z = W / 2 - 22.0
        P = [(rbox((-1.8, yt - 0.3, z - 1.6), (1.8, yt + 0.4, z + 1.6), 0.2), m.black, None),
             (tube([(0, yt + 0.4, z), (0, yt + 2.6, z)], 0.6, segs=8, smooth=False), m.black, None),
             (torus((0, yt + 3.2, z), (0, 0, 1), 0.9, 0.25, segs=12, rsegs=4), m.chrome, None)]
        P += round_lamp(m, (1.2, yt + 6.4, z), (-1, 0, 0), 3.8, 3.4, cover=True)
        pc, b = hexhead(m, (0, yt + 0.4, z + 1.0), (0, 1, 0), r=0.4, h=0.3)
        return P + [pc], [b]
    return both_sides(right)


def fog_lamps(m, S):
    """Fog lamps: two round amber-white lamps set in the bumper face, low down."""
    L, H, W = S

    def right():
        z = W / 2 - 16.0
        y = -H * 0.25
        P = [(rbox((-L / 2 + 0.2, y - 2.8, z - 3.2), (-L / 2 + 1.6, y + 2.8, z + 3.2), 1.0), m.black, None)]
        P += round_lamp(m, (-L / 2 + 0.4, y, z), (-1, 0, 0), 2.3, 1.6, lens='fog')
        pc, b = hexhead(m, (-L / 2 + 0.5, y - 2.8, z + 2.4), (0, -1, 0), r=0.35, h=0.25)
        pc2, b2 = hexhead(m, (-L / 2 + 0.5, y + 2.8, z - 2.4), (0, 1, 0), r=0.35, h=0.25)
        return P + [pc, pc2], [b, b2]
    return both_sides(right)


def rock_lights(m, S):
    """Rock lights: a little white LED pod under the body by each wheel, lighting the tire."""
    L, H, W = S
    R = H / 2

    def right():
        P, B = [], []
        for x in (-L / 2, L / 2):
            for dx in (-R * 0.9, R * 0.9):
                if (x < 0) == (dx < 0): continue
                c = (x + dx, R * 0.15, W / 2 - 14)
                P.append((cyl(c, (0, -1, 0), 1.4, 0.9, fillet=0.3, segs=12), m.black, None))
                P.append((cyl((c[0], c[1] - 0.9, c[2]), (0, -1, 0), 1.0, 0.2, segs=12), m.lamp, None))
                pc, b = hexhead(m, (c[0] + 1.2, c[1] + 0.0, c[2]), (0, 1, 0), r=0.3, h=0.2)
                P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def roof_beacon(m, S):
    """Roof beacon: an amber rotating beacon on a magnetic base, the tow truck's light."""
    L, H, W = S
    y0 = -H / 2
    P = [(lathe([(0, 0), (4.4, 0), (4.4, 0.6), (3.6, 1.6), (0, 1.6)], (0, y0, 0), (0, 1, 0), 24), m.black, None),
         (torus((0, y0 + 1.7, 0), (0, 1, 0), 3.2, 0.25, segs=24, rsegs=5), m.chrome, None)]
    dome = lathe([(3.1, 0), (3.1, 2.8), (2.8, 4.4), (1.6, 5.4), (0, 5.7)], (0, y0 + 1.6, 0), (0, 1, 0), 24)
    P.append((dome, m.amber, lambda P_, N_: np.column_stack([np.arctan2(P_[:, 0], P_[:, 2]) / math.pi + 1, (P_[:, 1] - y0 - 1.6) / 6])))
    P.append((tube([(3.6, y0 + 0.4, 0), (6.0, y0 + 0.0, 1.0), (9.0, y0 - 0.2, 2.0)], 0.2, segs=5), m.black, None))
    sp, sb = bolts_on(m, [(2.6 * math.cos(a), y0 + 1.6, 2.6 * math.sin(a)) for a in (0.5, 2.6, 4.7)], r=0.3, mat=m.chrome)
    return P + sp, sb


# ---- armor

def _bar_tube(pts, r, m, mat='black'):
    return (tube(pts, r, segs=12, per=6), getattr(m, mat), None)


def bull_bar(m, S):
    """Bull bar: a black tube hoop in front of the grille with a skid plate, on two frame brackets."""
    L, H, W = S
    x = -L / 2 + 1.5
    yb, yt = -H / 2 + 6, H * 0.12
    zo = W * 0.24
    P = [_bar_tube([(x, yb, -zo), (x, yt - 4, -zo), (x - 1.0, yt, -zo + 4), (x - 1.0, yt, zo - 4), (x, yt - 4, zo), (x, yb, zo)], 1.6, m)]
    P.append(_bar_tube([(x - 0.5, yt - 9, -zo), (x - 0.5, yt - 9, zo)], 1.2, m))
    P.append((extrude([(x - 2.5, yb - 1), (x + 3, yb - 1), (x + 3, yb + 2), (x - 1.5, yb + 3.5)], -zo - 1.5, zo + 1.5), m.dark, None))
    bolts = []
    for s in (-1, 1):
        z = s * zo
        P.append((rbox((x, yb + 4, z - 1.4), (L / 2 + 2, yb + 9, z + 1.4), 0.6), m.black, None))
        pcs, bs = bolts_on(m, [(L / 2 - 2, yb + 9, z), (L / 2 - 6, yb + 9, z)], r=0.55)
        P += pcs; bolts += bs
    return P, bolts


def grille_guard(m, S):
    """Grille guard: a full-height brush guard over the grille, with wings covering both headlights."""
    L, H, W = S
    x = -L / 2 + 1.5
    yb, yt = -H / 2 + 6, H / 2 - 2
    zc, zw = W * 0.2, W * 0.46
    P = [_bar_tube([(x, yb, -zc), (x, yt - 4, -zc), (x - 1, yt, -zc + 4), (x - 1, yt, zc - 4), (x, yt - 4, zc), (x, yb, zc)], 1.5, m)]
    for y in np.linspace(yb + 8, yt - 6, 4):
        P.append(_bar_tube([(x - 0.4, y, -zc), (x - 0.4, y, zc)], 0.7, m))
    for s in (-1, 1):
        wing = [(x, yb + 10, s * zc), (x + 1.5, yb + 10, s * (zw - 3)), (x + 3, yb + 14, s * zw), (x + 3, yt - 12, s * zw),
                (x + 1.5, yt - 8, s * (zw - 3)), (x, yt - 8, s * zc)]
        P.append(_bar_tube(wing, 1.2, m))
        P.append(_bar_tube([(x + 1.5, yb + 18, s * zc), (x + 2.5, yb + 18, s * (zw - 1))], 0.7, m))
    P.append((extrude([(x - 2, yb - 1), (x + 3, yb - 1), (x + 3, yb + 2), (x - 1, yb + 3)], -zc - 1.5, zc + 1.5), m.dark, None))
    bolts = []
    for s in (-1, 1):
        z = s * zc
        P.append((rbox((x, yb + 3, z - 1.4), (L / 2 + 2, yb + 8, z + 1.4), 0.6), m.black, None))
        pcs, bs = bolts_on(m, [(L / 2 - 1.5, yb + 8, z), (L / 2 - 5, yb + 8, z), (L / 2 - 8.5, yb + 8, z)], r=0.55)
        P += pcs; bolts += bs
    return P, bolts


def push_bar(m, S):
    """Push bar: the police push bumper, two black uprights with rubber pads and cross bars, low and narrow."""
    L, H, W = S
    x = -L / 2 + 1.0
    yb, yt = -H / 2 + 4, H * 0.05
    zo = W * 0.17
    P = []
    for s in (-1, 1):
        z = s * zo
        P.append((rbox((x - 2.2, yb, z - 1.6), (x + 1.0, yt, z + 1.6), 0.9), m.black, None))
        P.append((rbox((x - 3.2, yb + 3, z - 1.9), (x - 2.0, yt - 3, z + 1.9), 0.6), m.rubber, None))
        P.append((rbox((x, yb + 3, z - 1.2), (L / 2 + 2, yb + 7, z + 1.2), 0.5), m.black, None))
    for y in (yb + 6, yt - 6):
        P.append(_bar_tube([(x - 0.6, y, -zo), (x - 0.6, y, zo)], 1.0, m))
    sp, sb = bolts_on(m, [(L / 2 - 2, yb + 7, s * zo) for s in (-1, 1)] + [(L / 2 - 6, yb + 7, s * zo) for s in (-1, 1)], r=0.55)
    return P + sp, sb


def winch_bumper(m, S):
    """Winch bumper: a heavy plate-steel bumper with a winch, roller fairlead and two red shackles."""
    L, H, W = S
    x = -L / 2 + 0.5
    yb = -H / 2 + 3
    yt = yb + 13
    zw = W * 0.47
    sec = [(x - 2.5, yb), (x + 5, yb), (x + 5, yt), (x - 0.5, yt), (x - 3.0, yt - 3)]
    P = [(extrude(sec, -zw + 6, zw - 6, bevel=0.4), m.dark, None)]
    for s in (-1, 1):
        end = extrude([(x - 1.0, yb + 1), (x + 5, yb + 1), (x + 5, yt - 1), (x + 0.5, yt - 1)], 0, 6.5, bevel=0.3)
        end = xf(end, rot('y', -s * 0.5), (0, 0, s * (zw - 6)))
        if s < 0: end = end[:, ::-1] * 0 + end   # keep winding (rotation, not mirror)
        P.append((end, m.dark, None))
        P.append((torus((x - 3.4, yb + 8, s * zw * 0.55), (0, 0, 1), 1.6, 0.55, segs=16, rsegs=6), m.red, None))
        P.append((cyl((x - 3.4, yb + 9.6, s * zw * 0.55 - 1.4), (0, 0, 1), 0.5, 2.8, segs=8), m.red, None))
    P.append((cyl((x + 1.2, yt + 3.2, -9), (0, 0, 1), 3.0, 18, fillet=0.5, segs=20), m.black, None))   # winch drum + motor
    P.append((cyl((x + 1.2, yt + 3.2, -12), (0, 0, 1), 3.6, 3, fillet=0.5, segs=20), m.red, None))
    P.append((cyl((x + 1.2, yt + 3.2, 9), (0, 0, 1), 3.2, 4, fillet=0.5, segs=20), m.black, None))
    for y in (yt - 4.5, yt - 8.5):   # roller fairlead
        P.append((cyl((x - 3.2, y, -4), (0, 0, 1), 0.8, 8, segs=10), m.steel, None))
    P.append((tube([(x - 3.2, yt - 6.5, 0), (x + 1.2, yt + 0.4, 0)], 0.3, segs=5, smooth=False), m.steel, None))
    sp, sb = bolts_on(m, [(x + 5, yb + 4, s * z) for s in (-1, 1) for z in (W * 0.18, W * 0.3)] +
                      [(x + 5, yb + 9, s * W * 0.24) for s in (-1, 1)], axis=(1, 0, 0), r=0.55)
    return P + sp, sb


def rock_sliders(m, S):
    """Rock sliders: steel tubes along both rockers with kicker tubes up to the body."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.15, L / 2 - R * 1.15
        z = W / 2 + 2.6
        P = [_bar_tube([(x0, -R + 1.0, z - 1.0), (x0 + 3, -R + 1.0, z), (x1 - 3, -R + 1.0, z), (x1, -R + 1.0, z - 1.0)], 1.5, m)]
        B = []
        for x in np.linspace(x0 + 8, x1 - 8, 3):
            P.append(_bar_tube([(x, -R + 1.0, z), (x, -R + 2.0, W / 2 - 4)], 1.0, m))
            P.append((rbox((x - 2.5, -R + 2.0, W / 2 - 8), (x + 2.5, -R + 2.6, W / 2 - 2), 0.2), m.black, None))
            pc, b = hexhead(m, (x, -R + 2.6, W / 2 - 5), (0, 1, 0), r=0.5, h=0.35)
            P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def skid_plate(m, S):
    """Front skid plate: an aluminum plate under the engine, bent up at the front."""
    L, H, W = S
    fx = lambda x, z: -H / 2 + 0.6 + (max(0.0, -x - L * 0.25) ** 1.6) * 0.06
    P = [(slab(fx, 10, 10, -L / 2, L / 2, -W / 2, W / 2, 0.5), m.diamond, puv(0, 2, 20, 20))]
    sp, sb = bolts_on(m, [(x, fx(x, 0), z) for x in (-L * 0.2, L * 0.4) for z in (-W * 0.4, W * 0.4)], axis=(0, -1, 0), r=0.55)
    sb = [(b[0], fx(b[0], 0) - 0.5 - 0.55, b[2]) for b in sb]
    sp = [(cyl((b[0], b[1] + 0.55, b[2]), (0, -1, 0), 0.55, 0.55, segs=6), m.steel, None) for b in sb]
    return P + sp, sb


def snorkel(m, S):
    """Snorkel: a black intake pipe up the right front fender and A-pillar to roof height, ram head facing forward."""
    L, H, W = S
    z = 0.0
    pts = [(-L / 2 + 6, -H / 2 + 2, z), (-L / 2 + 10, -H / 2 + 8, z + 1), (-L / 2 + 22, -H / 2 + 18, z + 1.5),
           (L / 2 - 14, H / 2 - 10, z + 1.5), (L / 2 - 10, H / 2 - 4, z + 1.5)]
    P = [(tube(pts, 2.2, segs=14, per=6), m.black, None)]
    head = xf(rbox((-4.5, -2.6, -2.8), (2.5, 2.6, 2.8), 1.8, steps=3), None, (L / 2 - 11, H / 2 - 1.5, z + 1.5))
    P.append((head, m.black, None))
    P.append((rbox((L / 2 - 15.8, H / 2 - 3.4, z - 0.6), (L / 2 - 15.2, H / 2 + 0.6, z + 3.6), 0.2), m.dark, None))
    P.append((cyl((-L / 2 + 6, -H / 2 + 2, z), (0, -1, 0), 2.6, 1.0, segs=14), m.black, None))
    bolts = []
    for t, (x, y) in enumerate(((-L / 2 + 16, -H / 2 + 13), (L / 2 - 22, H / 2 - 18))):
        P.append((rbox((x - 1.2, y - 1.2, z - 3.4), (x + 1.2, y + 1.2, z - 1.6), 0.3), m.black, None))
        pc, b = hexhead(m, (x, y, z - 3.4), (0, 0, -1), r=0.45, h=0.3)
        P.append(pc); bolts.append(b)
    return P, bolts


def fender_flares(m, S):
    """Fender flares: four black pocket flares round the wheel arches with their bolts showing."""
    L, H, W = S
    R = H / 2

    def right():
        P, B = [], []
        for cx in (-L / 2, L / 2):
            P.append((arch_band(cx, 0, R * 1.05, R * 1.32, W / 2 - 0.5, W / 2 + 4.5, a0=0.05, a1=math.pi - 0.05), m.black, None))
            for a in (0.35, math.pi / 2, math.pi - 0.35):
                p = (cx - R * 1.2 * math.cos(a), R * 1.2 * math.sin(a), W / 2 + 4.5)
                pc, b = hexhead(m, p, (0, 0, 1), r=0.5, h=0.3)
                P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def spare_carrier(m, S):
    """Spare tire carrier: a swing-out arm on the tail carrying a spare on a steel wheel."""
    L, H, W = S
    x = L / 2
    r = 24.0   # the size of a wheel (scale "spare": made for a 49-unit wheel, fitted to the vehicle's own, centered)
    c = (x + 6.5, 0.0, W * 0.12)
    P = [(rbox((x - 6, -H / 2 + 1, -W * 0.3), (x + 1.8, -H / 2 + 5, W * 0.38), 0.8), m.black, None),
         _bar_tube([(x + 1.8, -H / 2 + 3, -W * 0.3), (x + 3.5, -H / 2 + 3, -W * 0.28), (x + 3.5, 0.0, -W * 0.05),
                    (x + 3.5, 0.0, c[2])], 1.2, m)]
    P += tire(m, c, (1, 0, 0), r, 11.0)
    P.append((cyl((c[0] + 5.4, c[1], c[2]), (1, 0, 0), r * 0.25, 1.2, fillet=0.3, segs=16), m.chrome, None))
    sp, sb = bolts_on(m, [(x - 4, -H / 2 + 5, z) for z in (-W * 0.25, -W * 0.1, W * 0.1, W * 0.3)], r=0.5)
    return P + sp, sb


def jerry_cans(m, S):
    """Jerry can mounts: two steel jerry cans in brackets at the back corners."""
    L, H, W = S
    x = L / 2 + 3.5

    def right():
        z = W / 2 - 6
        y0 = -H / 2 + 6
        can = rbox((x - 3.2, y0, z - 5.5), (x + 3.2, y0 + 18, z + 5.5), 1.0)
        P = [(can, m.olive, None)]
        for dz in (-2.5, 2.5):   # the X pressed in the sides
            P.append((tube([(x + 3.25, y0 + 3, z - 4 + dz * 0), (x + 3.25, y0 + 15, z + 4)], 0.35, segs=5, smooth=False), m.olive, None))
        P.append((tube([(x + 3.25, y0 + 3, z + 4), (x + 3.25, y0 + 15, z - 4)], 0.35, segs=5, smooth=False), m.olive, None))
        for dz in (-3.0, 0.0, 3.0):
            P.append((tube([(x - 1.5, y0 + 18, z + dz), (x - 1.5, y0 + 20, z + dz), (x + 1.5, y0 + 20, z + dz), (x + 1.5, y0 + 18, z + dz)], 0.35, segs=5), m.olive, None))
        P.append((cyl((x, y0 + 18, z + 4.2), (0, 1, 0), 1.0, 1.6, segs=10), m.olive, None))
        P.append((rbox((x - 4.0, y0 - 1.0, z - 6.2), (x + 4.0, y0, z + 6.2), 0.3), m.black, None))
        P.append((tube([(x + 3.6, y0 + 9, z - 6), (x + 3.6, y0 + 9, z + 6)], 0.3, segs=5, smooth=False), m.black, None))
        P.append((rbox((L / 2 - 1.0, y0 + 2, z - 1.5), (x - 3.2, y0 + 14, z + 1.5), 0.3), m.black, None))
        pcs, bs = bolts_on(m, [(L / 2 - 1.0, y0 + 5, z), (L / 2 - 1.0, y0 + 11, z)], axis=(-1, 0, 0), r=0.4)
        return P + pcs, bs
    return both_sides(right)


# ---- truck bed and towing

def tonneau(m, S):
    """Tonneau cover: black vinyl stretched over the bed on its rail frame, a crown in the middle."""
    L, H, W = S
    y = H / 2
    fx = lambda x, z: y + 0.9 + 0.6 * (1 - (2 * z / (W + 4)) ** 2)
    P = [(slab(fx, 10, 16, -L / 2 + 0.5, L / 2 - 0.5, -W / 2 - 2, W / 2 + 2, 0.3), m.tonneau, puv(0, 2, 30, 30))]
    for s in (-1, 1):
        P.append((rbox((-L / 2, y - 0.4, s * (W / 2 + 2) - 1.6), (L / 2, y + 0.9, s * (W / 2 + 2) + 1.6), 0.35), m.black, None))
    for x in np.linspace(-L / 2 + 2, L / 2 - 2, 2):
        P.append((rbox((x - 0.9, y - 0.4, -W / 2 - 2), (x + 0.9, y + 0.9, W / 2 + 2), 0.35), m.black, None))
    sp, sb = bolts_on(m, [(x, y + 0.9, s * (W / 2 + 2)) for x in (-L / 3, 0, L / 3) for s in (-1, 1)], r=0.45)
    return P + sp, sb


def bed_liner(m, S):
    """Bed liner: a black textured drop-in liner over the bed floor and walls, ribbed floor."""
    L, H, W = S
    y0, y1 = -H / 2 + 0.4, H / 2 - 0.3
    x0, x1, z0, z1 = -L / 2 + 0.5, L / 2 - 0.5, -W / 2 + 0.6, W / 2 - 0.6
    P = [(box((x0, y0, z0), (x1, y0 + 0.35, z1)), m.liner, puv(0, 2, 20, 20))]
    for z in np.linspace(z0 + 6, z1 - 6, 7):
        P.append((rbox((x0 + 1, y0 + 0.35, z - 1.4), (x1 - 1, y0 + 1.2, z + 1.4), 0.4), m.liner, puv(0, 2, 20, 20)))
    for (a, b) in (((x0, y0, z0), (x0 + 0.4, y1, z1)), ((x0, y0, z0), (x1, y1, z0 + 0.4)), ((x0, y0, z1 - 0.4), (x1, y1, z1))):
        P.append((box(a, b), m.liner, puv(0, 1, 20, 20) if a[2] != b[2] - 0.4 * 0 else puv(2, 1, 20, 20)))
    for z in (z0 + 0.4, z1 - 0.4):
        P.append((rbox((x0, y1 - 0.2, z - 1.2), (x1, y1 + 0.5, z + 1.2), 0.3), m.liner, None))
    sp, sb = bolts_on(m, [(x0 + 0.4, y1 - 2, z) for z in (-W * 0.3, -W * 0.1, W * 0.1, W * 0.3)], axis=(1, 0, 0), r=0.4, mat=m.black)
    return P + sp, sb


def toolbox(m, S):
    """Crossover toolbox: a diamond-plate box across the bed rails behind the cab, lids and chrome handles."""
    L, H, W = S
    yr = H / 2
    zo = W / 2 + 3.0
    P = [(rbox((-L / 2, yr - 7, -W / 2 + 1), (L / 2, yr + 0.2, W / 2 - 1), 0.5), m.diamond, puv(0, 1, 16, 16)),
         (rbox((-L / 2, yr, -zo), (L / 2, yr + 7.5, zo), 0.6), m.diamond, puv(0, 2, 16, 16))]
    for s in (-1, 1):
        P.append((rbox((L / 2 - 0.1, yr + 3.0, s * zo * 0.55 - 3), (L / 2 + 0.6, yr + 4.2, s * zo * 0.55 + 3), 0.3), m.chrome, None))
        P.append((box((-L / 2 + 0.6, yr + 7.5, s * 0.6 - 0.1 * s), (L / 2 - 0.6, yr + 7.62, s * 0.6 + 0.1 * s)), m.dark, None))
    sp, sb = bolts_on(m, [(x, yr, s * (W / 2 + 1.5)) for x in (-L / 4, L / 4) for s in (-1, 1)], axis=(0, -1, 0), r=0.45)
    sb = [(b[0], yr - 0.55, b[2]) for b in sb]
    sp = [(cyl((b[0], yr, b[2]), (0, -1, 0), 0.45, 0.55, segs=6), m.steel, None) for b in sb]
    return P + sp, sb


def headache_rack(m, S):
    """Headache rack: a black steel frame standing on the bed rails behind the cab window, ladder bars across."""
    L, H, W = S
    yr = H / 2
    yt = yr + 32
    zo = W / 2 + 2.5
    x = -L / 2 + 3
    P = [_bar_tube([(x, yr + 0.6, -zo), (x, yt - 3, -zo), (x, yt, -zo + 3), (x, yt, zo - 3), (x, yt - 3, zo), (x, yr + 0.6, zo)], 1.4, m)]
    for y in np.linspace(yr + 7, yt - 5, 5):
        P.append((rbox((x - 0.5, y - 0.6, -zo), (x + 0.5, y + 0.6, zo), 0.3), m.black, None))
    bolts = []
    for s in (-1, 1):
        P.append((rbox((x - 4, yr - 0.2, s * zo - 2), (x + 4, yr + 0.6, s * zo + 2), 0.2), m.black, None))
        pcs, bs = bolts_on(m, [(x - 2.5, yr + 0.6, s * zo), (x + 2.5, yr + 0.6, s * zo)], r=0.45)
        P += pcs; bolts += bs
    return P, bolts


def bed_rack(m, S):
    """Bed rack: an overland frame over the bed on the rails: four posts, side rails and two crossbars on top."""
    L, H, W = S
    yr = H / 2
    yt = yr + 22
    zo = W / 2 + 2.0
    P, bolts = [], []
    xs = (-L / 2 + 6, L / 2 - 6)
    for x in xs:
        for s in (-1, 1):
            P.append(_bar_tube([(x, yr + 0.6, s * zo), (x, yt, s * zo)], 1.1, m))
            P.append((rbox((x - 3, yr - 0.2, s * zo - 2), (x + 3, yr + 0.6, s * zo + 2), 0.2), m.black, None))
            pcs, bs = bolts_on(m, [(x - 1.8, yr + 0.6, s * zo), (x + 1.8, yr + 0.6, s * zo)], r=0.4)
            P += pcs; bolts += bs
    for s in (-1, 1):
        P.append(_bar_tube([(xs[0], yt, s * zo), (xs[1], yt, s * zo)], 1.0, m))
    P += _bars(m, (xs[0] + 6, xs[1] - 6), yt + 1.4, 2 * zo, r=1.0)
    return P, bolts


def tailgate_net(m, S):
    """Tailgate net: a net across the back of the bed instead of the tailgate, on a tube frame."""
    L, H, W = S
    x = L / 2 + 0.5
    y0, y1 = -H / 2 + 1, H / 2 + 0.5
    zo = W / 2 - 0.5
    P = [_bar_tube([(x, y0, -zo), (x, y1, -zo)], 0.8, m), _bar_tube([(x, y0, zo), (x, y1, zo)], 0.8, m),
         _bar_tube([(x, y1, -zo), (x, y1, zo)], 0.7, m), _bar_tube([(x, y0, -zo), (x, y0, zo)], 0.7, m)]
    for z in np.linspace(-zo, zo, 13)[1:-1]:
        P.append((tube([(x, y0, z), (x + 0.2, (y0 + y1) / 2, z), (x, y1, z)], 0.22, segs=5), m.orange, None))
    for y in np.linspace(y0, y1, 6)[1:-1]:
        P.append((tube([(x, y, -zo), (x + 0.2, y, 0), (x, y, zo)], 0.22, segs=5), m.orange, None))
    sp, sb = bolts_on(m, [(x - 0.8, y, s * zo) for y in (y0 + 1, y1 - 1) for s in (-1, 1)], axis=(-1, 0, 0), r=0.4)
    return P + sp, sb


def mud_flaps(m, S):
    """Mud flaps: four black rubber flaps behind the wheels on chrome brackets."""
    L, H, W = S
    R = H / 2

    def right():
        P, B = [], []
        for cx in (-L / 2, L / 2):
            x = cx + R * 1.12
            z = W / 2 - 7
            flap = box((x - 0.35, -R + 4, z - 7), (x + 0.35, R * 0.25, z + 7))
            P.append((flap, m.mudflap, lambda P_, N_, z=z: np.column_stack([(P_[:, 2] - z + 7) / 14, 1 - (P_[:, 1] + R - 4) / (R * 1.25 - 4)])))
            P.append((rbox((x - 0.8, R * 0.25 - 0.4, z - 7.4), (x + 0.8, R * 0.25 + 1.2, z + 7.4), 0.3), m.chrome, None))
            pcs, bs = bolts_on(m, [(x + 0.8, R * 0.25 + 0.4, z - 5), (x + 0.8, R * 0.25 + 0.4, z + 5)], axis=(1, 0, 0), r=0.35, mat=m.chrome)
            P += pcs; B += bs
        return P, B
    return both_sides(right)


def side_steps(m, S):
    """Side steps: black oval tube steps along both sides with rubber pads at the doors, on three brackets each."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.2, L / 2 - R * 1.2
        z = W / 2 + 4.5
        y = -R - 2.0
        prof = [(1.6 * math.cos(a), 1.2 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 14)[:-1]]
        P = [(sweep(prof, [(x0, y, z - 2.5), (x0 + 3, y, z), (x1 - 3, y, z), (x1, y, z - 2.5)], up=(0, 1, 0), smooth=True, per=3), m.black, None)]
        for xc in (x0 + (x1 - x0) * 0.25, x0 + (x1 - x0) * 0.7):
            P.append((rbox((xc - 6, y + 0.9, z - 1.4), (xc + 6, y + 1.6, z + 1.4), 0.4), m.ribs, puv(0, 2, 4, 12)))
        B = []
        for x in np.linspace(x0 + 6, x1 - 6, 3):
            P.append((rbox((x - 1.2, y, W / 2 - 4), (x + 1.2, y + 1.0, z), 0.3), m.black, None))
            P.append((rbox((x - 1.6, y, W / 2 - 5), (x + 1.6, -R + 1.0, W / 2 - 3), 0.3), m.black, None))
            pc, b = hexhead(m, (x, -R + 1.0, W / 2 - 4), (0, 1, 0), r=0.45, h=0.3)
            P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def running_boards(m, S):
    """Running boards: flat boards with ribbed rubber tops and aluminum edges, on three brackets each side."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.18, L / 2 - R * 1.18
        z0, z1 = W / 2 - 1, W / 2 + 8
        y = -R - 1.5
        P = [(rbox((x0, y - 1.2, z0), (x1, y, z1), 0.5), m.dark, None),
             (box((x0 + 1, y, z0 + 0.5), (x1 - 1, y + 0.4, z1 - 1.2)), m.ribs, puv(0, 2, 6, 6)),
             (rbox((x0, y - 1.2, z1 - 0.6), (x1, y + 0.6, z1 + 0.4), 0.3), m.alu, None)]
        B = []
        for x in np.linspace(x0 + 8, x1 - 8, 3):
            P.append((rbox((x - 1.6, y - 1.2, W / 2 - 5), (x + 1.6, -R + 1.0, W / 2 - 2), 0.3), m.black, None))
            pc, b = hexhead(m, (x, -R + 1.0, W / 2 - 3.5), (0, 1, 0), r=0.45, h=0.3)
            P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def tow_mirrors(m, S):
    """Tow mirrors: clip-on extended mirror heads on long arms, out past the trailer's sides."""
    L, H, W = S

    def right():
        z = W / 2
        P = [(rbox((-2.5, -3.0, z - 1.0), (2.5, 3.0, z + 1.4), 0.8), m.black, None)]
        for y in (-2.0, 2.0):
            P.append((tube([(0, y, z + 1.2), (0.5, y, z + 6.0), (0.5, y * 1.5, z + 9.0)], 0.5, segs=8), m.black, None))
        head = rbox((-1.2, -6.5, z + 8.4), (2.6, 5.5, z + 15.4), 1.2, steps=3)
        P.append((head, m.black, None))
        P.append((box((2.6, -5.6, z + 9.2), (2.75, 4.6, z + 14.6)), m.mirror, None))
        P.append((box((2.6, -6.2, z + 9.6), (2.8, -5.7, z + 14.2)), m.fog, None))
        pcs, bs = bolts_on(m, [(-2.5, -1.8, z + 0.2), (-2.5, 1.8, z + 0.2), (-2.5, 0.0, z + 0.2)], axis=(-1, 0, 0), r=0.35)
        return P + pcs, bs
    return both_sides(right)


def fifth_wheel(m, S):
    """Fifth-wheel hitch: the coupler plate with its jaws on two rails bolted across the bed floor over the axle."""
    L, H, W = S
    y0 = -H / 2
    P = []
    for x in (-8.0, 8.0):
        P.append((rbox((x - 1.8, y0, -W * 0.45), (x + 1.8, y0 + 1.6, W * 0.45), 0.3), m.black, None))
    for s in (-1, 1):
        P.append((extrude([(-6, y0 + 1.6), (6, y0 + 1.6), (3.5, y0 + 8.5), (-3.5, y0 + 8.5)], s * 9 - 1.0, s * 9 + 1.0), m.black, None))
    plate = extrude([(14 * math.cos(a), 14 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 26)[:-1]], -0.8, 0.8)
    plate = xf(plate, rot('x', math.pi / 2), (0, y0 + 9.2, 0))
    P.append((plate, m.dark, None))
    P.append((extrude([(4, -2.8), (15, -6.5), (15, 6.5), (4, 2.8)], -0.15, 0.15), m.black, None))
    P[-1] = (xf(P[-1][0], rot('x', math.pi / 2), (0, y0 + 10.1, 0)), m.black, None)
    P.append((cyl((-2.0, y0 + 10.0, 0), (0, 1, 0), 2.2, 0.6, segs=14), m.steel, None))
    P.append((tube([(-6, y0 + 9.5, 10), (-12, y0 + 9.5, 13)], 0.45, segs=6, smooth=False), m.red, None))
    pts = [(x, y0 + 1.6, s * W * 0.4) for x in (-8.0, 8.0) for s in (-1, 1)] + [(x, y0 + 1.6, s * W * 0.25) for x in (-8.0, 8.0) for s in (-1, 1)]
    sp, sb = bolts_on(m, pts, r=0.5)
    return P + sp, sb


def gooseneck(m, S):
    """Gooseneck hitch: a chrome ball on a plate in the bed floor over the axle, safety-chain loops beside it."""
    L, H, W = S
    y0 = -H / 2
    P = [(rbox((-5, y0 - 0.2, -5), (5, y0 + 0.4, 5), 0.3), m.dark, None),
         (cyl((0, y0 + 0.4, 0), (0, 1, 0), 1.3, 1.6, segs=14), m.chrome, None),
         (sphere((0, y0 + 3.4, 0), 2.0, segs=16), m.chrome, None)]
    for s in (-1, 1):
        P.append((torus((0, y0 + 0.6, s * 7.5), (1, 0, 0), 1.1, 0.3, segs=12, rsegs=5), m.steel, None))
    sp, sb = bolts_on(m, [(sx * 3.6, y0 + 0.4, sz * 3.6) for sx in (-1, 1) for sz in (-1, 1)], r=0.4)
    return P + sp, sb


# ---- street and show

def side_exhaust(m, S):
    """Side exhaust tips: a pair of chrome turn-down tips out from under each rocker, just ahead of the rear wheels."""
    L, H, W = S
    R = H / 2

    def right():
        P, B = [], []
        x = L / 2 - R * 1.25
        for dx in (-2.4, 2.4):
            pts = [(x + dx, -R + 3.0, W / 2 - 10), (x + dx, -R + 1.0, W / 2 - 3), (x + dx, -R + 0.2, W / 2 + 1.0)]
            P.append((tube(pts, 1.1, segs=12), m.chrome, None))
            P.append((torus((x + dx, -R + 0.2, W / 2 + 1.0), (0, -0.25, 1), 1.0, 0.18, segs=14, rsegs=4), m.chrome, None))
        P.append((rbox((x - 4.5, -R + 2.6, W / 2 - 9), (x + 4.5, -R + 3.6, W / 2 - 7), 0.3), m.dark, None))
        pcs, bs = bolts_on(m, [(x - 3.6, -R + 3.6, W / 2 - 8), (x + 3.6, -R + 3.6, W / 2 - 8)], r=0.35)
        return P + pcs, bs
    return both_sides(right)


def quad_tips(m, S):
    """Quad exhaust tips: two big round chrome tips at each back corner, poking out under the bumper."""
    L, H, W = S

    def right():
        P, B = [], []
        z0 = W / 2 - 16
        for dz in (-3.4, 3.4):
            c = (L / 2 - 4, 0.0, z0 + dz)
            P.append((lathe([(1.2, 0), (1.5, 0), (1.6, 7.0), (1.4, 7.2), (1.3, 6.6), (1.2, 0)], c, (1, 0, 0), 18), m.chrome, None))
            P.append((cyl((c[0] + 6.4, c[1], c[2]), (1, 0, 0), 1.25, 0.2, segs=16), m.black, None))
        P.append((rbox((L / 2 - 6, -1.4, z0 - 6), (L / 2 - 3, 1.4, z0 + 6), 0.5), m.dark, None))
        pcs, bs = bolts_on(m, [(L / 2 - 4.5, 1.4, z0 - 5.0), (L / 2 - 4.5, 1.4, z0 + 5.0)], r=0.3)
        return P + pcs, bs
    return both_sides(right)


def trim_strips(m, S):
    """Chrome trim strips: a bright molding along each side low on the doors, wheel to wheel."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.15, L / 2 - R * 1.15
        y = -R + 9.0
        z = W / 2 + 0.3
        prof = [(0.0, -0.9), (0.45, -0.7), (0.7, 0.0), (0.45, 0.7), (0.0, 0.9)]
        P = [(sweep([(b, -a) for a, b in prof][::-1], [(x, y, z) for x in np.linspace(x0, x1, 14)], up=(0, 1, 0)), m.chrome, None)]
        pcs, bs = bolts_on(m, [(x0 + 2, y - 0.9, z + 0.2), (x1 - 2, y - 0.9, z + 0.2)], axis=(0, -1, 0), r=0.25, mat=m.chrome)
        return P + pcs, bs
    return both_sides(right)


def bumper_guards(m, S, rear=False):
    """Bumper guards: a pair of chrome overriders standing on the bumper face with black rubber tips."""
    L, H, W = S
    x = (L / 2 + 0.2) if rear else (-L / 2 - 0.2)
    dx = 1 if rear else -1

    def right():
        z = W / 2 - 26
        y0, y1 = -H / 2 + 1, H / 2 * (0.2 if not rear else 0.1)
        P = [(rbox((min(x, x + dx * 3.6), y0, z - 1.8), (max(x, x + dx * 3.6), y1, z + 1.8), 1.4, steps=3), m.chrome, None),
             (rbox((min(x + dx * 3.2, x + dx * 4.4), y1 - 4, z - 1.2), (max(x + dx * 3.2, x + dx * 4.4), y1 - 1, z + 1.2), 0.5), m.rubber, None)]
        pcs, bs = bolts_on(m, [(x, (y0 + y1) / 2, z)], axis=(-dx, 0, 0), r=0.35, mat=m.chrome)
        pcs2, bs2 = bolts_on(m, [(x, y0 + 2, z)], axis=(-dx, 0, 0), r=0.35, mat=m.chrome)
        return P + pcs + pcs2, bs + bs2
    return both_sides(right)


def continental(m, S):
    """Continental kit: the spare in a painted, chrome-ringed cover standing behind an extended rear bumper."""
    L, H, W = S
    x = L / 2
    yb = -18.0   # the bumper extension's height below the middle of the tail
    r = 24.0   # wheel size (scale "wheel")
    c = np.array([x + 6.5, yb + r + 2.5, 0.0])
    P = [(rbox((x - 2, yb, -W * 0.36), (x + 11, yb + 2.6, W * 0.36), 1.0, steps=3), m.chrome, None)]
    cover = lathe([(0, -4.0), (r * 0.85, -4.0), (r, -3.0), (r, 3.0), (r * 0.85, 4.2), (r * 0.3, 4.6), (0, 4.7)], tuple(c), (1, 0, 0), 30)
    P.append((cover, m.paint, None))
    P.append((torus(tuple(c + (3.6, 0, 0)), (1, 0, 0), r * 0.9, 0.7, segs=30, rsegs=6), m.chrome, None))
    P.append((cyl(tuple(c + (4.4, 0, 0)), (1, 0, 0), r * 0.3, 0.8, fillet=0.3, segs=20), m.chrome, None))
    for s in (-1, 1):
        P.append((rbox((x - 1, yb + 2.6, s * (r * 0.6) - 1.0), (x + 4, c[1] - r * 0.4, s * (r * 0.6) + 1.0), 0.4), m.chrome, None))
    sp, sb = bolts_on(m, [(x + 1.5, yb + 2.6, z) for z in (-W * 0.3, -W * 0.12, W * 0.12, W * 0.3)], r=0.45, mat=m.chrome)
    return P + sp, sb


def fender_skirts(m, S):
    """Fender skirts: painted panels closing the rear wheel openings, a chrome strip along the bottom."""
    L, H, W = S
    R = H / 2

    def right():
        cx = L / 2
        z = W / 2 + 0.2
        pts = [(cx - R * 1.08 * math.cos(a), R * 1.08 * math.sin(a)) for a in np.linspace(0.0, math.pi, 18)]
        pts = [(cx + R * 1.08, -R * 0.35)] + pts[1:-1] + [(cx - R * 1.08, -R * 0.35)]
        panel = extrude(pts, z - 0.6, z + 0.3, bevel=0.25)
        P = [(panel, m.paint, puv(0, 1, R * 2, R * 2))]
        P.append((tube([(cx - R * 1.06, -R * 0.33, z + 0.3), (cx + R * 1.06, -R * 0.33, z + 0.3)], 0.35, segs=6, smooth=False), m.chrome, None))
        pcs, bs = bolts_on(m, [(cx - R * 0.7, -R * 0.35, z - 0.2), (cx + R * 0.7, -R * 0.35, z - 0.2)], axis=(0, -1, 0), r=0.35, mat=m.chrome)
        return P + pcs, bs
    return both_sides(right)


def lake_pipes(m, S):
    """Lake pipes: chrome pipes along each side under the doors, capped at the back, on two hangers."""
    L, H, W = S
    R = H / 2

    def right():
        x0, x1 = -L / 2 + R * 1.15, L / 2 - R * 1.25
        z = W / 2 + 2.0
        y = -R + 1.6
        P = [(cyl((x0, y, z), (1, 0, 0), 1.6, x1 - x0 - 2, fillet=0.6, segs=16), m.chrome, None),
             (tube([(x0 + 2, y, z), (x0 - 1, y + 2, W / 2 - 4), (x0 - 2, y + 4, W / 2 - 10)], 1.4, segs=12), m.chrome, None),
             (lathe([(1.6, 0), (2.0, 0.5), (2.0, 2.5), (0, 2.6)], (x1 - 2, y, z), (1, 0, 0), 16), m.chrome, None)]
        B = []
        for x in (x0 + (x1 - x0) * 0.3, x0 + (x1 - x0) * 0.75):
            P.append((rbox((x - 0.8, y + 1.2, W / 2 - 2), (x + 0.8, y + 4.0, z + 0.4), 0.3), m.chrome, None))
            pc, b = hexhead(m, (x, y + 4.0, W / 2 - 1), (0, 1, 0), r=0.35, h=0.25)
            P.append(pc); B.append(b)
        return P, B
    return both_sides(right)


def curb_feelers(m, S):
    """Curb feelers: springy wire feelers under the right-hand wheel arches, front and back."""
    L, H, W = S
    R = H / 2
    P, B = [], []
    for cx in (-L / 2, L / 2):
        x = cx + R * 0.9
        z = W / 2
        P.append((rbox((x - 1.2, -R * 0.2, z - 1.0), (x + 1.2, -R * 0.2 + 2.0, z + 0.4), 0.4), m.chrome, None))
        P.append((tube([(x, -R * 0.2, z), (x + 0.3, -R * 0.6, z + 2.0), (x + 0.6, -R + 2.5, z + 5.5)], 0.12, segs=5), m.chrome, None))
        P.append((sphere((x + 0.6, -R + 2.5, z + 5.5), 0.3, segs=8), m.chrome, None))
        pc, b = hexhead(m, (x, -R * 0.2 + 2.0, z - 0.3), (0, 1, 0), r=0.3, h=0.2)
        P.append(pc); B.append(b)
    return P, B


# ---- inside

def racing_seats(m, S):
    """Racing bucket seats: two shells with bolsters, cloth centers and harness slots, on rails."""
    import kitparts as kp
    L, H, W = S

    def right():
        Pp, Bb = kp.bucket(m, W / 2 - 13, -H / 2, -L / 2 + 1, L / 2 - 8, racing=True, w=22.0)
        return Pp, list(Bb) + [(L / 2 - 8 + 1.5, -H / 2 + 1.6, W / 2 - 13 - 8.0), (-L / 2 + 1 + 2.5, -H / 2 + 1.6, W / 2 - 13 + 8.0)]
    return both_sides(right)


def harness_bar(m, S):
    """Harness bar: a bar across the car behind the front seats, bolted to the pillars, harness guides on it."""
    L, H, W = S
    y = H * 0.1
    P = [_bar_tube([(0, y, -W / 2 + 1), (0, y, W / 2 - 1)], 1.3, m, 'dark')]
    bolts = []
    for s in (-1, 1):
        P.append((rbox((-2.5, y - 2.5, s * (W / 2 - 0.5) - 0.4), (2.5, y + 2.5, s * (W / 2 - 0.5) + 0.4), 0.3), m.dark, None))
        pcs, bs = bolts_on(m, [(-1.4, y + 1.4, s * (W / 2 - 0.9)), (1.4, y - 1.4, s * (W / 2 - 0.9))], axis=(0, 0, -s), r=0.4)
        P += pcs; bolts += bs
        for dz in (-3.2, 3.2):
            zz = s * (W / 2 - 25) + dz
            P.append((box((-0.2, y - 1.4, zz - 1.2), (0.2, y + 1.4, zz + 1.2)), m.webbing, puv(2, 1, 2.4, 2.8)))
            P.append((box((0.0, y - H / 2 + 2, zz - 1.2), (0.4, y - 1.4, zz + 1.2)), m.webbing, puv(2, 1, 2.4, 6)))
    return P, bolts


def roll_cage(m, S):
    """Roll cage: main hoop behind the front seats, bars up the A-pillars and over the roof, an X in each door."""
    L, H, W = S
    y0, y1 = -H / 2 + 1, H / 2 - 1.5
    xb = L / 2 - 4
    xa0 = -L / 2 + 2
    xa1 = -L / 2 + L * 0.38
    zo = W / 2 - 3
    r = 1.1
    P = [_bar_tube([(xb, y0, -zo), (xb, y1 - 4, -zo), (xb, y1, -zo + 4), (xb, y1, zo - 4), (xb, y1 - 4, zo), (xb, y0, zo)], r, m, 'dark')]
    for s in (-1, 1):
        z = s * zo
        P.append(_bar_tube([(xa0, y0 + H * 0.25, z), (xa1, y1, z * 0.96), (xb, y1, z * 0.92)], r, m, 'dark'))
        P.append(_bar_tube([(xa0, y0 + H * 0.25, z), (xa0 + 2, y0, z)], r, m, 'dark'))
        P.append(_bar_tube([(xa0 + 4, y0 + 6, z), (xb - 2, y0 + H * 0.45, z)], r * 0.9, m, 'dark'))
        P.append(_bar_tube([(xa0 + 4, y0 + H * 0.45, z), (xb - 2, y0 + 6, z)], r * 0.9, m, 'dark'))
    P.append(_bar_tube([(xb, y1 - 2, -zo + 4), (xb, y0 + 10, zo - 2)], r * 0.9, m, 'dark'))
    P.append(_bar_tube([(xb, y0 + H * 0.55, -zo), (xb, y0 + H * 0.55, zo)], r * 0.9, m, 'dark'))
    bolts = []
    for x in (xa0 + 2, xb):
        for s in (-1, 1):
            P.append((rbox((x - 2.6, y0 - 0.6, s * zo - 2.6), (x + 2.6, y0, s * zo + 2.6), 0.2), m.dark, None))
            pcs, bs = bolts_on(m, [(x - 1.6, y0, s * zo - 1.6), (x + 1.6, y0, s * zo + 1.6)], r=0.4)
            P += pcs; bolts += bs
    return P, bolts


def gauge_pod(m, S):
    """Gauge pod: a black pillar pod with two gauges (boost and oil) on the driver's A-pillar."""
    L, H, W = S
    P = [(rbox((-2.2, -4.5, -2.4), (2.4, 4.5, 2.6), 1.2, steps=3), m.leather, puv(1, 2, 9, 5))]
    for k, y in enumerate((2.0, -2.0)):
        c = (1.0, y, 0.6)
        P.append((cyl(c, (1, 0.15, 0.1), 1.8, 1.8, fillet=0.4, segs=18), m.black, None))
        face = (2.85, y + 0.28, 0.79)
        P.append((cyl(face, (1, 0.15, 0.1), 1.45, 0.08, segs=18), m.gauges,
                  lambda P_, N_, y=y, k=k: np.column_stack([0.25 + 0.5 * k + (P_[:, 2] - 0.79) / 5.8, 0.5 - (P_[:, 1] - y - 0.28) / 2.9])))
        P.append((torus((2.85, y + 0.28, 0.79), (1, 0.15, 0.1), 1.6, 0.18, segs=18, rsegs=4), m.chrome, None))
    sp, sb = bolts_on(m, [(-2.2, 3.4, 0), (-2.2, -3.4, 0)], axis=(-1, 0, 0), r=0.3, mat=m.black)
    return P + sp, sb


def short_shifter(m, S):
    """Short shifter: a stubby chrome lever in a rubber boot with a round black knob."""
    L, H, W = S
    y0 = -H / 2
    P = [(rbox((-4, y0, -3.5), (4, y0 + 0.6, 3.5), 0.3), m.dark, None),
         (lathe([(3.2, 0), (2.9, 0.8), (3.0, 1.4), (2.4, 2.2), (2.5, 2.8), (1.8, 3.6), (1.9, 4.2), (1.1, 5.0), (0.8, 5.6), (0, 5.7)],
                (0, y0 + 0.6, 0), (0, 1, 0), 18), m.rubber, None),
         (tube([(0, y0 + 4.5, 0), (0.6, y0 + 9.5, 0), (1.0, y0 + 11.0, 0)], 0.5, segs=8), m.chrome, None),
         (sphere((1.0, y0 + 12.2, 0), 1.7, segs=16), m.black, None),
         (cyl((1.0, y0 + 13.8, 0), (0, 1, 0), 1.0, 0.15, segs=14), m.alu, None)]
    sp, sb = bolts_on(m, [(sx * 3.0, y0 + 0.6, sz * 2.6) for sx in (-1, 1) for sz in (-1, 1)], r=0.35)
    return P + sp, sb


def eight_ball_shifter(m, S):
    """8-ball shifter: a tall chrome lever topped with a black 8-ball, chrome boot ring."""
    L, H, W = S
    y0 = -H / 2
    P = [(rbox((-4, y0, -3.5), (4, y0 + 0.6, 3.5), 0.3), m.chrome, None),
         (lathe([(3.0, 0), (2.6, 1.0), (1.6, 2.6), (0.9, 3.8), (0, 4.0)], (0, y0 + 0.6, 0), (0, 1, 0), 18), m.rubber, None),
         (tube([(0, y0 + 3.0, 0), (0.4, y0 + 10.0, 0), (1.6, y0 + 14.5, 0)], 0.45, segs=8), m.chrome, None)]
    c = np.array([1.6, y0 + 16.4, 0.0])
    ball = sphere(tuple(c), 2.2, segs=18)
    P.append((ball, m.ball8, lambda P_, N_: np.column_stack([np.arctan2(P_[:, 0] - c[0], P_[:, 2] - c[2]) / (2 * math.pi) + 0.5,
                                                            np.clip((c[1] + 2.2 - P_[:, 1]) / 4.4, 0, 1)])))
    sp, sb = bolts_on(m, [(sx * 3.0, y0 + 0.6, sz * 2.6) for sx in (-1, 1) for sz in (-1, 1)], r=0.35, mat=m.chrome)
    return P + sp, sb


def _wheel(m, S, rim_mat, rim_uv, spoke_mat, holes):
    L, H, W = S
    R = H / 2 - 0.9
    ax = (-1, 0, 0)
    P = [(torus((0, 0, 0), ax, R, 1.0, segs=40, rsegs=10), rim_mat, rim_uv),
         (lathe([(0, -1.0), (2.8, -0.9), (3.2, 0.2), (2.4, 1.2), (0, 1.4)], (0, 0, 0), ax, 22), m.black, None),
         (cyl((-1.3, 0, 0), ax, 1.9, 0.3, segs=20), m.chrome, None)]
    for a in (math.pi / 2, math.pi * 7 / 6, math.pi * 11 / 6):
        d = np.array([0, math.sin(a), math.cos(a)])
        u = np.array([0, -math.cos(a), math.sin(a)])
        blade = [tuple(d * 2.6 + u * 1.0), tuple(d * (R - 0.6) + u * 0.7), tuple(d * (R - 0.6) - u * 0.7), tuple(d * 2.6 - u * 1.0)]
        sp = extrude([(np.dot(p, [0, 0, 1]), np.dot(p, [0, 1, 0])) for p in blade], -0.3, 0.3)
        sp = xf(sp, rot('y', math.pi / 2), (0, 0, 0))
        P.append((sp, spoke_mat, None))
        if holes:
            for t in (0.45, 0.7):
                q = d * (R * t)
                P.append((cyl((0.32, q[1], q[2]), (1, 0, 0), 0.45, 0.05, segs=10), m.black, None))
    B = []
    for k in range(6):
        a = k * math.pi / 3
        p = (-1.0, 2.2 * math.sin(a), 2.2 * math.cos(a))
        pc, b = hexhead(m, p, ax, r=0.3, h=0.25, mat=m.chrome)
        P.append(pc); B.append(b)
    return P, B


def sport_wheel(m, S):
    """Sport steering wheel: a small leather-wrapped rim on three brushed spokes, the horn button in the middle."""
    return _wheel(m, S, m.leather, lambda P_, N_: np.column_stack([np.arctan2(P_[:, 1], P_[:, 2]) * 3, P_[:, 0] * 0.3]), m.alu, False)


def wood_wheel(m, S):
    """Wood steering wheel: a laminated wood rim on three polished spokes with lightening holes."""
    return _wheel(m, S, m.wood, lambda P_, N_: np.column_stack([np.arctan2(P_[:, 1], P_[:, 2]) * 2, P_[:, 0] * 0.4]), m.chrome, True)


def cb_radio(m, S):
    """CB radio: a radio under the dash on its bracket, the mic hanging on a coiled cord."""
    L, H, W = S
    y = 0.0
    P = [(rbox((-3.5, y - 1.6, -6.0), (3.5, y + 1.6, 6.0), 0.4), m.dark, None),
         (box((3.5, y - 1.3, -5.6), (3.62, y + 1.3, 5.6)), m.cbface, puv(2, 1, -11.2, -2.6, ou=0, ov=y)),
         (rbox((-2.0, y + 1.6, -7.0), (2.0, y + 2.2, 7.0), 0.2), m.black, None)]
    for s in (-1, 1):
        P.append((rbox((-2.0, y - 1.0, s * 6.5 - 0.3), (2.0, y + 2.2, s * 6.5 + 0.3), 0.15), m.black, None))
    mic = (4.5, y - 6.0, 3.5)
    P.append((rbox((mic[0] - 0.8, mic[1] - 2.2, mic[2] - 1.4), (mic[0] + 0.8, mic[1] + 2.2, mic[2] + 1.4), 0.7), m.black, None))
    coil = [(3.6 + 0.4 * math.cos(t), y - 1.6 - t * 0.12, 4.5 + 0.4 * math.sin(t)) for t in np.linspace(0, 6 * 2 * math.pi, 90)]
    P.append((tube(coil, 0.12, segs=5, smooth=False), m.black, None))
    sp, sb = bolts_on(m, [(0, y + 2.2, -5.5), (0, y + 2.2, 5.5)], r=0.35)
    return P + sp, sb


def dash_cam(m, S):
    """Dash cam: a small camera on a suction mount at the top of the windshield."""
    P = [(cyl((0.6, 1.6, 0), (1, 0.3, 0), 1.3, 0.3, segs=14), m.black, None),
         (tube([(0.4, 1.6, 0), (-0.5, 0.6, 0)], 0.3, segs=6, smooth=False), m.black, None),
         (rbox((-1.8, -1.2, -1.6), (0.2, 0.9, 1.6), 0.5), m.black, None),
         (cyl((-1.8, -0.2, 0.6), (-1, 0, 0), 0.6, 0.5, segs=12), m.dark, None),
         (cyl((-2.3, -0.2, 0.6), (-1, 0, 0), 0.4, 0.06, segs=12), m.glass, None),
         (cyl((-1.82, 0.5, -0.9), (-1, 0, 0), 0.15, 0.05, segs=6), m.red, None)]
    return P, [(0.6 + 0.3 * 0.96, 1.6 + 0.3 * 0.29, 0.9)]


def bike_lamps(m, S):
    """Driving lamps: two round lamps on a bar across the fork, below the headlight."""
    L, H, W = S

    def right():
        z = W / 2 - 4.5
        y = -H / 2 - 5.0
        P = [(tube([(1.0, y, 1.0), (1.0, y, z)], 0.75, segs=10, smooth=False), m.chrome, None)]
        P += round_lamp(m, (-0.2, y, z), (-1, 0, 0), 4.2, 3.6, lens='lamp', housing='chrome')
        pc, b = hexhead(m, (1.0, y + 0.75, 2.0), (0, 1, 0), r=0.45, h=0.3, mat=m.chrome)
        return P + [pc], [b]
    return both_sides(right)


def bike_cb(m, S):
    """Handlebar CB radio: a compact radio on the bars with a coiled cord to the headset jack."""
    L, H, W = S
    y = H / 2
    P = [(rbox((-2.5, y, -3.5), (2.0, y + 3.2, 3.5), 0.6), m.dark, None),
         (box((2.0, y + 0.6, -3.0), (2.12, y + 2.6, 3.0)), m.cbface, puv(2, 1, -6.0, -2.0, ou=0, ov=y + 1.6)),
         (rbox((-1.0, y - 1.2, -1.2), (1.0, y, 1.2), 0.3), m.black, None)]
    coil = [(-1.4 + 0.3 * math.cos(t), y + 0.4 - t * 0.08, 3.6 + 0.3 * math.sin(t)) for t in np.linspace(0, 4 * 2 * math.pi, 60)]
    P.append((tube(coil, 0.1, segs=5, smooth=False), m.black, None))
    sp, sb = bolts_on(m, [(0, y - 1.2, -0.8), (0, y - 1.2, 0.8)], axis=(0, -1, 0), r=0.25)
    return P + sp, sb


def bike_cam(m, S):
    """Handlebar camera: a small action camera on a bar clamp, looking ahead."""
    L, H, W = S
    y = H / 2
    P = [(cyl((0, y - 0.8, -1.2), (0, 0, 1), 0.9, 2.4, segs=12), m.black, None),
         (rbox((-0.6, y, -0.5), (0.6, y + 1.4, 0.5), 0.2), m.black, None),
         (rbox((-1.6, y + 1.4, -1.8), (1.6, y + 3.8, 1.8), 0.5), m.dark, None),
         (cyl((-1.6, y + 2.6, 0.5), (-1, 0, 0), 0.8, 0.5, segs=14), m.black, None),
         (cyl((-2.1, y + 2.6, 0.5), (-1, 0, 0), 0.55, 0.06, segs=14), m.glass, None)]
    return P, [(0, y - 0.8 + 0.9, -1.2 + 1.2)]



# ---- semi trailers (ids 1275-1284)

def icc_bumper(m, S):
    """Chrome ICC bumper: a polished rear underride bar with rounded end caps, two uprights with gussets and a
    diamond-plate step on the bar's top."""
    L, H, W = S
    y0 = -H / 2
    P = [(rbox((-L / 2, y0, -W / 2), (L / 2, y0 + 9, W / 2), 2.0), m.chrome, None),
         (rbox((-L / 2 - 0.4, y0 + 9, -W * 0.34), (L / 2 - 1.5, y0 + 10.2, W * 0.34), 0.3), m.diamond, puv(0, 2, 24, 24))]
    B = []
    for z in (-W * 0.24, W * 0.24):
        P.append((rbox((-L * 0.2, y0 + 9, z - 3.5), (L * 0.4, H / 2, z + 3.5), 1.2), m.chrome, None))
        P.append((obox((L * 0.25, y0 + 15, z), (2, 12, 1.4), rot('z', math.radians(-35)), 0.3), m.chrome, None))
        pc, bs = bolts_on(m, [(L * 0.1, H / 2, z - 1.8), (L * 0.1, H / 2, z + 1.8)], axis=(0, 1, 0), r=0.8, mat=m.chrome)
        P += pc; B += bs
    for s in (-1, 1):
        P.append((cyl((-L / 2 + 1, y0 + 4.5, s * W / 2), (0, 0, s), 4.2, 1.6, fillet=0.6), m.chrome, None))
        P.append((cyl((-L / 2 - 0.2, y0 + 4.5, s * (W / 2 - 6)), (-1, 0, 0), 1.6, 0.4), m.lens_red, None))
    return P, B


def led_markers(m, S):
    """LED marker kit: a row of oval LED marker lamps in chrome bezels along each side (amber, red at the back) and a
    thin black wiring strip between them."""
    L, H, W = S
    def right():
        P, B = [], []
        z = W / 2
        n = 9
        P.append((box((-L / 2 + 20, -0.4, z - 0.2), (L / 2 - 20, 0.4, z + 0.25)), m.black, None))
        for k in range(n):
            x = -L / 2 + 30 + k * (L - 60) / (n - 1)
            P.append((rbox((x - 4.2, -2.2, z), (x + 4.2, 2.2, z + 0.9), 0.4, steps=1), m.chrome, None))
            P.append((rbox((x - 3.4, -1.5, z + 0.8), (x + 3.4, 1.5, z + 1.5), 0.3, steps=1), m.lens_red if k == n - 1 else m.amber,
                      puv(0, 1, 7, 3, x, 0)))
        pc, bs = bolts_on(m, [(-L / 2 + 30 - 5.5, 0, z + 0.2), (L / 2 - 30 + 5.5, 0, z + 0.2)], axis=(0, 0, 1), r=0.4, mat=m.chrome)
        return P + pc, B + bs
    return both_sides(right)


def chrome_flaps(m, S):
    """Chrome mud flaps: polished stainless flaps with a weight bar along the bottom and a chrome spring hanger."""
    L, H, W = S
    def right():
        P, B = [], []
        zc, hw = W / 2 - 22, 21
        P.append((rbox((-0.5, -H / 2 + 6, zc - hw), (0.5, H / 2 - 6, zc + hw), 0.3), m.chrome, None))
        P.append((rbox((-1.2, -H / 2 + 4, zc - hw), (1.2, -H / 2 + 8, zc + hw), 0.6), m.chrome, None))
        P.append((rbox((-1.6, H / 2 - 6, zc - hw - 1), (1.6, H / 2 - 2, zc + hw + 1), 0.8), m.chrome, None))
        for z in (zc - hw + 6, zc + hw - 6):
            P.append((cyl((0, H / 2 - 2, z), (0, 1, 0), 1.0, 2.0), m.chrome, None))
        pc, bs = bolts_on(m, [(1.6, H / 2 - 4, zc - 12), (1.6, H / 2 - 4, zc + 12)], axis=(1, 0, 0), r=0.6, mat=m.chrome)
        return P + pc, B + bs
    return both_sides(right)


def trailer_hubcaps(m, S):
    """Chrome hub caps and lug nut covers on every outer wheel: a domed center cap in a ring of ten bullet covers."""
    L, H, W = S
    R = H / 2
    def right():
        P, B = [], []
        for cx in (-L / 2, L / 2):
            z = W / 2
            P.append((lathe([(0, 0), (R * 0.30, 0), (R * 0.30, 1.0), (R * 0.22, 3.0), (0, 3.8)], (cx, 0, z), (0, 0, 1), 24),
                      m.chrome, None))
            for k in range(10):
                a = 2 * math.pi * k / 10
                c = (cx + R * 0.42 * math.cos(a), R * 0.42 * math.sin(a), z)
                P.append((lathe([(0, 0), (1.3, 0), (1.3, 1.4), (0.8, 2.6), (0, 3.0)], c, (0, 0, 1), 10), m.chrome, None))
            B += [(cx + R * 0.3, 0, z + 1.0), (cx - R * 0.3, 0, z + 1.0)]
        return P, B
    return both_sides(right)


def trailer_spare_carrier(m, S):
    """Trailer spare tire carrier: a steel cradle under the frame with the spare lying flat in it, chained up."""
    L, H, W = S
    r = min(L, W) / 2 - 2
    y_t = -H / 2 + 7
    P = tire(m, (0, y_t, 0), (0, 1, 0), r, 10, rim=0.6)
    P.append((lathe([(0, 0), (r * 0.6, 0)], (0, y_t + 5.1, 0), (0, 1, 0), 24), m.steel, None))
    for z in (-r * 0.5, r * 0.5):
        P.append((box((-r - 2, -H / 2, z - 1.2), (r + 2, -H / 2 + 2, z + 1.2)), m.dark, None))
    B = []
    for x in (-r - 1, r + 1):
        P.append((box((x - 1, -H / 2, -r * 0.5 - 1.2), (x + 1, H / 2, -r * 0.5 + 1.2)), m.dark, None))
        P.append((box((x - 1, -H / 2, r * 0.5 - 1.2), (x + 1, H / 2, r * 0.5 + 1.2)), m.dark, None))
        pc, bs = bolts_on(m, [(x, H / 2 - 2, -r * 0.5), (x, H / 2 - 2, r * 0.5)], axis=(0, -1, 0), r=0.8)
        P += pc; B += bs
    P.append((tube([(0, y_t + 5, 0), (0, H / 4, 0), (0, H / 2, 0)], 0.6, smooth=False), m.steel, None))
    return P, B


def kingpin_lock(m, S):
    """Kingpin lock: a bright yellow round lock clamped round the kingpin under the coupler plate, keyed at the side."""
    L, H, W = S
    r = min(L, W) / 2
    P = [(cyl((0, -H / 2, 0), (0, 1, 0), r, H * 0.8, fillet=0.8), m.yellow, None),
         (cyl((0, H * 0.3, 0), (0, 1, 0), r * 0.55, H * 0.2, fillet=0.3), m.dark, None),
         (cyl((r - 0.4, -H / 2 + H * 0.4, 0), (1, 0, 0), 1.6, 1.6, fillet=0.3), m.chrome, None),
         (box((r + 1.0, -H / 2 + H * 0.4 - 0.25, -0.6), (r + 1.3, -H / 2 + H * 0.4 + 0.25, 0.6)), m.black, None)]
    pc, B = bolts_on(m, [(-r * 0.6, H / 2, -r * 0.4), (-r * 0.6, H / 2, r * 0.4)], axis=(0, 1, 0), r=0.7)
    return P + pc, B


def aero_skirts(m, S):
    """Aero side skirts: a painted panel down each side between the landing gear and the tires, its front lower
    corner cut back, on struts to the cross members."""
    L, H, W = S
    def right():
        P, B = [], []
        z = W / 2 - 2
        out = [(-L / 2 + 40, -H / 2), (L / 2, -H / 2), (L / 2, H / 2), (-L / 2, H / 2), (-L / 2, -H / 2 + 30)]
        P.append((extrude(out, z - 0.8, z, bevel=0.2), m.paint, None))
        P.append((box((-L / 2, H / 2 - 3, z - 2.5), (L / 2, H / 2, z - 0.8)), m.dark, None))
        xs = np.linspace(-L / 2 + 50, L / 2 - 20, 5)
        for x in xs:
            P.append((tube([(x, -H / 2 + 12, z - 0.9), (x, H / 2 - 2, z - 18)], 0.8, smooth=False), m.dark, None))
        pc, bs = bolts_on(m, [(x, H / 2 - 1.5, z - 2.5) for x in (xs[0], xs[2], xs[4])], axis=(0, 0, -1), r=0.6)
        return P + pc, B + bs
    return both_sides(right)


def aero_tail(m, S):
    """Rear aero tail (a fold-out boat tail): side and top panels angled in behind the rear doors, on hinges."""
    L, H, W = S
    P, B = [], []
    x0, x1 = -L / 2, L / 2
    tuck = L * 0.4
    for s in (-1, 1):
        q = [(x0, -H / 2 + 20, s * W / 2), (x1, -H / 2 + 30, s * (W / 2 - tuck)), (x1, H / 2 - tuck, s * (W / 2 - tuck)),
             (x0, H / 2, s * W / 2)]
        P.append((_quad_slab(q, s * np.array([0.0, 0, 1])), m.alu, None))
        P.append((box((x0 - 1.0, -H / 2 + 20, s * W / 2 - 1.2), (x0 + 1.0, H / 2, s * W / 2 + 1.2)), m.dark, None))
        pc, bs = bolts_on(m, [(x0 - 1.0, -H / 2 + 40, s * W / 2), (x0 - 1.0, H / 2 - 20, s * W / 2)], axis=(-1, 0, 0), r=0.6)
        P += pc; B += bs
    top = [(x0, H / 2, -W / 2), (x0, H / 2, W / 2), (x1, H / 2 - tuck, W / 2 - tuck), (x1, H / 2 - tuck, -(W / 2 - tuck))]
    P.append((_quad_slab(top, np.array([0.0, 1, 0])), m.alu, None))
    P.append((box((x0 - 1.0, H / 2 - 1.2, -W / 2), (x0 + 1.0, H / 2 + 1.2, W / 2)), m.dark, None))
    return P, B


def _quad_slab(q, n, t=0.8):
    """A thin flat panel through four corners (in order round the edge), t thick toward -n."""
    q = np.asarray(q, float)
    back = q - n * t
    tris = [(q[0], q[1], q[2]), (q[0], q[2], q[3]), (back[0], back[2], back[1]), (back[0], back[3], back[2])]
    for i in range(4):
        j = (i + 1) % 4
        tris += [(q[i], back[i], back[j]), (q[i], back[j], q[j])]
    T = np.array(tris)
    # wind each triangle outward (away from the panel's middle)
    c = (q.mean(0) + back.mean(0)) / 2
    for k in range(len(T)):
        nn = np.cross(T[k][1] - T[k][0], T[k][2] - T[k][0])
        if np.dot(nn, T[k].mean(0) - c) < 0: T[k] = T[k][::-1]
    return T


def trailer_toolbox(m, S):
    """Underbody tool box: a diamond-plate aluminum box hung under the deck on two brackets, lid hinge and latches."""
    L, H, W = S
    P = [(rbox((-L / 2, -H / 2, -W / 2), (L / 2, H / 2 - 3, W / 2), 0.8), m.diamond, puv(0, 1, 30, 30)),
         (box((-L / 2 + 2, H / 2 - 3, -W / 2 + 2), (-L / 2 + 5, H / 2, W / 2 - 2)), m.dark, None),
         (box((L / 2 - 5, H / 2 - 3, -W / 2 + 2), (L / 2 - 2, H / 2, W / 2 - 2)), m.dark, None),
         (box((-L / 2 + 4, H / 2 - 5, W / 2 - 0.2), (L / 2 - 4, H / 2 - 4, W / 2 + 0.5)), m.steel, None)]
    for x in (-L * 0.25, L * 0.25):
        P.append((rbox((x - 3, -H / 2 + H * 0.45, W / 2), (x + 3, -H / 2 + H * 0.45 + 3, W / 2 + 1.4), 0.4), m.chrome, None))
    pc, B = bolts_on(m, [(-L / 2 + 3.5, H / 2, -W / 4), (-L / 2 + 3.5, H / 2, W / 4), (L / 2 - 3.5, H / 2, -W / 4),
                         (L / 2 - 3.5, H / 2, W / 4)], axis=(0, 1, 0), r=0.7)
    return P + pc, B


def tarp_kit(m, S):
    """Tarp and strap kit: two rolled tarps lying across the deck's front end under yellow straps, and a row of
    orange corner protectors along each edge."""
    L, H, W = S
    y = -H / 2
    P, B = [], []
    for k, x in enumerate((-L / 2 + 26, -L / 2 + 48)):
        r = 8.5
        P.append((cyl((x, y + r, -W / 2 + 10), (0, 0, 1), r, W - 20, fillet=2.0, segs=20), m.canvas,
                  lambda P_, N_, x=x: np.column_stack([P_[:, 2] / 40, np.arctan2(P_[:, 1] - y - 8.5, P_[:, 0] - x) / math.pi])))
        for z in (-W * 0.25, W * 0.25):
            P.append((torus((x, y + r, z), (0, 0, 1), r + 0.3, 0.5, segs=20, rsegs=6), m.yellow, None))
    for s in (-1, 1):
        for x in np.linspace(-L / 2 + 90, L / 2 - 30, 8):
            z = s * (W / 2 - 1.5)
            P.append((rbox((x - 3, y, z - 1.5), (x + 3, y + 3, z + 1.5), 0.6), m.orange, None))
    pc, bs = bolts_on(m, [(-L / 2 + 26, y + 0.5, -W * 0.25 - 3), (-L / 2 + 26, y + 0.5, W * 0.25 + 3),
                          (-L / 2 + 48, y + 0.5, -W * 0.25 - 3), (-L / 2 + 48, y + 0.5, W * 0.25 + 3)], axis=(0, 1, 0), r=0.6)
    return P + pc, B + bs


def cab_back_box(m, S):
    """Back-of-cab tool box: a diamond-plate aluminum chest standing on the deck plate against the sleeper, a sloped
    lid on a full-length chrome hinge, two locking latches, side handles and rubber feet."""
    L, H, W = S
    y0, yt = -H / 2 + 1.0, H / 2 - 2.0
    P = [(rbox((-L / 2, y0, -W / 2), (L / 2, yt, W / 2), 0.8), m.diamond, puv(2, 1, 30, 30)),
         (obox((0.6, yt + 0.9, 0), (L + 1.2, 1.6, W + 1.0), rot('z', math.radians(-6)), 0.5), m.diamond, puv(2, 0, 30, 30)),
         (cyl((-L / 2 - 0.2, yt + 0.6, -W / 2 + 1), (0, 0, 1), 0.7, W - 2), m.chrome, None)]
    for z in (-W * 0.25, W * 0.25):
        P.append((rbox((L / 2, yt - 6, z - 2.5), (L / 2 + 1.2, yt - 1, z + 2.5), 0.4), m.chrome, None))
        P.append((cyl((L / 2 + 1.2, yt - 3.5, z), (1, 0, 0), 0.6, 0.5, segs=10), m.black, None))
    for s in (-1, 1):
        P.append((tube([(-L * 0.2, yt - 6, s * W / 2), (-L * 0.2, yt - 6, s * (W / 2 + 2)), (L * 0.2, yt - 6, s * (W / 2 + 2)),
                        (L * 0.2, yt - 6, s * W / 2)], 0.5, smooth=False), m.chrome, None))
        for x in (-L / 2 + 3, L / 2 - 3):
            P.append((box((x - 2, -H / 2, s * (W / 2 - 4) - 2), (x + 2, y0, s * (W / 2 - 4) + 2)), m.rubber, None))
    pc, B = bolts_on(m, [(x, y0 + 0.1, s * (W / 2 - 10)) for x in (-L / 2 + 4, L / 2 - 4) for s in (-1, 1)],
                     axis=(0, 1, 0), r=0.7)
    return P + pc, B


# ================================================================= the catalog

def A(pid, key, name, spot, build, price, classes, scale='uniform', tab='body', slot='', clashes=(), slot_with=(),
      conform='', band=0.0, swaps=(), needs=(), covers=(), fits='car'):
    return dict(id=pid, key=key, name=name, spot=spot, build=build, price=price, classes=list(classes), scale=scale,
                tab=tab, slot=slot, clashes=list(clashes), slot_with=list(slot_with), conform=conform, band=band,
                swaps=list(swaps), needs=list(needs), covers=list(covers), fits=fits)


MUSCLE = ['muscle', 'hotrod']
SPORTY = ['sport', 'tuner', 'race']
TRUCKS = ['pickup', 'suv', 'offroad']
CARS = ['sedan', 'coupe', 'hatch', 'wagon', 'convertible']
ROOFED = ['sedan', 'hatch', 'wagon', 'suv', 'minivan', 'pickup', 'van']

CATALOG = [
    # hood (X1)
    A(1200, 'shaker_scoop', 'Shaker Scoop', 'hood_center', shaker, (30, 320), MUSCLE, slot='hood_scoop',
      slot_with=['Hood Scoop'], conform='top', band=2.0, needs=['Hood'], covers=['Hood']),
    A(1201, 'cowl_scoop', 'Cowl Induction Scoop', 'hood_rear', cowl_scoop, (25, 260), MUSCLE + ['sport', 'pickup'],
      slot='hood_scoop', slot_with=['Hood Scoop'], conform='top', band=0.0, needs=['Hood'], covers=['Hood']),
    A(1202, 'ram_air_scoop', 'Ram Air Scoop', 'hood_center', ram_air, (25, 240), MUSCLE + ['sport', 'tuner', 'pickup'],
      slot='hood_scoop', slot_with=['Hood Scoop'], conform='top', needs=['Hood'], covers=['Hood']),
    A(1203, 'naca_duct', 'NACA Duct', 'hood_center', naca, (10, 90), SPORTY + ['muscle', 'hatch', 'coupe'],
      slot='hood_scoop', slot_with=['Hood Scoop'], conform='top', needs=['Hood'], covers=['Hood']),
    A(1204, 'hood_pins', 'Hood Pins', 'hood_front', hood_pins, (4, 45), SPORTY + MUSCLE + ['rally'], scale='pairs',
      conform='top', needs=['Hood'], covers=['Hood']),
    A(1205, 'hood_bra', 'Hood Bra', 'hood_front', hood_bra, (8, 85), CARS + ['suv', 'minivan', 'pickup', 'sport', 'muscle'],
      scale='fit', conform='top', covers=['Hood']),
    A(1206, 'hood_ornament', 'Hood Ornament', 'hood_front', hood_ornament, (6, 75), ['classic', 'antique', 'luxury', 'cab', 'semi'],
      conform='top', covers=['Hood']),
    # roof (X1)
    A(1207, 'sun_visor', 'Sun Visor', 'visor', sun_visor, (12, 140), ['antique', 'semi', 'oldtruck', 'truck_md'], scale='fit'),
    A(1208, 'roof_spoiler', 'Roof Spoiler', 'roof_rear', roof_spoiler, (14, 160), ['hatch', 'suv', 'wagon', 'minivan'],
      scale='fit', conform='top', band=3.0),
    A(1209, 'window_louvers', 'Rear Window Louvers', 'rear_window', louvers, (15, 180), ['fastback'], scale='fit'),
    A(1210, 'crossbars', 'Crossbar Roof Rack', 'roof_top', crossbars, (12, 150), ROOFED, scale='fit', slot='roof',
      slot_with=['Roof Rack'], conform='top', band=4.0),
    A(1211, 'cargo_basket', 'Cargo Basket', 'roof_top', cargo_basket, (20, 230), ['suv', 'pickup', 'offroad', 'van', 'wagon'],
      scale='fit', slot='roof', slot_with=['Roof Rack'], conform='top', band=4.0),
    A(1212, 'rooftop_tent', 'Rooftop Tent', 'roof_top', roof_tent, (90, 1100), ['suv', 'pickup', 'offroad', 'wagon', 'van'],
      scale='fit', slot='roof', slot_with=['Roof Rack'], conform='top', band=4.0),
    A(1213, 'roof_bike_rack', 'Roof Bike Rack', 'roof_top', roof_bikes, (25, 280), ['sedan', 'hatch', 'wagon', 'suv', 'minivan'],
      slot='roof', slot_with=['Roof Rack'], conform='top', band=4.0),
    A(1214, 'kayak_rack', 'Kayak Rack', 'roof_top', kayak_rack, (30, 340), ['sedan', 'hatch', 'wagon', 'suv', 'minivan', 'pickup'],
      slot='roof', slot_with=['Roof Rack'], conform='top', band=4.0),
    # aero (X2)
    A(1215, 'ducktail', 'Ducktail Spoiler', 'deck_rear', ducktail, (15, 170), ['muscle', 'sport', 'coupe', 'fastback'], scale='fit',
      slot='rear_wing', slot_with=['Rear Spoiler', 'Spoiler'], conform='top'),
    A(1216, 'gt_wing', 'GT Wing', 'deck_rear', gt_wing, (35, 420), SPORTY + ['muscle'], scale='fit', slot='rear_wing',
      slot_with=['Rear Spoiler', 'Spoiler'], conform='top', band=9.0),
    A(1217, 'whale_tail', 'Whale Tail', 'deck_rear', whale_tail, (25, 300), ['sport', 'tuner', 'coupe'], scale='fit',
      slot='rear_wing', slot_with=['Rear Spoiler', 'Spoiler'], conform='top', band=6.0),
    A(1218, 'chin_spoiler', 'Chin Spoiler', 'chin', chin_spoiler, (8, 95), ['muscle', 'sport', 'tuner', 'coupe', 'sedan', 'hatch', 'police'],
      scale='fit', slot='front_lip'),
    A(1219, 'front_lip', 'Front Lip', 'chin', front_lip, (10, 120), SPORTY + ['muscle', 'coupe', 'sedan', 'hatch', 'wagon', 'luxury'],
      scale='fit', slot='front_lip'),
    A(1220, 'splitter', 'Splitter', 'chin', splitter, (20, 260), SPORTY + ['muscle'], scale='fit', slot='front_lip'),
    A(1221, 'side_skirts', 'Side Skirts', 'rockers', side_skirts, (20, 240), SPORTY + ['muscle', 'coupe', 'sedan', 'hatch', 'luxury'],
      scale='axles', slot='rocker', conform='side', band=3.0),
    A(1222, 'diffuser', 'Rear Diffuser', 'tail_low', diffuser, (20, 280), SPORTY + ['muscle'], scale='fit', slot='under_rear',
      slot_with=['Tow Hitch']),
    A(1223, 'canards', 'Canards', 'nose', canards, (8, 110), SPORTY, scale='pairs'),
    # lights (X3)
    A(1224, 'roof_light_bar', 'Roof Light Bar', 'roof_front', roof_lightbar, (30, 380), TRUCKS + ['van', 'semi', 'truck_md', 'rally'],
      scale='fit', slot='roof_lights', slot_with=['Police Light Bar', 'Roof Spots'], conform='top', band=5.0),
    A(1225, 'bumper_light_bar', 'Bumper Light Bar', 'nose', bumper_lightbar, (20, 220), TRUCKS + ['truck_md'], scale='fit'),
    A(1226, 'ditch_lights', 'Ditch Lights', 'cowl', ditch_lights, (12, 140), TRUCKS, scale='pairs', conform='top'),
    A(1227, 'offroad_lamps', 'Off-Road Lamps', 'nose', offroad_lamps, (18, 190), TRUCKS + ['rally'], scale='pairs',
      slot='bumper_lamps', slot_with=['Spotlights', 'Front Spots']),
    A(1228, 'fog_lamps', 'Fog Lamps', 'nose', fog_lamps, (10, 120), CARS + ['suv', 'pickup', 'van', 'minivan', 'semi', 'truck_md', 'rv'],
      scale='pairs'),
    A(1229, 'rock_lights', 'Rock Lights', 'wheels', rock_lights, (12, 150), TRUCKS, scale='axles'),
    A(1230, 'roof_beacon', 'Roof Beacon', 'roof_center', roof_beacon, (10, 110), ['work', 'pickup', 'truck_md', 'semi', 'van'],
      slot='roof_lights', slot_with=['Police Light Bar', 'Service Light', 'Taxi Sign'], conform='top'),
    # armor (X4)
    A(1231, 'bull_bar', 'Bull Bar', 'front_bar', bull_bar, (25, 320), TRUCKS + ['van', 'semi', 'truck_md'], scale='fit',
      slot='front_bar', slot_with=['Push Bar']),
    A(1232, 'grille_guard', 'Grille Guard', 'front_bar', grille_guard, (35, 450), ['pickup', 'suv', 'van', 'semi', 'truck_md', 'rv'],
      scale='fit', slot='front_bar', slot_with=['Push Bar']),
    A(1233, 'push_bar', 'Push Bumper', 'front_bar', push_bar, (20, 240), ['police', 'cab', 'suv', 'pickup'], scale='fit',
      slot='front_bar', slot_with=['Push Bar']),
    A(1234, 'winch_bumper', 'Winch Bumper', 'front_bar', winch_bumper, (60, 900), TRUCKS, scale='fit', slot='front_bar',
      slot_with=['Push Bar']),
    A(1235, 'rock_sliders', 'Rock Sliders', 'rockers', rock_sliders, (25, 340), TRUCKS, scale='axles', slot='rocker',
      tab='running_gear'),
    A(1236, 'skid_plate', 'Front Skid Plate', 'under_front', skid_plate, (15, 200), TRUCKS + ['rally'], scale='fit',
      tab='running_gear', slot_with=['Skid Plate']),
    A(1237, 'snorkel', 'Snorkel', 'snorkel', snorkel, (25, 330), TRUCKS, scale='fit'),
    A(1238, 'fender_flares', 'Fender Flare Kit', 'arches', fender_flares, (25, 300), TRUCKS, scale='axles', slot='arches'),
    A(1239, 'spare_carrier', 'Spare Tire Carrier', 'tail', spare_carrier, (30, 380), ['offroad', 'suv', 'camper'],
      scale='spare', tab='running_gear', slot='tail_carrier', slot_with=['Spare Tire', 'Spare Wheel']),
    A(1240, 'jerry_cans', 'Jerry Can Mounts', 'tail', jerry_cans, (12, 140), ['offroad', 'suv', 'camper'], scale='pairs'),
    # truck bed and towing (X5)
    A(1241, 'tonneau', 'Tonneau Cover', 'bed_box', tonneau, (30, 420), ['pickup'], scale='fit', slot='bed_top'),
    A(1242, 'bed_liner', 'Bed Liner', 'bed_box', bed_liner, (20, 260), ['pickup'], scale='fit'),
    A(1243, 'toolbox', 'Crossover Toolbox', 'bed_front', toolbox, (25, 330), ['pickup'], scale='fit', slot='bed_top',
      slot_with=['Tool Box']),
    A(1244, 'headache_rack', 'Headache Rack', 'bed_front', headache_rack, (25, 300), ['pickup'], scale='fit', slot='bed_front',
      slot_with=['Roll Bar']),
    A(1245, 'bed_rack', 'Bed Rack', 'bed_box', bed_rack, (40, 480), ['pickup'], scale='fit', slot='bed_top', clashes=['bed_front']),
    A(1246, 'tailgate_net', 'Tailgate Net', 'bed_box', tailgate_net, (6, 70), ['pickup'], scale='fit', swaps=['Tailgate']),
    A(1247, 'mud_flaps', 'Mud Flaps', 'arches', mud_flaps, (6, 70), TRUCKS + ['van', 'rally', 'truck_md', 'rv', 'camper'],
      scale='axles', slot_with=['Mud Flaps']),
    A(1248, 'side_steps', 'Side Steps', 'rockers', side_steps, (20, 260), ['pickup', 'suv', 'van'], scale='axles', slot='rocker',
      slot_with=['Running Board']),
    A(1249, 'running_boards', 'Running Boards', 'rockers', running_boards, (25, 320), ['pickup', 'suv', 'van'], scale='axles',
      slot='rocker', slot_with=['Running Board']),
    A(1250, 'tow_mirrors', 'Tow Mirrors', 'mirrors', tow_mirrors, (10, 130), ['pickup', 'suv', 'van', 'rv'], scale='pairs'),
    A(1251, 'fifth_wheel', 'Fifth-Wheel Hitch', 'bed_box', fifth_wheel, (60, 950), ['hd'], tab='running_gear', slot='bed_hitch',
      clashes=['bed_top'], conform='top', band=1.0),
    A(1252, 'gooseneck', 'Gooseneck Hitch', 'bed_box', gooseneck, (25, 320), ['hd'], tab='running_gear', slot='bed_hitch',
      conform='top', band=1.0),
    # street and show (X6)
    A(1253, 'side_exhaust', 'Side Exhaust Tips', 'rockers', side_exhaust, (15, 160), MUSCLE + ['sport'], scale='axles',
      tab='running_gear', slot='side_exhaust', slot_with=['Side Pipes']),
    A(1254, 'quad_tips', 'Quad Exhaust Tips', 'tail_low', quad_tips, (20, 220), ['sport', 'muscle', 'luxury', 'tuner'], scale='pairs',
      tab='running_gear'),
    A(1255, 'trim_strips', 'Chrome Trim Strips', 'rockers', trim_strips, (6, 70), ['classiccar', 'luxury', 'sedan', 'wagon', 'cab'],
      scale='axles', conform='side', band=0.0),
    A(1256, 'bumper_guards', 'Front Bumper Guards', 'nose', bumper_guards, (8, 90), ['classiccar', 'luxury', 'cab', 'oldtruck'],
      scale='pairs'),
    A(1257, 'rear_bumper_guards', 'Rear Bumper Guards', 'tail_low', lambda m, S: bumper_guards(m, (S[0], 18, S[2]), rear=True),
      (8, 90), ['classiccar', 'luxury', 'cab', 'oldtruck'], scale='pairs'),
    A(1258, 'continental_kit', 'Continental Kit', 'tail', continental, (40, 520), ['luxury', 'classiccar', 'hotrod'], scale='wheel',
      slot='tail_carrier', slot_with=['Spare Tire', 'Spare Wheel']),
    A(1259, 'fender_skirts', 'Rear Fender Skirts', 'arches', fender_skirts, (14, 160), ['skirts'], scale='axles', slot='arches',
      slot_with=['Left Rear Fender Skirt', 'Right Rear Fender Skirt', 'Left Fender Skirt', 'Right Fender Skirt'],
      conform='side', band=1.0),
    A(1260, 'lake_pipes', 'Lake Pipes', 'rockers', lake_pipes, (25, 300), ['hotrod', 'classiccar'], scale='axles', tab='running_gear',
      slot='side_exhaust', slot_with=['Side Pipes']),
    A(1261, 'curb_feelers', 'Curb Feelers', 'arches', curb_feelers, (3, 30), ['classiccar', 'luxury', 'cab'], scale='axles'),
    # inside (X7)
    A(1262, 'racing_buckets', 'Racing Bucket Seats', 'front_seats', racing_seats, (40, 520), SPORTY + ['muscle', 'hotrod', 'rally'],
      scale='pairs', swaps=['Front Seats|Seats|Front Seat']),
    A(1263, 'harness_bar', 'Harness Bar', 'seat_backs', harness_bar, (15, 180), SPORTY + ['muscle', 'rally'], scale='fit', slot='cage'),
    A(1264, 'roll_cage', 'Roll Cage', 'cabin', roll_cage, (80, 900), SPORTY + ['muscle', 'rally', 'offroad'], scale='fit', slot='cage'),
    A(1265, 'gauge_pod', 'Gauge Pod', 'gauge_pod', gauge_pod, (10, 120), SPORTY + ['muscle', 'hotrod', 'pickup', 'offroad']),
    A(1266, 'short_shifter', 'Short Shifter', 'console', short_shifter, (15, 190), SPORTY + ['muscle', 'rally'], slot='shifter'),
    A(1267, 'eight_ball_shifter', '8-Ball Shifter', 'console', eight_ball_shifter, (6, 60), ['hotrod', 'classiccar', 'oldtruck', 'muscle'],
      slot='shifter'),
    A(1268, 'sport_wheel', 'Sport Steering Wheel', 'steering', sport_wheel, (15, 210),
      SPORTY + ['muscle', 'rally', 'offroad', 'pickup', 'suv', 'hatch', 'sedan', 'coupe'], scale='fit', swaps=['Steering Wheel']),
    A(1269, 'wood_wheel', 'Wood Steering Wheel', 'steering', wood_wheel, (20, 260), ['classiccar', 'luxury', 'hotrod', 'oldtruck'],
      scale='fit', swaps=['Steering Wheel']),
    A(1270, 'cb_radio', 'CB Radio', 'under_dash', cb_radio, (10, 120), ['work', 'pickup', 'semi', 'truck_md', 'van', 'offroad', 'rv', 'cab'],
      slot_with=['Radio Box']),
    A(1271, 'dash_cam', 'Dash Cam', 'dash_cam', dash_cam, (6, 80), ['modern']),
    # bikes
    A(1272, 'bike_lamps', 'Driving Lamps', 'bike_front', bike_lamps, (10, 140), ['tourer', 'cruiser', 'police', 'standard'],
      scale='pairs', fits='bike', slot='bike_lamps', slot_with=['Spotlights', 'Fog Lights', 'Police Lights']),
    A(1273, 'bike_cb', 'Handlebar CB Radio', 'bike_bars', bike_cb, (12, 150), ['tourer', 'police'], fits='bike',
      slot_with=['Radio Box']),
    A(1274, 'bike_cam', 'Handlebar Camera', 'bike_bars', bike_cam, (6, 80), ['modern'], fits='bike'),
    # semi trailers (kind semi_trailer: src/partlib.cpp add_body_spots "tr_*" spots)
    A(1275, 'icc_bumper', 'Chrome ICC Bumper', 'tr_bumper', icc_bumper, (90, 650), ['semi_trailer'], scale='fit',
      tab='running_gear', swaps=['Rear Bumper']),
    A(1276, 'led_markers', 'LED Marker Light Kit', 'tr_markers', led_markers, (40, 320), ['semi_trailer'], scale='fit'),
    A(1277, 'chrome_flaps', 'Chrome Mud Flaps', 'tr_flaps', chrome_flaps, (60, 420), ['semi_trailer'], scale='fit',
      tab='running_gear', swaps=['Mud Flaps']),
    A(1278, 'trailer_hubcaps', 'Chrome Hub Caps', 'wheels', trailer_hubcaps, (60, 480), ['semi_trailer'], scale='axles',
      tab='running_gear'),
    A(1279, 'trailer_spare', 'Spare Tire Carrier', 'tr_under', trailer_spare_carrier, (120, 700), ['semi_trailer'],
      tab='running_gear'),
    A(1280, 'kingpin_lock', 'Kingpin Lock', 'tr_kingpin', kingpin_lock, (30, 180), ['semi_trailer'], tab='running_gear'),
    A(1281, 'aero_skirts', 'Aero Side Skirts', 'tr_skirts', aero_skirts, (400, 2600), ['aero_van'], scale='fit'),
    A(1282, 'aero_tail', 'Rear Aero Tail', 'tr_tail', aero_tail, (350, 2200), ['long_van'], scale='fit'),
    A(1283, 'trailer_toolbox', 'Underbody Tool Box', 'tr_box', trailer_toolbox, (80, 520), ['work_trailer'],
      tab='running_gear'),
    A(1284, 'tarp_kit', 'Tarp and Strap Kit', 'tr_deck', tarp_kit, (150, 900), ['flatdeck'], scale='fit'),
    A(1285, 'cab_back_box', 'Back of Cab Tool Box', 'cab_back', cab_back_box, (180, 1100), ['semi']),
]

# ---------------------------------------------------------------- vehicle classes (parts/library/classes.json)
# Body style and use for every shipped vehicle, beside car.json "class" / "tags", its type and its year
# (src/partlib.cpp vehicle_classes). Tags: sedan coupe hatch wagon convertible fastback pickup hd suv minivan van
# semi truck_md offroad rally tuner classiccar oldtruck skirts + the customers' classes (family work muscle luxury
# cab hotrod race sport police cruiser tourer...). Bikes, rigs, campers and RVs also get their type's list (KINDS).

KINDS = {'rig': ['semi'], 'camper': ['camper'], 'rv': ['rv'], 'trailer': ['camper']}

V = {
    # the 14 official cars
    'Mustang': ('1967', 'muscle coupe fastback classiccar'), 'torino': ('1972', 'muscle coupe fastback classiccar'),
    'tbird': ('1964', 'luxury coupe classiccar skirts'), 'cammod': ('1969', 'muscle hotrod coupe classiccar'),
    'f150': ('1977', 'work pickup hd oldtruck'), 'F350': ('1990', 'work pickup hd truck_md'),
    'bronco': ('1978', 'work suv offroad oldtruck'), 'cab': ('1977', 'cab sedan classiccar skirts'),
    'ecoline': ('1985', 'work van oldtruck'), 'escort': ('1987', 'family hatch'), 'fairmont': ('1979', 'family sedan'),
    'dbuggy': ('1970', 'hotrod offroad'), 'Indycar': ('1995', 'race'), 'santa': ('1900', 'holiday'),
    # 2002-2010 cars
    'scion_xb': ('2004', 'family hatch tuner'), 'crown_victoria_sedan': ('2003', 'family sedan luxury'),
    'crown_victoria_police': ('2003', 'police sedan'), 'crown_victoria_taxi': ('2003', 'cab sedan'),
    'jeep_wrangler': ('2007', 'offroad suv'), 'ford_f150_2004': ('2004', 'work pickup hd'),
    'ford_e150_van': ('2003', 'work van'), 'chrysler_300': ('2005', 'luxury sedan'), 'chevrolet_impala': ('2006', 'family sedan'),
    'chevrolet_silverado': ('2007', 'work pickup hd'), 'honda_civic': ('2006', 'family sedan tuner'),
    'chevrolet_cobalt': ('2005', 'sport coupe tuner'), 'ford_mustang_2005': ('2005', 'muscle coupe fastback'),
    'toyota_camry_2007': ('2007', 'family sedan'), 'chrysler_pt_cruiser': ('2005', 'family wagon'),
    'dodge_ram_2003': ('2003', 'work pickup hd'), 'hummer_h2': ('2003', 'offroad suv luxury'),
    'dodge_charger_2006': ('2006', 'muscle sedan'), 'dodge_challenger_2008': ('2008', 'muscle coupe'),
    'chevrolet_camaro_2010': ('2010', 'muscle coupe fastback'), 'toyota_prius_2004': ('2004', 'family hatch'),
    'ford_explorer_2002': ('2002', 'family suv'), 'dodge_grand_caravan_2008': ('2008', 'family minivan'),
    'chevrolet_hhr': ('2006', 'family wagon'), 'toyota_tacoma_2005': ('2005', 'work pickup offroad'),
    'vw_jetta_2002': ('2002', 'family sedan tuner'), 'subaru_wrx_2002': ('2002', 'sport sedan tuner rally'),
    'ford_f250_super_duty': ('2005', 'work pickup hd'), 'chevrolet_tahoe_2007': ('2007', 'family suv'),
    'honda_accord_2003': ('2003', 'family sedan'), 'pontiac_gto_2004': ('2004', 'muscle coupe'),
    'chevrolet_ssr': ('2004', 'hotrod pickup convertible'), 'toyota_fj_cruiser': ('2007', 'offroad suv'),
    'dodge_sprinter_2006': ('2006', 'work van'), 'mini_cooper_2002': ('2002', 'sport hatch tuner rally'),
    'ford_escape_2005': ('2005', 'family suv'), 'chevrolet_corvette_2005': ('2005', 'sport coupe'),
    'ford_ranger_2004': ('2004', 'work pickup'), 'honda_odyssey_2005': ('2005', 'family minivan'),
    'dodge_caliber_2007': ('2007', 'family hatch'), 'ford_mustang_2003': ('2003', 'muscle coupe fastback'),
    'ford_fusion_2006': ('2006', 'family sedan'), 'toyota_tundra_2007': ('2007', 'work pickup hd'),
    'chevrolet_colorado_2004': ('2004', 'work pickup'), 'dodge_dakota_2005': ('2005', 'work pickup'),
    'nissan_frontier_2005': ('2005', 'work pickup offroad'), 'chevrolet_avalanche_2002': ('2002', 'work pickup hd'),
    'chevy_trailblazer_2002': ('2002', 'family suv'), 'ford_expedition_2003': ('2003', 'family suv'),
    'jeep_grand_cherokee_2005': ('2005', 'family suv offroad'), 'jeep_liberty_2002': ('2002', 'family suv offroad'),
    'toyota_4runner_2003': ('2003', 'family suv offroad'), 'dodge_durango_2004': ('2004', 'family suv'),
    'honda_crv_2007': ('2007', 'family suv'), 'toyota_rav4_2006': ('2006', 'family suv'),
    'chevrolet_equinox_2005': ('2005', 'family suv'), 'honda_pilot_2009': ('2009', 'family suv'),
    'toyota_highlander_2008': ('2008', 'family suv'), 'ford_edge_2007': ('2007', 'family suv'),
    'subaru_forester_2003': ('2003', 'family wagon suv rally'), 'chevrolet_traverse_2009': ('2009', 'family suv'),
    'jeep_patriot_2007': ('2007', 'family suv offroad'), 'toyota_sienna_2004': ('2004', 'family minivan'),
    'ford_freestar_2004': ('2004', 'family minivan'), 'chevrolet_uplander_2005': ('2005', 'family minivan'),
    'kia_sedona_2006': ('2006', 'family minivan'), 'chevrolet_express_2003': ('2003', 'work van'),
    'chevrolet_malibu_2004': ('2004', 'family sedan'), 'nissan_altima_2002': ('2002', 'family sedan'),
    'ford_taurus_2002': ('2002', 'family sedan'), 'hyundai_sonata_2006': ('2006', 'family sedan'),
    'toyota_corolla_2003': ('2003', 'family sedan tuner'), 'ford_focus_2002': ('2002', 'sport hatch tuner'),
    'pontiac_sunfire_2003': ('2003', 'sport coupe tuner'), 'mazda3_2004': ('2004', 'sport hatch tuner'),
    'nissan_sentra_2007': ('2007', 'family sedan tuner'), 'ford_thunderbird_2002': ('2002', 'luxury convertible skirts'),
    'pontiac_firebird_2002': ('2002', 'muscle coupe fastback'), 'pontiac_firebird_ttop': ('2002', 'muscle coupe fastback'), 'plymouth_prowler_2002': ('2002', 'hotrod convertible'),
    'mazda_mx5_2006': ('2006', 'sport convertible'), 'ford_gt_2005': ('2005', 'sport coupe race'),
    # medium-duty trucks among the rigs
    'ford_f800': ('1979', 'work truck_md'), 'international_4900': ('1996', 'work truck_md'),
    # semi trailers (their kind adds "semi_trailer"): which trailer accessories suit each type
    'wabash_dry_van': ('2005', 'aero_van long_van'), 'utility_reefer': ('2008', 'aero_van long_van'),
    'pup_trailer': ('2004', 'aero_van'), 'fruehauf_40ft_van': ('1965', ''),
    'fontaine_flatbed': ('2006', 'flatdeck work_trailer'), 'transcraft_step_deck': ('2004', 'flatdeck work_trailer'),
    'trail_king_lowboy': ('2007', 'flatdeck work_trailer'), 'cottrell_car_hauler': ('2005', 'work_trailer'),
    'mac_end_dump': ('2009', 'work_trailer'), 'wilson_livestock': ('2002', 'work_trailer'),
    'heil_fuel_tanker': ('2003', ''), 'timpte_hopper': ('2001', ''), 'dry_bulk_tanker': ('2006', ''),
}

# Parts a vehicle should not take although its class would (it has its own, or there's no room).
NOT = {
    'jeep_wrangler': ['spare_carrier'], 'toyota_fj_cruiser': ['spare_carrier'], 'honda_crv_2007': ['spare_carrier'],
    'toyota_rav4_2006': ['spare_carrier'], 'hummer_h2': ['spare_carrier'], 'Indycar': ['*'], 'santa': ['*'],
    'dbuggy': ['snorkel', 'rooftop_tent', 'cargo_basket', 'roof_light_bar', 'fender_flares', 'mud_flaps', 'tow_mirrors'],
    'plymouth_prowler_2002': ['side_skirts', 'fender_skirts', 'chin_spoiler', 'front_lip', 'splitter', 'canards',
                              'fog_lamps', 'rock_lights', 'mud_flaps'],
    'chevrolet_ssr': ['bed_rack', 'headache_rack', 'toolbox', 'fifth_wheel', 'gooseneck', 'tailgate_net'],
    'mazda_mx5_2006': ['roof_spoiler'],
    'pontiac_firebird_ttop': ['crossbars', 'cargo_basket', 'rooftop_tent', 'roof_bike_rack', 'kayak_rack', 'roof_light_bar',
                              'roof_beacon'], 'ford_gt_2005': ['gt_wing', 'whale_tail', 'ducktail'],
}
