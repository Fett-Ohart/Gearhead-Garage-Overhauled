"""INTERIOR tab parts for the official cars (Fett's pick B5, 2026-12-13): dash, gauges, stereo, carpet, headliner and
door panels as stock parts, plus a few clear upgrades (Sport Gauges, Custom Stereo, Plush Carpet, Suede Headliner,
Custom Door Panels, three seat covers). Called by make_kit.py after the spec and the library fitting; every mesh it
makes, and the car's seats, steering wheel and fuzzy dice, go in the kit's "interior" list, so the Workshop shows
them on the INTERIOR tab (and leaves them off the Body tab), Enhanced only.

The cabin is measured from the car itself (official car space: x front negative, y up, z left negative): the
windshield's foot, the doors' inner faces, the floor and the roof's underside by ray casts, so the same code fits every
car; a spec may set CABIN = {...} to override a measurement or leave parts out (CABIN['parts']).
Look rules (Fett, 2026-12-13): looks parts are gamified, a few choices that read at a glance; mechanical parts stay
realistic. Ids 2100-2199 (kit_part_id), body region 2."""
import math
import numpy as np

from kitlib import rbox, cyl, torus, extrude, offset_shell, clean, grid_tris, sphere
import interior_tex

STOCK = ['dash', 'gauges', 'stereo', 'carpet', 'headliner', 'doors', 'mats']
# second round (Fett's picks 2026-12-13 5:17 PM CT): floor mats (P1), chain steering wheel (P2), dash toppers (P4),
# woodgrain dash trim (P5), subwoofer box (P6)
EXTRAS = ['custom_mats', 'chain_wheel', 'hula', 'bobble', 'pine', 'trim', 'sub']
ALL = STOCK + ['sport_gauges', 'custom_stereo', 'plush', 'suede', 'custom_doors', 'covers'] + EXTRAS
IDS = {'dash': 2100, 'gauges': 2101, 'stereo': 2102, 'carpet': 2103, 'headliner': 2104, 'doors': 2105, 'mats': 2106,
       'sport_gauges': 2110, 'custom_stereo': 2111, 'plush': 2112, 'suede': 2113, 'custom_doors': 2114,
       'sheepskin': 2115, 'tuck_roll': 2116, 'saddle': 2117, 'custom_mats': 2118, 'chain_wheel': 2119, 'hula': 2120,
       'bobble': 2121, 'pine': 2122, 'trim': 2123, 'sub': 2124}
NAMES = {'dash': 'Dash', 'gauges': 'Gauges', 'stereo': 'Stereo', 'carpet': 'Carpet', 'headliner': 'Headliner',
         'doors': 'Door Panels', 'sport_gauges': 'Sport Gauges', 'custom_stereo': 'Custom Stereo',
         'plush': 'Plush Carpet', 'suede': 'Suede Headliner', 'custom_doors': 'Custom Door Panels',
         'sheepskin': 'Sheepskin Seat Covers', 'tuck_roll': 'Tuck & Roll Seat Covers', 'saddle': 'Saddle Blanket Seat Covers',
         'mats': 'Floor Mats', 'custom_mats': 'Custom Floor Mats', 'chain_wheel': 'Chain Steering Wheel',
         'hula': 'Hula Girl', 'bobble': 'Bobblehead', 'pine': 'Pine Tree Air Freshener', 'trim': 'Woodgrain Dash Trim',
         'sub': 'Subwoofer Box'}
# (min, max) like the official parts of the same size; upgrades priced like the kits' other aftermarket parts
PRICES = {'dash': (20, 140), 'gauges': (10, 90), 'stereo': (8, 70), 'carpet': (10, 80), 'headliner': (8, 60),
          'doors': (12, 90), 'sport_gauges': (40, 260), 'custom_stereo': (35, 240), 'plush': (25, 160),
          'suede': (25, 150), 'custom_doors': (40, 240), 'sheepskin': (20, 120), 'tuck_roll': (35, 200),
          'saddle': (15, 90), 'mats': (5, 40), 'custom_mats': (15, 90), 'chain_wheel': (25, 160), 'hula': (5, 35),
          'bobble': (5, 35), 'pine': (1, 6), 'trim': (30, 180), 'sub': (45, 280)}
NODES = {k: '$int_' + k for k in IDS}
SEAT_NAMES = ('Front Seats', 'Front Seat', 'Seats', 'Seat')


def _first(names, cands):
    for c in cands:
        if c in names:
            return c
    return None


def _ray_y(cm, x, y, z, up, names=None, skip=()):
    h = cm.ray((x, y, z), (0, 1 if up else -1, 0), names=names, skip=skip)
    return None if h is None else (float(h[1][1]), h[2])


def _ray_z(cm, x, y, z, sgn, names):
    h = cm.ray((x, y, z), (0, 0, sgn), names=names)
    return None if h is None else float(h[1][2])


def _sheet(G, thick, down=True):
    """A thin closed sheet from a grid of points G (nx, ny, 3) with NaN holes: the grid's face, a copy thick below
    (down) or inside, and no sides (thin enough not to show)."""
    out = []
    nx, ny = G.shape[:2]
    for i in range(nx - 1):
        for j in range(ny - 1):
            q = G[i:i + 2, j:j + 2]
            if np.isnan(q).any():
                continue
            out.append(grid_tris(q))
    if not out:
        return np.zeros((0, 3, 3))
    return np.concatenate(out)


def _slab(G, offset_vec, thick):
    """Both faces of a heightfield sheet: G moved by offset_vec (front), and by offset_vec * (1 + thick/|v|) (back),
    the back face flipped, plus the rim so it reads as a padded panel from any angle."""
    v = np.asarray(offset_vec, float)
    n = v / np.linalg.norm(v)
    A = G + v
    B = G + v + n * thick
    fa, fb = _sheet(A, 0), _sheet(B, 0)
    tris = []
    if len(fa):
        tris.append(fa)
    if len(fb):
        tris.append(fb[:, ::-1])
    # rims: along every edge between a filled and an empty cell (or the border)
    nx, ny = G.shape[:2]
    ok = ~np.isnan(G).any(axis=2)
    cell = np.zeros((nx + 1, ny + 1), bool)
    cell[1:nx, 1:ny] = ok[:-1, :-1] & ok[1:, :-1] & ok[:-1, 1:] & ok[1:, 1:]
    for i in range(nx):
        for j in range(ny - 1):
            if ok[i, j] and ok[i, j + 1] and cell[i, j + 1] != cell[i + 1, j + 1]:
                a, b = A[i, j], A[i, j + 1]; c, d = B[i, j], B[i, j + 1]
                tris += [np.array([[a, b, d], [a, d, c]])]
    for i in range(nx - 1):
        for j in range(ny):
            if ok[i, j] and ok[i + 1, j] and cell[i + 1, j] != cell[i + 1, j + 1]:
                a, b = A[i, j], A[i + 1, j]; c, d = B[i, j], B[i + 1, j]
                tris += [np.array([[a, d, b], [a, c, d]])]
    return clean(np.concatenate(tris)) if tris else np.zeros((0, 3, 3))


