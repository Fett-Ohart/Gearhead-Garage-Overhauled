"""Go-karts (kind "kart", ids 700-749): yard karts, caged off-road fun karts and a sprint racing kart.
Units as the cars: 64 per meter, +x front, +z left, ground G. Real sizes: a sprint kart is 1.8 m long on a 1.04 m
wheelbase; an off-road fun kart about 2 m long with 16-22 in. balloon tires.

kart(name, sound, spec) builds the stock kart; kart_upgrades adds at least six upgrades; kart_rules the order of work.
"""
import math

from offroadkit import (KindModel, G, BLACK, DARK, CHROME, WHITE, LAMP, LIGHT, GRILLE, ENGINE, BODY, GEAR, SILVER, ALLOY,
                        RED_SPRING, YELLOW_SPRING, wheel4, coilover, rack, small_engine, add_rules, wheel_deps, CORNERS)
from bikekit import fix
from offroad_types import spec, _steering_wheel

KART = dict(
    style="yard", wb=70.0, R=9.5, Rr=None, wf=8.0, wr=10.0, tf=27.0, tr=29.0, rim=None, rim_style="steel", rim_color=SILVER,
    frame_color=(0.10, 0.10, 0.11), seats=1, engine="small", big=False, drive="clutch", suspension="none", tread="turf",
    cage_y=95.0, plastics=None, spring=RED_SPRING, nose=True, lights=False, engine_color=(0.62, 0.10, 0.08),
    cage_shape="tall", nose_shape="box", rear_rack=False, front_guard=False, seat_color=None,
)

KART_PRICES = {
    "Engine Block": (40, 230), "Cylinder Head": (15, 90), "Recoil Starter": (6, 35), "Engine Shroud": (8, 45), "Air Filter": (3, 18),
    "Carburetor": (12, 70), "Muffler": (8, 50), "Exhaust Header": (8, 45), "Fuel Tank": (10, 60), "Spark Plug": (2, 8),
    "Clutch": (12, 60), "Torque Converter": (30, 160), "Chain": (6, 30), "Sprockets": (6, 35), "Rear Axle": (25, 140),
    "Rear Brakes": (10, 60), "Spindles": (12, 70), "Tie Rods": (6, 35), "Steering Column": (10, 60), "Steering Wheel": (10, 70),
    "Pedals": (6, 35), "Seat": (15, 90), "Bench Seat": (25, 140), "Front Bumper": (10, 60), "Rear Bumper": (10, 60),
    "Nose Cone": (15, 110), "Side Pods": (20, 140), "Floor Panels": (8, 50), "License Plate": (3, 15), "Roll Cage": (50, 260),
    "Side Nets": (8, 40), "Headlights": (8, 45), "Front Panel": (12, 70), "Rear Shock": (15, 90), "Left Front Shock": (12, 70),
    "Right Front Shock": (12, 70), "Left Front A-Arms": (15, 90), "Right Front A-Arms": (15, 90), "Swingarm": (20, 110),
    "Cylinder": (20, 110), "Expansion Chamber": (20, 120), "Battery": (8, 40),
    "Left Front Wheel": (10, 60), "Right Front Wheel": (10, 60), "Left Rear Wheel": (12, 70), "Right Rear Wheel": (12, 70),
    "Left Front Tire": (6, 35), "Right Front Tire": (6, 35), "Left Rear Tire": (8, 45), "Right Rear Tire": (8, 45),
    # upgrades
    "Performance Air Filter": (4, 25), "Performance Exhaust": (15, 90), "Racing Seat": (25, 140), "Nerf Bars": (15, 80),
    "Whip Flag": (2, 15), "Light Bar": (10, 60), "Roof Panel": (15, 80), "Aero Nose": (25, 150), "Data Display": (20, 120),
    "Chain Guard": (4, 25), "Billet Clutch": (20, 110), "Big-Bore Kit": (25, 150), "Torque Converter Kit": (40, 210),
}
for _c in CORNERS:
    for _t, _p in (("Mud Tire", (9, 50)), ("Racing Slick", (9, 55)), ("Rain Tire", (9, 55))):
        KART_PRICES[f"{_c} {_t}"] = _p

# karts keep to 50-110 bolts
KART_BOLTS = {
    "Engine Block": 4, "Cylinder Head": 4, "Recoil Starter": 3, "Engine Shroud": 3, "Air Filter": 1, "Carburetor": 2, "Muffler": 2,
    "Exhaust Header": 2, "Fuel Tank": 2, "Spark Plug": 0, "Clutch": 1, "Torque Converter": 3, "Chain": 1, "Sprockets": ("ring", 4),
    "Rear Axle": ("axle", 1), "Rear Brakes": 2, "Spindles": 2, "Tie Rods": 2, "Steering Column": 2, "Steering Wheel": 1,
    "Pedals": 2, "Seat": 4, "Bench Seat": 4, "Front Bumper": 2, "Rear Bumper": 2, "Nose Cone": 2, "Side Pods": 4,
    "Floor Panels": 4, "License Plate": 2, "Roll Cage": 6, "Side Nets": 2, "Headlights": 2, "Front Panel": 2, "Rear Shock": 2,
    "Left Front Shock": 2, "Right Front Shock": 2, "Left Front A-Arms": 2, "Right Front A-Arms": 2, "Swingarm": 2, "Cylinder": 4,
    "Expansion Chamber": 2, "Battery": 2,
    "Left Front Wheel": ("ring", 3), "Right Front Wheel": ("ring", 3), "Left Rear Wheel": ("ring", 3), "Right Rear Wheel": ("ring", 3),
    "Performance Air Filter": 1, "Performance Exhaust": 2, "Racing Seat": 4, "Nerf Bars": 4, "Whip Flag": 1, "Light Bar": 2,
    "Roof Panel": 4, "Aero Nose": 2, "Data Display": 1, "Chain Guard": 2, "Billet Clutch": 1, "Big-Bore Kit": 4,
    "Torque Converter Kit": 3,
}


