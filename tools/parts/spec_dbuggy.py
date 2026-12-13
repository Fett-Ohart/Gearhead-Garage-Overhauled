"""Parts kit of the Doom Buggy (folder dbuggy), approved list (owner, 2026-12-12), batch 3: sensible off-road parts.
A tube-frame dune buggy with a rear air-cooled flat-4. It already has lights and spots, headers and a muffler, twin
carbs, a cage, dual shocks, dune wheels and a fuel tank, so the kit leaves those out.
Skipped as making no sense on it: radiator, performance radiator and water pump (air-cooled), tail lights and
headlights (it has its own), rear bumper (the engine hangs out the back), 4-barrel carb (twin carbs), side pipes,
hood scoop, spoiler, tint (no glass), chrome bumpers, roof rack (open cage), light bar (roof spots), roll bar (cage),
lift kit (it has dual shocks), sport wheels (dune wheels), nitrous (owner: muscle cars only).
Car space (x front negative, y up, z sideways; the driver sits on +z). The chassis tubes are the car's always-shown $01."""
import numpy as np
import kitparts as kp
from kitlib import tube, rbox, cyl

# INTERIOR tab (interior.py): an open frame buggy (no glass, doors, floor or roof): seat covers on its seats only
CABIN = {'parts': ['covers']}

SHOTS = {
    61: {'look': (-90, -16, -10, 60), 'camera': '230,50,0'},
    62: {'look': (66, -3, 14, 45), 'camera': '-60,30,0', 'tab': 1},
    64: {'look': (80, 0, 0, 70), 'camera': '-30,60,0', 'tab': 1},
    162: {'look': (-150, -14, 0, 110), 'camera': '254,15,0'},
    166: {'look': (-40, 6, 14, 70), 'camera': '40,40,0', 'parts': '+166,-116'},
    172: {'look': (-10, -6, 0, 110), 'camera': '60,60,0', 'parts': '+172'},
    180: {'look': (-50, 40, 0, 45), 'camera': '60,5,0', 'parts': '+180'},
    181: {'look': (100, 40, -36, 150), 'camera': '-90,25,0'},
    1073: {'look': (-110, -26, 0, 120), 'camera': '254,-25,0', 'tab': 3},
    1080: {'look': (110, -18, 0, 110), 'camera': '-30,10,0', 'tab': 3},
}

