"""The rare vehicles' cars (shop growth Phase 7, V1-V30, car kind): real old rarities and two made-up ones, each built
to the Enhanced cars' quality. They never come up at random (car.json unlock "secret"): story events and one-off
characters bring them (shop growth U19-U25 keys on these folder names). Shipped by ship_rare.py.
Run: python3 -I rare_cars.py <out dir> [folder ...]
Scale: 64 game units per meter; real lengths, widths, heights and wheelbases."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from kit import finish_car, tally  # noqa: E402
from rarekit import *  # noqa: E402,F401,F403


def touring_top(m, *, x0, x1, y, hw, tub_y, x_tail, color=CANVAS, bows=3, part="Convertible Top"):
    """A folding canvas top, up: the roof from the windshield top (x0) back to x1, a rear curtain sloping down to
    the tub at x_tail, side bows. Black canvas, its own part."""
    m.span("Top Canvas", "Box", x1, x0, y - 1.6, y, -hw, hw, color=color, edge=0.8, steps=1, smooth=True, part=part)
    xr0 = x1 + 2
    yt = y - 1
    ln = math.hypot(xr0 - x_tail, yt - tub_y)
    ang = math.degrees(math.atan2(yt - tub_y, xr0 - x_tail))
    m.add("Top Rear Curtain", "Box", ((xr0 + x_tail) / 2, (yt + tub_y) / 2, 0), (ln, 1.4, 2 * hw - 2), color=color,
          rot=(0, 0, ang), part=part)
    m.add("Top Rear Window", "Box", ((xr0 + x_tail) / 2 - 0.4, (yt + tub_y) / 2 + 4, 0), (ln * 0.30, 1.0, hw * 0.7),
          color=(0.35, 0.40, 0.42), finish=GLASSF, rot=(0, 0, ang), part=part)
    for i in range(bows):
        x = x1 + (x0 - x1) * (i + 0.5) / bows
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Top Bow {i + 1}", "Box", (x, y - 1.2, sz * (hw - 0.6)), (1.6, 2.4, 1.6), color=BLACK, part=part)
    # the side irons: from the windshield top back to the tub (the folding frame, seen from the side)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Top Iron", "Box", ((x1 + x_tail) / 2 + 6, (y + tub_y) / 2, sz * (hw + 0.4)),
              (1.2, math.hypot(x1 - x_tail, y - tub_y) * 0.9, 1.0), color=BLACK,
              rot=(0, 0, -math.degrees(math.atan2(x1 - x_tail, y - tub_y)) * 0.5), part=part)


def ford_model_t():
    """1915 Ford Model T touring: the car that put the world on wheels. A tall, narrow open tourer on a ladder frame,
    the black body (any color so long as it's black) with front and rear doors, a black canvas top up on its bows,
    an upright two-piece windshield, a brass radiator shell standing proud of the narrow hood, brass-rimmed drum
    headlamps on stalks, kerosene side lamps on the cowl, crowned fenders sweeping down to flat running boards,
    30-inch wooden-spoked artillery wheels on gray tires, a 20 hp four under the hood."""
    L, W = 222, 82
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 91, -72, 24.0, 6
    track = 91
    ys, yb, yr = G + 36, G + 82, G + 136
    xa, xc = 34, -94
    m, g, d, shl, parts, prof, info = prewar(
        "1915 Ford Model T Touring", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa,
        xrf=33, xrr=-86, xc=xc, doors=[("Front Door", 0, 28), ("Rear Door", -60, -34)], hood_hw=23, x_rad=99,
        cowl_len=12, eng_dx=-22, cab_x=-2, seat_dy=10, seat_z=20, exhaust_z=16, eng_scale=0.55, rwd=True,
        crown=2, hood_rise=0.0, belt_rise=0, nose_drop=0, tail_drop=8, nose_r=4, nose_flat=0.9, tail_r=26,
        tail_flat=0.35, lean=0.8, round_ends=False, deck_curve=2.2, body_line=None, spoiler=None,
        glass=dict(tumble=0, roof_arc=0.2, ws_bow=0.0, rw_bow=0.0, inset=2, c_thick=4, roof_crown=1))
    m.engine = "four_small"
    hw, zw = W / 2, info["zw"]
    # open tourer: the lofted greenhouse and the deck lid come off
    drop_names(m, ["Roof", "Rear Window", "Side Windows", "Windshield", "Left A Pillar", "Right A Pillar",
                   "Left B Pillar", "Right B Pillar", "Left C Pillar", "Right C Pillar", "Trunk Lid"])
    shl = [n for n in shl if n not in ("Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar", "Right B Pillar",
                                       "Left C Pillar", "Right C Pillar")]
    # the open cabin: cut the tub's core down to a floor from the back seat to the cowl
    body = piece(m, "Body")
    drop_names(m, ["Body"])
    floor = ys + 6
    shell(m, "Body", [(x, ys, prof.top(x) - 0.6, hw - info["s"], hw - info["s"], 0.0) for x in prof.xs(xr + 8, xc, 20)],
          paint=True, smooth=False)
    m.span("Cabin Floor", "Box", xc, xa, ys, floor, -(hw - info["s"]), hw - info["s"], color=(0.12, 0.10, 0.08))
    shl += ["Cabin Floor"]
    yt = prof.top(xa)
    # the upright windshield: two panes in a brass frame on the cowl
    ywt = yt + 34
    m.span("Windshield", "Box", xa - 1.2, xa - 0.2, yt + 1, ywt - 1, -(hw - 6), hw - 6, color=GLASS, finish=GLASSF)
    for nm, y0, y1 in (("Windshield Frame Top", ywt - 1.5, ywt), ("Windshield Frame Bottom", yt, yt + 1.5),
                       ("Windshield Frame Middle", (yt + ywt) / 2 - 0.6, (yt + ywt) / 2 + 0.6)):
        m.span(nm, "Box", xa - 1.5, xa + 0.1, y0, y1, -(hw - 5), hw - 5, color=BRASS, part="Windshield")
    m.pair("Windshield Post", "Box", xa - 1.6, xa + 0.2, yt - 2, ywt, hw - 6, hw - 4.2, color=BRASS, part="Windshield")
    # the canvas top on its bows, the rear curtain down to the tub
    touring_top(m, x0=xa - 1, x1=-70, y=yr, hw=hw - 1, tub_y=prof.top(xc) - 1, x_tail=xc + 2)
    # back seat: a tall tufted bench over the rear axle; front: the drivetrain's seats are the front bench
    leather = (0.14, 0.12, 0.10)
    m.span("Rear Seat Cushion", "Box", xc + 4, xc + 28, floor + 8, floor + 16, -(hw - 12), hw - 12, color=leather,
           edge=2.4, steps=2, smooth=True, part="Seats")
    m.add("Rear Seat Back", "Box", (xc + 6, floor + 28, 0), (6, 24, 2 * hw - 24), color=leather, rot=(0, 0, 8),
          edge=2.0, steps=2, smooth=True, part="Seats")
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = list(leather)
    # frame, radiator shell, lamps
    zr = hw - 16
    shl += ladder_frame(m, axr - 20, info["x_rad"] + 2, ys, zr)
    xr0 = info["x_rad"]
    yh = info["yh"]
    m.span("Radiator Shell", "Box", xr0 - 0.5, xr0 + 6, ys - 2, yh + 6, -(info["hood_hw"] + 1.5), info["hood_hw"] + 1.5,
           color=BRASS, edge=1.4, steps=2, smooth=True, part="Grille")
    m.span("Grille", "Box", xr0 + 5.6, xr0 + 6.6, ys + 2, yh + 2, -(info["hood_hw"] - 3), info["hood_hw"] - 3,
           color=(0.12, 0.12, 0.12), finish=GRILLE)
    m.add("Radiator Cap", "Round", (xr0 + 2.5, yh + 7.6, 0), (4, 3.2, 4), color=BRASS, part="Grille")
    # the lamps' cross bar between the fenders, the lamps standing on it
    ylb = G + 44
    m.span("Lamp Bar", "Box", xr0 + 1, xr0 + 3, ylb - 1, ylb + 1, -(zw - 6), zw - 6, color=BLACK, node=FRAME)
    shl.append("Lamp Bar")
    for side, sz in (("Left", 1), ("Right", -1)):
        stalk_lamp(m, f"{side} Headlight", xr0 + 6, G + 58, sz * (zw - 14), 13, stalk_to=ylb, part="Headlights")
        # kerosene side lamps on the cowl
        stalk_lamp(m, f"{side} Cowl Lamp", xa + 3, yh - 4, sz * (hw - 2.5), 6.5, color=BLACK, rim=BRASS,
                   part="Cowl Lamps", lens=(1.0, 0.92, 0.70))
    stalk_lamp(m, "Left Tail Light", xr - 2, ys + 8, hw - 8, 6, color=BLACK, rim=BRASS, part="Tail Lights", lens=RED,
               back=True)
    # fenders: front from ahead of the wheel over it and down to the running board; rear over the back wheel
    yrb = G + 28
    x_rb0, x_rb1 = axr + R + 4, axf - R - 14
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=16, inset=9,
                          front=dict(a0=20, a1=150, x_front=axf + R + 12, y_front=G + R + 4),
                          rear=dict(a0=35, a1=172), thick=1.4, crown=2.4)
    # 30-inch wooden artillery wheels, gray tires, brass hub caps
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        spoke_wheel(m, w, spokes=12, wood=True)
    # the crank at the front, the bulb horn on the left
    m.add("Crank Handle", "Box", (xr0 + 9, ys + 2, 0), (8, 1.6, 1.6), color=BLACK, part="Crank Handle")
    m.add("Bulb Horn", "Round", (xa + 6, yh - 2, -(hw - 1)), (2.2, 12, 2.2), color=BRASS, rot=(0, 0, 80), part="Horn")
    m.add("Horn Bulb", "Ball", (xa - 1, yh + 2, -(hw - 1)), (4, 4, 4), color=BLACK, part="Horn")
    # bumpers (period accessory nickel bars): the kit's bumper roles
    m.span("Front Bumper", "Box", xf - 4, xf - 1, G + 32, G + 35, -(zw - 2), zw - 2, color=NICKEL, edge=1.0, steps=1,
           smooth=True)
    m.span("Rear Bumper", "Box", xr - 3, xr, ys - 2, ys + 1, -(hw - 2), hw - 2, color=NICKEL, edge=1.0, steps=1,
           smooth=True)
    g.update(roof=None, classic=True, spoiler=None, trunk=None, prewar=True, own_rack=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(xr + 10, prof.top(xr + 10) - 0.3, hw - 12), dice=(xa - 5, yr - 2))
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def ford_model_a():
    """1930 Ford Model A Deluxe roadster: Mrs. Pickett's late husband's courting car. Two-tone paint (a colored body
    on black fenders and aprons), the nickel radiator shell with its peaked top, a fold-down windshield frame in
    chrome, the black top folded down behind the seat, a rumble seat lid on the deck, drum headlamps and a single
    tail lamp, chrome bar bumpers split in two, wire-spoke wheels on black tires, the spare on the back."""
    L, W = 268, 86
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 99, -69, 23.0, 8
    track = 91
    ys, yb, yr = G + 34, G + 72, G + 104
    xa, xc = 28, -40
    m, g, d, shl, parts, prof, info = prewar(
        "1930 Ford Model A Roadster", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa,
        xrf=26, xrr=-30, xc=xc, doors=[("Door", -12, 22)], hood_hw=23, x_rad=104, cowl_len=10, eng_dx=-26,
        cab_x=-14, seat_dy=10, seat_z=18, exhaust_z=16, eng_scale=0.58, rwd=True, crown=4, hood_rise=1.0,
        belt_rise=0, nose_drop=0, tail_drop=10, nose_r=4, nose_flat=0.9, tail_r=24, tail_flat=0.45, lean=1.0,
        round_ends=False, body_line=None, spoiler=None, deck_curve=1.4,
        glass=dict(tumble=0, roof_arc=0.2, ws_bow=0.0, rw_bow=0.0, inset=2, c_thick=4, roof_crown=1))
    m.engine = "four_small"
    hw, zw, s = W / 2, info["zw"], info["s"]
    shl = drop_greenhouse(m, shl)
    shl += open_tub(m, prof, info, xr_in=info["tub_x0"], xc=xc, xa=xa)
    yt = prof.top(xa)
    upright_windshield(m, xa, yt, yt + 26, hw - 7, frame=CHROME, lean=6, split=False)
    # the black top folded down behind the seat: the stack of bows under a boot
    m.add("Folded Top", "Box", (xc - 3, yb + 4, 0), (10, 8, 2 * hw - 10), color=CANVAS, edge=3.0, steps=2, smooth=True,
          part="Convertible Top")
    m.pair("Top Iron", "Box", xc - 6, xc + 4, yb - 2, yb + 1, hw - 2.4, hw - 0.6, color=CHROME, part="Convertible Top")
    # the bench (the drivetrain's seats) in brown leather
    leather = (0.36, 0.22, 0.13)
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = list(leather)
    # rumble seat lid: the deck lid with its handle and step plates on the fender
    m.add("Rumble Lid Handle", "Box", (xc - 26, prof.top(xc - 26) + 0.8, 0), (6, 1.4, 1.6), color=CHROME,
          part="Trunk Lid")
    shl += ladder_frame(m, axr - 24, info["x_rad"] + 2, ys, hw - 16)
    xn = radiator_shell(m, info, ys=ys, top_rise=5, color=NICKEL, depth=6, peak=3.0)
    black = (0.07, 0.07, 0.08)
    yrb = G + 27
    x_rb0, x_rb1 = axr + R + 6, axf - R - 16
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=18,
                          inset=10, color=black,
                          front=dict(a0=22, a1=148, x_front=axf + R + 16, y_front=G + R + 4),
                          rear=dict(a0=40, a1=172, x_back=axr - R - 10, y_back=G + R - 2), thick=1.5, crown=2.6)
    shl += lamp_bar_lamps(m, info, x=xn + 4, y=G + 60, z=zw - 15, dia=13, bar_y=G + 47, color=black, rim=CHROME,
                          bar_color=black)
    stalk_lamp(m, "Left Tail Light", xr + 18, G + 46, zw - 2, 6, color=black, rim=CHROME, part="Tail Lights",
               lens=RED, back=True, stalk_to=G + 38)
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        spoke_wheel(m, w, spokes=30, wood=False, color=(0.08, 0.08, 0.09))
    # chrome bar bumpers: two thin bars with clamps, front and back (the back one split round the spare)
    for where, x in (("Front", xf - 3), ("Rear", xr + 3)):
        m.span(f"{where} Bumper", "Box", x - 1.5, x + 1.5, G + 28, G + 31, -(zw + 2), zw + 2, color=CHROME,
               edge=1.0, steps=1, smooth=True)
        m.add(f"{where} Bumper Lower Bar", "Box", (x, G + 25, 0), (3, 2.5, 2 * zw + 2), color=CHROME, part=f"{where} Bumper")
    spare_on_back(m, xr + 6, G + 48, 21, wire=True, cover=None)
    m.add("Crank Hole Cover", "Round", (xn + 0.4, ys + 3, 0), (2.4, 0.8, 2.4), color=CHROME, rot=(0, 0, 90), part="Grille")
    g.update(roof=None, classic=True, spoiler=None, prewar=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(xr + 30, prof.top(xr + 30) - 0.3, hw - 12), dice=(xa - 5, yt + 24))
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def ford_model_aa():
    """1930 Ford Model AA stake truck: Old Hank's farm truck, the Model A's work-horse sibling. The Model A's nickel
    radiator and drum lamps on a longer, heavier chassis, a closed steel cab with an upright windshield, black
    fenders and running boards, 20-inch spoke-steel wheels, and a wooden stake bed with removable side racks."""
    L, W = 333, 88
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 136, -78, 26.0, 10
    track = 92
    ys, yb, yr = G + 40, G + 86, G + 136
    xa, xc = 61, 8
    m, g, d, shl, parts, prof, info = prewar(
        "1930 Ford Model AA Stake Truck", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr,
        xa=xa, xrf=57, xrr=11, xc=xc, doors=[("Door", 14, 52)], hood_hw=23, x_rad=141, cowl_len=10, eng_dx=-30,
        cab_x=28, seat_dy=10, seat_z=18, exhaust_z=18, eng_scale=0.6, rwd=True, crown=3, hood_rise=1.0, belt_rise=0,
        nose_drop=0, tail_drop=0, nose_r=4, nose_flat=0.9, tail_r=4, tail_flat=0.9, lean=0.6, round_ends=False,
        body_line=None, spoiler=None, tub_x0=xc,
        glass=dict(tumble=1, roof_arc=0.5, ws_bow=0.0, rw_bow=0.0, inset=3, c_thick=5, roof_crown=2.5))
    m.engine = "four_small"
    hw, zw = W / 2, info["zw"]
    black = (0.07, 0.07, 0.08)
    wood = (0.55, 0.40, 0.24)
    shl += ladder_frame(m, xr + 2, info["x_rad"] + 2, ys, hw - 16)
    xn = radiator_shell(m, info, ys=ys, top_rise=5, color=NICKEL, depth=6, peak=3.0)
    yrb = G + 33
    x_rb0, x_rb1 = xc - 2, axf - R - 16
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=18,
                          inset=10, color=black,
                          front=dict(a0=22, a1=148, x_front=axf + R + 16, y_front=G + R + 4),
                          rear=dict(a0=25, a1=155, x_front=None, y_front=None, x_back=None, y_back=None),
                          thick=1.5, crown=2.6)
    # the rear fenders have no running board to meet: they stand on the frame on brackets
    m.pair("Rear Fender Bracket", "Box", axr - 3, axr + 3, ys - 6, G + 2 * R + 4, hw - 14, zw - 8, color=black)
    shl += ["Left Rear Fender Bracket", "Right Rear Fender Bracket"]
    shl += lamp_bar_lamps(m, info, x=xn + 4, y=G + 66, z=zw - 15, dia=13, bar_y=G + 53, color=black, rim=CHROME,
                          bar_color=black)
    # the stake bed: a wooden floor on cross sills, stake pockets, side and front racks (parts), a tailgate
    yf = G + 2 * R + 10
    xb0, xb1 = xr + 2, xc - 4
    zb = zw + 6
    m.span("Bed Floor", "Box", xb0, xb1, yf - 3, yf, -zb, zb, color=wood, finish=0)
    for k in range(5):
        x = xb0 + 6 + (xb1 - xb0 - 12) * k / 4
        m.span(f"Bed Sill {k + 1}", "Box", x - 2, x + 2, ys - 1, yf - 3, -zb, zb, color=black, node=FRAME)
    shl += ["Bed Floor"] + [f"Bed Sill {k + 1}" for k in range(5)]
    hs = 36
    for side, sz in (("Left", 1), ("Right", -1)):
        part = f"{side} Stake Side"
        for k in range(4):   # boards
            y = yf + 4 + k * 9
            m.add(f"{side} Stake Board {k + 1}", "Box", ((xb0 + xb1) / 2, y, sz * (zb - 1)), (xb1 - xb0 - 4, 5, 1.6),
                  color=wood, part=part)
        for k in range(6):   # stakes
            x = xb0 + 4 + (xb1 - xb0 - 8) * k / 5
            m.add(f"{side} Stake {k + 1}", "Box", (x, yf + hs / 2, sz * (zb - 2.2)), (2.6, hs, 2.0), color=black,
                  part=part)
    for k in range(4):
        y = yf + 4 + k * 9
        m.add(f"Front Rack Board {k + 1}", "Box", (xb1 - 1, y, 0), (1.6, 5, 2 * zb - 4), color=wood, part="Front Rack")
        m.add("Tailgate" if k == 0 else f"Tailgate Board {k + 1}", "Box", (xb0 + 1, y, 0), (1.6, 5, 2 * zb - 4), color=wood, part="Tailgate")
    for z in (-zb + 6, 0, zb - 6):
        m.add(f"Front Rack Post {int(z) + 60}", "Box", (xb1 - 2, yf + hs / 2, z), (2.0, hs, 2.6), color=black,
              part="Front Rack")
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = [0.20, 0.16, 0.12]
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        spoke_wheel(m, w, spokes=8, wood=False, color=(0.08, 0.08, 0.09), rim_frac=0.72)
    m.span("Front Bumper", "Box", xf - 4, xf - 1, G + 34, G + 38, -(zw + 2), zw + 2, color=black, edge=1.0, steps=1,
           smooth=True)
    m.span("Rear Bumper", "Box", xr - 1, xr + 2, ys - 6, ys - 2, -(hw - 4), hw - 4, color=black, edge=0.8, steps=1,
           smooth=True)
    stalk_lamp(m, "Left Tail Light", xr - 1, ys - 2, hw - 8, 6, color=black, rim=CHROME, part="Tail Lights",
               lens=RED, back=True)
    g.update(kind="truck", classic=True, spoiler=None, prewar=True, own_rack=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(g["roof"][0] + 8, g["roof"][2] - 0.3, -(g["roof"][3] - 10)), rollbar=None)
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def dodge_power_wagon():
    """1946 Dodge Power Wagon (WDX): the first civilian four-wheel-drive pickup, straight from the wartime WC
    trucks. Big flat-topped front fenders, a flat painted grille of vertical bars between them, round lamps on the
    fender aprons, a narrow hood, a closed cab with a split flat windshield, a step-side bed with its own rear
    fenders and the spare on its side, the front PTO winch on the heavy bumper, tall 16-inch military tires."""
    L, W = 323, 92
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 116, -89, 29.0, 15
    track = 106
    ys, yb, yr = G + 50, G + 100, G + 128
    xa, xc = 44, -2
    m, g, d, shl, parts, prof, info = prewar(
        "1946 Dodge Power Wagon", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr,
        xa=xa, xrf=41, xrr=1, xc=xc, doors=[("Door", 4, 38)], hood_hw=26, x_rad=128, cowl_len=10, eng_dx=-26,
        cab_x=14, seat_dy=10, seat_z=20, exhaust_z=20, eng_scale=0.66, rwd=True, crown=3, hood_rise=1.0, belt_rise=0,
        nose_drop=0, tail_drop=0, nose_r=4, nose_flat=0.9, tail_r=4, tail_flat=0.9, lean=0.4, round_ends=False,
        body_line=None, spoiler=None, tub_x0=xc,
        glass=dict(tumble=0, roof_arc=0.6, ws_bow=0.0, rw_bow=0.0, inset=3, c_thick=6, roof_crown=3))
    m.engine = "six_oldcar"
    hw, zw = W / 2, info["zw"]
    black = (0.07, 0.07, 0.08)
    shl += ladder_frame(m, xr + 2, info["x_rad"] + 4, ys - 4, hw - 18, h=8)
    # the flat grille between the fenders: painted, vertical bars, the headlamps beside it on the aprons
    xn = radiator_shell(m, info, ys=ys - 6, top_rise=-2, color=GRAY, paint=True, depth=4, cap=False, width_add=8,
                        bars=13)
    yrb = G + 38
    x_rb0, x_rb1 = xc - 4, axf - R - 18
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=27,
                          inset=15, front=dict(gap=6, a0=14, a1=164, x_front=axf + R + 12, y_front=G + R + 16),
                          rear=dict(gap=6, a0=18, a1=162, x_front=None, y_front=None), thick=1.8, crown=3.0)
    m.pair("Rear Fender Bracket", "Box", axr - 3, axr + 3, ys - 8, G + 2 * R + 6, hw - 10, zw - 14, color=black)
    shl += ["Left Rear Fender Bracket", "Right Rear Fender Bracket"]
    for side, sz in (("Left", 1), ("Right", -1)):
        stalk_lamp(m, f"{side} Headlight", xn - 2, G + 2 * R + 20, sz * (zw - 6), 12, color=(0.25, 0.30, 0.20),
                   rim=CHROME, part="Headlights", stalk_to=G + 2 * R + 11)
    # the step-side bed: floor, painted sides, front panel, tailgate
    xb0, xb1 = xr + 4, xc - 4
    yf = G + 2 * R + 8
    hb = 26
    m.span("Bed Floor", "Box", xb0, xb1, yf - 3, yf, -(hw - 1), hw - 1, color=(0.30, 0.22, 0.14))
    shl.append("Bed Floor")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Bed Side", "Box", xb0, xb1, yf - 2, yf + hb, sz * (hw - 2.5), sz * (hw + 0.5), paint=True,
               edge=0.8, steps=1, smooth=True)
        m.span(f"{side} Bed Rail", "Box", xb0, xb1, yf + hb - 0.4, yf + hb + 1.4, sz * (hw - 3), sz * (hw + 1.2),
               paint=True, part=f"{side} Bed Side")
    m.span("Bed Front", "Box", xb1 - 2, xb1, yf - 2, yf + hb + 1, -(hw - 2), hw - 2, paint=True)
    shl.append("Bed Front")
    m.span("Tailgate", "Box", xb0 - 1.5, xb0 + 0.5, yf - 2, yf + hb, -(hw - 2), hw - 2, paint=True, edge=0.6, steps=1,
           smooth=True)
    for k in range(2):
        m.add(f"Tailgate Chain {k + 1}", "Box", (xb0 + 6, yf + hb - 4, (1 - 2 * k) * (hw - 3.5)), (14, 0.8, 0.8),
              color=CHROME, rot=(0, 0, -30), part="Tailgate")
    # the spare on the bed's right side, between the cab and the rear fender
    zs = -(hw + 4.5)
    m.add("Spare Tire", "Wheel", (xc - 22, yf + 8, zs), (2 * R - 4, 2 * R - 4, 9), color=GRAY, region=GEAR)
    m.add("Spare Tire Hub", "Round", (xc - 22, yf + 8, zs - 4.8), ((2 * R - 4) * 0.4, 1.2, (2 * R - 4) * 0.4),
          color=GRAY, rot=(90, 0, 0), region=GEAR, part="Spare Tire")
    m.add("Spare Carrier", "Box", (xc - 22, yf + 8, -(hw + 0.4)), (8, 8, 1.6), color=black, region=GEAR,
          part="Spare Tire")
    # the heavy front bumper with the PTO winch on it
    yb0 = G + 30
    m.span("Front Bumper", "Box", xf - 8, xf - 2, yb0, yb0 + 10, -(zw + 4), zw + 4, color=black, edge=1.0, steps=1,
           smooth=True)
    m.add("Winch Drum", "Round", (xf - 3, yb0 + 16, 0), (8, 30, 8), color=black, rot=(90, 0, 0), part="Winch")
    m.add("Winch Cable", "Round", (xf - 3, yb0 + 16, 0), (9.4, 24, 9.4), color=(0.55, 0.55, 0.58), rot=(90, 0, 0),
          part="Winch")
    for z in (-17, 17):
        m.add(f"Winch Plate {z + 20}", "Box", (xf - 3, yb0 + 14, z), (10, 12, 1.6), color=black, part="Winch")
    m.add("Winch Hook", "Box", (xf + 2, yb0 + 12, 0), (3, 4, 2), color=CHROME, part="Winch")
    m.span("Rear Bumper", "Box", xr - 2, xr + 4, ys - 10, ys - 4, -(hw + 2), hw + 2, color=black, edge=0.8, steps=1,
           smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        stalk_lamp(m, f"{side} Tail Light", xb0 - 2, yf + 6, sz * (hw - 4), 5.5, color=black, rim=CHROME,
                   part="Tail Lights", lens=RED, back=True)
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = [0.30, 0.26, 0.18]
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        piece(m, w)["color"] = list(GRAY)
    g.update(kind="truck", classic=True, spoiler=None, prewar=True, own_rack=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender",
                            "Left Bed Side", "Right Bed Side"],
             cb=(g["roof"][0] + 8, g["roof"][2] - 0.3, -(g["roof"][3] - 10)), rollbar=(xb1 - 10, yf + hb, yf + hb + 30, hw - 6))
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def moonshiner_coupe():
    """1940 moonshiner's coupe (made up, after the late-30s / 1940 American coupes): a one-off from a visitor's
    family story. A long rounded hood falling to a pointed prow with a tall chrome bar grille, lamps set into the tops
    of the pontoon front fenders, a two-piece V windshield, a short coupe roof falling into a round trunk, rear
    fenders over the wheels, short running boards; souped up for the back roads: a big V8 with twin carbs, heavy
    springs in back (the tail sits high), dual pipes, and the hidden whiskey tank where the trunk floor should be."""
    L, W = 306, 98
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 104, -78, 23.0, 12
    track = 96
    ys, yb, yr = G + 30, G + 76, G + 108
    xa, xc = 22, -58
    m, g, d, shl, parts, prof, info = prewar(
        "1940 Moonshiner Coupe", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa,
        xrf=4, xrr=-46, xc=xc, doors=[("Door", -40, 16)], hood_hw=30, x_rad=142, cowl_len=14, eng_dx=-34,
        cab_x=-22, seat_dy=10, seat_z=20, exhaust_z=26, eng_scale=0.66, rwd=True, crown=6, hood_rise=1.0, belt_rise=1,
        nose_drop=0, tail_drop=26, nose_r=4, nose_flat=0.9, tail_r=34, tail_flat=0.35, lean=2.4, round_ends=True,
        body_line=None, spoiler=None, deck_curve=1.5, hood_rnd=0.85,
        glass=dict(tumble=7, roof_arc=1.4, ws_bow=0.12, rw_bow=0.06, inset=3, c_thick=9, roof_crown=5, roof_fall=6))
    m.engine = "v8_classic"
    hw, zw = W / 2, info["zw"]
    shl += ladder_frame(m, axr - 20, info["x_rad"] - 4, ys, hw - 18)
    # the prow: the hood's front rounded down into a tall pointed grille of chrome bars
    yh = info["yh"]
    xg = info["x_rad"]
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Grille Half", "Box", (xg + 2.5, (ys + yh) / 2 - 2, sz * 10), (2.0, yh - ys - 6, 22),
              color=(0.10, 0.10, 0.11), finish=GRILLE, rot=(0, sz * 22, 0), part="Grille")
        for k in range(6):
            zb = 2.5 + k * 3.4
            m.add(f"{side} Grille Bar {k + 1}", "Box", (xg + 5.2 - zb * 0.42, (ys + yh) / 2 - 2 - k * 0.6, sz * zb),
                  (1.2, yh - ys - 8 - k * 1.2, 1.1), color=CHROME, part="Grille")
    m.add("Grille", "Box", (xg + 5.6, (ys + yh) / 2 - 2, 0), (1.6, yh - ys - 4, 2.4), color=CHROME)
    # a plain chrome cap on the center bar: a one-off has no maker's badge (the name keeps the grille art badge-free)
    m.add("Grille Badge Bar", "Box", (xg + 6.2, yh - 4, 0), (1.4, 3.0, 3.4), color=CHROME, edge=0.6, steps=1,
          smooth=True, part="Grille")
    m.add("Hood Ornament", "Box", (xg - 4, yh + 1.2, 0), (10, 2.2, 1.6), color=CHROME, rot=(0, 0, -6), part="Hood",
          edge=0.6, steps=1, smooth=True)
    # fenders: long pontoon fronts with the lamps in their tops, rear fenders over the wheels, short running boards
    yrb = G + 22
    x_rb0, x_rb1 = axr + R + 8, axf - R - 30
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=24,
                          inset=15, front=dict(gap=4, a0=10, a1=160, x_front=axf + R + 24, y_front=G + R - 6),
                          rear=dict(gap=4, a0=40, a1=172, x_back=axr - R - 12, y_back=G + R - 6), thick=2.6, crown=5.0)
    for side, sz in (("Left", 1), ("Right", -1)):
        z = sz * (zw - 3)
        m.add(f"{side} Headlight", "Round", (axf + R + 9.5, G + 2 * R + 5, z), (11, 1.0, 11), color=WHITE, finish=LIGHT,
              rot=(0, 0, 62))
        m.add(f"{side} Headlight Ring", "Round", (axf + R + 9.2, G + 2 * R + 5, z), (12.6, 1.2, 12.6), color=CHROME,
              rot=(0, 0, 62), part="Headlights")
        m.add(f"{side} Headlight Bucket", "Ball", (axf + R + 6.8, G + 2 * R + 3.6, z), (7, 11, 11), paint=True,
              rot=(0, 0, 62), part="Headlights")
        if not hasattr(m, "lib_bolts"):
            m.lib_bolts = {}
        m.lib_bolts.setdefault("Headlights", []).extend([[axf + R + 3, G + 2 * R + 4.5, z - 2.5], [axf + R + 3, G + 2 * R + 4.5, z + 2.5]])
        # the tail lamps: teardrops on the rear fenders
        m.add(f"{side} Tail Light", "Ball", (axr - R + 2, G + 2 * R + 4, sz * (zw - 2)), (8, 4, 4), color=RED,
              finish=LIGHT, rot=(0, 0, -40))
    # bumpers: chrome blades with guards
    for where, x, sg in (("Front", xf - 4, 1), ("Rear", xr + 4, -1)):
        m.span(f"{where} Bumper", "Box", x - 2, x + 2, G + 20, G + 26, -(zw + 6), zw + 6, color=CHROME, edge=1.6,
               steps=2, smooth=True)
        for z in (-22, 22):
            m.add(f"{where} Bumper Guard {z + 30}", "Box", (x + sg * 1.5, G + 25, z), (3, 10, 2.4), color=CHROME,
                  edge=0.8, steps=1, smooth=True, part=f"{where} Bumper")
    # the hidden tank: under the trunk lid, a copper tank where the floor should be (a stock part, its own bolts)
    m.span("Hidden Tank", "Box", xr + 22, xc - 6, ys + 2, ys + 14, -(hw - 16), hw - 16, color=(0.72, 0.42, 0.22),
           edge=2.4, steps=2, smooth=True, region=GEAR)
    m.add("Hidden Tank Filler", "Round", (xc - 14, ys + 15, hw - 22), (4, 3, 4), color=(0.72, 0.42, 0.22),
          part="Hidden Tank", region=GEAR)
    # dual pipes and the twin carbs show it means business
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = [0.42, 0.26, 0.16]
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        piece(m, w)["color"] = [0.05, 0.05, 0.06]
        x, y, z = piece(m, w)["pos"]
        sz_ = 1 if z > 0 else -1
        m.add(f"{w} Cap", "Round", (x, y, z + sz_ * 6.3), (14, 1.4, 14), color=CHROME, rot=(90, 0, 0), region=GEAR,
              part=w)
    g.update(classic=True, spoiler=None, prewar=True, side_pipes=False,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(xr + 28, prof.top(xr + 28) - 0.3, hw - 16))
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def willys_mb():
    """1943 Willys MB: the wartime quarter-ton jeep, a veteran's own from the war years. Small and square: a flat
    hood, a flat stamped grille of nine vertical slots with the headlamps set in it, flat front fenders, a low open
    tub with a scooped cut-out in each side instead of doors, a split fold-down windshield, the spare and a jerry can
    on the back, a shovel and ax on the side, a white star on the hood. Olive drab from the factory."""
    m = Model("1943 Willys MB")
    m.engine = "four_small"
    L, W = 213, 100
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 65, -65, 23.5, 11
    ys, yb = G + 30, G + 62
    xa = 42
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 2, nose_drop=0.5, nose_r=2, nose_flat=0.95,
                   tail_r=3, tail_flat=0.9, lean=0.0)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Tub", prof=prof,
                   lips=False, rocker=False, nose_tuck=0.5, tail_tuck=0.5, end_rnd=0.06, doors=[])
    s_ = tw + 4
    m.wheels(axf, axr, z, 2 * R, tw, hub=(0.22, 0.24, 0.16))
    # the tub: solid only behind the back seat, a floor through the cabin; the sides scooped low between the seats
    info = dict(hw=hw, s=s_)
    drop_names(m, ["Tub"])
    x_back = axr + R + ARCH
    shell(m, "Tub", [(x, ys, prof.top(x) - 0.6, hw - s_, hw - s_, 0.0) for x in prof.xs(xr + 3, x_back, 20)],
          paint=True, smooth=False)
    m.span("Cabin Floor", "Box", x_back, xa, ys, ys + 5, -(hw - s_), hw - s_, color=(0.20, 0.22, 0.15))
    x0, x1 = x_back, axf - R - ARCH
    dip = lambda x: yb - 16 * max(0.0, min(1.0, (x - (x0 + 6)) / 10, ((x1 - 14) - x) / 12))
    side_panel(m, "Tub Side", x0, x1, prof, depth=s_, top=dip, paint=True, c=2.5)
    lid_shell(m, "Hood", prof, xa, xf + 1, rise=2.4, crown=1.2, inset=2, end_drop=0.3)
    ry = prof.top(xa + 30) + 4.4
    star = [(xa + 30 + r * math.cos(math.radians(90 + 36 * k)), r * math.sin(math.radians(90 + 36 * k)))
            for k, r in zip(range(10), [8, 3.2] * 5)]
    import depth as _depth
    _depth._plan(m, "Hood Star", star, ry, ry + 0.4, color=WHITE, part="Hood")
    m.pair("Hood Latch", "Box", xa + 26, xa + 30, yb - 6, yb - 2, hw - 0.4, hw + 0.8, color=BLACK, part="Hood")
    # the stamped grille: nine tall slots, the headlamps in it, blackout lamps on the fenders
    yt = prof.top(xf)
    for i in range(9):
        zz = -20 + i * 5
        front(m, prof, f"Grille Slot {i + 1}", zz - 1.5, zz + 1.5, yt - 26, yt - 4, proud=0.6, depth=2.4, n=1,
              pair=False, color=(0.05, 0.05, 0.05), part="Grille")
    m.add("Grille", "Box", (xf + 0.2, yt - 15, 0), (1.0, 26, 50), paint=True)
    x0f, _ = prof.end_x(30)
    m.pair_at("Headlight", "Round", (x0f + 1.2, yt - 22, 31), (12, 2.4, 12), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    m.pair_at("Headlight Ring", "Round", (x0f + 1.0, yt - 22, 31), (14, 2.0, 14), paint=True, rot=(0, 0, 90),
              part="Headlights")
    # flat front fenders: a flat top plate over each wheel from the grille back to the cowl, a lip down at the front
    yf = G + 2 * R + 6
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Fender Top", "Box", ((xf + xa - 8) / 2, yf, sz * (hw - 6)), (xf - xa + 6, 1.8, 26), paint=True,
              part=f"{side} Front Fender", edge=0.6, steps=1, smooth=True)
        m.add(f"{side} Fender Lip", "Box", (xf - 1, yf - 5, sz * (hw - 6)), (1.6, 10, 26), paint=True,
              part=f"{side} Front Fender")
        m.add(f"{side} Blackout Lamp", "Box", (xf - 6, yf + 3, sz * (hw + 2)), (5, 4, 4), color=BLACK,
              part="Turn Signals")
        m.add(f"{side} Blackout Lens", "Box", (xf - 3.4, yf + 3, sz * (hw + 2)), (0.6, 2.4, 2.4), color=AMBER,
              finish=LIGHT, part="Turn Signals")
        m.add(f"{side} Rear Fender Top", "Box", (axr, yf, sz * (hw - 6)), (2 * R + 12, 1.8, 24), paint=True,
              part=f"{side} Rear Quarter Panel", edge=0.6, steps=1, smooth=True)
        m.add(f"{side} Grab Handle", "Box", (x_back + 6, yb + 1, sz * (hw - 1)), (10, 2.0, 1.4), paint=True,
              part=f"{side} Rear Quarter Panel")
    # the split fold-down windshield in a painted frame, no roof
    upright_windshield(m, xa - 2, yb + 2, yb + 30, hw - 4, frame=(0.24, 0.27, 0.16), lean=4, split=True, post_w=2.4)
    for p in m.pieces:
        if p.get("part") == "Windshield" and "Frame" in p["name"] or "Windshield Post" in p["name"]:
            p["paint"] = True
    # bumpers: a channel steel bar in front, two small bumperettes at the back, tow hooks
    m.span("Front Bumper", "Box", xf + 1, xf + 6, ys - 6, ys + 4, -(hw + 2), hw + 2, color=(0.22, 0.24, 0.16),
           edge=0.8, steps=1, smooth=True)
    m.span("Rear Bumper", "Box", xr - 2, xr + 1, ys - 4, ys + 1, -(hw - 4), hw - 4, color=(0.22, 0.24, 0.16))
    m.pair("Rear Bumperette", "Box", xr - 5, xr, ys - 5, ys + 3, hw - 16, hw - 4, color=(0.22, 0.24, 0.16),
           part="Rear Bumper")
    m.pair("Tow Hook", "Box", xf + 5, xf + 9, ys - 3, ys + 1, 24, 27, color=BLACK, part="Front Bumper")
    back(m, prof, "Tail Light", 36, 42, yb - 20, yb - 14, proud=0.8, n=2, color=RED, finish=LIGHT)
    # the spare and a jerry can on the back, a shovel and an ax on the driver's side
    m.add("Spare Tire", "Wheel", (xr - 8, yb - 12, -14), (2 * R, 2 * R, tw), color=(0.22, 0.24, 0.16), rot=(0, 90, 0),
          region=GEAR)
    m.add("Spare Hub", "Round", (xr - 13.8, yb - 12, -14), (10, 1.4, 10), color=(0.22, 0.24, 0.16), rot=(0, 0, 90),
          part="Spare Tire", region=GEAR)
    m.add("Jerry Can", "Box", (xr - 7, yb - 14, 26), (8, 28, 20), color=(0.24, 0.27, 0.16), edge=1.2, steps=1,
          smooth=True, part="Jerry Can")
    m.add("Jerry Can Strap", "Box", (xr - 11.2, yb - 10, 26), (0.6, 2, 21), color=BLACK, part="Jerry Can")
    for nm, y_, ln, c in (("Shovel", yb - 6, 60, (0.36, 0.26, 0.15)), ("Ax", yb - 12, 46, (0.36, 0.26, 0.15))):
        m.add(f"Left {nm} Handle", "Box", (x_back - 30 + ln / 2 * 0, y_, -(hw + 1.2)), (ln, 2.2, 1.6), color=c,
              part="Tools")
    m.add("Shovel Blade", "Box", (x_back - 30 - 34, yb - 6, -(hw + 1.2)), (12, 9, 0.8), color=(0.22, 0.24, 0.16),
          part="Tools")
    m.add("Ax Head", "Box", (x_back - 30 - 26, yb - 12, -(hw + 1.2)), (6, 8, 1.4), color=GRAY, part="Tools")
    zm = prof.side_z(yb)
    m.add("Left Mirror", "Round", (xa - 4, yb + 12, zm + 4), (7, 1.2, 7), color=CHROME, rot=(90, 0, 0),
          part="Left Mirror")
    m.add("Left Mirror Arm", "Box", (xa - 3, yb + 6, zm + 1.5), (1.2, 12, 1.2), color=BLACK, part="Left Mirror")
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 14, ys + 2, axr, 26, -24, ys + 14, 20, rwd=True, scale=s * 0.9, x_tail=xr)
    wipers(m, xa - 2, yb + 29, hw - 12)
    for p in m.pieces:   # canvas-covered seats in olive drab
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = [0.30, 0.32, 0.20]
    shl = ["Tub", "Front End", "Rear End", "Left Tub Side", "Right Tub Side", "Cabin Floor"]
    g = dict(kind="suv", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=None, own_rack=True, classic=True, spoiler=None, solid_axle=True,
             light_bar=(xa - 20, xa + 6, yb + 31, hw - 4),
             dice=(xa - 4, yb + 26), cb=(xr + 8, yb, -(hw - 10)), side_pipes=False,
             rollbar=(-46, yb, yb + 34, hw - 12), doors=[],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    m = old_finish(finish_car(m, g, d, shell=shl, parts={"Left Fender*": "Left Front Fender",
                                                        "Right Fender*": "Right Front Fender"}))
    for p in m.pieces:   # the stock seats' gray cushions in olive canvas
        if p["name"] == "Seats 4":
            p["color"] = [0.34, 0.36, 0.24]
    return m


def land_rover_series1():
    """1950 Land Rover Series I 80-inch: the British farm runabout in aluminum. Flat everything: a flat hood with
    the spare wheel on it, a mesh grille in the shape of a cross between the headlamps, flat-topped wings, square
    doors with canvas side screens, a split windshield and a canvas tilt over the back. Light green from the
    factory, gray seats, galvanized bumper."""
    m = Model("1950 Land Rover Series I")
    m.engine = "four_small"
    L, W = 214, 99
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 63, -67, 23.5, 11
    ys, yb = G + 30, G + 66
    xa = 40
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 2, nose_drop=0.0, nose_r=1.5, nose_flat=0.97,
                   tail_r=2, tail_flat=0.95, lean=0.0)
    m.prof = prof
    x_back = axr + R + ARCH
    x1 = axf - R - ARCH
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Tub", prof=prof,
                   lips=False, rocker=False, nose_tuck=0.3, tail_tuck=0.3, end_rnd=0.04,
                   doors=[("Door", x_back + 26, x1), ("Body Side", x_back, x_back + 26)])
    s_ = tw + 4
    galv = (0.55, 0.57, 0.56)
    khaki = (0.52, 0.47, 0.34)
    m.wheels(axf, axr, z, 2 * R, tw, hub=(0.40, 0.46, 0.38))
    lid_shell(m, "Hood", prof, xa, xf - 4, rise=2.0, crown=0.6, inset=1.5, end_drop=0.2)
    # the spare on the hood, clamped down
    yh = prof.top(xa + 30) + 2.0
    m.add("Spare Tire", "Wheel", (xa + 30, yh + tw / 2, 0), (2 * R, 2 * R, tw), color=(0.40, 0.46, 0.38),
          rot=(90, 0, 0), region=GEAR)
    m.add("Spare Clamp", "Box", (xa + 30, yh + tw + 0.8, 0), (16, 1.6, 3), color=BLACK, region=GEAR,
          part="Spare Tire")
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    m.lib_bolts["Spare Tire"] = [[round(xa + 30 + 2 * R * 0.15 * math.cos(2 * math.pi * k / 5), 2), round(yh + tw, 2),
                                  round(2 * R * 0.15 * math.sin(2 * math.pi * k / 5), 2)] for k in range(5)]
    # the front panel: a cross-shaped mesh grille between the headlamps, the badge on top
    yt = prof.top(xf)
    mesh = (0.08, 0.08, 0.08)
    front(m, prof, "Grille", -9, 9, yt - 30, yt - 3, proud=0.6, depth=2.0, pair=False, color=mesh, finish=GRILLE)
    front(m, prof, "Grille Wing", 9, 26, yt - 20, yt - 11, proud=0.6, depth=2.0, color=mesh, finish=GRILLE,
          part="Grille")
    front(m, prof, "Grille Frame", -10.5, 10.5, yt - 3, yt - 1.5, proud=1.2, depth=1.2, pair=False, color=galv,
          part="Grille")
    m.add("Grille Badge Bar", "Box", (xf + 1.0, yt - 6, 0), (1.2, 3.4, 10), color=(0.55, 0.12, 0.10), part="Grille")
    x0f, _ = prof.end_x(32)
    m.pair_at("Headlight", "Round", (x0f + 1.4, yt - 16, 33), (13, 2.4, 13), color=WHITE, finish=LIGHT, rot=(0, 0, 90))
    m.pair_at("Headlight Ring", "Round", (x0f + 1.1, yt - 16, 33), (15, 2.0, 15), color=galv, rot=(0, 0, 90),
              part="Headlights")
    m.pair_at("Side Lamp", "Round", (xf - 4, yt + 2.6, hw - 6), (5, 5, 5), color=WHITE, finish=LIGHT,
              part="Turn Signals")
    # flat-topped wings over the front wheels, a tool box lid on each
    yf = G + 2 * R + 8
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Wing Top", "Box", ((xf + xa) / 2, yf, sz * (hw - 6)), (xf - xa, 1.8, 24), paint=True,
              part=f"{side} Front Fender", edge=0.4, steps=1, smooth=True)
        m.add(f"{side} Wing Front", "Box", (xf - 1, yf - 8, sz * (hw - 6)), (1.6, 16, 24), paint=True,
              part=f"{side} Front Fender")
        # the canvas side screen above the door, the door top cap
        m.add(f"{side} Side Screen", "Box", ((x_back + 26 + x1) / 2, yb + 14, sz * (hw - 1.5)),
              (x1 - x_back - 28, 26, 1.2), color=khaki, part=f"{side} Door")
        m.add(f"{side} Side Screen Window", "Box", ((x_back + 26 + x1) / 2 + 2, yb + 15, sz * (hw - 0.8)),
              (x1 - x_back - 40, 16, 0.6), color=GLASS, finish=GLASSF, part=f"{side} Door")
        m.add(f"{side} Door Hinge", "Box", (x1 - 1, yb - 10, sz * (hw + 0.4)), (3, 4, 1.2), color=galv,
              part=f"{side} Door")
    # the split windshield, the canvas tilt over the back
    upright_windshield(m, xa - 1, yb + 1, yb + 28, hw - 2, frame=galv, lean=2, split=False, post_w=2.4)
    m.add("Windshield Divider", "Box", (xa - 1.4, yb + 14.5, 0), (1.6, 27, 2.0), color=galv, part="Windshield")
    xt0, xt1, ytop = xr + 2, xa - 4, yb + 30
    m.span("Tilt Canvas", "Box", xt0, xt1, ytop - 1.4, ytop, -(hw - 0.5), hw - 0.5, color=khaki, edge=0.8, steps=1,
           smooth=True, part="Convertible Top")
    m.pair("Tilt Side", "Box", xt0, x_back + 24, yb, ytop, hw - 1.4, hw - 0.2, color=khaki, part="Convertible Top")
    m.add("Tilt Back", "Box", (xt0 + 0.6, (yb + ytop) / 2, 0), (1.2, ytop - yb, 2 * hw - 2), color=khaki,
          part="Convertible Top")
    for i, x in enumerate((xt0 + 4, (xt0 + xt1) / 2, xt1 - 4)):
        m.add(f"Tilt Hoop {i + 1}", "Box", (x, ytop - 2, 0), (1.6, 1.6, 2 * hw - 1), color=galv,
              part="Convertible Top")
    # galvanized bumpers, tail lamps on the back
    m.span("Front Bumper", "Box", xf + 1, xf + 6, ys - 4, ys + 5, -(hw + 2), hw + 2, color=galv, edge=0.6, steps=1,
           smooth=True)
    m.span("Rear Bumper", "Box", xr - 5, xr, ys - 4, ys + 3, -(hw - 2), hw - 2, color=galv)
    m.pair("Rear Corner Step", "Box", xr - 6, xr, ys + 3, ys + 5, hw - 14, hw - 2, color=galv, part="Rear Bumper")
    back(m, prof, "Tail Light", 38, 44, yb - 24, yb - 18, proud=0.8, n=2, color=RED, finish=LIGHT)
    zm = prof.side_z(yb)
    m.add("Left Mirror", "Round", (xa - 4, yb + 12, zm + 4), (7, 1.2, 7), color=CHROME, rot=(90, 0, 0),
          part="Left Mirror")
    m.add("Left Mirror Arm", "Box", (xa - 3, yb + 6, zm + 1.5), (1.2, 12, 1.2), color=galv, part="Left Mirror")
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 14, ys + 2, axr, 26, -22, ys + 14, 20, rwd=True, scale=s * 0.9, x_tail=xr)
    wipers(m, xa - 1, yb + 27, hw - 12)
    door_handles(m, [("Door", x_back + 26, x1)], yb - 6, 0, color=galv, prof=prof)
    shl = ["Tub", "Front End", "Rear End", "Left Body Side", "Right Body Side"]
    g = dict(kind="suv", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=(xt0, xt1, ytop, hw - 2), classic=True, spoiler=None, solid_axle=True,
             dice=(xa - 4, yb + 24), cb=(xr + 8, ytop, -(hw - 10)), side_pipes=False,
             rollbar=(-40, yb, yb + 28, hw - 12), doors=["Left Door", "Right Door"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    m = old_finish(finish_car(m, g, d, shell=shl, parts={"Left Wing*": "Left Front Fender",
                                                        "Right Wing*": "Right Front Fender"}))
    for p in m.pieces:
        if p["name"] == "Seats 4":
            p["color"] = [0.36, 0.38, 0.38]
    return m


def divco_milk_truck():
    """1955 Divco Model 200 milk truck: the "snub nose" multi-stop delivery truck that ran the dairy routes for fifty
    years. A tall rounded box, a short steep bulbous nose with the fenders blended in, round headlamps standing out
    on the fender tops, a small chrome bar grille low in the nose, a split flat windshield, a sliding door on the curb
    side, twin back doors and a step bumper, a roof marker light. White or cream from the dairy."""
    L, W = 256, 122
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 90, -76, 22, 13
    ys, yh, yb = G + 24, G + 76, G + 84
    m, g, d, shl, parts, prof = cargo_van(
        "1955 Divco Milk Truck", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yh=yh, yb=yb, yg=G + 124, yr=G + 146,
        xa=72, xw=64, xb=48, nose_drop=34, nose_r=26, nose_flat=0.35, hood_curve=2.2, hood_rise=2.0, lean=0.6,
        slide=(-34, 40), cab_x=40, seat_dy=26, seat_z=28, eng_dx=-14, exhaust_z=36, mirror=(5, 14, 8), cowl=False,
        eng_scale=0.62, roof_over=1.6, roof_crown=6)
    m.engine = "six_oldcar"
    hw = W / 2
    yt = prof.top(xf)
    # the windshield split down the middle
    m.add("Windshield Divider", "Box", (69, G + 104, 0), (2.4, 40, 2.4), color=CHROME, rot=(0, 0, -14),
          part="Windshield")
    # a small chrome bar grille low in the round nose, the dairy's plain badge bar above it
    grp = grille_bars(m, prof, "Grille Bar", 18, [ys + 14 + 3.4 * k for k in range(6)], h=1.6, proud=1.6)
    front(m, prof, "Grille", -18, 18, ys + 12, ys + 34, proud=0.6, depth=2.0, pair=False, color=(0.08, 0.08, 0.08),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -14, 14, ys + 37, ys + 40, proud=1.4, depth=1.2, pair=False, color=CHROME,
          part="Grille")
    # round headlamps in chrome buckets on the fender crowns, parking lamps below
    xl = axf + 18
    yl = prof.top(xl) + 1
    zl = hw - 15
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headlight Bucket", "Ball", (xl - 2, yl + 4, sz * zl), (10, 12, 12), color=CHROME,
              part="Headlights")
        m.add(f"{side} Headlight", "Round", (xl + 3.4, yl + 4, sz * zl), (10.5, 1.2, 10.5), color=WHITE, finish=LIGHT,
              rot=(0, 0, 90))
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    m.lib_bolts["Headlights"] = [[xl - 6.2, yl + 4, sz * zl + dz] for sz in (1, -1) for dz in (-2.5, 2.5)]
    round_lamp(m, prof, "Turn Signal", hw - 22, ys + 22, 5, color=AMBER, finish=LIGHT)
    # bumpers: a chrome blade in front, a black step bumper at the back with a rubber tread
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 6, depth=5, wrap=10, rnd=0.5, out=2.0, color=CHROME)
    step_bumper(m, "Rear Bumper", xr - 9, xr, ys - 4, ys + 4, hw - 2, color=BLACK, edge=1.5, steps=1, smooth=True)
    m.add("Step Tread", "Box", (xr - 4.5, ys + 4.4, 0), (8, 0.8, 2 * hw - 10), color=(0.12, 0.12, 0.12),
          part="Rear Bumper")
    back(m, prof, "Tail Light", 50, 57, ys + 30, ys + 40, proud=1.0, n=1, color=RED, finish=LIGHT)
    m.add("Roof Marker Light", "Box", (xf - 92, G + 146.5, 0), (5, 3, 12), color=AMBER, finish=LIGHT,
          part="Marker Lights")
    # the rubbing strip and the dairy's lettering panel on each side
    zs = prof.side_z(ys + 30)
    m.pair("Side Strip", "Box", xr + 6, 44, ys + 28, ys + 31, zs - 0.4, zs + 0.8, color=CHROME)
    m.pair("Lettering Panel", "Box", -90, -40, G + 98, G + 120, zs - 0.4, zs + 0.3, color=(0.70, 0.12, 0.10))
    g.update(classic=True, spoiler=None, solid_axle=True)
    m = finish_car(m, g, d, shell=shl + ["Left Side Strip", "Right Side Strip", "Left Lettering Panel",
                                         "Right Lettering Panel"],
                   parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights"})
    return old_finish(m)


def bmw_isetta():
    """1955 BMW Isetta 250: the bubble car. An egg on four little wheels, the rear pair close together; the whole
    front is the door, hinged on the right, carrying the steering wheel and the dash with it; wrap-round glass, a
    canvas sunroof, little round lamps on pods each side of the nose, the single-cylinder engine in the back right
    under a louvered panel. Factory two-tones in pastel."""
    L, W = 147, 88
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 46, -46, 15.5, 8
    ys, yb, yr = G + 15, G + 50, G + 86
    xa = 46
    hw = W / 2
    m = Model("1955 BMW Isetta")
    m.engine = "four_small"
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 14, nose_drop=8, hood_curve=1.6, nose_r=8,
                   nose_flat=0.3, tail_r=8, tail_flat=0.35, lean=4.0, tail_drop=6)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Body", prof=prof,
                   lips=True, rocker=False, nose_tuck=6, tail_tuck=5, end_rnd=0.5,
                   doors=[("Body Side", axr + R + ARCH, axf - R - ARCH)])
    m.wheels(axf, axr, z, 2 * R, tw, hub=WHITE)
    # the rear wheels sit close together under the tail: no rear arches
    zr = 15.0
    for p in m.pieces:
        if p["name"] in ("Left Rear Wheel", "Right Rear Wheel"):
            p["pos"][2] = zr if p["pos"][2] > 0 else -zr
    drop_names(m, ["Left Rear Wheel Liner", "Right Rear Wheel Liner", "Left Rear Wheel Well", "Right Rear Wheel Well",
                   "Left Rear Wheel Lip", "Right Rear Wheel Lip", "Left Rear Quarter Panel", "Right Rear Quarter Panel"])
    side_panel(m, "Rear Quarter Panel", axr - R - ARCH, axr + R + ARCH, prof, depth=tw + 4, paint=True)
    m.pair("Rear Wheel Tub", "Box", axr - R - 3, axr + R + 3, G + 4, G + 2 * R + 6, zr - tw / 2 - 4, zr + tw / 2 + 4,
           color=BLACK, node=FRAME)
    # the greenhouse: wrap-round windshield in the door, side windows, rear window, the canvas sunroof
    gh = greenhouse(m, xa=xa, xrf=xa - 24, xrr=xr + 22, xc=xr + 10, yb=yb, yr=yr, Wc=W - 8, prof=prof, tumble=9,
                    roof_arc=2.2, ws_bow=0.30, rw_bow=0.25, inset=3, roof_crown=6, roof_over=1.0, c_thick=7)
    xs0, xs1 = xa - 34, xr + 32
    m.span("Sunroof Canvas", "Box", xs1, xs0, yr + 0.2, yr + 1.6, -(hw - 18), hw - 18, color=(0.12, 0.12, 0.13),
           edge=0.6, steps=1, smooth=True, part="Sunroof")
    # the front door: the nose and the windshield open as one; a chrome handle, the hinge on the right
    m.add("Door Handle", "Box", (xf - 3, yb - 6, 12), (3, 1.4, 10), color=CHROME, part="Front End")
    m.add("Door Hinge", "Box", (xf - 9, yb - 4, -(hw - 12)), (3, 14, 1.6), color=CHROME, part="Front End")
    m.add("Front Badge Bar", "Round", (xf + 0.2, yb - 12, 0), (6, 1.0, 6), color=WHITE, rot=(0, 0, 90),
          part="Front End")
    # lamps on little pods each side of the nose, turn signals under them, a chrome bumper bar round the front
    for side, sz in (("Left", 1), ("Right", -1)):
        xl, yl, zl = axf + 4, G + 2 * R + 10, sz * (hw - 1)
        m.add(f"{side} Headlight Pod", "Ball", (xl - 3, yl, zl), (12, 11, 11), paint=True, part="Headlights")
        m.add(f"{side} Headlight", "Round", (xl + 2.8, yl, zl), (8.4, 1.0, 8.4), color=WHITE, finish=LIGHT,
              rot=(0, 0, 90))
        m.add(f"{side} Headlight Ring", "Round", (xl + 2.6, yl, zl), (9.6, 1.0, 9.6), color=CHROME, rot=(0, 0, 90),
              part="Headlights")
        m.add(f"{side} Turn Signal", "Ball", (xl + 1, yl - 8, zl), (4, 3, 3), color=AMBER, finish=LIGHT)
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    m.lib_bolts["Headlights"] = [[axf + 4 - 8.6, G + 2 * R + 10, sz * (hw - 1) + dz] for sz in (1, -1) for dz in (-2, 2)]
    bumper_shell(m, "Front Bumper", prof, ys + 2, ys + 6, depth=3, wrap=20, rnd=0.5, out=3.0, color=CHROME)
    bumper_shell(m, "Rear Bumper", prof, ys + 2, ys + 6, front=False, depth=3, wrap=14, rnd=0.5, out=3.0, color=CHROME)
    back(m, prof, "Tail Light", 26, 32, yb - 22, yb - 14, proud=1.0, n=1, color=RED, finish=LIGHT)
    # the engine lid on the back right, louvered
    # (the engine cover is the 'Hood' in the workshop, like the Ford GT's rear cover)
    lid_shell(m, "Hood", prof, xr + 1, xr + 13, rise=1.6, inset=6, crown=3, end_drop=0.6, step=4)
    zl0 = prof.side_z(yb - 20)
    for k in range(6):
        m.add(f"Engine Louver {k + 1}", "Box", (axr - 12 + k * 4, yb - 18, -(zl0 + 0.4)), (2.4, 8, 0.8), color=BLACK,
              part="Hood")
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Round", (xa - 10, yb + 8, zm + 3), (6, 1.2, 6), color=CHROME, rot=(90, 0, 0))
    # the parts every car has, laid out front-engined, then the engine moved behind the seat (rear right)
    d = m.drivetrain(32, ys + 2, axr, 14, 4, ys + 10, 14, rwd=True, scale=0.42, x_tail=xr)
    eN = axr + 26
    for p in m.pieces:
        if p.get("region") == ENGINE:
            p["pos"][0] += eN - 32
    sc = 0.42
    for p in m.pieces:
        n = p["name"]
        if n == "Driveshaft":
            p["pos"][0], p["size"][1] = (eN - 32 * sc + axr) / 2, max(1.0, eN - 32 * sc - axr)
        elif n == "Muffler":
            p["pos"][0], p["size"][1] = xr + 16, 14
        elif n == "Exhaust Pipe":
            a, b_ = eN - 30 * sc, xr + 23
            p["pos"][0], p["size"][1] = (a + b_) / 2, max(1.0, a - b_)
        elif n == "Tail Pipe":
            p["pos"][0], p["size"][1] = xr + 3, 10
    d.update(e=eN, xm=xr + 16, tail=xr - 2)
    wipers(m, xa - 3, yb + 3, hw - 22)
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=gh["roof"], dice=(xa - 20, gh["under"](xa - 26) - 0.6), cb=(xr + 30, yr, hw - 16), side_pipes=False,
             classic=True, spoiler=None, solid_axle=True, doors=["Front End"],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    shl = ["Body", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left C Pillar", "Right C Pillar",
           "Left Body Side", "Right Body Side", "Left Rear Wheel Tub", "Right Rear Wheel Tub"]
    m = finish_car(m, g, d, shell=shl, parts={"Left Mirror": "Front End", "Right Mirror": "Front End"})
    for p in m.pieces:   # the INTERIOR tab's door card goes across the inside of the front door
        if p["name"] in ("Front Front End Panel", "Front Custom Front End Panel"):
            p["pos"] = [xf - 12 - (0.6 if "Custom" in p["name"] else 0), yb - 10, 0]
            p["size"] = [1.0, 24, 2 * hw - 30]
            p["rot"] = [0, 0, 0]
    return old_finish(m)


def delorean_dmc12():
    """1981 DeLorean DMC-12: the brushed stainless wedge with gull-wing doors and the engine in the back. A long low
    sharp nose with rectangular lamps in a black grille, a flat steep-raked windshield, short roof, the doors cut up
    into the roof, the rear window under black louvers sloping down to a squared tail with the wide black tail panel,
    a black rubbing strip all round, NACA ducts behind the doors. Built rear-engined: the engine cover is the 'Hood' in
    the workshop, the front lid the trunk."""
    L, W = 269, 119
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 48, G + 73
    axf, axr, R = 82, -72, 19.5
    m, g, d, shl, parts, prof = sedan(
        "1981 DeLorean DMC-12", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=34, xrf=0, xrr=-40,
        xc=-104, bx=-38, four_doors=False, rwd=True, eng_dx=-14, cab_x=-8, crown=3, hood_rise=1.6, seat_z=20,
        seat_dy=10, exhaust_z=24, eng_scale=0.5, body_line=None,
        belt_rise=3, nose_drop=7, hood_curve=1.0, tail_drop=1, nose_r=4, nose_flat=0.85, tail_r=4, tail_flat=0.85,
        lean=2.0, glass=dict(tumble=10, roof_arc=0.4, ws_bow=0.02, rw_bow=0.0, inset=4, c_thick=14, roof_crown=3,
                             roof_fall=3))
    m.engine = "v6_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    drop(m, *["Engine Block", "Left Cylinder Head", "Right Cylinder Head", "Air Filter", "Fan", "Starter", "Alternator",
              "Radiator", "Battery", "Water Pump", "Driveshaft", "Rear Axle", "Exhaust Pipe", "Muffler", "Tail Pipe",
              "Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back", "Steering Wheel"] +
         [p["name"] for p in m.pieces if p.get("part") in ("Spark Plug Wires", "Exhaust Manifold")])
    d = m.drivetrain(-70, ys + 2, -152, 22, -8, ys + 10, 20, rwd=False, scale=0.5, x_tail=xr)
    rename(m, "Hood", "Front Lid")
    rename(m, "Trunk Lid", "Hood")
    rename(m, "Front Lid", "Trunk Lid")
    # black louvers over the rear window and the engine cover
    for i in range(7):
        xx = -48 - i * 7.6
        yy = surface_y(m, ["Hood", "Rear Window"], xx, 0) or prof.top(xx)
        m.add(f"Rear Louver {i + 1}", "Box", (xx, yy + 1.4, 0), (2.2, 1.6, 2 * hw - 34), color=BLACK, part="Hood")
    # the nose: a black grille band with the four rectangular lamps, the badge bar, the black bumper band
    front(m, prof, "Grille", -(hw - 10), hw - 10, yt - 12, yt - 2, proud=0.8, pair=False, color=BLACK, finish=GRILLE)
    front(m, prof, "Headlight", hw - 34, hw - 20, yt - 10.5, yt - 3.5, proud=1.2, depth=1.2, color=WHITE, finish=LIGHT)
    front(m, prof, "Inner Headlight", hw - 48, hw - 36, yt - 10.5, yt - 3.5, proud=1.2, depth=1.2, color=WHITE,
          finish=LIGHT, part="Headlights")
    front(m, prof, "Grille Badge Bar", -10, 10, yt - 8, yt - 6, proud=1.6, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 10, depth=5, wrap=12, rnd=0.4, out=1.5, color=BLACK)
    round_lamp(m, prof, "Turn Signal", hw - 16, ys + 5, 4, color=AMBER, finish=LIGHT)
    # the black rubbing strip round the sides, the NACA ducts behind the doors
    zs = prof.side_z(ys + 18)
    m.pair("Side Strip", "Box", axr + R + 4, axf - R - 4, ys + 16, ys + 20, zs - 0.4, zs + 0.9, color=BLACK)
    vents = side_slots(m, prof, "NACA Duct", -50, yb - 8, yb - 2, n=1, pitch=6, width=8, slant=-30)
    # the tail: the wide black panel with the tail lamps, the black bumper
    back(m, prof, "Tail Panel", -(hw - 6), hw - 6, ytr - 16, ytr - 2, proud=0.5, depth=2, pair=False, color=BLACK,
         n=12)
    back(m, prof, "Tail Light", hw - 34, hw - 8, ytr - 14, ytr - 4, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 10, front=False, depth=5, wrap=10, rnd=0.4, out=1.5,
                 color=BLACK)
    m.add("Exhaust Tip", "Round", (prof.end_x(-20, front=False)[0] - 3, ys + 2, -20), (5, 6, 5), color=CHROME,
          rot=(0, 0, 90), part="Rear Bumper")
    # the gull-wing doors' hinge line along the roof
    m.add("Gullwing Hinge", "Box", (g["roof"][0] / 2 + g["roof"][1] / 2, g["roof"][2] + 0.4, 0),
          (abs(g["roof"][1] - g["roof"][0]) * 0.7, 0.8, 4), color=(0.55, 0.56, 0.58))
    g.update(spoiler=None, trunk="Trunk Lid", cb=(-20, g["roof"][2] - 0.3, g["roof"][3] - 8))
    m = finish_car(m, g, d, shell=shl + ["Tail Panel", "Left Side Strip", "Right Side Strip", "Gullwing Hinge"] + vents,
                   parts={**parts, "Left Inner Headlight": "Headlights", "Right Inner Headlight": "Headlights",
                          "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights"})
    return m


def tucker_48():
    """1948 Tucker 48: Preston Tucker's rear-engined "car of tomorrow", 51 ever built. A long, low fastback sedan:
    a smooth nose with the "cyclops" third headlamp in the middle that turns with the wheels, round headlamps out on
    the front fenders, a wide low bumper-grille band, four doors cut into the roof, the fastback running to a tail
    with the engine's cooling grille between the six tail lamps. Built rear-engined: the engine cover is the 'Hood'
    in the workshop, the front lid the trunk."""
    L, W = 356, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 20, G + 64, G + 97
    axf, axr, R = 118, -90, 22
    m, g, d, shl, parts, prof = sedan(
        "1948 Tucker 48", L=L, W=W, axf=axf, axr=axr, R=R, tw=14, ys=ys, yb=yb, yr=yr, xa=52, xrf=26, xrr=-62,
        xc=-104, bx=-12, four_doors=True, rwd=True, eng_dx=-14, cab_x=-10, crown=8, hood_rise=1.8, seat_z=26,
        seat_dy=14, exhaust_z=28, eng_scale=0.6, body_line=None,
        belt_rise=2, nose_drop=14, hood_curve=1.8, tail_drop=16, nose_r=22, nose_flat=0.45, tail_r=26,
        tail_flat=0.5, lean=2.4, round_ends=True,
        glass=dict(tumble=10, roof_arc=1.6, ws_bow=0.10, rw_bow=0.06, inset=4, c_thick=16, roof_crown=6,
                   roof_fall=10))
    m.engine = "six_oldcar"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    drop(m, *["Engine Block", "Left Cylinder Head", "Right Cylinder Head", "Air Filter", "Fan", "Starter", "Alternator",
              "Radiator", "Battery", "Water Pump", "Driveshaft", "Rear Axle", "Exhaust Pipe", "Muffler", "Tail Pipe",
              "Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back", "Steering Wheel"] +
         [p["name"] for p in m.pieces if p.get("part") in ("Spark Plug Wires", "Exhaust Manifold")])
    d = m.drivetrain(-94, ys + 2, -185, 24, -10, ys + 14, 26, rwd=False, scale=0.6, x_tail=xr)
    rename(m, "Hood", "Front Lid")
    rename(m, "Trunk Lid", "Hood")
    rename(m, "Front Lid", "Trunk Lid")
    # the nose: the cyclops lamp in the middle, round lamps on the fender crowns, the wide bar grille band low down
    round_lamp(m, prof, "Cyclops Light", 0, yt - 10, 13, proud=1.4, depth=2.0, pair=False, part="Headlights")
    front(m, prof, "Cyclops Ring", -8, 8, yt - 17, yt - 3, proud=0.9, depth=1.2, pair=False, color=CHROME,
          part="Headlights")
    round_lamp(m, prof, "Headlight", hw - 16, yt - 6, 13, proud=1.4, depth=2.0)
    front(m, prof, "Grille", -(hw - 18), hw - 18, ys + 8, ys + 22, proud=0.8, depth=2.0, pair=False,
          color=(0.08, 0.08, 0.08), finish=GRILLE)
    grp = grille_bars(m, prof, "Grille Bar", hw - 18, [ys + 10 + 3.2 * k for k in range(4)], h=1.4, proud=1.8)
    front(m, prof, "Grille Badge Bar", -10, 10, ys + 25, ys + 28, proud=1.6, depth=1.2, pair=False, color=CHROME,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 7, depth=5, wrap=16, rnd=0.6, out=2.5, color=CHROME)
    round_lamp(m, prof, "Turn Signal", hw - 26, ys + 15, 5, color=AMBER, finish=LIGHT)
    # the tail: the engine's cooling grille between six round tail lamps, the bumper, the exhaust
    back(m, prof, "Engine Grille", -22, 22, ytr - 20, ytr - 4, proud=0.8, depth=2.0, pair=False,
         color=(0.08, 0.08, 0.08), finish=GRILLE, part="Hood")
    for k in range(5):
        back(m, prof, f"Engine Grille Bar {k + 1}", -22, 22, ytr - 18 + 3.2 * k, ytr - 17 + 3.2 * k, proud=1.6,
             depth=1.0, pair=False, color=CHROME, part="Hood")
    for i, zz in enumerate((hw - 22, hw - 32, hw - 42)):
        round_lamp(m, prof, f"Tail Lamp {i + 1}", zz, ytr - 12, 6, front=False, proud=1.0, color=RED,
                   part="Tail Lights")
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 7, front=False, depth=5, wrap=14, rnd=0.6, out=2.5,
                 color=CHROME)
    zs = prof.side_z(ys + 12)
    m.pair("Side Trim", "Box", axr + R + 6, axf - R - 6, ys + 10, ys + 12, zs - 0.3, zs + 0.9, color=CHROME)
    m.pair("Rear Fender Vent", "Box", axr + R + 8, axr + R + 30, yb - 12, yb - 4, prof.side_z(yb - 8) - 0.3,
           prof.side_z(yb - 8) + 0.6, color=CHROME)
    g.update(spoiler=None, trunk="Trunk Lid", classic=True, cb=(-40, g["roof"][2] - 0.3, g["roof"][3] - 8))
    tails = [p["name"] for p in m.pieces if p["name"].startswith("Tail Lamp")]
    m = finish_car(m, g, d, shell=shl + ["Left Side Trim", "Right Side Trim", "Left Rear Fender Vent",
                                         "Right Rear Fender Vent"],
                   parts={**parts, **grp, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights"})
    return old_finish(m)


def studebaker_avanti():
    """1963 Studebaker Avanti R2: Raymond Loewy's grille-less fiberglass coupe. A smooth knife-edged nose with no
    grille (the air comes in under the bumper), round headlamps in square bezels, a long hood with the offset bulge,
    the roll-bar hoop over the cabin, wasp-waisted sides kicking up over the rear wheels, a short high tail with the
    thin wraparound bumper."""
    L, W = 313, 114
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 54, G + 87
    m, g, d, shl, parts, prof = sedan(
        "1963 Studebaker Avanti", L=L, W=W, axf=96, axr=-81, R=20, tw=14, ys=ys, yb=yb, yr=yr, xa=26, xrf=-4,
        xrr=-60, xc=-96, bx=-36, four_doors=False, rwd=True, eng_dx=-20, cab_x=-24, crown=5, hood_rise=2.0,
        seat_z=24, seat_dy=12, exhaust_z=24, eng_scale=0.6, body_line=(yb - 6, yb - 2),
        belt_rise=3, nose_drop=10, hood_curve=1.2, tail_drop=2, nose_r=14, nose_flat=0.5, tail_r=8, tail_flat=0.7,
        lean=2.6, glass=dict(tumble=9, roof_arc=1.2, ws_bow=0.08, rw_bow=0.08, inset=4, c_thick=10, roof_crown=5))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # no grille: a dark air slot under the bumper; round lamps in square chrome bezels
    front(m, prof, "Grille", -30, 30, ys + 1, ys + 7, proud=1.0, depth=2.0, pair=False, color=(0.06, 0.06, 0.06),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -8, 8, yt - 10, yt - 8, proud=1.0, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    front(m, prof, "Headlight Bezel", hw - 26, hw - 10, yt - 18, yt - 3, proud=0.9, depth=1.2, color=CHROME,
          part="Headlights")
    round_lamp(m, prof, "Headlight", hw - 18, yt - 10.5, 11, proud=1.4, depth=1.6)
    round_lamp(m, prof, "Turn Signal", hw - 34, ys + 14, 4, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys + 8, ys + 12, depth=3, wrap=14, rnd=0.6, out=2.5, color=CHROME)
    # the offset hood bulge, the roll-bar hoop across the roof
    xh = 60
    yh = surface_y(m, ["Hood"], xh, 12) or prof.top(xh)
    m.add("Hood Bulge", "Ball", (xh, yh - 0.6, 12), (64, 3.6, 20), paint=True, part="Hood")
    hz = g["roof"][3]
    m.add("Roll Hoop", "Box", (-30, g["roof"][2] + 0.6, 0), (6, 1.4, 2 * hz), paint=True, edge=0.6, steps=1,
          smooth=True)
    # the tail: thin wraparound bumper, slim tail lamps
    back(m, prof, "Tail Light", hw - 28, hw - 8, ytr - 12, ytr - 7, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys + 8, ys + 12, front=False, depth=3, wrap=14, rnd=0.6, out=2.5,
                 color=CHROME)
    g.update(spoiler=None, classic=True)
    m = finish_car(m, g, d, shell=shl + ["Roll Hoop"],
                   parts={**parts, "Left Headlight Bezel": "Headlights", "Right Headlight Bezel": "Headlights",
                          "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights"})
    return old_finish(m)


def bricklin_sv1():
    """1974 Bricklin SV-1: the "safety vehicle" from New Brunswick: an acrylic-and-fiberglass wedge with power
    gull-wing doors, big energy-absorbing bumpers, pop-up headlamps, a built-in roll cage, louvers behind the side
    glass. Factory "safety" colors: orange, green, red, white, suntan."""
    L, W = 288, 109
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 52, G + 79
    m, g, d, shl, parts, prof = sedan(
        "1974 Bricklin SV-1", L=L, W=W, axf=88, axr=-68, R=20, tw=15, ys=ys, yb=yb, yr=yr, xa=24, xrf=-8,
        xrr=-50, xc=-104, bx=-40, four_doors=False, rwd=True, eng_dx=-20, cab_x=-24, crown=4, hood_rise=2.0,
        seat_z=23, seat_dy=11, exhaust_z=24, eng_scale=0.52, body_line=None,
        belt_rise=4, nose_drop=9, hood_curve=1.2, tail_drop=2, nose_r=6, nose_flat=0.8, tail_r=6, tail_flat=0.8,
        lean=2.4, glass=dict(tumble=10, roof_arc=0.8, ws_bow=0.04, rw_bow=0.02, inset=4, c_thick=12, roof_crown=4,
                             roof_fall=4))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # pop-up lamps shut on the nose, a black slot grille, the big black safety bumpers
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = hw - 18
        x = prof.end_x(zl)[0] - 14
        fit = surface_tilt(m, ["Hood", "Front End"], x, sz * zl, 14, 18)
        y, (rx, _, rz) = fit if fit else (prof.top(x), (0, 0, -6))
        m.add(f"{side} Headlight", "Box", (x, y - 0.2, sz * zl), (14, 1.0, 18), paint=True, rot=(rx, 0, rz),
              edge=0.35, steps=1, smooth=True)
        m.add(f"{side} Headlight Seam", "Box", (x, y - 0.38, sz * zl), (15, 1.0, 19), color=BLACK, rot=(rx, 0, rz),
              part="Headlights")
    slot = slot_grille(m, prof, 26, ys + 14, ys + 22, n=9, color=BLACK)
    front(m, prof, "Grille Badge Bar", -5, 5, yt - 4, yt - 2, proud=0.8, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 12, depth=8, wrap=14, rnd=0.5, out=4.0,
                 color=(0.10, 0.10, 0.11))
    round_lamp(m, prof, "Turn Signal", hw - 14, ys + 5, 4, color=AMBER, finish=LIGHT, proud=8.2)
    # louvers behind the side glass, the gull-wing hinge on the roof
    vents = side_slots(m, prof, "Quarter Louver", -60, yb + 2, yb + 12, n=4, pitch=4, width=2.2, slant=-20)
    m.add("Gullwing Hinge", "Box", ((g["roof"][0] + g["roof"][1]) / 2, g["roof"][2] + 0.4, 0),
          (abs(g["roof"][1] - g["roof"][0]) * 0.7, 0.8, 4), color=(0.12, 0.12, 0.13))
    # the tail: wide lamp band, big black bumper
    back(m, prof, "Tail Light", 6, hw - 8, ytr - 12, ytr - 4, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 12, front=False, depth=8, wrap=14, rnd=0.5, out=4.0,
                 color=(0.10, 0.10, 0.11))
    g.update(spoiler=None)
    m = finish_car(m, g, d, shell=shl + ["Gullwing Hinge"] + vents,
                   parts={**parts, **slot, "Left Turn Signal": "Front Bumper", "Right Turn Signal": "Front Bumper"})
    return m


def plymouth_superbird():
    """1970 Plymouth Superbird: the NASCAR homologation special built on the Road Runner. A long pointed nose cone
    with pop-up lamps and the chin spoiler, the fender-top scoops, the filled-in flush rear window, and the huge rear
    wing standing on two tall swept uprights. Bright factory colors (Vitamin C orange, Lemon Twist, Petty Blue)."""
    L, W = 356, 124
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 56, G + 88
    m, g, d, shl, parts, prof = sedan(
        "1970 Plymouth Superbird", L=L, W=W, axf=88, axr=-101, R=21, tw=16, ys=ys, yb=yb, yr=yr, xa=26, xrf=-8,
        xrr=-62, xc=-104, bx=-40, four_doors=False, rwd=True, eng_dx=-22, cab_x=-26, crown=5, hood_rise=2.2,
        seat_z=25, seat_dy=12, exhaust_z=26, eng_scale=0.58, body_line=(yb - 8, yb - 6), side_pipes=True,
        belt_rise=2, nose_drop=22, hood_curve=1.3, tail_drop=2, nose_r=24, nose_flat=0.2, tail_r=6, tail_flat=0.8,
        lean=2.6, glass=dict(tumble=10, roof_arc=1.0, ws_bow=0.06, rw_bow=0.02, inset=4, c_thick=12, roof_crown=5,
                             roof_fall=3))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the nose cone: pop-up lamp doors shut on its shoulders, the low air slot under it, the chin spoiler
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = hw - 22
        x = prof.end_x(zl)[0] - 22
        fit = surface_tilt(m, ["Hood", "Front End"], x, sz * zl, 16, 15)
        y, (rx, _, rz) = fit if fit else (prof.top(x), (0, 0, -10))
        m.add(f"{side} Headlight", "Box", (x, y - 0.2, sz * zl), (16, 1.0, 15), paint=True, rot=(rx, 0, rz),
              edge=0.35, steps=1, smooth=True)
        m.add(f"{side} Headlight Seam", "Box", (x, y - 0.38, sz * zl), (17, 1.0, 16), color=BLACK, rot=(rx, 0, rz),
              part="Headlights")
        # the scoops on the front fender tops
        xs_ = 50
        yf = surface_y(m, ["Left Front Fender" if sz > 0 else "Right Front Fender", "Hood"], xs_, sz * (hw - 10))
        yf = yf if yf is not None else prof.top(xs_)
        m.add(f"{side} Fender Scoop", "Box", (xs_, yf + 1.6, sz * (hw - 10)), (18, 3.2, 8), paint=True,
              part=f"{side} Front Fender", edge=1.2, steps=2, smooth=True)
        m.add(f"{side} Fender Scoop Mouth", "Box", (xs_ - 9.2, yf + 1.6, sz * (hw - 10)), (0.6, 2.2, 6),
              color=BLACK, part=f"{side} Front Fender")
    front(m, prof, "Grille", -24, 24, ys + 2, ys + 8, proud=0.8, depth=2.0, pair=False, color=(0.06, 0.06, 0.06),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -6, 6, ys + 10, ys + 12, proud=1.0, depth=1.0, pair=False, color=BLACK,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 1, depth=6, wrap=20, rnd=0.4, out=3.0, color=BLACK)
    round_lamp(m, prof, "Turn Signal", hw - 26, ys + 5, 4, color=AMBER, finish=LIGHT)
    # the wing: two tall swept uprights on the rear quarters, the wide wing across between them
    xw = xr + 22
    for side, sz in (("Left", 1), ("Right", -1)):
        yq = surface_y(m, ["Trunk Lid", "Rear End", f"{side} Rear Quarter Panel"], xw, sz * (hw - 8))
        yq = yq if yq is not None else prof.top(xw)
        m.add(f"{side} Wing Upright", "Box", (xw - 4, yq + 13, sz * (hw - 8)), (26, 26, 2.2), paint=True,
              rot=(0, 0, -14), part="Rear Wing", edge=0.8, steps=1, smooth=True)
    yq0 = prof.top(xw)
    m.add("Rear Wing", "Box", (xw - 10, yq0 + 27, 0), (16, 2.4, 2 * hw - 12), paint=True, rot=(0, 0, -4),
          edge=1.0, steps=2, smooth=True)
    # the tail: the lamp band, the slim chrome bumper
    back(m, prof, "Tail Light", 6, hw - 8, ytr - 10, ytr - 4, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys + 4, ys + 9, front=False, depth=3, wrap=12, rnd=0.6, out=2.5,
                 color=CHROME)
    g.update(spoiler=None, classic=True)
    m = finish_car(m, g, d, shell=shl,
                   parts={**parts, "Left Turn Signal": "Headlights", "Right Turn Signal": "Headlights",
                          "Left Wing Upright": "Rear Wing", "Right Wing Upright": "Rear Wing"})
    return old_finish(m)


def chrysler_turbine():
    """1963 Chrysler Turbine Car: the gas-turbine-engined hardtop, 55 built by Ghia and lent to families to try.
    Turbine Bronze paint with a black vinyl roof, the jet theme everywhere: a wide grille with a turbine-wheel center,
    big round lamps in pods, turbine-blade wheel covers, jet-exhaust tail lamp nacelles at the back, a long flat deck
    with sharp fins."""
    L, W = 320, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 16, G + 56, G + 87
    m, g, d, shl, parts, prof = sedan(
        "1963 Chrysler Turbine", L=L, W=W, axf=96, axr=-82, R=20, tw=15, ys=ys, yb=yb, yr=yr, xa=34, xrf=4,
        xrr=-56, xc=-82, bx=-30, four_doors=False, rwd=True, eng_dx=-20, cab_x=-20, crown=4, hood_rise=2.0,
        seat_z=25, seat_dy=12, exhaust_z=26, eng_scale=0.62, body_line=(yb - 3, yb - 3),
        belt_rise=2, nose_drop=6, hood_curve=1.2, tail_drop=0, nose_r=10, nose_flat=0.6, tail_r=8, tail_flat=0.75,
        lean=2.4, glass=dict(tumble=9, roof_arc=0.8, ws_bow=0.12, rw_bow=0.06, inset=4, c_thick=10, roof_crown=4,
                             roof_color=BLACK))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the wide grille with the turbine wheel in the middle, the lamp pods either side
    front(m, prof, "Grille", -(hw - 26), hw - 26, ys + 10, yt - 6, proud=0.8, depth=2.0, pair=False,
          color=(0.10, 0.10, 0.10), finish=GRILLE)
    round_lamp(m, prof, "Grille Badge Bar", 0, (ys + yt) / 2 + 2, 10, proud=1.8, depth=1.2, pair=False,
               color=CHROME, finish=0, part="Grille")
    front(m, prof, "Headlight Pod", hw - 24, hw - 4, ys + 10, yt - 3, proud=1.0, depth=1.4, color=CHROME,
          part="Headlights")
    round_lamp(m, prof, "Headlight", hw - 14, (ys + yt) / 2 + 3, 12, proud=1.8, depth=1.6)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 7, depth=4, wrap=14, rnd=0.6, out=2.5, color=CHROME)
    round_lamp(m, prof, "Turn Signal", hw - 14, ys + 3, 4, color=AMBER, finish=LIGHT, proud=3)
    # the tail: jet-nozzle lamp nacelles, the sharp fins along the deck
    for side, sz in (("Left", 1), ("Right", -1)):
        x0, _ = prof.end_x(hw - 14, front=False)
        m.add(f"{side} Tail Nacelle", "Round", (x0 - 2, ytr - 9, sz * (hw - 14)), (14, 6, 14), color=CHROME,
              rot=(0, 0, 90), part="Tail Lights")
        m.add(f"{side} Tail Light", "Round", (x0 - 5.2, ytr - 9, sz * (hw - 14)), (10, 1.0, 10), color=RED,
              finish=LIGHT, rot=(0, 0, 90))
        zf = prof.side_z(yb) - 3
        m.add(f"{side} Tail Fin", "Box", (xr + 40, yb + 1.4, sz * zf), (70, 2.8, 2.4), paint=True,
              part=f"{side} Rear Quarter Panel", edge=0.8, steps=1, smooth=True)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 7, front=False, depth=4, wrap=14, rnd=0.6, out=2.5,
                 color=CHROME)
    # turbine-blade wheel covers
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        p = piece(m, w)
        x, y, z = p["pos"]
        sz = 1 if z > 0 else -1
        m.add(f"{w} Turbine Cover", "Round", (x, y, z + sz * (p["size"][2] / 2 + 0.2)), (2 * 20 * 0.66, 0.8,
              2 * 20 * 0.66), color=CHROME, rot=(90, 0, 0), part=w, region=GEAR)
        for k in range(8):
            a = 2 * math.pi * k / 8
            m.add(f"{w} Turbine Blade {k + 1}", "Box", (x + 6 * math.cos(a), y + 6 * math.sin(a),
                  z + sz * (p["size"][2] / 2 + 0.8)), (7, 1.6, 0.6), color=(0.25, 0.25, 0.27),
                  rot=(0, 0, math.degrees(a) + 30), part=w, region=GEAR)
    g.update(spoiler=None, classic=True)
    m = finish_car(m, g, d, shell=shl,
                   parts={**parts, "Left Turn Signal": "Front Bumper", "Right Turn Signal": "Front Bumper",
                          "Left Headlight Pod": "Headlights", "Right Headlight Pod": "Headlights"})
    return old_finish(m)


def chrysler_airflow():
    """1934 Chrysler Airflow: the first streamlined American production car, a famous flop that changed everything
    after it. A rounded "waterfall" nose with the grille bars falling over it, the headlamps flush in the nose's
    sides, a split V windshield, the long rounded fastback roof falling to a tail with the spare inside, chrome speed
    lines along the hood sides."""
    L, W = 318, 118
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 70, G + 110
    m, g, d, shl, parts, prof = sedan(
        "1934 Chrysler Airflow", L=L, W=W, axf=104, axr=-96, R=24, tw=13, ys=ys, yb=yb, yr=yr, xa=50, xrf=24,
        xrr=-50, xc=-130, bx=-14, four_doors=True, rwd=True, eng_dx=-8, cab_x=-14, crown=9, hood_rise=1.8,
        seat_z=26, seat_dy=18, exhaust_z=28, eng_scale=0.7, body_line=None,
        belt_rise=3, nose_drop=20, hood_curve=2.0, tail_drop=30, nose_r=30, nose_flat=0.35, tail_r=30,
        tail_flat=0.4, lean=2.6, round_ends=True,
        glass=dict(tumble=10, roof_arc=2.4, ws_bow=0.18, rw_bow=0.10, inset=4, c_thick=18, roof_crown=8,
                   roof_fall=16))
    m.engine = "six_oldcar"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the waterfall grille: chrome bars falling over the round nose
    front(m, prof, "Grille", -20, 20, ys + 12, yt - 4, proud=0.6, depth=2.0, pair=False, color=(0.08, 0.08, 0.08),
          finish=GRILLE)
    for k in range(9):
        zz = -16 + 4 * k
        front(m, prof, f"Grille Bar {k + 1}", zz - 0.7, zz + 0.7, ys + 12, yt - 2, proud=1.6, depth=1.0,
              pair=False, color=CHROME, part="Grille")
    front(m, prof, "Grille Badge Bar", -6, 6, yt - 2, yt + 0.5, proud=1.2, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    # the headlamps flush in the sides of the nose, chrome speed lines on the hood sides
    round_lamp(m, prof, "Headlight", hw - 22, yt - 12, 11, proud=0.8, depth=1.6)
    for k in range(3):
        y = yb - 6 - 4 * k
        zs = prof.side_z(y)
        m.pair(f"Speed Line {k + 1}", "Box", 64, 120 - 8 * k, y - 0.6, y + 0.6, zs - 0.3, zs + 0.6, color=CHROME,
               part="Hood")
    # the split V windshield's center bar
    m.add("Windshield Divider", "Box", (40, yb + 18, 0), (2.4, 34, 2.0), color=CHROME, rot=(0, 0, -36),
          part="Windshield")
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 4, depth=4, wrap=12, rnd=0.6, out=4.0, color=CHROME)
    back(m, prof, "Tail Light", hw - 26, hw - 18, ytr - 20, ytr - 12, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 4, front=False, depth=4, wrap=12, rnd=0.6, out=4.0,
                 color=CHROME)
    g.update(spoiler=None, classic=True, solid_axle=True)
    m = finish_car(m, g, d, shell=shl, parts=parts)
    return old_finish(m)


def cord_810():
    """1936 Cord 810: Gordon Buehrig's "coffin nose" front-wheel-drive sedan with no running boards. A long hood
    wrapped by horizontal louvers all the way round its nose, the headlamps hidden in the pontoon fenders (cranked
    up by hand), chrome exhaust pipes coming out of the hood sides, a low body, plain hubcaps."""
    L, W = 317, 115
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 20, G + 60, G + 94
    m, g, d, shl, parts, prof = sedan(
        "1936 Cord 810", L=L, W=W, axf=104, axr=-99, R=23, tw=13, ys=ys, yb=yb, yr=yr, xa=34, xrf=10,
        xrr=-60, xc=-122, bx=-16, four_doors=True, rwd=False, eng_dx=-12, cab_x=-20, crown=6, hood_rise=1.8,
        seat_z=26, seat_dy=14, exhaust_z=26, eng_scale=0.56, body_line=None,
        belt_rise=2, nose_drop=6, hood_curve=1.4, tail_drop=22, nose_r=18, nose_flat=0.55, tail_r=28,
        tail_flat=0.45, lean=2.2, round_ends=True,
        glass=dict(tumble=9, roof_arc=2.0, ws_bow=0.10, rw_bow=0.08, inset=4, c_thick=16, roof_crown=6,
                   roof_fall=10))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the coffin nose: horizontal louvers wrapping round the front and down both hood sides
    for k in range(7):
        y = ys + 12 + 4.2 * k
        if y > yt - 4:
            break
        front(m, prof, f"Grille Bar {k + 1}", -(hw - 20), hw - 20, y - 0.8, y + 0.8, proud=1.2, depth=1.0,
              pair=False, color=CHROME, part="Grille")
        zs = prof.side_z(y)
        m.pair(f"Hood Louver {k + 1}", "Box", 80, 128, y - 0.8, y + 0.8, zs - 0.3, zs + 0.7, color=CHROME,
               part="Hood")
    front(m, prof, "Grille", -(hw - 20), hw - 20, ys + 10, yt - 4, proud=0.5, depth=2.0, pair=False,
          color=(0.08, 0.08, 0.08), finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -5, 5, yt - 2, yt + 0.4, proud=1.0, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    # hidden headlamps: the shut covers on the fender crowns; the supercharger's chrome pipes out of the hood sides
    for side, sz in (("Left", 1), ("Right", -1)):
        zl = hw - 10
        x = 118
        y = surface_y(m, [f"{side} Front Fender", "Front End", "Hood"], x, sz * zl)
        y = y if y is not None else prof.top(x)
        m.add(f"{side} Headlight", "Round", (x, y + 0.2, sz * zl), (12, 1.0, 12), color=CHROME, rot=(0, 0, -20))
        zs = prof.side_z(yb - 14)
        for k in range(2):
            m.add(f"{side} Side Pipe {k + 1}", "Round", (66 + 4 * k, yb - 18, sz * (zs + 2)), (3, 22, 3),
                  color=CHROME, rot=(0, 0, 50), part="Muffler")
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 4, depth=4, wrap=10, rnd=0.6, out=4.0, color=CHROME)
    back(m, prof, "Tail Light", hw - 26, hw - 18, ytr - 18, ytr - 12, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 4, front=False, depth=4, wrap=10, rnd=0.6, out=4.0,
                 color=CHROME)
    g.update(spoiler=None, classic=True)
    m = finish_car(m, g, d, shell=shl, parts=parts)
    return old_finish(m)


def crosley_hotshot():
    """1949 Crosley Hotshot: the tiny American sports roadster that won the first Sebring race. No doors, the sides
    scooped low, a flat oval-mouthed nose with the headlamps standing on top of the fenders in pods, a little fold-flat
    windshield, the spare on the flat tail, disc brakes (the first on an American car), a 26 hp four."""
    m = Model("1949 Crosley Hotshot")
    m.engine = "four_small"
    L, W = 236, 90
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 70, -68, 19, 9
    ys, yb = G + 18, G + 50
    xa = 24
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xr + 2, nose_drop=2, nose_r=10, nose_flat=0.6,
                   tail_r=12, tail_flat=0.55, lean=1.0, hood_curve=1.2)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Tub", prof=prof,
                   lips=True, rocker=False, nose_tuck=2, tail_tuck=2, end_rnd=0.3, doors=[])
    s_ = tw + 4
    m.wheels(axf, axr, z, 2 * R, tw, hub=(0.80, 0.80, 0.82))
    drop_names(m, ["Tub"])
    x_back = axr + R + ARCH
    shell(m, "Tub", [(x, ys, prof.top(x) - 0.6, hw - s_, hw - s_, 0.0) for x in prof.xs(xr + 3, x_back, 20)],
          paint=True, smooth=False)
    m.span("Cabin Floor", "Box", x_back, xa, ys, ys + 4, -(hw - s_), hw - s_, color=(0.14, 0.12, 0.10))
    x0, x1 = x_back, axf - R - ARCH
    dip = lambda x: yb - 14 * max(0.0, min(1.0, (x - (x0 + 4)) / 10, ((x1 - 6) - x) / 12))
    side_panel(m, "Tub Side", x0, x1, prof, depth=s_, top=dip, paint=True, c=2.5)
    lid_shell(m, "Hood", prof, xa, xf - 2, rise=1.8, crown=2.0, inset=3, end_drop=0.6)
    yt = prof.top(xf)
    # the oval mouth with its single chrome bar, the headlamp pods on the fender tops
    front(m, prof, "Grille", -16, 16, ys + 6, yt - 10, proud=0.6, depth=2.0, pair=False, color=(0.07, 0.07, 0.07),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -16, 16, (ys + yt) / 2 - 3, (ys + yt) / 2 - 1.6, proud=1.4, depth=1.0,
          pair=False, color=CHROME, part="Grille")
    for side, sz in (("Left", 1), ("Right", -1)):
        xl, zl = axf + 8, sz * (hw - 10)
        yl = prof.top(xl) + 5
        m.add(f"{side} Headlight Pod", "Ball", (xl - 3, yl, zl), (12, 10, 10), paint=True, part="Headlights")
        m.add(f"{side} Headlight", "Round", (xl + 2.6, yl, zl), (7.6, 1.0, 7.6), color=WHITE, finish=LIGHT,
              rot=(0, 0, 90))
        m.add(f"{side} Headlight Ring", "Round", (xl + 2.4, yl, zl), (8.8, 1.0, 8.8), color=CHROME, rot=(0, 0, 90),
              part="Headlights")
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    m.lib_bolts["Headlights"] = [[axf + 8 - 7.6, prof.top(axf + 8) + 5, sz * (hw - 10) + dz] for sz in (1, -1)
                                 for dz in (-2, 2)]
    upright_windshield(m, xa - 1, yb + 1, yb + 16, hw - 10, frame=CHROME, lean=10, split=False, post_w=1.6)
    m.span("Front Bumper", "Box", xf - 1, xf + 3, ys - 2, ys + 2, -(hw - 4), hw - 4, color=CHROME, edge=0.8,
           steps=1, smooth=True)
    m.span("Rear Bumper", "Box", xr - 3, xr + 1, ys - 2, ys + 2, -(hw - 4), hw - 4, color=CHROME, edge=0.8,
           steps=1, smooth=True)
    back(m, prof, "Tail Light", hw - 18, hw - 12, yb - 14, yb - 8, proud=0.8, n=1, color=RED, finish=LIGHT)
    spare_on_back(m, xr + 22, prof.top(xr + 22) + 3, 17, wire=False)
    for p in m.pieces:   # the spare lies flat on the tail
        if p.get("part") == "Spare Tire":
            p["rot"] = [90, 0, 0]
            p["pos"][1] = prof.top(xr + 22) + 3
            p["pos"][0] = xr + 22
    s = engine_scale(ys, yb)
    d = m.drivetrain(axf - 12, ys + 2, axr, 18, -14, ys + 8, 16, rwd=True, scale=s * 0.8, x_tail=xr)
    shl = ["Tub", "Front End", "Rear End", "Left Tub Side", "Right Tub Side", "Cabin Floor"]
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=None, own_rack=True, classic=True, spoiler=None, solid_axle=True,
             dice=(xa - 4, yb + 14), cb=(xr + 10, prof.top(xr + 10), -(hw - 10)), side_pipes=False, doors=[],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    m = finish_car(m, g, d, shell=shl, parts={})
    return old_finish(m)


def amphicar_770():
    """1961 Amphicar 770: the German car that swims ("7 knots on water, 70 mph on land"). A sealed bathtub hull with
    a pointed bow nose, upright round headlamps, doors with seals and an extra latch, little tail fins, the folded
    convertible top, two propellers under the back bumper and the navigation lights on the fins."""
    L, W = 277, 100
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 22, G + 62, G + 92
    m, g, d, shl, parts, prof = sedan(
        "1961 Amphicar 770", L=L, W=W, axf=72, axr=-62, R=20, tw=12, ys=ys, yb=yb, yr=yr, xa=34, xrf=20,
        xrr=-40, xc=-56, bx=-30, four_doors=False, rwd=True, eng_dx=-10, cab_x=-6, crown=4, hood_rise=1.6,
        seat_z=22, seat_dy=12, exhaust_z=20, eng_scale=0.5, body_line=(yb - 4, yb - 4),
        belt_rise=0, nose_drop=8, hood_curve=1.6, tail_drop=2, nose_r=14, nose_flat=0.3, tail_r=8, tail_flat=0.7,
        lean=1.0, glass=dict(tumble=6, roof_arc=0.4, ws_bow=0.06, rw_bow=0.02, inset=3, c_thick=6, roof_crown=2))
    m.engine = "four_small"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    shl = drop_greenhouse(m, shl, windshield=False)
    shl += open_tub(m, prof, dict(hw=hw, s=16), xr_in=prof.xr + 2, xc=-50, xa=34)
    m.add("Folded Top", "Box", (-56, yb + 4, 0), (12, 8, 2 * hw - 12), color=(0.85, 0.85, 0.82), edge=3.0, steps=2,
          smooth=True, part="Convertible Top")
    # upright round lamps on the bow, a plain chrome strip for a grille
    round_lamp(m, prof, "Headlight", hw - 16, yt - 7, 11, proud=1.6, depth=1.6)
    front(m, prof, "Grille", -12, 12, ys + 4, ys + 10, proud=0.6, depth=1.6, pair=False, color=(0.08, 0.08, 0.08),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -10, 10, yt - 4, yt - 2.6, proud=1.0, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys + 4, ys + 8, depth=3, wrap=14, rnd=0.6, out=2.0, color=CHROME)
    round_lamp(m, prof, "Turn Signal", hw - 12, ys + 12, 4, color=AMBER, finish=LIGHT)
    # the little tail fins with the navigation lights, the tail lamps, the twin propellers under the back
    for side, sz in (("Left", 1), ("Right", -1)):
        zf = prof.side_z(yb) - 2
        m.add(f"{side} Tail Fin", "Box", (xr + 26, yb + 3, sz * zf), (44, 6, 1.8), paint=True,
              part=f"{side} Rear Quarter Panel", rot=(0, 0, 4), edge=0.6, steps=1, smooth=True)
        m.add(f"{side} Navigation Light", "Ball", (xr + 8, yb + 5, sz * zf), (3, 3, 3),
              color=(0.10, 0.80, 0.25) if sz < 0 else RED, finish=LIGHT, part=f"{side} Rear Quarter Panel")
        m.add(f"{side} Propeller Hub", "Round", (xr - 2, ys - 6, sz * 22), (4, 4, 4), color=(0.70, 0.55, 0.25),
              rot=(0, 0, 90), part="Propellers", region=GEAR)
        for k in range(3):
            m.add(f"{side} Propeller Blade {k + 1}", "Box", (xr - 2.4, ys - 6, sz * 22), (0.8, 9, 3),
                  color=(0.70, 0.55, 0.25), rot=(120 * k, 0, 0), part="Propellers", region=GEAR)
    back(m, prof, "Tail Light", hw - 18, hw - 10, ytr - 12, ytr - 6, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys + 4, ys + 8, front=False, depth=3, wrap=14, rnd=0.6, out=2.0,
                 color=CHROME)
    leather = (0.82, 0.80, 0.74)
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = list(leather)
    g.update(roof=None, spoiler=None, classic=True, cb=(xr + 20, ytr - 0.3, hw - 12), dice=(30, yb + 18))
    m = finish_car(m, g, d, shell=shl, parts={**parts, "Left Turn Signal": "Front Bumper",
                                               "Right Turn Signal": "Front Bumper"})
    return old_finish(m)


def duesenberg_j():
    """1930 Duesenberg Model J dual-cowl phaeton: the grandest American car ("It's a Duesy"). An enormous long hood
    behind a tall chrome radiator shell with the vertical bars and the flying-bird mascot, huge drum headlamps on a
    bar, sweeping fenders with side-mounted spares in their wells, long running boards, the second cowl and
    windshield for the rear passengers, chrome wire wheels, the top folded."""
    L, W = 340, 92
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 130, -102, 25.0, 9
    track = 98
    ys, yb, yr = G + 38, G + 80, G + 116
    xa, xc = 22, -78
    m, g, d, shl, parts, prof, info = prewar(
        "1930 Duesenberg Model J", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr,
        xa=xa, xrf=20, xrr=-40, xc=xc, doors=[("Door", -14, 18), ("Rear Door", -60, -16)], hood_hw=25, x_rad=138,
        cowl_len=12, eng_dx=-40, cab_x=-20, seat_dy=10, seat_z=20, exhaust_z=18, eng_scale=0.58, rwd=True, crown=4,
        hood_rise=1.0, belt_rise=0, nose_drop=0, tail_drop=12, nose_r=4, nose_flat=0.9, tail_r=24, tail_flat=0.5,
        lean=1.0, round_ends=False, body_line=None, spoiler=None, deck_curve=1.4,
        glass=dict(tumble=0, roof_arc=0.2, ws_bow=0.0, rw_bow=0.0, inset=2, c_thick=4, roof_crown=1))
    m.engine = "v8_classic"
    hw, zw = W / 2, info["zw"]
    shl = drop_greenhouse(m, shl)
    shl += open_tub(m, prof, info, xr_in=info["tub_x0"], xc=xc, xa=xa)
    yt = prof.top(xa)
    upright_windshield(m, xa, yt, yt + 26, hw - 6, frame=CHROME, lean=8, split=True)
    # the dual cowl: a second cowl and windshield in front of the rear seat
    m.span("Rear Cowl", "Box", -24, -16, yt - 2, yt + 4, -(hw - 3), hw - 3, paint=True, edge=1.6, steps=2,
           smooth=True)
    m.add("Rear Windshield", "Box", (-20, yt + 14, 0), (1.0, 18, 2 * hw - 14), color=GLASS, finish=GLASSF,
          part="Rear Cowl")
    m.add("Rear Windshield Frame", "Box", (-20, yt + 23, 0), (1.6, 1.4, 2 * hw - 12), color=CHROME, part="Rear Cowl")
    m.add("Folded Top", "Box", (xc - 4, yb + 4, 0), (12, 8, 2 * hw - 10), color=CANVAS, edge=3.0, steps=2,
          smooth=True, part="Convertible Top")
    leather = (0.42, 0.12, 0.10)
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = list(leather)
    shl += ladder_frame(m, axr - 24, info["x_rad"] + 2, ys, hw - 14)
    xn = radiator_shell(m, info, ys=ys, top_rise=6, color=CHROME, depth=7, peak=2.0, bars=13, bar_color=CHROME)
    m.add("Radiator Mascot", "Box", (xn - 2, info["yh"] + 10, 0), (8, 3, 1.4), color=CHROME, rot=(0, 0, 20),
          part="Grille")
    yrb = G + 30
    x_rb0, x_rb1 = axr + R + 6, axf - R - 30
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=20,
                          inset=10,
                          front=dict(a0=18, a1=150, x_front=axf + R + 18, y_front=G + R + 6),
                          rear=dict(a0=40, a1=172, x_back=axr - R - 12, y_back=G + R - 2), thick=1.6, crown=3.0)
    shl += lamp_bar_lamps(m, info, x=xn + 6, y=G + 74, z=zw - 18, dia=17, bar_y=G + 58, color=CHROME, rim=CHROME,
                          bar_color=CHROME)
    stalk_lamp(m, "Left Tail Light", xr + 20, G + 50, zw - 2, 6, color=CHROME, rim=CHROME, part="Tail Lights",
               lens=RED, back=True, stalk_to=G + 40)
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        spoke_wheel(m, w, spokes=40, wood=False, color=CHROME)
    # side-mounted spares in the front fender wells, with chrome covers
    for side, sz in (("Left", 1), ("Right", -1)):
        xs_ = axf - R - 26
        m.add("Spare Tire" if sz > 0 else f"{side} Sidemount", "Wheel", (xs_, yrb + R + 2, sz * (zw + 6)), (2 * R - 2, 2 * R - 2, 7),
              color=CHROME, region=GEAR, spokes=36, part="Spare Tire" if sz > 0 else "Right Sidemount")
        m.add(f"{side} Sidemount Cover", "Round", (xs_, yrb + R + 2, sz * (zw + 10)), (2 * R * 0.45, 1.2,
              2 * R * 0.45), color=CHROME, rot=(90, 0, 0), region=GEAR,
              part="Spare Tire" if sz > 0 else "Right Sidemount")
        # the SJ's chrome exhaust pipes out of the hood side
        zs = info["hood_hw"] + 0.8
        for k in range(4):
            m.add(f"{side} Hood Pipe {k + 1}", "Round", (info["x_rad"] - 30 - 6 * k, ys + 24, sz * zs),
                  (3, 26, 3), color=CHROME, rot=(0, 0, 40), part="Muffler")
    for where, x in (("Front", xf - 3), ("Rear", xr + 3)):
        m.span(f"{where} Bumper", "Box", x - 1.5, x + 1.5, G + 30, G + 34, -(zw + 4), zw + 4, color=CHROME,
               edge=1.0, steps=1, smooth=True)
        m.add(f"{where} Bumper Lower Bar", "Box", (x, G + 26, 0), (3, 2.5, 2 * zw + 4), color=CHROME,
              part=f"{where} Bumper")
    g.update(roof=None, classic=True, spoiler=None, prewar=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(xr + 30, prof.top(xr + 30) - 0.3, hw - 12), dice=(xa - 5, yt + 24))
    return old_finish(finish_car(m, g, d, shell=shl + ["Rear Cowl"], parts=parts))


def auburn_boattail():
    """1935 Auburn 851 Boattail Speedster: the supercharged two-seater, each one guaranteed past 100 mph. A long
    hood with the tall narrow grille, four chrome exhaust pipes sweeping out of each hood side, pontoon fenders with
    no running boards, a raked V windshield, a short cockpit and the long pointed boat tail behind it."""
    L, W = 312, 86
    xf, xr = L / 2, -L / 2
    axf, axr, R, tw = 106, -94, 23.0, 9
    track = 92
    ys, yb, yr = G + 32, G + 70, G + 100
    xa, xc = 8, -44
    m, g, d, shl, parts, prof, info = prewar(
        "1935 Auburn Boattail Speedster", L=L, W=W, track=track, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr,
        xa=xa, xrf=4, xrr=-20, xc=xc, doors=[("Door", -40, 4)], hood_hw=23, x_rad=128, cowl_len=10, eng_dx=-36,
        cab_x=-28, seat_dy=8, seat_z=16, exhaust_z=16, eng_scale=0.5, rwd=True, crown=4, hood_rise=1.0,
        belt_rise=0, nose_drop=0, tail_drop=26, nose_r=4, nose_flat=0.9, tail_r=30, tail_flat=0.3, lean=1.6,
        round_ends=True, body_line=None, spoiler=None, deck_curve=1.2,
        glass=dict(tumble=0, roof_arc=0.2, ws_bow=0.0, rw_bow=0.0, inset=2, c_thick=4, roof_crown=1))
    m.engine = "v8_classic"
    hw, zw = W / 2, info["zw"]
    shl = drop_greenhouse(m, shl)
    shl += open_tub(m, prof, info, xr_in=info["tub_x0"], xc=xc, xa=xa)
    yt = prof.top(xa)
    upright_windshield(m, xa, yt, yt + 16, hw - 8, frame=CHROME, lean=24, split=True)
    m.add("Boattail Spine", "Box", (xr + 60, prof.top(xr + 60) + 0.6, 0), (110, 1.4, 2.0), color=CHROME,
          rot=(0, 0, 8), part="Trunk Lid")
    leather = (0.55, 0.44, 0.30)
    for p in m.pieces:
        if p["name"] in ("Left Seat", "Right Seat", "Left Seat Back", "Right Seat Back"):
            p["color"] = list(leather)
    shl += ladder_frame(m, axr - 24, info["x_rad"] + 2, ys, hw - 14)
    xn = radiator_shell(m, info, ys=ys, top_rise=2, color=CHROME, depth=6, peak=4.0, bars=11, bar_color=CHROME,
                        width_add=0.0)
    yrb = G + 26
    x_rb0, x_rb1 = axr + R + 6, axf - R - 20
    shl += fenders_boards(m, info, axf=axf, axr=axr, R=R, ys=ys, yrb=yrb, x_rb0=x_rb0, x_rb1=x_rb1, width=18,
                          inset=10,
                          front=dict(a0=14, a1=160, x_front=axf + R + 16, y_front=G + R + 2),
                          rear=dict(a0=30, a1=168, x_back=axr - R - 10, y_back=G + R - 4), thick=1.6, crown=3.0)
    shl += lamp_bar_lamps(m, info, x=xn + 4, y=G + 62, z=zw - 14, dia=13, bar_y=G + 50, color=CHROME, rim=CHROME,
                          bar_color=CHROME)
    stalk_lamp(m, "Left Tail Light", xr + 30, G + 46, zw - 6, 5, color=CHROME, rim=CHROME, part="Tail Lights",
               lens=RED, back=True, stalk_to=G + 38)
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"):
        spoke_wheel(m, w, spokes=36, wood=False, color=CHROME)
    for side, sz in (("Left", 1), ("Right", -1)):
        zs = info["hood_hw"] + 0.8
        for k in range(4):
            pts = [[info["x_rad"] - 40 - 7 * k, ys + 26, sz * zs], [info["x_rad"] - 48 - 7 * k, ys + 12,
                    sz * (zs + 4)], [info["x_rad"] - 58 - 7 * k, ys - 4, sz * (zs + 6)]]
            c = [(min(q[i] for q in pts) + max(q[i] for q in pts)) / 2 for i in range(3)]
            size = [max(1.6, max(q[i] for q in pts) - min(q[i] for q in pts) + 1.6) for i in range(3)]
            m.add(f"{side} Hood Pipe {k + 1}", "Tube", tuple(c), tuple(size), color=CHROME, part="Muffler",
                  path=[[round(q[i] - c[i], 2) for i in range(3)] for q in pts], thick=1.6, smooth=True)
    for where, x in (("Front", xf - 3), ("Rear", xr + 30)):
        m.span(f"{where} Bumper", "Box", x - 1.5, x + 1.5, G + 26, G + 29, -(zw - 4), zw - 4, color=CHROME,
               edge=1.0, steps=1, smooth=True)
    g.update(roof=None, classic=True, spoiler=None, prewar=True,
             bolted_panels=["Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"],
             cb=(xr + 50, prof.top(xr + 50) - 0.3, hw - 14), dice=(xa - 5, yt + 14))
    return old_finish(finish_car(m, g, d, shell=shl, parts=parts))


def _center_wheels(m, where, z_half, tw_new, prof, ax, R, tw, s_):
    """Three-wheelers: the pair of wheels at one end moved together in the middle so they read as one wide wheel,
    and that end's arch cut-outs replaced by plain side panels."""
    for p in m.pieces:
        if p["name"] in (f"Left {where} Wheel", f"Right {where} Wheel"):
            p["pos"][2] = z_half if p["pos"][2] > 0 else -z_half
            p["size"][2] = tw_new
    panel = "Front Fender" if where == "Front" else "Rear Quarter Panel"
    drop_names(m, [f"{sd} {where} Wheel {k}" for sd in ("Left", "Right") for k in ("Liner", "Well", "Lip")] +
               [f"Left {panel}", f"Right {panel}"])
    a0, a1 = ax - R - ARCH, ax + R + ARCH
    side_panel(m, panel, a0, a1, prof, depth=s_, paint=True)


def davis_divan():
    """1948 Davis Divan: Gary Davis's three-wheeled aluminum four-seater ("the car of the future", about 13 built
    before the company folded and its maker went to jail). A long smooth rounded body on one front wheel hidden in a
    pointed nose, the headlamps faired into the nose, a lift-off hard top, no doors' worth of chrome, skirted rear
    wheels."""
    L, W = 294, 112
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 16, G + 54, G + 88
    axf, axr, R, tw = 92, -84, 19, 12
    m, g, d, shl, parts, prof = sedan(
        "1948 Davis Divan", L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=30, xrf=8,
        xrr=-48, xc=-92, bx=-30, four_doors=False, rwd=True, eng_dx=-14, cab_x=-20, crown=6, hood_rise=1.6,
        seat_z=24, seat_dy=12, exhaust_z=22, eng_scale=0.55, body_line=None,
        belt_rise=2, nose_drop=12, hood_curve=1.6, tail_drop=10, nose_r=46, nose_flat=0.12, tail_r=26,
        tail_flat=0.45, lean=2.4, round_ends=True,
        glass=dict(tumble=10, roof_arc=1.4, ws_bow=0.12, rw_bow=0.10, inset=4, c_thick=14, roof_crown=6))
    m.engine = "four_small"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    _center_wheels(m, "Front", 3.2, 6.2, prof, axf, R, tw, tw + 4)
    shl = [n for n in shl if n not in ("Left Front Fender", "Right Front Fender")]
    round_lamp(m, prof, "Headlight", 16, yt - 8, 10, proud=0.8, depth=1.6)
    front(m, prof, "Grille", -10, 10, ys + 6, ys + 14, proud=0.6, depth=1.6, pair=False, color=(0.08, 0.08, 0.08),
          finish=GRILLE)
    front(m, prof, "Grille Badge Bar", -8, 8, ys + 16, ys + 17.4, proud=1.0, depth=1.0, pair=False, color=CHROME,
          part="Grille")
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 3, depth=3, wrap=16, rnd=0.6, out=2.0, color=CHROME)
    back(m, prof, "Tail Light", hw - 24, hw - 16, ytr - 12, ytr - 6, proud=1.0, depth=1.2, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 3, front=False, depth=3, wrap=16, rnd=0.6, out=2.0,
                 color=CHROME)
    zs = prof.side_z(ys + 20)
    m.pair("Side Trim", "Box", axr + R + 6, axf - R - 30, ys + 19, ys + 21, zs - 0.3, zs + 0.8, color=CHROME)
    g.update(spoiler=None, classic=True, bolted_panels=[])
    m = finish_car(m, g, d, shell=shl + ["Left Side Trim", "Right Side Trim", "Left Front Fender",
                                         "Right Front Fender"], parts=parts)
    return old_finish(m)