def _wheels(m, s, tread=None, part_fmt=None, tyre_fmt=None, dR=0.0, dw=0.0):
    out = []
    for where, x, t, R, w in (("Front", s["axf"], s["tf"], s["R"], s["wf"]), ("Rear", s["axr"], s["tr"], s["Rr"], s["wr"])):
        for sgn, side in ((1, "Left"), (-1, "Right")):
            c = f"{side} {where}"
            kw = {}
            if part_fmt:
                kw["part"] = part_fmt.format(c=c)
            if tyre_fmt:
                kw["tyre_part"] = tyre_fmt.format(c=c)
            wheel4(m, c, x, G + R, sgn * t, R + dR, w + dw, s["rim"] or R * 0.55, rim=s["rim_color"], style=s["rim_style"], out=sgn,
                   tread=tread or s["tread"], knobs=12, lugs=3, **kw)
            out.append(c)
    return out


def _kart_two_stroke(m, x, y, z, out=-1):
    """A 100 cc air-cooled kart two-stroke (KT100 type): round crankcase, upright finned barrel, head, carb with an
    intake muffler, the clutch drum on the inner side. Returns the exhaust port and the clutch point."""
    m.add("Crankcase Body", "Ball", (x, y, z), (12, 11, 9), SILVER, region=ENGINE, special=1, smooth=True, part="Engine Block")
    m.rnd("Crankcase Side", (x, y, z + out * 4.6), 9, 1.4, SILVER, axis="z", region=ENGINE, part="Engine Block")
    for k in range(7):
        m.add(f"Barrel Fin {k + 1}", "Round", (x + 1, y + 6 + k * 1.3, z), (10.5 - k * 0.15, 0.6, 9.5 - k * 0.15), SILVER, region=ENGINE,
              smooth=True, part="Cylinder")
    m.rnd("Barrel Core", (x + 1, y + 10, z), 6.5, 10, DARK, region=ENGINE, part="Cylinder")
    for k in range(3):
        m.add(f"Head Fin {k + 1}", "Round", (x + 1, y + 15.6 + k * 1.1, z), (11 - k * 1.4, 0.6, 11 - k * 1.4), SILVER, region=ENGINE,
              smooth=True, part="Cylinder Head")
    m.rnd("Spark Plug Body", (x + 1, y + 19.6, z), 1.2, 2.4, WHITE, region=ENGINE, part="Spark Plug")
    m.rnd("Carb Body", (x - 7, y + 8, z), 3.6, 4, ALLOY, axis="x", region=ENGINE, part="Carburetor")
    m.rnd("Intake Muffler", (x - 12, y + 8, z), 7, 6, (0.12, 0.12, 0.13), axis="x", region=ENGINE, part="Air Filter")
    m.rnd("Clutch Drum", (x, y, z - out * 6.5), 7, 2.6, (0.55, 0.55, 0.57), axis="z", region=ENGINE, part="Clutch")
    m.rnd("Clutch Sprocket", (x, y, z - out * 8.4), 4.4, 0.9, DARK, axis="z", region=ENGINE, part="Clutch")
    return (x + 6, y + 9, z), (x, y, z - out * 8.4)


