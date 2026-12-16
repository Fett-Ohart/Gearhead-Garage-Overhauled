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


CARS = [("ford_model_t_1915", ford_model_t), ("ford_model_a_1930", ford_model_a), ("ford_model_aa_1930", ford_model_aa),
        ("dodge_power_wagon_1946", dodge_power_wagon),
        ("moonshiner_coupe_1940", moonshiner_coupe)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
