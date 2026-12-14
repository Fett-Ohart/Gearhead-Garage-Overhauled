"""Shared part builders for the Enhanced parts kits (batch 2: torino, tbird, cammod, f150), grown out of
spec_Mustang.py. Each builder takes plain geometry (car space: x along the car, front negative; y up; z sideways,
left negative; 64 units = 1 m) and returns (pieces, bolts) for kit.mesh / kit.part. A car's spec measures its own
model (engine block, chassis, wheels, panels) and passes the numbers in, so every part sits on that car's art.

Materials come from mats(k, tex, engine=(r,g,b)): the shared palette of the Mustang kit (matte rubber hoses and
tires, chrome, cast iron, the original engine greens) plus window tint, yellow and the paint material."""
import math
import numpy as np
from kitlib import (box, rbox, cyl, lathe, torus, sphere, tube, sweep, rounded_rect, extrude, xf, rot, mirror_z,
                    obox, offset_shell, frame, grid_tris, clean)

# ---------------------------------------------------------------- materials and uv helpers

class M:
    pass


def mats(k, T, engine=(0.533, 0.616, 0.431), engine_dark=(0.255, 0.326, 0.235), paint=(1.0, 0.99, 0.17)):
    m = M()
    m.rubber = k.material('Rubber', (0.10, 0.10, 0.10), rubber=True)
    m.tire = k.material('Rubber', (0.09, 0.09, 0.095), rubber=True)
    m.wire = k.material('Rubber', (0.13, 0.12, 0.12), rubber=True)
    m.silicone = k.material('Rubber', (0.12, 0.30, 0.72), rubber=True)
    m.redcable = k.material('Rubber', (0.62, 0.09, 0.07), rubber=True)
    m.chrome = k.material('Chrome', (1, 1, 1), tex=T['chrome'], env=True)
    m.steel = k.material('Steel', (0.56, 0.57, 0.59))
    m.dark = k.material('Dark', (0.17, 0.18, 0.19))
    m.black = k.material('Black', (0.07, 0.07, 0.08))
    m.iron = k.material('Iron', (1, 1, 1), tex=T['cast_iron'])
    m.eng = k.material('Engine', engine)
    m.eng_dark = k.material('EngineDark', engine_dark)
    m.alu = k.material('Alu', (0.78, 0.80, 0.82))
    m.red = k.material('Red', (0.74, 0.09, 0.07))
    m.yellow = k.material('Yellow', (0.92, 0.72, 0.10))
    m.radcore = k.material('RadCore', (1, 1, 1), tex=T['radiator_core'])
    m.alucore = k.material('AluCore', (1, 1, 1), tex=T['alu_core'])
    m.batt = k.material('Battery', (1, 1, 1), tex=T['battery_label'])
    m.vinyl = k.material('Vinyl', (1, 1, 1), tex=T['vinyl'])
    m.cloth = k.material('Cloth', (1, 1, 1), tex=T['houndstooth'])
    m.hlens = k.material('HeadLens', (1, 1, 1), tex=T['headlight_lens'])
    m.tlens = k.material('TailLens', (1, 1, 1), tex=T['tail_lens'])
    m.dice = k.material('Dice', (1, 1, 1), tex=T['dice'])
    m.perf = k.material('Perforated', (1, 1, 1), tex=T['perforated'])
    m.glass = k.material('Glass', (0.75, 0.82, 0.86))
    m.tint = k.material('Tint', (0.10, 0.12, 0.14))
    m.lamp = k.material('Lamp', (1.0, 0.96, 0.78))
    m.nblue = k.material('NitrousBlue', (0.05, 0.29, 0.58))
    m.paint = k.material('MultiMatPaint', paint, paint=True)
    return m


def planar_uv(axis_u, axis_v, origin, size):
    o = np.asarray(origin, float)
    def f(P, N):
        d = P - o
        return np.column_stack([d[:, axis_u] / size[0], d[:, axis_v] / size[1]])
    return f


def disc_uv(center, axis, radius):
    a, u, v = frame(axis)
    def f(P, N):
        d = P - np.asarray(center, float)
        return np.column_stack([0.5 + d @ u / (2 * radius), 0.5 + d @ v / (2 * radius)])
    return f


def vinyl_uv(a=2, b=0):
    """Pleats across the seat: u along z, v along the given axis (0 = x for cushions, 1 = y for backs)."""
    return lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, a if b == 0 else b] / 6.5])


def ray_node(cm, origin, direction, names=None, skip=()):
    h = cm.ray(origin, direction, names=names, skip=skip)
    return (None, None) if h is None else (float(h[1][0 if direction[0] else (1 if direction[1] else 2)]), h[2])

# ---------------------------------------------------------------- engine bay


def radiator(m, rx0, rx1, rz0, rz1, floor, ry0, ry1, core, tank, hose, top_hose, bottom_hose, thick=0.0):
    """Core between two tanks on brackets, cap, upper hose (to the thermostat) and lower hose (to the water pump).
    top_hose/bottom_hose: point lists after the tank outlet."""
    zc = (rz0 + rz1) / 2
    P = [(box((rx0 - thick, ry0, rz0), (rx1, ry1, rz1)), core, lambda P_, N_: np.column_stack([P_[:, 2] / 6, P_[:, 1] / 6])),
         (rbox((rx0 - 1 - thick, ry1, rz0 - 0.5), (rx1 + 1, ry1 + 3.2, rz1 + 0.5), 1.0), tank, None),
         (rbox((rx0 - 1 - thick, floor, rz0 - 0.5), (rx1 + 1, ry0, rz1 + 0.5), 1.0), tank, None)]
    for z in (rz0 - 2.2, rz1 + 0.2):
        P.append((rbox((rx0 - 0.6 - thick, floor + 1, z), (rx1 + 0.6, ry1 + 2.2, z + 2.0), 0.5), m.dark, None))
    P.append((cyl((rx0 + 1.6, ry1 + 3.2, zc + (rz1 - rz0) * 0.25), (0, 1, 0), 1.7, 1.4, fillet=0.4), m.steel, None))
    P.append((tube([(rx1 + 0.5, ry1 + 1.4, top_hose[0][2])] + list(top_hose), 1.5), hose, None))
    P.append((tube([(rx1 + 0.5, ry0 - 1.6, bottom_hose[0][2])] + list(bottom_hose), 1.5), hose, None))
    bolts = [(rx1 - 1.8, ry1 + 2.6, rz0 - 1.2), (rx1 - 1.8, ry1 + 2.6, rz1 + 1.2)]
    return P, bolts


def water_pump(m, x, y, z, nbolts=2):
    """Pump body pointing forward (-x) from the block face at x, pulley in front."""
    P = [(lathe([(0, 0), (5.2, 0), (5.2, 1.0), (4.2, 1.6), (3.6, 4.2), (2.2, 6.0), (0, 6.2)], (x, y, z), (-1, 0, 0), 22), m.iron, None),
         (cyl((x - 5.6, y, z), (-1, 0, 0), 4.4, 1.0, fillet=0.3), m.steel, None),
         (cyl((x - 2.5, y - 3.0, z), (-0.4, -1, 0), 1.3, 2.0), m.iron, None)]
    angs = (0.6, 3.8) if nbolts == 2 else (0.6, 2.2, 3.8, 5.4)
    bolts = [(x - 1.4, y + 4.2 * math.cos(a), z + 4.2 * math.sin(a)) for a in angs]
    return P, bolts


