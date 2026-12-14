"""Parts kit of the Indycar Racer (folder Indycar), approved list (owner, 2026-12-12), batch 3.
Racing-sensible parts only. Stock hidden parts: radiator (in the left sidepod), battery (right sidepod), fuel cell
between the cockpit and the engine, fuel pump and water pump on the front of the block, plug wires (no distributor
part: the cap sits on the back of the intake), four disc brakes, the driver's seat and a small racing wheel (the
cockpit has neither). Upgrades: the turbo (the car's own unused #turbo mesh, on the intake) and the performance
radiator. Left out as making no sense on a single-seat racer: headlights, tail lights, bumpers and chrome bumpers,
tint, roof rack, fuzzy dice, CB antenna, tow hitch, hood scoop (it has intakes), rear spoiler (it has wings),
side pipes and headers (its own racing exhausts), 4-barrel carb, disc brake kit (discs already), sport wheels,
bucket seats. Full-range pass (owner, 2026-12-13): carbon brakes (black carbon rotors, red calipers) swap each disc
brake as the brake upgrade. Car space of the Enhanced remodel (x front negative, y up, z sideways)."""
import numpy as np
import kitparts as kp
from kitlib import rbox, tube

# INTERIOR tab (interior.py): an open cockpit: its seat and steering wheel only, no trim
CABIN = {'only_mark': True}

SHOTS = {
    60: {'look': (-4, -8, -38, 80), 'camera': '411,40,0', 'tab': 1, 'parts': '+60,-105'},
    70: {'look': (-4, -8, -38, 80), 'camera': '411,40,0', 'tab': 1, 'parts': '+70,-105'},
    61: {'look': (0, -12, 34, 70), 'camera': '97,40,0', 'tab': 1, 'parts': '+61,-106'},
    62: {'look': (12, -4, -12, 60), 'camera': '300,40,0', 'tab': 1, 'parts': '+62,-104,-107'},
    63: {'look': (12, -2, 12, 60), 'camera': '200,40,0', 'tab': 1, 'parts': '+63,-104,-107'},
    64: {'look': (36, 4, 0, 90), 'camera': '330,60,0', 'tab': 1, 'parts': '+64,-104,-107'},
    73: {'look': (36, 10, 0, 80), 'camera': '330,50,0', 'tab': 1, 'parts': '+73,-104,-107'},
    164: {'look': (-24, 4, 0, 80), 'camera': '60,60,0', 'parts': '+164'},
    166: {'look': (-44, 12, 0, 60), 'camera': '60,40,0', 'parts': '+166'},
    1064: {'look': (0, -8, 0, 80), 'camera': '-60,40,0', 'tab': 3, 'parts': '+1064,-104,-107'},
}

BLOCK, INTAKE = 3, 2
BFUSE, LINTAKE, RINTAKE, EHOUSE = 104, 105, 106, 107
FLW, FRW, BLW, BRW = 1005, 1006, 1007, 1008

# Racing tires and rims only from the wheels library (no whitewalls or raised letters on a single-seat racer):
# drag slicks and low-profile tires, slotted mag and alloy rims (wheels.py library folders)
LIBRARY = [f'{pos}_{kind}' for pos in ('front_left', 'front_right', 'back_left', 'back_right')
           for kind in ('rim_steel', 'rim_mag', 'rim_alloy', 'tyre_slick', 'tyre_lowpro')]   # the tires sit on the steel rim spot
