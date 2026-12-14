"""Parts kit of the Ford Bronco (folder bronco), approved list (owner, 2026-12-12), batch 3.
The Bronco is already at the job-length limit (49 stock parts, 73 stock bolts), so of the stock hidden parts it only
gets the four brakes, which the rims and the disc brake kit need (53 stock parts; the brakes carry no counted bolts,
so the bolts stay at 73). Left out for job length: radiator (and so the performance radiator), battery, fuel pump,
water pump, plug wires, fuel tank, headlights, tail lights, stock bumpers, seats and steering wheel (so no bucket
seats either). It already has a Spare Wheel, Flatbed, Roll Bar + Support, Spotlights and the monster truck set (its
own big wheels: no sport wheels, its own roll bar: none added). Its bumpers are its own unused meshes ($03 front,
$02 rear), drawn as fixed art: the chrome bumpers are shells over them. Truck parts: lift kit (swaps both rear
shocks), light bar on its roll bar. No rear spoiler, no nitrous.
Full-range pass (owner, 2026-12-13: realistic bolt counts, job timers grow with the work, no job-length cap): the
stock systems left out before are in now: radiator (and the performance radiator), battery, water pump, fuel pump,
plug wires, fuel tank (to the left of the drive shaft), round headlights, tail lights, steel bumper shells over its
bumper art (the chrome ones swap them), front bench, back bench, steering wheel, and bucket seats as the upgrade.
Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp

SHOTS = {
    71: {'look': (-92, 20, 0, 55), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-80, -14, -10, 150), 'camera': '97,40,0', 'tab': 1},
    170: {'look': (-100, 44, 0, 110), 'camera': '230,50,0'},
    173: {'look': (-140, -12, 0, 120), 'camera': '254,15,0'},
    174: {'look': (164, -12, 0, 120), 'camera': '-60,15,0'},
    175: {'look': (-32, 54, 0, 150), 'camera': '230,40,0', 'parts': '+175,-111'},
    178: {'look': (64, 88, 0, 150), 'camera': '230,30,0', 'parts': '+117,+178'},
    180: {'look': (-12, 64, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (140, 75, 45, 150), 'camera': '-90,25,0'},
    182: {'look': (105, 85, 0, 170), 'camera': '40,70,0'},
    1072: {'look': (-10, -28, -62, 140), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1079: {'look': (104, -6, -30, 90), 'camera': '-60,10,0', 'tab': 3},
    1080: {'look': (165, -24, 0, 110), 'camera': '-30,10,0', 'tab': 0},
    60: {'look': (-128, 6, 0, 80), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-128, 6, 0, 80), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-106, 12, -50, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-100, -4, -20, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-120, -2, 0, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-90, 20, 0, 90), 'camera': '330,60,0', 'tab': 1},
    160: {'look': (-136, 10, 0, 130), 'camera': '254,15,0'},
    161: {'look': (160, 8, 0, 120), 'camera': '-60,15,0'},
    162: {'look': (-140, -12, 0, 120), 'camera': '254,15,0'},
    163: {'look': (164, -12, 0, 120), 'camera': '-60,15,0'},
    164: {'look': (28, -6, 0, 110), 'camera': '60,60,0', 'parts': '+164,-110,-112,-101,-102'},
    165: {'look': (64, -6, 0, 110), 'camera': '60,60,0', 'parts': '+165,-110,-112,-101,-102'},
    166: {'look': (-6, 15, 22, 80), 'camera': '40,40,0', 'parts': '+166,-110,-102,-111'},
    172: {'look': (28, -6, 0, 110), 'camera': '60,60,0', 'parts': '+172,-110,-112,-101,-102'},
    1064: {'look': (46, -26, -38, 110), 'camera': '430,10,0', 'tab': 3},
}

BLOCK, INTAKE, CARB, DIST, AIR, FAN = 0, 4, 5, 7, 8, 10
LDOOR, TRUNK = 101, 113
HOOD, CABROOF, WSCREEN, CABREAR, ROLLBAR = 103, 110, 111, 112, 117
FLW, FRW, BLW, BRW, BLSHOCK, BRSHOCK = 1001, 1002, 1003, 1004, 1007, 1008

(MX_CARB, MX_BLB, MX_BRB, MX_FWIN, MX_LSH, MX_RSH, MX_RAD, MX_FBUMP, MX_RBUMP, MX_SEAT) = (1 << b for b in range(10, 20))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    BODY = ['$01']

    # ================================================================ A: engine bay (full-range pass)
    rx0, rx1 = -129.5, -126.0
    rz0, rz1 = zc - 26.0, zc + 26.0
    rfloor = max(c.top_y(x, z, names=BODY, start=20.0) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 27.0
    ilo, ihi = cm.box('#intake')
    wp_y, wp_z = -2.0, zc
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    top_hose = [(-124.0, ry1 + 1.6, zc + 6.0), (-120.0, 20.0, zb + 6.0), (ilo[0] + 0.4, 13.0, zb + 6.0)]
    bot = [(rx1 + 3.0, ry0 - 1.6, zc - 18.0), (wp_x - 9.0, wp_y - 8.0, wp_z - 8.0), (wp_x - 3.5, wp_y - 4.6, wp_z - 3.0)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01', '#intake')
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01', '#intake')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    # ---- Battery on the left inner fender ledge, cables to the starter and the body
    bbx0, bbx1, bbz0, bbz1 = -110.0, -100.0, zc - 56.0, zc - 44.0
    tray = max(c.top_y(x, z, names=BODY, start=30.0) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-96.0, tray + 8.0, zc - 40.0), (-86.0, -6.0, zc - 20.0), (slo[0] + 1.0, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#starter')

    clo, chi = cm.box('#carb')
    fpx, fpy = -100.0, -4.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 18.0, fpz - 3.4), (clo[0] + 2.0, clo[1] + 1.2, clo[2] - 2.5),
            ((clo[0] + chi[0]) / 2, (clo[1] + chi[1]) / 2, clo[2] + 1.5)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    # ================================================================ B: engine upgrades
    clo, chi = cm.box('#carb')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.22, 0.38, 0.54, 0.70)]
    dlo, dhi = cm.box('#dist')
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plug_x,
                                       by0 + 0.5 * (by1 - by0), zb, 22.0))
    c.mount('#plugwires', '#dist', '#block')
    sp_y = -26.0
    exits = {s: [(-50.0, -16.0, zb + s * 40.0), (-44.0, -22.0, zc + s * 50.0), (-38.0, sp_y + 1.0, zc + s * 58.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.45 * (by1 - by0), zb, -54.0, -14.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -110.0, -78.0, zc, 10.5, 6.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$wscreen')); c.mount('$fwindowt', '$cabroof')
    fb = kp.shell_over(m, c, '$03', m.chrome, 0.6)
    fb += kp.guards(m, [(c.hit_x(-12.0, zz, -220, names=['$03']) - 0.6, zz) for zz in (zc - 24.0, zc + 24.0)], -17.0, -6.0, -1)
    k.mesh('$cbumperf', fb); c.mount('$cbumperf', '$03')
    rb = kp.shell_over(m, c, '$02', m.chrome, 0.6)
    rb += kp.guards(m, [(c.hit_x(-12.0, zz, 260, names=['$02']) + 0.6, zz) for zz in (zc - 30.0, zc + 30.0)], -15.0, -8.0, 1)
    k.mesh('$cbumperr', rb); c.mount('$cbumperr', '$02')
    fbump_bolts = [(c.hit_x(-12.0, z, -220, names=['$03']) - 0.6, -12.0, z) for z in (zc - 44.0, zc + 44.0)]
    rbump_bolts = [(c.hit_x(-12.0, z, 260, names=['$02']) + 0.6, -12.0, z) for z in (zc - 46.0, zc + 46.0)]
    k.mesh('$fbumper', kp.shell_over(m, c, '$03', m.steel, 0.35)); c.mount('$fbumper', '$03')
    k.mesh('$rbumper', kp.shell_over(m, c, '$02', m.steel, 0.35)); c.mount('$rbumper', '$02')
    fbump_bolts_s = [(x + 0.25, y, z) for x, y, z in fbump_bolts]
    rbump_bolts_s = [(x - 0.25, y, z) for x, y, z in rbump_bolts]

    # ---- Lamps: round headlights in the grille ends, small tail lamps on the back corners
    hl = []
    for zz in (zc - 45.0, zc + 45.0):
        sx = c.hit_x(10.0, zz, -220, names=BODY)
        hl += kp.headlight(m, (sx - 0.2, 10.0, zz), 6.0)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01')
    tl = []
    for za, zz_ in ((zc - 56.0, zc - 49.0), (zc + 49.0, zc + 56.0)):
        sx = c.hit_x(7.0, (za + zz_) / 2, 300, names=['$trunk'])
        tl += kp.tail_lamp_rect(m, sx - 0.2, 0.0, 14.0, za, zz_, n=1, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$trunk')

    # ---- Front bench, back bench, steering wheel on the driver's side
    floor_y = c.top_y(10.0, zc + 30.0, names=BODY, start=30.0)
    xa, xb = 16.0, 39.0
    k.mesh('$fseats', kp.bench(m, zc - 42.0, zc + 42.0, floor_y, xa, xb, base_h=10.0, back_h=24.0, rake=-0.16)); c.mount('$fseats', '$01')
    seat_bolts = [(xa + 1.6, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)] + [(xb + 0.4, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)]
    xa2, xb2 = 52.0, 75.0
    k.mesh('$bseats', kp.bench(m, zc - 42.0, zc + 42.0, floor_y, xa2, xb2, base_h=10.0, back_h=24.0, rake=-0.16)); c.mount('$bseats', '$01')
    bseat_bolts = [(xa2 + 1.6, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)] + [(xb2 + 0.4, floor_y + 1.5, z) for z in (zc - 38.0, zc + 38.0)]
    rs = []; rs_bolts = []
    for zm in (zc - 22.0, zc + 22.0):
        P, b = kp.bucket(m, zm, floor_y, xa + 2.0, xb - 2.0, racing=False, w=21.0, riser=8.0); rs += P; rs_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$01')
    drv_z = zc + 22.0
    sw_c = (-6.0, floor_y + 35.5, drv_z)
    sb = (-74.0, c.top_y(-74.0, zc + 40.0, names=BODY, start=20.0) + 2.8, zc + 40.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.8, 0.0), [(-20.0, floor_y + 24.0, drv_z + 2.0), (-40.0, floor_y + 13.0, zc + 32.0),
                                                        (-58.0, floor_y + 7.0, zc + 38.0), sb], box_end=sb, r=12.5)
    k.mesh('$steering', P); c.mount('$steering', '$01')

    rlo, rhi = cm.box('$rail')
    lbx = (rlo[0] + rhi[0]) / 2
    P, lbar_bolts = kp.light_bar(m, lbx, rhi[1] - 1.0, zc, 34.0, lamps=4)
    k.mesh('$lightbar', P); c.mount('$lightbar', '$rail')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        link = kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^faxle', inboard=s)
        if front:
            P, b = kp.disc_brake(m, cx, cy, cz, s, R=12.5)
            brk[name] = (P + link, [])
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=13.0) + link, [])
            P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=12.5)
            brk[name + 'd'] = (P + link, b)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^faxle')

    # ---- Fuel tank under the floor left of the drive shaft, filler out to the left side
    tx0, tx1, tz0, tz1 = 32.0, 60.0, zc - 54.0, zc - 26.0
    ty1 = min(c.bottom_y(x, z, names=BODY) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    side = cm.ray((46.0, -8.0, -120.0), (0, 0, 1), names=BODY + ['$blfender'])
    sz = float(side[1][2]) if side else zc - 64.0
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 8.0,
                                 filler=[(46.0, ty1 - 3.0, tz0 + 1.0), (46.0, ty1 - 2.0, sz + 6.0), (46.0, -8.0, sz + 0.6)],
                                 nbolts=2, cap_axis=(0, 0, -1))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01')

    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 60.0
        hx = (-30.0, 30.0)
        byy = [c.bottom_y(x, zz - s * 5.0, names=BODY) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 44.0, -32.0, 34.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$01')

    tops, bots, axl = [], [], []
    for nd in ('^blshock', '^brshock'):
        lo, hi = cm.box(nd); x = (lo[0] + hi[0]) / 2; z = (lo[2] + hi[2]) / 2
        tops.append((x, hi[1] - 1.5, z)); bots.append((x, lo[1] + 1.5, z))
        zi = z + (7.0 if z < 0 else -7.0)
        axl.append((100.0, c.top_y(100.0, zi, names=['^faxle']), zi))
    P, lift_bolts = kp.lift_shocks(m, tops, bots, axl, block_h=4.0)
    k.mesh('^liftkit', P); c.mount('^liftkit', '^faxle')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-8.0, zc, names=['$cabroof'], start=40.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-8.0, hdr_y, zc), zc)); c.mount('$dice', '$cabroof')
    ax_, az_ = 140.0, zc + 50.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$cabrear']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$cabrear')
    P, rack_bolts = kp.roof_rack(m, c, '$cabrear', 80.0, 136.0, zc, 34.0, cross=3)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$cabrear')
    hy1 = c.bottom_y(150.0, zc, names=BODY) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 146.0, hy1, zc, 26.0, 176.0)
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
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'), attach=[TRUNK])
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$fbumper', bump, mutex=MX_FBUMP, bolts=fbump_bolts_s)
    k.part(163, 'Rear Bumper', 2, '$rbumper', bump, mutex=MX_RBUMP, bolts=rbump_bolts_s)
    k.part(164, 'Front Seat', 2, '$fseats', Pr('Front Seats', 'Back Seats'), mutex=MX_SEAT, remove=[LDOOR], bolts=seat_bolts)
    k.part(165, 'Back Seat', 2, '$bseats', Pr('Back Seats', 'Front Seats'), remove=[TRUNK], bolts=bseat_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(172, 'Bucket Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, remove=[LDOOR], bolts=rs_bolts,
           stands_for=[164])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'), bolts=tank_bolts)
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[AIR], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts, stands_for=[163])
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', Pr('Front Windshield Tinted', 'Back Windshield Tinted'), custom=True,
           mutex=MX_FWIN, attach=[CABROOF], stands_for=[WSCREEN])
    k.part(178, 'Light Bar', 2, '$lightbar', Pr('Spotlights', 'Roof Spots', 'Front Spots', 'Service Light'), custom=True, attach=[ROLLBAR], bolts=lbar_bolts)
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[CABROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[CABREAR], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[CABREAR], bolts=rack_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.3), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1079, 'Lift Kit', 3, '^liftkit', Pr('B L Monster Shock', 'F L Monster Shock', 'Left Dual Shock'), custom=True,
           mutex=MX_LSH | MX_RSH, bolts=lift_bolts, stands_for=[BLSHOCK, BRSHOCK])
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB)
    k.patch(BLSHOCK, mutex=MX_LSH); k.patch(BRSHOCK, mutex=MX_RSH)
    k.patch(WSCREEN, mutex=MX_FWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(ROLLBAR, remove_dep=[178])
    k.patch(CABROOF, remove_dep=[175, 180])
    k.patch(CABREAR, remove_dep=[181, 182])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
    k.patch(DIST, remove_dep=[64])
    k.patch(TRUNK, remove_dep=[161])
