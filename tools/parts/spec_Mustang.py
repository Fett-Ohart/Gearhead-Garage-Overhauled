"""Parts kit of the 1967 Ford Mustang (folder Mustang), approved list (owner, 2026-12-12):
A stock systems hidden behind existing parts, B aftermarket upgrades swapping with a stock part, C the nitrous kit
from the car's own unused meshes, E universal extras. Built by make_kit.py; coordinates are car space of the
Enhanced remodel (x front negative, y up, z right negative: the driver sits on +z; 64 units = 1 m)."""
import math
import numpy as np
from kitlib import (box, rbox, cyl, lathe, round_profile, torus, sphere, tube, sweep, extrude, rounded_rect,
                    xf, rot, mirror_z, obox, offset_shell, frame)

# camera overrides for tools/parts/shots.py (look = x, y, z, distance; camera = drag dx, dy; tab 0 COMPLETE .. 3)
_INTERIOR = '-113,-112,-111,-101,-102'
SHOTS = {
    63: {'look': (-112, -6, -18, 60), 'camera': '200,40,0'},
    62: {'look': (-112, -14, -10, 55), 'camera': '300,10,0', 'parts': '+62,-60,-10'},
    73: {'look': (132, 6, 38, 90), 'camera': '-40,60,0', 'tab': 0, 'parts': '+73,-110'},
    74: {'look': (20, 0, 20, 230), 'camera': '450,60,0', 'tab': 1, 'parts': '+73,+74'},
    164: {'look': (20, 0, -30, 110), 'camera': '60,60,0', 'parts': '+164,' + _INTERIOR},
    165: {'look': (70, 0, -4, 110), 'camera': '60,60,0', 'parts': '+165,' + _INTERIOR},
    166: {'look': (-5, 8, 25, 70), 'camera': '40,40,0', 'parts': '+166,' + _INTERIOR},
    172: {'look': (20, 0, -30, 110), 'camera': '60,60,0', 'parts': '+172,' + _INTERIOR},
    180: {'look': (-1, 36, -4, 75), 'camera': '430,-32,0', 'parts': '+180,-113'},
    170: {'look': (-90, 20, -4, 110), 'camera': '230,50,0'},
    171: {'look': (160, 30, -4, 150), 'camera': '-40,45,0'},
    181: {'look': (140, 40, 30, 150), 'camera': '-90,25,0'},
    182: {'look': (50, 50, -4, 190), 'camera': '40,70,0'},
    1072: {'look': (0, -24, -60, 170), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (175, -12, -4, 110), 'camera': '-30,10,0', 'tab': 0},
    1064: {'look': (140, -14, -4, 150), 'camera': '-60,25,0', 'tab': 3},
    72: {'look': (-80, -12, -4, 150), 'camera': '97,40,0', 'tab': 1},
    173: {'look': (-130, -6, -4, 140), 'camera': '220,25,0'},
    174: {'look': (172, 0, -4, 140), 'camera': '-30,25,0'},
    162: {'look': (-130, -6, -4, 140), 'camera': '220,25,0'},
    163: {'look': (172, 0, -4, 140), 'camera': '-30,25,0'},
    160: {'look': (-130, 0, -4, 150), 'camera': '254,20,0'},
    161: {'look': (172, 8, -4, 150), 'camera': '-60,20,0'},
}

# official ids on the Mustang
BLOCK, CARB, FILTER, PFILTER, FAN, DIST, INTAKE = 1, 6, 8, 13, 10, 12, 9
FWIN, BWIN, HOOD, TRUNK, LDOOR, RDOOR, ROOF, PHOOD, FWINT = 101, 102, 109, 110, 113, 112, 111, 114, 118
FLW, FRW, BLW, BRW, LEXH, REXH = 1002, 1001, 1004, 1003, 1008, 1009

# kit mutex bits (the Mustang uses bits 0-9)
MX_RAD, MX_CARB, MX_EXH, MX_BLB, MX_BRB, MX_SEAT, MX_FBUMP, MX_RBUMP, MX_EXH2 = (1 << b for b in range(10, 19))
# the two stock exhausts get one bit each (they must not clash with each other); the headers take both


