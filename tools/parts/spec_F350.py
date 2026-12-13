"""Parts kit of the Ford F350 pickup (folder F350), approved list (owner, 2026-12-12), batch 3.
The F350 starts at 43 stock parts and 69 stock bolts, close to the job-length limit (49 / 73), so of the stock
hidden parts it only gets the four brakes (the rims and the disc brake kit need them; the front calipers count one
bolt each), the radiator and the battery (wing-nut hold-down). Left out for job length: fuel pump, water pump, plug
wires (it has no distributor part either), fuel tank, headlights, tail lights, stock bumpers, seats and steering
wheel. Its bumpers are its own unused meshes ($04 front, $05 rear), drawn as fixed art: the chrome bumpers are shells
laid over them (aftermarket). It already has a Plow Set, a Service Light and the monster truck set (its own big
wheels, so no sport wheels). Truck parts: lift kit (swaps both rear shocks), roll bar in the bed, light bar on it.
No rear spoiler, no bucket seats (no stock seats to swap), no nitrous.
Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp

SHOTS = {
    60: {'look': (-136, 12, -2, 90), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-136, 12, -2, 90), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-116, 20, -50, 60), 'camera': '300,40,0', 'tab': 1},
    71: {'look': (-94, 34, 0, 60), 'camera': '330,60,0', 'tab': 1},
    72: {'look': (-90, 0, -10, 160), 'camera': '97,40,0', 'tab': 1},
    170: {'look': (-100, 48, 0, 120), 'camera': '230,50,0'},
    173: {'look': (-150, -2, 0, 130), 'camera': '254,15,0'},
    174: {'look': (232, 0, 0, 130), 'camera': '-60,15,0'},
    175: {'look': (-56, 58, 0, 150), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (68, 58, 0, 130), 'camera': '-60,40,0', 'parts': '+176,-112'},
    177: {'look': (100, 60, 0, 200), 'camera': '-40,45,0'},
    178: {'look': (90, 75, 0, 200), 'camera': '230,30,0'},
    180: {'look': (-36, 66, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (110, 60, 50, 170), 'camera': '-90,25,0'},
    182: {'look': (30, 85, 0, 170), 'camera': '40,70,0'},
    1072: {'look': (0, -20, -66, 150), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1079: {'look': (164, 0, -42, 100), 'camera': '-60,10,0', 'tab': 3},
    1080: {'look': (240, -12, 0, 110), 'camera': '-30,10,0', 'tab': 0},
}

BLOCK, ALT, INTAKE, CARB, FAN = 5, 4, 6, 8, 10
FWIN, BWIN, HOOD, PAYLOAD, TOP = 109, 112, 113, 116, 119
FLW, BLW, FRW, BRW, RSHOCK, LSHOCK, REXH, LEXH, AXLE = 1001, 1002, 1003, 1004, 1006, 1007, 1008, 1009, 1024

(MX_RAD, MX_CARB, MX_EXH, MX_EXH2, MX_BLB, MX_BRB, MX_FWIN, MX_BWIN, MX_LSH, MX_RSH) = (1 << b for b in range(10, 20))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FRAME = ['$03']

    # ================================================================ A: radiator, battery
    rx0, rx1 = -138.6, -135.0
    rz0, rz1 = zc - 28.0, zc + 28.0
    rfloor = max(c.top_y(x, z, names=['$04'], start=0.0) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 32.0
    ilo, ihi = cm.box('#intake')
    top_hose = [(-128.0, ry1 + 2.6, zc + 6.0), (-122.0, 30.0, zb + 5.0), (ilo[0] + 0.4, 23.0, zb + 5.0)]
    wpx = c.hit_x(5.0, 14.0, -220, names=['#block'])
    bot_hose = [(rx1 + 3.0, ry0 - 1.6, zc + 20.0), (wpx - 6.0, 2.0, 16.0), (wpx + 0.3, 5.0, 14.5)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot_hose, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$04', '#intake')

    bbx0, bbx1, bbz0, bbz1 = -122.0, -111.0, zc - 56.0, zc - 44.0
    tray = max(c.top_y(x, z, names=FRAME, start=30.0) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    alo, ahi = cm.box('#alt')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-112.0, tray + 9.0, bbz1 + 3.0), (-118.0, 32.0, -20.0), (alo[0] + 3.0, ahi[1] - 0.4, (alo[2] + ahi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=0, height=12.0)
    k.mesh('#battery', P); c.mount('#battery', '$03', '#alt')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$04', '#intake')
    clo, chi = cm.box('#carb')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.24, 0.40, 0.56, 0.72)]
    sp_y = -24.0
    exits = {s: [(-40.0, -10.0, zb + s * 42.0), (-34.0, -18.0, zc + s * 50.0), (-28.0, sp_y + 1.0, zc + s * 56.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.42 * (by1 - by0), zb, -44.0, -8.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -118.0, -84.0, zc, 11.0, 7.0)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$Top')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$bwindow')); c.mount('$rwindowt', '$Top')
    fb = kp.shell_over(m, c, '$04', m.chrome, 0.6)
    fb += kp.guards(m, [(c.hit_x(-2.0, zz, -220, names=['$04']) - 0.6, zz) for zz in (zc - 24.0, zc + 24.0)], -7.0, 4.0, -1)
    k.mesh('$cbumperf', fb); c.mount('$cbumperf', '$04')
    rb = kp.shell_over(m, c, '$05', m.chrome, 0.6)
    rb += kp.guards(m, [(c.hit_x(-1.0, zz, 300, names=['$05']) + 0.6, zz) for zz in (zc - 30.0, zc + 30.0)], -7.0, 5.0, 1)
    k.mesh('$cbumperr', rb); c.mount('$cbumperr', '$05')
    fbump_bolts = [(c.hit_x(-2.0, z, -220, names=['$04']) - 0.6, -2.0, z) for z in (zc - 44.0, zc + 44.0)]
    rbump_bolts = [(c.hit_x(-1.0, z, 300, names=['$05']) + 0.6, -1.0, z) for z in (zc - 46.0, zc + 46.0)]
    rbx = 82.0
    y0s = [c.top_y(rbx, zc + s * 56.0, names=['$payload']) for s in (-1, 1)]
    ytop = 76.0
    P, roll_bolts = kp.roll_bar(m, rbx, y0s, ytop, zc, 56.0)
    k.mesh('$rollbar', P); c.mount('$rollbar', '$payload')
    P, lbar_bolts = kp.light_bar(m, rbx, ytop + 1.5, zc, 36.0, lamps=4)
    k.mesh('$lightbar', P); c.mount('$lightbar', '$rollbar')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            P, b = kp.disc_brake(m, cx, cy, cz, s, R=13.5)
            brk[name] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^axle', inboard=s), b[:1])
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=14.0) + kp.hub_link(m, cm, (cx, cy, cz - s * 8.0), '^axle', inboard=s), [])
            P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=13.5)
            brk[name + 'd'] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^axle', inboard=s), b)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^axle')

    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 58.0
        hx = (-30.0, 50.0)
        byy = [c.bottom_y(x, zz - s * 4.0, names=FRAME + ['$fldoor', '$frdoor', '$bldoor', '$brdoor']) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 64.0, -24.0, 52.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$03')

    tops, bots, axl = [], [], []
    for nd in ('^lshock', '^rshock'):
        lo, hi = cm.box(nd); x = (lo[0] + hi[0]) / 2; z = (lo[2] + hi[2]) / 2
        tops.append((x, hi[1] - 1.5, z)); bots.append((x, lo[1] + 1.5, z))
        zi = z + (7.0 if z < 0 else -7.0)
        ay = c.top_y(161.0, zi, names=['^axle'])
        axl.append((161.0, ay, zi))
    P, lift_bolts = kp.lift_shocks(m, tops, bots, axl, block_h=4.0)
    k.mesh('^liftkit', P); c.mount('^liftkit', '^axle')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-36.0, zc, names=['$Top'], start=50.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-36.0, hdr_y, zc), zc)); c.mount('$dice', '$Top')
    ax_, az_ = 110.0, zc + 56.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$payload']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$payload')
    P, rack_bolts = kp.roof_rack(m, c, '$Top', 0.0, 58.0, zc, 32.0, cross=2)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$Top')
    hy1 = c.bottom_y(222.0, zc, names=FRAME) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 219.0, hy1, zc, 28.0, 250.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$03')

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD,
           remove=[FAN], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, remove=[FAN], bolts=rad_bolts, stands_for=[60])
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, bolts=fbump_bolts)
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, bolts=rbump_bolts)
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[TOP], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[TOP], stands_for=[BWIN])
    k.part(177, 'Roll Bar', 2, '$rollbar', Pr('Roll Bar', 'Roll Bar Support'), custom=True, attach=[PAYLOAD], remove=[178], bolts=roll_bolts)
    k.part(178, 'Light Bar', 2, '$lightbar', Pr('Spotlights', 'Roof Spots', 'Front Spots', 'Service Light'), custom=True, attach=[177], bolts=lbar_bolts)
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[TOP])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[PAYLOAD], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[TOP], bolts=rack_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.3), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1079, 'Lift Kit', 3, '^liftkit', Pr('B L Monster Shock', 'F L Monster Shock', 'Left Dual Shock'), custom=True,
           mutex=MX_LSH | MX_RSH, bolts=lift_bolts, stands_for=[LSHOCK, RSHOCK])
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB)
    k.patch(LEXH, mutex=MX_EXH); k.patch(REXH, mutex=MX_EXH2)
    k.patch(LSHOCK, mutex=MX_LSH); k.patch(RSHOCK, mutex=MX_RSH)
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(PAYLOAD, remove_dep=[177, 181])
    k.patch(TOP, remove_dep=[180, 182, 175, 176])
    k.patch(BLOCK, remove_dep=[72])