def battery(m, bx0, bx1, bz0, bz1, tray_y, plus_end, minus_end, nbolts=1, height=12.0):
    """Battery on a tray with a hold-down bar; cables to plus_end (starter side) and minus_end (body ground).
    nbolts 0: wing-nut hold-down, 1: one J-bolt nut counted, 2: both."""
    by0 = tray_y + 0.8; by1 = by0 + height
    P = [(rbox((bx0 - 0.8, tray_y, bz0 - 0.8), (bx1 + 0.8, by0, bz1 + 0.8), 0.3), m.dark, None),
         (rbox((bx0, by0, bz0), (bx1, by1, bz1), 0.7), m.batt, planar_uv(0, 1, (bx0, by0, 0), (bx1 - bx0, by1 - by0))),
         (rbox((bx0 + 0.6, by1 - 0.2, bz0 + 0.6), (bx1 - 0.6, by1 + 0.6, bz1 - 0.6), 0.4), m.black, None)]
    zm = (bz0 + bz1) / 2; xm = (bx0 + bx1) / 2
    for x, mm in ((bx0 + 3.0, m.red), (bx1 - 3.0, m.black)):
        P.append((cyl((x, by1 + 0.6, zm), (0, 1, 0), 1.1, 1.4, fillet=0.3), mm, None))
    P.append((rbox((xm - 1.2, by1 + 0.6, bz0 - 1.2), (xm + 1.2, by1 + 1.6, bz1 + 1.2), 0.4), m.dark, None))
    for z in (bz0 - 1.0, bz1 + 1.0):
        P.append((tube([(xm, by1 + 1.2, z), (xm, tray_y + 0.4, z)], 0.35, smooth=False), m.steel, None))
    if nbolts == 0:   # wing nuts
        for z in (bz0 - 1.0, bz1 + 1.0):
            P.append((obox((xm, by1 + 2.0, z), (3.4, 0.9, 0.6), np.eye(3), 0.25), m.steel, None))
    P.append((tube([(bx0 + 3.0, by1 + 1.8, zm), (bx0 + 3.0, by1 + 3.0, zm + 2)] + list(plus_end), 0.8), m.redcable, None))
    P.append((tube([(bx1 - 3.0, by1 + 1.8, zm), (bx1 - 3.5, by1 + 3.0, zm - 2)] + list(minus_end), 0.8), m.rubber, None))
    bolts = [(xm, by1 + 2.0, bz0 - 1.0), (xm, by1 + 2.0, bz1 + 1.0)][:nbolts]
    return P, bolts


def fuel_pump(m, x, y, z, line, axis=(-1, 0, 0)):
    """Mechanical pump on a block face at (x, y, z) pointing along axis (out of the block); line: points from the
    outlet up to the carb."""
    def place(T):   # built pointing -x at the origin, turned to axis
        a = np.asarray(axis, float); a /= np.linalg.norm(a)
        ang = math.atan2(a[2], -a[0])            # turn about y taking -x to a (a horizontal)
        return xf(T, rot('y', ang), (x, y, z))
    def pt(p):
        return tuple(place(np.array([[p, p, p]], float))[0, 0])
    P = [(place(lathe([(0, 0), (3.2, 0), (3.2, 0.8), (2.5, 1.4), (3.0, 2.6), (3.0, 3.4), (2.0, 4.6), (0, 4.8)], (-1.0, 0, 0), (-1, 0, 0), 20)), m.iron, None),
         (place(rbox((-1.1, -3.4, -3.4), (0.2, 3.4, 3.4), 0.4)), m.iron, None),
         (place(cyl((-3.5, 2.6, 2.6), (0, 1, 0), 0.6, 1.6)), m.steel, None)]
    P.append((tube([pt((-3.5, 3.8, 2.6))] + list(line), 0.6), m.rubber, None))
    bolts = [pt((-1.6, -2.6, -2.6)), pt((-1.6, 2.6, 2.6))]
    return P, bolts


def plug_wires(m, cm, block, dist_top, plug_x, plug_y, zb, rail_dz, cap=False):
    """8 wires from the distributor cap (dist_top = (x, y, z) top center) along the valve covers to the plugs.
    cap=True draws a cap and coil wire (cars without a distributor part)."""
    dcx, dtop, dcz = dist_top
    P = []
    if cap:
        P.append((lathe([(0, -3.0), (2.6, -3.0), (2.9, -1.6), (2.6, 0.2), (1.2, 0.8), (0, 0.9)], (dcx, dtop, dcz), (0, 1, 0), 18), m.black, None))
    def head_z(x, y, s):
        h = cm.ray((x, y, zb + s * 90), (0, 0, -s), names=[block])
        return h[1][2] if h else zb + s * 20
    for s in (-1, 1):
        zr = zb + s * rail_dz
        for i, x in enumerate(plug_x):
            pz = head_z(x, plug_y, s)
            ax = np.array([0.0, 0.55, s * 1.0]); ax /= np.linalg.norm(ax)
            b0 = np.array([x, plug_y, pz + s * 0.1]); b1 = b0 + ax * 3.2
            P.append((cyl(tuple(b0), tuple(ax), 0.95, 3.2, fillet=0.3), m.wire, None))
            th = math.pi / 2 * s + (i - 1.5) * 0.45
            p0 = (dcx + 2.0 * math.cos(th), dtop - 0.2, dcz + 2.0 * math.sin(th))
            yt = cm.ray((x + 1.0, 80, zr), (0, -1, 0), names=[block])
            yt = yt[1][1] if yt else plug_y + 6
            pts = [p0, (dcx + 2.4 * math.cos(th), dtop - 2.0, dcz + 3.2 * math.sin(th)),
                   (x + 1.5, yt + 0.9 + i * 0.1, zr + s * 0.6 * i),
                   tuple(b1 + ax * 1.4 + np.array([0, 0.6, 0])), tuple(b1 - ax * 0.2)]
            P.append((tube(pts, 0.42, segs=8), m.wire, None))
    return P


def carb4(m, clo, chi):
    """Square-bore 4-barrel on the stock carb's spot (same top, so the air filter sits on it)."""
    cx0, cx1, cz0, cz1, cy0 = clo[0] - 1.0, chi[0] + 1.0, clo[2] - 1.0, chi[2] + 1.0, clo[1]
    cy1 = chi[1]
    P = [(rbox((cx0, cy0, cz0), (cx1, cy0 + 1.0, cz1), 0.3), m.alu, None),
         (rbox((cx0 + 1.0, cy0 + 1.0, cz0 + 1.0), (cx1 - 1.0, cy1 - 0.6, cz1 - 1.0), 0.8), m.alu, None),
         (rbox((cx0 - 0.8, cy0 + 1.2, cz0 + 2.0), (cx0 + 1.6, cy1 - 1.2, cz1 - 2.0), 0.6), m.alu, None),
         (rbox((cx1 - 1.6, cy0 + 1.2, cz0 + 2.0), (cx1 + 0.8, cy1 - 1.2, cz1 - 2.0), 0.6), m.alu, None)]
    cxm, czm = (cx0 + cx1) / 2, (cz0 + cz1) / 2
    dx = min(3.2, (cx1 - cx0) / 2 - 2.4); dz = min(2.6, (cz1 - cz0) / 2 - 2.2)
    for sx in (-dx, dx):
        for sz in (-dz, dz):
            P.append((lathe([(1.4, cy1 - 0.6), (1.6, cy1 - 0.2), (1.9, cy1), (0.0, cy1)], (cxm + sx, 0, czm + sz), (0, 1, 0), 16), m.dark, None))
    P.append((tube([(cx1 + 0.8, cy0 + 2.5, czm - 3), (cx1 + 1.8, cy0 + 2.5, czm), (cx1 + 0.8, cy0 + 2.5, czm + 3)], 0.3), m.steel, None))
    bolts = [(cx0 + 0.7, cy0 + 1.4, cz0 + 0.7), (cx1 - 0.7, cy0 + 1.4, cz0 + 0.7), (cx0 + 0.7, cy0 + 1.4, cz1 - 0.7), (cx1 - 0.7, cy0 + 1.4, cz1 - 0.7)]
    return P, bolts