MX_RAD = 1 << 20   # the Indycar uses bits 0-10
MX_CB = {'fl': 1 << 21, 'fr': 1 << 22, 'bl': 1 << 23, 'br': 1 << 24}   # each disc brake and its carbon brake


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    blo, bhi = cm.box('#block'); zb = (blo[2] + bhi[2]) / 2
    bx0, bx1, by0, by1 = blo[0], bhi[0], blo[1], bhi[1]
    FLOOR = ['$01']
    fy = -20.1

    # ================================================================ engine bay (under the engine cover)
    # ---- Radiator standing in the left sidepod, hoses to the front of the block
    rx0, rx1 = -6.0, -2.5
    rz0, rz1 = -50.0, -27.0
    rfloor = c.top_y(-4.0, -38.0, names=FLOOR, start=0.0)
    ry0, ry1 = rfloor + 3.4, 1.5
    fx = c.hit_x(-2.0, -10.0, -220, names=['#block'])
    top_hose = [(2.0, ry1 + 2.4, -28.0), (8.0, 2.0, -16.0), (fx + 0.3, -1.0, -10.0)]
    wp_x, wp_y, wp_z = c.hit_x(-2.0, 12.0, -220, names=['#block']) + 0.3, -2.0, 12.0
    bot_hose = [(2.0, ry0 - 1.6, -29.0), (6.0, -16.0, -10.0), (wp_x - 5.0, -16.0, 6.0), (wp_x - 3.5, wp_y - 4.6, wp_z)]
    def rad(core, tank, hose, thick=0.0):
        return kp.radiator(m, rx0, rx1, rz0, rz1, rfloor, ry0, ry1, core, tank, hose, top_hose, bot_hose, thick)
    P, rad_bolts = rad(m.radcore, m.eng_dark, m.rubber)
    k.mesh('#radiator', P); c.mount('#radiator', '$01', '#block')
    P, wp_bolts = kp.water_pump(m, wp_x, wp_y, wp_z, 2)
    k.mesh('#waterpump', P); c.mount('#waterpump', '#block')

    # ---- Battery in the right sidepod, cable along the floor to the starter
    slo, shi = cm.box('#starter')
    P, bat_bolts = kp.battery(m, -6.0, 5.0, 28.0, 38.0, fy,
                              [(-3.0, fy + 9.0, 27.0), (6.0, fy + 1.0, 24.0), (40.0, fy + 1.0, 16.0), (slo[0] + 1.0, slo[1] - 0.2, (slo[2] + shi[2]) / 2)],
                              [(6.0, fy + 9.0, 39.0), (7.0, fy + 0.6, 39.0)], nbolts=1, height=10.0)
    k.mesh('#battery', P); c.mount('#battery', '$01', '#starter')

    # ---- Fuel pump low on the left front of the block, line over the intake to the carb
    clo, chi = cm.box('#carb')
    fpx, fpy, fpz = c.hit_x(-5.0, -14.0, -220, names=['#block']) - 0.2, -5.0, -14.0
    line = [(fpx - 3.6, fpy + 3.8, fpz + 2.6), (fpx - 3.0, 9.0, fpz + 3.0), (fpx + 6.0, 14.0, -6.0), (clo[0] - 1.0, 15.0, -2.0), (clo[0] + 0.3, 15.0, -1.0)]
    P, fp_bolts = kp.fuel_pump(m, fpx, fpy, fpz, line, axis=(-1, 0, 0))
    k.mesh('#fuelpump', P); c.mount('#fuelpump', '#block', '#carb')

    # ---- Plug wires: 8 plugs along the heads, the cap on the back of the intake
    L = bx1 - bx0
    plug_x = [bx0 + L * f for f in (0.2, 0.38, 0.56, 0.74)]
    plug_y = by0 + 0.62 * (by1 - by0)
    cap_x = 62.0
    cap_top = c.top_y(cap_x, 0.0, names=['#intake']) + 3.2
    k.mesh('#plugwires', kp.plug_wires(m, cm, '#block', (cap_x, cap_top, 0.0), plug_x, plug_y, zb, 17.0, cap=True))
    c.mount('#plugwires', '#block', '#intake')

    # ---- Fuel cell on the floor between the cockpit and the engine
    tx0, tx1, tz0, tz1 = -8.0, 6.5, -17.0, 17.0
    P, _ = kp.fuel_tank(m, tx0, tx1, tz0, tz1, fy + 19.0, 19.0, nbolts=0)
    tank_bolts = [(tx0 + 7.0, fy + 19.6, tz0 + 2.0), (tx1 - 7.0, fy + 19.6, tz1 - 2.0)]
    P.append((tube([(tx0 + 3.0, fy + 19.0, tz1 - 4.0), (tx0 + 3.0, fy + 21.0, tz1 - 4.0), (fpx - 3.0, fy + 21.0, fpz), (fpx - 2.6, fpy - 3.0, fpz)], 0.6), m.rubber, None))
    k.mesh('^fueltank', P); c.mount('^fueltank', '$01')

    # ---- Driver's seat and a small racing wheel
    P, seat_bolts = kp.bucket(m, 0.0, fy, -31.0, -13.0, racing=True, w=18.0, riser=1.6)
    k.mesh('$seat', P); c.mount('$seat', '$01')
    sw_c = (-46.0, 13.0, 0.0)
    sb = (-70.0, fy + 2.6, 0.0)
    P, sw_bolts = kp.steering(m, sw_c, (1.0, 0.45, 0.0), [(-52.0, 9.0, 0.0), (-62.0, 0.0, 0.0), sb], box_end=sb, r=7.0)
    k.mesh('$steering', P); c.mount('$steering', '$01')

    # ================================================================ upgrades
    P, _ = rad(m.alucore, m.alu, m.silicone, 1.2)
    k.mesh('#pradiator', P); c.mount('#pradiator', '$01', '#block')

    # ================================================================ brakes (discs all round, on the wishbones)
    brk = {}
    for name, s in (('fl', -1), ('fr', 1), ('bl', -1), ('br', 1)):
        cx, cy, cz = kp.wheel_hub(cm, '^' + name + 'wheel', s)
        P, b = kp.disc_brake(m, cx, cy, cz, s, R=10.5)
        brk[name] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^' + name + 'susp', inboard=s), b)
        node = '^' + name + 'brake'
        k.mesh(node, brk[name][0]); c.mount(node, '^' + name + 'wheel', '^' + name + 'susp')
        P, b = kp.disc_brake(m, cx, cy, cz, s, disc_kit=True, R=10.5)
        P[1] = (P[1][0], m.black, P[1][2])   # carbon-ceramic rotor
        brk[name + 'c'] = (P + kp.hub_link(m, cm, (cx, cy, cz - s * 7.0), '^' + name + 'susp', inboard=s), b)
        k.mesh(node + 'c', brk[name + 'c'][0]); c.mount(node + 'c', '^' + name + 'wheel', '^' + name + 'susp')

    # ================================================================ part records
    Pr = c.price
    k.part(60, 'Radiator', 1, '#radiator', Pr('Cooling Fan', 'Cooling Shroud', 'Oil Pump', 'Fan Cover', scale=2.4), mutex=MX_RAD,
           remove=[LINTAKE], bolts=rad_bolts)
    k.part(61, 'Battery', 1, '#battery', Pr('Alternator', 'Starter Motor', scale=1.5), remove=[RINTAKE], bolts=bat_bolts)
    k.part(62, 'Fuel Pump', 1, '#fuelpump', Pr('Oil Pump', 'Distributor', scale=1.5), attach=[BLOCK], remove=[BFUSE], bolts=fp_bolts)
    k.part(63, 'Water Pump', 1, '#waterpump', Pr('Oil Pump', scale=1.5), attach=[BLOCK], remove=[BFUSE, 60], bolts=wp_bolts)
    k.part(64, 'Spark Plug Wires', 1, '#plugwires', Pr('Air Filter', 'Distributor', scale=1.2), attach=[BLOCK], remove=[BFUSE])
    k.part(70, 'Performance Radiator', 1, '#pradiator', Pr('Hemi Cooling Fan', 'Cooling Shroud', 'Cooling Fan', scale=3.6), custom=True,
           mutex=MX_RAD, remove=[LINTAKE], bolts=rad_bolts, stands_for=[60])
    k.part(73, 'Turbo', 1, '#turbo', Pr('Hemi Turbocharger & Blower', 'HotRod Blower', 'Intake Tubing', scale=1.5), custom=True,
           attach=[INTAKE], remove=[BFUSE])
    k.part(164, 'Seat', 2, '$seat', Pr('Front Seats', scale=1.5), bolts=seat_bolts)
    k.part(166, 'Steering Wheel', 2, '$steering', Pr('Steering Rod', scale=1.5), bolts=sw_bolts)
    brake = Pr('Front Left Shock', 'Back Left Shock', 'Left Shock', 'Left Dual Shock', scale=2.5)
    for pid, nm, name, w in ((1060, 'Front Left Brake', 'fl', FLW), (1061, 'Front Right Brake', 'fr', FRW),
                             (1062, 'Back Left Brake', 'bl', BLW), (1063, 'Back Right Brake', 'br', BRW)):
        k.part(pid, nm, 3, '^' + name + 'brake', brake, mutex=MX_CB[name], remove=[w], bolts=brk[name][1])
    carbon = Pr('Left Dual Shock', 'Back Left Shock', 'Front Left Shock', scale=4.0)
    for pid, nm, name, w, stock in ((1070, 'Front Left Carbon Brake', 'fl', FLW, 1060), (1071, 'Front Right Carbon Brake', 'fr', FRW, 1061),
                                    (1072, 'Back Left Carbon Brake', 'bl', BLW, 1062), (1073, 'Back Right Carbon Brake', 'br', BRW, 1063)):
        k.part(pid, nm, 3, '^' + name + 'brakec', carbon, custom=True, mutex=MX_CB[name], remove=[w], bolts=brk[name + 'c'][1],
               stands_for=[stock])
    k.part(1064, 'Fuel Tank', 3, '^fueltank', Pr('Fuel Tank', 'Oil Pan', 'Oilpan', scale=2.0), remove=[BFUSE], bolts=tank_bolts)

    k.patch(INTAKE, remove_dep=[73])
    k.patch(BLOCK, remove_dep=[62, 63, 64])