def kart(name, sound, s):
    s = spec(KART, **s)
    s["Rr"] = s["Rr"] or s["R"]
    xf, xr = s["wb"] / 2, -s["wb"] / 2
    s["axf"], s["axr"] = xf, xr
    R, Rr, tf, tr = s["R"], s["Rr"], s["tf"], s["tr"]
    st = s["style"]
    m = KindModel(name, sound, "kart")
    fc = s["frame_color"]
    kw = dict(paint=s["plastics"] is None, color=s["plastics"] or (0.7, 0.7, 0.7), region=BODY, smooth=True)
    caged = st == "cage"
    fy = G + (4.5 if st == "sprint" else (R * 0.75 if caged else 6.5))  # frame rail height
    W = 22.0 if st == "sprint" else (18.0 if s["seats"] == 1 else 28.0) if caged else 15.0  # half-width of the frame
    # frame (fixed body): two main rails and the cross tubes
    first = len(m.pieces)
    for sgn in (1, -1):
        m.tube(f"{'LR'[sgn < 0]} Frame Rail", [(xf + 16, fy + 1, sgn * (W - 8)), (xf - 2, fy, sgn * W), (xr + 8, fy, sgn * W),
                                             (xr - 6, fy + 1, sgn * (W - 4))], 2.4 if st == "sprint" else 3.0, fc, region=GEAR)
    for nm, x in (("Front Cross", xf + 2), ("Seat Cross", 0.0), ("Rear Cross", xr + 6)):
        m.tube(nm, [(x, fy, W), (x, fy, -W)], 2.2 if st == "sprint" else 2.8, fc, region=GEAR)
    m.tube("Axle Carrier", [(xr, fy + 1, W), (xr, Rr + G, W - 1), (xr, Rr + G, -(W - 1)), (xr, fy + 1, -W)], 2.4, fc, region=GEAR)
    fix(m, [p["name"] for p in m.pieces[first:]])
    # wheels, tires
    _wheels(m, s)
    # front end: spindles (kingpins), tie rods, column, wheel, pedals
    for sgn, side in ((1, "Left"), (-1, "Right")):
        kz = sgn * (tf - s["wf"] / 2 - 2)
        m.box(f"{side} Kingpin", (xf, G + R, kz), (2.6, 8 if st != "sprint" else 6, 2.6), SILVER, region=GEAR, part="Spindles")
        m.tube(f"{side} Spindle Arm", [(xf, G + R - 1, kz), (xf - 6, G + R, kz - sgn * 2)], 1.4, SILVER, part="Spindles")
        m.tube(f"{side} Tie Rod", [(xf - 6, G + R, kz - sgn * 2), (xf - 6, G + R + 1, sgn * 3)], 1.2, SILVER, part="Tie Rods")
        if s["suspension"] == "arms":
            for lvl, dy in (("Lower", -3), ("Upper", 3.5)):
                m.tube(f"{side} Front {lvl} Arm", [(xf + 5, fy + dy, sgn * (W - 6)), (xf, G + R + dy, kz), (xf - 5, fy + dy, sgn * (W - 6))], 2.0, fc,
                       part=f"{side} Front A-Arms")
        if s["suspension"] in ("arms", "front"):
            coilover(m, f"{side} Front Shock", (xf - 1, G + R + 1, kz - sgn * 2), (xf - 4, G + 2 * R + 6, sgn * (W - 4)), 2.8, spring=s["spring"])
        else:
            m.tube(f"{side} Front Axle Stub", [(xf, fy, sgn * (W - 2)), (xf, G + R, kz)], 2.2, fc, part="Spindles")
    sz = 0.0 if s["seats"] == 1 and st != "sprint" else (-4.0 if st == "sprint" else -12.0)  # driver seat: builder -z is the left side in game
    dash_y = G + (24 if st == "sprint" else 2 * R + 14 if caged else 30)
    wx = xf - (12 if st == "sprint" else 16)
    _steering_wheel(m, (wx, dash_y, sz), 11 if st == "sprint" else 12, 55 if st == "sprint" else 42)
    m.tube("Steering Column Shaft", [(wx, dash_y, sz), (xf - 6, G + R + 2, sz * 0.4)], 1.8, SILVER, part="Steering Column")
    for j, (nm, dz) in enumerate((("Brake", 3.5), ("Throttle", -3.5))):
        m.tube(f"{nm} Pedal Arm", [(xf + 4, fy + 1, sz + dz), (xf + 8, fy + 8, sz + dz)], 1.2, SILVER, part="Pedals")
        m.box(f"{nm} Pedal Pad", (xf + 8.5, fy + 8.5, sz + dz), (1.0, 3.4, 2.6), BLACK, region=GEAR, part="Pedals")
    # seat(s)
    seat_x = xr + (16 if st == "sprint" else 24 if caged else 20)
    seat_y = fy + 1
    seat_col = s["seat_color"] or ((0.12, 0.12, 0.13) if st == "sprint" else (0.17, 0.17, 0.18))
    seats = [sz] if s["seats"] == 1 else [12.0, -12.0]
    for i, z in enumerate(seats):
        nm = "Seat" if s["seats"] == 1 else "Bench Seat"
        sfx = "" if s["seats"] == 1 else (" Left", " Right")[i]
        m.shell(f"Seat Pan{sfx}", (seat_x, seat_y, z), [(8, 0, 3, 7, 7.5, 1.0), (0, 0, 2.5, 8, 8, 1.0), (-6, 0, 4, 8, 8, 1.0)], seat_col,
                region=BODY, part=nm)
        m.shell(f"Seat Back{sfx}", (seat_x - 7, seat_y + 2, z), [(0, 0, 20 if st == "sprint" else 26, 8, 7, 1.0), (-2.5, 1, 22 if st == "sprint" else 28, 8.2, 7.2, 1.0),
                                                             (-4.5, 3, 20 if st == "sprint" else 26, 7.5, 6.5, 1.0)], seat_col, region=BODY, rot=(0, 0, 12), part=nm)
    # rear axle, sprocket, brake
    m.rnd("Rear Axle Tube", (xr, G + Rr, 0), 2.6, 2 * tr - s["wr"] + 2, SILVER, axis="z", region=GEAR, part="Rear Axle")
    for sgn in (1, -1):
        m.box(f"{'LR'[sgn < 0]} Axle Bearing", (xr, G + Rr, sgn * (W - 2)), (4, 5, 2.4), DARK, region=GEAR, part="Rear Axle")
    m.rnd("Axle Sprocket", (xr, G + Rr, -(W - 7)), Rr * 0.95, 0.8, DARK, axis="z", region=GEAR, part="Sprockets")
    m.rnd("Brake Disc", (xr, G + Rr, W - 7), Rr * 0.85, 0.8, CHROME, axis="z", region=GEAR, part="Rear Brakes")
    m.box("Brake Caliper", (xr + Rr * 0.35, G + Rr + Rr * 0.3, W - 7), (3, 3, 2.4), (0.75, 0.12, 0.10), region=GEAR, part="Rear Brakes")
    # engine and drive
    if s["engine"] == "twostroke":
        ex, ey, ez = xr + 14, fy + 7, -(W + 2)
        port, clutch = _kart_two_stroke(m, ex, ey, ez, out=-1)
        m.tube("Expansion Pipe", [port, (port[0] + 6, port[1] - 2, ez - 4), (port[0] + 8, ey - 6, ez - 6), (xr + 4, ey - 6, ez - 6)], 3.6,
               (0.45, 0.45, 0.47), region=ENGINE, part="Expansion Chamber")
        m.rnd("Silencer Can", (xr - 6, ey - 6, ez - 6), 5, 14, (0.2, 0.2, 0.21), axis="x", region=ENGINE, part="Muffler")
        m.box("Engine Mount Plate", (ex, fy + 1, ez + 3), (14, 1.6, 10), ALLOY, region=ENGINE, part="Engine Block")
        top = ey + 20
    else:
        k = 1.0
        ex, ey = xr + (10 if caged else 6), fy + 9 + (2 if caged else 0)
        e = small_engine(m, ex, ey, -5.0 if s["seats"] == 1 else 0.0, out=-1, color=s["engine_color"], big=s["big"])
        port = e["exhaust"]
        clutch = (ex, ey - 2, -(W - 7))
        m.tube("Header Pipe", [port, (port[0] + 2, port[1] - 4, port[2] - 3), (xr - 4, ey - 2, -(W + 1))], 2.2, SILVER, region=ENGINE,
               part="Exhaust Header")
        m.rnd("Muffler Can", (xr - 10, ey - 2, -(W + 1)), 5.5, 12, (0.25, 0.25, 0.26), axis="x", region=ENGINE, part="Muffler")
        if s["drive"] == "cvt":
            m.shell("Converter Cover Shell", (ex - 2, ey - 2, -(W - 5)), [(-12, -6, 4, 1.8, 1.8, 0.9), (0, -8, 6, 2.0, 2.0, 0.9), (10, -6, 4, 1.8, 1.8, 0.9)],
                    (0.14, 0.14, 0.15), region=ENGINE, part="Torque Converter")
        else:
            m.rnd("Clutch Drum", (ex, ey - 2, -(W - 7)), 7, 3, (0.55, 0.55, 0.57), axis="z", region=ENGINE, part="Clutch")
        top = e["top"]
    m.tube("Drive Chain", [(clutch[0] + 2.5, clutch[1] + 2, clutch[2]), (xr, G + Rr + Rr * 0.48, clutch[2]), (xr, G + Rr - Rr * 0.48, clutch[2]),
                           (clutch[0] - 2.5, clutch[1] - 2, clutch[2])], 0.9, DARK, part="Chain")
    if caged:
        m.box("Battery Box", (seat_x + 2, fy + 3, -(W - 6) if s["seats"] == 1 else 0), (5, 5, 4), BLACK, region=ENGINE, part="Battery")
    # bodywork by style
    if st == "sprint":
        m.shell("Nose Cone Shell", (0, 0, 0), [(xf + 30, G + 4, G + 9, 16, 12, 0.7), (xf + 22, G + 3.5, G + 12, 24, 20, 0.7),
                                                (xf + 12, G + 3.5, G + 11, 24, 18, 0.7)], part="Nose Cone", **kw)
        m.box("Front Fairing", (xf + 3, G + 13, 0), (3, 12, 22), part="Nose Cone", rot=(0, 0, -20), **{k2: v for k2, v in kw.items() if k2 != "region"},
              region=BODY)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * (W + 9)
            m.shell(f"{side} Side Pod Shell", (0, 0, z), [(xf - 12, G + 4, G + 9, 4, 3, 0.8), (xf - 18, G + 3.5, G + 12, 7, 6, 0.8),
                                                          (xr + 18, G + 3.5, G + 12, 7, 6, 0.8), (xr + 12, G + 4, G + 9, 4, 3, 0.8)],
                    part="Side Pods", **kw)
        m.box("Floor Tray", ((xf + 10 + seat_x) / 2, G + 3.2, sz), (xf + 10 - seat_x, 0.8, 22), (0.2, 0.2, 0.21), region=GEAR, finish=12,
              part="Floor Panels")
        m.box("Fuel Tank Body", (xf - 4, fy + 6, sz), (10, 8, 9), (0.92, 0.92, 0.88), region=ENGINE, edge=2.5, part="Fuel Tank")
        m.box("License Plate Panel", (xf + 6, G + 18, 0), (0.8, 10, 14), (0.95, 0.85, 0.1), region=BODY, rot=(0, 0, -25), part="License Plate")
        m.tube("Rear Bumper Bar", [(xr - 2, fy + 2, W - 4), (xr - Rr - 6, fy + 5, W + 4), (xr - Rr - 8, fy + 5, tr + 2), (xr - Rr - 8, fy + 5, -(tr + 2)),
                                   (xr - Rr - 6, fy + 5, -(W + 4)), (xr - 2, fy + 2, -(W - 4))], 2.2, fc, region=BODY, part="Rear Bumper")
        m.tube("Front Bumper Bar", [(xf + 14, G + 5, 10), (xf + 26, G + 5, 6), (xf + 26, G + 5, -6), (xf + 14, G + 5, -10)], 2.0, fc, region=BODY,
               part="Front Bumper")
    else:
        # bumpers wrapping the nose and tail
        m.tube("Front Bumper Bar", [(xf + 10, fy + 1, W - 3), (xf + R + 8, fy + 4, W - 6), (xf + R + 10, fy + 10, W - 9), (xf + R + 10, fy + 10, -(W - 9)),
                                    (xf + R + 8, fy + 4, -(W - 6)), (xf + 10, fy + 1, -(W - 3))], 2.6, fc, region=BODY, part="Front Bumper")
        m.tube("Rear Bumper Bar", [(xr - 4, fy + 1, W - 2), (xr - Rr - 6, fy + 4, W - 4), (xr - Rr - 8, fy + 12, W - 6), (xr - Rr - 8, fy + 12, -(W - 6)),
                                   (xr - Rr - 6, fy + 4, -(W - 4)), (xr - 4, fy + 1, -(W - 2))], 2.6, fc, region=BODY, part="Rear Bumper")
        m.box("Floor Pan", ((xf + 6 + seat_x) / 2, fy + 0.4, 0), (xf + 6 - seat_x, 0.8, 2 * W - 4), (0.2, 0.2, 0.21), region=GEAR,
              finish=GRILLE, part="Floor Panels")
        if s["nose"]:
            nx = xf + R + 2
            top_n = G + 2 * R + (4 if caged else 2)
            ns = s["nose_shape"]
            if ns == "low":  # long low wedge that runs out past the bumper line
                m.shell("Front Panel Shell", (0, 0, 0), [(nx + 8, fy + 2, fy + 6, W - 10, W - 12, 0.85), (nx - 2, fy + 2, top_n - 5, W - 4, W - 7, 0.85),
                                                         (xf - 2, fy + 2, top_n - 1, W - 2, W - 4, 0.85), (xf - R - 4, fy + 2, top_n + 4, W - 3, W - 5, 0.85)],
                        part="Front Panel", **kw)
            elif ns == "hood":  # tall square hood with a grille face
                m.shell("Front Panel Shell", (0, 0, 0), [(nx + 3, fy + 2, top_n + 2, W - 4, W - 4, 0.15), (xf, fy + 2, top_n + 5, W - 2, W - 3, 0.15),
                                                         (xf - R - 2, fy + 2, top_n + 8, W - 3, W - 4, 0.2)], part="Front Panel", **kw)
                m.box("Front Grille", (nx + 3.6, fy + 2 + (top_n - fy) / 2, 0), (0.8, (top_n - fy) * 0.6, W - 8), (0.1, 0.1, 0.11), region=BODY,
                      finish=GRILLE, part="Front Panel")
            else:
                m.shell("Front Panel Shell", (0, 0, 0), [(nx + 2, fy + 2, top_n - 6, W - 6, W - 9, 0.7), (xf, fy + 2, top_n, W - 3, W - 6, 0.7),
                                                         (xf - R - 2, fy + 2, top_n + 3, W - 3, W - 5, 0.7)], part="Front Panel", **kw)
            if s["lights"]:
                for sgn, side in ((1, "Left"), (-1, "Right")):
                    lx, ly = (nx + 1.5, top_n - 7) if ns == "box" else ((nx + 3.0, top_n - 9) if ns == "low" else (nx + 2.6, top_n - 1))
                    m.rnd(f"{side} Headlight Housing", (lx, ly, sgn * (W - 11)), 4.6, 2, BLACK, axis="x", region=BODY, part="Headlights")
                    m.rnd(f"{side} Headlight Lens", (lx + 1.1, ly, sgn * (W - 11)), 3.8, 0.6, LAMP, axis="x", region=BODY, finish=LIGHT,
                          part="Headlights")
    if s["suspension"] in ("arms", "front", "rear"):
        if s["suspension"] in ("arms", "rear"):
            m.tube("Swingarm Tube L", [(xr + 24, fy + 2, W - 4), (xr, G + Rr, W - 3)], 2.6, fc, part="Swingarm")
            m.tube("Swingarm Tube R", [(xr + 24, fy + 2, -(W - 4)), (xr, G + Rr, -(W - 3))], 2.6, fc, part="Swingarm")
            coilover(m, "Rear Shock", (xr + 6, G + Rr + 3, 0), (xr + 16, top - 2, 0), 3.0, spring=s["spring"])
    # roll cage (caged karts)
    if caged:
        cy = G + s["cage_y"]
        cf, cr = xf - 4, seat_x - 10
        cz = W + 1
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * cz
            cs = s["cage_shape"]
            if cs == "square":  # upright A-pillar, flat roof, square back
                pts = [(xf + R + 4, fy + 4, z * 0.85), (cf + 4, G + 2 * R + 4, z), (cf - 8, cy, z), (cr, cy, z), (cr, fy + 1, z)]
            elif cs == "hoop":  # one long arc from the nose over the driver to the back
                pts = [(xf + R + 6, fy + 3, z * 0.8), (cf, G + 2 * R + 10, z * 0.92), (cf - 16, cy - 4, z * 0.82), (cf - 30, cy + 2, z * 0.78),
                       (cr + 6, cy, z * 0.8), (cr - 2, cy - 12, z * 0.92), (cr - 4, fy + 1, z)]
            else:
                pts = [(xf + R + 4, fy + 4, z * 0.8), (cf, G + 2 * R + 6, z), (cf - 22, cy, z * 0.92), (cr + 4, cy, z * 0.92), (cr, cy - 6, z), (cr, fy + 1, z)]
            m.tube(f"{side} Cage Side", pts, 2.8 if cs != "square" else 3.2, fc, part="Roll Cage")
            m.tube(f"{side} Cage Rear Brace", [(cr, cy - 10, z), (xr - 4, fy + 6, z * 0.9)], 2.4, fc, part="Roll Cage")
            m.tube(f"{side} Cage Side Bar", [(cf - 6, G + 2 * R + 8, z), (cr, fy + 16, z)], 2.2, fc, part="Roll Cage")
            for j in range(3):
                m.tube(f"{side} Net Strap {j + 1}", [(seat_x + 6 - j * 6, fy + 6, z * 1.01), (seat_x + 2 - j * 6, fy + 26, z * 1.01)], 0.8, BLACK,
                       region=BODY, part="Side Nets")
            m.tube(f"{side} Net Top", [(seat_x + 8, fy + 26, z * 1.01), (seat_x - 14, fy + 26, z * 1.01)], 0.9, BLACK, region=BODY, part="Side Nets")
        cs = s["cage_shape"]
        if cs == "square":
            bars = (("Cage Front Bar", cf - 8, cy, 1.0), ("Cage Rear Bar", cr, cy, 1.0), ("Cage Shoulder Bar", cr, cy - 24, 1.0),
                    ("Cage Dash Bar", cf + 4, G + 2 * R + 4, 1.0))
        elif cs == "hoop":
            bars = (("Cage Front Bar", cf - 16, cy - 4, 0.82), ("Cage Rear Bar", cr + 6, cy, 0.8), ("Cage Shoulder Bar", cr - 2, cy - 12, 0.92))
        else:
            bars = (("Cage Front Bar", cf - 22, cy, 0.92), ("Cage Rear Bar", cr + 4, cy, 0.92), ("Cage Shoulder Bar", cr, cy - 24, 1.0))
        for nm, x, y, f in bars:
            m.tube(nm, [(x, y, cz * f), (x, y, -cz * f)], 2.6, fc, part="Roll Cage")
        if cs == "square":  # X brace across the back and a roof cross bar
            m.tube("Cage X Brace A", [(cr, cy - 2, cz), (cr, fy + 14, -cz)], 2.0, fc, part="Roll Cage")
            m.tube("Cage X Brace B", [(cr, cy - 2, -cz), (cr, fy + 14, cz)], 2.0, fc, part="Roll Cage")
            m.tube("Cage Roof Bar", [((cf - 8 + cr) / 2, cy, cz), ((cf - 8 + cr) / 2, cy, -cz)], 2.0, fc, part="Roll Cage")
        elif cs == "hoop":  # a spine down the middle of the roof
            m.tube("Cage Roof Spine", [(cf - 16, cy - 4, 0), (cf - 30, cy + 2.5, 0), (cr + 6, cy + 0.5, 0)], 2.2, fc, part="Roll Cage")
    if s["rear_rack"]:  # cargo rack over the engine
        rack(m, "Rear Cargo Rack", xr - Rr - 4, xr + 14, top + 8, W - 4, color=fc, bars=3, part="Rear Bumper",
             legs=[(xr + 12, W - 6, fy + 4), (xr + 12, -(W - 6), fy + 4)])
    if s["front_guard"]:  # a bull bar up in front of the nose
        m.tube("Front Guard Hoop", [(xf + R + 9, fy + 4, W - 8), (xf + R + 12, G + 2 * R + 6, W - 10), (xf + R + 12, G + 2 * R + 6, -(W - 10)),
                                    (xf + R + 9, fy + 4, -(W - 8))], 2.4, fc, region=BODY, part="Front Bumper")
    m.s, m.fy, m.W, m.seat = s, fy, W, (seat_x, seat_y, seats)
    m.wheel_x = wx
    m.dash_y = dash_y
    m.top = top
    return m


