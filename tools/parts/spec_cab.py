"""Parts kit of the 1977 Checker Cab (folder cab), approved list (owner, 2026-12-12), batch 3.
The Checker starts at 46 stock parts and 70 stock bolts, so of the stock hidden parts it only gets the four brakes
(the rims and the disc brake kit need them; the front calipers count one bolt each): 50 stock parts, 72 bolts. Left
out for job length: radiator (and so the performance radiator), battery, fuel pump, water pump, plug wires, fuel
tank, headlights, tail lights, stock bumpers, steering wheel. It already has Front/Back Seats, Classic wheels (custom
wheels: no sport wheels), a Hot-Rod Hood, Grille Bar, fins and skirts, the Hemi swap and a Taxi Sign. Its bumpers
are its own unused meshes ($03 front, $01 rear), drawn as fixed art: the chrome bumpers are shells over them. The
headers and side pipe go on the stock straight six (exhaust side on the right). No rear spoiler on a taxi, no nitrous,
no truck parts. Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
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
}

BLOCK, INTAKE, CARB, AIRF = 0, 4, 5, 8
FWIN, RWIN, ROOF, HOOD, FSEATS, TRUNK = 109, 110, 114, 104, 115, 105
FLW, FRW, BLW, BRW = 1004, 1005, 1006, 1007

(MX_CARB, MX_BLB, MX_BRB, MX_SEAT, MX_FWIN, MX_BWIN) = (1 << b for b in range(20, 26))   # the Checker uses bits 0-17


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block')
    BODY = ['$02']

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
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[AIRF], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    k.part(172, 'Bucket Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[FSEATS])
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, bolts=fbump_bolts)
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, bolts=rbump_bolts)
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
    k.patch(BLOCK, remove_dep=[72])
