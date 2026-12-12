"""Parts kit of the 1977 Ford F-150 pickup (folder f150), approved list (owner, 2026-12-12), batch 2.
The Pickup has no seat or steering wheel in its cab, no custom wheels (so it gets sport wheels) and only the
Transfer Case / Front Wheel Drive Train as custom parts. Truck extras: lift kit (swaps both rear shocks), roll bar
in the bed, light bar on the roll bar. No nitrous (owner: muscle cars only). Left out: rear spoiler (a pickup has no
trunk lid to carry one). The bumpers are part of the frame mesh ($01), so the stock bumpers are steel shells laid
over them (taking one off leaves the frame's own bumper shape showing, like the Mustang's painted rear bumper).
Car space of the Enhanced remodel (x front negative, y up, z left negative as the docs say; in the game view -z is
the car's right, so the driver sits on +z)."""
import math
import numpy as np
import kitparts as kp
from kitlib import rbox, cyl, tube, offset_shell

SHOTS = {
    60: {'look': (-116, 2, -10, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-116, 2, -10, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-114, -10, -48, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-75, -8, -24, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-94, 0, -16, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-70, 14, 0, 95), 'camera': '330,60,0', 'tab': 1},
    71: {'look': (-71, 22, 0, 60), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-65, -12, -10, 150), 'camera': '97,40,0', 'tab': 1},
    160: {'look': (-120, 4, 0, 120), 'camera': '254,15,0'},
    161: {'look': (185, 12, 0, 110), 'camera': '-60,15,0'},
    162: {'look': (-122, -8, 0, 110), 'camera': '254,15,0'},
    173: {'look': (-122, -8, 0, 110), 'camera': '254,15,0'},
    163: {'look': (190, -8, 0, 100), 'camera': '-60,15,0'},
    174: {'look': (190, -8, 0, 100), 'camera': '-60,15,0'},
    164: {'look': (20, -6, 0, 110), 'camera': '60,60,0', 'parts': '+164,-108,-106,-107,-109,-110'},
    172: {'look': (20, -6, 0, 110), 'camera': '60,60,0', 'parts': '+172,-108,-106,-107,-109,-110'},
    166: {'look': (-14, 12, 22, 80), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    170: {'look': (-85, 34, 0, 110), 'camera': '230,50,0'},
    175: {'look': (-30, 48, 0, 150), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (44, 48, 0, 130), 'camera': '-60,40,0', 'parts': '+176,-110'},
    177: {'look': (60, 45, 0, 190), 'camera': '-40,45,0'},
    178: {'look': (40, 60, 0, 190), 'camera': '230,30,0'},
    180: {'look': (-8, 54, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (60, 50, 50, 170), 'camera': '-90,25,0'},
    182: {'look': (10, 70, 0, 170), 'camera': '40,70,0'},
    1064: {'look': (70, -24, 0, 130), 'camera': '430,10,0', 'tab': 3},
    1072: {'look': (10, -24, -62, 130), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1079: {'look': (118, -14, -42, 90), 'camera': '-60,10,0', 'tab': 3},
    1080: {'look': (195, -18, 0, 100), 'camera': '-30,10,0', 'tab': 0},
}

BLOCK, CARB, INTAKE, DIST, FILTER, FAN = 0, 5, 4, 7, 8, 10
BLF, BRF, HOOD, BED, LDOOR, RDOOR, ROOF, FWIN, BWIN = 102, 103, 104, 105, 106, 107, 108, 109, 110
FLW, FRW, BLW, BRW, LSHOCK, RSHOCK, LMUF, RMUF = 1004, 1005, 1006, 1007, 1009, 1008, 1003, 1002

(MX_RAD, MX_CARB, MX_EXH, MX_BLB, MX_BRB, MX_SEAT, MX_FBUMP, MX_RBUMP, MX_EXH2, MX_FWIN, MX_BWIN,
 MX_W1, MX_W2, MX_W3, MX_W4, MX_LSH, MX_RSH) = (1 << b for b in range(10, 27))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FLOOR = ['$01']
    def floor_top(x, z, start=10.0): return c.top_y(x, z, names=FLOOR, start=start)

    # ================================================================ A: engine bay
    rx0, rx1 = -118.4, -114.8
    rz0, rz1 = zc - 27.0, zc + 27.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 23.0
    inlo, inhi = cm.box('#man')
    wp_z = zb - 15.0; wp_y = 2.0
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    top_hose = [(-108.0, ry1 + 2.6, zc + 6.0), (-98.0, 25.5, zb + 5.0), (inlo[0] + 0.4, 14.0, zb + 5.0)]
    bot = [(rx1 + 3.0, ry0 - 1.6, zc - 20.0), (wp_x - 9.0, wp_y - 8.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01', '#man')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    # ---- Battery: front left of the core support floor, beside the radiator (one hold-down nut)
    bbx0, bbx1, bbz0, bbz1 = -117.5, -109.5, zc - 55.0, zc - 39.0
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#start')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-104.0, tray + 8.0, zc - 36.0), (-90.0, -12.0, zc - 20.0), (-62.0, -20.0, zc + 4.0), (slo[0] + 1.0, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#start')

    clo, chi = cm.box('#carb')
    fpx, fpy = -76.0, by0 + 6.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 22.0, fpz - 3.4), (clo[0] + 2.0, clo[1] + 1.2, clo[2] - 2.5),
            ((clo[0] + chi[0]) / 2, (clo[1] + chi[1]) / 2, clo[2] + 1.5)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    dlo, dhi = cm.box('#dist')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.26, 0.40, 0.54, 0.68)]
    plug_y = by0 + 0.5 * (by1 - by0)
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plug_x, plug_y, zb, 22.0))
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01', '#man')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#man')
    sp_y = -24.0
    exits = {s: [(-38.0, -22.0, zb + s * 40.0), (-32.0, -24.0, zc + s * 46.0), (-26.0, sp_y + 1.0, zc + s * 52.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.42 * (by1 - by0), zb, -40.0, -18.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ A: body
    hl = []
    for zz in (-52.6, 50.7):
        sx = c.hit_x(4.5, zz, -220, names=['$01'])
        hl += kp.headlight(m, (sx - 0.2, 4.5, zz), 6.3)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01')

    tl = []
    for za, zz_ in ((50.6, 59.6), (-62.0, -52.8)):
        sx = c.hit_x(12.0, (za + zz_) / 2, 300, names=['$trunk'])
        tl += kp.tail_lamp_rect(m, sx - 0.2, 1.6, 24.4, za, zz_, n=1, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$trunk')

    # ---- Bumpers: steel shells over the frame's own bumpers; chrome ones with guards
    T = cm.nodes['$01']; C = T.mean(1)
    fb_t = T[(C[:, 0] < -118) & (C[:, 1] > -17) & (C[:, 1] < -2)]
    rb_t = T[(C[:, 0] > 185) & (C[:, 1] > -17) & (C[:, 1] < -2)]
    def shell(tris, d): return np.concatenate([offset_shell(tris, d), offset_shell(tris, d)[:, ::-1]])
    k.mesh('$fbumper', [(shell(fb_t, 0.35), m.steel, 1 / 14.0)]); c.mount('$fbumper', '$01')
    k.mesh('$rbumper', [(shell(rb_t, 0.35), m.steel, 1 / 14.0)]); c.mount('$rbumper', '$01')
    fP = [(shell(fb_t, 0.75), m.chrome, 1 / 14.0)]
    fP += kp.guards(m, [(c.hit_x(-9.0, zz, -220, names=['$01']) - 0.6, zz) for zz in (zc - 22.0, zc + 22.0)], -18.0, -3.0, -1)
    k.mesh('$cbumperf', fP); c.mount('$cbumperf', '$01')
    rP = [(shell(rb_t, 0.75), m.chrome, 1 / 14.0)]
    rP += kp.guards(m, [(c.hit_x(-9.0, zz, 300, names=['$01']) + 0.6, zz) for zz in (zc - 30.0, zc + 30.0)], -18.0, -3.0, 1)
    k.mesh('$cbumperr', rP); c.mount('$cbumperr', '$01')
    fbz = (zc - 44.0, zc - 16.0, zc + 16.0, zc + 44.0)
    fbump_bolts = [(c.hit_x(-9.0, zz, -220, names=['$01']) - 0.3, -9.0, zz) for zz in fbz]
    fbump_bolts_c = [(x - 0.4, y, z) for x, y, z in fbump_bolts]
    rbz = (zc - 50.0, zc - 26.0, zc + 26.0, zc + 50.0)
    rbump_bolts = [(c.hit_x(-9.0, zz, 300, names=['$01']) + 0.3, -9.0, zz) for zz in rbz]
    rbump_bolts_c = [(x + 0.4, y, z) for x, y, z in rbump_bolts]

    # ---- Bench seat against the cab back wall, steering wheel on the driver's side
    floor_y = floor_top(20.0, zc + 30.0, start=0.0)
    xa, xb = 10.0, 33.0
    k.mesh('$fseats', kp.bench(m, zc - 42.0, zc + 42.0, floor_y, xa, xb, base_h=10.0, back_h=24.0, rake=-0.16)); c.mount('$fseats', '$01')
    seat_bolts = [(xa + 1.6, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)] + [(xb + 0.4, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)]
    rs = []; rs_bolts = []
    for zm in (zc - 22.0, zc + 22.0):
        P, b = kp.bucket(m, zm, floor_y, xa + 2.0, xb - 2.0, racing=False, w=21.0, riser=8.0); rs += P; rs_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$01')
    drv_z = zc + 22.0
    sw_c = (-12.0, 16.0, drv_z)
    sb = (-79.0, c.top_y(-79.0, zc + 49.0, names=['^01']) + 2.8, zc + 49.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.8, 0.0), [(-26.0, 5.0, drv_z + 2.0), (-46.0, -6.0, zc + 34.0), (-66.0, -13.0, zc + 46.0), sb], box_end=sb, r=12.5)
    k.mesh('$steering', P); c.mount('$steering', '^01')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -102.0, -72.0, zc, 9.5, 6.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$cabroof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$rwindow')); c.mount('$rwindowt', '$cabroof')
    # ---- Roll bar on the bed rails just behind the cab, light bar on top of it
    rbx = 58.0
    y0s = [c.top_y(rbx, zc + s * 57.0, names=['$trunk']) for s in (-1, 1)]
    ytop = 63.0
    P, roll_bolts = kp.roll_bar(m, rbx, y0s, ytop, zc, 57.0)
    k.mesh('$rollbar', P); c.mount('$rollbar', '$trunk')
    P, lbar_bolts = kp.light_bar(m, rbx, ytop + 1.5, zc, 34.0, lamps=4)
    k.mesh('$lightbar', P); c.mount('$lightbar', '$rollbar')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            brk[name] = kp.disc_brake(m, cx, cy, cz, s)
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s), [])
            brk[name + 'd'] = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01' if name[0] == 'f' else '^02')

    sw_nuts = {}
    for name, s in (('fl', -1), ('fr', 1), ('bl', -1), ('br', 1)):
        lo, hi = cm.box('^' + name + 'wheel')
        P, nuts = kp.sport_wheel(m, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, (hi[1] - lo[1]) / 2, hi[2] - lo[2] - 1.0, s)
        k.mesh('^' + name + 'wheelS', P); c.mount('^' + name + 'wheelS', '^' + name + 'brake')
        sw_nuts[name] = nuts

    # ---- Fuel tank between the frame rails ahead of the rear axle, filler to the left bed side
    tx0, tx1, tz0, tz1 = 54.0, 80.0, zc - 22.0, zc + 22.0
    ty1 = min(c.bottom_y(x, z, names=FLOOR) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    side = cm.ray((70.0, 8.0, -120.0), (0, 0, 1), names=['$blfender'])
    sz = float(side[1][2]) if side else zc - 64.0
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 9.0,
                                 filler=[(66.0, ty1 - 3.0, tz0 + 1.0), (66.0, ty1 - 1.0, tz0 - 14.0), (70.0, 4.0, sz + 8.0), (70.0, 8.0, sz + 0.6)],
                                 nbolts=2, cap_axis=(0, 0, -1))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01')

    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 54.0
        hx = (-14.0, 26.0)
        byy = [c.bottom_y(x, zz - s * 3.5, names=FLOOR) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 80.0, -18.0, 64.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$01')

    # ---- Lift kit: heavy-duty yellow rear shocks and lift blocks on the rear axle (swaps both stock shocks)
    tops, bots, axl = [], [], []
    for nd in ('^lshock', '^rshock'):
        lo, hi = cm.box(nd); x = (lo[0] + hi[0]) / 2; z = (lo[2] + hi[2]) / 2
        tops.append((x, hi[1] - 1.5, z)); bots.append((x, lo[1] + 1.5, z))
        ay = c.top_y(116.0, z + (6.0 if z < 0 else -6.0), names=['^train'])
        axl.append((116.0, ay, z + (6.0 if z < 0 else -6.0)))
    P, lift_bolts = kp.lift_shocks(m, tops, bots, axl, block_h=4.0)
    k.mesh('^liftkit', P); c.mount('^liftkit', '^train')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-12.0, zc, names=['$cabroof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-12.0, hdr_y, zc), zc)); c.mount('$dice', '$cabroof')
    ax_, az_ = 70.0, zc + 57.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$trunk']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$trunk')
    P, rack_bolts = kp.roof_rack(m, c, '$cabroof', -12.0, 34.0, zc, 30.0, cross=2)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$cabroof')
    hy1 = c.bottom_y(190.0, zc + 28.0, names=FLOOR) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 187.0, hy1, zc, 28.0, 208.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$01')

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD,
           remove=[FAN], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', Pr('Oil Pump', 'Distributor'), attach=[BLOCK], bolts=fp_bolts)
    k.part(63, 'Water Pump', 1, '#waterpump', Pr('Oil Pump'), attach=[BLOCK], remove=[FAN, 60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Distributor', scale=0.8), attach=[DIST])
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, remove=[FAN], bolts=rad_bolts, stands_for=[60])
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[FILTER], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'), attach=[BED])
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$fbumper', bump, mutex=MX_FBUMP, bolts=fbump_bolts)
    k.part(163, 'Rear Bumper', 2, '$rbumper', bump, mutex=MX_RBUMP, bolts=rbump_bolts)
    k.part(164, 'Front Seat', 2, '$fseats', Pr('Front Seats', 'Back Seats'), mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(172, 'Bucket Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, remove=[LDOOR], bolts=rs_bolts,
           stands_for=[164])
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts_c, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts_c, stands_for=[163])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[BWIN])
    k.part(177, 'Roll Bar', 2, '$rollbar', Pr('Roll Bar', 'Roll Bar Support'), custom=True, attach=[BED], remove=[178], bolts=roll_bolts)
    k.part(178, 'Light Bar', 2, '$lightbar', Pr('Spotlights', 'Roof Spots', 'Front Spots', 'Service Light'), custom=True, attach=[177], bolts=lbar_bolts)
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[BED], bolts=ant_bolts)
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
    wheel = Pr('Front Left Wheel Sport', 'Back Left Wheel Sport', 'Front Left Wheel Custom', 'Back Left Wheel Custom')
    for pid, nm, name, w, bit in ((1075, 'Front Left Wheel Sport', 'fl', FLW, MX_W1), (1076, 'Front Right Wheel Sport', 'fr', FRW, MX_W2),
                                  (1077, 'Back Left Wheel Sport', 'bl', BLW, MX_W3), (1078, 'Back Right Wheel Sport', 'br', BRW, MX_W4)):
        k.part(pid, nm, 3, '^' + name + 'wheelS', wheel, custom=True, mutex=bit, bolts=sw_nuts[name], stands_for=[w])
        k.patch(w, mutex=bit)
    k.part(1079, 'Lift Kit', 3, '^liftkit', Pr('B L Monster Shock', 'F L Monster Shock', 'Left Dual Shock'), custom=True,
           mutex=MX_LSH | MX_RSH, bolts=lift_bolts, stands_for=[LSHOCK, RSHOCK])
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB)
    k.patch(LMUF, mutex=MX_EXH); k.patch(RMUF, mutex=MX_EXH2)
    k.patch(LSHOCK, mutex=MX_LSH); k.patch(RSHOCK, mutex=MX_RSH)
    k.patch(DIST, remove_dep=[64])
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(BED, remove_dep=[161, 177, 181])
    k.patch(ROOF, remove_dep=[180, 182, 175, 176])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