class Cabin:
    """Where the inside is, measured from the car's meshes."""

    def __init__(self, c, kit, over):
        cm = c.cm
        names = set(cm.nodes)
        self.c, self.kit, self.over = c, kit, over
        rows = {r['mesh']: r for r in c.car_parts}
        self.rows = rows
        self.ws = over.get('windshield') or _first(names, ['$fwindow', '$fwindow01', '$fwin', '$windshield', '$wscreen'])
        self.rw = over.get('rear_window') or _first(names, ['$bwindow', '$rwindow', '$rwindow01'])
        self.roof = over.get('roof', _first(names, ['$cabroof', '$roof', '$roof01']))
        wl, wh = [np.array(v) for v in (cm.box('^flwheel'), cm.box('^frwheel'))]
        self.zc = float((wl[0][2] + wh[1][2]) / 2)
        self.doors = over.get('doors') or sorted(n for n in names if 'door' in n.lower() and 'doort' not in n.lower() and
                                                 'tail' not in n.lower() and n in rows and rows[n]['region'] == 2 and
                                                 not rows[n]['custom'] and 'panel' not in rows[n]['name'].lower() and
                                                 'frame' not in rows[n]['name'].lower())
        lo, hi = cm.box(self.ws) if self.ws else (np.array([-30, 20, -50.]), np.array([0, 48, 50.]))
        self.x_ws0, self.y_ws0 = float(over.get('x_ws0', lo[0])), float(over.get('y_ws0', lo[1]))
        self.x_ws1 = float(hi[0])
        if self.rw:
            rlo, rhi = cm.box(self.rw)
            self.x_rear = float(over.get('x_rear', rlo[0]))
        elif self.roof:
            self.x_rear = float(over.get('x_rear', cm.box(self.roof)[1][0] - 10))
        else:
            self.x_rear = float(over.get('x_rear', self.x_ws0 + 110))
        inner = []
        for d in self.doors:
            dlo, dhi = cm.box(d)
            if dhi[2] - dlo[2] > dhi[0] - dlo[0]:
                continue   # a back (barn) door across the van's rear: not a side of the cabin
            inner.append(abs((dhi[2] if (dlo[2] + dhi[2]) / 2 < self.zc else dlo[2]) - self.zc))
        self.hw = float(over.get('hw', (min(inner) - 1.5) if inner else abs(lo[2] - hi[2]) / 2 - 2))
        skip = set(self.doors) | {self.ws, self.rw, self.roof} | {n for n in names if 'seat' in n.lower() or 'window' in n.lower()}
        self.skip = skip
        # the floor: the most common hit straight down in the front foot well
        ys, hits = [], {}
        for fx in (0.25, 0.4):
            for fz in (-0.55, -0.3, 0.3, 0.55):
                r = _ray_y(cm, self.x_ws0 + (self.x_rear - self.x_ws0) * fx, self.y_ws0 - 4, self.zc + fz * self.hw,
                           False, skip=skip)
                if r:
                    ys.append(r[0]); hits[r[1]] = hits.get(r[1], 0) + 1
        self.floor = float(over.get('floor', np.median(ys) if ys else self.y_ws0 - 40))
        self.floor_node = over.get('floor_node', max(hits, key=hits.get) if hits else None)
        self.driver_z = self.zc - 0.5 * self.hw   # left-hand drive: the driver sits on the left (-z)
        self.sw = None
        for p in kit.parts:
            if p['name'] == 'Steering Wheel':
                self.sw = p['mesh']
        for r in c.car_parts:
            if r['name'] == 'Steering Wheel':
                self.sw = r['mesh']
        if self.sw:
            T = _tris(kit, cm, self.sw)
            if T is not None and len(T):
                V = T.reshape(-1, 3)
                hiV = V[V[:, 1] > np.percentile(V[:, 1], 60)]
                self.driver_z = float(over.get('driver_z', np.median(hiV[:, 2])))
        self.y_belt = float(over.get('y_belt', self.y_ws0 - 1))


def _nearest_node(cm, T, skip=(), pad=3.0, windows=False):
    """The car mesh the part sits closest to (what it's mounted on). Looks pad units round the part; a wider second
    look (windows allowed) when nothing is that close."""
    from carmesh import nearest_dist
    V = T.reshape(-1, 3)
    V = V[np.random.default_rng(3).choice(len(V), min(len(V), 600), replace=False)]
    lo, hi = V.min(0) - pad, V.max(0) + pad
    best, best_d = None, 1e9
    for n, M in cm.nodes.items():
        if n in skip or n == 'model' or not len(M) or ('window' in n and not windows) or n.startswith('^') or n.startswith('#'):
            continue
        M = M[np.all((M.max(1) >= lo) & (M.min(1) <= hi), axis=1)]
        if not len(M):
            continue
        d = float(nearest_dist(V, M).min())
        if d < best_d:
            best, best_d = n, d
    if best is None and pad < 20:
        return _nearest_node(cm, T, skip, 20.0, True)
    return best


def _tris(kit, cm, node):
    for n, pcs in kit.nodes:
        if n == node:
            return np.concatenate([clean(t) for t, *_ in pcs])
    return cm.nodes.get(node)


def _uv_planar(au, av, o, su, sv, flip_v=True):
    o = np.asarray(o, float)
    def f(P, N):
        d = P - o
        return np.column_stack([d[:, au] / su, (-d[:, av] if flip_v else d[:, av]) / sv])
    return f


