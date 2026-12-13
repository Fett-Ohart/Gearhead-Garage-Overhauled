"""Semi tractors (kind "rig", ids 750-799). Run: python3 -I rigs_semis.py <out dir> [stem ...]
64 game units a metre, real proportions squeezed to about 7.5 m so the tractor fits the workshop, lot and auction."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402
from kit import modernize, tally, lug_ring  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, VINYL, lug_wheel, rig_rules, save_kind  # noqa: E402

PETE_RED = (0.62, 0.06, 0.07)


def long_nose(name, *, paint, L=480, W=156, axf=158, tandem=(-136, -218), td=66, hood_len=132, hood_w=82,
              y_hood=(118, 112), cab_len=92, sleeper_len=100, y_roof=190, y_sleeper=212, engine="diesel",
              square_lamps=False, stacks=True, visor=True, split_glass=False, horns=True, fairing=False):
    """A classic long-hood sleeper tractor: a narrow tall hood with its fenders swept out over the steer wheels, a
    tall chrome grille in a surround, a square cab with a two-piece windshield, a sleeper behind it, chrome stacks
    behind the sleeper, polished tanks under the doors, the fifth wheel over the tandem drive axles.
    Returns the model (rules set)."""
    m = Model(name)
    m.engine = engine
    xf, xr = L / 2, -L / 2
    hw = W / 2
    R = td / 2
    yw = G + R
    xa = xf - hood_len                      # cowl: hood meets the cab
    xc = xa - cab_len                       # cab back
    xs = xc - sleeper_len                   # sleeper back
    ys_frame = G + 58                       # frame rail top
    hh = hood_w / 2
    yh0, yh1 = G + y_hood[0], G + y_hood[1]  # hood top at the cowl and at the nose
    hood_top = lambda x: yh0 + (yh1 - yh0) * max(0.0, min(1.0, (x - xa) / hood_len))
    y_floor = G + 80
    y_belt = G + 128
    y_glass = G + y_roof - 14
    yr = G + y_roof
    ysl = G + y_sleeper
    xg = xf - 6                              # grille face

    # ---------------- frame and running gear ----------------
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Frame Rail", "Box", xr + 6, xf - 14, ys_frame - 26, ys_frame, sz * 22, sz * 30, color=BLACK,
               region=GEAR, part="Frame", edge=1, steps=1, smooth=True)
    for i, x in enumerate((xf - 30, xa - 40, xc - 20, xs - 30, tandem[0] - 40, xr + 14)):
        m.span(f"Crossmember {i + 1}", "Box", x - 3, x + 3, ys_frame - 22, ys_frame - 4, -22, 22, color=BLACK, region=GEAR,
               part="Frame")
    # steer axle (I-beam), leaf springs, shocks
    m.span("Steer Axle Beam", "Box", axf - 4, axf + 4, yw - 6, yw + 4, -(hw - 24), hw - 24, color=BLACK, region=GEAR,
           part="Steer Axle", edge=1, steps=1)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Kingpin", "Round", (axf, yw, sz * (hw - 26)), (9, 14, 9), DARK, region=GEAR, part="Steer Axle")
        m.span(f"{side} Front Spring", "Box", axf - 46, axf + 46, yw + 4, yw + 10, sz * 21, sz * 31, color=DARK,
               region=GEAR, part="Front Springs", edge=1, steps=1)
        m.add(f"{side} Front Shock", "Round", (axf + 20, yw + 16, sz * 33), (4.5, 26, 4.5), (0.85, 0.75, 0.10), region=GEAR,
              part="Front Shocks", rot=(0, 0, 12))
    # tandem drive axles: housing, diff pumpkin, air bags, torque rods
    for where, x in (("Front", tandem[0]), ("Rear", tandem[1])):
        m.add(f"{where} Axle Housing", "Round", (x, yw, 0), (12, 2 * (hw - 30), 12), DARK, region=GEAR, rot=(90, 0, 0),
              part=f"{where} Drive Axle")
        m.add(f"{where} Differential", "Ball", (x, yw, 0), (34, 30, 30), DARK, region=GEAR, part=f"{where} Drive Axle")
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} {where} Air Bag", "Round", (x - 20, ys_frame - 14, sz * 26), (17, 20, 17), RUBBER, region=GEAR,
                  part="Air Ride", smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Trailing Arm", "Box", tandem[1] - 30, tandem[0] + 34, yw + 2, yw + 8, sz * 23, sz * 29,
               color=BLACK, region=GEAR, part="Air Ride")
    # transmission and driveshafts
    m.add("Transmission Case", "Box", (xa - 48, ys_frame - 24, 0), (62, 30, 30), DARK, region=GEAR, part="Transmission",
          edge=3, steps=1, smooth=True)
    m.add("Bell Housing", "Round", (xa - 12, ys_frame - 20, 0), (40, 12, 40), DARK, region=GEAR, rot=(0, 0, 90),
          part="Transmission")
    ld = (xa - 80) - (tandem[0] + 16)
    m.add("Main Driveshaft", "Round", ((xa - 80 + tandem[0] + 16) / 2, ys_frame - 26, 0), (7, ld, 7), STEEL, region=GEAR,
          rot=(0, 0, 90), part="Driveshafts")
    m.add("Inter-Axle Shaft", "Round", ((tandem[0] + tandem[1]) / 2, yw + 8, 0), (6, tandem[0] - tandem[1] - 30, 6), STEEL,
          region=GEAR, rot=(0, 0, 90), part="Driveshafts")
    # fifth wheel over the tandem, slightly ahead of its middle
    xfw = (tandem[0] + tandem[1]) / 2 + 12
    m.add("Fifth Wheel Plate", "Round", (xfw, ys_frame + 10, 0), (74, 6, 74), (0.12, 0.12, 0.13), region=GEAR,
          part="Fifth Wheel", smooth=True)
    m.span("Fifth Wheel Throat", "Box", xfw - 38, xfw - 8, ys_frame + 10, ys_frame + 14, -8, 8, color=BLACK, region=GEAR,
           part="Fifth Wheel")
    m.span("Fifth Wheel Mount", "Box", xfw - 22, xfw + 22, ys_frame, ys_frame + 8, -32, 32, color=DARK, region=GEAR,
           part="Fifth Wheel")
    m.add("Fifth Wheel Handle", "Box", (xfw + 2, ys_frame + 6, 38), (3, 3, 18), (0.85, 0.15, 0.10), region=GEAR,
          part="Fifth Wheel")
    # air tanks and gladhands
    for i, x in enumerate((xs + 20, xs - 18)):
        m.add(f"Air Tank {i + 1}", "Round", (x, ys_frame - 16, 0), (22, 36, 22), (0.75, 0.75, 0.77), region=GEAR,
              rot=(90, 0, 0), part="Air Tanks", smooth=True)
    m.add("Gladhand Red", "Round", (xs - 6, ys_frame + 30, 10), (6, 4, 6), (0.80, 0.10, 0.08), region=GEAR, part="Gladhands")
    m.add("Gladhand Blue", "Round", (xs - 6, ys_frame + 30, -10), (6, 4, 6), (0.10, 0.25, 0.75), region=GEAR,
          part="Gladhands")
    m.span("Gladhand Bracket", "Box", xs - 9, xs - 3, ys_frame + 22, ys_frame + 34, -16, 16, color=CHROME, region=GEAR,
           part="Gladhands")
    # deck plate between the sleeper and the fifth wheel
    m.span("Deck Plate", "Box", xfw + 40, xs - 2, ys_frame + 2, ys_frame + 5, -36, 36, color=ALU, finish=GRILLE, region=BODY)

    # ---------------- wheels and brakes ----------------
    zs = hw - 13                    # steer wheel middle
    zo, zi = hw - 12, hw - 34       # duals: outer / inner middles
    for side, sz in (("Left", 1), ("Right", -1)):
        lug_wheel(m, f"{side} Steer Wheel", axf, sz * zs, td, 21)
        m.add(f"{side} Steer Brake Drum", "Round", (axf, yw, sz * (zs - 15)), (td * 0.52, 9, td * 0.52), DARK, region=GEAR,
              rot=(90, 0, 0), part=f"{side} Steer Brakes")
        m.add(f"{side} Steer Brake Chamber", "Round", (axf - 16, yw + 12, sz * (zs - 22)), (10, 10, 10), BLACK,
              region=GEAR, rot=(90, 0, 0), part=f"{side} Steer Brakes")
        for where, x in (("Front", tandem[0]), ("Rear", tandem[1])):
            lug_wheel(m, f"{side} {where} Drive Wheels", x, sz * zo, td, 20, inner=sz * zi)
            m.add(f"{side} {where} Brake Drum", "Round", (x, yw, sz * (zi - 14)), (td * 0.52, 9, td * 0.52), DARK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
            m.add(f"{side} {where} Brake Chamber", "Round", (x + 16, yw + 12, sz * (zi - 20)), (11, 12, 11), BLACK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
        # quarter fenders over the tandem and mud flaps behind it
        for where, x in (("Front", tandem[0]), ("Rear", tandem[1])):
            z_out = sz * (hw - 1)
            z_in = sz * (hw - 45)
            m.outline(f"{side} {where} Quarter Fender", arc_pts(x, yw, R + 4, R + 6.5, 35, 145, 14),
                      min(z_in, z_out), max(z_in, z_out), color=BLACK, region=GEAR, part="Quarter Fenders", smooth=True)
        m.add(f"{side} Mud Flap", "Box", (tandem[1] - R - 12, G + 32, sz * (hw - 22)), (2, 50, 44), RUBBER, region=GEAR,
              part="Mud Flaps")
        m.add(f"{side} Mud Flap Hanger", "Box", (tandem[1] - R - 12, G + 60, sz * (hw - 22)), (4, 4, 46), CHROME,
              region=GEAR, part="Mud Flaps")
        m.add(f"{side} Tail Light", "Box", (tandem[1] - R - 14, G + 66, sz * (hw - 30)), (3, 7, 16), RED, finish=LIGHT,
              region=BODY, part="Tail Lights")

    # ---------------- engine (big inline six under the long hood) ----------------
    e = xa + hood_len * 0.42                 # block middle
    b = ys_frame - 18
    m.add("Engine Block", "Box", (e, b + 26, 0), (110, 52, 42), (0.85, 0.82, 0.70), region=ENGINE, special=1, edge=3,
          steps=1, smooth=True)   # the off-white "Cat yellow"-free generic diesel colour
    m.add("Oil Pan", "Box", (e - 4, b - 4, 0), (96, 12, 34), DARK, region=ENGINE, part="Engine Block", edge=2, steps=1)
    m.add("Valve Cover", "Box", (e, b + 58, 4), (104, 10, 26), (0.85, 0.82, 0.70), region=ENGINE, part="Cylinder Head",
          edge=2, steps=1, smooth=True)
    m.add("Cylinder Head Casting", "Box", (e, b + 50, 4), (106, 8, 30), DARK, region=ENGINE, part="Cylinder Head")
    m.add("Engine Brake Housing", "Box", (e, b + 66, 4), (90, 6, 22), (0.15, 0.15, 0.16), region=ENGINE,
          part="Engine Brake", edge=1, steps=1)
    m.add("Turbo Housing", "Ball", (e - 30, b + 46, -30), (24, 24, 24), GREY, region=ENGINE, part="Turbocharger")
    m.add("Turbo Inlet", "Round", (e - 30, b + 46, -42), (14, 10, 14), ALU, region=ENGINE, rot=(90, 0, 0),
          part="Turbocharger")
    for i in range(6):
        m.add(f"Exhaust Port {i + 1}", "Box", (e - 45 + i * 18, b + 40, -24), (12, 8, 6), (0.45, 0.33, 0.25),
              region=ENGINE, part="Exhaust Manifold")
    m.add("Manifold Log", "Box", (e - 2, b + 40, -28), (100, 7, 5), (0.45, 0.33, 0.25), region=ENGINE,
          part="Exhaust Manifold")
    m.add("Injection Pump Body", "Box", (e - 10, b + 28, 26), (44, 16, 12), GREY, region=ENGINE, part="Injection Pump",
          edge=1.5, steps=1)
    for i in range(6):
        m.add(f"Injector Line {i + 1}", "Round", (e - 45 + i * 18, b + 44, 18), (2, 26, 2), CHROME, region=ENGINE,
              rot=(90, 0, 0), part="Injection Pump")
    m.pair("Fuel Filter", "Round", e - 52, e - 44, b + 22, b + 40, 26, 34, color=(0.10, 0.30, 0.65), region=ENGINE,
           part="Fuel Filters")
    m.add("Oil Filter Can", "Round", (e + 20, b + 8, 26), (12, 20, 12), (0.85, 0.65, 0.10), region=ENGINE,
          part="Oil Filter")
    m.add("Air Compressor Body", "Round", (e + 38, b + 18, 28), (16, 22, 16), GREY, region=ENGINE, rot=(0, 0, 90),
          part="Air Compressor")
    m.add("Air Dryer Can", "Round", (xa + 10, ys_frame - 10, -(hw - 46)), (14, 22, 14), (0.85, 0.85, 0.87),
          region=ENGINE, part="Air Dryer")
    m.add("Starter Motor", "Round", (e - 52, b + 6, 24), (12, 28, 12), DARK, region=ENGINE, special=2, rot=(0, 0, 90),
          part="Starter")
    m.add("Alternator Body", "Round", (e + 52, b + 40, -22), (18, 14, 18), GREY, region=ENGINE, rot=(0, 0, 90),
          part="Alternator")
    m.add("Water Pump Body", "Round", (e + 58, b + 24, 0), (16, 10, 16), GREY, region=ENGINE, rot=(0, 0, 90),
          part="Water Pump")
    m.add("Fan Blades", "Wheel", (e + 66, b + 34, 0), (56, 56, 5), (0.15, 0.15, 0.16), region=ENGINE, special=3,
          rot=(0, 90, 0), part="Fan")
    m.add("Radiator Core", "Box", (xg - 14, b + 34, 0), (6, 62, 64), DARK, finish=GRILLE, region=ENGINE, part="Radiator")
    m.add("Radiator Tank", "Box", (xg - 14, b + 67, 0), (8, 5, 64), (0.70, 0.55, 0.20), region=ENGINE, part="Radiator")
    m.add("Charge Air Cooler Core", "Box", (xg - 9, b + 34, 0), (4, 62, 62), (0.30, 0.30, 0.33), finish=GRILLE,
          region=ENGINE, part="Charge Air Cooler")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Air Cleaner", "Round", (xa + 9, G + 110, sz * (cz_ := hw - 18)), (18, 40, 18), CHROME,
              region=ENGINE, part="Air Cleaners", smooth=True)
        m.add(f"{side} Air Cleaner Cap", "Round", (xa + 9, G + 129, sz * cz_), (20, 3, 20), CHROME, region=ENGINE,
              part="Air Cleaners", smooth=True)
    m.span("Battery Pack", "Box", xc + 8, xc + 52, ys_frame - 20, ys_frame - 4, -(hw - 18), -(hw - 40), color=BLACK,
           region=ENGINE, part="Batteries", edge=1, steps=1)

    # ---------------- hood, fenders, grille, bumper, lights ----------------
    secs = []
    for x in (xa, xa + 30, xa + 70, xg - 20, xg - 6, xg):
        t = hood_top(x)
        secs.append((x, ys_frame + 14, t, hh, hh - 4.5, 0.18 if x < xg - 1 else 0.1))
    shell(m, "Hood Body", secs, paint=True, color=paint, part="Hood")
    # the hood's fender skirts: swept from the cowl to the bumper, over the steer wheels
    fz0, fz1 = hh - 2, hw - 1
    pts = [(xa + 6, G + 64), (xa + 20, G + 60), (axf - R - 14, G + 58), (axf - R - 6, G + 64)]
    pts += [(axf + (R + 9) * math.cos(math.radians(a)), yw + (R + 9) * math.sin(math.radians(a)))
            for a in range(170, 10, -20)]
    pts += [(axf + R + 8, G + 58), (xg - 4, G + 56), (xg + 2, G + 68), (xg - 2, G + 82), (xg - 30, G + 92),
            (axf + 6, G + 100), (axf - 40, G + 104), (xa + 20, G + 108), (xa + 6, G + 104)]
    for side, sz in (("Left", 1), ("Right", -1)):
        m.outline(f"{side} Fender Skirt", pts, sz * fz0 if sz > 0 else -fz1, sz * fz1 if sz > 0 else -fz0, paint=True,
                  color=paint, region=BODY, part=f"{side} Front Fender", smooth=True, edge=2.5)
        # the fender's crown: a rounded top over the wheel joining the hood side
        m.add(f"{side} Fender Crown", "Shell", ((xa + xg) / 2 + 6, G + 98, sz * (hh + (fz1 - hh) / 2 - 1)),
              (xg - xa - 10, 16, fz1 - hh + 2),
              sections=[[-(xg - xa - 10) / 2, -8, 4, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                        [-(xg - xa) / 4, -8, 8, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                        [(xg - xa) / 8, -8, 6, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                        [(xg - xa - 10) / 2, -8, -2, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8]],
              paint=True, color=paint, region=BODY, part=f"{side} Front Fender", smooth=True)
        m.add(f"{side} Fender Liner", "Outline", (axf, yw + 6, sz * (hh + 4)), (2 * R + 18, R + 12, 3),
              points=[[round((R + 9) * math.cos(math.radians(a)), 2), round((R + 9) * math.sin(math.radians(a)) - 6, 2)]
                      for a in range(0, 181, 20)] + [[-(R + 9), -6], [R + 9, -6]],
              cuts=[], color=BLACK, region=BODY, node=FRAME)
    # grille: a tall chrome surround with a dark mesh and fine bars
    gy0, gy1 = ys_frame + 16, hood_top(xg) - 4
    m.span("Grille Mesh", "Box", xg - 3, xg + 0.5, gy0 + 4, gy1 - 4, -(hh - 9), hh - 9, color=(0.10, 0.10, 0.11),
           finish=GRILLE, region=BODY, part="Grille")
    for i in range(9):
        y = gy0 + 8 + (gy1 - gy0 - 16) * i / 8
        m.span(f"Grille Bar {i + 1}", "Box", xg - 0.5, xg + 1.5, y - 0.8, y + 0.8, -(hh - 9), hh - 9, color=CHROME,
               region=BODY, part="Grille")
    m.span("Grille Surround Top", "Box", xg - 2, xg + 3, gy1 - 5, gy1 + 1, -(hh - 3), hh - 3, color=CHROME, region=BODY,
           part="Grille", edge=1.5, steps=2)
    m.span("Grille Surround Low", "Box", xg - 2, xg + 3, gy0, gy0 + 5, -(hh - 3), hh - 3, color=CHROME, region=BODY,
           part="Grille", edge=1.5, steps=2)
    m.pair("Grille Surround Side", "Box", xg - 2, xg + 3, gy0, gy1 + 1, hh - 10, hh - 3, color=CHROME, region=BODY,
           part="Grille", edge=1.5, steps=2)
    m.add("Grille Emblem", "Box", (xg + 3.5, gy1 - 16, 0), (2, 10, 22), (0.75, 0.10, 0.10), region=BODY, part="Grille",
          edge=1.2, steps=2, smooth=True)
    m.add("Hood Ornament", "Wedge", (xg - 8, hood_top(xg) + 4, 0), (14, 7, 3), CHROME, region=BODY, part="Hood")
    # headlights on the fender fronts
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = sz * (hh + 12)
        if square_lamps:
            m.add(f"{side} Headlight Bucket", "Box", (xg - 10, G + 96, zl), (10, 16, 26), CHROME, region=BODY,
                  part="Headlights", edge=2, steps=2, smooth=True)
            m.add(f"{side} Headlight", "Box", (xg - 4.5, G + 96, zl), (1.5, 12, 22), WHITE, finish=LIGHT, region=BODY,
                  part="Headlights")
        else:
            for k, dz in enumerate((-6.5, 6.5)):
                m.add(f"{side} Headlight Bucket {k + 1}", "Round", (xg - 10, G + 98, zl + dz), (13, 9, 13), CHROME,
                      region=BODY, rot=(0, 0, 90), part="Headlights")
                m.add(f"{side} Headlight {k + 1}", "Round", (xg - 5.2, G + 98, zl + dz), (11, 1.2, 11), WHITE,
                      finish=LIGHT, region=BODY, rot=(0, 0, 90), part="Headlights")
        m.add(f"{side} Turn Signal", "Box", (xg - 14, G + 86, sz * (hw - 6)), (8, 6, 4), AMBER, finish=LIGHT,
              region=BODY, part="Headlights")
    # big chrome bumper
    m.span("Bumper Face", "Box", xf - 12, xf, G + 40, G + 66, -(hw - 2), hw - 2, color=CHROME, region=BODY,
           part="Front Bumper", edge=4, steps=3, smooth=True)
    m.span("Bumper Step", "Box", xf - 18, xf - 4, G + 64, G + 66.5, -(hh - 4), hh - 4, color=ALU, finish=GRILLE,
           region=BODY, part="Front Bumper")
    m.span("Tow Hook Plate", "Box", xf - 2, xf + 1, G + 44, G + 52, -16, 16, color=BLACK, region=BODY, part="Front Bumper")

    # ---------------- cab ----------------
    cz = hw - 6                   # cab half width (a little narrower than the mirrors)
    lean = 2.0
    prof = Profile(xf=xa, xr=xs, hw=cz, ys=y_floor, yb=y_belt, xa=xa, xc=xc, nose_r=4, nose_flat=0.85, tail_r=6,
                   tail_flat=0.85, lean=lean)
    # lower cab: floor to the belt, doors on the sides
    shell(m, "Cab Body", [(xc, y_floor, y_belt, cz - 4, cz - 4, 0.15), (xa + 2, y_floor, y_belt, cz - 4, cz - 4, 0.15)],
          smooth=False, paint=True, color=paint)
    dx0, dx1 = xc + 8, xa - 4
    side_panel(m, "Door", dx0, dx1, prof, y0=y_floor - 6, top=lambda x: y_belt, depth=3.0, c=3.0, paint=True, color=paint)
    m.pair("Cab Corner", "Box", xc, dx0, y_floor - 6, y_belt, cz - 4, cz, color=paint, paint=True, region=BODY)
    m.pair("Cowl Side", "Box", dx1, xa + 4, y_floor - 6, y_belt, cz - 4, cz, color=paint, paint=True, region=BODY)
    # greenhouse: upright glass, square roof
    gz = lambda y: cz - 3 - math.tan(math.radians(4)) * (y - y_belt)
    xw = xa - 16                                         # windshield top (raked back 16 units)
    if split_glass:
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Windshield Pane", "Box", ((xa + xw) / 2 - 1, (y_belt + y_glass) / 2 + 1, sz * (gz(y_glass) / 2)),
                  (2.5, y_glass - y_belt, gz(y_glass) - 3), color=GLASS, finish=GLASSF, region=BODY,
                  rot=(0, 0, -math.degrees(math.atan2(xa - xw, y_glass - y_belt))), part="Windshield")
        m.add("Windshield Divider", "Box", ((xa + xw) / 2, (y_belt + y_glass) / 2 + 1, 0), (3, y_glass - y_belt, 4),
              color=paint, paint=True, region=BODY, rot=(0, 0, -math.degrees(math.atan2(xa - xw, y_glass - y_belt))),
              part="Windshield")
    else:
        shell(m, "Windshield", [(xa - 1, y_belt + 1, y_belt + 3, gz(y_belt), gz(y_belt), 0.05),
                                (xw, y_glass - 3, y_glass, gz(y_glass), gz(y_glass), 0.05)],
              color=GLASS, finish=GLASSF)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.outline(f"{side} Door Glass", [(dx0 + 3, y_belt + 2), (dx1 - 6, y_belt + 2), (xw + 4, y_glass - 3),
                                         (dx0 + 3, y_glass - 3)],
                  sz * (gz(y_belt) + 0.2) if sz > 0 else -(gz(y_belt) + 1.4), sz * (gz(y_belt) + 1.4) if sz > 0 else -(gz(y_belt) + 0.2),
                  color=GLASS, finish=GLASSF, region=BODY, part="Door Windows", rot=(-sz * 4, 0, 0))
    shell(m, "Cab Upper", [(xc, y_belt - 1, yr - 2, cz - 1, cz - 4, 0.12), (xw - 2, y_belt - 1, yr - 2, cz - 1, cz - 4, 0.12)],
          smooth=False, paint=True, color=paint)
    shell(m, "Roof", [(xc - 1, yr - 6, yr, cz - 3, cz - 7, 0.9), (xw + 1, yr - 6, yr, cz - 3, cz - 7, 0.9),
                      (xw + 3, yr - 8, yr - 3, cz - 4, cz - 8, 0.9)], paint=True, color=paint)
    bar3d_pair(m, "A Pillar", (xa - 1, y_belt + 1, gz(y_belt) - 0.5), (xw, y_glass, gz(y_glass) - 0.5), 5, 3, paint=True,
               color=paint)
    m.span("Cowl Panel", "Box", xa - 6, xa + 8, y_belt - 2, y_belt + 3, -(cz - 4), cz - 4, color=BLACK, finish=GRILLE,
           region=BODY)
    if visor:
        m.add("Sun Visor", "Box", (xw + 8, y_glass + 3, 0), (20, 2.5, 2 * cz - 10), CHROME if split_glass else paint,
              paint=not split_glass, region=BODY, rot=(0, 0, -12), edge=1, steps=2, smooth=True)
    for k in range(5):
        z = (k - 2) * 14
        m.add(f"Cab Marker {k + 1}", "Box", (xw + 2, yr + 1.5, z), (4, 3, 6), AMBER, finish=LIGHT, region=BODY,
              part="Cab Marker Lights")
    # grab handles and door handles
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Grab Handle", "Round", (dx0 - 2, (y_floor + y_belt) / 2 + 10, sz * (cz + 2)), (2.5, 46, 2.5),
              CHROME, region=BODY, part="Grab Handles")
        m.add(f"{side} Door Handle", "Box", (dx0 + 10, y_belt - 10, sz * (cz + 0.6)), (9, 2.5, 1.6), CHROME,
              region=BODY, part=f"{side} Door")
    # west coast mirrors on the doors
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * (hw + 10)
        m.add(f"{side} Mirror Head", "Box", (xa - 2, y_belt + 26, z), (3, 30, 12), CHROME, region=BODY,
              part=f"{side} Mirror", edge=1.2, steps=2, smooth=True)
        m.add(f"{side} Mirror Glass", "Box", (xa - 4.0, y_belt + 26, z), (1, 27, 10), GLASS, finish=GLASSF,
              region=BODY, part=f"{side} Mirror")
        m.add(f"{side} Mirror Arm Top", "Round", (xa - 2, y_belt + 42, sz * (cz + 7)), (2, 18, 2), CHROME, region=BODY,
              rot=(90, 0, 0), part=f"{side} Mirror")
        m.add(f"{side} Mirror Arm Low", "Round", (xa - 2, y_belt + 8, sz * (cz + 7)), (2, 18, 2), CHROME, region=BODY,
              rot=(90, 0, 0), part=f"{side} Mirror")

    # ---------------- sleeper ----------------
    shell(m, "Sleeper Box", [(xs, y_floor - 4, ysl - 3, cz - 1, cz - 4, 0.14), (xc - 0.5, y_floor - 4, ysl - 3, cz - 1, cz - 4, 0.14)],
          smooth=False, paint=True, color=paint)
    shell(m, "Sleeper Roof", [(xs - 1, ysl - 8, ysl, cz - 3, cz - 8, 0.9), (xc - 1, ysl - 8, ysl, cz - 3, cz - 8, 0.9)],
          paint=True, color=paint)
    m.span("Cab Sleeper Seal", "Box", xc - 2, xc + 1, yr - 2, ysl - 4, -(cz - 6), cz - 6, color=BLACK, region=BODY)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Sleeper Window", "Box", (xs + sleeper_len * 0.45, y_belt + 22, sz * (cz - 2.2)), (22, 14, 1.5),
              GLASS, finish=GLASSF, region=BODY, part="Sleeper Windows", edge=0.6, steps=2, smooth=True)
        m.add(f"{side} Sleeper Door", "Box", (xs + 30, y_floor + 20, sz * (cz - 0.6)), (34, 30, 1.6), paint, paint=True,
              region=BODY, part="Tool Box", edge=0.6, steps=2, smooth=True)
    # chrome belt strip along the cab and sleeper, amber clearance lamps on the sleeper's back corners
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Belt Strip", "Box", ((xs + xc) / 2, y_belt - 8, sz * (cz - 0.2)), (sleeper_len - 6, 2, 1.2), CHROME,
              region=BODY, part="Sleeper Windows")
        m.add(f"{side} Sleeper Lamp", "Box", (xs + 1, ysl - 12, sz * (cz - 4)), (2, 6, 4), AMBER, finish=LIGHT,
              region=BODY, part="Cab Marker Lights")
        m.add(f"{side} Sleeper Lamp Low", "Box", (xs + 1, y_floor + 4, sz * (cz - 4)), (2, 6, 4), RED, finish=LIGHT,
              region=BODY, part="Cab Marker Lights")
    if fairing:
        m.add("Roof Fairing", "Wedge", ((xc + xw) / 2, yr + 14, 0), (xw - xc - 4, 28, 2 * cz - 14), paint, paint=True,
              region=BODY, rot=(0, 0, 0))
    # air horns on the cab roof
    if horns:
        for k, (ln, dz) in enumerate(((34, 10), (26, 18), (20, 26))):
            m.add(f"Air Horn {k + 1}", "Round", (xw + 4 - ln / 2, yr + 4, dz), (5, ln, 5), CHROME, region=BODY,
                  rot=(0, 0, 90), part="Air Horns")

    # ---------------- tanks, steps, boxes, exhaust ----------------
    for side, sz in (("Left", 1), ("Right", -1)):
        zt = sz * (hw - 20)
        x0t, x1t = xc + 4, dx1 - 6
        m.add(f"{side} Fuel Tank Body", "Round", ((x0t + x1t) / 2, ys_frame - 14, zt), (40, x1t - x0t, 40), ALU,
              region=BODY, rot=(0, 0, 90), part=f"{side} Fuel Tank", smooth=True)
        for k, xx in enumerate((x0t + 10, x1t - 10)):
            m.add(f"{side} Tank Strap {k + 1}", "Round", (xx, ys_frame - 14, zt), (41.5, 4, 41.5), BLACK, region=BODY,
                  rot=(0, 0, 90), part=f"{side} Fuel Tank")
        m.add(f"{side} Fuel Cap", "Round", (x1t - 22, ys_frame + 7, zt), (8, 2, 8), CHROME, region=BODY,
              part=f"{side} Fuel Tank")
        m.add(f"{side} Upper Step", "Box", ((x0t + x1t) / 2, ys_frame + 9, sz * (hw - 14)), (x1t - x0t - 4, 2.5, 16), ALU,
              finish=GRILLE, region=BODY, part=f"{side} Steps")
    m.span("Battery Box Lid", "Box", xc - 40, xc - 2, ys_frame - 2, ys_frame + 2, -(hw - 8), -(hw - 30), color=ALU,
           finish=GRILLE, region=BODY, part="Battery Box")
    m.span("Battery Box Case", "Box", xc - 40, xc - 2, ys_frame - 26, ys_frame - 2, -(hw - 8), -(hw - 30), color=BLACK,
           region=BODY, part="Battery Box")
    m.span("Tool Box Case", "Box", xc - 40, xc - 2, ys_frame - 26, ys_frame + 2, hw - 30, hw - 8, color=ALU,
           finish=GRILLE, region=BODY, part="Tool Box")
    # exhaust: under-cab pipe up to chrome stacks behind the sleeper
    m.add("Exhaust Downpipe", "Round", (e - 40, ys_frame - 4, -26), (8, 40, 8), DARK, region=ENGINE,
          part="Exhaust Pipe", rot=(0, 0, 0))
    m.add("Exhaust Crossover", "Round", ((e - 40 + xs + 10) / 2, ys_frame - 20, -26), (8, e - 40 - xs - 10, 8), DARK,
          region=GEAR, rot=(0, 0, 90), part="Exhaust Pipe")
    if stacks:
        for side, sz in (("Left", 1), ("Right", -1)):
            zst = sz * (cz - 6)
            m.add(f"{side} Stack Muffler", "Round", (xs - 8, ys_frame + 40, zst), (14, 70, 14), CHROME, region=GEAR,
                  part="Muffler", smooth=True)
            m.add(f"{side} Heat Shield", "Round", (xs - 8, ys_frame + 40, zst + sz * 1), (15, 50, 15), (0.70, 0.70, 0.73),
                  finish=GRILLE, region=GEAR, part="Muffler", smooth=True)
            m.add(f"{side} Stack Pipe", "Round", (xs - 8, ysl - 2, zst), (10, 2 * (ysl - ys_frame - 70) - 6, 10), CHROME,
                  region=GEAR, part="Exhaust Stacks", smooth=True)
            m.add(f"{side} Stack Tip", "Round", (xs - 6, ysl + 30, zst), (11, 12, 11), CHROME, region=GEAR,
                  part="Exhaust Stacks", rot=(0, 0, -20), smooth=True)
            m.add(f"{side} Stack Bracket", "Box", (xs - 3, ysl - 30, zst), (8, 3, 4), CHROME, region=GEAR,
                  part="Exhaust Stacks")
    else:
        m.add("Muffler Can", "Round", (xs + 10, ys_frame - 14, -(hw - 20)), (20, 50, 20), CHROME, region=GEAR,
              rot=(0, 0, 90), part="Muffler")

    # ---------------- inside: seats, steering wheel, dash, bunk ----------------
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Seat", "Box", (xc + 34, y_floor + 18, sz * 28), (30, 8, 28), VINYL, region=BODY, part="Seats",
              edge=2, steps=1, smooth=True)
        m.add(f"{side} Seat Back", "Box", (xc + 18, y_floor + 40, sz * 28), (7, 36, 28), VINYL, region=BODY, part="Seats",
              rot=(0, 0, 8), edge=2, steps=1, smooth=True)
        m.add(f"{side} Seat Base", "Box", (xc + 34, y_floor + 8, sz * 28), (18, 12, 18), BLACK, region=BODY, part="Seats")
    m.add("Steering Wheel", "Wheel", (xc + 62, y_floor + 44, 28), (32, 32, 3), BLACK, region=BODY, rot=(0, 90, -40))
    m.add("Steering Column", "Round", (xc + 70, y_floor + 34, 28), (4, 24, 4), BLACK, region=BODY, rot=(0, 0, -50),
          part="Steering Wheel")
    m.span("Dash Panel", "Box", xa - 18, xa - 4, y_belt - 12, y_belt + 2, -(cz - 6), cz - 6, color=(0.18, 0.15, 0.13),
           region=BODY, part="Dash")
    for k in range(6):
        m.add(f"Gauge {k + 1}", "Round", (xa - 18.6, y_belt - 4, 34 - k * 7), (5, 1, 5), WHITE, region=BODY,
              rot=(0, 0, 90), part="Dash")
    m.span("Bunk Mattress", "Box", xs + 6, xc - 4, y_floor + 6, y_floor + 14, -(cz - 8), cz - 8, color=(0.45, 0.30, 0.22),
           region=BODY, part="Bunk")

    g = {"kind": "rig", "bolt_counts": {}, "extra_bolts": {}}
    bc = g["bolt_counts"]
    bc.update({"Engine Block": 8, "Cylinder Head": 12, "Turbocharger": 4, "Charge Air Cooler": 4, "Radiator": 4, "Fan": 4,
               "Water Pump": 4, "Alternator": 2, "Starter": 3, "Batteries": 4, "Air Compressor": 4, "Air Dryer": 2,
               "Injection Pump": 4, "Fuel Filters": 2, "Oil Filter": 1, "Air Cleaners": 4, "Exhaust Manifold": 6,
               "Engine Brake": 6, "Hood": 2, "Grille": 6, "Front Bumper": 6, "Headlights": 4, "Cab Marker Lights": 5,
               "Left Front Fender": 4, "Right Front Fender": 4, "Left Door": 4, "Right Door": 4, "Left Mirror": 3,
               "Right Mirror": 3, "Sun Visor": 4, "Air Horns": 2, "Left Steps": 4, "Right Steps": 4, "Deck Plate": 6,
               "Left Fuel Tank": 4, "Right Fuel Tank": 4, "Battery Box": 4, "Tool Box": 4, "Seats": 8,
               "Steering Wheel": 1, "Dash": 4, "Bunk": 2, "Frame": 0, "Steer Axle": 6, "Front Springs": 8,
               "Front Shocks": 4, "Front Drive Axle": 8, "Rear Drive Axle": 8, "Air Ride": 8, "Transmission": 8,
               "Driveshafts": 8, "Air Tanks": 4, "Fifth Wheel": 8, "Mud Flaps": 4, "Quarter Fenders": 4,
               "Gladhands": 2, "Tail Lights": 4, "Exhaust Pipe": 4, "Muffler": 4, "Exhaust Stacks": 4,
               "Grab Handles": 4, "Roof Fairing": 6})
    for k in list(bc):   # a rig job runs ~1.7x a car's (rig.json labour): keep the bolt count in its 150-260 band
        bc[k] = max(1, round(bc[k] * 0.55)) if bc[k] else 0
    for s in ("Left", "Right"):
        bc[f"{s} Steer Brakes"] = 2
        for a in ("Front", "Rear"):
            bc[f"{s} {a} Brakes"] = 2
    for p in m.pieces:
        if p["shape"] == "Wheel" and p["region"] == GEAR and not p["name"].endswith("Inner"):
            g["extra_bolts"][p.get("part", p["name"])] = lambda mm, part: lug_ring(mm, part, 10)
    frame(m, "Cab Body", "Cab Upper", "Roof", "Sleeper Box", "Sleeper Roof", "Left A Pillar", "Right A Pillar",
          "Left Cab Corner", "Right Cab Corner", "Left Cowl Side", "Right Cowl Side", "Cowl Panel", "Cab Sleeper Seal",
          "Crossmember 1", "Crossmember 2", "Crossmember 3", "Crossmember 4", "Crossmember 5", "Crossmember 6",
          "Left Frame Rail", "Right Frame Rail")
    for p in m.pieces:   # fixed lights/handles on the body keep their own part names
        if p["name"] == "Sun Visor":
            p["part"] = "Sun Visor"
    modernize(m)
    rig_rules(m, g)
    return m


def peterbilt_379():
    """1995 Peterbilt 379 with a 63 in. sleeper: the long square chrome-trimmed hood, tall grille in a polished
    surround, twin round headlamps in chrome buckets on the fenders, a big chrome bumper, a square cab with a
    two-piece windshield and a chrome visor, tall chrome stacks, polished tanks."""
    return long_nose("1995 Peterbilt 379", paint=PETE_RED, split_glass=True, square_lamps=False)


SEMIS = [("peterbilt_379", peterbilt_379)]


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in SEMIS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "rig")
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
