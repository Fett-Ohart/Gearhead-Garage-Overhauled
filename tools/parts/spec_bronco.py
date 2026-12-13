"""Parts kit of the Ford Bronco (folder bronco), approved list (owner, 2026-12-12), batch 3.
The Bronco is already at the job-length limit (49 stock parts, 73 stock bolts), so of the stock hidden parts it only
gets the four brakes, which the rims and the disc brake kit need (53 stock parts; the brakes carry no counted bolts,
so the bolts stay at 73). Left out for job length: radiator (and so the performance radiator), battery, fuel pump,
water pump, plug wires, fuel tank, headlights, tail lights, stock bumpers, seats and steering wheel (so no bucket
seats either). It already has a Spare Wheel, Flatbed, Roll Bar + Support, Spotlights and the monster truck set (its
own big wheels: no sport wheels, its own roll bar: none added). Its bumpers are its own unused meshes ($03 front,
$02 rear), drawn as fixed art: the chrome bumpers are shells over them. Truck parts: lift kit (swaps both rear
shocks), light bar on its roll bar. No rear spoiler, no nitrous.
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
}

BLOCK, INTAKE, CARB, AIR = 0, 4, 5, 8
HOOD, CABROOF, WSCREEN, CABREAR, ROLLBAR = 103, 110, 111, 112, 117
FLW, FRW, BLW, BRW, BLSHOCK, BRSHOCK = 1001, 1002, 1003, 1004, 1007, 1008

(MX_CARB, MX_BLB, MX_BRB, MX_FWIN, MX_LSH, MX_RSH) = (1 << b for b in range(10, 16))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    BODY = ['$01']

    # ================================================================ B: engine upgrades
    clo, chi = cm.box('#carb')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#intake')
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.22, 0.38, 0.54, 0.70)]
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
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[INTAKE], remove=[AIR], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[BLOCK], remove=[1072], bolts=hdr_bolts)
    k.part(170, 'Hood Scoop', 2, '$hoodscoop', Pr('Hot-Rod Hood', 'Hood Panel', 'Grille Bar', 'Spoiler'), custom=True, attach=[HOOD], bolts=scoop_bolts)
    bumpc = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights', scale=1.6)
    k.part(173, 'Chrome Front Bumper', 2, '$cbumperf', bumpc, custom=True, bolts=fbump_bolts)
    k.part(174, 'Chrome Rear Bumper', 2, '$cbumperr', bumpc, custom=True, bolts=rbump_bolts)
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
    k.patch(BLOCK, remove_dep=[72])