def add(kit, c, spec_cabin=None):
    """Adds the INTERIOR tab parts to one official car's kit. Returns the part ids added."""
    over = dict(spec_cabin or {})
    want = set(over.get('parts', ALL))
    cm = c.cm
    if over.get('only_mark'):
        _mark_existing(kit, c, over)
        return []
    T = interior_tex.all_textures(c.out)
    cab = Cabin(c, kit, over)
    x0, y0, zc, hw = cab.x_ws0, cab.y_ws0, cab.zc, cab.hw
    tone = over.get('tone', (0.20, 0.19, 0.19))  # the car's inside colour (dark by default, like the seats)
    mat = lambda n, rgb, tex=None, env=False: kit.material(n, rgb, tex=tex, env=env)
    dashm = mat('Dash', tone, T['dash_vinyl'])
    black = mat('Black', (0.07, 0.07, 0.08))
    chrome = mat('Chrome', (1, 1, 1), c.tex['chrome'], env=True)
    added = []
    bits = {}

    import fitlib

    def bit(key):
        if key not in bits:
            b = fitlib.free_mutex_bit(fitlib.car_parts(c, kit))
            assert b, f'{c.car}: no free mutex bit for the interior'
            bits[key] = b
            kit._int_reserved = getattr(kit, '_int_reserved', 0) | b
        return bits[key]

    def part(key, mesh_pieces, on, bolts=(), custom=False, mutex=0, attach=(), remove=(), stands_for=()):
        node = NODES[key]
        kit.mesh(node, mesh_pieces)
        c.mount(node, *on)
        kit.part(IDS[key], NAMES[key], 2, node, PRICES[key], custom=custom, mutex=mutex, attach=attach, remove=remove,
                 bolts=bolts, stands_for=stands_for)
        kit.interior.append(node)
        added.append(IDS[key])

    # ---- Dash: a padded shelf under the windshield's foot, the whole width of the cabin
    depth = over.get('dash_depth', 17.0)
    drop = over.get('dash_drop', 13.0)
    # its front reaches forward to the firewall / cowl it hangs from (the first body panel straight ahead)
    xfront, dash_on = x0 - 3.0, None
    hits = []
    for zz in (zc - hw * 0.6, zc, zc + hw * 0.6):
        for yy in (y0 - 3.0, y0 - drop / 2):
            h = cm.ray((x0 + 4.0, yy, zz), (-1, 0, 0), skip=cab.skip | {n for n in cm.nodes if n[:1] in '#^'})
            if h is not None and h[0] < 45:
                hits.append((float(h[1][0]), h[2]))
    if hits:
        hx, dash_on = max(hits)            # the nearest panel ahead
        xfront = min(xfront, hx - 1.5)   # a little into the cowl, so a sloped one still meets it
    prof = [(xfront, y0 - drop - 3), (xfront, y0 - 0.2 + (0 if hits else 1.2)),   # no panel ahead: tuck up under the cowl
            (x0 + depth - 3.0, y0 - 1.2), (x0 + depth, y0 - 3.2),
            (x0 + depth - 0.5, y0 - drop), (x0 + depth - 6.0, y0 - drop - 3)]
    dash = extrude(prof, zc - hw, zc + hw, bevel=0.8)
    xr_face = x0 + depth - 0.25   # the dash's back face (where the gauges and radio sit)
    if 'dash' in want:
        dash_bolts = [(xr_face, y0 - drop + 2.5, zc - hw + 4), (xr_face, y0 - drop + 2.5, zc + hw - 4)]
        zp = zc + (zc - cab.driver_z)   # the passenger's side: a glove box; a chrome strip along the face
        glove = rbox((xr_face - 0.2, y0 - drop + 3.0, zp - 8), (xr_face + 0.7, y0 - drop / 2 + 0.5, zp + 8), 0.5)
        strip = rbox((xr_face - 0.3, y0 - drop / 2 + 1.6, zc - hw + 2), (xr_face + 0.5, y0 - drop / 2 + 2.4, zc + hw - 2), 0.3)
        knob = rbox((xr_face + 0.5, y0 - drop / 2 - 1.5, zp - 1.2), (xr_face + 1.3, y0 - drop / 2 - 0.5, zp + 1.2), 0.3)
        dash_pcs = [(dash, dashm, 0.08), (glove, dashm, 0.08), (strip, chrome, None), (knob, chrome, None)]
        on = dash_on or _nearest_node(cm, dash, skip=set(cab.doors) | {cab.roof, cab.rw})
        part('dash', dash_pcs, [on] if on else [], bolts=dash_bolts)
    # ---- Gauges: a hooded cluster on the dash in front of the driver; Sport Gauges: chrome rings, white faces and
    # a tach pod on the dash top
    zd = cab.driver_z
    def cluster(sport):
        hood = rbox((xr_face - 6, y0 - drop + 3.5, zd - 11), (xr_face + 1.0, y0 - 0.5, zd + 11), 1.6)
        pcs = [(hood, black, 0.08)]
        face = mat('GaugeW' if sport else 'Gauge', (1, 1, 1), T['gauge_white'] if sport else T['gauge'])
        for dz in (-5.2, 5.2):
            ctr = np.array([xr_face + 1.0, y0 - drop / 2 - 1.2, zd + dz])
            disc = cyl(ctr, (1, 0, 0), 4.3, 0.35, segs=24)
            pcs.append((disc, face, lambda P, N, ctr=ctr: np.column_stack([0.5 + (P[:, 2] - ctr[2]) / 8.6,
                                                                           0.5 - (P[:, 1] - ctr[1]) / 8.6])))
            if sport:
                pcs.append((torus(ctr + (0.3, 0, 0), (1, 0, 0), 4.5, 0.55, segs=24, rsegs=6), chrome, None))
        if sport:  # the tach pod on top of the dash, turned to the driver
            base = np.array([x0 + depth - 6, y0 - 0.6, zd + 1.5])
            pod = cyl(base, (0.55, 0.83, 0), 3.6, 5.0, fillet=0.8, segs=20)
            pcs.append((pod, black, 0.1))
            top = base + np.array([0.55, 0.83, 0]) * 5.0
            ctr = top
            pcs.append((cyl(ctr, (0.55, 0.83, 0), 3.0, 0.3, segs=20), face,
                        lambda P, N, ctr=ctr: np.column_stack([0.5 + (P[:, 2] - ctr[2]) / 6.0, 0.5 - (P[:, 0] - ctr[0]) / 6.0])))
            pcs.append((torus(ctr, (0.55, 0.83, 0), 3.2, 0.5, segs=20, rsegs=6), chrome, None))
        return pcs
    g_bolts = [(xr_face + 1.0, y0 - 2.2, zd)]
    if 'gauges' in want:
        m = bit('gauges')
        part('gauges', cluster(False), [NODES['dash']] if 'dash' in want else [cab.ws], bolts=g_bolts, mutex=m,
             attach=[IDS['dash']] if 'dash' in want else ())
        if 'sport_gauges' in want:
            part('sport_gauges', cluster(True), [NODES['dash']] if 'dash' in want else [cab.ws], bolts=g_bolts, custom=True,
                 mutex=m, attach=[IDS['dash']] if 'dash' in want else (), stands_for=[IDS['gauges']])
    # ---- Stereo: in the middle of the dash's back face
    def stereo(custom):
        w, h = (16.0, 6.0) if custom else (15.0, 5.6)
        ctr = np.array([xr_face, y0 - drop / 2 - 1.0, zc])
        bx = rbox(ctr + (-3.0, -h / 2, -w / 2), ctr + (0.9 if custom else 0.6, h / 2, w / 2), 0.5)
        face = mat('HeadUnit' if custom else 'Radio', (1, 1, 1), T['head_unit'] if custom else T['radio'])
        uv = lambda P, N: np.column_stack([(P[:, 2] - (zc - w / 2)) / w, ((ctr[1] + h / 2) - P[:, 1]) / h])
        pcs = [(bx, face, uv)]
        if custom:  # tweeters on the dash top corners
            for zz in (zc - hw + 7, zc + hw - 7):
                b = np.array([x0 + 6, y0 - 0.6, zz])
                pcs.append((cyl(b, (0.3, 1, 0), 1.9, 1.6, fillet=0.5, segs=16), black, None))
                pcs.append((cyl(b + np.array([0.3, 1, 0]) * 1.5, (0.3, 1, 0), 1.2, 0.25, segs=16), chrome, None))
        return pcs
    s_bolts = [(xr_face + 0.6, y0 - drop / 2 - 1.0, zc)]
    if 'stereo' in want:
        m = bit('stereo')
        on = [NODES['dash']] if 'dash' in want else [cab.ws]
        part('stereo', stereo(False), on, bolts=s_bolts, mutex=m, attach=[IDS['dash']] if 'dash' in want else ())
        if 'custom_stereo' in want:
            sb = [(b[0] + 0.3, b[1], b[2]) for b in s_bolts]
            part('custom_stereo', stereo(True), on, bolts=sb, custom=True, mutex=m,
                 attach=[IDS['dash']] if 'dash' in want else (), stands_for=[IDS['stereo']])
    # ---- Carpet: follows the real floor (ray cast), dash to the back of the cabin
    seat_ids = [r['id'] for r in c.car_parts if r['region'] == 2 and 'seat' in r['name'].lower()] + \
               [p['id'] for p in kit.parts if p['region'] == 2 and 'seat' in p['name'].lower()]
    if 'carpet' in want and cab.floor_node:
        nx, nz = 34, 18
        xs = np.linspace(x0 - 1.0, cab.x_rear - 2.0, nx)
        zs = np.linspace(zc - hw + 0.8, zc + hw - 0.8, nz)
        G = np.full((nx, nz, 3), np.nan)
        for i, x in enumerate(xs):
            for j, z in enumerate(zs):
                r = _ray_y(cm, x, cab.floor + 14, z, False, skip=cab.skip)
                y = r[0] if r and abs(r[0] - cab.floor) < 12 else None
                if y is not None:
                    G[i, j] = (x, y, z)
        def carpet_mesh(rug):   # Plush Carpet lies on top of the stock carpet (no swap bit: the car has 32 at most)
            return _slab(G, (0, 1.4, 0), 0.8) if rug else _slab(G, (0, 0.35, 0), 1.0)
        if not np.isnan(G).all():
            uv = _uv_planar(0, 2, (0, 0, 0), 18.0, 18.0, flip_v=False)
            part('carpet', [(carpet_mesh(False), mat('Carpet', (1, 1, 1), T['carpet']), uv)], [cab.floor_node],
                 remove=list(seat_ids) + ([IDS['plush']] if 'plush' in want else []))
            if 'plush' in want:
                part('plush', [(carpet_mesh(True), mat('Plush', (1, 1, 1), T['plush']), uv)], [NODES['carpet']], custom=True,
                     attach=[IDS['carpet']], remove=seat_ids)
    # ---- Headliner: under the roof (ray cast up), between the windshield's top and the rear window
    roof_row = cab.rows.get(cab.roof) if cab.roof else None
    if 'headliner' in want and roof_row:
        nx, nz = 26, 16
        xa = cab.x_ws1 - 1.0
        xb = cab.x_rear + (cm.box(cab.rw)[1][0] - cab.x_rear) * 0.2 if cab.rw else cab.x_rear
        xs = np.linspace(xa, xb, nx)
        zs = np.linspace(zc - hw, zc + hw, nz)
        G = np.full((nx, nz, 3), np.nan)
        for i, x in enumerate(xs):
            for j, z in enumerate(zs):
                r = _ray_y(cm, x, y0, z, True, names=[cab.roof])
                if r:
                    G[i, j] = (x, r[0], z)
        if not np.isnan(G).all():
            uv = _uv_planar(0, 2, (0, 0, 0), 16.0, 16.0)
            hl = _slab(G, (0, -0.35, 0), 0.9)
            part('headliner', [(hl, mat('Headliner', (1, 1, 1), T['headliner']), uv)], [cab.roof],
                 attach=[roof_row['id']], remove=[IDS['suede']] if 'suede' in want else ())
            if 'suede' in want:   # the Suede Headliner covers the stock one from below (no swap bit)
                part('suede', [(_slab(G, (0, -1.3, 0), 0.6), mat('Suede', (1, 1, 1), T['suede']), uv)], [NODES['headliner']],
                     custom=True, attach=[IDS['headliner']])
            kit.patch(roof_row['id'], remove_dep=[IDS['headliner']])
    # ---- Door panels: on each door's inner face (ray cast across), floor to the belt, with an arm rest
    if 'doors' in want and cab.doors:
        stock, custom, bolts_p = [], [], []
        for d in cab.doors:
            dlo, dhi = cm.box(d)
            left = (dlo[2] + dhi[2]) / 2 < zc
            sgn = -1 if left else 1
            nx, ny = 14, 10
            xs = np.linspace(dlo[0] + 2.5, dhi[0] - 2.5, nx)
            ys = np.linspace(max(dlo[1], cab.floor) + 3.0, min(cab.y_belt, dhi[1]) - 1.0, ny)
            G = np.full((nx, ny, 3), np.nan)
            for i, x in enumerate(xs):
                for j, y in enumerate(ys):
                    zz = _ray_z(cm, x, y, zc, sgn, [d])
                    if zz is not None and abs(zz - zc) > hw * 0.6:
                        G[i, j] = (x, y, zz)
            if np.isnan(G).all():
                continue
            card = _slab(G, (0, 0, -sgn * 0.3), 0.9)
            ok = ~np.isnan(G).any(axis=2)
            zin = float(np.nanmedian(G[..., 2])) - sgn * 1.2
            xm0, xm1 = float(np.nanmin(G[..., 0])), float(np.nanmax(G[..., 0]))
            ya = float(np.nanmin(G[..., 1])) + (float(np.nanmax(G[..., 1])) - float(np.nanmin(G[..., 1]))) * 0.55
            arm = rbox((xm0 + (xm1 - xm0) * 0.3, ya - 1.6, min(zin, zin - sgn * 3.2)),
                       (xm1 - (xm1 - xm0) * 0.12, ya + 1.6, max(zin, zin - sgn * 3.2)), 1.2)
            uv = lambda P, N, ylo=float(np.nanmin(G[..., 1])), yhi=float(np.nanmax(G[..., 1])): np.column_stack(
                [P[:, 0] / 16.0, (yhi - P[:, 1]) / max(yhi - ylo, 1.0)])
            stock += [(card, None, uv), (arm, None, 0.08)]
            # Custom Door Panels go over the stock ones (no swap bit): a card further in, a bigger arm rest round the old
            card2 = _slab(G, (0, 0, -sgn * 1.25), 0.6)
            arm2 = rbox((xm0 + (xm1 - xm0) * 0.3 - 0.4, ya - 2.0, min(zin, zin - sgn * 3.2) - 0.5),
                        (xm1 - (xm1 - xm0) * 0.12 + 0.4, ya + 2.0, max(zin, zin - sgn * 3.2) + 0.5), 1.3)
            custom += [(card2, None, lambda P, N: np.column_stack([P[:, 0] / 18.0, P[:, 1] / 22.0])), (arm2, None, 0.08)]
            bolts_p.append((xm0 + 3.0, ya, zin + sgn * 0.6))
        if stock:
            card_m, tr_m = mat('DoorCard', (1, 1, 1), T['door_card']), mat('TuckRoll', (1, 1, 1), T['tuck_roll'])
            stock = [(t, card_m if k % 2 == 0 else dashm, u) for k, (t, _, u) in enumerate(stock)]
            custom = [(t, tr_m if k % 2 == 0 else chrome, u) for k, (t, _, u) in enumerate(custom)]
            door_ids = [cab.rows[d]['id'] for d in cab.doors]
            part('doors', stock, list(cab.doors), bolts=bolts_p, attach=door_ids,
                 remove=[IDS['custom_doors']] if 'custom_doors' in want else ())
            if 'custom_doors' in want:
                part('custom_doors', custom, [NODES['doors']], bolts=[(b[0], b[1], b[2] - (-1 if b[2] < zc else 1) * 1.0) for b in bolts_p],
                     custom=True, attach=[IDS['doors']])
            for did in door_ids:
                kit.patch(did, remove_dep=[IDS['doors']])
    # ---- Seat covers: on the stock front seats (any of the three; they swap with each other)
    if 'covers' in want:
        seat = None
        for p in kit.parts:
            if p['name'] in SEAT_NAMES and not p['custom']:
                seat = (p['id'], p['mesh'])
        for r in c.car_parts:
            if r['name'] in SEAT_NAMES and not r['custom'] and r['region'] == 2:
                seat = (r['id'], r['mesh'])
        if seat:
            S = _tris(kit, cm, seat[1])
            V = S.reshape(-1, 3)
            ylo = V[:, 1].min()
            keep = S[:, :, 1].min(1) > ylo + (V[:, 1].max() - ylo) * 0.12
            S = S[keep]
            cover = offset_shell(S, 0.45)
            m = bit('covers')
            looks = [('sheepskin', T['sheepskin'], 9.0), ('tuck_roll', T['tuck_roll'], 14.0), ('saddle', T['saddle_blanket'], 16.0)]
            for key, tex, sc in looks:
                uv = (lambda sc: lambda P, N: np.column_stack([P[:, 2] / sc, (P[:, 1] + P[:, 0] * 0.6) / sc]))(sc)
                node = NODES[key]
                kit.mesh(node, [(cover, mat('Cover_' + key, (1, 1, 1), tex), uv)])
                c.mount(node, seat[1])
                kit.part(IDS[key], NAMES[key], 2, node, PRICES[key], custom=True, mutex=m, attach=[seat[0]])
                kit.interior.append(node)
                added.append(IDS[key])
            if seat[0] in {p['id'] for p in kit.parts}:
                for p in kit.parts:
                    if p['id'] == seat[0]:
                        p['remove'] = list(dict.fromkeys(p['remove'] + [IDS[k] for k, _, _ in looks]))
            else:
                kit.patch(seat[0], remove_dep=[IDS[k] for k, _, _ in looks])
    extras(kit, c, cab, want, T, mat, part, bit, added, dict(xr_face=xr_face, depth=depth, drop=drop, xfront=xfront,
                                                             zp=zc + (zc - cab.driver_z), seat_ids=seat_ids))
    # the dash comes off after the bits on it; the seats and steering wheel move to the INTERIOR tab too
    for p in kit.parts:
        if p['id'] == IDS['dash']:
            p['remove'] = [IDS[k] for k in ('gauges', 'sport_gauges', 'stereo', 'custom_stereo', 'hula', 'bobble', 'trim')
                           if IDS[k] in added]
    _mark_existing(kit, c, over)
    return added