def kart_upgrades(m):
    """Six or more upgrades on every kart. Off-road karts: mud tires, light bar (caged), roof panel (caged), nerf bars,
    whip flag, pod filter, performance exhaust, racing seat. Yard karts: slicks, nerf bars, whip flag, pod filter,
    performance exhaust, racing seat, big-bore. Sprint kart: rain tires, aero nose, data display, chain guard, pod filter,
    performance exhaust, racing seat."""
    s, fy, W = m.s, m.fy, m.W
    st, xf, xr = s["style"], s["axf"], s["axr"]
    seat_x, seat_y, seats = m.seat
    ups = []
    # tires
    t = {"sprint": ("Rain Tire", "knobby", 0.0), "cage": ("Mud Tire", "mud", 0.8), "yard": ("Racing Slick", "slick", 0.0)}[st]
    _wheels(m, s, tread=t[1], part_fmt="_up_rim_{c}", tyre_fmt="{c} " + t[0], dR=t[2], dw=0.6 if st != "sprint" else 0)
    m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_up_rim_")]
    ups += [f"{c} {t[0]}" for c in CORNERS]
    # pod filter and performance exhaust (shared)
    af = [p for p in m.pieces if p.get("part") == "Air Filter"]
    if af:
        p0 = af[0]
        m.rnd("Pod Filter", (p0["pos"][0], p0["pos"][1], p0["pos"][2]), 6, 6, (0.75, 0.12, 0.10), axis="z" if st != "sprint" else "x",
              region=ENGINE, finish=1, part="Performance Air Filter")
        ups.append("Performance Air Filter")
    mf = [p for p in m.pieces if p.get("part") == "Muffler"]
    if mf:
        p0 = mf[0]
        m.rnd("Performance Can", (p0["pos"][0] - 1, p0["pos"][1] + 0.5, p0["pos"][2]), 5, 15, (0.12, 0.12, 0.13), axis="x", region=ENGINE,
              finish=12, part="Performance Exhaust")
        m.rnd("Performance Tip", (p0["pos"][0] - 9, p0["pos"][1] + 0.5, p0["pos"][2]), 2.8, 2.4, (0.75, 0.75, 0.77), axis="x", region=ENGINE,
              part="Performance Exhaust")
        ups.append("Performance Exhaust")
    # racing seat: a high-back shell with side bolsters, in red
    rz = seats[0] if len(seats) == 1 else 12.0
    m.shell("Racing Seat Shell", (seat_x - 1, seat_y, rz), [(9, 0, 4, 7.5, 8, 1.0), (0, 0, 4, 9, 9, 1.0), (-6, 0, 30, 9.5, 8.5, 1.0),
                                                           (-9, 4, 32, 9, 8, 1.0)], (0.62, 0.08, 0.07), region=BODY, part="Racing Seat")
    ups.append("Racing Seat")
    if st == "sprint":
        m.shell("Aero Nose Shell", (0, 0, 0), [(xf + 34, G + 3.5, G + 8, 22, 18, 0.6), (xf + 24, G + 3, G + 13, 30, 26, 0.6),
                                                (xf + 12, G + 3, G + 12, 30, 24, 0.6)], (0.95, 0.95, 0.95), region=BODY, smooth=True, paint=True,
                part="Aero Nose")
        m.box("Data Display Body", (m.wheel_x + 1, m.dash_y + 1.5, s["seats"] == 1 and 4.0 or 0.0), (1.6, 4, 7), (0.1, 0.1, 0.11), region=BODY,
              part="Data Display")
        m.box("Data Display Screen", (m.wheel_x + 1.9, m.dash_y + 1.8, 4.0), (0.3, 3, 5.6), (0.55, 0.75, 0.55), region=BODY, finish=LIGHT,
              part="Data Display")
        m.box("Chain Guard Plate", (xr + 6, G + s["Rr"] + 1, -(W - 9)), (22, 6, 1.0), (0.85, 0.85, 0.85), region=GEAR, part="Chain Guard")
        ups += ["Aero Nose", "Data Display", "Chain Guard"]
    else:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * (W + 3)
            m.tube(f"{side} Nerf Bar", [(xf - s["R"] - 1, fy + 1, sgn * (W - 1)), (xf - s["R"] - 3, fy + 3, z), (xr + s["Rr"] + 3, fy + 3, z),
                                        (xr + s["Rr"] + 1, fy + 1, sgn * (W - 1))], 2.2, SILVER, region=BODY, part="Nerf Bars")
        ups.append("Nerf Bars")
        flag_x, flag_z = xr - s["Rr"] - 6, -(W - 6)
        top = G + s["cage_y"] if st == "cage" else fy + 12
        m.tube("Whip Flag Pole", [(flag_x, top, flag_z), (flag_x, top + 70, flag_z)], 0.7, (0.95, 0.95, 0.95), region=BODY, part="Whip Flag")
        m.add("Whip Flag Pennant", "Box", (flag_x - 4, top + 66, flag_z), (8, 6, 0.3), (0.95, 0.42, 0.06), region=BODY, part="Whip Flag")
        ups.append("Whip Flag")
        if st == "cage":
            cy = G + s["cage_y"]
            cf = xf - 4 - 22
            m.box("Light Bar Body", (cf + 1, cy + 3, 0), (2.4, 2.4, 2 * W - 6), BLACK, region=BODY, part="Light Bar")
            for j in range(5):
                m.box(f"Light Bar LED {j + 1}", (cf + 2.4, cy + 3, (j - 2) * (2 * W - 10) / 5), (0.4, 1.6, 2.6), LAMP, region=BODY, finish=LIGHT,
                      part="Light Bar")
            m.box("Roof Panel Body", ((cf + seat_x - 6) / 2, cy + 1.6, 0), (cf - seat_x + 8, 1.0, 2 * W), (0.14, 0.14, 0.15), region=BODY,
                  finish=12, part="Roof Panel")
            ups += ["Light Bar", "Roof Panel"]
        else:
            cyl = [p for p in m.pieces if p.get("part") == "Engine Block" and "Fin" in p["name"]]
            for p in cyl:
                q = dict(p)
                q["name"] = p["name"].replace("Cylinder Fin", "Big-Bore Fin")
                q["size"] = [p["size"][0], round(p["size"][1] * 1.12, 2), round(p["size"][2] * 1.12, 2)]
                q["color"] = list(BLACK)
                q["part"] = "Big-Bore Kit"
                m.pieces.append(q)
            if cyl:
                ups.append("Big-Bore Kit")
    return ups


