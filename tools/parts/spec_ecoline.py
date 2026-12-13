"""Parts kit of the 1985 Ford Econoline van (folder ecoline), approved list (owner, 2026-12-12), batch 3.
The van already has a Spoiler, White wheels (custom wheels: no sport wheels), a Hat and a Heart Window. Themed: the
roof rack and camper bed are the van's own unused meshes ($rack, $bed; the bed gets legs down to the cargo floor in
the kit's own '$bed' node, shown with it). Truck parts where they make sense on a van: lift kit and a roof light bar
(no roll bar). The bumpers are the van's unused meshes ($05 front, $04 rear), now stock parts; they are chrome
already, so no chrome bumpers. No hood scoop (the engine sits back under the doghouse, the hood is a small lid),
no nitrous. Inline six: distributor and plugs on the left, headers on the right side of the block.
Car space of the Enhanced remodel (x front negative, y up, z sideways; the driver sits on +z)."""
import numpy as np
import kitparts as kp
from kitlib import rbox

SHOTS = {
    60: {'look': (-118, -10, 2, 75), 'camera': '300,40,0', 'tab': 1},
    70: {'look': (-118, -10, 2, 75), 'camera': '300,40,0', 'tab': 1},
    61: {'look': (-100, 2, -48, 60), 'camera': '300,40,0', 'tab': 1},
    62: {'look': (-96, -8, -14, 50), 'camera': '400,20,0', 'tab': 1},
    63: {'look': (-112, -16, 2, 50), 'camera': '254,30,0', 'tab': 1, 'parts': '+63,-10'},
    64: {'look': (-88, 2, -10, 70), 'camera': '400,50,0', 'tab': 1},
    71: {'look': (-78, 12, 12, 50), 'camera': '330,60,0', 'tab': 1, 'parts': '+71,-15'},
    72: {'look': (-86, -14, 20, 90), 'camera': '97,40,0', 'tab': 1},
    160: {'look': (-130, 5, 2, 120), 'camera': '254,15,0'},
    161: {'look': (186, 0, 2, 140), 'camera': '-60,15,0'},
    162: {'look': (-130, -22, 2, 120), 'camera': '254,15,0'},
    163: {'look': (186, -22, 2, 120), 'camera': '-60,15,0'},
    165: {'look': (-30, -10, 2, 110), 'camera': '60,60,0', 'parts': '+165,-108,-114,-107,-109'},
    172: {'look': (-30, -10, 2, 110), 'camera': '60,60,0', 'parts': '+172,-108,-114,-107,-109'},
    166: {'look': (-58, 10, 26, 70), 'camera': '40,40,0', 'parts': '+166,-108,-107,-109'},
    175: {'look': (-68, 45, 2, 150), 'camera': '230,40,0', 'parts': '+175,-109'},
    178: {'look': (-40, 72, 2, 130), 'camera': '230,30,0'},
    180: {'look': (-50, 56, 2, 45), 'camera': '-60,5,0', 'parts': '+180'},
    181: {'look': (150, 70, 40, 150), 'camera': '-90,25,0'},
    182: {'look': (75, 74, 2, 200), 'camera': '40,70,0'},
    183: {'look': (88, -12, 2, 200), 'camera': '60,60,0', 'parts': '+183,-108,-112,-113'},
    1064: {'look': (45, -34, 2, 120), 'camera': '430,10,0', 'tab': 3},
    1072: {'look': (-20, -36, 62, 140), 'camera': '97,8,0', 'tab': 0, 'parts': '+72,+1072'},
    1079: {'look': (122, -20, -40, 90), 'camera': '-60,10,0', 'tab': 3},
    1080: {'look': (195, -30, 2, 110), 'camera': '-30,10,0', 'tab': 0},
}

CASE, DIST, FAN, MAN, AIRF, CARB = 0, 7, 10, 14, 15, 16
RDOOR, ROOF, FWIN, BLDOOR, BRDOOR, LDOOR = 107, 108, 109, 110, 111, 114
FLW, FRW, BLW, BRW, RSHOCK, LSHOCK = 1004, 1005, 1006, 1007, 1008, 1009

