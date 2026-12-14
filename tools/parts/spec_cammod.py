"""Parts kit of the CamMod (folder cammod), approved list (owner, 2026-12-12), batch 2.
The CamMod comes with no custom parts at all and no seats or steering wheel, so it gets the full set: stock
seats and steering wheel, sport wheels (it has no custom wheels), nitrous (muscle car). Left out: front and rear
bumpers and chrome bumpers (the CamMod's nose and tail are smooth one-piece panels with no bumper in its art).
Car space of the Enhanced remodel (x front negative, y up, z left negative as the docs say; in the game view -z is
the car's right, so the driver sits on +z)."""
import math
import numpy as np
import kitparts as kp
from kitlib import rbox, cyl, tube, xf, rot

SHOTS = {
    60: {'look': (-122, -8, -10, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-122, -8, -10, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-130, -16, -44, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-96, -10, -20, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-112, -6, -16, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-88, 4, 0, 85), 'camera': '330,60,0', 'tab': 1},
    71: {'look': (-87, 10, 0, 60), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-85, -16, -10, 140), 'camera': '97,40,0', 'tab': 1},
    73: {'look': (160, -18, 28, 70), 'camera': '-40,80,0', 'tab': 0, 'parts': '+73,-105'},
    74: {'look': (20, 0, 20, 230), 'camera': '450,60,0', 'tab': 1, 'parts': '+73,+74'},
    160: {'look': (-150, 0, 0, 110), 'camera': '254,15,0'},
    161: {'look': (180, 8, 0, 100), 'camera': '-60,15,0'},
    164: {'look': (10, -8, 0, 110), 'camera': '60,60,0', 'parts': '+164,-108,-106,-107,-109'},
    172: {'look': (10, -8, 0, 110), 'camera': '60,60,0', 'parts': '+172,-108,-106,-107,-109'},
    165: {'look': (70, -8, 0, 110), 'camera': '60,60,0', 'parts': '+165,-108,-106,-107,-110'},
    166: {'look': (-20, 6, 22, 75), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    170: {'look': (-95, 24, 0, 110), 'camera': '230,50,0'},
    171: {'look': (172, 22, 0, 140), 'camera': '-40,45,0'},
    175: {'look': (-20, 32, 0, 160), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (115, 34, 0, 150), 'camera': '-60,40,0', 'parts': '+176,-110'},
    180: {'look': (-1, 32, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (162, 30, 20, 140), 'camera': '-90,25,0'},
    182: {'look': (45, 46, 0, 200), 'camera': '40,70,0'},
    1064: {'look': (158, -26, 0, 120), 'camera': '-60,15,0', 'tab': 3},
    1072: {'look': (20, -28, -62, 120), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (185, -24, 0, 100), 'camera': '-30,10,0', 'tab': 0},
}

BLOCK, CARB, INTAKE, DIST, FILTER, FAN = 0, 5, 4, 7, 8, 10
HOOD, TRUNK, LDOOR, RDOOR, ROOF, FWIN, BWIN = 104, 105, 106, 107, 108, 109, 110
FLW, FRW, BLW, BRW, LMUF, RMUF = 1004, 1005, 1006, 1007, 1003, 1002

(MX_RAD, MX_CARB, MX_EXH, MX_BLB, MX_BRB, MX_SEAT, MX_EXH2, MX_FWIN, MX_BWIN,
 MX_W1, MX_W2, MX_W3, MX_W4) = (1 << b for b in range(10, 23))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FLOOR = ['$02', '$01&']
    def floor_top(x, z, start=10.0): return c.top_y(x, z, names=FLOOR, start=start)

    # ================================================================ A: engine bay
    rx0, rx1 = -127.0, -123.4
    rz0, rz1 = zc - 27.0, zc + 27.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 16.0
    inlo, inhi = cm.box('#intake')
    wp_z = zb - 14.5; wp_y = -5.0
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    top_hose = [(-117.0, ry1 + 2.6, zc + 8.0), (-111.5, 6.0, zb + 6.0), (inlo[0] + 0.4, 4.0, zb + 5.0)]
    bot = [(rx1 + 4.0, ry0 - 1.6, zc - 20.0), (wp_x - 7.0, wp_y - 6.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$02', '#intake')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 4)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    bbx0, bbx1, bbz0, bbz1 = -136.0, -124.5, zc - 49.5, zc - 35.5
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-118.0, tray + 6.0, zc - 36.0), (-100.0, tray + 2.0, zc - 20.0), (-82.0, -24.0, zc - 2.0), (slo[0] - 0.2, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.5, tray + 0.6, bbz0 - 2.0)], nbolts=2)
    k.mesh('#battery', P); c.mount('#battery', '$02', '#starter')

    clo, chi = cm.box('#carb')
    fpx, fpy = -95.0, by0 + 6.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 13.0, fpz - 3.4), (clo[0] + 2.0, clo[1] + 1.2, clo[2] - 2.5),
            ((clo[0] + chi[0]) / 2, (clo[1] + chi[1]) / 2, clo[2] + 1.5)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    dlo, dhi = cm.box('#dist')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.20, 0.38, 0.56, 0.74)]
    plug_y = by0 + 0.6 * (by1 - by0)
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plug_x, plug_y, zb, 17.0))
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$02', '#intake')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    sp_y = -35.0
    exits = {s: [(-58.0, -26.0, zb + s * 38.0), (-52.0, -31.0, zc + s * 46.0), (-46.0, sp_y + 1.5, zc + s * 53.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.48 * (by1 - by0), zb, -62.0, -20.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    nb_x = 160.0
    nfloor = floor_top(nb_x, zc + 30.0)
    P, nb_bolts = kp.nitrous_bottle(m, (nb_x, nfloor + 4.8, zc + 16.0), 22.0, 3.6, axis=(0, 0, 1))
    k.mesh('#nitrous', P); c.mount('#nitrous', '$02')
    nl = [(nb_x, nfloor + 4.8, zc + 40.6), (nb_x - 6, nfloor + 3.0, zc + 41.0), (140.0, -28.0, zc + 30.0), (90.0, -20.0, zc + 26.0),
          (-30.0, -20.0, zc + 24.0), (-60.0, -12.0, zc + 18.0), (-72.0, 8.0, zc + 10.0), (chi[0] - 1.5, (clo[1] + chi[1]) / 2, zc + 1.0)]
    k.mesh('#nitrolines', kp.nitrous_lines(m, nl)); c.mount('#nitrolines', '#nitrous', '#carb')

    # ================================================================ A: body
    hl = []
    for zz in (-47.5, -32.7, 29.8, 45.0):
        sx = c.hit_x(-1.0, zz, -220, names=['$01'])
        hl += kp.headlight_rect(m, (sx - 0.1, -1.0, zz), 12.4, 10.0)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01')

    tl = []
    for za, zz_ in ((4.0, 60.0), (-62.0, -6.0)):
        sx = c.hit_x(9.0, (za + zz_) / 2, 300, names=['$03'])
        tl += kp.tail_lamp_rect(m, sx - 0.2, 2.8, 16.2, za, zz_, n=3, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$03')

    # ---- Seats: low-back front buckets, rear bench (black pleated vinyl), steering wheel on the driver's side
    floor_y = floor_top(10.0, zc + 23.0, start=0.0)
    fs = []; seat_bolts = []; rs = []
    for zm in (zc - 23.0, zc + 23.0):
        P, b = kp.bucket(m, zm, floor_y, -6.0, 20.0, w=20.0); fs += P; seat_bolts += b
        P, _ = kp.bucket(m, zm, floor_y, -6.0, 20.0, racing=True, w=20.0); rs += P
    k.mesh('$fseats', fs); c.mount('$fseats', '$02')
    k.mesh('$rseats', rs); c.mount('$rseats', '$02')
    by_ = floor_top(60.0, zc, start=0.0)
    k.mesh('$bseat', kp.bench(m, zc - 40.0, zc + 40.0, by_, 58.0, 80.0, back_h=22.0)); c.mount('$bseat', '$02')
    drv_z = zc + 23.0
    sw_c = (-21.0, 9.5, drv_z)
    sb = (-91.0, c.top_y(-91.0, zc + 48.5, names=['^01']) + 2.8, zc + 48.5)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.62, 0.0), [(-34.0, 1.0, drv_z + 2.0), (-55.0, -8.0, zc + 34.0), (-78.0, -11.0, zc + 46.0), sb], box_end=sb)
    k.mesh('$steering', P); c.mount('$steering', '^01')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood&', -112.0, -84.0, zc, 9.5, 6.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood&')
    P, spoiler_bolts = kp.spoiler(m, c, '$trunk', 170.0, 27.0, zc, 48.0, 32.0)
    k.mesh('$spoiler', P); c.mount('$spoiler', '$trunk')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$bwindowt', kp.tinted(m, cm, '$bwindow')); c.mount('$bwindowt', '$roof')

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
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01' if name[0] == 'f' else '^train')

    # ---- Sport wheels: wide tires on polished 5-spoke rims, in the stock wheels' places
    sw_nuts = {}
    for name, s in (('fl', -1), ('fr', 1), ('bl', -1), ('br', 1)):
        lo, hi = cm.box('^' + name + 'wheel')
        P, nuts = kp.sport_wheel(m, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, (hi[1] - lo[1]) / 2, hi[2] - lo[2] - 1.0, s)
        k.mesh('^' + name + 'wheelS', P); c.mount('^' + name + 'wheelS', '^' + name + 'brake')
        sw_nuts[name] = nuts

    tx0, tx1 = 144.0, 170.0
    tz0, tz1 = zc - 26.0, zc + 26.0
    yb0 = c.bottom_y(tx0 + 2, zc, names=FLOOR); yb1 = c.bottom_y(tx1 - 2, zc, names=FLOOR)
    ang = math.atan2(yb1 - yb0, (tx1 - 2) - (tx0 + 2))
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, 0.0, 7.0, nbolts=2)
    piv = (tx0 + 2, 0.0, 0.0)
    P = [(xf(t, rot('z', ang), (0, yb0 + 0.1, 0), pivot=piv), mm, uv) for t, mm, uv in P]
    tank_bolts = [tuple(xf(np.array([[b, b, b]]), rot('z', ang), (0, yb0 + 0.1, 0), pivot=piv)[0, 0]) for b in tank_bolts]
    capx = c.hit_x(-4.0, zc, 300, names=['$03'])
    P.append((tube([(tx1 - 4, yb1 - 2.0, zc), (tx1 + 5, -16.0, zc), (capx - 4.0, -4.5, zc), (capx - 0.6, -4.0, zc)], 1.4), m.steel, None))
    P.append((cyl((capx - 0.8, -4.0, zc), (1, 0, 0), 2.6, 1.4, fillet=0.5), m.chrome, None))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$02', '$03')

    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 56.0
        hx = (-20.0, 40.0)
        byy = [c.bottom_y(x, zz - s * 3.5, names=FLOOR) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 74.0, -26.0, 56.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$02')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(1.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (1.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = 160.0, zc + 22.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$trunk']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$trunk')
    P, rack_bolts = kp.roof_rack(m, c, '$roof', 16.0, 78.0, zc, 30.0)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$roof')
    hy1 = c.bottom_y(170.0, zc, names=FLOOR) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 167.0, hy1, zc, 28.0, 193.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$02')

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
           attach=[INTAKE], remove=[FILTER, 74], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(73, 'Nitrous Bottle', 1, '#nitrous', Pr('HotRod Blower', 'Hemi Turbocharger & Blower', 'Intake Tubing'), custom=True,
           remove=[TRUNK, 74], bolts=nb_bolts)
    k.part(74, 'Nitrous Lines', 1, '#nitrolines', Pr('Performance Air Filter', 'Air Filter', 'Distributor'), custom=True, attach=[73, CARB])
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'))
    k.part(164, 'Front Seats', 2, '$fseats', Pr('Front Seats'), mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts)
    k.part(165, 'Back Seat', 2, '$bseat', Pr('Back Seats', 'Seats'), remove=[LDOOR])
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(171, 'Rear Spoiler', 2, '$spoiler', Pr('Spoiler', scale=1.5), custom=True, attach=[TRUNK], bolts=spoiler_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts,
           stands_for=[164])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$bwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[BWIN])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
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
    wheel = Pr('Front Left Wheel Sport', 'Back Left Wheel Sport', 'Front Left Wheel Custom', 'Back Left Wheel Custom')
    for pid, nm, name, w, bit in ((1075, 'Front Left Wheel Sport', 'fl', FLW, MX_W1), (1076, 'Front Right Wheel Sport', 'fr', FRW, MX_W2),
                                  (1077, 'Back Left Wheel Sport', 'bl', BLW, MX_W3), (1078, 'Back Right Wheel Sport', 'br', BRW, MX_W4)):
        k.part(pid, nm, 3, '^' + name + 'wheelS', wheel, custom=True, mutex=bit, bolts=sw_nuts[name], stands_for=[w])
        k.patch(w, mutex=bit)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB, remove_dep=[74])
    k.patch(LMUF, mutex=MX_EXH); k.patch(RMUF, mutex=MX_EXH2)
    k.patch(DIST, remove_dep=[64])
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(TRUNK, remove_dep=[171, 181])
    k.patch(ROOF, remove_dep=[180, 182, 175, 176])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