def messerschmitt_kr200():
    """Messerschmitt KR200 (1955-64): the aircraft maker's "Kabinenroller", two seats one behind the other under a
    sideways-hinged bubble canopy, steered by handlebars. A narrow tapering fuselage, two front wheels in little
    fender pods, one rear wheel under the tail, round headlamps on the pods, 10 hp from a single-cylinder two-stroke
    behind the back seat."""
    L, W = 180, 78
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 42, G + 76
    axf, axr, R, tw = 46, -60, 15, 7
    m = Model("Messerschmitt KR200")
    m.engine = "four_small"
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=30, xc=xr + 20, nose_drop=10, hood_curve=1.4, nose_r=18,
                   nose_flat=0.25, tail_r=18, tail_flat=0.2, lean=3.0, tail_drop=8)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, core_name="Body", prof=prof,
                   lips=True, rocker=False, nose_tuck=4, tail_tuck=5, end_rnd=0.5,
                   doors=[("Body Side", axr + R + ARCH, axf - R - ARCH)])
    m.wheels(axf, axr, z + 4, 2 * R, tw, hub=(0.78, 0.78, 0.80))
    _center_wheels(m, "Rear", 2.6, 5.0, prof, axr, R, tw, tw + 4)
    # front fender pods over the wheels standing out of the fuselage
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Fender Pod", "Ball", (axf, G + 2 * R + 2, sz * (z + 4)), (2 * R + 14, 12, tw + 8), paint=True,
              part=f"{side} Front Fender")
        m.add(f"{side} Headlight", "Round", (axf + R + 5, G + 2 * R + 4, sz * (z + 4)), (7, 1.0, 7), color=WHITE,
              finish=LIGHT, rot=(0, 0, 90))
        m.add(f"{side} Headlight Ring", "Round", (axf + R + 4.8, G + 2 * R + 4, sz * (z + 4)), (8.2, 1.0, 8.2),
              color=CHROME, rot=(0, 0, 90), part="Headlights")
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    m.lib_bolts["Headlights"] = [[axf + R + 4, G + 2 * R + 4 + dy, sz * (z + 4)] for sz in (1, -1)
                                 for dy in (-2, 2)]
    # the bubble canopy: a greenhouse of nearly all glass over the two seats
    gh = greenhouse(m, xa=28, xrf=8, xrr=-40, xc=xr + 30, yb=yb, yr=yr, Wc=W - 10, prof=prof, tumble=14,
                    roof_arc=3.0, ws_bow=0.30, rw_bow=0.30, inset=3, roof_crown=10, roof_over=0.6, c_thick=3,
                    roof_color=GLASS, pillar_color=CHROME)
    for p in m.pieces:
        if p["name"] == "Roof":
            p.update(color=list(GLASS), finish=GLASSF, paint=False)
    lid_shell(m, "Hood", prof, xr + 1, xr + 18, rise=1.4, inset=5, crown=2, end_drop=0.6, step=4)
    for k in range(5):
        m.add(f"Engine Louver {k + 1}", "Box", (xr + 6 + 3 * k, prof.top(xr + 6 + 3 * k) + 1.4, 0), (1.6, 1.0, 16),
              color=BLACK, part="Hood")
    m.span("Front Bumper", "Box", xf - 2, xf + 2, ys + 2, ys + 5, -(hw - 12), hw - 12, color=CHROME, edge=0.8,
           steps=1, smooth=True)
    m.span("Rear Bumper", "Box", xr - 2, xr + 2, ys + 2, ys + 5, -(hw - 16), hw - 16, color=CHROME, edge=0.8,
           steps=1, smooth=True)
    back(m, prof, "Tail Light", hw - 18, hw - 12, prof.top(xr) - 8, prof.top(xr) - 3, proud=0.8, n=1, color=RED,
         finish=LIGHT)
    d = m.drivetrain(26, ys + 2, axr, 10, 4, ys + 8, 12, rwd=True, scale=0.36, x_tail=xr)
    eN = axr + 22
    for p in m.pieces:
        if p.get("region") == ENGINE:
            p["pos"][0] += eN - 26
    sc = 0.36
    for p in m.pieces:
        n = p["name"]
        if n == "Driveshaft":
            p["pos"][0], p["size"][1] = (eN - 32 * sc + axr) / 2, max(1.0, eN - 32 * sc - axr)
        elif n == "Muffler":
            p["pos"][0], p["size"][1] = xr + 12, 10
        elif n == "Exhaust Pipe":
            a, b_ = eN - 30 * sc, xr + 17
            p["pos"][0], p["size"][1] = (a + b_) / 2, max(1.0, a - b_)
        elif n == "Tail Pipe":
            p["pos"][0], p["size"][1] = xr + 3, 8
    d.update(e=eN, xm=xr + 12, tail=xr - 2)
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z + 4, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=gh["roof"], dice=(10, gh["under"](4) - 0.6), cb=(xr + 14, prof.top(xr + 14), hw - 14),
             side_pipes=False, classic=True, spoiler=None, solid_axle=True, doors=[],
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    shl = ["Body", "Front End", "Rear End", "Left Body Side", "Right Body Side", "Left Rear Quarter Panel",
           "Right Rear Quarter Panel", "Left A Pillar", "Right A Pillar", "Left C Pillar", "Right C Pillar"]
    m = finish_car(m, g, d, shell=shl, parts={})
    for p in m.pieces:
        if p["name"] in ("Front Front End Panel", "Front Custom Front End Panel"):
            p["pos"] = [xf - 12, yb - 10, 0]
    return old_finish(m)


