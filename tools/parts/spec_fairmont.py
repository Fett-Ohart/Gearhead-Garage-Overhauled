"""Parts kit of the 1979 Ford Fairmont wagon (folder fairmont), approved list (owner, 2026-12-12), batch 3.
The Fairmont already has a Roof Rack, wood trim, a Dual Muffler and the booster set, so the kit leaves the roof rack
out. Its bumpers are part of the body mesh ($03): the chrome bumpers are shells laid over them (aftermarket, no stock
bumper parts, which keeps the job length at 49 stock parts). It has no seats or steering wheel: a front bench and a
wheel are added (no back seat, same reason). No rear spoiler (a wagon), no nitrous (muscle cars only), no truck parts.
Full-range pass (owner, 2026-12-13: realistic bolt counts, timers grow with the work): stock bumpers are parts now,
painted steel shells over the body's bumper band (the chrome ones swap them).
Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp

SHOTS = {
    60: {'look': (-130, -8, -2, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-130, -8, -2, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-144, -18, -46, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-112, -14, -26, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-128, -14, 13, 50), 'camera': '254,30,0', 'tab': 1},
    64: {'look': (-100, 6, -2, 80), 'camera': '330,60,0', 'tab': 1},
    71: {'look': (-92, 8, -2, 55), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-90, -16, -2, 140), 'camera': '97,40,0', 'tab': 1},
    160: {'look': (-158, 12, -2, 120), 'camera': '254,15,0'},
    161: {'look': (186, -2, -2, 120), 'camera': '-60,15,0'},
    173: {'look': (-165, -18, -2, 120), 'camera': '254,15,0'},
    174: {'look': (190, -20, -2, 120), 'camera': '-60,15,0'},
    164: {'look': (10, -6, -2, 110), 'camera': '60,60,0', 'parts': '+164,-112,-105,-106,-110'},
    172: {'look': (10, -6, -2, 110), 'camera': '60,60,0', 'parts': '+172,-112,-105,-106,-110'},
    166: {'look': (-30, 6, 20, 75), 'camera': '40,40,0', 'parts': '+166,-112,-106,-110'},
    170: {'look': (-110, 22, -2, 110), 'camera': '230,50,0'},
    175: {'look': (-36, 30, -2, 150), 'camera': '230,40,0', 'parts': '+175,-110'},
    176: {'look': (164, 28, -2, 140), 'camera': '-60,40,0', 'parts': '+176,-111'},
    180: {'look': (-18, 36, -2, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (-80, 30, 50, 150), 'camera': '-90,25,0'},
    1064: {'look': (144, -34, -2, 120), 'camera': '430,10,0', 'tab': 3},
    1072: {'look': (-20, -30, -62, 140), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (195, -30, -2, 110), 'camera': '-30,10,0', 'tab': 0},
}

BLOCK, ALT, CARB, FILTER, INTAKE, FAN, DIST = 1, 2, 6, 8, 9, 10, 12
FLD, FRD, FWIN, BWIN, ROOF, HOOD = 105, 106, 110, 111, 112, 114
FLW, FRW, BLW, BRW = 1004, 1007, 1008, 1009

(MX_RAD, MX_CARB, MX_BLB, MX_BRB, MX_SEAT, MX_FWIN, MX_BWIN, MX_W1, MX_W2, MX_W3, MX_W4, MX_FBUMP, MX_RBUMP) = (1 << b for b in range(10, 23))
HIDE = ['$rboost&', '$lboost&', '$bsupp', '$rack', '$rwing', '$lwing', '$openrof&', '$ltrim', '$rtrim']


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    BODY = ['$03']
    def floor_top(x, z, start=4.0): return c.top_y(x, z, names=BODY, start=start)

    # ================================================================ A: engine bay
    rx0, rx1 = -137.0, -133.5
    rz0, rz1 = zc - 27.0, zc + 27.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 8.0
    wp_z, wp_y = zb + 7.5, -12.0
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    ilo, ihi = cm.box('#intake')
    top_hose = [(-126.0, ry1 + 2.6, zc + 8.0), (-122.0, 4.0, zb + 6.0), (ilo[0] + 0.4, 0.5, zb + 5.0)]
    bot_hose = [(rx1 + 3.0, ry0 - 1.6, zc + 20.0), (wp_x - 8.0, wp_y - 5.0, wp_z + 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot_hose, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$03', '#intake')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    bbx0, bbx1, bbz0, bbz1 = -152.0, -140.0, zc - 52.0, zc - 40.0
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-136.0, tray + 8.0, bbz1 + 2.0), (-128.0, tray + 1.0, zc - 20.0), (-100.0, -26.0, zc - 4.0), (slo[0] - 0.2, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$03', '#starter')

    clo, chi = cm.box('#carb')
    fpx, fpy = -110.0, by0 + 6.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    cy_ = (clo[1] + chi[1]) / 2; cxm = (clo[0] + chi[0]) / 2
    cz_ = float(cm.ray((cxm, cy_, -120.0), (0, 0, 1), names=['#carb'])[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 16.0, fpz - 3.4), (cxm - 3.0, cy_ + 0.5, cz_ - 3.5), (cxm, cy_, cz_ + 0.3)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    dlo, dhi = cm.box('#dist')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.22, 0.38, 0.54, 0.70)]
    plug_y = by0 + 0.62 * (by1 - by0)
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plug_x, plug_y, zb, 19.0))
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$03', '#intake')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    sp_y = -38.5
    exits = {s: [(-56.0, -30.0, zb + s * 38.0), (-50.0, -32.0, zc + s * 48.0), (-44.0, sp_y + 1.0, zc + s * 55.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.45 * (by1 - by0), zb, -62.0, -26.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ A: body
    hl = []
    for za, zb_ in ((zc + 40.0, zc + 54.0), (zc - 54.0, zc - 40.0)):
        hl += kp.surface_lamp(m, c, ['$02', '$03'], -220, 9.5, 16.5, za, zb_, m.hlens)
    k.mesh('$headlights', hl); c.mount('$headlights', '$02')
    tl = []
    for za, zb_ in ((zc + 47.0, zc + 57.0), (zc - 57.0, zc - 47.0)):
        tl += kp.surface_lamp(m, c, ['$03'], 260, -10.0, 6.0, za, zb_, m.tlens, uv_scale=lambda P_, N_: np.column_stack([P_[:, 2] / 4.0, P_[:, 1] / 3.0]))
    k.mesh('$taillights', tl); c.mount('$taillights', '$03')

    # ---- Bench seat and steering wheel (the Fairmont's cabin is empty)
    xa, xb = -2.0, 22.0
    floor_y = min(floor_top(x, z, start=0.0) for x in (xa, xb) for z in (zc - 30.0, zc + 30.0))
    k.mesh('$fseats', kp.bench_on(m, zc - 44.0, zc + 44.0, floor_y, xa, xb, (zc - 30.0, zc + 30.0), base_h=8.0, back_h=24.0, rake=-0.2)); c.mount('$fseats', '$03')
    seat_bolts = [(xa + 2.6, floor_y + 1.2, z) for z in (zc - 30.4, zc + 30.4)] + [(xb - 0.6, floor_y + 1.2, z) for z in (zc - 30.4, zc + 30.4)]
    rs = []; rs_bolts = []
    for zm in (zc - 22.0, zc + 22.0):
        P, b = kp.bucket(m, zm, floor_y, xa + 2.0, xb - 2.0, racing=False, w=21.0, riser=8.0); rs += P; rs_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$03')
    drv_z = zc + 22.0
    sw_c = (-26.0, 9.0, drv_z)
    sx = -43.0
    sb = (sx, floor_top(sx, drv_z - 4.0, start=0.0) + 2.6, drv_z - 4.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.75, 0.0), [(-34.0, 1.0, drv_z), (-41.0, -6.0, drv_z - 3.0), sb], box_end=sb, r=12.0)
    k.mesh('$steering', P); c.mount('$steering', '$03')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -128.0, -98.0, zc, 9.5, 6.0)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$bwindow')); c.mount('$rwindowt', '$roof')
    # chrome bumpers over the body's own bumper band, with guards
    fb = kp.shell_over(m, c, '$03', m.chrome, 0.6, keep=lambda C: (C[:, 0] < -158.0) & (C[:, 1] > -29.0) & (C[:, 1] < -7.0))
    fb += kp.guards(m, [(c.hit_x(-14.0, zz, -220, names=['$03']) - 0.6, zz) for zz in (zc - 22.0, zc + 22.0)], -24.0, -9.0, -1)
    k.mesh('$cbumperf', fb); c.mount('$cbumperf', '$03')
    rb = kp.shell_over(m, c, '$03', m.chrome, 0.6, keep=lambda C: (C[:, 0] > 184.0) & (C[:, 1] > -29.0) & (C[:, 1] < -11.0))
    rb += kp.guards(m, [(c.hit_x(-20.0, zz, 260, names=['$03']) + 0.6, zz) for zz in (zc - 26.0, zc + 26.0)], -27.0, -13.0, 1)
    k.mesh('$cbumperr', rb); c.mount('$cbumperr', '$03')
    fbump_bolts = [(c.hit_x(-17.0, z, -220, names=['$03']) - 0.6, -17.0, z) for z in (zc - 40.0, zc + 40.0)]
    rbump_bolts = [(c.hit_x(-20.0, z, 260, names=['$03']) + 0.6, -20.0, z) for z in (zc - 40.0, zc + 40.0)]
    k.mesh('$fbumper', kp.shell_over(m, c, '$03', m.steel, 0.35, keep=lambda C: (C[:, 0] < -158.0) & (C[:, 1] > -29.0) & (C[:, 1] < -7.0)))
    c.mount('$fbumper', '$03')
    k.mesh('$rbumper', kp.shell_over(m, c, '$03', m.steel, 0.35, keep=lambda C: (C[:, 0] > 184.0) & (C[:, 1] > -29.0) & (C[:, 1] < -11.0)))
    c.mount('$rbumper', '$03')
    fbump_bolts_s = [(x + 0.25, y, z) for x, y, z in fbump_bolts]
    rbump_bolts_s = [(x - 0.25, y, z) for x, y, z in rbump_bolts]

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
    sw_nuts = {}
    for name, s in (('fl', -1), ('fr', 1), ('bl', -1), ('br', 1)):
        lo, hi = cm.box('^' + name + 'wheel')
        P, nuts = kp.sport_wheel(m, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, (hi[1] - lo[1]) / 2, hi[2] - lo[2] - 1.0, s)
        k.mesh('^' + name + 'wheelS', P); c.mount('^' + name + 'wheelS', '^' + name + 'brake')
        sw_nuts[name] = nuts

    tx0, tx1, tz0, tz1 = 130.0, 158.0, zc - 36.0, zc + 12.0
    ty1 = min(c.bottom_y(x, z, names=BODY) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 8.0, nbolts=2)
    k.mesh('^fueltank', P); c.mount('^fueltank', '$03')

    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 56.0
        hx = (-24.0, 40.0)
        byy = [c.bottom_y(x, zz - s * 4.5, names=BODY) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 64.0, -30.0, 52.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$03')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-18.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-18.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = -78.0, zc + 50.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$03']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$03')
    hy1 = c.bottom_y(180.0, zc, names=BODY) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 176.0, hy1, zc, 28.0, 200.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$03')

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
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'))
    k.part(164, 'Front Seat', 2, '$fseats', Pr('Front Seats', 'Back Seats'), mutex=MX_SEAT, remove=[FLD], bolts=seat_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(172, 'Bucket Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, remove=[FLD], bolts=rs_bolts, stands_for=[164])
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$fbumper', bump, mutex=MX_FBUMP, bolts=fbump_bolts_s)
    k.part(163, 'Rear Bumper', 2, '$rbumper', bump, mutex=MX_RBUMP, bolts=rbump_bolts_s)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts, stands_for=[163])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[BWIN])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, bolts=ant_bolts)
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

    k.patch(CARB, mutex=MX_CARB)
    k.patch(DIST, remove_dep=[64])
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(ROOF, remove_dep=[180, 175, 176])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
