"""Parts kit of the 1964 Ford Thunderbird (folder tbird), approved list (owner, 2026-12-12), batch 2.
The T-bird already has Front/Back Seats, Classic wheels, HotRod hood/intake/carbs/blower, a Convertible Top, a
ChopTop roof and fender skirts. It sits at 65 stock bolts (official range 30-73), so the stock kit adds 8 bolts (body panels like the rear bumper carry none, like the official panels).
The '64 T-bird has drum brakes on all four wheels, so the disc kit goes on the front (1065/1066).
Left out (see the commit message): front bumper (part of the frame/front-end mesh), chrome bumpers (the rear bumper
is already the chrome bumper carrying the tail lamps), 4-barrel carb (the 390 already has one; the official Carb has
4 bolts), hood scoop (the '64 hood has its own), sport wheels (Classic wheels exist).
Car space of the Enhanced remodel (x front negative, y up, z left negative; 64 units = 1 m)."""
import math
import numpy as np
import kitparts as kp
from kitlib import rbox, cyl, tube, xf, rot

SHOTS = {
    60: {'look': (-124, -8, -10, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-124, -8, -10, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-128, -16, -44, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-96, -12, -22, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-116, -8, -16, 55), 'camera': '300,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-90, 4, 0, 85), 'camera': '330,60,0', 'tab': 1},
    72: {'look': (-85, -16, -10, 140), 'camera': '97,40,0', 'tab': 1},
    73: {'look': (165, -14, 30, 90), 'camera': '-40,60,0', 'tab': 0, 'parts': '+73,-105'},
    74: {'look': (20, 0, 20, 230), 'camera': '450,60,0', 'tab': 1, 'parts': '+73,+74'},
    160: {'look': (-150, 4, 0, 120), 'camera': '254,15,0'},
    161: {'look': (195, 2, 0, 95), 'camera': '-60,15,0'},
    163: {'look': (195, -4, 0, 95), 'camera': '-60,15,0'},
    166: {'look': (-25, 6, 24, 75), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    172: {'look': (4, -10, -22, 110), 'camera': '60,60,0', 'parts': '+172,-114,-108,-106,-109'},
    171: {'look': (185, 16, 0, 140), 'camera': '-40,45,0'},
    175: {'look': (-20, 34, 0, 160), 'camera': '230,40,0', 'parts': '+175,-109'},
    176: {'look': (110, 32, 0, 150), 'camera': '-60,40,0', 'parts': '+176,-110'},
    180: {'look': (-1, 34, 0, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (165, 30, 30, 150), 'camera': '-90,25,0'},
    182: {'look': (40, 50, 0, 200), 'camera': '40,70,0'},
    1064: {'look': (165, -24, 0, 120), 'camera': '-60,15,0', 'tab': 3},
    1072: {'look': (20, -26, -62, 120), 'camera': '430,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1080: {'look': (195, -22, 0, 100), 'camera': '-30,10,0', 'tab': 0},
}

# official ids on the T-bird
BLOCK, CARB, INTAKE, DIST, FILTER, FAN = 0, 5, 4, 7, 8, 10
FLF, FRF, HOOD, TRUNK, ROOF, FWIN, BWIN, CONV, CHOP, FSEATS = 100, 101, 104, 105, 108, 109, 110, 116, 111, 114
FLW, FRW, BLW, BRW, LMUF, RMUF = 1004, 1005, 1006, 1007, 1003, 1002

# kit mutex bits (the T-bird uses bits 0-6)
(MX_RAD, MX_EXH, MX_FLB, MX_FRB, MX_SEAT, MX_EXH2, MX_FWIN, MX_BWIN) = (1 << b for b in range(10, 18))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FLOOR = ['$01']
    def floor_top(x, z): return c.top_y(x, z, names=FLOOR, start=10.0)

    # ================================================================ A: engine bay
    rx0, rx1 = -127.6, -124.0
    rz0, rz1 = zc - 27.0, zc + 27.0
    rfloor = max(floor_top(x, z) for x in (rx0, rx1) for z in (rz0, zc, rz1))
    ry0, ry1 = rfloor + 3.4, 14.5
    inlo, inhi = cm.box('#intake')
    wp_z = zb - 16.5; wp_y = -3.5
    wp_x = c.hit_x(wp_y, wp_z, -220, names=['#block']) + 0.3
    top_hose = [(-118.0, ry1 + 2.6, zc + 8.0), (-114.5, 8.0, zb + 6.0), (inlo[0] + 0.4, 3.0, zb + 5.0)]
    bot = [(rx1 + 4.0, ry0 - 1.6, zc - 20.0), (wp_x - 7.0, wp_y - 6.0, wp_z - 1.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01', '#intake')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    # ---- Battery: left of the radiator on the core support floor, one hold-down nut
    bbx0, bbx1, bbz0, bbz1 = -134.0, -120.0, zc - 52.0, zc - 40.0
    tray = max(floor_top(x, z) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-116.0, tray + 6.0, zc - 38.0), (-100.0, tray + 2.0, zc - 20.0), (-84.0, -24.0, zc - 2.0), (slo[0] - 0.2, (slo[1] + shi[1]) / 2, (slo[2] + shi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.5, tray + 0.6, bbz0 - 2.0)], nbolts=1)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#starter')

    # ---- Fuel pump on the left side of the block, line to the carb
    clo, chi = cm.box('#carb')
    fpx, fpy = -98.0, by0 + 6.0
    h = cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#block']); fpz = float(h[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, fpy + 12.0, fpz - 3.4), (clo[0] + 2.0, clo[1] + 1.2, clo[2] - 2.5),
            ((clo[0] + chi[0]) / 2, (clo[1] + chi[1]) / 2, clo[2] + 1.5)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    # ---- Spark plug wires from the distributor at the back of the intake
    dlo, dhi = cm.box('#dist')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.20, 0.38, 0.56, 0.74)]
    plug_y = by0 + 0.6 * (by1 - by0)
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plug_x, plug_y, zb, 17.0))
    c.mount('#plugwires', '#dist', '#block')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01', '#intake')
    sp_y = -33.4
    exits = {s: [(-60.0, -26.0, zb + s * 38.0), (-54.0, -30.0, zc + s * 46.0), (-48.0, sp_y + 1.5, zc + s * 53.0)] for s in (-1, 1)}
    P, hdr_bolts, hdr_ends = kp.headers(m, cm, '#block', plug_x, by0 + 0.48 * (by1 - by0), zb, -64.0, -22.0, exits, zc)
    k.mesh('#headers', P); c.mount('#headers', '#block')

    # ---- C: nitrous
    nb_x = 165.0
    nfloor = floor_top(nb_x, zc + 30.0)
    P, nb_bolts = kp.nitrous_bottle(m, (nb_x, nfloor + 4.8, zc + 16.0), 22.0, 3.6, axis=(0, 0, 1))
    k.mesh('#nitrous', P); c.mount('#nitrous', '$01')
    nl = [(nb_x, nfloor + 4.8, zc + 40.6), (nb_x - 6, nfloor + 3.0, zc + 41.0), (146.0, -27.0, zc + 30.0), (90.0, -24.0, zc + 26.0),
          (-30.0, -24.0, zc + 24.0), (-66.0, -12.0, zc + 18.0), (-74.0, 8.0, zc + 10.0), (chi[0] - 1.5, (clo[1] + chi[1]) / 2, zc + 2.0)]
    k.mesh('#nitrolines', kp.nitrous_lines(m, nl)); c.mount('#nitrolines', '#nitrous', '#carb')

    # ================================================================ A: body
    hl = []
    for zz in (-60.0, -46.7, 46.4, 59.8):
        sx = c.hit_x(5.0, zz, -220, names=['$flfender&', '$frfender&', '$01'])
        hl += kp.headlight(m, (sx - 0.2, 5.0, zz), 5.2)
    k.mesh('$headlights', hl); c.mount('$headlights', '$flfender&', '$frfender&')

    # ---- Rear bumper: the car's own chrome bumper ($02, it carries the tail lamps) becomes a part
    # ---- Tail lights: a lens over each lamp in the bumper (needs the bumper)
    tl = []
    for za, zz_ in ((14.5, 57.0), (-57.5, -15.0)):
        sx = c.hit_x(3.0, (za + zz_) / 2, 300, names=['$02'])
        tl += kp.tail_lamp_rect(m, sx - 0.2, -3.2, 9.4, za, zz_, n=1, depth=0.9)
    k.mesh('$taillights', tl); c.mount('$taillights', '$02')

    # ---- Steering wheel (none in the T-bird's interior)
    seat_zL = zc - 21.5
    drv_z = 2 * zc - seat_zL   # the driver sits on +z: seen in the game (right-handed glTF), -z is the car's right
    sw_c = (-33.0, 9.5, drv_z)
    sb = (-95.0, c.top_y(-95.0, zc + 49.0, names=['^01']) + 2.8, zc + 49.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.62, 0.0), [(-46.0, 1.0, drv_z + 2.0), (-62.0, -8.0, zc + 34.0), (-84.0, -10.0, zc + 46.0), sb], box_end=sb)
    k.mesh('$steering', P); c.mount('$steering', '^01')

    # ================================================================ B: body upgrades
    P, spoiler_bolts = kp.spoiler(m, c, '$trunk', 184.0, 19.5, zc, 50.0, 34.0)
    k.mesh('$spoiler', P); c.mount('$spoiler', '$trunk')
    floor_y = floor_top(0.0, seat_zL)
    rs = []; seat_bolts = []
    for zm in (seat_zL, 2 * zc - seat_zL):
        P, b = kp.bucket(m, zm, floor_y, -12.0, 14.0, racing=True, riser=9.0, w=20.0)
        rs += P; seat_bolts += b
    k.mesh('$rseats', rs); c.mount('$rseats', '$01')
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    k.mesh('$rwindowt', kp.tinted(m, cm, '$rwindow')); c.mount('$rwindowt', '$roof')

    # ================================================================ running gear: drums all round, front disc kit
    brk = {}
    for name, s in (('fl', -1), ('fr', 1), ('bl', -1), ('br', 1)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        brk[name] = (kp.drum_brake(m, cx, cy, cz, s), [])
        if name[0] == 'f':
            brk[name + 'd'] = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'fld': '^fldisc', 'frd': '^frdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01' if name[0] == 'f' else '^train')

    # ---- Fuel tank under the trunk floor (straps hooked over the floor: no bolts counted)
    tx0, tx1 = 150.0, 178.0
    tz0, tz1 = zc - 26.0, zc + 26.0
    yb0 = c.bottom_y(tx0 + 2, zc, names=FLOOR); yb1 = c.bottom_y(tx1 - 2, zc, names=FLOOR)
    ang = math.atan2(yb1 - yb0, (tx1 - 2) - (tx0 + 2))
    capx = c.hit_x(0.0, zc, 300, names=['$02'])
    P, _ = kp.fuel_tank(m, tx0, tx1, tz0, tz1, 0.0, 8.0, nbolts=0)
    piv = (tx0 + 2, 0.0, 0.0)
    P = [(xf(t, rot('z', ang), (0, yb0 + 0.1, 0), pivot=piv), mm, uv) for t, mm, uv in P]
    P.append((tube([(tx1 - 4, yb1 - 2.0, zc), (tx1 + 6, -12.0, zc), (capx - 4.0, -1.0, zc), (capx - 0.6, 0.0, zc)], 1.4), m.steel, None))
    P.append((cyl((capx - 0.8, 0.0, zc), (1, 0, 0), 2.6, 1.4, fillet=0.5), m.chrome, None))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01')

    # ---- Side pipes
    spp = []; sp_bolts = []
    for s in (-1, 1):
        zz = zc + s * 55.0
        hx = (-24.0, 40.0)
        by_ = [c.bottom_y(x, zz - s * 3.5, names=FLOOR) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_ends[s], zz, sp_y, 72.0, -30.0, 54.0, hx, by_)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$01')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-1.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-1.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = 160.0, zc + 33.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$trunk']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$trunk')
    P, rack_bolts = kp.roof_rack(m, c, '$roof', 12.0, 80.0, zc, 34.0)
    k.mesh('$roofrack', P); c.mount('$roofrack', '$roof')
    hy1 = c.bottom_y(184.0, zc, names=FLOOR) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 181.0, hy1, zc, 30.0, 208.0)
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
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True, mutex=MX_EXH | MX_EXH2,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(73, 'Nitrous Bottle', 1, '#nitrous', Pr('HotRod Blower', 'Hemi Turbocharger & Blower', 'Intake Tubing'), custom=True,
           remove=[TRUNK, 74], bolts=nb_bolts)
    k.part(74, 'Nitrous Lines', 1, '#nitrolines', Pr('Performance Air Filter', 'Air Filter', 'Distributor'), custom=True, attach=[73, CARB])
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'), attach=[FLF, FRF])
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'), attach=[163])
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(163, 'Rear Bumper', 2, '$02', bump, remove=[161])   # body panel: no bolts, like the official panels
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(171, 'Rear Spoiler', 2, '$spoiler', Pr('Spoiler', scale=1.5), custom=True, attach=[TRUNK], bolts=spoiler_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[FSEATS])
    tint = Pr('Front Windshield Tinted', 'Back Windshield Tinted')
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', tint, custom=True, mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(176, 'Back Windshield Tinted', 2, '$rwindowt', tint, custom=True, mutex=MX_BWIN, attach=[ROOF], stands_for=[BWIN])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[TRUNK], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$roofrack', Pr('Roof Rack'), custom=True, attach=[ROOF], bolts=rack_bolts)
    drum = Pr('Back Left Shock', 'Left Shock')
    k.part(1060, 'Front Left Brake', 3, '^flbrake', drum, mutex=MX_FLB, remove=[FLW])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', drum, mutex=MX_FRB, remove=[FRW])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', drum, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', drum, remove=[BRW])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'))
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1065, 'Front Left Disc Brake', 3, '^fldisc', disc, custom=True, mutex=MX_FLB, remove=[FLW], bolts=brk['fld'][1], stands_for=[1060])
    k.part(1066, 'Front Right Disc Brake', 3, '^frdisc', disc, custom=True, mutex=MX_FRB, remove=[FRW], bolts=brk['frd'][1], stands_for=[1061])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.3), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, remove_dep=[74])
    k.patch(LMUF, mutex=MX_EXH); k.patch(RMUF, mutex=MX_EXH2)
    k.patch(DIST, remove_dep=[64])
    k.patch(FSEATS, mutex=MX_SEAT)
    k.patch(FWIN, mutex=MX_FWIN); k.patch(BWIN, mutex=MX_BWIN)
    k.patch(FLF, remove_dep=[160]); k.patch(FRF, remove_dep=[160])
    k.patch(TRUNK, remove_dep=[171, 181])
    k.patch(ROOF, remove_dep=[180, 182, 175, 176])
    k.patch(BLOCK, remove_dep=[62, 63, 72])