def _figure_spot(cm, cab, x, z, y_top, skip):
    """Room above a dash-top spot (to the windshield): the height a figure there may have."""
    r = _ray_y(cm, x, y_top + 0.2, z, True, skip=skip - {cab.ws})
    return (r[0] - y_top) if r else 12.0


def hula_girl(base, h, mat):
    x, y, z = base
    k = h / 6.0
    skin, grass, lei, black, red = (mat('Skin', (0.80, 0.56, 0.38)), mat('Grass', (0.30, 0.55, 0.16)),
                                    mat('Lei', (0.95, 0.40, 0.62)), mat('Black', (0.07, 0.07, 0.08)), mat('Flower', (0.90, 0.12, 0.10)))
    pcs = [(cyl((x, y - 0.3, z), (0, 1, 0), 1.7 * k, 0.9 * k, fillet=0.2 * k, segs=18), black, 0.1),
           (cyl((x, y + 0.6 * k, z), (0, 1, 0), 1.45 * k, 2.0 * k, r2=0.55 * k, segs=18), grass, 0.1),
           (cyl((x, y + 2.5 * k, z), (0, 1, 0), 0.55 * k, 1.5 * k, r2=0.42 * k, segs=14), skin, 0.1),
           (torus((x, y + 3.85 * k, z), (0, 1, 0), 0.62 * k, 0.22 * k, segs=16, rsegs=6), lei, 0.1),
           (sphere((x, y + 4.75 * k, z), 0.62 * k, segs=14), skin, 0.1),
           (sphere((x - 0.22 * k, y + 4.9 * k, z), 0.6 * k, segs=14), black, 0.1),
           (sphere((x + 0.1 * k, y + 5.25 * k, z + 0.45 * k), 0.22 * k, segs=8), red, 0.1)]
    for sz in (-1, 1):   # arms up over the head, mid-dance
        a = np.array([0.15, 0.75, 0.62 * sz]); a /= np.linalg.norm(a)
        pcs.append((cyl((x, y + 3.75 * k, z + 0.45 * sz * k), a, 0.16 * k, 1.5 * k, segs=8), skin, 0.1))
    return pcs