(MX_RAD, MX_CARB, MX_BLB, MX_BRB, MX_SEAT, MX_FBUMP, MX_RBUMP, MX_FWIN, MX_LSH, MX_RSH) = (1 << b for b in range(10, 20))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    fl, fr = cm.box('^flwheel'), cm.box('^frwheel')
    zc = (fl[0][2] + fr[1][2]) / 2
    blo, bhi = cm.box('#case')
    BODY = ['$02']
    def floor_top(x, z, start=0.0): return c.top_y(x, z, names=BODY, start=start)

    # ================================================================ A: engine bay
    # ---- Radiator right behind the grille, ahead of the fan; it stands on the bumper brackets
    rx0, rx1 = -118.8, -118.0
    rz0, rz1 = zc - 26.0, zc + 26.0
    rfloor = c.top_y(-120.5, zc, names=['$05'])
    ry0, ry1 = rfloor + 3.4, 6.0
    wp_x, wp_y, wp_z = c.hit_x(-16.0, 2.0, -220, names=['#case']) + 0.3, -16.0, 2.0
    mlo, mhi = cm.box('#man01')
    top_hose = [(-112.0, ry1 + 3.0, zc + 6.0), (-106.0, 6.0, 6.0), (mlo[0] + 0.4, 3.0, 9.0)]
    bot_hose = [(rx1 + 3.0, ry0 - 1.6, zc - 18.0), (wp_x - 6.0, wp_y - 8.0, wp_z - 8.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot_hose, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$05', '#man01')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#case')

    # ---- Battery on the flat top of the left wheelhouse
    bbx0, bbx1, bbz0, bbz1 = -106.0, -95.0, zc - 55.0, zc - 43.0
    tray = max(floor_top(x, z, start=10.0) for x in (bbx0, bbx1) for z in (bbz0, bbz1))
    alo, ahi = cm.box('#alt')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-100.0, tray + 9.0, bbz1 + 2.0), (-106.0, 4.0, -20.0), (-110.0, 4.0, 0.0), (alo[0] + 3.0, ahi[1] - 0.6, (alo[2] + ahi[2]) / 2)],
                              [(bbx1 + 1.0, tray + 9.0, bbz0 - 2.0), (bbx1 + 2.0, tray + 0.6, bbz0 - 2.0)], nbolts=1, height=11.0)
    k.mesh('#battery', P); c.mount('#battery', '$02', '#alt')

    # ---- Fuel pump on the left of the block ahead of the distributor, line to the carb
    clo, chi = cm.box('#carb')
    fpx, fpy = -98.0, -10.0
    fpz = float(cm.ray((fpx, fpy, -120.0), (0, 0, 1), names=['#case'])[1][2])
    cy_ = (clo[1] + chi[1]) / 2; cxm = (clo[0] + chi[0]) / 2
    cz_ = float(cm.ray((cxm, cy_, -120.0), (0, 0, 1), names=['#carb'])[1][2])
    line = [(fpx - 2.6, fpy + 3.8, fpz - 3.6), (fpx - 3.0, 9.0, fpz - 2.0), (cxm - 3.0, 16.0, cz_ - 6.0), (cxm, cy_ + 2.0, cz_ - 2.5), (cxm, cy_, cz_ + 0.3)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(0, 0, -1))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#case', '#carb')

    # ---- Plug wires: 6 plugs along the left of the head, the distributor low on the left
    dlo, dhi = cm.box('#dist')
    cyl_x = [blo[0] + 3.0 + (bhi[0] - blo[0] - 6.0) * (i + 0.5) / 6 for i in range(6)]
    plugs = [((x, 1.5, float(cm.ray((x, 1.5, -120.0), (0, 0, 1), names=['#case'])[1][2]) - 0.1), (0.0, 0.4, -1.0)) for x in cyl_x]
    k.mesh('#plugwires', kp.plug_wires_inline(m, ((dlo[0] + dhi[0]) / 2, dhi[1], (dlo[2] + dhi[2]) / 2), plugs))
    c.mount('#plugwires', '#dist', '#case')

    # ================================================================ B: engine upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 0.6)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$05', '#man01')
    P, carb_bolts = kp.carb4(m, clo, chi)
    k.mesh('#carb4', P); c.mount('#carb4', '#man01')
    ports = [(x, -9.0, float(cm.ray((x, -9.0, 120.0), (0, 0, -1), names=['#case'])[1][2]) + 0.1) for x in cyl_x]
    sp_y = -40.0
    P, hdr_bolts, hdr_end = kp.headers_ports(m, ports, (0, 0, 1), (-72.0, -24.0, zc + 24.0),
                                             [(-62.0, -32.0, zc + 34.0), (-54.0, sp_y + 1.0, zc + 50.0), (-46.0, sp_y, zc + 56.0)])
    k.mesh('#headers', P); c.mount('#headers', '#case')

    # ================================================================ A: body
    hl = []
    for za, zb_ in ((zc + 40.0, zc + 54.0), (zc - 54.0, zc - 40.0)):
        hl += kp.surface_lamp(m, c, ['$01'], -220, 0.0, 10.0, za, zb_, m.hlens)
    k.mesh('$headlights', hl); c.mount('$headlights', '$01')
    tl = []
    for za, zb_ in ((zc + 52.0, zc + 56.5), (zc - 56.5, zc - 52.0)):
        tl += kp.surface_lamp(m, c, ['$bldoor', '$brdoor'], 260, -12.0, 12.0, za, zb_, m.tlens, steps=(7, 4),
                              uv_scale=lambda P_, N_: np.column_stack([P_[:, 2] / 4.0, P_[:, 1] / 3.0]))
    k.mesh('$taillights', tl); c.mount('$taillights', '$bldoor', '$brdoor')
    fbump_bolts = [(c.hit_x(-22.0, z, -220, names=['$05']) + 0.2, -22.0, z) for z in (zc - 34.0, zc + 34.0)]
    rbump_bolts = [(c.hit_x(-22.0, z, 260, names=['$04']) - 0.2, -22.0, z) for z in (zc - 34.0, zc + 34.0)]

    # ---- Cab seats either side of the engine cover, steering wheel (the van's cab is empty)
    xa, xb = -46.0, -24.0
    floor_y = floor_top(-35.0, zc + 30.0)
    seats = []; seat_bolts = []
    rs = []; rs_bolts = []
    for zm in (zc - 32.0, zc + 32.0):
        P, b = kp.bucket(m, zm, floor_y, xa, xb, racing=False, w=22.0, riser=9.0); seats += P; seat_bolts += b[:1]
        P, b = kp.bucket(m, zm, floor_y, xa, xb, racing=True, w=22.0, riser=9.0); rs += P; rs_bolts += b
    k.mesh('$fseats', seats); c.mount('$fseats', '$02')
    k.mesh('$rseats', rs); c.mount('$rseats', '$02')
    drv_z = zc + 32.0
    sw_c = (-60.0, 12.0, drv_z)
    sb = (-49.0, floor_top(-49.0, drv_z - 4.0) + 2.6, drv_z - 4.0)
    P, sw_bolts = kp.steering(m, sw_c, (0.8, 1.0, 0.0), [(-64.0, 4.0, drv_z), (-58.0, -18.0, drv_z - 3.0), sb], box_end=sb, r=12.5)
    k.mesh('$steering', P); c.mount('$steering', '$02')

    # ================================================================ B: body upgrades, themed
    k.mesh('$fwindowt', kp.tinted(m, cm, '$fwindow')); c.mount('$fwindowt', '$roof')
    lbx = -44.0
    lby = c.top_y(lbx, zc, names=['$roof'])
    P, lbar_bolts = kp.light_bar(m, lbx, lby - 0.4, zc, 36.0, lamps=4)
    k.mesh('$lightbar', P); c.mount('$lightbar', '$roof')
    # camper bed: the van's own $bed slab, plus legs down to the cargo floor (same node name, shown with it)
    blo_, bhi_ = cm.box('$bed')
    legs = []
    for x in (blo_[0] + 4.0, (blo_[0] + bhi_[0]) / 2, bhi_[0] - 4.0):
        for z in (blo_[2] + 3.0, bhi_[2] - 3.0):
            fy = floor_top(x, z, start=blo_[1])
            legs.append((rbox((x - 1.5, fy - 0.2, z - 1.5), (x + 1.5, blo_[1] + 0.5, z + 1.5), 0.4), m.dark, None))
    k.mesh('$bed', legs); c.mount('$bed', '$02')
    bed_bolts = [(x, floor_top(x, z, start=blo_[1]) + 0.6, z + 1.6) for x in (blo_[0] + 4.0, bhi_[0] - 4.0) for z in (blo_[2] + 3.0, bhi_[2] - 3.0)]

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            P, b = kp.disc_brake(m, cx, cy, cz, s, R=13.0)
            brk[name] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^01', inboard=s), b)
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=13.8), [])
            brk[name + 'd'] = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=13.0)
    nodes = {'fl': '^flbrake', 'fr': '^frbrake', 'bl': '^blbrake', 'br': '^brbrake', 'bld': '^bldisc', 'brd': '^brdisc'}
    for name, node in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name[:2] + 'wheel', '^01' if name[0] == 'f' else '^train')

    tx0, tx1, tz0, tz1 = 28.0, 58.0, zc - 40.0, zc - 4.0
    ty1 = min(c.bottom_y(x, z, names=BODY) for x in (tx0 + 2, tx1 - 2) for z in (tz0 + 2, tz1 - 2)) + 0.1
    P, tank_bolts = kp.fuel_tank(m, tx0, tx1, tz0, tz1, ty1, 9.0, nbolts=1)
    k.mesh('^fueltank', P); c.mount('^fueltank', '$02')

    spp = []; sp_bolts = []
    for s in (1,):
        zz = zc + s * 56.0
        hx = (-14.0, 50.0)
        byy = [c.bottom_y(x, zz - s * 6.0, names=BODY) for x in hx]
        P, b = kp.side_pipe(m, s, hdr_end, zz, sp_y, 74.0, -20.0, 60.0, hx, byy)
        spp += P; sp_bolts += b
    k.mesh('^sidepipes', spp); c.mount('^sidepipes', '#headers', '$02')

    tops, bots, axl = [], [], []
    for nd in ('^lshock', '^rshock'):
        lo, hi = cm.box(nd); x = (lo[0] + hi[0]) / 2; z = (lo[2] + hi[2]) / 2
        tops.append((x, hi[1] - 1.5, z)); bots.append((x, lo[1] + 1.5, z))
        zi = z + (6.0 if z < 0 else -6.0)
        axl.append((119.5, c.top_y(119.5, zi, names=['^train']), zi))
    P, lift_bolts = kp.lift_shocks(m, tops, bots, axl, block_h=4.0)
    k.mesh('^liftkit', P); c.mount('^liftkit', '^train')

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-52.0, zc, names=['$roof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-52.0, hdr_y, zc), zc)); c.mount('$dice', '$roof')
    ax_, az_ = 150.0, zc + 40.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$roof']), az_)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$roof')
    hy1 = c.bottom_y(176.0, zc, names=BODY) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 172.0, hy1, zc, 28.0, 198.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$02')
    rk_lo, rk_hi = cm.box('$rack')
    rack_bolts = [(x, rk_lo[1] + 1.0, z) for x in (rk_lo[0] + 3.0, rk_hi[0] - 3.0) for z in (rk_lo[2] + 1.5, rk_hi[2] - 1.5)]

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=1.6), mutex=MX_RAD,
           remove=[FAN], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor'), bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', Pr('Oil Pump', 'Distributor'), attach=[CASE], bolts=fp_bolts[:1])
    k.part(63, 'Water Pump', 1, '#waterpump', Pr('Oil Pump'), attach=[CASE], remove=[FAN, 60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Distributor', scale=0.8), attach=[DIST])
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=2.4), custom=True,
           mutex=MX_RAD, remove=[FAN], bolts=rad_bolts, stands_for=[60])
    k.part(71, '4-Barrel Carb', 1, '#carb4', Pr('Twin Carbs', 'HotRod Dual Carbs', 'Hemi Dual Carbs'), custom=True, mutex=MX_CARB,
           attach=[MAN], remove=[AIRF], bolts=carb_bolts, stands_for=[CARB])
    k.part(72, 'Headers', 1, '#headers', Pr('Headers', 'Hemi Exhaust', 'Sports Exhaust', 'Dual Muffler'), custom=True,
           attach=[CASE], remove=[1072], bolts=hdr_bolts)
    k.part(160, 'Headlights', 2, '$headlights', Pr('Front Lights', 'Spotlights', 'Front Spots', 'Roof Spots'))
    k.part(161, 'Tail Lights', 2, '$taillights', Pr('Tail Lights', 'Left Tail'))
    bump = Pr('Grille Bar', 'Front Panel', 'Back Panel', 'Front Lights')
    k.part(162, 'Front Bumper', 2, '$05', bump, mutex=MX_FBUMP, bolts=fbump_bolts)
    k.part(163, 'Rear Bumper', 2, '$04', bump, mutex=MX_RBUMP, bolts=rbump_bolts)
    k.part(165, 'Front Seats', 2, '$fseats', Pr('Front Seats', 'Back Seats'), mutex=MX_SEAT, bolts=seat_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Front Seats', scale=1.6), custom=True, mutex=MX_SEAT, bolts=rs_bolts, stands_for=[165])
    k.part(175, 'Front Windshield Tinted', 2, '$fwindowt', Pr('Front Windshield Tinted', 'Back Windshield Tinted'), custom=True,
           mutex=MX_FWIN, attach=[ROOF], stands_for=[FWIN])
    k.part(178, 'Light Bar', 2, '$lightbar', Pr('Spotlights', 'Roof Spots', 'Front Spots', 'Service Light'), custom=True, attach=[ROOF], bolts=lbar_bolts)
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Fuzzy Dice'), custom=True, attach=[ROOF])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Taxi Sign', 'Service Light', 'Roof Rack'), custom=True, attach=[ROOF], bolts=ant_bolts)
    k.part(182, 'Roof Rack', 2, '$rack', Pr('Roof Rack', scale=1.6), custom=True, attach=[ROOF], bolts=rack_bolts)
    k.part(183, 'Camper Bed', 2, '$bed', Pr('Back Seats', 'Front Seats', scale=2.5), custom=True, bolts=bed_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BLB, remove=[BLW])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock', 'Left Shock'), mutex=MX_BRB, remove=[BRW])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan'), bolts=tank_bolts)
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1072, 'Side Pipes', 3, '^sidepipes', Pr('Sports Exhaust', 'Dual Muffler', 'Monster Exhaust', 'Hemi Exhaust', scale=1.0), custom=True,
           attach=[72], bolts=sp_bolts)
    k.part(1079, 'Lift Kit', 3, '^liftkit', Pr('B L Monster Shock', 'F L Monster Shock', 'Left Dual Shock'), custom=True,
           mutex=MX_LSH | MX_RSH, bolts=lift_bolts, stands_for=[LSHOCK, RSHOCK])
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Spare Wheel', 'Grille Bar', 'Roll Bar Support'), custom=True, bolts=hitch_bolts)

    k.patch(CARB, mutex=MX_CARB)
    k.patch(LSHOCK, mutex=MX_LSH); k.patch(RSHOCK, mutex=MX_RSH)
    k.patch(DIST, remove_dep=[64])
    k.patch(FWIN, mutex=MX_FWIN)
    k.patch(BLDOOR, remove_dep=[161]); k.patch(BRDOOR, remove_dep=[161])
    k.patch(ROOF, remove_dep=[175, 178, 180, 181, 182])
    k.patch(CASE, remove_dep=[62, 63, 72])