def dream_car():
    """1950s dream car (made up, after the motor-show concept cars of the jet age): a one-off show car that toured
    the auto shows and vanished. Long and low on hidden wheels, a jet-intake nose ring with a chrome bullet in the
    middle, a clear bubble canopy, tall swept tail fins with jet-exhaust tail lamps between them, chrome spears
    along the sides, fender skirts all round."""
    L, W = 352, 124
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 14, G + 50, G + 80
    m, g, d, shl, parts, prof = sedan(
        "1950s Dream Car", L=L, W=W, axf=108, axr=-96, R=20, tw=14, ys=ys, yb=yb, yr=yr, xa=30, xrf=4,
        xrr=-52, xc=-82, bx=-34, four_doors=False, rwd=True, eng_dx=-18, cab_x=-20, crown=6, hood_rise=1.8,
        seat_z=24, seat_dy=10, exhaust_z=24, eng_scale=0.55, body_line=None,
        belt_rise=0, nose_drop=8, hood_curve=1.6, tail_drop=0, nose_r=40, nose_flat=0.25, tail_r=14,
        tail_flat=0.5, lean=2.8, round_ends=True,
        glass=dict(tumble=16, roof_arc=3.2, ws_bow=0.36, rw_bow=0.30, inset=4, c_thick=3, roof_crown=12,
                   roof_color=GLASS, pillar_color=CHROME))
    m.engine = "v8_classic"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    for p in m.pieces:   # the clear bubble: the roof glass too
        if p["name"] == "Roof":
            p.update(color=list(GLASS), finish=GLASSF, paint=False)
    # the jet-intake nose: a chrome ring with the bullet in the middle, lamps in pods either side
    round_lamp(m, prof, "Grille", 0, (ys + yt) / 2, 30, proud=0.6, depth=2.0, pair=False,
               color=(0.06, 0.06, 0.07), finish=GRILLE)
    round_lamp(m, prof, "Grille Ring", 0, (ys + yt) / 2, 34, proud=1.2, depth=1.2, pair=False, color=CHROME,
               finish=0, part="Grille")
    round_lamp(m, prof, "Grille Badge Bar", 0, (ys + yt) / 2, 10, proud=4.0, depth=6.0, pair=False, color=CHROME,
               finish=0, part="Grille")
    round_lamp(m, prof, "Headlight", hw - 18, yt - 6, 10, proud=1.6, depth=1.6)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 3, depth=3, wrap=18, rnd=0.6, out=2.0, color=CHROME)
    # tall swept tail fins, jet-nozzle lamps between them, chrome spears along the sides
    for side, sz in (("Left", 1), ("Right", -1)):
        zf = prof.side_z(yb) - 6
        m.add(f"{side} Tail Fin", "Wedge", (xr + 34, yb + 12, sz * zf), (64, 24, 2.4), paint=True,
              part=f"{side} Rear Quarter Panel")
        x0, _ = prof.end_x(hw - 22, front=False)
        m.add(f"{side} Jet Nozzle", "Round", (x0 - 2, ytr - 8, sz * (hw - 22)), (14, 6, 14), color=CHROME,
              rot=(0, 0, 90), part="Tail Lights")
        m.add(f"{side} Tail Light", "Round", (x0 - 5.2, ytr - 8, sz * (hw - 22)), (10, 1.0, 10), color=RED,
              finish=LIGHT, rot=(0, 0, 90))
        zs = prof.side_z(ys + 22)
        m.add(f"{side} Side Spear", "Wedge", (0, ys + 22, sz * (zs + 0.4)), (200, 4, 1.2), color=CHROME,
              rot=(0, 0, 0))
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 3, front=False, depth=3, wrap=18, rnd=0.6, out=2.0,
                 color=CHROME)
    g.update(spoiler=None, classic=True)
    m = finish_car(m, g, d, shell=shl + ["Left Side Spear", "Right Side Spear"], parts=parts)
    return old_finish(m)