def headers(m, cm, block, plug_x, port_y, zb, coll_x, coll_y, exit_pts, zc):
    """4 chrome primaries a side from the exhaust ports to a collector, then out to exit_pts[s] (dict side -> list
    of points ending at the outlet). Returns pieces, bolts, outlet per side."""
    P, bolts, ends = [], [], {}
    for s in (-1, 1):
        coll = (coll_x, coll_y, zb + s * 32.0) if False else None
        h = cm.ray((plug_x[0], port_y, zb + s * 90), (0, 0, -s), names=[block])
        outer = h[1][2] if h else zb + s * 20
        coll = (coll_x, coll_y, outer + s * 10.0)
        for x in plug_x:
            hh = cm.ray((x, port_y, zb + s * 90), (0, 0, -s), names=[block])
            pz = hh[1][2] if hh else outer
            port = (x + 1.5, port_y, pz)
            P.append((obox((x + 1.5, port_y, pz + s * 0.5), (6.0, 5.2, 1.0), np.eye(3), 0.3), m.steel, None))
            P.append((tube([port, (x + 1.5, port_y - 0.5, pz + s * 3.0), (x + 2.5, port_y - 6.0, pz + s * 5.5),
                            ((x + coll[0]) / 2 + 4, (port_y + coll[1]) / 2 - 3.0, coll[2] - s * 2.0), coll], 1.25, segs=12), m.chrome, None))
            bolts.append((x + 3.5, port_y, pz + s * 1.2))
        pts = [coll] + list(exit_pts[s])
        P.append((tube(pts, 2.3, segs=14), m.chrome, None))
        e = exit_pts[s][-1]
        d = np.array(e) - np.array(exit_pts[s][-2]); d /= np.linalg.norm(d)
        P.append((cyl(e, tuple(d), 2.8, 1.0, fillet=0.2), m.steel, None))
        ends[s] = e
    return P, bolts, ends

# ---------------------------------------------------------------- lights and bumpers


def headlight(m, ctr, r, axis=(-1, 0, 0)):
    """Chrome bezel ring and a domed lens facing along axis (outward), on a lamp of radius r at ctr."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    k = r / 5.2
    ai = tuple(-a)   # the Mustang profiles: axis points into the car, negative heights stand out
    bez = lathe([(5.0 * k, 0.0), (6.4 * k, 0.0), (6.6 * k, -0.8 * k), (6.0 * k, -1.5 * k), (5.2 * k, -1.4 * k), (5.0 * k, -0.6 * k)], ctr, ai, 28)
    lens = lathe([(0, -1.25 * k), (2.8 * k, -1.15 * k), (4.6 * k, -0.75 * k), (5.2 * k, -0.3 * k), (5.2 * k, 0.1 * k)], ctr, ai, 28)
    return [(bez, m.chrome, None), (lens, m.hlens, disc_uv(ctr, tuple(a), 5.2 * k))]


def headlight_rect(m, ctr, w, h, axis=(-1, 0, 0)):
    """Square headlamp (seventies sealed beam): chrome bezel frame and a lens, w along z, h along y."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a); sx = a[0]
    x, y, z = ctr
    P = [(extrude(rounded_rect(w + 2.4, h + 2.4, 1.2), 0, 1.0, R=rot("y", math.pi / 2 * sx), t=(x, y, z), bevel=0.3), m.chrome, None)]
    lens = extrude(rounded_rect(w, h, 1.0), 0.6, 1.8, R=rot("y", math.pi / 2 * sx), t=(x, y, z), bevel=0.4)
    P.append((lens, m.hlens, lambda P_, N_: np.column_stack([0.5 + (P_[:, 2] - z) / w, 0.5 + (P_[:, 1] - y) / h])))
    return P


def tail_lamp_rect(m, x, y0, y1, z0, z1, n=1, depth=1.0, out=1):
    """Chrome-edged lamp lenses on a rear surface at x (out = +1: facing +x)."""
    P = [(rbox((x - (0.2 if out > 0 else depth), y0 - 0.8, z0 - 0.8), (x + (depth if out > 0 else 0.2), y1 + 0.8, z1 + 0.8), 0.4), m.chrome, None)]
    w = (z1 - z0) / n
    for j in range(n):
        a = z0 + j * w + 0.5; b = z0 + (j + 1) * w - 0.5
        lx0, lx1 = (x + depth * 0.6, x + depth * 1.6) if out > 0 else (x - depth * 1.6, x - depth * 0.6)
        P.append((rbox((lx0, y0, a), (lx1, y1, b), 0.45), m.tlens, lambda P_, N_: np.column_stack([P_[:, 2] / 4.0, P_[:, 1] / 3.0])))
    return P


def blade(path, prof, mat, smooth=True):
    return [(sweep(prof, path, up=(0, 1, 0), smooth=smooth, per=2), mat, 1 / 14.0)]


PROF_STD = [(0.0, -2.0), (1.8, -1.8), (2.6, -0.6), (2.6, 1.0), (1.8, 2.6), (0.0, 2.8)]
PROF_CHR = [(0.0, -3.0), (2.4, -2.8), (3.6, -1.2), (3.6, 1.4), (2.4, 3.4), (0.0, 3.6)]


def scale_prof(prof, sy, sn=1.0):
    return [(a * sn, b * sy) for a, b in prof]


def guards(m, pts_out, y0, y1, dx):
    """Chrome bumper guards (overriders): pts_out = [(x, z)] on the bumper face, dx = outward direction sign."""
    P = []
    for x, z in pts_out:
        P.append((rbox((min(x, x + dx * 4.2), y0, z - 1.6), (max(x, x + dx * 4.2), y1, z + 1.6), 1.2), m.chrome, 1 / 14.0))
        P.append((tube([(x + dx * 2.6, y1 - 0.5, z), (x + dx * 1.4, y1 + 1.5, z), (x - dx * 0.4, y1 + 1.8, z)], 0.8), m.rubber, None))
    return P

# ---------------------------------------------------------------- interior


