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


def _grille(m, kind, xg, gy0, gy1, gw, emblem):
    """The grille on the nose face at x = xg, from gy0 to gy1, half width gw. kind: tall (chrome surround, fine
    horizontal bars), wide (wide and low, heavy horizontal bars), mack (narrow vertical bars), aero (short, wide,
    three bars, the emblem on top), plain (dark mesh in a painted frame)."""
    mesh = (0.10, 0.10, 0.11)
    m.span("Grille Mesh", "Box", xg - 3, xg + 0.5, gy0 + 4, gy1 - 4, -(gw - 6), gw - 6, color=mesh, finish=GRILLE,
           region=BODY, part="Grille")
    frame_c = CHROME if kind != "plain" else (0.18, 0.18, 0.19)
    if kind in ("tall", "wide", "aero", "plain"):
        n = {"tall": 9, "wide": 5, "aero": 3, "plain": 0}[kind]
        h = {"tall": 1.6, "wide": 3.2, "aero": 3.0, "plain": 1}[kind]
        for i in range(n):
            y = gy0 + 8 + (gy1 - gy0 - 16) * (i / max(1, n - 1))
            m.span(f"Grille Bar {i + 1}", "Box", xg - 0.5, xg + 1.5, y - h / 2, y + h / 2, -(gw - 6), gw - 6,
                   color=CHROME, region=BODY, part="Grille")
    else:  # mack: vertical bars
        n = max(5, int(gw / 4))
        for i in range(n):
            z = -(gw - 7) + (2 * gw - 14) * i / (n - 1)
            m.span(f"Grille Bar {i + 1}", "Box", xg - 0.5, xg + 1.5, gy0 + 5, gy1 - 5, z - 0.9, z + 0.9, color=CHROME,
                   region=BODY, part="Grille")
    m.span("Grille Surround Top", "Box", xg - 2, xg + 3, gy1 - 5, gy1 + 1, -gw, gw, color=frame_c, region=BODY,
           part="Grille", edge=1.5, steps=2)
    m.span("Grille Surround Low", "Box", xg - 2, xg + 3, gy0, gy0 + 5, -gw, gw, color=frame_c, region=BODY,
           part="Grille", edge=1.5, steps=2)
    m.pair("Grille Surround Side", "Box", xg - 2, xg + 3, gy0, gy1 + 1, gw - 6, gw, color=frame_c, region=BODY,
           part="Grille", edge=1.5, steps=2)
    if emblem is not None:
        ey = gy1 - 12 if kind != "aero" else gy1 + 4
        m.add("Grille Emblem", "Box", (xg + 3.5, ey, 0), (2, 8, 20 if kind != "mack" else 10), emblem, region=BODY,
              part="Grille", edge=1.2, steps=2, smooth=True)


