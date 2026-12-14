"""Parts kit of the 1987 Ford Escort hatchback (folder escort), approved list (owner, 2026-12-12), batch 3.
The Escort already has Front/Back Seats, a Spoiler, Sport wheels and a Sports Exhaust, so the kit leaves those out.
Skipped as making no sense on it: 4-barrel carb (fuel injected: no carb), side pipes (front-drive economy hatch),
chrome bumpers (plastic bumpers), nitrous (owner: muscle cars only), truck parts. The bumpers are the car's own unused
meshes ($03 front, $04 rear), now stock parts. Transverse 4-cylinder: intake and exhaust on the firewall side,
distributor at the gearbox end, plugs along the front of the head.
Full-range pass (owner, 2026-12-13): the electric fuel pump on the tank (it is fuel injected, so the pump lives at
the tank; the tank has to come down past it), a cold air intake (cone filter) as the intake upgrade, and body-color
sport bumpers over its plastic ones as the bumper upgrade.
Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp
from kitlib import cyl, tube, lathe

SHOTS = {
    60: {'look': (-120, -6, -2, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-120, -6, -2, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-115, -14, -46, 60), 'camera': '300,40,0', 'tab': 1},
    63: {'look': (-106, -6, 10, 50), 'camera': '254,30,0', 'tab': 1},
    64: {'look': (-100, 12, 0, 70), 'camera': '254,60,0', 'tab': 1},
    72: {'look': (-80, -10, 4, 70), 'camera': '-60,40,0', 'tab': 1},
    160: {'look': (-135, 3, -2, 110), 'camera': '254,15,0'},
    161: {'look': (155, 9, -2, 110), 'camera': '-60,15,0'},
    162: {'look': (-140, -9, -2, 110), 'camera': '254,15,0'},
    163: {'look': (158, -8, -2, 110), 'camera': '-60,15,0'},
    166: {'look': (-30, 4, 19, 70), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    172: {'look': (0, -8, -2, 110), 'camera': '60,60,0', 'parts': '+172,-108,-106,-107,-109'},
    170: {'look': (-85, 22, -2, 110), 'camera': '230,50,0'},
    175: {'look': (-26, 40, -2, 150), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (118, 40, -2, 150), 'camera': '-60,40,0', 'parts': '+176,-110'},
    180: {'look': (-10, 44, -2, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (130, 40, 40, 150), 'camera': '-90,25,0'},
    182: {'look': (40, 60, -2, 170), 'camera': '40,70,0'},
    1064: {'look': (53, -28, -2, 120), 'camera': '430,10,0', 'tab': 3},
    1080: {'look': (160, -18, -2, 110), 'camera': '-30,10,0', 'tab': 0},
}

BLOCK, MAN, DIST, VALCOV, FAN = 0, 4, 7, 8, 10
HOOD, TRUNK, ROOF, FWIN, BWIN, FSEATS = 104, 105, 108, 109, 110, 116
FLW, FRW, BLW, BRW = 1004, 1005, 1006, 1007

(MX_RAD, MX_BLB, MX_BRB, MX_SEAT, MX_FBUMP, MX_RBUMP, MX_FWIN, MX_BWIN) = (1 << b for b in range(10, 18))
MAN_ID = 4


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block')
    FLOOR = ['$01']
    def floor_top(x, z, start=0.0): return c.top_y(x, z, names=FLOOR, start=start)

    # ================================================================ A: engine bay
    # ---- Radiator across the front of the bay (the hood comes down low here), hoses to the head and the pump
    rx0, rx1 = -128.0, -124.5
    rz0, rz1 = zc - 26.0, zc + 26.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 8.5
    wp_x, wp_y, wp_z = c.hit_x(-6.0, 10.0, -220, names=['#block']) - 0.2, -6.0, 10.0
    head_x = c.hit_x(12.0, 0.0, -220, names=['#valcov'])
    top_hose = [(-118.0, ry1 + 2.6, zc + 4.0), (-110.0, 12.5, 1.0), (head_x - 0.3, 12.0, 0.0)]
    bot_hose = [(rx1 + 3.0, ry0 - 1.6, zc + 14.0), (wp_x - 9.0, wp_y - 6.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot_hose, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01', '#valcov')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    # ---- Battery: front corner of the bay on the gearbox side, cable to the starter
    bbx0, bbx1, bbz0, bbz1 = -121.0, -110.0, zc - 50.0, zc - 38.0
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-112.0, tray + 9.0, bbz1 + 3.0), (-108.0, tray + 2.0, -24.0), (slo[0] + 0.4, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx0 - 1.0, tray + 9.0, bbz0 - 2.0), (bbx0 - 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1, height=11.0)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#starter')

    # ---- Spark plug wires: distributor at the gearbox end, 4 plugs along the front of the head
    dlo, dhi = cm.box('#dist')
    cyl_z = [blo[2] + (bhi[2] - blo[2]) * (i + 0.5) / 4 for i in range(4)]
    plugs = [((c.hit_x(13.0, z, -220, names=['#valcov']) - 0.1, 13.0, z), (-1.0, 0.35, 0.0)) for z in cyl_z]
    k.mesh('#plugwires', kp.plug_wires_inline(m, ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plugs))
    c.mount('#plugwires', '#dist', '#valcov')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01', '#valcov')
    ports = [(c.hit_x(-5.0, z, 220, names=['#block']) + 0.1, -5.0, z) for z in cyl_z]
    P, hdr_bolts, _ = kp.headers_ports(m, ports, (1, 0, 0), (-75.0, -19.0, zc + 6.0), [(-71.0, -24.0, zc + 11.0), (-68.0, -26.5, 15.0)])
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ A: body
    hl = []
    for za, zb_ in ((zc + 26.0, zc + 40.0), (zc - 40.0, zc - 26.0)):
        hl += kp.surface_lamp(m, c, ['$01'], -220, -2.0, 7.5, za, zb_, m.hlens)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01')
    tl = []
    for za, zb_ in ((zc + 22.0, zc + 50.0), (zc - 50.0, zc - 22.0)):
        tl += kp.surface_lamp(m, c, ['$02'], 260, 3.5, 14.5, za, zb_, m.tlens, uv_scale=lambda P_, N_: np.column_stack([P_[:, 2] / 4.0, P_[:, 1] / 3.0]))
    k.mesh('$taillights', tl); c.mount('$taillights', '$02')
    fbump_bolts = [(c.hit_x(-10.0, z, -220, names=['$03']) + 0.2, -10.0, z) for z in (zc - 30.0, zc + 30.0)]
    rbump_bolts = [(c.hit_x(-9.0, z, 260, names=['$04']) - 0.2, -9.0, z) for z in (zc - 34.0, zc + 34.0)]
    # sport bumpers: body-color shells over the plastic ones (the bumper upgrade)
    k.mesh('$sbumperf', kp.shell_over(m, c, '$03', m.paint, 0.6)); c.mount('$sbumperf', '$03')
    k.mesh('$sbumperr', kp.shell_over(m, c, '$04', m.paint, 0.6)); c.mount('$sbumperr', '$04')

    # ---- Steering wheel in front of the driver (+z), column down to the floor at the firewall
    floor_y = floor_top(0.0, zc + 20.0)
    drv_z = zc + 21.0
    sw_c = (-30.0, 9.0, drv_z)
    fy = floor_top(-41.0, drv_z - 4.0)
    sb = (-41.0, fy + 2.6, drv_z - 4.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.75, 0.0), [(-37.0, 2.0, drv_z), (-40.0, -10.0, drv_z - 3.0), sb], box_end=sb, r=11.0)
    k.mesh('$steering', P); c.mount('$steering', '$01')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -100.0, -72.0, zc, 9.0, 5.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    rs = []; seat_bolts = []
    for zm in (zc - 21.0, zc + 21.0):
        P, b = kp.bucket(m, zm, floor_y, -16.0, 8.0, racing=True, riser=8.0)
        rs += P; seat_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$01')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$rwindow')); c.mount('$rwindowt', '$trunk&')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            brk[name] = kp.disc_brake(m, cx, cy, cz, s, R=11.0)
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=11.4), [])
            P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=10.6)
            brk[name + 'd'] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^01', inboard=s), b)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01')

    # ---- Fuel tank under the rear seat, ahead of the rear axle, clear of the exhaust (right side)
    tx0, tx1, tz0, tz1 = 40.0, 66.0, zc - 36.0, zc + 12.0
    ty1 = min(c.bottom_y(x, z, names=FLOOR) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 7.5, nbolts=2)
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01')
    # electric pump module on the tank's left end, feed line forward along the floor
    pmx, pmy = (tx0 + tx1) / 2, ty1 - 3.8
    fp_P = [(cyl((pmx, pmy, tz0 + 0.2), (0, 0, -1), 3.0, 2.4, fillet=0.4), m.black, None),
            (cyl((pmx, pmy, tz0 - 2.2), (0, 0, -1), 1.6, 1.2, fillet=0.2), m.steel, None),
            (tube([(pmx + 1.0, pmy + 1.0, tz0 - 2.8), (pmx - 4.0, ty1 - 1.0, tz0 - 4.0), (tx0 - 40.0, ty1 - 1.0, tz0 - 4.0)], 0.5), m.rubber, None)]
    k.mesh('^fuelpump', fp_P); c.mount('^fuelpump', '^fueltank')
    fp_bolts = [(pmx + 2.2 * a, pmy + 2.2 * b, tz0 - 0.3) for a, b in ((1, 0), (-1, 0))]

    # ---- Cold air intake: a tube off the manifold's left end to a cone filter in the left front corner
    mlo, mhi = cm.box('#man')
    s0 = (mlo[0] + 5.0, c.top_y(mlo[0] + 5.0, 0.0, names=['#man'], start=40.0) - 0.4, 0.0)   # the throttle body on top
    tip = (mlo[0] - 26.0, mhi[1] - 2.0, mlo[2] - 10.0)
    ci_P = [(tube([s0, (s0[0], s0[1] + 3.0, s0[2]), (mlo[0] - 6.0, s0[1] + 3.0, mlo[2] - 2.0), tip], 2.0), m.alu, None),
            (lathe([(0, 0), (3.2, 0), (4.6, 1.0), (4.6, 7.0), (3.0, 8.0), (0, 8.2)], tip, (-1, 0, 0), 22), m.red, None)]
    k.mesh('#coldair', ci_P); c.mount('#coldair', '#man')
    ci_bolts = [(s0[0], s0[1] + 0.4, s0[2])]

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-6.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-6.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = 128.0, zc + 44.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$02']), az_, length=50.0)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$02')
    P, rack_bolts = kp.roof_rack(m, c, '$roof', 12.0, 72.0, zc, 30.0, cross=3)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$roof')
    hy1 = c.bottom_y(146.0, zc, names=['$02']) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 141.0, hy1, zc, 26.0, 170.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$02')

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD, bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(63, 'Water Pump', 1, '#waterpump', Pr('Oil Pump'), attach=[BLOCK], remove=[60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Distributor', scale=0.8), attach=[DIST])
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, bolts=rad_bolts, stands_for=[60])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler', scale=0.8), custom=True,
           attach=[BLOCK], bolts=hdr_bolts)
    k.part(62, 'Fuel Pump', 3, '^fuelpump', Pr('Oil Pump', 'Distributor'), attach=[1064], bolts=fp_bolts)
    k.part(71, 'Cold Air Intake', 1, '#coldair', Pr('Twin Carbs', 'HotRod Dual Carbs', scale=0.6), custom=True, attach=[MAN_ID],
           bolts=ci_bolts)
    sportb = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.4)
    k.part(173, 'Sport Front Bumper', 2, '$sbumperf', sportb, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts, stands_for=[162])
    k.part(174, 'Sport Rear Bumper', 2, '$sbumperr', sportb, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts, stands_for=[163])
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'))
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$03', bump, mutex=MX_FBUMP, bolts=fbump_bolts)
    k.part(163, 'Rear Bumper', 2, '$04', bump, mutex=MX_RBUMP, bolts=rbump_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[FSEATS])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[TRUNK], stands_for=[BWIN])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[ROOF], bolts=rack_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'), remove=[62], bolts=tank_bolts)
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(DIST, remove_dep=[64])
    k.patch(MAN_ID, remove_dep=[71])
    k.patch(FSEATS, mutex=MX_SEAT)
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(TRUNK, remove_dep=[176])
    k.patch(ROOF, remove_dep=[180, 182, 175])
    k.patch(BLOCK, remove_dep=[63, 72])