def bucket(m, zm, floor_y, xa, xb, racing=False, w=21.0, rake=-0.24, riser=6.5):
    """Low-back bucket on rails from xa (front) to xb (rear); racing=True: shell with bolsters, cloth center."""
    P = []
    z0, z1 = zm - w / 2, zm + w / 2
    L = xb - xa
    for zz in (z0 + 3.0, z1 - 3.0):
        P.append((rbox((xa + 1, floor_y, zz - 1.2), (xb + 3, floor_y + 1.2, zz + 1.2), 0.3), m.dark, None))
        for x in (xa + 4.0, xb - 1.0):
            P.append((rbox((x - 1.2, floor_y + 1.2, zz - 1.0), (x + 1.2, floor_y + riser, zz + 1.0), 0.3), m.dark, None))
    cy0 = floor_y + riser
    vu = vinyl_uv(0); vb = vinyl_uv(1, 1)
    if not racing:
        P.append((rbox((xa, cy0, z0), (xb, cy0 + 5.0, z1), 1.8), m.vinyl, vu))
        back = rbox((-2.5, 0, z0), (2.5, 26.0, z1), 1.8)
        P.append((xf(back, rot('z', rake), (xb + 0.5, cy0 + 2.5, 0)), m.vinyl, vb))
    else:
        P.append((rbox((xa, cy0, z0 + 2.5), (xb, cy0 + 3.6, z1 - 2.5), 1.2), m.cloth, 0.12))
        for zz in (z0, z1 - 3.2):
            P.append((rbox((xa, cy0, zz), (xb, cy0 + 6.5, zz + 3.2), 1.5), m.vinyl, vu))
        r2 = rake * 0.75
        back = rbox((-2.0, 0, z0 + 2.5), (1.6, 36.0, z1 - 2.5), 1.2)
        shell = [rbox((-2.6, 0, z0), (3.0, 36.0, z0 + 3.0), 1.4), rbox((-2.6, 0, z1 - 3.0), (3.0, 36.0, z1), 1.4),
                 rbox((-2.6, 33.0, z0), (3.0, 37.0, z1), 1.6)]
        P.append((xf(back, rot('z', r2), (xb + 0.5, cy0 + 2.0, 0)), m.cloth, 0.12))
        for t_ in shell: P.append((xf(t_, rot('z', r2), (xb + 0.5, cy0 + 2.0, 0)), m.vinyl, vb))
        P.append((xf(cyl((0, 30.0, zm), (1, 0, 0), 1.8, 0.8), rot('z', r2), (xb + 1.6, cy0 + 2.0, 0)), m.black, None))
    bolts = [(xa + 2.5, floor_y + 1.6, z0 + 3.0), (xb + 1.5, floor_y + 1.6, z1 - 3.0)]
    return P, bolts


def bench(m, z0, z1, floor_y, xa, xb, base_h=9.0, back_h=24.0, rake=-0.28, base_mat=None):
    P = [(rbox((xa + 2, floor_y, z0 + 1), (xb, floor_y + base_h, z1 - 1), 2.0), base_mat if base_mat is not None else m.dark, None),
         (rbox((xa, floor_y + base_h, z0), (xb, floor_y + base_h + 5.0, z1), 2.0), m.vinyl, vinyl_uv(0))]
    bb = rbox((-2.5, 0, z0), (2.5, back_h, z1), 2.0)
    P.append((xf(bb, rot('z', rake), (xb + 1.0, floor_y + base_h + 2.0, 0)), m.vinyl, vinyl_uv(1, 1)))
    return P


def steering(m, sw_c, ax, col_pts, box_end=None, r=11.5):
    """3-spoke wheel at sw_c facing the driver along ax (pointing up/back), column down along col_pts."""
    sw_c = np.asarray(sw_c, float); ax = np.asarray(ax, float); ax /= np.linalg.norm(ax)
    a_, u_, v_ = frame(ax)
    P = [(torus(tuple(sw_c), tuple(ax), r, 1.0, segs=40, rsegs=10), m.black, None),
         (lathe([(0, -1.6), (3.0, -1.4), (3.4, 0.0), (2.6, 1.2), (0, 1.5)], tuple(sw_c), tuple(ax), 20), m.black, None),
         (cyl(tuple(sw_c + ax * 1.2), tuple(ax), 1.6, 0.6, fillet=0.2), m.chrome, None)]
    for ang in (math.pi * 0.5, math.pi * 1.25, math.pi * 1.75):
        d = u_ * math.cos(ang) + v_ * math.sin(ang)
        P.append((tube([sw_c + d * 2.8, sw_c + d * (r * 0.6) - ax * 0.4, sw_c + d * (r - 0.7)], 0.55, smooth=False), m.steel, None))
    P.append((tube([sw_c - ax * 1.5] + [np.asarray(p, float) for p in col_pts], 1.1), m.black, None))
    if box_end is not None:
        e = np.asarray(box_end, float)
        P.append((rbox(e + (-3.0, -3.0, -2.5), e + (3.0, 2.5, 3.0), 0.8), m.iron, None))
    return P, [tuple(sw_c + ax * 2.0)]

# ---------------------------------------------------------------- body add-ons


def hood_scoop(m, c, hood, x0, x1, zc, w0=9.5, h0=6.5, uv_nodes=None):
    hxs = np.linspace(x0, x1, 15)
    def hy(x, z): return c.top_y(x, z, names=[hood])
    rings = []
    for i, x in enumerate(hxs):
        t = i / (len(hxs) - 1)
        h = 1.5 + (h0 - 1.5) * min(1.0, t * 1.6) if t < 0.95 else h0 * (1 - (t - 0.95) * 4)
        w = w0 - 1.5 * t
        rings.append([(x, hy(x, zc + pz) - 0.35 + ph, zc + pz) for pz, ph in
                      [(-w, 0), (-w + 0.6, h * 0.7), (-w * 0.7, h), (w * 0.7, h), (w - 0.6, h * 0.7), (w, 0)]])
    G = np.array(rings)
    inlet = np.array([[G[0, j], G[0, j + 1], (G[0, 0] + G[0, -1]) / 2] for j in range(G.shape[1] - 1)])
    P = [(grid_tris(G), m.paint, c.uv_from(uv_nodes or [hood])), (clean(inlet), m.black, None),
         (tube([tuple(p) for p in G[0]] + [tuple(G[0][0])], 0.35, smooth=False, caps=False), m.chrome, None)]
    xa, xb = x0 + (x1 - x0) * 0.15, x0 + (x1 - x0) * 0.8
    bolts = [(x, hy(x, zc + s * (w0 - 2.5)) + 0.9, zc + s * (w0 - 2.5)) for x in (xa, xb) for s in (-1, 1)]
    return P, bolts


def spoiler(m, c, trunk, xw, sy, zc, half, stand_dz, uv_nodes=None, chord=1.0):
    """Painted wing at height sy over the trunk lid, chord centered near xw, on two stands at zc +- stand_dz."""
    uv = c.uv_from(uv_nodes or [trunk])
    k = chord
    P = [(sweep([(-0.4 * k, -0.6), (5.5 * k, -0.8), (6.5 * k, 0.0), (5.5 * k, 0.9), (0.0, 1.1), (-6.0 * k, 0.4)],
                [(xw, sy, zc + half), (xw, sy, zc - half)], up=(0, 1, 0)), m.paint, uv)]
    bolts = []
    for s in (-1, 1):
        zz = zc + s * stand_dz
        ty = c.top_y(xw + 1.0, zz, names=[trunk])
        P.append((rbox((xw - 2.5, sy - 0.5, zz - 4.0), (xw + 5.0, sy + 0.4, zz + 4.0), 0.4), m.paint, uv))
        P.append((rbox((xw - 1.5, ty - 0.3, zz - 1.2), (xw + 3.5, sy, zz + 1.2), 0.6), m.paint, uv))
        P.append((rbox((xw - 2.5, ty - 0.3, zz - 2.2), (xw + 4.5, ty + 0.7, zz + 2.2), 0.4), m.black, None))
        for x, dz in ((xw - 1.7, 1.6), (xw + 3.7, -1.6)):
            bolts.append((x, c.top_y(x, zz + dz, names=[trunk]) + 0.9, zz + dz))
    for s in (-1, 1):
        P.append((obox((xw + 1.0, sy + 0.5, zc + s * half), (9.0 * k, 5.0, 0.8), np.eye(3), 0.35), m.paint, uv))
    return P, bolts