CARS = [("ford_model_t_1915", ford_model_t), ("ford_model_a_1930", ford_model_a), ("ford_model_aa_1930", ford_model_aa),
        ("dodge_power_wagon_1946", dodge_power_wagon),
        ("moonshiner_coupe_1940", moonshiner_coupe), ("willys_mb_1943", willys_mb),
        ("land_rover_series1_1950", land_rover_series1),
        ("divco_milk_truck_1955", divco_milk_truck),
        ("bmw_isetta_1955", bmw_isetta),
        ("delorean_dmc12_1981", delorean_dmc12),
        ("tucker_48_1948", tucker_48),
        ("studebaker_avanti_1963", studebaker_avanti), ("bricklin_sv1_1974", bricklin_sv1),
        ("plymouth_superbird_1970", plymouth_superbird), ("chrysler_turbine_1963", chrysler_turbine),
        ("chrysler_airflow_1934", chrysler_airflow), ("cord_810_1936", cord_810),
        ("crosley_hotshot_1949", crosley_hotshot), ("amphicar_770_1961", amphicar_770),
        ("duesenberg_j_1930", duesenberg_j), ("auburn_boattail_1935", auburn_boattail),
        ("davis_divan_1948", davis_divan), ("messerschmitt_kr200", messerschmitt_kr200),
        ("dream_car_1950s", dream_car)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
