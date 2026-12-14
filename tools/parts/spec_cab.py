"""Parts kit of the 1977 Checker Cab (folder cab), approved list (owner, 2026-12-12), batch 3.
The Checker starts at 46 stock parts and 70 stock bolts, so of the stock hidden parts it only gets the four brakes
(the rims and the disc brake kit need them; the front calipers count one bolt each): 50 stock parts, 72 bolts. Left
out for job length: radiator (and so the performance radiator), battery, fuel pump, water pump, plug wires, fuel
tank, headlights, tail lights, stock bumpers, steering wheel. It already has Front/Back Seats, Classic wheels (custom
wheels: no sport wheels), a Hot-Rod Hood, Grille Bar, fins and skirts, the Hemi swap and a Taxi Sign. Its bumpers
are its own unused meshes ($03 front, $01 rear), drawn as fixed art: the chrome bumpers are shells over them. The
headers and side pipe go on the stock straight six (exhaust side on the right). No rear spoiler on a taxi, no nitrous,
no truck parts.
Full-range pass (owner, 2026-12-13: realistic bolt counts, job timers grow with the work, no job-length cap): the
stock systems left out before are in now: radiator (and the performance radiator), battery, water pump, fuel pump,
plug wires, fuel tank, the four round headlights on the fender fronts, tail lamps on the fender ends, steel bumper
shells over its bumper art (the chrome ones swap them) and the steering wheel. The engine-bay parts fit the stock
straight six. Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp
from kitlib import cyl

SHOTS = {
    71: {'look': (-68, 14, -18, 55), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-8'},
    72: {'look': (-70, -12, 22, 100), 'camera': '97,40,0', 'tab': 1},
    170: {'look': (-90, 34, 0, 110), 'camera': '230,50,0'},
    172: {'look': (0, -6, 0, 110), 'camera': '60,60,0', 'parts': '+172,-114,-106,-107,-109'},
    173: {'look': (-134, -18, 0, 120), 'camera': '254,15,0'},
    174: {'look': (186, -13, 0, 120), 'camera': '-60,15,0'},
    175: {'look': (-36, 42, 0, 140), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (118, 42, 0, 140), 'camera': '-60,40,0', 'parts': '+176,-110'},
    180: {'look': (-26, 46, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (160, 40, 40, 150), 'camera': '-90,25,0'},
    182: {'look': (65, 66, 0, 170), 'camera': '40,70,0'},
    1072: {'look': (20, -34, 60, 140), 'camera': '97,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (190, -24, 0, 110), 'camera': '-30,10,0', 'tab': 0},
    60: {'look': (-112, 6, 0, 80), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-112, 6, 0, 80), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-99, 10, -46, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-85, -4, -24, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-102, 0, 0, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-72, 14, 0, 90), 'camera': '330,60,0', 'tab': 1},
    160: {'look': (-130, 8, 0, 130), 'camera': '254,15,0'},
    161: {'look': (181, 10, 0, 120), 'camera': '-60,15,0'},
    162: {'look': (-134, -18, 0, 120), 'camera': '254,15,0'},
    163: {'look': (186, -13, 0, 120), 'camera': '-60,15,0'},
    166: {'look': (-36, 8, 22, 80), 'camera': '40,40,0', 'parts': '+166,-114,-107,-109'},
    1064: {'look': (158, -24, -16, 110), 'camera': '430,10,0', 'tab': 3},
}

BLOCK, INTAKE, CARB, DIST, AIRF, FAN = 0, 4, 5, 7, 8, 10
FLF, FRF, BLF, BRF = 100, 101, 102, 103
FWIN, RWIN, ROOF, HOOD, FSEATS, TRUNK = 109, 110, 114, 104, 115, 105
FLW, FRW, BLW, BRW = 1004, 1005, 1006, 1007

(MX_CARB, MX_BLB, MX_BRB, MX_SEAT, MX_FWIN, MX_BWIN) = (1 << b for b in range(20, 26))   # the Checker uses bits 0-17
(MX_RAD, MX_FBUMP, MX_RBUMP) = (1 << 18, 1 << 19, 1 << 26)


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block')
    BODY = ['$02']
    zb = (blo[2] + bhi[2]) / 2

    # ================================================================ A: engine bay (full-range pass, stock straight six)
    rx0, rx1 = -113.0, -109.6
    rz0, rz1 = zc - 24.0, zc + 24.0
    rfloor = cm.box('$03')[1][1] - 0.1    # the radiator's foot at the bumper art's top (held by its hoses and core support)
    ry0, ry1 = rfloor + 3.4, 23.0
    ilo, ihi = cm.box('#intake')
    wp_y, wp_z = 0.0, zc
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    ihx = c.hit_x(2.0, -10.0, -220, names=['#intake'])   # the manifold's front end (the thermostat outlet)
    top_hose = [(-106.0, ry1 + 1.6, zc + 6.0), (-100.0, 12.0, -8.0), (ihx + 0.8, 2.0, -10.0)]
    bot = [(rx1 + 3.0, ry0 - 1.6, zc - 14.0), (wp_x - 9.0, wp_y - 8.0, wp_z - 6.0), (wp_x - 3.5, wp_y - 4.6, wp_z - 2.0)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '#intake', '#block')
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '#intake', '#block')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    bbx0, bbx1, bbz0, bbz1 = -104.0, -94.0, zc - 52.0, zc - 40.0
    tray = max(c.top_y(x, z, names=BODY, start=20.0) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-90.0, tray + 8.0, zc - 36.0), (-74.0, -10.0, zc - 26.0), (slo[0] + 1.0, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$02', '#starter')

    clo0, chi0 = cm.box('#carb')
    fpx, fpy = -85.0, -4.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 14.0, fpz - 3.4), (clo0[0] + 2.0, clo0[1] + 1.2, clo0[2] - 2.5),
            ((clo0[0] + chi0[0]) / 2, (clo0[1] + chi0[1]) / 2, clo0[2] + 1.5)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    dlo, dhi = cm.box('#dist')
    cylx = [blo[0] + 4.0 + (bhi[0] - blo[0] - 8.0) * (i + 0.5) / 6 for i in range(6)]
    plugs = []
    for x in cylx:
        hp = cm.ray((x, 6.0, -120.0), (0, 0, 1), names=['#block'])
        if hp is not None:
            plugs.append(((x, 6.0, float(hp[1][2]) - 0.1), (0.0, 0.3, -1.0)))
    k.mesh('#plugwires', kp.plug_wires_inline(m, ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plugs))
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades (stock straight six)
    clo, chi = cm.box('#carb')
    P, carb_bolts = kp.carb4(m, clo, chi)
    cxm, czm = (clo[0] + chi[0]) / 2, -18.0
    iy = c.top_y(cxm, czm, names=['#intake'])
    P.append((cyl((cxm, iy - 0.2, czm), (0, 1, 0), 3.2, clo[1] - iy + 0.6, fillet=0.3), m.alu, None))   # spacer on the riser
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    cyl_x = [blo[0] + 4.0 + (bhi[0] - blo[0] - 8.0) * (i + 0.5) / 6 for i in range(6)]
    ports = [(x, -8.0, float(cm.ray((x, -8.0, 120.0), (0, 0, -1), names=['#block'])[1][2]) + 0.1) for x in cyl_x]
    sp_y = -36.0
    P, hdr_bolts, hdr_end = kp.headers_ports(m, ports, (0, 0, 1), (-56.0, -24.0, zc + 30.0),
                                             [(-48.0, -30.0, zc + 40.0), (-40.0, sp_y + 1.0, zc + 50.0), (-32.0, sp_y, zc + 56.0)])
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ================================================================ B: body upgrades
    P, scoop_bolts = kp.hood_scoop(m, c, '$hood', -108.0, -78.0, zc, 9.5, 6.5)
    k.mesh('$hoodscoop', P); c.mount('$hoodscoop', '$hood')
    floor_y = c.top_y(0.0, zc + 22.0, names=BODY, start=0.0)
    rs = []; seat_bolts = []
    for zm in (zc - 22.0, zc + 22.0):
        P, b = kp.bucket(m, zm, floor_y, -20.0, 4.0, racing=False, w=22.0, riser=8.0)
        rs += P; seat_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$02')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$rwindow')); c.mount('$rwindowt', '$roof')
    fb = kp.shell_over(m, c, '$03', m.chrome, 0.6)
    fb += kp.guards(m, [(c.hit_x(-16.0, zz, -220, names=['$03']) - 0.6, zz) for zz in (zc - 22.0, zc + 22.0)], -21.0, -10.0, -1)
    k.mesh('$cbumperf', fb); c.mount('$cbumperf', '$03')
    rb = kp.shell_over(m, c, '$01', m.chrome, 0.6)
    rb += kp.guards(m, [(c.hit_x(-12.0, zz, 260, names=['$01']) + 0.6, zz) for zz in (zc - 26.0, zc + 26.0)], -16.0, -6.0, 1)
    k.mesh('$cbumperr', rb); c.mount('$cbumperr', '$01')
    fbump_bolts = [(c.hit_x(-16.0, z, -220, names=['$03']) - 0.6, -16.0, z) for z in (zc - 42.0, zc + 42.0)]
    rbump_bolts = [(c.hit_x(-12.0, z, 260, names=['$01']) + 0.6, -12.0, z) for z in (zc - 44.0, zc + 44.0)]
    k.mesh('$fbumper', kp.shell_over(m, c, '$03', m.steel, 0.35)); c.mount('$fbumper', '$03')
    k.mesh('$rbumper', kp.shell_over(m, c, '$01', m.steel, 0.35)); c.mount('$rbumper', '$01')
    fbump_bolts_s = [(x + 0.25, y, z) for x, y, z in fbump_bolts]
    rbump_bolts_s = [(x - 0.25, y, z) for x, y, z in rbump_bolts]

    # ---- Lamps: four round headlights on the fender fronts, tail lamps on the fender ends
    hl = []
    for zz in (zc - 50.0, zc - 39.0, zc + 39.0, zc + 50.0):
        nm = '$flfender' if zz < zc else '$frfender'
        sx = c.hit_x(8.0, zz, -220, names=[nm])
        hl += kp.headlight(m, (sx - 0.2, 8.0, zz), 4.6)
    k.mesh('$headlights', hl); c.mount('$headlights', '$flfender', '$frfender')
    tl = []
    for za, zz_, nm in ((zc - 54.0, zc - 47.0, '$blfender'), (zc + 47.0, zc + 54.0, '$brfender')):
        sx = c.hit_x(10.0, (za + zz_) / 2, 300, names=[nm])
        tl += kp.tail_lamp_rect(m, sx - 0.2, 3.0, 17.0, za, zz_, n=1, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$blfender', '$brfender')

    # ---- Steering wheel ahead of the driver's half of the front seat
    drv_z = zc + 22.0
    sw_c = (-38.0, floor_y + 33.0, drv_z)
    sb = (-88.0, c.top_y(-88.0, zc + 45.0, names=["^01"], start=0.0) + 2.8, zc + 45.0)   # box on the front frame rail
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.8, 0.0), [(-48.0, floor_y + 24.0, drv_z + 2.0), (-62.0, floor_y + 12.0, zc + 30.0),
                                                        (-76.0, sb[1] + 6.0, zc + 40.0), sb], box_end=sb, r=12.0)
    k.mesh('$steering', P); c.mount('$steering', '^01')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            P, b = kp.disc_brake(m, cx, cy, cz, s, R=12.0)
            brk[name] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^01', inboard=s), b[:1])
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=12.6) + kp.hub_link(m, cm, (cx, cy, cz - s * 8.0), '^train', inboard=s), [])
            P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=12.0)
            brk[name + 'd'] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^train', inboard=s), b)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01' if name[0] == 'f' else '^train')

    # ---- Fuel tank under the trunk floor behind the axle, left of the muffler; filler out to the left fender
    tx0, tx1, tz0, tz1 = 146.0, 168.0, zc - 40.0, zc + 8.0
    ty1 = min(c.bottom_y(x, z, names=BODY) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    side = cm.ray((158.0, -8.0, -120.0), (0, 0, 1), names=['$blfender'])
    sz = float(side[1][2]) if side else zc - 60.0
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 8.0,
                                 filler=[(158.0, ty1 - 3.0, tz0 + 1.0), (158.0, ty1 - 2.0, sz + 6.0), (158.0, -8.0, sz + 0.6)],
                                 nbolts=2, cap_axis=(0, 0, -1))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$02')

    zz = zc + 56.0
    hx = (-20.0, 50.0)
    byy = [c.bottom_y(x, zz - 5.0, names=BODY) for x in hx]
    P, sp_bolts = kp.side_pipe(m, 1, hdr_end, zz, sp_y, 72.0, -26.0, 60.0, hx, byy)
    k.mesh('^sidepipes', P); c.mount('^sidepipes', '#headers', '$02')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-19.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-19.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = 160.0, zc + 36.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$trunk']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$trunk')
    P, rack_bolts = kp.roof_rack(m, c, '$roof', 30.0, 100.0, zc, 32.0, cross=3)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$roof')
    hy1 = c.bottom_y(176.0, zc, names=BODY) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 172.0, hy1, zc, 26.0, 200.0)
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
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'), attach=[FLF, FRF])
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'), attach=[BLF, BRF])
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$fbumper', bump, mutex=MX_FBUMP, bolts=fbump_bolts_s)
    k.part(163, 'Rear Bumper', 2, '$rbumper', bump, mutex=MX_RBUMP, bolts=rbump_bolts_s)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'), bolts=tank_bolts)
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[AIRF], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(172, 'Bucket Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[FSEATS])
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, mutex=MX_FBUMP, bolts=fbump_bolts, stands_for=[162])
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, mutex=MX_RBUMP, bolts=rbump_bolts, stands_for=[163])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[RWIN])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[TRUNK], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[ROOF], bolts=rack_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.0), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB)
    k.patch(FSEATS, mutex=MX_SEAT)
    k.patch(FWIN, mutex=MX_FWIN); k.patch(RWIN, mutex=MX_BWIN)
    k.patch(HOOD, remove_dep=[170])
    k.patch(TRUNK, remove_dep=[181])
    k.patch(ROOF, remove_dep=[180, 182, 175, 176])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
    k.patch(DIST, remove_dep=[64])
    for f in (FLF, FRF):
        k.patch(f, remove_dep=[160])
    for f in (BLF, BRF):
        k.patch(f, remove_dep=[161])