def tinted(m, cm, node, d=0.25):
    """A tinted copy of a window, pushed out a little along its normals (both faces, since the glass is thin)."""
    T = cm.nodes[node]
    Tp = offset_shell(T, d)
    return [(np.concatenate([Tp, Tp[:, ::-1]]), m.tint, None)]

# ---------------------------------------------------------------- running gear


def wheel_frame(w, left):
    lo, hi = w
    cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    return cx, cy


def disc_brake(m, cx, cy, zo, s, disc_kit=False, R=12.2, stub=4.0):
    """Rotor, hub, dust shield and caliper behind the wheel face; zo = rotor outer face, s = -1 left / +1 right
    (the inboard direction is -s)."""
    def Z(dz): return zo - s * dz
    ax = (0, 0, -s)
    P = [(cyl((cx, cy, Z(0)), ax, R * 0.49, 1.6, fillet=0.4), m.iron, None),
         (cyl((cx, cy, Z(1.6)), ax, R, 2.0, fillet=0.3), m.iron, disc_uv((cx, cy, 0), (0, 0, 1), R)),
         (cyl((cx, cy, Z(-0.6)), ax, 2.6, 0.6, fillet=0.2), m.steel, None),
         (cyl((cx, cy, Z(5.0)), ax, R + 0.4, 0.8, fillet=0.2), m.dark, None)]
    if stub > 0:   # spindle / axle end reaching in to the suspension
        P.append((cyl((cx, cy, Z(5.6)), ax, 2.4, stub, fillet=0.3), m.iron, None))
    ang = 0.35
    cpos = np.array([cx + (R - 2.2) * math.cos(ang), cy + (R - 2.2) * math.sin(ang), Z(2.6)])
    Rm = rot('z', ang)
    P.append((obox(cpos, (4.4, 9.5, 5.2), Rm, 1.2), m.red if disc_kit else m.iron, None))
    for i in range(5):
        a = 2 * math.pi * i / 5
        P.append((cyl((cx + 3.8 * math.cos(a), cy + 3.8 * math.sin(a), Z(0.2)), (0, 0, s), 0.45, 2.2), m.steel, None))
    bolts = [tuple(cpos + Rm @ np.array([0, k * 3.4, -s * -2.9])) for k in (-1, 1)]
    return P, bolts


def drum_brake(m, cx, cy, zo, s, R=13.4):
    k = R / 13.4
    ax = (0, 0, -s)
    P = [(lathe([(0, 0), (6.4 * k, 0), (7.0 * k, 0.5), (11.8 * k, 0.6), (12.4 * k, 1.2), (12.6 * k, 5.6), (13.4 * k, 6.0), (13.4 * k, 7.2), (0, 7.2)], (cx, cy, zo), ax, 32), m.iron, None),
         (cyl((cx, cy, zo + s * 0.5), ax, 2.4, 0.6, fillet=0.2), m.steel, None)]
    for j in range(12):
        a = 2 * math.pi * j / 12
        P.append((xf(box((-0.6, -0.4, -2.2), (0.6, 0.4, 2.2)), rot('z', a), (cx + 12.7 * k * math.cos(a), cy + 12.7 * k * math.sin(a), zo - s * 3.2)), m.iron, None))
    P.append((cyl((cx, cy, zo - s * 7.2), ax, 3.2, 2.4, fillet=0.3), m.iron, None))
    for i in range(5):
        a = 2 * math.pi * i / 5
        P.append((cyl((cx + 3.8 * math.cos(a), cy + 3.8 * math.sin(a), zo - s * 0.2), (0, 0, s), 0.45, 2.2), m.steel, None))
    return P


def fuel_tank(m, tx0, tx1, tz0, tz1, ty1, h, filler=None, nbolts=2, cap_axis=(1, 0, 0)):
    ty0 = ty1 - h
    zc = (tz0 + tz1) / 2
    P = [(rbox((tx0, ty0, tz0), (tx1, ty1, tz1), min(2.2, h / 3)), m.dark, None)]
    for x in (tx0 + 7.0, tx1 - 7.0):
        P.append((rbox((x - 1.2, ty0 - 0.5, tz0 - 0.5), (x + 1.2, ty1, tz1 + 0.5), 0.4), m.steel, None))
    if filler:
        P.append((tube(filler, 1.4), m.steel, None))
        P.append((cyl(tuple(np.asarray(filler[-1]) - np.asarray(cap_axis) * 0.2), cap_axis, 3.0, 1.4, fillet=0.5), m.chrome, None))
    bolts = [(tx0 + 7.0, ty0 - 0.9, tz0 + 2.0), (tx1 - 7.0, ty0 - 0.9, tz1 - 2.0)][:nbolts]
    return P, bolts


def side_pipe(m, s, start, zz, y, x_end, x_shield0, x_shield1, hanger_xs, body_y):
    """Chrome side pipe from the header outlet `start` under the sill to x_end, perforated shield, hangers."""
    P = [(tube([(start[0], start[1], start[2] + s * 1.0), (start[0] + 2.0, y, zz - s * 3.0), (start[0] + 8.0, y, zz), (x_end, y, zz)], 3.0, segs=16, per=6), m.chrome, None),
         (cyl((x_end, y, zz), (1, 0, 0), 3.0, 5.0, r2=2.3), m.chrome, None)]
    shield = sweep([(0.0, -1.6), (2.2, -1.2), (3.5, 0.0), (3.6, 1.0), (2.2, 2.6), (0.0, 3.0), (-2.2, 2.6), (-3.6, 1.0), (-3.5, 0.0), (-2.2, -1.2)],
                   [(x_shield0, y + 0.6, zz), (x_shield1, y + 0.6, zz)], up=(0, 1, 0))
    P.append((shield, m.perf, lambda P_, N_: np.column_stack([P_[:, 0] / 6.0, P_[:, 1] / 3.0 + P_[:, 2] / 3.0])))
    bolts = []
    for x, by in zip(hanger_xs, body_y):
        P.append((rbox((x - 1.6, y + 3.0, min(zz - s * 5.0, zz)), (x + 1.6, by + 0.2, max(zz - s * 5.0, zz)), 0.4), m.dark, None))
        bolts.append((x, by - 1.2, zz - s * 3.0))
    return P, bolts