def _hood_and_front(m, *, paint, style, grille, lamps, xa, xf, xg, hh, hw, axf, R, yw, ys_frame, hood_top, hood_len,
                    bumper_color, emblem, ornament):
    """The long nose: hood, fenders, grille, headlamps, bumper. style: square (a square hood whose fender skirts
    sweep out over the wheels: the classic Peterbilt / Kenworth shape), round (a narrow rounded hood with separate
    pontoon fenders: 1950s-60s), aero (a wide sloping hood with the fenders built in, a fairing bumper)."""
    secs = []
    rnd = {"square": 0.18, "round": 0.55, "aero": 0.35}[style]
    for x in (xa, xa + 30, xa + 70, xg - 20, xg - 6, xg):
        t = hood_top(x)
        top_w = hh - (4.5 if style == "square" else 10 if style == "round" else 8)
        if style == "aero":
            top_w -= 6 * max(0.0, (x - xa) / hood_len)
        secs.append((x, ys_frame + 14, t, hh, top_w, rnd if x < xg - 1 else rnd * 0.6))
    shell(m, "Hood Body", secs, paint=True, color=paint, part="Hood")
    if style in ("square", "aero"):
        fz0, fz1 = hh - 2, hw - 1
        if style == "square":
            pts = [(xa + 6, G + 64), (xa + 20, G + 60), (axf - R - 14, G + 58), (axf - R - 6, G + 64)]
            pts += [(axf + (R + 9) * math.cos(math.radians(a)), yw + (R + 9) * math.sin(math.radians(a)))
                    for a in range(170, 10, -20)]
            pts += [(axf + R + 8, G + 58), (xg - 4, G + 56), (xg + 2, G + 68), (xg - 2, G + 82), (xg - 30, G + 92),
                    (axf + 6, G + 100), (axf - 40, G + 104), (xa + 20, G + 108), (xa + 6, G + 104)]
        else:   # aero: the fender runs the hood's whole length down to the bumper fairing
            yt0, yt1 = hood_top(xa) - 8, hood_top(xg) - 8
            pts = [(xa + 2, G + 62), (axf - R - 10, G + 62), (axf - R - 6, G + 66)]
            pts += [(axf + (R + 8) * math.cos(math.radians(a)), yw + (R + 8) * math.sin(math.radians(a)))
                    for a in range(170, 10, -20)]
            pts += [(axf + R + 6, G + 62), (xg - 2, G + 62), (xg + 1, G + 70), (xg, yt1 - 4), (xg - 6, yt1),
                    (xa + 2, yt0)]
            fz0 = hh - 6
        for side, sz in (("Left", 1), ("Right", -1)):
            m.outline(f"{side} Fender Skirt", pts, sz * fz0 if sz > 0 else -fz1, sz * fz1 if sz > 0 else -fz0,
                      paint=True, color=paint, region=BODY, part=f"{side} Front Fender", smooth=True, edge=2.5)
            if style == "square":
                m.add(f"{side} Fender Crown", "Shell", ((xa + xg) / 2 + 6, G + 98, sz * (hh + (fz1 - hh) / 2 - 1)),
                      (xg - xa - 10, 16, fz1 - hh + 2),
                      sections=[[-(xg - xa - 10) / 2, -8, 4, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                                [-(xg - xa) / 4, -8, 8, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                                [(xg - xa) / 8, -8, 6, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8],
                                [(xg - xa - 10) / 2, -8, -2, (fz1 - hh) / 2, (fz1 - hh) / 2 - 3, 0.8]],
                      paint=True, color=paint, region=BODY, part=f"{side} Front Fender", smooth=True)
    else:   # round: pontoon fenders over the wheels, a running board back to the cab
        for side, sz in (("Left", 1), ("Right", -1)):
            zc = sz * (hh + (hw - hh) / 2 - 1)
            hwf = (hw - hh) / 2 + 1
            x0, x1 = axf - R - 34, min(xg - 2, axf + R + 30)
            fsecs = []
            for u in (0.0, 0.12, 0.3, 0.5, 0.7, 0.88, 1.0):
                x = x0 + (x1 - x0) * u
                arch = math.sin(math.pi * u)
                top = yw + R * 0.55 + (R * 0.8) * arch ** 0.5
                bot = yw - R * 0.15 + (R * 0.6) * arch ** 0.5
                fsecs.append([round(x - (x0 + x1) / 2, 2), round(bot - (yw + R * 0.5), 2), round(top - (yw + R * 0.5), 2),
                              round(hwf * (0.75 + 0.25 * arch), 2), round(hwf * (0.6 + 0.2 * arch), 2), 0.85])
            m.add(f"{side} Pontoon Fender", "Shell", ((x0 + x1) / 2, yw + R * 0.5, zc), (x1 - x0, R * 2, 2 * hwf),
                  sections=fsecs, paint=True, color=paint, region=BODY, part=f"{side} Front Fender", smooth=True)
            m.span(f"{side} Running Board", "Box", xa - 40, x0 + 6, ys_frame + 2, ys_frame + 6, *sorted((sz * (hh - 2),
                   sz * (hw - 4))), color=BLACK, region=BODY, part=f"{side} Front Fender", edge=1, steps=1)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Fender Liner", "Outline", (axf, yw + 6, sz * (hh + 4)), (2 * R + 18, R + 12, 3),
              points=[[round((R + 9) * math.cos(math.radians(a)), 2), round((R + 9) * math.sin(math.radians(a)) - 6, 2)]
                      for a in range(0, 181, 20)] + [[-(R + 9), -6], [R + 9, -6]],
              cuts=[], color=BLACK, region=BODY, node=FRAME)
    # grille
    if grille == "aero":
        gy0, gy1, gw = ys_frame + 18, hood_top(xg) - 10, hh - 14
    elif grille == "wide":
        gy0, gy1, gw = ys_frame + 16, hood_top(xg) - 6, hh - 1
    elif grille == "mack":
        gy0, gy1, gw = ys_frame + 16, hood_top(xg) - 4, hh - 10
    else:
        gy0, gy1, gw = ys_frame + 16, hood_top(xg) - 4, hh - 3
    _grille(m, grille, xg, gy0, gy1, gw, emblem)
    if ornament:
        if grille == "mack":   # the dog on the hood, our own simple shape
            m.add("Hood Ornament", "Box", (xg - 10, hood_top(xg) + 5, 0), (12, 6, 3), CHROME, region=BODY, part="Hood",
                  edge=1.2, steps=2, smooth=True)
            m.add("Hood Ornament Head", "Ball", (xg - 4, hood_top(xg) + 8, 0), (5, 5, 3.5), CHROME, region=BODY,
                  part="Hood")
        else:
            m.add("Hood Ornament", "Wedge", (xg - 8, hood_top(xg) + 4, 0), (14, 7, 3), CHROME, region=BODY, part="Hood")
    # headlamps
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = sz * (hh + 12) if style != "aero" else sz * (hh - 12)
        if lamps == "square":
            m.add(f"{side} Headlight Bucket", "Box", (xg - 10, G + 96, zl), (10, 16, 26), CHROME, region=BODY,
                  part="Headlights", edge=2, steps=2, smooth=True)
            m.add(f"{side} Headlight", "Box", (xg - 4.5, G + 96, zl), (1.5, 12, 22), WHITE, finish=LIGHT, region=BODY,
                  part="Headlights")
        elif lamps == "round1":   # one big round lamp standing on the fender
            yl = G + 104 if style == "round" else G + 98
            m.add(f"{side} Headlight Bucket", "Ball", (xg - 16, yl, sz * (hh + (hw - hh) / 2)), (14, 16, 16), CHROME,
                  region=BODY, part="Headlights")
            m.add(f"{side} Headlight", "Round", (xg - 9.4, yl, sz * (hh + (hw - hh) / 2)), (13, 1.2, 13), WHITE,
                  finish=LIGHT, region=BODY, rot=(0, 0, 90), part="Headlights")
        elif lamps == "aero":     # swept lamps in the hood corners
            yl = hood_top(xg) - 14
            m.add(f"{side} Headlight", "Box", (xg - 6, yl, sz * (hw - 14)), (14, 9, 22), WHITE, finish=LIGHT, region=BODY,
                  part="Headlights", rot=(0, sz * 25, 0), edge=1, steps=2, smooth=True)
        else:                     # round2: twin round lamps in chrome buckets
            for k, dz in enumerate((-6.5, 6.5)):
                m.add(f"{side} Headlight Bucket {k + 1}", "Round", (xg - 10, G + 98, zl + dz), (13, 9, 13), CHROME,
                      region=BODY, rot=(0, 0, 90), part="Headlights")
                m.add(f"{side} Headlight {k + 1}", "Round", (xg - 5.2, G + 98, zl + dz), (11, 1.2, 11), WHITE,
                      finish=LIGHT, region=BODY, rot=(0, 0, 90), part="Headlights")
        m.add(f"{side} Turn Signal", "Box", (xg - 14, G + 86, sz * (hw - 6)), (8, 6, 4), AMBER, finish=LIGHT,
              region=BODY, part="Headlights")
    # bumper
    if style == "aero":
        m.span("Bumper Face", "Box", xf - 12, xf, G + 36, G + 64, -(hw - 2), hw - 2, color=paint, paint=True,
               region=BODY, part="Front Bumper", edge=6, steps=3, smooth=True)
        m.span("Bumper Lip", "Box", xf - 10, xf + 1, G + 32, G + 38, -(hw - 8), hw - 8, color=BLACK, region=BODY,
               part="Front Bumper", edge=1, steps=1)
    else:
        m.span("Bumper Face", "Box", xf - 12, xf, G + 40, G + 66, -(hw - 2), hw - 2, color=bumper_color, region=BODY,
               part="Front Bumper", edge=4, steps=3, smooth=True)
        m.span("Bumper Step", "Box", xf - 18, xf - 4, G + 64, G + 66.5, -(hh - 4), hh - 4, color=ALU, finish=GRILLE,
               region=BODY, part="Front Bumper")
    m.span("Tow Hook Plate", "Box", xf - 2, xf + 1, G + 44, G + 52, -16, 16, color=BLACK, region=BODY, part="Front Bumper")


def _cabover_front(m, *, paint, grille, lamps, xa, xf, hw, axf, R, yw, y_floor, y_belt, bumper_color, emblem):
    """A cabover's flat face: the grille panel under the windshield, lamps in its lower corners, fenders over the
    front wheels under the cab, a chrome bumper ahead of them."""
    cz = hw - 6
    gy0, gy1 = y_floor + 6, y_belt - 8
    gw = cz - 22
    xg = xa + 1.5
    _grille(m, grille, xg, gy0, gy1, gw, emblem)
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = sz * (cz - 11)
        if lamps in ("round2", "round1"):
            for k, dz in enumerate((-6.5, 6.5) if lamps == "round2" else (0,)):
                m.add(f"{side} Headlight Bucket {k + 1}", "Round", (xa + 1, y_floor + 12, zl + dz), (13, 4, 13), CHROME,
                      region=BODY, rot=(0, 0, 90), part="Headlights")
                m.add(f"{side} Headlight {k + 1}", "Round", (xa + 3.2, y_floor + 12, zl + dz), (11, 1.2, 11), WHITE,
                      finish=LIGHT, region=BODY, rot=(0, 0, 90), part="Headlights")
        else:
            m.add(f"{side} Headlight Bucket", "Box", (xa + 1, y_floor + 12, zl), (4, 14, 24), CHROME, region=BODY,
                  part="Headlights", edge=1.5, steps=2, smooth=True)
            m.add(f"{side} Headlight", "Box", (xa + 3.2, y_floor + 12, zl), (1.5, 11, 21), WHITE, finish=LIGHT,
                  region=BODY, part="Headlights")
        m.add(f"{side} Turn Signal", "Box", (xa + 1.5, y_floor + 26, sz * (cz - 4)), (3, 8, 6), AMBER, finish=LIGHT,
              region=BODY, part="Headlights")
        # fender over the front wheel under the cab floor
        m.outline(f"{side} Front Fender", arc_pts(axf, yw, R + 4, R + 7, 0, 180, 14),
                  sz * (hw - 26) if sz > 0 else -(hw - 1), sz * (hw - 1) if sz > 0 else -(hw - 26), color=BLACK,
                  region=BODY, smooth=True)
    m.span("Bumper Face", "Box", xf - 12, xf, G + 40, G + 64, -(hw - 2), hw - 2, color=bumper_color, region=BODY,
           part="Front Bumper", edge=4, steps=3, smooth=True)
    m.span("Tow Hook Plate", "Box", xf - 2, xf + 1, G + 44, G + 52, -16, 16, color=BLACK, region=BODY, part="Front Bumper")
    m.span("Cab Skirt", "Box", xa - 4, xf - 12, G + 62, y_floor + 2, -(cz - 4), cz - 4, color=BLACK, region=BODY,
           node=FRAME)


def long_nose(name, *, paint, L=480, W=156, axf=None, tandem=None, td=66, hood_len=132, hood_w=82,
              y_hood=(118, 112), cab_len=92, sleeper_len=100, y_roof=190, y_sleeper=212, engine="diesel",
              square_lamps=False, stacks=2, visor=True, split_glass=False, horns=True, fairing=False, hood_style="square",
              grille="tall", lamps=None, bumper_color=CHROME, emblem=(0.75, 0.10, 0.10), ornament=True,
              tank_color=ALU, trim=CHROME, cabover=False, cab_floor=80, belt=128, air_cleaners=2):
    """A classic long-hood sleeper tractor: a narrow tall hood with its fenders swept out over the steer wheels, a
    tall chrome grille in a surround, a square cab with a two-piece windshield, a sleeper behind it, chrome stacks
    behind the sleeper, polished tanks under the doors, the fifth wheel over the tandem drive axles.
    Returns the model (rules set)."""
    m = Model(name)
    m.engine = engine
    lamps = lamps or ("square" if square_lamps else "round2")
    xf, xr = L / 2, -L / 2
    if axf is None:
        axf = xf - 82 if not cabover else xf - 60
    if tandem is None:
        tandem = (xr + 104, xr + 22)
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
    y_floor = G + cab_floor
    y_belt = G + belt
    y_glass = G + y_roof - 14
    yr = G + y_roof
    ysl = G + y_sleeper if sleeper_len > 0 else G + y_roof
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
    # block middle (under the cab on a cabover); on a short hood the fan must stay behind the radiator
    e = axf - 34 if cabover else xa + min(hood_len * 0.42, hood_len - 96)
    # engine base: low enough that its top (b + 69) stays under the lowest point of the hood over it
    b = ys_frame - 18 if cabover else min(ys_frame - 18, min(hood_top(xa), hood_top(xf - 6)) - 76)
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
    for side, sz in (("Left", 1), ("Right", -1))[:air_cleaners]:
        if cabover:   # a tall intake stack behind the cab
            xi, yi, hi = xc - 12, G + 150, 120
        else:
            xi, yi, hi = xa + 9, G + 110, 40
        m.add(f"{side} Air Cleaner", "Round", (xi, yi, sz * (cz_ := hw - 18)), (18, hi, 18), CHROME,
              region=ENGINE, part="Air Cleaners", smooth=True)
        m.add(f"{side} Air Cleaner Cap", "Round", (xi, yi + hi / 2 + 1.5, sz * cz_), (20, 3, 20), CHROME, region=ENGINE,
              part="Air Cleaners", smooth=True)
    m.span("Battery Pack", "Box", xc + 8, xc + 52, ys_frame - 20, ys_frame - 4, -(hw - 18), -(hw - 40), color=BLACK,
           region=ENGINE, part="Batteries", edge=1, steps=1)

    # ---------------- hood, fenders, grille, bumper, lights ----------------
    if cabover:
        _cabover_front(m, paint=paint, grille=grille, lamps=lamps, xa=xa, xf=xf, hw=hw, axf=axf, R=R, yw=yw,
                       y_floor=y_floor, y_belt=y_belt, bumper_color=bumper_color, emblem=emblem)
    else:
        _hood_and_front(m, paint=paint, style=hood_style, grille=grille, lamps=lamps, xa=xa, xf=xf, xg=xg, hh=hh, hw=hw,
                        axf=axf, R=R, yw=yw, ys_frame=ys_frame, hood_top=hood_top, hood_len=hood_len,
                        bumper_color=bumper_color, emblem=emblem, ornament=ornament)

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
    xw = xa - (5 if cabover else 16)                     # windshield top (raked back)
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
    if sleeper_len > 0:
        shell(m, "Sleeper Box", [(xs, y_floor - 4, ysl - 3, cz - 1, cz - 4, 0.14), (xc - 0.5, y_floor - 4, ysl - 3, cz - 1, cz - 4, 0.14)],
              smooth=False, paint=True, color=paint)
        shell(m, "Sleeper Roof", [(xs - 1, ysl - 8, ysl, cz - 3, cz - 8, 0.9), (xc - 1, ysl - 8, ysl, cz - 3, cz - 8, 0.9)],
              paint=True, color=paint)
        if ysl > yr + 4:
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
    if fairing and ysl > yr + 8:   # a roof fairing rising from the cab roof to the tall sleeper's top
        fs = []
        for u in (0.0, 0.25, 0.55, 0.85, 1.0):
            x = xw - 2 + (xc + 2 - (xw - 2)) * u
            fs.append((x, yr - 2, yr + 1 + (ysl - 2 - yr - 1) * (1 - (1 - u) ** 1.8), cz - 6, cz - 12 + 6 * u, 0.7))
        shell(m, "Roof Fairing", fs, paint=True, color=paint)
    # air horns on the cab roof
    if horns:
        for k, (ln, dz) in enumerate(((34, 10), (26, 18), (20, 26))):
            m.add(f"Air Horn {k + 1}", "Round", (xw + 4 - ln / 2, yr + 4, dz), (5, ln, 5), CHROME, region=BODY,
                  rot=(0, 0, 90), part="Air Horns")

    # ---------------- tanks, steps, boxes, exhaust ----------------
    for side, sz in (("Left", 1), ("Right", -1)):
        zt = sz * (hw - 20)
        x0t, x1t = xc + 4, min(dx1 - 6, axf - R - 10)
        if cabover:
            x0t, x1t = axf - R - 10 - 78, axf - R - 10
        m.add(f"{side} Fuel Tank Body", "Round", ((x0t + x1t) / 2, ys_frame - 14, zt), (40, x1t - x0t, 40), tank_color,
              region=BODY, rot=(0, 0, 90), part=f"{side} Fuel Tank", smooth=True)
        for k, xx in enumerate((x0t + 10, x1t - 10)):
            m.add(f"{side} Tank Strap {k + 1}", "Round", (xx, ys_frame - 14, zt), (41.5, 4, 41.5), BLACK, region=BODY,
                  rot=(0, 0, 90), part=f"{side} Fuel Tank")
        m.add(f"{side} Fuel Cap", "Round", (x1t - 22, ys_frame + 7, zt), (8, 2, 8), CHROME, region=BODY,
              part=f"{side} Fuel Tank")
        if cabover:   # a cabover's door is high: two more steps and a long grab rail up to it
            for k, ystep in enumerate((ys_frame + 30, ys_frame + 54)):
                m.add(f"{side} Step {k + 2}", "Box", (axf - R - 22, ystep, sz * (hw - 6)), (20, 2.5, 10), ALU,
                      finish=GRILLE, region=BODY, part=f"{side} Steps")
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
    x_e0, x_e1 = e - 40, xs - 8
    if abs(x_e0 - x_e1) >= 4:
        m.add("Exhaust Crossover", "Round", ((x_e0 + x_e1) / 2, ys_frame - 20, -26), (8, abs(x_e0 - x_e1), 8), DARK,
              region=GEAR, rot=(0, 0, 90), part="Exhaust Pipe")
    if stacks:
        for side, sz in (("Left", 1), ("Right", -1))[:stacks]:
            zst = sz * (cz - 6) if stacks == 2 else -(cz - 6)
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
    if sleeper_len > 0:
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


# The line-up (approved Dec 13 2026, plan page round 3): name, stem, look. Factory colours are each truck's
# own; the player repaints as usual. Names are the real models; the shapes are our own simplified builds.
CREAM_GREEN = (0.30, 0.45, 0.32)
MACK_YELLOW = (0.85, 0.62, 0.10)
IH_WHITE = (0.90, 0.90, 0.87)
KW_BLUE = (0.12, 0.25, 0.55)
FL_ALU = (0.70, 0.71, 0.73)
GMC_ORANGE = (0.85, 0.38, 0.10)
BLACK_PAINT = (0.06, 0.06, 0.07)
FORD_GREEN = (0.10, 0.35, 0.25)
REO_GOLD = (0.78, 0.60, 0.20)
WS_SILVER = (0.55, 0.57, 0.60)
VOLVO_WHITE = (0.93, 0.93, 0.92)
KW_RED = (0.55, 0.08, 0.08)
BURGUNDY = (0.42, 0.08, 0.14)
TEAL = (0.08, 0.40, 0.42)
NAVY = (0.08, 0.12, 0.30)
MAROON = (0.38, 0.10, 0.08)

SPECS = [
    ("peterbilt_351", "1962 Peterbilt 351", dict(paint=CREAM_GREEN, hood_style="round", lamps="round1", split_glass=True,
                                                  sleeper_len=70, y_sleeper=192, stacks=1, hood_len=136, hood_w=74,
                                                  engine="diesel")),
    ("mack_b61", "1958 Mack B-61", dict(paint=MACK_YELLOW, hood_style="round", grille="mack", lamps="round1",
                                         split_glass=True, sleeper_len=0, L=430, stacks=1, hood_len=128, hood_w=70,
                                         visor=False, emblem=CHROME)),
    ("ih_emeryville", "1960 International Emeryville", dict(paint=IH_WHITE, cabover=True, hood_len=12, cab_len=104,
                                                             sleeper_len=0, L=430, cab_floor=96, belt=146, y_roof=212,
                                                             grille="wide", lamps="round2", split_glass=True, stacks=1,
                                                             air_cleaners=1)),
    ("kenworth_w900a", "1975 Kenworth W900A", dict(paint=KW_BLUE, lamps="round1", split_glass=True, sleeper_len=86,
                                                    y_sleeper=206, emblem=(0.80, 0.10, 0.10))),
    ("mack_r", "1979 Mack R-model", dict(paint=MAROON, grille="mack", lamps="round2", hood_len=118, hood_w=86,
                                          sleeper_len=60, y_sleeper=196, stacks=1, split_glass=True, emblem=CHROME,
                                          visor=False)),
    ("kenworth_k100", "1978 Kenworth K100", dict(paint=KW_RED, cabover=True, hood_len=12, cab_len=96, sleeper_len=70,
                                                  L=450, cab_floor=100, belt=150, y_roof=214, y_sleeper=250,
                                                  grille="tall", lamps="square", fairing=True, air_cleaners=2)),
    ("mack_f", "1972 Mack F-model", dict(paint=(0.80, 0.15, 0.10), cabover=True, hood_len=12, cab_len=100,
                                          sleeper_len=40, L=440, cab_floor=98, belt=148, y_roof=214, y_sleeper=214,
                                          grille="mack", lamps="round2", split_glass=True, emblem=CHROME, air_cleaners=1)),
    ("gmc_astro_95", "1975 GMC Astro 95", dict(paint=GMC_ORANGE, cabover=True, hood_len=12, cab_len=110, sleeper_len=0,
                                                L=430, cab_floor=94, belt=140, y_roof=216, grille="wide",
                                                lamps="square", stacks=1, air_cleaners=1)),
    ("international_transtar", "1974 International Transtar", dict(paint=TEAL, cabover=True, hood_len=12, cab_len=98,
                                                                    sleeper_len=56, L=444, cab_floor=102, belt=152,
                                                                    y_roof=220, y_sleeper=220, grille="tall",
                                                                    lamps="round2", split_glass=True, air_cleaners=2)),
    ("freightliner_coe", "1979 Freightliner cabover", dict(paint=FL_ALU, cabover=True, hood_len=12, cab_len=94,
                                                            sleeper_len=60, L=440, cab_floor=96, belt=144, y_roof=206,
                                                            y_sleeper=206, grille="wide", lamps="square", stacks=1,
                                                            tank_color=FL_ALU, air_cleaners=1)),
    ("diamond_reo_raider", "1974 Diamond Reo Raider", dict(paint=REO_GOLD, hood_len=126, hood_w=90, lamps="square",
                                                            grille="wide", sleeper_len=70, y_sleeper=198, axf=148,
                                                            stacks=2, emblem=CHROME)),
    ("peterbilt_379", "1995 Peterbilt 379", dict(paint=PETE_RED, split_glass=True, lamps="round2")),
    ("autocar_a64", "1959 Autocar A64", dict(paint=NAVY, hood_style="round", lamps="round1", grille="tall",
                                              split_glass=True, sleeper_len=0, L=430, hood_len=134, hood_w=84, stacks=1,
                                              visor=False)),
    ("mack_superliner", "1985 Mack Superliner", dict(paint=BLACK_PAINT, grille="mack", lamps="square", hood_len=140,
                                                      hood_w=88, sleeper_len=90, y_sleeper=210, emblem=CHROME)),
    ("ford_ltl_9000", "1988 Ford LTL-9000", dict(paint=FORD_GREEN, grille="wide", lamps="square", hood_len=138,
                                                  sleeper_len=84, y_sleeper=206, axf=150, emblem=(0.15, 0.25, 0.70))),
    ("freightliner_classic_xl", "2004 Freightliner Classic XL", dict(paint=BLACK_PAINT, lamps="square", grille="tall",
                                                                      hood_len=136, sleeper_len=96, y_sleeper=214,
                                                                      engine="diesel_modern", emblem=CHROME)),
    ("western_star_4900", "2006 Western Star 4900", dict(paint=WS_SILVER, lamps="round1", grille="tall", hood_len=134,
                                                          hood_w=88, sleeper_len=84, y_sleeper=210,
                                                          engine="diesel_modern", emblem=(0.85, 0.65, 0.10))),
    ("gmc_general", "1982 GMC General", dict(paint=BURGUNDY, grille="wide", lamps="square", hood_len=130, hood_w=90,
                                              sleeper_len=72, y_sleeper=200, emblem=(0.80, 0.15, 0.10))),
    ("international_4900", "1996 International 4900", dict(air_cleaners=0, paint=IH_WHITE, grille="plain", lamps="square", hood_len=104,
                                                            hood_w=86, y_hood=(112, 104), sleeper_len=0, L=420,
                                                            stacks=1, visor=False, horns=False, ornament=False,
                                                            engine="diesel_modern", tank_color=(0.20, 0.20, 0.22))),
    ("ford_f800", "1979 Ford F-800", dict(paint=(0.75, 0.70, 0.55), grille="wide", lamps="round2", hood_len=106,
                                           hood_w=88, y_hood=(112, 106), sleeper_len=0, L=420, stacks=1, visor=False,
                                           horns=False, ornament=False, bumper_color=(0.85, 0.85, 0.82))),
    ("kenworth_t600", "1992 Kenworth T600", dict(air_cleaners=0, paint=(0.80, 0.80, 0.78), hood_style="aero", grille="aero", lamps="aero",
                                                  hood_len=140, hood_w=104, y_hood=(118, 94), axf=144, sleeper_len=96,
                                                  y_sleeper=214, stacks=1, visor=False, engine="diesel_modern",
                                                  ornament=False)),
    ("freightliner_century", "2002 Freightliner Century Class", dict(air_cleaners=0, paint=NAVY, hood_style="aero", grille="aero",
                                                                     lamps="aero", hood_len=136, hood_w=110,
                                                                     y_hood=(118, 96), axf=146, sleeper_len=104,
                                                                     y_sleeper=236, fairing=True, stacks=0, visor=False,
                                                                     horns=False, engine="diesel_modern",
                                                                     ornament=False)),
    ("international_9900", "2005 International 9900i", dict(paint=(0.65, 0.10, 0.10), lamps="square", grille="tall",
                                                             hood_len=140, sleeper_len=100, y_sleeper=216,
                                                             engine="diesel_modern", emblem=CHROME)),
    ("volvo_vnl_670", "2004 Volvo VNL 670", dict(air_cleaners=0, paint=VOLVO_WHITE, hood_style="aero", grille="aero", lamps="aero",
                                                  hood_len=132, hood_w=112, y_hood=(116, 94), axf=148, sleeper_len=108,
                                                  y_sleeper=244, fairing=True, stacks=0, visor=False, horns=False,
                                                  engine="diesel_modern", ornament=False, emblem=(0.20, 0.30, 0.60))),
    ("kenworth_t2000", "2003 Kenworth T2000", dict(air_cleaners=0, paint=(0.10, 0.30, 0.20), hood_style="aero", grille="aero",
                                                    lamps="aero", hood_len=138, hood_w=112, y_hood=(118, 90), axf=146,
                                                    sleeper_len=108, y_sleeper=240, fairing=True, stacks=0, visor=False,
                                                    horns=False, engine="diesel_modern", ornament=False)),
]


def _maker(name, kw):
    return lambda: long_nose(name, **kw)


SEMIS = [(stem, _maker(name, kw)) for stem, name, kw in SPECS]


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in SEMIS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "rig")
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