def bobblehead(base, h, mat):
    x, y, z = base
    k = h / 6.0
    skin, shirt, black, cap, silver = (mat('Skin', (0.80, 0.56, 0.38)), mat('Jersey', (0.75, 0.10, 0.09)),
                                       mat('Black', (0.07, 0.07, 0.08)), mat('Cap', (0.10, 0.22, 0.60)), mat('Spring', (0.7, 0.7, 0.72)))
    yh = y + 4.4 * k
    pcs = [(cyl((x, y - 0.3, z), (0, 1, 0), 1.4 * k, 0.8 * k, fillet=0.2 * k, segs=18), black, 0.1),
           (cyl((x, y + 0.5 * k, z), (0, 1, 0), 0.85 * k, 2.2 * k, r2=0.6 * k, segs=14), shirt, 0.1),
           (cyl((x, y + 2.7 * k, z), (0, 1, 0), 0.18 * k, 0.6 * k, segs=8), silver, 0.1),
           (sphere((x, yh, z), 1.3 * k, segs=16), skin, 0.1),
           (cyl((x, yh + 0.55 * k, z), (0, 1, 0), 1.25 * k, 0.75 * k, fillet=0.35 * k, segs=16), cap, 0.1),
           (rbox((x + 0.6 * k, yh + 0.5 * k, z - 0.8 * k), (x + 2.0 * k, yh + 0.75 * k, z + 0.8 * k), 0.12), cap, 0.1)]
    for sz in (-1, 1):   # eyes, looking back at the driver
        pcs.append((sphere((x + 1.2 * k, yh + 0.15 * k, z + 0.42 * sz * k), 0.16 * k, segs=8), black, 0.1))
    return pcs