def sport_wheel(m, cx, cy, zc, R, width, s, lugs=5, spokes=5):
    """Wide tire with raised lettering-free sidewall, polished 5-spoke rim (slots), chrome lip and lug nuts.
    s = -1 left (outer face at -z), +1 right."""
    zo = zc + s * width / 2   # outer face
    ax = (0, 0, s)
    rr = R * 0.62            # rim radius
    tyre_prof = [(rr, -width / 2), (R - 2.2, -width / 2 - 0.4), (R - 0.6, -width / 2 + 0.6), (R, -width / 2 + 2.6),
                 (R, width / 2 - 2.6), (R - 0.6, width / 2 - 0.6), (R - 2.2, width / 2 + 0.4), (rr, width / 2)]
    P = [(lathe(tyre_prof, (cx, cy, zc), ax, 40), m.tire, None)]
    # rim barrel (dark inside), chrome lip, dish
    P.append((lathe([(rr, width / 2 - 0.2), (rr + 0.5, width / 2 + 0.2), (rr + 0.4, width / 2 + 0.7), (rr - 0.6, width / 2 + 0.6), (rr - 0.8, width / 2 - 0.5)][::-1],
                    (cx, cy, zc), ax, 40), m.chrome, None))
    P.append((lathe([(0, -width / 2 + 1.0), (rr - 0.4, -width / 2 + 1.0), (rr - 0.4, width / 2 - 0.5), (rr - 1.4, width / 2 - 1.2), (3.2, width / 2 - 2.6), (0, width / 2 - 2.6)],
                    (cx, cy, zc), ax, 32), m.dark, None))
    hub_z = zo - s * 2.0
    P.append((cyl((cx, cy, hub_z - s * 0.8), ax, 3.6, 1.6, fillet=0.6), m.chrome, None))
    _, u, v = frame(np.array(ax, float))
    for i in range(spokes):
        a = 2 * math.pi * i / spokes + math.pi / 2
        d = np.array([math.cos(a), math.sin(a), 0.0])
        p0 = np.array([cx, cy, hub_z]) + d * 3.0
        p1 = np.array([cx, cy, zo - s * 1.0]) + d * (rr - 0.9)
        mid = (p0 + p1) / 2
        L = np.linalg.norm(p1 - p0); dirv = (p1 - p0) / L
        side = np.cross(dirv, np.array(ax, float))
        Rm = np.column_stack([dirv, side, np.cross(dirv, side)])
        P.append((obox(mid, (L, 2.4, 1.2), Rm, 0.5), m.chrome, None))
    nuts = []
    for i in range(lugs):
        a = 2 * math.pi * i / lugs + math.pi / lugs
        p = (cx + 2.3 * math.cos(a), cy + 2.3 * math.sin(a), hub_z + s * 0.6)
        P.append((cyl((p[0], p[1], hub_z), ax, 0.55, 1.1), m.steel, None))
        nuts.append((p[0], p[1], hub_z + s * 1.0))
    return P, nuts

# ---------------------------------------------------------------- extras


def fuzzy_dice(m, hdr_pt, zc):
    x, y, z = hdr_pt
    mc = np.array([x + 1.0, y - 4.0, z])
    P = [(tube([(x, y + 0.2, z), (x + 0.6, y - 2.6, z)], 0.45, smooth=False), m.dark, None),
         (rbox(mc + (-0.7, -1.6, -5.0), mc + (0.7, 1.6, 5.0), 0.7), m.dark, None),
         (box(mc + (0.72, -1.2, -4.5), mc + (0.78, 1.2, 4.5)), m.glass, None)]
    def die(cen, size, ang):
        h = size / 2
        t = rbox((-h, -h, -h), (h, h, h), size * 0.22)
        def uv(P_, N_, cen=np.asarray(cen), ang=ang):
            L = (P_ - cen) @ rot('y', ang)
            ax_ = np.argmax(np.abs(N_ @ rot('y', ang)), axis=1)
            U = np.zeros((len(P_), 2))
            for a in range(3):
                o = [i for i in range(3) if i != a]; mm = ax_ == a
                U[mm] = (L[mm][:, o] + h) / size
            return U
        return xf(t, rot('y', ang), cen), uv
    for dz, drop, ang in ((-1.6, 8.5, 0.4), (1.8, 10.5, -0.3)):
        top = mc + (0.0, -1.6, dz)
        cen = top + (0.0, -drop, 0.0)
        P.append((tube([top, cen + (0, 2.6, 0)], 0.15, smooth=False, segs=6), m.wire, None))
        t_, uv = die(tuple(cen), 4.6, ang)
        P.append((t_, m.dice, uv))
    return P


def cb_antenna(m, x, y, z, length=56.0):
    P = [(cyl((x, y - 0.3, z), (0, 1, 0), 1.9, 1.5, fillet=0.5), m.black, None),
         (cyl((x, y + 1.2, z), (0, 1, 0), 0.9, 1.4), m.chrome, None)]
    coil = [(x + 0.85 * math.cos(t), y + 2.6 + t * 0.12, z + 0.85 * math.sin(t)) for t in np.linspace(0, 8 * 2 * math.pi, 160)]
    P.append((tube(coil, 0.22, smooth=False, segs=6), m.chrome, None))
    P.append((cyl((x, y + 8.6, z), (0, 1, 0), 0.32, length, r2=0.18), m.chrome, None))
    P.append((sphere((x, y + 8.8 + length, z), 0.75), m.red, None))
    return P, [(x + 1.6, y + 1.0, z)]


def roof_rack(m, c, roof, xa, xb, zc, dz, cross=3):
    P, feet = [], []
    for s in (-1, 1):
        zz = zc + s * dz
        ys = [c.top_y(x, zz, names=[roof]) for x in (xa, xb)]
        ry = max(ys) + 4.2
        P.append((tube([(xa - 4, ry - 1.0, zz), (xa, ry, zz), (xb, ry, zz), (xb + 4, ry - 1.0, zz)], 0.9, segs=12), m.black, None))
        for x, yy in zip((xa, xb), ys):
            P.append((rbox((x - 2.2, yy - 0.3, zz - 1.8), (x + 2.2, ry, zz + 1.8), 0.8), m.black, None))
            feet.append((x, yy, zz))
    for x in np.linspace(xa + (xb - xa) * 0.15, xb - (xb - xa) * 0.15, cross):
        y = max(max(c.top_y(xa, zc + s * dz, names=[roof]), c.top_y(xb, zc + s * dz, names=[roof])) for s in (-1, 1)) + 4.2
        P.append((rbox((x - 1.2, y - 0.7, zc - dz - 0.5), (x + 1.2, y + 0.9, zc + dz + 0.5), 0.5), m.black, None))
    bolts = [(x + 1.2, yy + 3.0, zz - 1.9 if zz < zc else zz + 1.9) for x, yy, zz in feet]
    return P, bolts


def tow_hitch(m, xr, hy1, zc, half, ball_x):
    """Cross bar at x xr..xr+5 hanging from a frame/floor bottom at hy1, receiver to ball_x."""
    P = [(rbox((xr, hy1 - 3.0, zc - half - 2), (xr + 5, hy1, zc + half + 2), 0.6), m.black, None)]
    for s in (-1, 1):
        zz = zc + s * half
        P.append((rbox((xr - 1.5, hy1 - 0.8, zz - 3.0), (xr + 6.5, hy1, zz + 3.0), 0.4), m.black, None))
    P.append((rbox((xr + 2.5, hy1 - 6.5, zc - 2.2), (ball_x - 3.0, hy1 - 2.5, zc + 2.2), 0.6), m.black, None))
    P.append((rbox((ball_x - 5.0, hy1 - 7.2, zc - 1.6), (ball_x + 1.0, hy1 - 4.8, zc + 1.6), 0.4), m.chrome, None))
    P.append((cyl((ball_x, hy1 - 4.8, zc), (0, 1, 0), 0.9, 2.2), m.chrome, None))
    P.append((sphere((ball_x, hy1 - 0.6, zc), 2.3), m.chrome, None))
    P.append((cyl((ball_x - 9.0, hy1 - 4.5, zc + 2.2), (0, 0, 1), 0.8, 1.6), m.steel, None))
    bolts = [(x, hy1 - 3.6, zc + s * half) for s in (-1, 1) for x in (xr + 1.0, xr + 4.0)]
    return P, bolts


