"""Parts kit of the 1972 Ford Torino (folder torino), approved list (owner, 2026-12-12), batch 2.
A stock systems hidden behind existing parts, B upgrades swapping a stock part, C nitrous, E universal extras.
The Torino already has Fuzzy Dice, Sport wheels, Front/Back Seats, HotRod hood/intake/carbs/blower and a
Convertible, so the kit leaves those out. Ids and meanings follow the Mustang kit (spec_Mustang.py).
Car space of the Enhanced remodel (x front negative, y up, z left negative; 64 units = 1 m)."""
import math
import numpy as np
import kitparts as kp
from kitlib import rbox, cyl, tube, offset_shell, xf, rot

# camera overrides for shots.py (look = x, y, z, distance; camera = drag dx, dy; tab 0 COMPLETE .. 3)
SHOTS = {
    60: {'look': (-112, -6, -10, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-112, -6, -10, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-128, -12, -36, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-96, -10, -22, 50), 'camera': '330,20,0', 'tab': 1, 'parts': '+62,-10'},
    63: {'look': (-98, -4, -18, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-74, 6, 0, 85), 'camera': '330,60,0', 'tab': 1},
    71: {'look': (-74, 12, 0, 60), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-70, -14, -10, 140), 'camera': '97,40,0', 'tab': 1},
    73: {'look': (172, -14, 30, 90), 'camera': '-40,60,0', 'tab': 0, 'parts': '+73,-105'},
    74: {'look': (20, 0, 20, 230), 'camera': '450,60,0', 'tab': 1, 'parts': '+73,+74'},
    160: {'look': (-140, 2, 0, 130), 'camera': '254,15,0'},
    161: {'look': (200, 4, 0, 95), 'camera': '-60,15,0'},
    162: {'look': (-145, -6, 0, 110), 'camera': '254,15,0'},
    173: {'look': (-145, -6, 0, 110), 'camera': '254,15,0'},
    163: {'look': (200, 0, 0, 95), 'camera': '-60,15,0'},
    174: {'look': (200, 0, 0, 95), 'camera': '-60,15,0'},
    166: {'look': (-15, 8, 30, 75), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    172: {'look': (18, -8, -28, 110), 'camera': '60,60,0', 'parts': '+172,-113,-108,-106,-109'},
    170: {'look': (-92, 24, 0, 110), 'camera': '230,50,0'},
    171: {'look': (195, 24, 0, 150), 'camera': '-40,45,0'},
    175: {'look': (-15, 36, 0, 160), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (130, 38, 0, 160), 'camera': '-60,40,0', 'parts': '+176,-110'},
    181: {'look': (175, 40, 30, 150), 'camera': '-90,25,0'},
    182: {'look': (60, 50, 0, 200), 'camera': '40,70,0'},
    1064: {'look': (172, -24, 0, 130), 'camera': '-60,15,0', 'tab': 3},
    1072: {'look': (20, -26, -62, 120), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (205, -18, 0, 110), 'camera': '-30,10,0', 'tab': 0},
}

# official ids on the Torino
BLOCK, CARB, INTAKE, FILTER, FAN, STARTER = 0, 5, 4, 8, 10, 6
HOOD, TRUNK, ROOF, FWIN, BWIN, CONV, FSEATS, BSEATS, HRHOOD = 104, 105, 108, 109, 110, 111, 113, 114, 112
FLW, FRW, BLW, BRW, LMUF, RMUF = 1004, 1005, 1006, 1007, 1003, 1002