def pine_tree(top, h, mat, string_to):
    """The cardboard tree on its string, flat side to the driver."""
    x, y, z = top
    k = h / 4.6
    outline = [(0, 0), (1.2, -1.4), (0.6, -1.4), (1.5, -2.8), (0.7, -2.8), (1.8, -4.0), (0.25, -4.0), (0.25, -4.6),
               (-0.25, -4.6), (-0.25, -4.0), (-1.8, -4.0), (-0.7, -2.8), (-1.5, -2.8), (-0.6, -1.4), (-1.2, -1.4)]
    T = extrude([(u * k, v * k) for u, v in outline], -0.12, 0.12)
    T = T[..., [2, 1, 0]] + np.array([x, y, z])   # (u, v, w) -> x = w, y = v, z = u
    green = mat('PineTree', (0.10, 0.48, 0.20))
    s = np.array(string_to, float) - np.array([x, y, z])
    pcs = [(T, green, 0.1), (cyl((x, y, z), s / np.linalg.norm(s), 0.09, float(np.linalg.norm(s)) + 0.2, segs=6),
                              mat('String', (0.92, 0.92, 0.88)), 0.1)]
    return pcs


def chain_wheel(V, chrome, black):
    """A welded chain steering wheel the size of the stock one (V: its points): chain rim, three chrome spokes, hub.
    Returns (pieces, center, normal, radius)."""
    c = V.mean(axis=0)
    _, _, vt = np.linalg.svd(V - c, full_matrices=False)
    n = vt[2] if vt[2][0] > 0 else -vt[2]       # faces back at the driver (+x)
    u = np.cross(n, (0, 0, 1.0)); u /= np.linalg.norm(u)
    v = np.cross(n, u)
    d = V - c
    rad = np.linalg.norm(d - np.outer(d @ n, n), axis=1)
    R = float(np.percentile(rad, 88))
    N = max(18, int(2 * math.pi * R / 1.35)) // 2 * 2
    s = 2 * math.pi * R / N
    pcs = []
    for kk in range(N):
        a = 2 * math.pi * kk / N
        rd = math.cos(a) * u + math.sin(a) * v
        p = c + R * rd
        pcs.append((torus(p, n if kk % 2 == 0 else rd, 0.55 * s, 0.17 * s, segs=10, rsegs=5), chrome, None))
    for a in (math.pi / 2, math.pi / 2 + 2.1, math.pi / 2 - 2.1):
        rd = math.cos(a) * u + math.sin(a) * v
        pcs.append((cyl(c, rd, 0.32, R - 0.4, segs=8), chrome, None))
    pcs.append((cyl(c - n * 0.7, n, max(1.1, R * 0.2), 1.3, fillet=0.3, segs=16), black, 0.1))
    pcs.append((cyl(c + n * 0.55, n, max(0.7, R * 0.13), 0.3, segs=16), chrome, None))
    return pcs, c, n, R