BLOCK, TRANS = 0, 11
SEATS, CAB, FLF, FRF, BLF, BRF = 110, 108, 100, 101, 102, 103
FLW, FRW, BLW, BRW, BLDUNE, BRDUNE = 1002, 1003, 1004, 1005, 1021, 1022
(MX_SEAT, MX_BLB, MX_BRB) = (1 << b for b in range(10, 13))


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    FRAME = ['$01']
    def rail_top(x, z): return c.top_y(x, z, names=FRAME)
    def rail_at(x, z_guess):   # the z of a frame rail near z_guess (scanning out from it) and its top
        for dz in np.arange(0.0, 3.01, 0.25):
            for z in (z_guess + dz, z_guess - dz):
                y = rail_top(x, z)
                if y is not None: return z, y
        raise ValueError(f'no rail at x {x} z {z_guess}')

    # ================================================================ A: engine
    # ---- Battery up front on the passenger (-z) side, on the centre rail and a strap to the outer rail; the cable
    # runs back along the centre rails to the starter on the engine
    bbx0, bbx1, bbz0, bbz1 = -97.0, -85.0, -16.0, -4.5
    tray = max(rail_top(x, -4.5) for x in (bbx0, bbx1))
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, bbx0, bbx1, bbz0, bbz1, tray,
                              [(-87.0, tray + 9.4, bbz1 - 2.0), (-80.0, tray + 1.6, -4.5), (-20.0, rail_top(-20.0, -4.5) + 1.2, -4.5),
                               (40.0, rail_top(40.0, -10.5) + 1.2, -10.5), (80.0, -12.0, -6.0), (slo[0] + 0.4, (slo[1] + shi[1]) / 2, slo[2] + 1.0)],
                              [(bbx0 + 1.0, tray + 9.4, bbz0 + 1.5), (bbx0 - 2.0, tray + 0.4, bbz0 + 1.0)], nbolts=1, height=9.0)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#starter')

    # ---- Mechanical fuel pump on the case front beside the gearbox, line up to the right carb
    fp_z = 14.0
    fp_x = c.hit_x(-4.0, fp_z, -220, names=['#ublock']) - 0.1
    P, fp_bolts = kp.fuel_pump(m, fp_x, -4.0, fp_z, [(fp_x - 3.0, 4.0, fp_z + 3.0), (73.0, 9.5, 19.0), (78.5, 10.4, 19.5)])
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#ublock')

    # ---- Distributor on the gearbox end of the case, wires to the 4 plugs on the head sides (2 a side)
    d_x, d_z = 65.0, -6.0
    d_y0 = c.top_y(d_x, d_z, names=['#trans'])
    dist = [(cyl((d_x, d_y0 - 0.3, d_z), (0, 1, 0), 2.0, 4.4, fillet=0.3), m.eng_dark, None),
            (cyl((d_x, d_y0 + 0.8, d_z), (0, 1, 0), 2.6, 0.8), m.steel, None)]
    plugs = []
    for s, node in ((-1, '#lintake'), (1, '#rintake')):
        for x in (74.0, 88.0):
            h = cm.ray((x, -4.0, s * 120.0), (0, 0, -s), names=[node])
            plugs.append(((x, -4.0, float(h[1][2]) + s * 0.1), (0.0, 0.3, s * 1.0)))
    k.mesh('#plugwires', dist + kp.plug_wires_inline(m, (d_x, d_y0 + 6.5, d_z), plugs, cap=True))
    c.mount('#plugwires', '#trans', '#lintake', '#rintake')

    # ================================================================ A: body
    # ---- Front push bar on the front frame ends: lower bar, two uprights and a top hoop ahead of the spots
    fx = c.hit_x(-20.0, 24.0, -220, names=['$frframe'])
    bar_x = fx - 6.0
    pts = [(bar_x + 3.0, -20.0, -31.0), (bar_x, -20.0, -26.0), (bar_x, -20.0, 26.0), (bar_x + 3.0, -20.0, 31.0)]
    P = [(tube(pts, 1.5, segs=14, per=6), m.black, None)]
    top = [(bar_x + 1.0, -21.0, -18.0), (bar_x - 1.0, -8.0, -16.0), (bar_x - 1.5, -5.0, -12.0), (bar_x - 1.5, -5.0, 12.0),
           (bar_x - 1.0, -8.0, 16.0), (bar_x + 1.0, -21.0, 18.0)]
    P.append((tube(top, 1.3, segs=12, per=6), m.black, None))
    bump_bolts = []
    for s in (-1, 1):
        hx = c.hit_x(-20.0, s * 24.0, -220, names=['$flframe' if s < 0 else '$frframe'])
        P.append((rbox((bar_x + 0.5, -22.4, s * 24.0 - 2.2), (hx + 0.4, -17.6, s * 24.0 + 2.2), 0.4), m.black, None))
        P.append((rbox((hx - 0.4, -23.6, s * 24.0 - 3.0), (hx + 0.2, -16.4, s * 24.0 + 3.0), 0.2), m.black, None))
        bump_bolts.append((hx - 0.8, -20.0, s * 24.0 + 1.6))
    k.mesh('$pushbar', P); c.mount('$pushbar', '$flframe', '$frframe')

    # ---- Steering wheel in front of the driver (+z), column down through the nose to the steering rod
    sb = (-134.5, c.top_y(-134.5, 4.0, names=['^steer']) + 2.4, 4.0)
    sw_c = (-40.0, 13.0, 18.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.8, 0.0), [(-46.0, 8.0, 17.0), (-80.0, -6.0, 12.0), (-118.0, -11.0, 7.0), sb], box_end=sb, r=10.5)
    k.mesh('$steering', P); c.mount('$steering', '^steer')

    # ================================================================ B: upgrades
    # ---- Racing seats (swap the Seats) on two seat bars across the floor rails
    rs, seat_bolts = [], []
    for xb in (-20.0, 6.0):
        for s in (-1, 1):
            zi, y_i = rail_at(xb, s * 4.5)
            zo, y_o = rail_at(xb, s * 34.0)
            rs.append((tube([(xb, y_i + 1.0, zi), (xb, y_o + 1.0, zo)], 1.0, smooth=False), m.dark, None))
            seat_bolts.append((xb, y_i + 2.0, zi + s * 1.5))
    for zm in (-19.0, 19.0):
        P, _ = kp.bucket(m, zm, -15.4, -24.0, 8.0, racing=True, riser=6.0)
        rs += P
    k.mesh('$rseats', rs); c.mount('$rseats', '$01')

    # ---- Aluminium skid plate under the nose, between the frame rails
    sk = []
    xs0, xs1 = -116.0, -84.0
    rails = [(x, rail_at(x, s * (10.0 if x < -110 else 4.5))[0]) for x in (xs0 + 4.0, xs1 - 2.0) for s in (-1, 1)]
    y_sk = min(c.bottom_y(x, z, names=FRAME) for x, z in rails) - 0.2
    sk.append((rbox((xs0, y_sk - 1.0, -15.0), (xs1, y_sk, 15.0), 0.4), m.alu, 1 / 16.0))
    for s in (-1, 1):   # front lip turned up to the front cross tube
        sk.append((tube([(xs0 - 5.0, y_sk + 3.5, s * 11.0), (xs0 + 0.5, y_sk - 0.5, s * 11.0)], 0.9, smooth=False), m.alu, None))
    sk_bolts = [(x, y_sk - 1.1, z) for x, z in rails]
    k.mesh('^skidplate', sk); c.mount('^skidplate', '$01')

    # ================================================================ running gear
    brk = {}
    for name, s, front in (('fl', -1, True), ('fr', 1, True), ('bl', -1, False), ('br', 1, False)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        if front:
            P, b = kp.disc_brake(m, cx, cy, cz, s, R=9.5)
            brk[name] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 6.0), '^lsusp' if s < 0 else '^rsusp', inboard=s), b[:1])
        else:
            brk[name] = (kp.drum_brake(m, cx, cy, cz, s, R=10.8), [])
            P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=10.2)
            brk[name + 'd'] = (P, b)
    nodes = {'fl': ('^flbrake', '^lsusp'), 'fr': ('^frbrake', '^rsusp'), 'bl': ('^blbrake', '^baxle'), 'br': ('^brbrake', '^baxle'),
             'bld': ('^bldisc', '^baxle'), 'brd': ('^brdisc', '^baxle')}
    for name, (node, on) in nodes.items():
        k.mesh(node, brk[name][0]); c.mount(node, on)

    # ================================================================ E: extras
    hdr_y = c.bottom_y(-44.0, 12.0, names=['$cabroof'], start=0.0)
    k.mesh('$dice', kp.fuzzy_dice(m, (-44.0, hdr_y, 12.0), 12.0)); c.mount('$dice', '$cabroof')
    ax_, az_ = 100.0, -36.0
    P, ant_bolts = kp.cb_antenna(m, ax_, c.top_y(ax_, az_, names=['$blframe']), az_, length=70.0)
    k.mesh('$cbantenna', P); c.mount('$cbantenna', '$blframe')
    hy1 = c.bottom_y(104.0, 12.0, names=FRAME) + 0.1
    P, hitch_bolts = kp.tow_hitch(m, 101.0, hy1, 0.0, 12.0, 122.0)
    k.mesh('^towhitch', P); c.mount('^towhitch', '$01')

    # ================================================================ part records
    Pr = c.price
    k.part(61, 'Battery', 1, '#battery', Pr('Starter Motor', 'Flywheel', 'Air Filter', scale=1.2), bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', Pr('Air Filter', 'Starter Motor'), attach=[BLOCK], bolts=fp_bolts[:1])
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Flywheel', scale=0.9), attach=[TRANS])
    k.part(162, 'Front Bumper', 2, '$pushbar', Pr('Front Spots', 'Roof Spots', 'Front Lights', scale=1.2), bolts=bump_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod'), bolts=sw_bolts)
    k.part(172, 'Racing Seats', 2, '$rseats', Pr('Seats', scale=2.5), custom=True, mutex=MX_SEAT, bolts=seat_bolts, stands_for=[SEATS])
    k.part(180, 'Fuzzy Dice', 2, '$dice', Pr('Seats'), custom=True, attach=[CAB])
    k.part(181, 'CB Antenna', 2, '$cbantenna', Pr('Roof Spots', 'Front Spots'), custom=True, attach=[BLF], bolts=ant_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', scale=1.5)
    k.part(1060, 'Front Left Brake', 3, '^flbrake', brake, remove=[FLW], bolts=brk['fl'][1])
    k.part(1061, 'Front Right Brake', 3, '^frbrake', brake, remove=[FRW], bolts=brk['fr'][1])
    k.part(1062, 'Back Left Brake', 3, '^blbrake', Pr('Back Left Shock'), mutex=MX_BLB, remove=[BLW, BLDUNE])
    k.part(1063, 'Back Right Brake', 3, '^brbrake', Pr('Back Left Shock'), mutex=MX_BRB, remove=[BRW, BRDUNE])
    disc = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=2.0)
    k.part(1070, 'Back Left Disc Brake', 3, '^bldisc', disc, custom=True, mutex=MX_BLB, remove=[BLW, BLDUNE], bolts=brk['bld'][1], stands_for=[1062])
    k.part(1071, 'Back Right Disc Brake', 3, '^brdisc', disc, custom=True, mutex=MX_BRB, remove=[BRW, BRDUNE], bolts=brk['brd'][1], stands_for=[1063])
    k.part(1073, 'Skid Plate', 3, '^skidplate', Pr('Undercarraige', 'Engine Undercarraige'), custom=True, bolts=sk_bolts)
    k.part(1080, 'Tow Hitch', 3, '^towhitch', Pr('Front Spots', 'Roof Spots', 'Back Axle', scale=0.6), custom=True, bolts=hitch_bolts)

    k.patch(SEATS, mutex=MX_SEAT)
    k.patch(TRANS, remove_dep=[64])
    k.patch(BLOCK, remove_dep=[62])
    k.patch(CAB, remove_dep=[180])
    k.patch(BLF, remove_dep=[181])