# kit mutex bits (the Torino uses bits 0-6)
(MX_RAD, MX_CARB, MX_EXH, MX_BLB, MX_BRB, MX_SEAT, MX_FBUMP, MX_RBUMP, MX_EXH2, MX_FWIN, MX_BWIN) = (1 << b for b in range(10, 21))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr, bl, br = (cm.box(n) for n in ('^flwheel', '^frwheel', '^blwheel', '^brwheel'))
    zcF = (fl[0][2] + fr[1][2]) / 2; zcR = (bl[0][2] + br[1][2]) / 2
    zc = zcF
    blo, bhi = cm.box('#hblock'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FLOOR = ['$01&']
    def floor_top(x, z): return c.top_y(x, z, names=FLOOR, start=10.0)

    # ================================================================ A: engine bay
    # ---- Radiator on the core support floor ahead of the engine (the fan sits back on the block)
    rx0, rx1 = -119.0, -115.4
    rz0, rz1 = zc - 27.0, zc + 27.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 12.5
    inlo, inhi = cm.box('#hin')
    wp_z = zb - 18.0; wp_y = by0 + 8.5
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#hblock']) + 0.3
    top_hose = [(-108.0, ry1 + 2.6, zc + 8.0), (-99.0, 16.0, zc + 6.5), (-94.0, 14.0, zb + 5.5), (inlo[0] + 0.4, 9.5, zb + 5.0)]
    bot_hose = [(rx1 + 6.0, ry0 - 1.0, zc - 20.0), (wp_x - 7.0, wp_y - 6.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    bot_hose[0] = (rx1 + 4.0, ry0 - 1.4, zc - 20.0)
    def rad(core, tank, hose, thick=0.0):
        P, b = kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose,
                           top_hose, [(rx1 + 4.0, ry0 - 1.6, zc - 20.0)] + bot_hose[1:], thick)
        return P, b
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01&', '#hin')

    # ---- Water pump (block front, low left beside the fan)
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#hblock')

    # ---- Battery: front left corner of the core support floor, ahead of the radiator
    bbx0, bbx1, bbz0, bbz1 = -138.0, -124.0, zc - 46.0, zc - 34.0
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#hstart')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-122.0, tray + 4.0, zc - 33.0), (-112.0, tray + 1.6, zc - 24.0), (slo[0] - 0.2, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.5, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$01&', '#hstart')

    # ---- Fuel pump (low left on the block front), line up the side of the block to the carb
    clo, chi = cm.box('#hcarb')
    fpx, fpy = -80.0, by0 + 6.0               # on the left side of the block, pointing out (Ford: lower front left)
    fpz = c.hit_x(fpy, fpx, -220, names=['#hblock']) if False else None
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#hblock']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 10.0, fpz - 3.4), (clo[0] - 2.0, clo[1] + 1.2, clo[2] - 2.5),
            (clo[0] + 2.0, clo[1] + 2.0, clo[2] + 0.4)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#hblock', '#hcarb')

    # ---- Spark plug wires (the Torino has no distributor part: the cap sits at the back of the intake)
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.20, 0.38, 0.56, 0.74)]
    plug_y = by0 + 0.6 * (by1 - by0)
    dist_top = (bx1 + 0.6, by1 + 3.5, zb)
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#hblock', dist_top, plug_x, plug_y, zb, 19.0, cap=True))
    c.mount('#plugwires', '#hblock')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01&', '#hin')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#hin')
    sp_y = -32.0
    exits = {s: [(-46.0, -24.0, zb + s * 40.0), (-40.0, -29.0, zc + s * 46.0), (-34.0, sp_y + 1.5, zc + s * 52.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#hblock', plug_x, by0 + 0.48 * (by1 - by0), zb, -50.0, -19.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#hblock')

    # ---- C: nitrous: bottle across the trunk floor, lines under the car to the carb
    nb_x = 172.0
    nfloor = floor_top(nb_x, zc + 30.0)
    P, nb_bolts = kp.nitrous_bottle(m, (nb_x, nfloor + 4.8, zc + 16.0), 22.0, 3.6, axis=(0, 0, 1))
    k.mesh('#nitrous', P); c.mount('#nitrous', '$01&')
    nl = [(nb_x, nfloor + 4.8, zc + 40.6), (nb_x - 6, nfloor + 3.0, zc + 41.0), (156.0, -24.0, zc + 30.0), (100.0, -24.5, zc + 26.0),
          (-20.0, -24.5, zc + 24.0), (-52.0, -10.0, zc + 18.0), (-62.0, 12.0, zc + 9.0), (chi[0] - 1.5, (clo[1] + chi[1]) / 2, zc + 2.0)]
    k.mesh('#nitrolines', kp.nitrous_lines(m, nl)); c.mount('#nitrolines', '#nitrous', '#hcarb')

    # ================================================================ A: body
    # ---- Headlights: 4 round lamps in the grille
    hl = []
    for zz in (-53.1, -39.1, 37.9, 51.9):
        sx = c.hit_x(4.5, zz, -220, names=['$01&', '$02'])
        hl += kp.headlight(m, (sx - 0.2, 4.5, zz), 5.3)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01&')

    # ---- Tail lights: one long lens a side inside the bumper loop
    tl = []
    for za, zz_ in ((44.5, 64.0), (-65.0, -45.5)):
        sx = c.hit_x(5.0, (za + zz_) / 2, 260, names=['$01&'])
        tl += kp.tail_lamp_rect(m, sx - 0.2, 0.8, 9.2, za, zz_, n=2, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$01&')

    # ---- Front bumper: the car's own bumper ($02) becomes a part. Chrome one: heavier, with guards.
    fb = offset_shell(cm.nodes['$02'], 0.55)
    fbP = [(fb, m.chrome, 1 / 14.0)]
    fpts = [(c.hit_x(-10.0, zz, -220, names=['$02']), zz) for zz in (zc - 20.0, zc + 20.0)]
    fbP += kp.guards(m, [(x - 0.3, z) for x, z in fpts], -18.0, -3.0, -1)
    k.mesh('$cbumperf', fbP); c.mount('$cbumperf', '$02')
    fbump_bolts = [(c.hit_x(-12.0, zz, -220, names=['$02']) - 0.3, -12.0, zz) for zz in (zc - 32.0, zc + 32.0)]
    fbump_bolts_c = [(x - 0.6, y, z) for x, y, z in fbump_bolts]

    # ---- Rear bumper: blade along the lower edge of the bumper loop, wrapping round the corners
    rb_y = -4.0
    def rear_path(off):
        return [(c.hit_x(rb_y, zz, 260, names=['$01&']) + off, rb_y, zz) for zz in np.linspace(zc - 64.0, zc + 64.0, 33)]
    k.mesh('$rbumper', kp.blade(rear_path(-0.3), kp.PROF_STD, m.steel)); c.mount('$rbumper', '$01&')
    rbC = kp.blade(rear_path(-0.3), kp.PROF_CHR, m.chrome)
    rbC += kp.guards(m, [(c.hit_x(rb_y, zz, 260, names=['$01&']) + 3.0, zz) for zz in (zc - 22.0, zc + 22.0)], -10.0, 2.0, 1)
    k.mesh('$cbumperr', rbC); c.mount('$cbumperr', '$01&')
    rbump_bolts = [(c.hit_x(rb_y, zz, 260, names=['$01&']) + 2.3, rb_y - 1.0, zz) for zz in (zc - 30.0, zc + 30.0)]
    rbump_bolts_c = [(x + 1.0, y, z) for x, y, z in rbump_bolts]

    # ---- Steering wheel (the Torino's interior has none): wheel, column to the box on the frame
    seat_zL = zc - 29.5
    drv_z = 2 * zc - seat_zL   # the driver sits on +z: seen in the game (right-handed glTF), -z is the car's right
    sw_c = (-21.0, 12.5, drv_z)
    sb = (-80.0, c.top_y(-80.0, zc + 48.5, names=['^01']) + 2.8, zc + 48.5)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.62, 0.0), [(-34.0, 4.0, drv_z + 2.0), (-50.0, -4.0, zc + 38.0), (-70.0, -9.0, zc + 46.0), sb], box_end=sb)
    k.mesh('$steering', P); c.mount('$steering', '^01')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood&', -106.0, -76.0, zc, 9.5, 6.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood&')
    P, spoiler_bolts = kp.spoiler(m, c, '$trunk', 193.0, 27.5, zc, 52.0, 36.0)
    k.mesh('$spoiler', P); c.mount('$spoiler', '$trunk')
    floor_y = c.top_y(16.0, seat_zL, names=FLOOR, start=0.0)
    rs = []; seat_bolts = []
    for zm in (seat_zL, 2 * zc - seat_zL):
        P, b = kp.bucket(m, zm, floor_y, 3.0, 28.0, racing=True, riser=11.0)
        rs += P; seat_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$01&')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$rwindow')); c.mount('$rwindowt', '$roof')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            brk[name] = kp.disc_brake(m, cx, cy, cz, s)
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s), [])
            brk[name + 'd'] = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True)
    for name, axle in (('fl', '^01'), ('fr', '^01'), ('bl', '^train'), ('br', '^train'), ('bld', '^train'), ('brd', '^train')):
        node = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}[name]
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', axle)

    # ---- Fuel tank under the sloping trunk floor behind the axle, filler to the tail panel center
    tx0, tx1 = 160.0, 186.0
    tz0, tz1 = zc - 26.0, zc + 26.0
    yb0 = c.bottom_y(tx0 + 2, zc, names=FLOOR); yb1 = c.bottom_y(tx1 - 2, zc, names=FLOOR)
    ang = math.atan2(yb1 - yb0, (tx1 - 2) - (tx0 + 2))
    capx = c.hit_x(4.0, zc, 260, names=['$01&'])
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, 0.0, 8.0, nbolts=1)
    piv = (tx0 + 2, 0.0, 0.0)
    P = [(xf(t, rot('z', ang), (0, yb0 + 0.1, 0), pivot=piv), mm, uv) for t, mm, uv in P]
    tank_bolts = [tuple(xf(np.array([[b, b, b]]), rot('z', ang), (0, yb0 + 0.1, 0), pivot=piv)[0, 0]) for b in tank_bolts]
    P.append((tube([(tx1 - 4, yb1 - 2.0, zc), (tx1 + 6, -6.0, zc), (capx - 4.0, 3.5, zc), (capx - 0.6, 4.0, zc)], 1.4), m.steel, None))
    P.append((cyl((capx - 0.8, 4.0, zc), (1, 0, 0), 2.6, 1.4, fillet=0.5), m.chrome, None))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01&')

    # ---- Side pipes under the rockers (need the headers)
    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 57.0
        hx = (-12.0, 46.0)
        by_ = [c.bottom_y(x, zz - s * 3.5, names=FLOOR) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 86.0, -18.0, 66.0, hx, by_)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$01&')

    # ================================================================ E: extras
    ax_, az_ = 172.0, zc + 34.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$trunk']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$trunk')
    P, rack_bolts = kp.roof_rack(m, c, '$roof', 24.0, 96.0, zc, 34.0)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$roof')
    hy1 = c.bottom_y(194.0, zc, names=FLOOR) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 191.0, hy1, zc, 30.0, 215.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$01&')

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD,
           remove=[FAN], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', Pr('Oil Pump', 'Distributor'), attach=[BLOCK], bolts=fp_bolts)
    k.part(63, 'Water Pump', 1, '#waterpump', Pr('Oil Pump'), attach=[BLOCK], remove=[FAN, 60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Distributor', scale=0.8), attach=[BLOCK])
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, remove=[FAN], bolts=rad_bolts, stands_for=[60])
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[FILTER, 74], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(73, 'Nitrous Bottle', 1, '#nitrous', Pr('HotRod Blower', 'Hemi Turbocharger & Blower', 'Intake Tubing'), custom=True,
           remove=[TRUNK, 74], bolts=nb_bolts)
    k.part(74, 'Nitrous Lines', 1, '#nitrolines', Pr('Performance Air Filter', 'Air Filter', 'Distributor'), custom=True, attach=[73, CARB])
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'))
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$02', bump, mutex=MX_FBUMP, bolts=fbump_bolts)
    k.part(163, 'Rear Bumper', 2, '$rbumper', bump, mutex=MX_RBUMP, bolts=rbump_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(171, 'Rear Spoiler', 2, '$spoiler', Pr('Spoiler', scale=1.5), custom=True, attach=[TRUNK], bolts=spoiler_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[FSEATS])
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts_c, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts_c, stands_for=[163])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[BWIN])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[TRUNK], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[ROOF], bolts=rack_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'), bolts=tank_bolts)
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.3), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    # patches to the official parts
    k.patch(CARB, mutex=MX_CARB, remove_dep=[74])
    k.patch(LMUF, mutex=MX_EXH); k.patch(RMUF, mutex=MX_EXH2)
    k.patch(FSEATS, mutex=MX_SEAT)
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(TRUNK, remove_dep=[171, 181])
    k.patch(ROOF, remove_dep=[182, 175, 176])
    k.patch(CONV, remove_dep=[175])
    k.patch(BLOCK, remove_dep=[62, 63, 64, 72])