def extras(kit, c, cab, want, T, mat, part, bit, added, g):
    """Round two of the inside parts (floor mats, chain wheel, toppers, dash trim, subwoofer)."""
    cm = c.cm
    x0, y0, zc, hw = cab.x_ws0, cab.y_ws0, cab.zc, cab.hw
    xr_face, depth, drop, zd, zp = g['xr_face'], g['depth'], g['drop'], cab.driver_z, g['zp']
    chrome = mat('Chrome', (1, 1, 1), c.tex['chrome'], env=True)
    black = mat('Black', (0.07, 0.07, 0.08))
    has_dash, has_carpet = IDS['dash'] in added, IDS['carpet'] in added
    # the front seats: where the foot wells end
    seat = None
    for p in kit.parts:
        if p['name'] in SEAT_NAMES and not p['custom']:
            seat = p['mesh']
    for r in c.car_parts:
        if r['name'] in SEAT_NAMES and not r['custom'] and r['region'] == 2:
            seat = r['mesh']
    S = _tris(kit, cm, seat) if seat else None
    seat_lo, seat_hi = (S.reshape(-1, 3).min(0), S.reshape(-1, 3).max(0)) if S is not None and len(S) else (None, None)
    # ---- Floor Mats: one in each front foot well, on the carpet; Custom Floor Mats (checkered) lie over them
    if 'mats' in want and (has_carpet or cab.floor_node):
        xa = x0 + depth - 3.0
        xb = min(float(seat_lo[0]) - 1.0, xa + 22.0) if seat_lo is not None else xa + 18.0
        mats, cmats, bolts = [], [], []
        if xb - xa > 6:
            for zz in (zd, zp):
                ys = []
                for fx in (0.25, 0.5, 0.75):
                    for dz in (-4.0, 0.0, 4.0):
                        r = _ray_y(cm, xa + (xb - xa) * fx, cab.floor + 14, zz + dz, False, skip=cab.skip)
                        if r and abs(r[0] - cab.floor) < 12:
                            ys.append(r[0])
                if not ys:
                    continue
                y = max(ys) + (1.35 if has_carpet else 0.0)    # on top of the stock carpet
                w = min(7.5, hw * 0.4)
                mats.append(rbox((xa, y + 0.02, zz - w), (xb, y + 0.65, zz + w), 0.5))
                cmats.append(rbox((xa - 0.3, y + 0.66, zz - w - 0.3), (xb + 0.3, y + 0.98, zz + w + 0.3), 0.3))
                bolts.append(((xa + xb) / 2, y + 0.65, zz))
        if mats:
            uv = lambda P, N, xa=xa, xb=xb: np.column_stack([(P[:, 0] - xa) / max(xb - xa, 1), (P[:, 2] % 16.0) / 16.0])
            on = [NODES['carpet']] if has_carpet else [cab.floor_node]
            part('mats', [(mm, mat('RubberMat', (1, 1, 1), T['rubber_mat']), uv) for mm in mats], on, bolts=bolts,
                 attach=[IDS['carpet']] if has_carpet else (), remove=[IDS['custom_mats']] if 'custom_mats' in want else ())
            if 'custom_mats' in want:
                part('custom_mats', [(mm, mat('CheckerMat', (1, 1, 1), T['checker_mat']), uv) for mm in cmats], [NODES['mats']],
                     bolts=[(b[0], b[1] + 0.33, b[2]) for b in bolts], custom=True, attach=[IDS['mats']])
            if has_carpet:
                for p in kit.parts:
                    if p['id'] == IDS['carpet']:
                        p['remove'] = list(dict.fromkeys(p['remove'] + [IDS['mats'], IDS['custom_mats']]))
    # ---- Chain Steering Wheel: swaps with the stock wheel (a swap bit the class wheels share)
    if 'chain_wheel' in want and cab.sw:
        W = _tris(kit, cm, cab.sw)
        if W is not None and len(W):
            V = W.reshape(-1, 3)
            hi_v = V[V[:, 1] > np.percentile(V[:, 1], 25)]   # the rim, not the column stub under it
            pcs, ctr, nrm, R = chain_wheel(hi_v, chrome, black)
            m = bit('wheel')
            sid = None
            for p in kit.parts:
                if p['mesh'] == cab.sw:
                    sid = p['id']; p['mutex'] |= m
            for r in c.car_parts:
                if r['mesh'] == cab.sw:
                    sid = r['id']; kit.patch(sid, mutex=m)
            hub = [tuple(ctr + R * 0.15 * (math.cos(a) * np.cross(nrm, (0, 0, 1.0)) / np.linalg.norm(np.cross(nrm, (0, 0, 1.0)))
                                          + math.sin(a) * np.cross(nrm, np.cross(nrm, (0, 0, 1.0)) / np.linalg.norm(np.cross(nrm, (0, 0, 1.0))))))
                   for a in (0.0, 2.1, 4.2)]
            part('chain_wheel', pcs, [cab.sw], bolts=hub, custom=True, mutex=m, stands_for=[sid] if sid else ())
    # ---- Dash toppers: a hula girl and a bobblehead on the dash top, a pine tree on a string from the mirror
    if has_dash:
        xt = x0 + depth - 5.0
        frac = (xt - g['xfront']) / max(x0 + depth - 3.0 - g['xfront'], 1.0)
        ytop = y0 - 0.2 - 1.0 * frac
        skip = cab.skip | {n for n in cm.nodes if n[:1] in '#^'}
        for key, zz, fn in (('hula', zc + (zp - zc) * 0.35, hula_girl), ('bobble', zc + (zp - zc) * 1.05, bobblehead)):
            if key not in want:
                continue
            room = _figure_spot(cm, cab, xt, zz, ytop, skip)
            h = min(7.0, room - 1.0)
            if h < 3.5:
                continue
            part(key, fn((xt, ytop, zz), h, mat), [NODES['dash']], bolts=[(xt - 1.0, ytop, zz), (xt + 1.0, ytop, zz)],
                 custom=True, attach=[IDS['dash']])
    if 'pine' in want and cab.ws:
        xs = cab.x_ws1 + 1.0
        zz = zc + (2.5 if zp > zc else -2.5)
        r = _ray_y(cm, xs, y0 + 4, zz, True, names=[n for n in (cab.ws, cab.roof) if n])
        if r:
            hang = (xs, r[0] + 0.3, zz)
            top = (xs + 0.4, r[0] - 5.5, zz)
            part('pine', pine_tree(top, 4.6, mat, hang), [r[1]], bolts=[(top[0], top[1], zz), (top[0], top[1] - 2.0, zz)],
                 custom=True)
    # ---- Woodgrain Dash Trim: a band across the dash face, round the gauges and the radio (over the dash)
    if 'trim' in want and has_dash:
        ya, yb = y0 - drop / 2 + 0.8, y0 - drop / 2 + 3.4
        cuts = sorted([(zd - 11.6, zd + 11.6), (zc - 8.8, zc + 8.8)])
        segs, z = [], zc - hw + 2.0
        for a, b in cuts + [(zc + hw - 2.0, zc + hw - 2.0)]:
            if a - z > 2.5:
                segs.append((z, min(a, zc + hw - 2.0)))
            z = max(z, b)
        wood = mat('Woodgrain', (1, 1, 1), T['woodgrain'])
        uv = lambda P, N: np.column_stack([P[:, 2] / 30.0, (yb - P[:, 1]) / (yb - ya)])
        pcs = [(rbox((xr_face - 0.25, ya, za), (xr_face + 0.55, yb, zb), 0.3), wood, uv) for za, zb in segs]
        if pcs:
            part('trim', pcs, [NODES['dash']], bolts=[(xr_face + 0.55, (ya + yb) / 2, (za + zb) / 2) for za, zb in segs][:4],
                 custom=True, attach=[IDS['dash']])
    # ---- Subwoofer Box: in the trunk (a carpeted box, two woofers facing back); else behind the front seats
    if 'sub' in want:
        lid = next((n for n in cm.nodes if any(w in n.lower() for w in ('trunk', 'boot')) and n in cab.rows and
                    cab.rows[n]['region'] == 2 and not cab.rows[n]['custom']), None)
        spot = None
        if lid:
            lo, hi = cm.box(lid)
            xm, zm = float((lo[0] + hi[0]) / 2), float((lo[2] + hi[2]) / 2)
            r = _ray_y(cm, xm, float(lo[1]) - 1.0, zm, False, skip={lid} | {n for n in cm.nodes if n[:1] in '#^'})
            if r:
                spot = (xm, r[0], zm, float(lo[1]) - r[0] - 1.5, min(26.0, float(hi[2] - lo[2]) * 0.6), r[1], lid)
        elif seat_hi is not None and cab.x_rear - float(seat_hi[0]) > 16:
            xm = float(seat_hi[0]) + 8.0
            r = _ray_y(cm, xm, cab.floor + 14, zc, False, skip=cab.skip)
            if r:
                on_carpet = False   # does the carpet reach under it?
                if has_carpet:
                    CV = _tris(kit, cm, NODES['carpet']).reshape(-1, 3)
                    near = (np.abs(CV[:, 0] - xm) < 5) & (np.abs(CV[:, 2] - zc) < 10)
                    on_carpet = bool(near.any()) and abs(float(CV[near, 1].max()) - (r[0] + 1.35)) < 0.6
                spot = (xm, r[0] + (1.35 if on_carpet else 0), zc, 10.0, min(26.0, hw * 1.2),
                        NODES['carpet'] if on_carpet else r[1], None)
        if spot and spot[3] >= 5.0:
            xm, yf, zm, room, wz, on, lid = spot
            hy, hx = min(9.0, room), 12.0
            box = rbox((xm - hx / 2, yf - 0.6, zm - wz / 2), (xm + hx / 2, yf + hy, zm + wz / 2), 0.8)   # sits into a curved floor a little
            carpet = mat('SubCarpet', (1, 1, 1), T['carpet'])
            pcs = [(box, carpet, _uv_planar(0, 2, (0, 0, 0), 12.0, 12.0))]
            rw = min(hy * 0.38, wz * 0.2)
            for zz in (zm - wz / 4, zm + wz / 4):
                ctr = np.array([xm + hx / 2, yf + hy / 2, zz])
                pcs.append((cyl(ctr - (0.6, 0, 0), (1, 0, 0), rw * 0.82, 0.9, r2=rw * 0.35, segs=20), black, 0.1))
                pcs.append((torus(ctr, (1, 0, 0), rw * 0.9, 0.3, segs=20, rsegs=6), chrome, None))
            bolts = [(xm - hx / 2 + 1, yf, zm - wz / 2 + 1), (xm + hx / 2 - 1, yf, zm + wz / 2 - 1)]
            part('sub', pcs, [on], bolts=bolts, custom=True,
                 remove=[cab.rows[lid]['id']] if lid else ())
            if lid:   # in the trunk: not part of the INTERIOR tab
                kit.interior.remove(NODES['sub'])


def _mark_existing(kit, c, over):
    words = ('seat', 'steering', 'dice', 'lining') + tuple(over.get('mark_words', ()))
    for r in c.car_parts:
        if r['region'] == 2 and r['mesh'] and any(w in r['name'].lower() for w in words):
            kit.interior.append(r['mesh'])
    for p in kit.parts:
        if p['region'] == 2 and any(w in p['name'].lower() for w in words):
            kit.interior.append(p['mesh'])
    for n in over.get('mark', ()):
        kit.interior.append(n)


def prune(out):
    """Removes the interior pictures the kit's glTF doesn't use (interior_tex draws the whole set)."""
    import json, os
    path = os.path.join(out, 'parts.gltf')
    if not os.path.exists(path):
        return
    used = {im['uri'] for im in json.load(open(path)).get('images', [])}
    for f in os.listdir(out):
        if f.startswith('int_') and f.endswith('.png') and f not in used:
            os.remove(os.path.join(out, f))