def kart_rules(m, ups):
    swaps = [("Air Filter", ["Performance Air Filter"]), ("Muffler", ["Performance Exhaust"]),
             (["Seat", "Bench Seat"], ["Racing Seat"]), ("Nose Cone", ["Aero Nose"])] + \
        [(f"{c} Tire", [f"{c} Mud Tire", f"{c} Racing Slick", f"{c} Rain Tire"]) for c in CORNERS]
    deps = wheel_deps(extra_tyres=("Mud Tire", "Racing Slick", "Rain Tire")) + [
        ("Left Front Wheel", "attach", ["Spindles"]), ("Right Front Wheel", "attach", ["Spindles"]),
        ("Spindles", "remove", ["Left Front Wheel", "Right Front Wheel", "Tie Rods", "Left Front Shock", "Right Front Shock"]),
        ("Left Front A-Arms", "remove", ["Left Front Wheel", "Left Front Shock", "Spindles"]),
        ("Right Front A-Arms", "remove", ["Right Front Wheel", "Right Front Shock", "Spindles"]),
        ("Spindles", "attach", ["Left Front A-Arms", "Right Front A-Arms"]),
        ("Tie Rods", "attach", ["Steering Column"]), ("Steering Column", "remove", ["Steering Wheel", "Tie Rods", "Data Display"]),
        ("Steering Wheel", "attach", ["Steering Column"]), ("Data Display", "attach", ["Steering Wheel"]),
        ("Rear Axle", "remove", ["Left Rear Wheel", "Right Rear Wheel", "Sprockets", "Rear Brakes", "Chain Guard"]),
        ("Left Rear Wheel", "attach", ["Rear Axle"]), ("Right Rear Wheel", "attach", ["Rear Axle"]),
        ("Sprockets", "remove", ["Chain"]), ("Sprockets", "attach", ["Rear Axle"]), ("Chain", "attach", ["Sprockets"]),
        ("Rear Brakes", "attach", ["Rear Axle"]), ("Chain Guard", "attach", ["Rear Axle"]), ("Chain", "remove", ["Chain Guard"]),
        ("Clutch", "remove", ["Chain"]), ("Torque Converter", "remove", ["Chain"]),
        ("Engine Block", "remove", ["Cylinder Head", "Cylinder", "Recoil Starter", "Engine Shroud", "Clutch", "Torque Converter", "Carburetor",
                                    "Exhaust Header", "Expansion Chamber", "Big-Bore Kit"]),
        ("Cylinder", "remove", ["Cylinder Head", "Expansion Chamber"]), ("Cylinder Head", "remove", ["Spark Plug", "Exhaust Header", "Engine Shroud"]),
        ("Spark Plug", "attach", ["Cylinder Head"]), ("Engine Shroud", "remove", ["Recoil Starter", "Fuel Tank"]),
        ("Recoil Starter", "attach", ["Engine Shroud"]), ("Carburetor", "remove", ["Air Filter", "Performance Air Filter"]),
        ("Air Filter", "attach", ["Carburetor"]), ("Performance Air Filter", "attach", ["Carburetor"]),
        ("Exhaust Header", "remove", ["Muffler", "Performance Exhaust"]), ("Expansion Chamber", "remove", ["Muffler", "Performance Exhaust"]),
        ("Muffler", "attach", ["Exhaust Header", "Expansion Chamber"]), ("Performance Exhaust", "attach", ["Exhaust Header", "Expansion Chamber"]),
        ("Swingarm", "remove", ["Rear Axle", "Rear Shock"]), ("Rear Axle", "attach", ["Swingarm"]),
        ("Floor Panels", "remove", ["Seat", "Bench Seat", "Racing Seat", "Pedals", "Fuel Tank", "Battery"]),
        ("Front Panel", "remove", ["Headlights"]), ("Headlights", "attach", ["Front Panel"]),
        ("Nose Cone", "remove", ["License Plate", "Front Bumper"]), ("Aero Nose", "remove", ["License Plate", "Front Bumper"]),
        ("License Plate", "attach", ["Nose Cone", "Aero Nose"]),
        ("Roll Cage", "remove", ["Light Bar", "Roof Panel", "Side Nets", "Whip Flag"]), ("Light Bar", "attach", ["Roll Cage"]),
        ("Roof Panel", "attach", ["Roll Cage"]), ("Side Nets", "attach", ["Roll Cage"]),
        ("Whip Flag", "attach", ["Roll Cage"] if "Roll Cage" in {p.get("part") for p in m.pieces} else ["Rear Bumper"]),
        ("Left Front Shock", "remove", ["Front Panel"]), ("Right Front Shock", "remove", ["Front Panel"]),
    ]
    return add_rules(m, swaps, deps, set(ups), bolts=KART_BOLTS, prices=KART_PRICES)