def build(k, c):
    cm = c.cm
    T = c.tex
    # ---------------------------------------------------------------- reference points
    def wbox(n):
        lo, hi = cm.box(n); return lo, hi
    fl, fr, bl, br = (wbox(n) for n in ('^flwheel', '^frwheel', '^blwheel', '^brwheel'))
    zcF = (fl[0][2] + fr[1][2]) / 2; zcR = (bl[0][2] + br[1][2]) / 2
    zc = zcF
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    def mz(t, z0=zc): return mirror_z(t, z0)
    def mpt(p, z0=zc): return (p[0], p[1], 2 * z0 - p[2])

    # ---------------------------------------------------------------- materials (the Mustang's own palette)
    ENG = (0.533, 0.616, 0.431); ENG_DARK = (0.255, 0.326, 0.235)
    rubber = k.material('Rubber', (0.10, 0.10, 0.10), rubber=True)
    wire = k.material('Rubber', (0.13, 0.12, 0.12), rubber=True)
    silicone = k.material('Rubber', (0.12, 0.30, 0.72), rubber=True)
    redcable = k.material('Rubber', (0.62, 0.09, 0.07), rubber=True)
    chrome = k.material('Chrome', (1, 1, 1), tex=T['chrome'], env=True)
    steel = k.material('Steel', (0.56, 0.57, 0.59))
    dark = k.material('Dark', (0.17, 0.18, 0.19))
    black = k.material('Black', (0.07, 0.07, 0.08))
    iron = k.material('Iron', (1, 1, 1), tex=T['cast_iron'])
    eng = k.material('Engine', ENG)
    eng_dark = k.material('EngineDark', ENG_DARK)
    alu = k.material('Alu', (0.78, 0.80, 0.82))
    red = k.material('Red', (0.74, 0.09, 0.07))
    brass = k.material('Brass', (0.78, 0.62, 0.25))
    radcore = k.material('RadCore', (1, 1, 1), tex=T['radiator_core'])
    alucore = k.material('AluCore', (1, 1, 1), tex=T['alu_core'])
    batt = k.material('Battery', (1, 1, 1), tex=T['battery_label'])
    vinyl = k.material('Vinyl', (1, 1, 1), tex=T['vinyl'])
    cloth = k.material('Cloth', (1, 1, 1), tex=T['houndstooth'])
    hlens = k.material('HeadLens', (1, 1, 1), tex=T['headlight_lens'])
    tlens = k.material('TailLens', (1, 1, 1), tex=T['tail_lens'])
    dicem = k.material('Dice', (1, 1, 1), tex=T['dice'])
    perf = k.material('Perforated', (1, 1, 1), tex=T['perforated'])
    glass = k.material('Glass', (0.75, 0.82, 0.86))
    nblue = k.material('NitrousBlue', (0.05, 0.29, 0.58))
    paint = k.material('MultiMatPaint', (1.0, 0.99, 0.17), paint=True)

    def planar_uv(axis_u, axis_v, origin, size):
        """UV mapping one texture over a rectangle (labels, lenses)."""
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

    # ================================================================ A: stock systems
    # ---- Radiator (behind the cooling fan, on the core support), hoses to the water pump and intake
    rx0, rx1 = -129.6, -126.0
    rz0, rz1 = zc - 27.5, zc + 27.0
    floor = max(c.top_y(x, z, names=['$03']) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0 = floor + 3.4; ry1 = 7.0
    def radiator(core_mat, tank_mat, hose_mat, thick=0.0):
        P = []
        P.append((box((rx0 - thick, ry0, rz0), (rx1, ry1, rz1)), core_mat, lambda P_, N_: np.column_stack([P_[:, 2] / 6, P_[:, 1] / 6])))
        P.append((rbox((rx0 - 1 - thick, ry1, rz0 - 0.5), (rx1 + 1, ry1 + 3.2, rz1 + 0.5), 1.0), tank_mat, None))
        P.append((rbox((rx0 - 1 - thick, floor, rz0 - 0.5), (rx1 + 1, ry0, rz1 + 0.5), 1.0), tank_mat, None))
        for z in (rz0 - 2.2, rz1 + 0.2):  # side brackets
            P.append((rbox((rx0 - 0.6 - thick, floor + 1, z), (rx1 + 0.6, ry1 + 2.2, z + 2.0), 0.5), dark, None))
        P.append((cyl((rx0 + 1.6, ry1 + 3.2, zc + 14), (0, 1, 0), 1.7, 1.4, fillet=0.4), steel, None))   # cap
        # hoses: top tank -> thermostat on the intake front; bottom tank -> water pump inlet
        P.append((tube([(rx1 + 0.5, ry1 + 1.4, zc + 9), (-121, ry1 + 2.4, zc + 9), (-114.5, 5.5, zc + 6.5), (-109.0, 4.0, zc + 5.0)], 1.5), hose_mat, None))
        P.append((tube([(rx1 + 0.5, ry0 - 1.6, zc - 20), (wp_x - 6.0, ry0 - 1.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)], 1.5), hose_mat, None))
        return P
    wp_z = zb - 11.5; wp_y = -6.0
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    k.mesh('#radiator', radiator(radcore, eng_dark, rubber))
    c.mount('#radiator', '$03', '#intake')
    rad_bolts = [(rx1 - 1.8, ry1 + 2.6, rz0 - 1.2), (rx1 - 1.8, ry1 + 2.6, rz1 + 1.2),
                 (rx1 - 1.8, floor + 1.6, rz0 - 1.2), (rx1 - 1.8, floor + 1.6, rz1 + 1.2)]
    rad_bolts = [(x, y, z) for x, y, z in rad_bolts]

    # ---- Water pump (block front, low left, beside the fan; fan and radiator come off first)
    wp = [(lathe([(0, 0), (5.2, 0), (5.2, 1.0), (4.2, 1.6), (3.6, 4.2), (2.2, 6.0), (0, 6.2)], (wp_x, wp_y, wp_z), (-1, 0, 0), 22), iron, None),
          (cyl((wp_x - 5.6, wp_y, wp_z), (-1, 0, 0), 4.4, 1.0, fillet=0.3), steel, None),            # pulley
          (cyl((wp_x - 2.5, wp_y - 3.0, wp_z), (-0.4, -1, 0), 1.3, 2.0), iron, None)]                  # inlet neck
    k.mesh('#waterpump', wp)
    c.mount('#waterpump', '#block')
    wp_bolts = [(wp_x - 1.4, wp_y + 4.2 * math.cos(a), wp_z + 4.2 * math.sin(a)) for a in (0.6, 2.2, 3.8, 5.4)]

    # ---- Battery (front left corner of the bay, on a tray; clamp with 2 J-bolts)
    bx0, bx1, bz0, bz1 = -129.0, -113.0, zc - 41.5, zc - 29.5
    tray_y = max(c.top_y(x, z, names=['$03']) for x in (bx0 + 1, (bx0 + bx1) / 2, bx1 - 1) for z in (bz0 + 1, bz1 - 1))
    by0 = tray_y + 0.8; by1 = by0 + 12.0
    bat = [(rbox((bx0 - 0.8, tray_y, bz0 - 0.8), (bx1 + 0.8, by0, bz1 + 0.8), 0.3), dark, None),
           (rbox((bx0, by0, bz0), (bx1, by1, bz1), 0.7), batt, planar_uv(0, 1, (bx0, by0, 0), (bx1 - bx0, by1 - by0))),
           (rbox((bx0 + 0.6, by1 - 0.2, bz0 + 0.6), (bx1 - 0.6, by1 + 0.6, bz1 - 0.6), 0.4), black, None)]
    for x, m in ((bx0 + 3.0, red), (bx1 - 3.0, black)):
        bat.append((cyl((x, by1 + 0.6, (bz0 + bz1) / 2), (0, 1, 0), 1.1, 1.4, fillet=0.3), m, None))
    xm = (bx0 + bx1) / 2
    bat.append((rbox((xm - 1.2, by1 + 0.6, bz0 - 1.2), (xm + 1.2, by1 + 1.6, bz1 + 1.2), 0.4), dark, None))   # clamp bar
    for z in (bz0 - 1.0, bz1 + 1.0):
        bat.append((tube([(xm, by1 + 1.2, z), (xm, tray_y + 0.4, z)], 0.35, smooth=False), steel, None))       # J-bolts
    # cables: + to the starter side (down past the block), - to the inner fender
    bat.append((tube([(bx0 + 3.0, by1 + 1.8, (bz0 + bz1) / 2), (bx0 + 3.0, by1 + 3.0, bz1 + 2), (-110, by1 - 2, zc - 24.0),
                      (-108.0, -14.0, zc - 23.6)], 0.8), redcable, None))
    bat.append((tube([(bx1 - 3.0, by1 + 1.8, (bz0 + bz1) / 2), (bx1 - 3.5, by1 + 3.0, bz0 - 1.5), (bx1 - 5, by1 - 2, zc - 44.6),
                      (bx1 - 6, by0, zc - 46.0)], 0.8), rubber, None))
    k.mesh('#battery', bat)
    c.mount('#battery', '$03')
    bat_bolts = [(xm, by1 + 2.0, bz0 - 1.0), (xm, by1 + 2.0, bz1 + 1.0)]

    # ---- Fuel pump (front of the block, low left under the water pump, like the Ford V8's; line up to the carb)
    fpy, fpz = -15.5, zb - 7.5
    fpx = c.hit_x(fpy + 1.5, fpz, -220, names=['#block'])
    fp = [(lathe([(0, 0), (3.2, 0), (3.2, 0.8), (2.5, 1.4), (3.0, 2.6), (3.0, 3.4), (2.0, 4.6), (0, 4.8)], (fpx - 1.0, fpy, fpz), (-1, 0, 0), 20), iron, None),
          (rbox((fpx - 1.1, fpy - 3.4, fpz - 3.4), (fpx + 0.2, fpy + 3.4, fpz + 3.4), 0.4), iron, None),   # flange on the block
          (cyl((fpx - 3.5, fpy + 2.6, fpz + 2.6), (0, 1, 0), 0.6, 1.6), steel, None)]
    fp.append((tube([(fpx - 3.5, fpy + 3.8, fpz + 2.6), (fpx - 3.6, fpy + 9.0, fpz + 2.9), (fpx - 3.0, 2.0, fpz + 2.9),
                     (-104.0, 9.6, zc - 7.2), (-95.0, 9.6, zc - 6.4), (clo_carb_x := -91.2, 9.2, zc - 5.0)], 0.6), rubber, None))
    k.mesh('#fuelpump', fp)
    c.mount('#fuelpump', '#block')
    fp_bolts = [(fpx - 1.6, fpy - 2.6, fpz - 2.6), (fpx - 1.6, fpy + 2.6, fpz + 2.6)]

    # ---- Spark plug wires (distributor cap to 8 plugs on the heads; clip on, no bolts)
    dlo, dhi = cm.box('#dist'); dcx, dcz, dtop = (dlo[0] + dhi[0]) / 2, (dlo[2] + dhi[2]) / 2, dhi[1]
    plug_x = [-102.0, -94.0, -86.0, -78.0]
    def head_z(x, y, s):
        h = cm.ray((x, y, -90 if s < 0 else 90), (0, 0, 1 if s < 0 else -1), names=['#block'])
        return h[1][2]
    wires = []
    for s in (-1, 1):
        zr = zb + s * 16.0                                  # along the valve cover's outer top edge
        for i, x in enumerate(plug_x):
            pz = head_z(x, -1.0, s)
            boot_ax = np.array([0.0, 0.55, s * 1.0]); boot_ax /= np.linalg.norm(boot_ax)
            boot0 = np.array([x, -1.0, pz + s * 0.1])
            boot1 = boot0 + boot_ax * 3.2
            wires.append((cyl(tuple(boot0), tuple(boot_ax), 0.95, 3.2, fillet=0.3), wire, None))     # plug boot
            th = math.pi / 2 * s + (i - 1.5) * 0.45
            p0 = (dcx + 2.0 * math.cos(th), dtop - 0.2, dcz + 2.0 * math.sin(th))
            ytop = c.top_y(x + 1.0, zr, names=['#block'])
            ytop0 = c.top_y(-101.0, zr, names=['#block'])
            pts = [p0, (dcx + 2.4 * math.cos(th), dtop - 2.0, dcz + 3.2 * math.sin(th)),
                   (-101.0 + i * 0.5, ytop0 + 0.9 + i * 0.25, zr + s * 0.6 * i),
                   (x + 1.5, ytop + 0.9 + i * 0.1, zr + s * 0.6 * i),
                   tuple(boot1 + boot_ax * 1.4 + np.array([0, 0.6, 0])), tuple(boot1 - boot_ax * 0.2)]
            wires.append((tube(pts, 0.42, segs=8), wire, None))
    k.mesh('#plugwires', wires)
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades
    # ---- Performance radiator: aluminium core, polished tanks, blue silicone hoses (swaps with the radiator)
    k.mesh('#pradiator', radiator(alucore, alu, silicone, thick=1.2))
    c.mount('#pradiator', '$03', '#intake')

    # ---- 4-barrel carb (swaps with the carb; the air filters sit on it like on the stock one)
    clo, chi = cm.box('#carb')
    cx0, cx1, cz0, cz1, cy0 = clo[0] - 1.0, chi[0] + 1.0, clo[2] - 1.0, chi[2] + 1.0, clo[1]
    cy1 = chi[1]   # same top: the air filter sits there
    carb = [(rbox((cx0, cy0, cz0), (cx1, cy0 + 1.0, cz1), 0.3), alu, None),                       # base plate
            (rbox((cx0 + 1.0, cy0 + 1.0, cz0 + 1.0), (cx1 - 1.0, cy1 - 0.6, cz1 - 1.0), 0.8), alu, None),
            (rbox((cx0 - 0.8, cy0 + 1.2, cz0 + 2.0), (cx0 + 1.6, cy1 - 1.2, cz1 - 2.0), 0.6), alu, None),   # float bowls
            (rbox((cx1 - 1.6, cy0 + 1.2, cz0 + 2.0), (cx1 + 0.8, cy1 - 1.2, cz1 - 2.0), 0.6), alu, None)]
    cxm, czm = (cx0 + cx1) / 2, (cz0 + cz1) / 2
    for dx in (-3.2, 3.2):
        for dz in (-2.6, 2.6):
            carb.append((lathe([(1.4, cy1 - 0.6), (1.6, cy1 - 0.2), (1.9, cy1), (0.0, cy1)], (cxm + dx, 0, czm + dz), (0, 1, 0), 16), dark, None))
    carb.append((tube([(cx1 + 0.8, cy0 + 2.5, czm - 3), (cx1 + 1.8, cy0 + 2.5, czm), (cx1 + 0.8, cy0 + 2.5, czm + 3)], 0.3), steel, None))  # linkage
    k.mesh('#carb4', carb)
    c.mount('#carb4', '#intake')
    carb_bolts = [(cx0 + 0.7, cy0 + 1.4, cz0 + 0.7), (cx1 - 0.7, cy0 + 1.4, cz0 + 0.7), (cx0 + 0.7, cy0 + 1.4, cz1 - 0.7), (cx1 - 0.7, cy0 + 1.4, cz1 - 0.7)]

    # ---- Headers: 4 primaries a side from the exhaust ports, collector out behind the front wheel
    hdr = []
    hdr_ends = {}
    hdr_bolts = []
    for s in (-1, 1):
        coll = (-66.0, -22.0, zb + s * 32.0)
        exit_ = (-46.0, -27.5, (zc - 49.0) if s < 0 else (2 * zc + 49.0 - zc * 1.0 + zc - zc))
        exit_ = (-46.0, -27.5, zc + s * 47.0)
        for i, x in enumerate(plug_x):
            pz = head_z(x, -6.0, s)
            port = (x + 1.5, -6.0, pz)
            hdr.append((rbox((x - 1.5, -8.6, pz + (s * 0.2 if s < 0 else -1.0)), (x + 4.5, -3.4, pz + (1.0 if s > 0 else -0.2) * 1), 0.3) if False else
                        obox((x + 1.5, -6.0, pz + s * 0.5), (6.0, 5.2, 1.0), np.eye(3), 0.3), steel, None))      # flange
            hdr.append((tube([port, (x + 1.5, -6.5, pz + s * 3.0), (x + 2.5, -12.0, pz + s * 5.5), ((x + coll[0]) / 2 + 4, -18.5, coll[2] - s * 2.0), coll], 1.25, segs=12), chrome, None))
            hdr_bolts.append((x + 3.5, -6.0, pz + s * 1.2))
        hdr.append((tube([coll, (coll[0] + 6, -24.5, coll[2] + s * 4.0), (-52.0, -27.0, zc + s * 42.5), exit_], 2.3, segs=14), chrome, None))
        hdr.append((cyl(exit_, (0, 0, s), 2.8, 1.0, fillet=0.2), steel, None))    # collector flange
        hdr_ends[s] = exit_
    k.mesh('#headers', hdr)
    c.mount('#headers', '#block')

    # ================================================================ C: nitrous kit (the car's own unused meshes)
    # $nitro (bottle in the trunk) and $Nithose (lines to the engine) are drawn from the original model.

    # ================================================================ A: body
    # ---- Headlights: chrome bezel and glass lens over the round lamps in the grille texture
    hl = []
    hy = 1.5; hzL = zc - 50.6
    for zz in (hzL, 2 * zc - hzL):
        sx = c.hit_x(hy, zz, -220, skip={'$hood', '$phood'})
        ctr = (sx - 0.2, hy, zz)
        hl.append((lathe([(5.0, 0.0), (6.4, 0.0), (6.6, -0.8), (6.0, -1.5), (5.2, -1.4), (5.0, -0.6)], ctr, (1, 0, 0), 28), chrome, None))
        hl.append((lathe([(0, -1.25), (2.8, -1.15), (4.6, -0.75), (5.2, -0.3), (5.2, 0.1)], ctr, (1, 0, 0), 28), hlens, disc_uv(ctr, (1, 0, 0), 5.2)))
    k.mesh('$headlights', hl)
    c.mount('$headlights', '$03')

    # ---- Tail lights: 3 lenses a side in a chrome bezel, on the rear panel's lamp spots
    tl = []
    for s in (-1, 1):
        zz0 = zc + s * 36.5; zz1 = zc + s * 52.0
        za, zbb = min(zz0, zz1), max(zz0, zz1)
        sx = c.hit_x(10.5, (za + zbb) / 2, 260)
        ty0, ty1 = 5.0, 16.0
        tl.append((rbox((sx - 0.2, ty0 - 0.8, za - 0.8), (sx + 1.0, ty1 + 0.8, zbb + 0.8), 0.4), chrome, None))
        w = (zbb - za) / 3
        for j in range(3):
            z0 = za + j * w + 0.6; z1 = za + (j + 1) * w - 0.6
            tl.append((rbox((sx + 0.6, ty0, z0), (sx + 1.6, ty1, z1), 0.45), tlens, lambda P_, N_: np.column_stack([P_[:, 2] / 4.0, P_[:, 1] / 3.0])))
    k.mesh('$taillights', tl)
    c.mount('$taillights', '$01&')

    # ---- Front bumper: the car's own bumper mesh ($01) becomes a part. Chrome one: heavier, with guards.
    fb = offset_shell(cm.nodes['$01'], 0.55)
    fbump = [(fb, chrome, 1 / 14.0)]
    for zz in (zc - 18.0, zc + 18.0):
        x = c.hit_x(-8.0, zz, -220, names=['$01'])
        fbump.append((rbox((x - 3.2, -13.0, zz - 1.6), (x + 1.0, -0.5, zz + 1.6), 1.2), chrome, 1 / 14.0))
        fbump.append((tube([(x - 2.2, -1.0, zz), (x - 1.0, 1.5, zz), (x + 0.8, 1.8, zz)], 0.9, smooth=True), rubber, None))
    k.mesh('$cbumperf', fbump)
    c.mount('$cbumperf', '$01')

    # ---- Rear bumper: a blade along the panel's bumper line, wrapping round the corners
    def rear_path(off):
        pts = []
        for zz in np.linspace(zc - 56.0, zc + 56.0, 29):
            x = c.hit_x(1.5, zz, 260)
            pts.append((x + off, 1.5, zz))
        return pts
    prof_std = [(0.0, -2.0), (1.8, -1.8), (2.6, -0.6), (2.6, 1.0), (1.8, 2.6), (0.0, 2.8)]
    prof_chr = [(0.0, -3.0), (2.4, -2.8), (3.6, -1.2), (3.6, 1.4), (2.4, 3.4), (0.0, 3.6)]
    def bumper(prof, mat):
        P = rear_path(-0.3)
        T_ = sweep(prof, P, up=(0, 1, 0), smooth=True, per=2)
        return [(T_, mat, 1 / 14.0)]
    k.mesh('$rbumper', bumper(prof_std, steel))
    c.mount('$rbumper', '$01&')
    rb = bumper(prof_chr, chrome)
    for zz in (zc - 20.0, zc + 20.0):
        x = c.hit_x(1.5, zz, 260)
        rb.append((rbox((x + 1.5, -7.0, zz - 1.6), (x + 5.2, 8.0, zz + 1.6), 1.2), chrome, 1 / 14.0))
    k.mesh('$cbumperr', rb)
    c.mount('$cbumperr', '$01&')
    rbump_bolts = [(c.hit_x(1.5, zz, 260) + 2.4, 1.5, zz) for zz in (zc - 40, zc - 14, zc + 14, zc + 40)]
    fbump_bolts = [(c.hit_x(-8.0, zz, -220, names=['$01']) - 0.4, -8.0, zz) for zz in (zc - 36, zc - 12, zc + 12, zc + 36)]
    rbump_bolts_c = [(x + 1.2, y, z) for x, y, z in rbump_bolts]
    fbump_bolts_c = [(x - 0.9, y, z) for x, y, z in fbump_bolts]

    # ---- Seats (black pleated vinyl; '67 low-back front buckets on rails, rear bench)
    floor_y = c.top_y(20.0, zc - 33.0, names=['$03'])
    def bucket(zm, racing=False):
        P = []
        w = 21.0
        z0, z1 = zm - w / 2, zm + w / 2
        # rails and risers to the floor
        for zz in (z0 + 3.0, z1 - 3.0):
            P.append((rbox((6.0, floor_y, zz - 1.2), (34.0, floor_y + 1.2, zz + 1.2), 0.3), dark, None))
            for x in (9.0, 30.0):
                P.append((rbox((x - 1.2, floor_y + 1.2, zz - 1.0), (x + 1.2, floor_y + 6.5, zz + 1.0), 0.3), dark, None))
        cy0 = floor_y + 6.5
        if not racing:
            P.append((rbox((5.0, cy0, z0), (31.0, cy0 + 5.0, z1), 1.8), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 0] / 6.5])))
            back = rbox((-2.5, 0, z0), (2.5, 26.0, z1), 1.8)
            P.append((xf(back, rot('z', -0.24), (31.5, cy0 + 2.5, 0)), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 1] / 6.5])))
        else:
            P.append((rbox((5.0, cy0, z0 + 2.5), (31.0, cy0 + 3.6, z1 - 2.5), 1.2), cloth, 0.12))
            for zz in (z0, z1 - 3.2):   # bolsters
                P.append((rbox((5.0, cy0, zz), (31.0, cy0 + 6.5, zz + 3.2), 1.5), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 0] / 6.5])))
            back = [rbox((-2.0, 0, z0 + 2.5), (1.6, 36.0, z1 - 2.5), 1.2)]
            shell = [rbox((-2.6, 0, z0), (3.0, 36.0, z0 + 3.0), 1.4), rbox((-2.6, 0, z1 - 3.0), (3.0, 36.0, z1), 1.4),
                     rbox((-2.6, 33.0, z0), (3.0, 37.0, z1), 1.6)]
            for t_ in back: P.append((xf(t_, rot('z', -0.18), (31.5, cy0 + 2.0, 0)), cloth, 0.12))
            for t_ in shell: P.append((xf(t_, rot('z', -0.18), (31.5, cy0 + 2.0, 0)), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 1] / 6.5])))
            hole = cyl((0, 30.0, zm), (1, 0, 0), 1.8, 0.8)
            P.append((xf(hole, rot('z', -0.18), (32.6, cy0 + 2.0, 0), pivot=(0, 0, 0)), black, None))
        return P
    seat_zL = zc - 29.0; seat_zR = 2 * zc - seat_zL
    k.mesh('$fseats', bucket(seat_zL) + bucket(seat_zR))
    c.mount('$fseats', '$03')
    k.mesh('$rseats', bucket(seat_zL, True) + bucket(seat_zR, True))
    c.mount('$rseats', '$03')
    seat_bolts = [(x, floor_y + 1.6, z) for x, z in ((7.5, seat_zL - 7.5), (32.5, seat_zL + 7.5), (7.5, seat_zR - 7.5), (32.5, seat_zR + 7.5))]
    # rear bench between the wheel tubs
    by_ = floor_y
    bench = [(rbox((56.0, by_, zc - 40.0), (82.0, by_ + 9.0, zc + 40.0), 2.0), dark, None),
             (rbox((54.0, by_ + 9.0, zc - 41.0), (82.0, by_ + 14.0, zc + 41.0), 2.0), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 0] / 6.5]))]
    bb = rbox((-2.5, 0, zc - 41.0), (2.5, 24.0, zc + 41.0), 2.0)
    bench.append((xf(bb, rot('z', -0.28), (83.0, by_ + 11.0, 0)), vinyl, lambda P_, N_: np.column_stack([P_[:, 2] / 8.0, P_[:, 1] / 6.5])))
    k.mesh('$bseat', bench)
    c.mount('$bseat', '$03')

    # ---- Steering wheel: 3-spoke wheel, column down through the bay to the steering box on the frame
    drv_z = seat_zR   # US left-hand drive: the driver sits on +z (right-handed glTF), -z is the car's right
    sw_c = np.array([-5.0, 13.5, drv_z]); ax = np.array([1.0, 0.62, 0.0]); ax /= np.linalg.norm(ax)
    a_, u_, v_ = frame(ax)
    sw = [(torus(tuple(sw_c), tuple(ax), 11.5, 1.0, segs=40, rsegs=10), black, None),
          (lathe([(0, -1.6), (3.0, -1.4), (3.4, 0.0), (2.6, 1.2), (0, 1.5)], tuple(sw_c), tuple(ax), 20), black, None),
          (cyl(tuple(sw_c + ax * 1.2), tuple(ax), 1.6, 0.6, fillet=0.2), chrome, None)]
    for ang in (math.pi * 0.5 + 0.0, math.pi * 1.25, math.pi * 1.75):
        d = u_ * math.cos(ang) + v_ * math.sin(ang)
        sw.append((tube([sw_c + d * 2.8, sw_c + d * 7.0 - ax * 0.4, sw_c + d * 10.8], 0.55, smooth=False), steel, None))
    col_end = np.array([-84.0, -17.0, zc + 44.5])
    sw.append((tube([sw_c - ax * 1.5, sw_c - ax * 14.0, (-40.0, -6.0, zc + 41.0), (-66.0, -13.0, zc + 44.0), col_end], 1.1), black, None))
    sw.append((rbox(col_end + (-3.0, -3.0, -2.5), col_end + (3.0, 2.5, 3.0), 0.8), iron, None))   # steering box
    k.mesh('$steering', sw)
    c.mount('$steering', '^01')
    sw_bolts = [tuple(sw_c + ax * 2.0)]

    # ================================================================ B: body upgrades
    # ---- Hood scoop (painted, bolted to the stock hood)
    hz = zc; hxs = np.linspace(-104.0, -76.0, 15)
    def hood_y(x, z): return c.top_y(x, z, names=['$hood'])
    scoop = []
    rings = []
    for i, x in enumerate(hxs):
        t = i / (len(hxs) - 1)
        h = 1.5 + 5.0 * min(1.0, t * 1.6) if t < 0.95 else 6.5 * (1 - (t - 0.95) * 4)
        w = 9.5 - 1.5 * t
        ring = []
        for (pz, ph) in [(-w, 0), (-w + 0.6, h * 0.7), (-w * 0.7, h), (w * 0.7, h), (w - 0.6, h * 0.7), (w, 0)]:
            ring.append((x, hood_y(x, hz + pz) - 0.35 + ph, hz + pz))
        rings.append(ring)
    G = np.array(rings)
    from kitlib import grid_tris, clean
    surf = grid_tris(G)
    inlet = np.array([[G[0, j], G[0, j + 1], (G[0, 0] + G[0, -1]) / 2] for j in range(G.shape[1] - 1)])
    scoop.append((surf, paint, c.uv_from(['$hood'])))
    scoop.append((clean(inlet), black, None))
    mouth = [(x, y, z) for x, y, z in G[0]]
    scoop.append((tube(mouth + [mouth[0]], 0.35, smooth=False, caps=False), chrome, None))
    k.mesh('$hoodscoop', scoop)
    c.mount('$hoodscoop', '$hood')
    scoop_bolts = [(x, hood_y(x, hz + s * 7.0) + 0.9, hz + s * 7.0) for x in (-100.0, -82.0) for s in (-1, 1)]

    # ---- Rear spoiler (painted wing on two stands on the trunk lid)
    sp = []
    sy = 35.5
    wing = sweep([(-0.4, -0.6), (5.5, -0.8), (6.5, 0.0), (5.5, 0.9), (0.0, 1.1), (-6.0, 0.4)], [(162.0, sy, zc + 50.0), (162.0, sy, zc - 50.0)], up=(0, 1, 0))
    sp.append((wing, paint, c.uv_from(['$trunk'])))
    for s in (-1, 1):
        zz = zc + s * 36.0
        sp.append((rbox((159.5, sy - 0.5, zz - 4.0 if s < 0 else zz - 4.0), (167.0, sy + 0.4, zz + 4.0), 0.4), paint, c.uv_from(['$trunk'])))  # end plate base
        ty = c.top_y(163.0, zz, names=['$trunk'])
        sp.append((rbox((160.5, ty - 0.3, zz - 1.2), (165.5, sy, zz + 1.2), 0.6), paint, c.uv_from(['$trunk'])))
        sp.append((rbox((159.5, ty - 0.3, zz - 2.2), (166.5, ty + 0.7, zz + 2.2), 0.4), black, None))     # rubber foot
    for s in (-1, 1):   # end plates
        zz = zc + s * 50.0
        sp.append((obox((163.0, sy + 0.5, zz), (9.0, 5.0, 0.8), np.eye(3), 0.35), paint, c.uv_from(['$trunk'])))
    k.mesh('$spoiler', sp)
    c.mount('$spoiler', '$trunk')
    spoiler_bolts = [(x, c.top_y(x, zc + s * 36.0, names=['$trunk']) + 0.9, zc + s * 36.0 + dz) for s in (-1, 1) for x, dz in ((160.3, 1.6), (165.7, -1.6))]

    # ================================================================ A/B: running gear
    def front_brake(w, disc_kit=False):
        lo, hi = w
        cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
        zo = lo[2] + 9.4          # wheel disc face (z -60 on the left)
        P = []
        P.append((cyl((cx, cy, zo + 0.0), (0, 0, 1), 6.0, 1.6, fillet=0.4), iron, None))                         # hub hat
        P.append((cyl((cx, cy, zo + 1.6), (0, 0, 1), 12.2, 2.0, fillet=0.3), iron, disc_uv((cx, cy, 0), (0, 0, 1), 12.2)))   # rotor
        P.append((cyl((cx, cy, zo - 0.6), (0, 0, 1), 2.6, 0.6, fillet=0.2), steel, None))                         # dust cap
        P.append((cyl((cx, cy, zo + 5.0), (0, 0, 1), 12.6, 0.8, fillet=0.2), dark, None))                         # dust shield
        ang = 0.35   # caliper at the rear, a little above the axle
        cpos = np.array([cx + 10.0 * math.cos(ang), cy + 10.0 * math.sin(ang), zo + 2.6])
        R = rot('z', ang)
        P.append((obox(cpos, (4.4, 9.5, 5.2), R, 1.2), red if disc_kit else iron, None))
        for s_ in (-1, 1):
            st = np.array([cx, cy, zo]) + 6.0 * np.array([math.cos(ang + s_ * 0.5), math.sin(ang + s_ * 0.5), 0])
        for i in range(5):   # wheel studs
            a = 2 * math.pi * i / 5
            P.append((cyl((cx + 3.8 * math.cos(a), cy + 3.8 * math.sin(a), zo + 0.2), (0, 0, -1), 0.45, 2.2), steel, None))
        bolts = [tuple(cpos + R @ np.array([0, s_ * 3.4, -2.9])) for s_ in (-1, 1)]
        return P, bolts

    def drum_brake(w):
        lo, hi = w
        cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
        zo = lo[2] + 9.6
        P = [(lathe([(0, 0), (6.4, 0), (7.0, 0.5), (11.8, 0.6), (12.4, 1.2), (12.6, 5.6), (13.4, 6.0), (13.4, 7.2), (0, 7.2)], (cx, cy, zo), (0, 0, 1), 32), iron, None),
             (cyl((cx, cy, zo - 0.5), (0, 0, 1), 2.4, 0.6, fillet=0.2), steel, None)]
        for j in range(12):   # cooling ribs
            a = 2 * math.pi * j / 12
            P.append((xf(box((-0.6, -0.4, -2.2), (0.6, 0.4, 2.2)), rot('z', a), (cx + 12.7 * math.cos(a), cy + 12.7 * math.sin(a), zo + 3.2)), iron, None))
        P.append((cyl((cx, cy, zo + 7.2), (0, 0, 1), 3.2, 2.4, fillet=0.3), iron, None))    # hub flange onto the axle
        for i in range(5):
            a = 2 * math.pi * i / 5
            P.append((cyl((cx + 3.8 * math.cos(a), cy + 3.8 * math.sin(a), zo + 0.2), (0, 0, -1), 0.45, 2.2), steel, None))
        return P

    def mirror_brake(P, bolts, z0):
        return [(mz(t, z0), m, uv) for t, m, uv in P], [mpt(b, z0) for b in bolts]

    flP, flB = front_brake(fl)
    frP, frB = mirror_brake(flP, flB, zcF)
    k.mesh('^flbrake', flP); c.mount('^flbrake', '^flwheel', '^01')
    k.mesh('^frbrake', frP); c.mount('^frbrake', '^frwheel', '^01')
    blP = drum_brake(bl)
    k.mesh('^blbrake', blP); c.mount('^blbrake', '^blwheel', '^train')
    k.mesh('^brbrake', mirror_brake(blP, [], zcR)[0]); c.mount('^brbrake', '^brwheel', '^train')
    # rear disc kit: drilled rotor, red caliper
    bldP, bldB = front_brake(bl, disc_kit=True)
    k.mesh('^bldisc', bldP); c.mount('^bldisc', '^blwheel', '^train')
    brdP, brdB = mirror_brake(bldP, bldB, zcR)
    k.mesh('^brdisc', brdP); c.mount('^brdisc', '^brwheel', '^train')

    # ---- Fuel tank under the trunk floor, between the exhaust pipes; filler to the cap in the tail panel
    tx0, tx1 = 124.0, 157.0
    tz0, tz1 = zc - 24.5, zc + 25.0
    under = min(c.bottom_y(x, z, names=['$03']) for x in (tx0, tx1) for z in (tz0, tz1))
    ty1 = under + 0.1; ty0 = ty1 - 8.5
    tank = [(rbox((tx0, ty0, tz0), (tx1, ty1, tz1), 2.2), dark, None)]
    for x in (tx0 + 7.0, tx1 - 7.0):   # straps
        tank.append((rbox((x - 1.2, ty0 - 0.5, tz0 - 0.5), (x + 1.2, ty1, tz1 + 0.5), 0.4), steel, None))
    capx = c.hit_x(12.0, zc, 260)
    tank.append((tube([(tx1 - 4, ty1 - 1, zc), (tx1 + 4, 2.0, zc), (capx - 4.0, 11.5, zc), (capx - 0.6, 12.0, zc)], 1.4), steel, None))
    tank.append((cyl((capx - 0.8, 12.0, zc), (1, 0, 0), 3.0, 1.4, fillet=0.5), chrome, None))     # gas cap in the tail panel
    k.mesh('^fueltank', tank)
    c.mount('^fueltank', '$03', '$01&')
    tank_bolts = [(tx0 + 7.0, ty0 - 0.9, tz0 + 2.0), (tx1 - 7.0, ty0 - 0.9, tz1 - 2.0)]

    # ---- Side pipes under the sills (need the headers), heat shield, 2 hangers a side
    spp = []
    sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 58.5
        y = -28.6
        e = hdr_ends[s]
        spp.append((tube([(e[0], e[1], e[2] + s * 1.0), (e[0] + 2.0, y, zz - s * 3.0), (e[0] + 8.0, y, zz), (58.0, y, zz)], 3.0, segs=16, per=6), chrome, None))
        spp.append((cyl((58.0, y, zz), (1, 0, 0), 3.0, 5.0, r2=2.3), chrome, None))
        shield = sweep([(0.0, -1.6), (2.2, -1.2), (3.5, 0.0), (3.6, 1.0), (2.2, 2.6), (0.0, 3.0), (-2.2, 2.6), (-3.6, 1.0), (-3.5, 0.0), (-2.2, -1.2)],
                       [(-26.0, y + 0.6, zz), (44.0, y + 0.6, zz)], up=(0, 1, 0))
        spp.append((shield if s > 0 else shield, perf, lambda P_, N_: np.column_stack([P_[:, 0] / 6.0, P_[:, 1] / 3.0 + P_[:, 2] / 3.0])))
        for x in (-14.0, 30.0):
            body = c.bottom_y(x, zz - s * 3.5, skip={'$ldoort&', '$rdoort&'})
            spp.append((rbox((x - 1.6, y + 3.0, min(zz - s * 5.0, zz)), (x + 1.6, body + 0.2, max(zz - s * 5.0, zz)), 0.4), dark, None))
            sp_bolts.append((x, body - 1.2, zz - s * 3.0))
    k.mesh('^sidepipes', spp)
    c.mount('^sidepipes', '#headers', '$03')

    # ================================================================ E: extras for any car
    # ---- Fuzzy dice on a small mirror hung from the roof header
    rx = 1.0
    hdr_y = c.bottom_y(rx, zc, names=['$cabroof'], start=0.0)
    mirror_c = np.array([rx + 1.0, hdr_y - 4.0, zc])
    dice = [(tube([(rx, hdr_y + 0.2, zc), (rx + 0.6, hdr_y - 2.6, zc)], 0.45, smooth=False), dark, None),
            (rbox(mirror_c + (-0.7, -1.6, -5.0), mirror_c + (0.7, 1.6, 5.0), 0.7), dark, None),
            (box(mirror_c + (0.72, -1.2, -4.5), mirror_c + (0.78, 1.2, 4.5)), glass, None)]
    def die(cen, size, ang):
        h = size / 2
        t = rbox((-h, -h, -h), (h, h, h), size * 0.22)
        def uv(P_, N_, cen=np.asarray(cen), ang=ang):
            L = (P_ - cen) @ rot('y', ang)
            ax_ = np.argmax(np.abs(N_ @ rot('y', ang)), axis=1)
            U = np.zeros((len(P_), 2))
            for a in range(3):
                o = [i for i in range(3) if i != a]; m = ax_ == a
                U[m] = (L[m][:, o] + h) / size
            return U
        return xf(t, rot('y', ang), cen), uv
    for dz, drop, ang in ((-1.6, 8.5, 0.4), (1.8, 10.5, -0.3)):
        top = mirror_c + (0.0, -1.6, dz)
        cen = top + (0.0, -drop, 0.0)
        dice.append((tube([top, cen + (0, 2.6, 0)], 0.15, smooth=False, segs=6), wire, None))
        t_, uv = die(tuple(cen), 4.6, ang)
        dice.append((t_, dicem, uv))
    k.mesh('$dice', dice)
    c.mount('$dice', '$cabroof')

    # ---- CB antenna on the trunk lid (spring base, whip, ball tip)
    ax_, az_ = 133.0, zc + 33.0
    ty = c.top_y(ax_, az_, names=['$trunk'])
    ant = [(cyl((ax_, ty - 0.3, az_), (0, 1, 0), 1.9, 1.5, fillet=0.5), black, None),
           (cyl((ax_, ty + 1.2, az_), (0, 1, 0), 0.9, 1.4), chrome, None)]
    coil = [(ax_ + 0.85 * math.cos(t), ty + 2.6 + t * 0.12, az_ + 0.85 * math.sin(t)) for t in np.linspace(0, 8 * 2 * math.pi, 160)]
    ant.append((tube(coil, 0.22, smooth=False, segs=6), chrome, None))
    ant.append((cyl((ax_, ty + 8.6, az_), (0, 1, 0), 0.32, 56.0, r2=0.18), chrome, None))
    ant.append((sphere((ax_, ty + 64.8, az_), 0.75), red, None))
    k.mesh('$cbantenna', ant)
    c.mount('$cbantenna', '$trunk')
    ant_bolts = [(ax_ + 1.6, ty + 1.0, az_)]

    # ---- Roof rack: 2 side rails on 4 feet, 3 cross bars
    rk = []
    feet = []
    for s in (-1, 1):
        zz = zc + s * 38.0
        ys = [c.top_y(x, zz, names=['$cabroof']) for x in (14.0, 82.0)]
        rail_y = max(ys) + 4.2
        rk.append((tube([(10.0, rail_y - 1.0, zz), (14.0, rail_y, zz), (82.0, rail_y, zz), (86.0, rail_y - 1.0, zz)], 0.9, segs=12), black, None))
        for x, yy in zip((14.0, 82.0), ys):
            rk.append((rbox((x - 2.2, yy - 0.3, zz - 1.8), (x + 2.2, rail_y, zz + 1.8), 0.8), black, None))
            feet.append((x, yy, zz))
    for x in (24.0, 48.0, 72.0):
        y = max(c.top_y(x, zc + s * 38.0, names=['$cabroof']) for s in (-1, 1)) + 4.2
        rk.append((rbox((x - 1.2, y - 0.7, zc - 38.5), (x + 1.2, y + 0.9, zc + 38.5), 0.5), black, None))
    k.mesh('$roofrack', rk)
    c.mount('$roofrack', '$cabroof')
    rack_bolts = [(x + 1.2, yy + 3.0, zz - 1.9 if zz < zc else zz + 1.9) for x, yy, zz in feet]

    # ---- Tow hitch: cross bar under the tail panel, receiver, ball mount
    hy1 = c.bottom_y(164.0, zc, names=['$03', '$01&']) + 0.1
    hitch = [(rbox((160.5, hy1 - 3.0, zc - 42.0), (165.5, hy1, zc + 42.0), 0.6), black, None)]
    for s in (-1, 1):
        zz = zc + s * 40.0
        hitch.append((rbox((159.0, hy1 - 0.8, zz - 3.0), (167.0, hy1, zz + 3.0), 0.4), black, None))
    hitch.append((rbox((163.0, hy1 - 6.5, zc - 2.2), (182.0, hy1 - 2.5, zc + 2.2), 0.6), black, None))
    hitch.append((rbox((180.0, hy1 - 7.2, zc - 1.6), (186.0, hy1 - 4.8, zc + 1.6), 0.4), chrome, None))
    hitch.append((cyl((185.0, hy1 - 4.8, zc), (0, 1, 0), 0.9, 2.2), chrome, None))
    hitch.append((sphere((185.0, hy1 - 0.6, zc), 2.3), chrome, None))
    hitch.append((cyl((176.0, hy1 - 4.5, zc + 2.2), (0, 0, 1), 0.8, 1.6), steel, None))   # pin
    k.mesh('^towhitch', hitch)
    c.mount('^towhitch', '$03')
    hitch_bolts = [(x, hy1 - 3.6, zc + s * 40.0) for s in (-1, 1) for x in (161.5, 164.5)]

    # ================================================================ part records
    P = c.price
    # A: engine
    k.part(60, 'Radiator', 1, '#radiator', P('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD,
           remove=[FAN], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', P('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', P('Oil Pump', 'Distributor'), attach=[BLOCK], bolts=fp_bolts)
    k.part(63, 'Water Pump', 1, '#waterpump', P('Oil Pump'), attach=[BLOCK], remove=[FAN, 60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', P('Air Filter', 'Distributor', scale=0.8), attach=[DIST])
    # B: engine
    k.part(70, 'Performance Radiator', 1, '#pradiator', P('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, remove=[FAN], bolts=rad_bolts, stands_for=[60])
    k.part(71, '4-Barrel Carb', 1, '#carb4', P('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[FILTER, PFILTER, 74], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', P('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    # C: nitrous (the car's own meshes)
    k.part(73, 'Nitrous Bottle', 1, '$nitro', P('HotRod Blower', 'Hemi Turbocharger & Blower', 'Intake Tubing'), custom=True,
           remove=[TRUNK, 74], bolts=[(131.5, 9.0, 31.6), (131.5, -2.0, 31.6)])
    k.part(74, 'Nitrous Lines', 1, '$Nithose', P('Performance Air Filter', 'Air Filter', 'Distributor'), custom=True,
           attach=[73, CARB])
    # A: body
    k.part(160, 'Headlights', 2, '$headlights', P('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', P('Tail Lights', 'Left Tail'))
    k.part(162, 'Front Bumper', 2, '$01', P('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights'), mutex=MX_FBUMP, bolts=fbump_bolts)
    k.part(163, 'Rear Bumper', 2, '$rbumper', P('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights'), mutex=MX_RBUMP, bolts=rbump_bolts)
    k.part(164, 'Front Seats', 2, '$fseats', P('Front Seats'), mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts)
    k.part(165, 'Back Seat', 2, '$bseat', P('Back Seats', 'Seats'), remove=[LDOOR])
    k.part(166, 'Steering Wheel', 2, '$steering', P('Steering Rod'), bolts=sw_bolts)
    # B: body
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', P('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(171, 'Rear Spoiler', 2, '$spoiler', P('Spoiler', scale=1.5), custom=True, attach=[TRUNK], bolts=spoiler_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', P('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts,
           stands_for=[164])
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', P('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6), custom=True,
           mutex=MX_FBUMP, bolts=fbump_bolts_c, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', P('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6), custom=True,
           mutex=MX_RBUMP, bolts=rbump_bolts_c, stands_for=[163])
    # E: extras
    k.part(180, 'Fuzzy Dice', 2, '$dice', P('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', P('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[TRUNK], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', P('Roof Rack'), custom=True, attach=[ROOF], bolts=rack_bolts)
    # A: running gear
    brake = P('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=flB)
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=frB)
    k.part(1062, 'Back Left Brake', 3, '^blbrake', P('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', P('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', P('Fuel Tank', 'Oil Pan', 'Oilpan'), bolts=tank_bolts)
    # B: running gear
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', P('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0), custom=True,
           mutex=MX_BLB, remove=[BLW], bolts=bldB, stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', P('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0), custom=True,
           mutex=MX_BRB, remove=[BRW], bolts=brdB, stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', P('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.3), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', P('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    # patches to the official parts
    k.patch(CARB, mutex=MX_CARB, remove_dep=[74])
    k.patch(LEXH, mutex=MX_EXH); k.patch(REXH, mutex=MX_EXH2)
    k.patch(DIST, remove_dep=[64])
    k.patch(HOOD, remove_dep=[170])
    k.patch(TRUNK, remove_dep=[171, 181])
    k.patch(ROOF, remove_dep=[180, 182])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