def nitrous_bottle(m, base, axis_len=20.0, r=3.6, axis=(1, 0, 0)):
    """Blue bottle lying along axis in two brackets, valve and gauge at the end. base = bottle bottom center."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    b = np.asarray(base, float)
    prof = [(0, 0), (r * 0.8, 0), (r, r * 0.25), (r, axis_len - r), (r * 0.7, axis_len - r * 0.3), (1.0, axis_len), (0, axis_len)]
    P = [(lathe(prof, tuple(b), tuple(a), 24), m.nblue, None),
         (cyl(tuple(b + a * axis_len), tuple(a), 0.9, 2.2), m.chrome, None),
         (cyl(tuple(b + a * (axis_len + 2.2)), tuple(a), 1.4, 1.2, fillet=0.3), m.red, None)]
    bolts = []
    for t in (0.25, 0.7):
        p = b + a * axis_len * t
        P.append((torus(tuple(p), tuple(a), r + 0.3, 0.45, segs=24, rsegs=6), m.steel, None))
        P.append((rbox(p + (-1.2, -r - 1.2, -r - 0.6), p + (1.2, -r + 0.2, r + 0.6), 0.3), m.steel, None))
        bolts.append(tuple(p + (0, -r - 0.6, r + 1.6)))
    return P, bolts


def nitrous_lines(m, pts):
    return [(tube(pts, 0.45, segs=8), m.redcable, None)]


def roll_bar(m, x, y0s, y1, zc, half):
    """Hoop over the bed front: two legs on the bed rails (heights y0s per side) and a top bar."""
    P = []
    pts = [(x, y0s[0], zc - half), (x, y1 - 4.0, zc - half), (x, y1, zc - half + 4.0), (x, y1, zc + half - 4.0), (x, y1 - 4.0, zc + half), (x, y0s[1], zc + half)]
    P.append((tube(pts, 1.6, segs=14, per=6), m.black, None))
    for s, y0 in zip((-1, 1), y0s):
        P.append((rbox((x - 3.0, y0 - 0.4, zc + s * half - 3.0), (x + 3.0, y0 + 0.6, zc + s * half + 3.0), 0.3), m.black, None))
    # diagonal brace
    P.append((tube([(x, y0s[1] + 2.0, zc + half - 1.0), (x, y1 - 2.0, zc - half + 6.0)], 1.2, smooth=False), m.black, None))
    bolts = [(x + sx * 2.0, y0 + 0.9, zc + s * half + sz * 2.0) for s, y0 in zip((-1, 1), y0s) for sx, sz in ((-1, -1), (1, 1))]
    return P, bolts


def light_bar(m, x, y, zc, half, lamps=4, facing=-1):
    """Black housing with round lamps facing -x (forward), on two feet at y (top of whatever it sits on)."""
    P = []
    for s in (-1, 1):
        P.append((rbox((x - 2.0, y - 0.3, zc + s * (half - 4) - 1.5), (x + 2.0, y + 3.0, zc + s * (half - 4) + 1.5), 0.4), m.black, None))
    P.append((rbox((x - 3.0, y + 3.0, zc - half), (x + 3.0, y + 8.0, zc + half), 1.2), m.black, None))
    for i in range(lamps):
        z = zc - half + (i + 0.5) * 2 * half / lamps
        ctr = (x + facing * 3.0, y + 5.5, z)
        P.append((cyl(ctr, (facing, 0, 0), 2.2, 0.8, fillet=0.3), m.chrome, None))
        P.append((cyl((ctr[0] + facing * 0.6, ctr[1], ctr[2]), (facing, 0, 0), 1.8, 0.5, fillet=0.2), m.lamp, None))
    bolts = [(x, y + 3.6, zc + s * (half - 4)) for s in (-1, 1)]
    return P, bolts


def lift_shocks(m, top_pts, bot_pts, axle_pts, block_h=4.0):
    """Lift kit for a leaf-sprung rear axle: longer yellow shocks (top to bottom mounts) and lift blocks with
    U-bolts on the axle. top_pts/bot_pts: per side shock ends; axle_pts: per side (x, y top of axle, z)."""
    P, bolts = [], []
    for t, b in zip(top_pts, bot_pts):
        t = np.asarray(t, float); b = np.asarray(b, float)
        d = t - b; L = np.linalg.norm(d); a = d / L
        P.append((cyl(tuple(b), tuple(a), 1.9, L * 0.62, fillet=0.4), m.yellow, None))       # body
        P.append((cyl(tuple(b + a * L * 0.55), tuple(a), 0.9, L * 0.45), m.chrome, None))  # rod
        P.append((torus(tuple(t), (0, 0, 1), 1.4, 0.6, segs=16, rsegs=6), m.rubber, None))
        P.append((torus(tuple(b), (0, 0, 1), 1.4, 0.6, segs=16, rsegs=6), m.rubber, None))
        bolts.append(tuple(b + np.array([0, 0, 0])))
    for x, y, z in axle_pts:
        P.append((rbox((x - 3.0, y, z - 2.6), (x + 3.0, y + block_h, z + 2.6), 0.4), m.dark, None))
        for dz in (-2.9, 2.9):
            P.append((tube([(x - 2.2, y - 3.0, z + dz), (x - 2.2, y + block_h + 1.0, z + dz), (x + 2.2, y + block_h + 1.0, z + dz), (x + 2.2, y - 3.0, z + dz)], 0.35, smooth=False), m.steel, None))
    return P, bolts


def wheel_hub(cm, node, s):
    """(cx, cy, z of the wheel's disc face + 0.5 inboard): where the brake's outer face goes. s = -1 left, +1 right."""
    lo, hi = cm.box(node)
    cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    zfar = lo[2] - 10 if s < 0 else hi[2] + 10
    h = cm.ray((cx, cy + 4.0, zfar), (0, 0, -s), names=[node])
    zd = float(h[1][2]) if h else (lo[2] + hi[2]) / 2
    return cx, cy, zd - s * 0.5

# ---------------------------------------------------------------- batch 3 (F350, Indycar, Bronco, Checker, Doom Buggy,
# Econoline, Escort, Fairmont, Santa's sleigh): builders for inline and flat engines, lamps that follow the body,
# parts laid over a car's own art, and the sleigh's themed parts. The batch 2 builders above stay as they were, so the
# five earlier kits come out the same.


def surface_lamp(m, c, names, from_x, y0, y1, z0, z1, lens, out=0.35, depth=0.9, steps=(5, 9), bezel=True, uv_scale=None):
    """A lamp lens that follows the body: the (y, z) rectangle is cast along x from from_x onto the named nodes, lifted
    `out` off the surface and `depth` thick, with a chrome bezel tube round its edge. from_x < 0: a front lamp."""
    sx = -1.0 if from_x < 0 else 1.0     # outward along x
    ys = np.linspace(y0, y1, steps[0]); zs = np.linspace(z0, z1, steps[1])
    G = np.zeros((len(ys), len(zs), 3))
    for i, y in enumerate(ys):
        for j, z in enumerate(zs):
            x = c.hit_x(y, z, from_x, names=names)
            G[i, j] = (x + sx * out if x is not None else np.nan, y, z)
    if np.isnan(G).any():   # fill misses from the row/column mean
        G[..., 0] = np.where(np.isnan(G[..., 0]), np.nanmean(G[..., 0]), G[..., 0])
    F = G.copy(); F[..., 0] += sx * depth
    face = grid_tris(F, flip=sx > 0)
    back = grid_tris(G, flip=sx < 0)
    ring_b = np.concatenate([G[0, :], G[1:, -1], G[-1, ::-1][1:], G[::-1, 0][1:]])
    ring_f = np.concatenate([F[0, :], F[1:, -1], F[-1, ::-1][1:], F[::-1, 0][1:]])
    side = grid_tris(np.stack([ring_b, ring_f]), flip=sx > 0)
    w, h = (z1 - z0), (y1 - y0)
    uv = uv_scale or (lambda P_, N_: np.column_stack([(P_[:, 2] - z0) / w, (P_[:, 1] - y0) / h]))
    P = [(clean(np.concatenate([face, side, back])), lens, uv)]
    if bezel:
        rb = ring_f.copy(); rb[:, 0] -= sx * depth * 0.4
        P.append((tube([tuple(p) for p in rb], 0.45, segs=8, smooth=False, caps=False), m.chrome, None))
    return P


def plug_wires_inline(m, dist_top, plugs, cap=False, r_cap=2.6):
    """Wires from the distributor cap (top center dist_top) to plugs [(point on the head, outward axis)], arching over
    the head. cap=True draws a cap (cars whose distributor is under something)."""
    dcx, dtop, dcz = dist_top
    P = []
    if cap:
        P.append((lathe([(0, -3.0), (r_cap, -3.0), (r_cap + 0.3, -1.6), (r_cap, 0.2), (1.2, 0.8), (0, 0.9)], (dcx, dtop, dcz), (0, 1, 0), 18), m.black, None))
    n = len(plugs)
    for i, (pt, ax) in enumerate(plugs):
        ax = np.asarray(ax, float); ax /= np.linalg.norm(ax)
        b0 = np.asarray(pt, float); b1 = b0 + ax * 3.2
        P.append((cyl(tuple(b0), tuple(ax), 0.95, 3.2, fillet=0.3), m.wire, None))
        th = 2 * math.pi * (i + 0.5) / n
        p0 = (dcx + 1.8 * math.cos(th), dtop - 0.2, dcz + 1.8 * math.sin(th))
        top = max(dtop, b1[1]) + 2.0 + 0.3 * i
        mid = ((p0[0] + b1[0]) / 2, top, (p0[2] + b1[2]) / 2)
        P.append((tube([p0, (p0[0], dtop + 1.5, p0[2]), mid, tuple(b1 + ax * 1.6 + np.array([0, 1.0, 0])), tuple(b1 - ax * 0.2)], 0.42, segs=8), m.wire, None))
    return P


def headers_ports(m, ports, axis, coll, exit_pts, r=1.2, flange=(5.0, 4.6)):
    """Tube headers for an inline or flat engine: a flange and a primary from each port (points on the head face, axis =
    outward) into one collector at coll, then the pipe along exit_pts. Returns pieces, bolts (one per port), outlet."""
    a = np.asarray(axis, float); a /= np.linalg.norm(a)
    P, bolts = [], []
    k = int(np.argmax(np.abs(a)))
    for p in ports:
        p = np.asarray(p, float)
        size = [flange[0], flange[1], flange[0]]; size[k] = 1.0
        P.append((obox(p + a * 0.5, tuple(size), np.eye(3), 0.3), m.steel, None))
        p1 = p + a * 3.5
        mid = (p1 + np.asarray(coll, float)) / 2 + a * 2.0
        P.append((tube([tuple(p), tuple(p1), tuple(mid), tuple(coll)], r, segs=12), m.chrome, None))
        side = np.array([0.0, 1.0, 0.0]) if k != 1 else np.array([1.0, 0.0, 0.0])
        bolts.append(tuple(p + a * 1.1 + side * (flange[1] / 2 - 0.6)))
    pts = [tuple(coll)] + [tuple(q) for q in exit_pts]
    P.append((tube(pts, r * 1.8, segs=14), m.chrome, None))
    e = np.asarray(exit_pts[-1], float); d = e - np.asarray(pts[-2], float); d /= np.linalg.norm(d)
    P.append((cyl(tuple(e), tuple(d), r * 2.3, 1.0, fillet=0.2), m.steel, None))
    return P, bolts, tuple(e)


def shell_over(m, c, node, mat, d=0.5, keep=None, uv=1 / 14.0):
    """A copy of (part of) a car node pushed out by d, both faces: a bumper or trim laid over the car's own art.
    keep(centers) -> bool mask picks the triangles."""
    T = c.cm.nodes[node]
    if keep is not None: T = T[keep(T.mean(1))]
    S = offset_shell(T, d)
    return [(np.concatenate([S, S[:, ::-1]]), mat, uv)]


def turbo(m, ctr, r=4.2, outlet=None, inlet=None):
    """A turbocharger: compressor and turbine snails either side of a center section along z, intake trumpet, pipes."""
    x, y, z = ctr
    P = [(cyl((x, y, z - 2.0), (0, 0, 1), r * 0.45, 4.0, fillet=0.4), m.steel, None),
         (lathe([(0, -2.2), (r, -2.2), (r * 1.12, -1.0), (r * 1.12, 1.0), (r, 2.2), (0, 2.2)], (x, y, z - 4.4), (0, 0, 1), 26), m.alu, None),
         (lathe([(0, -2.2), (r * 0.95, -2.2), (r * 1.05, -1.0), (r * 1.05, 1.0), (r * 0.95, 2.2), (0, 2.2)], (x, y, z + 4.4), (0, 0, 1), 26), m.iron, None),
         (cyl((x, y, z - 6.6), (0, 0, -1), r * 0.55, 2.4, fillet=0.3, r2=r * 0.7), m.alu, None)]
    if outlet: P.append((tube([(x, y + r, z - 4.4)] + list(outlet), 1.4), m.alu, None))
    if inlet: P.append((tube([(x, y - r * 0.8, z + 4.4)] + list(inlet), 1.6), m.iron, None))
    return P


def hub_link(m, cm, hub, node, r=1.3, inboard=None):
    """A short steel arm from a hub point to the nearest corner of a chassis node (the brake's backing plate bracket),
    so a brake on a car whose axle art stops short still sits on something."""
    C = cm.nodes[node].reshape(-1, 3)
    h = np.asarray(hub, float)
    if inboard is not None:   # only corners inboard of the hub (s = -1 left: larger z)
        C = C[(C[:, 2] - h[2]) * -inboard > 0] if len(C[(C[:, 2] - h[2]) * -inboard > 0]) else C
    q = C[np.argmin(np.linalg.norm(C - h, axis=1))]
    e = q + (q - h) / max(np.linalg.norm(q - h), 1e-6) * 0.6
    return [(tube([tuple(h), tuple(e)], r, segs=10, smooth=False), m.iron, None)]


def bench_on(m, z0, z1, floor_y, xa, xb, base_z, base_h=9.0, back_h=24.0, rake=-0.28):
    """A bench (as bench()) whose base is only base_z = (z0, z1) wide: for a floor that drops away at the sides."""
    P = bench(m, z0, z1, floor_y, xa, xb, base_h, back_h, rake)
    P[0] = (rbox((xa + 2, floor_y, base_z[0]), (xb, floor_y + base_h + 0.5, base_z[1]), 2.0), m.dark, None)
    return P
