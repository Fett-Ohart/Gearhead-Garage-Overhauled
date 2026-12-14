"""Dune buggies (car kind, ids 470-479, "enhanced": Enhanced only): a Manx-style fiberglass tub, a long-travel sand
rail, a Baja Bug and a street buggy, all on the air-cooled VW flat four (engine sound flat4_vw, the Doom Buggy's).
Units as the cars: 64 per meter, +x front, +z left, ground G.

buggy(name, spec) builds the stock buggy; buggy_upgrades adds eight or more upgrades; buggy_rules the order of work.
"""
import math

from offroadkit import (KindModel, G, BLACK, DARK, CHROME, WHITE, LAMP, LIGHT, GRILLE, ENGINE, BODY, GEAR, SILVER, ALLOY,
                        RED_SPRING, YELLOW_SPRING, wheel4, coilover, add_rules, wheel_deps, CORNERS, lamp)
from parts import GLASS, GLASSF
from bikekit import fix
from offroad_types import spec, _steering_wheel

BUGGY = dict(
    style="manx", wb=130.0, R=19.5, Rr=23.0, wf=11.0, wr=17.0, tf=41.0, tr=44.0, rim_style="cast", rim_color=CHROME,
    tread="knobby", rear_tread="knobby", frame_color=(0.10, 0.10, 0.11), spring=RED_SPRING, width=40.0, cage=False,
)

ENGINE_TIN = (0.12, 0.12, 0.13)

BUGGY_PRICES = {
    "Crankcase": (90, 520), "Left Cylinders": (40, 220), "Right Cylinders": (40, 220), "Left Cylinder Head": (45, 260),
    "Right Cylinder Head": (45, 260), "Left Valve Cover": (5, 30), "Right Valve Cover": (5, 30), "Fan Shroud": (30, 160),
    "Generator": (25, 140), "Fan Belt": (3, 15), "Carburetor": (25, 140), "Air Cleaner": (10, 60), "Distributor": (15, 80),
    "Exhaust Headers": (20, 120), "Muffler": (15, 90), "Transaxle": (120, 600), "Starter Motor": (20, 110), "Spark Plugs": (2, 10),
    "Oil Cooler": (15, 80), "Front Beam": (60, 320), "Left Front Shock": (12, 70), "Right Front Shock": (12, 70),
    "Left Rear Shock": (12, 70), "Right Rear Shock": (12, 70), "Steering Box": (30, 160), "Tie Rods": (8, 45), "Steering Column": (15, 80),
    "Steering Wheel": (15, 90), "Left Rear Axle": (40, 220), "Right Rear Axle": (40, 220), "Front Brakes": (15, 90), "Rear Brakes": (15, 90),
    "Seats": (30, 180), "Body Tub": (250, 1300), "Hood": (40, 220), "Headlights": (15, 90), "Tail Lights": (6, 35), "Fuel Tank": (25, 140),
    "Battery": (10, 60), "Front Bumper": (15, 90), "Rear Bumper": (15, 90), "Roll Cage": (80, 420), "Roll Bar": (40, 220),
    "Windshield": (30, 160), "Fiberglass Front": (90, 480), "Rear Deck Lid": (40, 220), "Front Panel": (20, 110),
    "Floor Panels": (20, 110), "Left Front A-Arms": (40, 220), "Right Front A-Arms": (40, 220), "Left Rear Trailing Arm": (40, 220),
    "Right Rear Trailing Arm": (40, 220), "Rear Fender Flares": (40, 220), "Spare Tire": (25, 120),
    # upgrades
    "Racing Exhaust": (30, 170), "Dual Carbs": (50, 280), "Performance Air Filter": (8, 45), "Bucket Seats": (60, 320),
    "Big-Bore Kit": (90, 450), "Whip Flag": (3, 20), "Light Bar": (25, 140), "Full Roll Cage": (120, 600), "Nerf Bars": (25, 140),
    "Left Rear Paddle Tire": (40, 200), "Right Rear Paddle Tire": (40, 200),
}
for _c in CORNERS:
    BUGGY_PRICES.setdefault(f"{_c} Wheel", (25, 140))
    BUGGY_PRICES.setdefault(f"{_c} Tire", (20, 110))

# cars keep to 30-73 bolts: one or two on most parts
BUGGY_BOLTS = {k: 1 for k in BUGGY_PRICES}
BUGGY_BOLTS.update({"Crankcase": 2, "Transaxle": 2, "Body Tub": 2, "Roll Cage": 2, "Full Roll Cage": 2, "Front Beam": 2,
                    "Left Front Wheel": ("ring", 4), "Right Front Wheel": ("ring", 4), "Left Rear Wheel": ("ring", 4),
                    "Right Rear Wheel": ("ring", 4), "Left Front Tire": 0, "Right Front Tire": 0, "Left Rear Tire": 0,
                    "Right Rear Tire": 0, "Left Rear Paddle Tire": 0, "Right Rear Paddle Tire": 0, "Spark Plugs": 0, "Fan Belt": 0})


def vw_engine(m, xr, ay, big=False, prefix=""):
    """The air-cooled VW flat four behind the rear axle, crank along x: crankcase, two pairs of finned cylinders lying
    out to each side, heads and valve covers, the tall fan shroud with the generator standing on it, carb on top with
    the round oil-bath air cleaner, distributor, oil cooler, starter; the transaxle sits in front, on the axle line."""
    k = 1.08 if big else 1.0
    cx = xr - 26  # crankcase center
    cy = ay + 2
    m.box(prefix + "Crankcase Body", (cx, cy, 0), (34, 14, 18), SILVER, region=ENGINE, special=1, edge=4, part="Crankcase")
    m.add(prefix + "Crank Pulley", "Round", (cx - 20, cy, 0), (10, 2, 10), DARK, region=ENGINE, rot=(0, 0, 90), smooth=True, part="Fan Belt")
    for sgn, side in ((1, "Left"), (-1, "Right")):
        for j, x in enumerate((cx + 8, cx - 8)):
            for f in range(5):
                m.add(f"{prefix}{side} Cylinder {j + 1} Fin {f + 1}", "Round", (x, cy + 1, sgn * (12 + f * 1.8)), (10.5 * k, 0.8, 10.5 * k), SILVER,
                      region=ENGINE, rot=(90, 0, 0), smooth=True, part=f"{side} Cylinders")
            m.rnd(f"{prefix}{side} Cylinder {j + 1} Barrel", (x, cy + 1, sgn * 15.5), 7 * k, 9, DARK, axis="z", region=ENGINE, part=f"{side} Cylinders")
        m.box(f"{prefix}{side} Head Body", (cx, cy + 1, sgn * 22.5), (30, 11, 4), SILVER, region=ENGINE, edge=1.5, part=f"{side} Cylinder Head")
        m.box(f"{prefix}{side} Valve Cover Pan", (cx, cy, sgn * 25.6), (24, 7, 2.2), (0.75, 0.75, 0.77), region=ENGINE, edge=1, part=f"{side} Valve Cover")
        m.box(f"{prefix}{side} Valve Cover Bail", (cx, cy - 4, sgn * 26.4), (8, 1, 1), CHROME, region=ENGINE, part=f"{side} Valve Cover")
        for j, x in enumerate((cx + 8, cx - 8)):
            m.rnd(f"{prefix}{side} Spark Plug {j + 1}", (x, cy + 6.5, sgn * 22.5), 1.4, 3, WHITE, region=ENGINE, part="Spark Plugs")
        # cylinder tin over the barrels
        m.box(f"{prefix}{side} Cylinder Tin", (cx, cy + 8, sgn * 15), (34, 1.0, 12), ENGINE_TIN, region=ENGINE, edge=0.4, part="Fan Shroud")
    # fan shroud: a wide black housing on top, the fan inlet at the back, the generator standing up through it
    m.shell(prefix + "Fan Shroud Shell", (cx - 2, cy + 9, 0), [(16, 0, 9, 16, 12, 0.8), (0, 0, 13, 20, 14, 0.8), (-14, 0, 12, 18, 13, 0.8),
                                                                 (-18, 0, 9, 12, 9, 0.8)], ENGINE_TIN, region=ENGINE, part="Fan Shroud")
    m.rnd(prefix + "Generator Body", (cx - 12, cy + 24, 0), 9, 16, (0.13, 0.13, 0.14), axis="x", region=ENGINE, part="Generator")
    m.rnd(prefix + "Generator Pulley", (cx - 21, cy + 24, 0), 8, 1.6, DARK, axis="x", region=ENGINE, part="Generator")
    m.tube(prefix + "Fan Belt Loop", [(cx - 21.5, cy + 28, 0), (cx - 21.5, cy + 4.5, 2), (cx - 21.5, cy - 4.5, 0), (cx - 21.5, cy + 4.5, -2),
                                      (cx - 21.5, cy + 28, 0)], 0.9, BLACK, region=ENGINE, part="Fan Belt")
    m.rnd(prefix + "Generator Stand", (cx - 12, cy + 18, 0), 7, 5, SILVER, region=ENGINE, part="Generator")
    m.rnd(prefix + "Carb Body", (cx + 4, cy + 26, 0), 5, 7, ALLOY, region=ENGINE, part="Carburetor")
    m.tube(prefix + "Intake Manifold", [(cx + 4, cy + 22, 0), (cx + 4, cy + 16, 0), (cx + 4, cy + 10, 12), (cx + 4, cy + 4, 18)], 2.2, SILVER,
           region=ENGINE, part="Carburetor")
    m.add(prefix + "Air Cleaner Can", "Round", (cx + 4, cy + 32, 0), (16, 6, 16), BLACK, region=ENGINE, smooth=True, part="Air Cleaner")
    m.rnd(prefix + "Air Cleaner Snorkel", (cx + 12, cy + 32, 0), 4, 8, BLACK, axis="x", region=ENGINE, part="Air Cleaner")
    m.rnd(prefix + "Distributor Body", (cx + 4, cy + 12, -10), 3.6, 6, DARK, region=ENGINE, part="Distributor")
    m.add(prefix + "Distributor Cap", "Ball", (cx + 4, cy + 16, -10), (5, 3, 5), (0.15, 0.15, 0.16), region=ENGINE, smooth=True, part="Distributor")
    m.box(prefix + "Oil Cooler Core", (cx + 14, cy + 14, 6), (3, 7, 8), SILVER, region=ENGINE, finish=GRILLE, part="Oil Cooler")
    m.rnd(prefix + "Starter Body", (xr - 2, cy - 2, -14), 6, 12, (0.15, 0.15, 0.16), axis="x", region=ENGINE, special=2, part="Starter Motor")
    # transaxle on the axle line
    m.add(prefix + "Transaxle Case", "Ball", (xr + 2, ay, 0), (26, 16, 20), SILVER, region=GEAR, smooth=True, part="Transaxle")
    m.box(prefix + "Transaxle Nose", (xr + 18, ay + 1, 0), (10, 8, 8), SILVER, region=GEAR, edge=2, part="Transaxle")
    return cx, cy


def buggy(name, s):
    s = spec(BUGGY, **s)
    xf, xr = s["wb"] / 2, -s["wb"] / 2
    s["axf"], s["axr"] = xf, xr
    R, Rr, tf, tr, W = s["R"], s["Rr"], s["tf"], s["tr"], s["width"]
    st = s["style"]
    m = KindModel(name, "flat4_vw", "car")
    fc = s["frame_color"]
    kw = dict(paint=True, color=(0.7, 0.7, 0.7), region=BODY, smooth=True)
    ay = G + Rr
    fy = G + 14
    # chassis (fixed): the VW floor pan and backbone, or the sand rail's tube frame
    first = len(m.pieces)
    if st == "rail":
        top = G + 104
        for sgn in (1, -1):
            z = sgn * 26
            m.tube(f"{'LR'[sgn < 0]} Lower Frame Rail", [(xf + R + 12, G + 26, z * 0.6), (xf, G + 16, z), (xr + Rr + 6, G + 16, z), (xr - 10, G + 24, z * 0.8),
                                                       (xr - Rr - 18, G + 36, z * 0.7)], 3.2, fc, region=GEAR)
            m.tube(f"{'LR'[sgn < 0]} Upper Frame Rail", [(xf + R + 12, G + 26, z * 0.6), (xf + 4, G + 48, z * 0.9), (xf - R - 20, G + 54, z * 1.05),
                                                       (xr + Rr + 10, G + 56, z * 1.05), (xr - 4, G + 60, z * 0.8), (xr - Rr - 18, G + 36, z * 0.7)], 3.2, fc,
                   region=GEAR)
            m.tube(f"{'LR'[sgn < 0]} Cage Main Hoop Leg", [(xr + Rr + 10, G + 16, z), (xr + Rr + 12, top - 6, z * 0.9), (xr + Rr + 8, top, z * 0.8)], 3.4, fc,
                   region=GEAR)
            m.tube(f"{'LR'[sgn < 0]} Cage A-Pillar", [(xf - R - 20, G + 54, z * 1.05), (xf - R - 46, top, z * 0.85), (xr + Rr + 8, top, z * 0.8)], 3.4, fc,
                   region=GEAR)
            m.tube(f"{'LR'[sgn < 0]} Cage Rear Brace", [(xr + Rr + 10, top - 4, z * 0.85), (xr - 12, G + 60, z * 0.75)], 2.8, fc, region=GEAR)
        for nm, x, y in (("Front Hoop Bar", xf - R - 46, top), ("Main Hoop Bar", xr + Rr + 8, top), ("Dash Bar", xf - R - 20, G + 54),
                         ("Seat Bar", xr + Rr + 10, G + 16), ("Front Cross Bar", xf + R + 12, G + 26), ("Rear Cross Bar", xr - Rr - 18, G + 36)):
            zz = 26 * (0.85 if y == top else 1.05 if x == xf - R - 20 else 1.0 if y == G + 16 else 0.6 if x == xf + R + 12 else 0.7)
            m.tube(nm, [(x, y, zz), (x, y, -zz)], 3.0, fc, region=GEAR)
        m.tube("Cage Roof X", [(xf - R - 46, top, 22), (xr + Rr + 8, top, -20)], 2.4, fc, region=GEAR)
    else:
        pan_x0, pan_x1 = xf - 4, xr + Rr + 6
        m.box("Floor Pan Sheet", ((pan_x0 + pan_x1) / 2, fy, 0), (pan_x0 - pan_x1, 1.6, 2 * W - 6), (0.2, 0.2, 0.21), region=GEAR, finish=GRILLE, edge=0.5)
        m.box("Backbone Tunnel", ((pan_x0 + xr) / 2, fy + 4, 0), (pan_x0 - xr, 7, 9), (0.2, 0.2, 0.21), region=GEAR, edge=2)
        m.tube("Frame Horns", [(xr + 6, fy + 4, 18), (xr - 6, ay + 4, 16), (xr - 6, ay + 4, -16), (xr + 6, fy + 4, -18)], 3.0, (0.2, 0.2, 0.21), region=GEAR)
    fix(m, [p["name"] for p in m.pieces[first:]])
    # wheels
    for where, x, t, rr, w, tread in (("Front", xf, tf, R, s["wf"], s["tread"]), ("Rear", xr, tr, Rr, s["wr"], s["rear_tread"])):
        for sgn, side in ((1, "Left"), (-1, "Right")):
            wheel4(m, f"{side} {where}", x, G + rr, sgn * t, rr, w, rr * 0.55, rim=s["rim_color"], style=s["rim_style"], out=sgn, tread=tread,
                   knobs=16)
    # front suspension: VW beam with trailing arms (Manx, Bug, Imp) or long-travel A-arms (rail)
    if st == "rail":
        for sgn, side in ((1, "Left"), (-1, "Right")):
            kz = sgn * (tf - s["wf"] / 2 - 3)
            for lvl, dy in (("Lower", -5), ("Upper", 6)):
                m.tube(f"{side} Front {lvl} Arm", [(xf + 9, G + R + dy - 2, sgn * 16), (xf, G + R + dy, kz), (xf - 9, G + R + dy - 2, sgn * 16)], 2.6, fc,
                       part=f"{side} Front A-Arms")
            m.box(f"{side} Front Knuckle", (xf, G + R, kz), (5, 13, 3), SILVER, region=GEAR, part=f"{side} Front A-Arms")
            coilover(m, f"{side} Front Shock", (xf - 1, G + R - 3, sgn * (tf - s["wf"] / 2 - 7)), (xf - 4, G + 54, sgn * 20), 4.0, spring=s["spring"])
    else:
        for j, dy in enumerate((-3, 5)):
            m.rnd(f"Front Beam Tube {j + 1}", (xf - 3, G + R + dy, 0), 4.5, 2 * (tf - s["wf"] / 2 - 6), SILVER, axis="z", region=GEAR, part="Front Beam")
        for sgn, side in ((1, "Left"), (-1, "Right")):
            kz = sgn * (tf - s["wf"] / 2 - 3)
            m.box(f"{side} Front Spindle", (xf, G + R, kz), (4.5, 11, 3), SILVER, region=GEAR, part="Front Beam")
            m.tube(f"{side} Trailing Arm", [(xf - 3, G + R - 3, sgn * (tf - s["wf"] / 2 - 6)), (xf + 1, G + R - 2, kz)], 2.6, SILVER, part="Front Beam")
            coilover(m, f"{side} Front Shock", (xf + 1, G + R - 3, sgn * (tf - s["wf"] / 2 - 5)), (xf - 2, G + R + 16, sgn * (tf - s["wf"] / 2 - 8)), 3.4,
                     spring=s["spring"])
    m.box("Steering Box Body", (xf - 5, G + R + 7, -6), (5, 5, 6), DARK, region=GEAR, part="Steering Box")
    for sgn in (1, -1):
        m.tube(f"Tie Rod {'LR'[sgn < 0]}", [(xf - 6, G + R + 4, -4), (xf - 6, G + R + 1, sgn * (tf - s["wf"] / 2 - 4))], 1.6, SILVER, part="Tie Rods")
    # brakes (drums behind the wheels)
    for where, x, t, rr, w in (("Front", xf, tf, R, s["wf"]), ("Rear", xr, tr, Rr, s["wr"])):
        for sgn in (1, -1):
            m.rnd(f"{where} Drum {'LR'[sgn < 0]}", (x, G + rr, sgn * (t - w / 2 - 1.6)), rr * 0.95, 3, (0.4, 0.4, 0.42), axis="z", region=GEAR,
                  part=f"{where} Brakes")
    # rear: swing axles (or the rail's trailing arms) with shocks; engine and transaxle
    for sgn, side in ((1, "Left"), (-1, "Right")):
        m.rnd(f"{side} Axle Tube", (xr, ay, sgn * (tr - s["wr"] / 2) / 2), 4.2, tr - s["wr"] / 2 - 10, SILVER, axis="z", region=GEAR, part=f"{side} Rear Axle")
        if st == "rail":
            m.tube(f"{side} Trailing Arm Plate", [(xr + 40, G + 18, sgn * 24), (xr + 4, ay, sgn * (tr - s["wr"] / 2 - 4))], 4.0, fc,
                   part=f"{side} Rear Trailing Arm")
            coilover(m, f"{side} Rear Shock", (xr + 3, ay + 2, sgn * (tr - s["wr"] / 2 - 5)), (xr + Rr + 6, G + 70, sgn * 22), 4.2, spring=s["spring"])
        else:
            m.tube(f"{side} Spring Plate", [(xr + 28, fy + 4, sgn * (W - 10)), (xr + 2, ay - 1, sgn * (tr - s["wr"] / 2 - 4))], 2.8, SILVER,
                   part=f"{side} Rear Axle")
            coilover(m, f"{side} Rear Shock", (xr + 1, ay - 2, sgn * (tr - s["wr"] / 2 - 6)), (xr + 6, ay + 20, sgn * (tr - s["wr"] / 2 - 10)), 3.4,
                     spring=s["spring"])
    cx, cy = vw_engine(m, xr, ay)
    hx = cx - 20
    m.tube("Header Pipe Run", [(cx + 8, cy - 4, 22), (cx + 8, cy - 9, 14), (hx, cy - 8, 0), (cx + 8, cy - 9, -14), (cx + 8, cy - 4, -22)], 2.6, SILVER,
           region=ENGINE, part="Exhaust Headers")
    m.rnd("Muffler Box", (hx - 4, cy - 6, 0), 9, 34, SILVER, axis="z", region=ENGINE, part="Muffler")
    for sgn in (1, -1):
        m.rnd(f"Tail Pipe {'LR'[sgn < 0]}", (hx - 9, cy - 8, sgn * 8), 2.6, 6, CHROME, axis="x", region=ENGINE, part="Muffler")
    # cockpit: seats, wheel, column, tank, battery
    sx = xr + Rr + (24 if st != "bug" else 30)
    seat_col = (0.15, 0.15, 0.16) if st != "imp" else (0.82, 0.78, 0.68)
    for sgn, side in ((1, "Left"), (-1, "Right")):
        z = sgn * 15
        m.shell(f"{side} Seat Cushion", (sx, fy + 2, z), [(10, 0, 4, 9, 9.5, 1.0), (0, 0, 3.5, 10, 10, 1.0), (-8, 0, 4.5, 10, 10, 1.0)], seat_col, region=BODY,
                part="Seats")
        m.shell(f"{side} Seat Back", (sx - 9, fy + 4, z), [(0, 0, 24, 9.5, 8.5, 1.0), (-2.5, 1, 26, 10, 9, 1.0), (-4.5, 3, 24, 9, 8, 1.0)], seat_col,
                region=BODY, rot=(0, 0, 16), part="Seats")
    wx, wy = sx + 34, G + 54
    _steering_wheel(m, (wx, wy, -15), 15, 40)  # driver on builder -z (the game shows builder +z on the right)
    m.tube("Steering Column Shaft", [(wx, wy, -15), (xf - 5, G + R + 8, -6)], 2.2, SILVER, part="Steering Column")
    m.box("Fuel Tank Body", (xf - 2, G + R + 16, 0), (18, 10, 30), (0.7, 0.7, 0.72), region=ENGINE, edge=2.5, part="Fuel Tank")
    m.box("Battery Box", (sx - 2, fy + 5, 0), (8, 8, 7), BLACK, region=ENGINE, edge=1, part="Battery")
    # bodywork
    if st in ("manx", "imp"):
        nose, hood_back = xf + R + 14, xf - R - 6
        top = G + 2 * R + 8
        m.shell("Hood Shell", (0, 0, 0), [(nose, G + 18, G + 30, W - 18, W - 22, 0.8), (xf + R * 0.5, G + 16, top - 2, W - 8, W - 12, 0.8),
                                          (xf - R * 0.5, G + 16, top + 2, W - 6, W - 10, 0.8), (hood_back, G + 18, top + 4, W - 8, W - 10, 0.8)],
                part="Hood", moves=1, move_amount=60, **kw)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * (tf - 1)
            hw = s["wf"] / 2 + (5 if st == "imp" else 3.5)
            if st == "imp":  # full rounded fenders over each wheel
                fsec = [(xf + R + 10, G + 22, G + 26, hw * 0.8, hw * 0.7, 1.0), (xf + R * 0.6, G + 2 * R + 2, G + 2 * R + 6, hw, hw, 1.0),
                        (xf - R * 0.4, G + 2 * R + 3, G + 2 * R + 7, hw, hw, 1.0), (xf - R - 8, G + 20, G + 2 * R, hw, hw * 0.9, 1.0)]
            else:  # Manx: the tub's flared front fenders, cut away
                fsec = [(xf + R + 6, G + 2 * R - 2, G + 2 * R + 2, hw, hw, 0.8), (xf, G + 2 * R + 2, G + 2 * R + 6, hw, hw, 0.8),
                        (xf - R - 6, G + 2 * R - 4, G + 2 * R + 2, hw, hw, 0.8)]
            m.shell(f"{side} Front Fender Shell", (0, 0, z), fsec, part="Body Tub", **kw)
            # tub side walls with the wheel cut-outs
            side_pts = [(xf - R - 8, fy - 2), (xr + Rr + 2, fy - 2), (xr + Rr - 2, G + 40), (sx - 12, G + 44), (sx + 18, G + 40), (xf - R - 6, G + 2 * R + 4)]
            m.outline(f"{side} Tub Side", side_pts, sgn * (W - 2), sgn * W, **kw, part="Body Tub")
            if st == "imp":
                rsec = [(xr + Rr + 10, G + 26, G + 30, hw * 0.9, hw * 0.8, 1.0), (xr + Rr * 0.5, G + 2 * Rr + 2, G + 2 * Rr + 6, hw + 1, hw + 1, 1.0),
                        (xr - Rr * 0.5, G + 2 * Rr + 2, G + 2 * Rr + 6, hw + 1, hw + 1, 1.0), (xr - Rr - 8, G + 22, G + 28, hw * 0.9, hw * 0.8, 1.0)]
            else:
                rsec = [(xr + Rr + 4, G + 2 * Rr - 4, G + 2 * Rr, hw + 1, hw + 1, 0.8), (xr, G + 2 * Rr, G + 2 * Rr + 4, hw + 1, hw + 1, 0.8),
                        (xr - Rr * 0.4, G + 2 * Rr - 4, G + 2 * Rr, hw + 1, hw + 1, 0.8)]
            m.shell(f"{side} Rear Fender Shell", (0, 0, sgn * (tr - 1)), rsec, part="Body Tub", **kw)
            m.box(f"{side} Headlight Pod", (nose - 6, G + 34, sgn * (W - 16)), (6, 6, 6), CHROME, region=BODY, edge=2.5, part="Headlights")
            m.rnd(f"{side} Headlight Lens", (nose - 2.8, G + 34, sgn * (W - 16)), 5.2, 0.6, LAMP, axis="x", region=BODY, finish=LIGHT, part="Headlights")
            m.box(f"{side} Tail Light", (xr - Rr - (6 if st == "imp" else 2), G + 2 * Rr - 2, sgn * (tr - 1)), (1.4, 3, 4), (0.85, 0.08, 0.06), region=BODY,
                  finish=LIGHT, part="Tail Lights")
        m.shell("Rear Deck Shell", (0, 0, 0), [(sx - 12, G + 38, G + 44, W - 2, W - 4, 0.8), (xr + Rr * 0.4, G + 40, G + 46, W - 4, W - 6, 0.8)],
                part="Body Tub", **kw)
        m.shell("Dash Cowl", (0, 0, 0), [(hood_back + 1, G + 36, G + 2 * R + 12, W - 4, W - 6, 0.6), (hood_back - 8, G + 38, G + 2 * R + 14, W - 4, W - 6, 0.6)],
                part="Body Tub", **kw)
        if st == "imp":
            m.box("Windshield Glass", (hood_back - 10, G + 2 * R + 26, 0), (1.0, 22, 2 * W - 10), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 28),
                  part="Windshield")
            m.tube("Windshield Frame", [(hood_back - 4, G + 2 * R + 14, W - 4), (hood_back - 15, G + 2 * R + 36, W - 5), (hood_back - 15, G + 2 * R + 36, -(W - 5)),
                                        (hood_back - 4, G + 2 * R + 14, -(W - 4))], 1.6, CHROME, region=BODY, part="Windshield")
            m.shell("Rear Deck Lid Shell", (0, 0, 0), [(xr + Rr * 0.3, G + 46, G + 50, W - 6, W - 8, 0.8), (xr - Rr * 0.6, G + 44, G + 48, W - 8, W - 10, 0.8),
                                                       (xr - Rr - 14, G + 34, G + 40, W - 12, W - 14, 0.8)], part="Rear Deck Lid", moves=3, move_amount=70, **kw)
            m.tube("Front Bumper Bar", [(nose + 2, G + 22, W - 6), (nose + 6, G + 22, W - 10), (nose + 6, G + 22, -(W - 10)), (nose + 2, G + 22, -(W - 6))], 2.6,
                   CHROME, region=BODY, part="Front Bumper")
            m.tube("Rear Bumper Bar", [(xr - Rr - 12, G + 26, W - 6), (xr - Rr - 18, G + 26, W - 10), (xr - Rr - 18, G + 26, -(W - 10)),
                                       (xr - Rr - 12, G + 26, -(W - 6))], 2.6, CHROME, region=BODY, part="Rear Bumper")
        else:
            m.tube("Front Bumper Bar", [(nose - 2, G + 18, 16), (nose + 6, G + 20, 12), (nose + 6, G + 20, -12), (nose - 2, G + 18, -16)], 2.6, fc, region=BODY,
                   part="Front Bumper")
    elif st == "bug":
        nose = xf + R + 12
        roof = G + 96
        top_f = G + 2 * R + 10
        # the Beetle's body stays (fixed); a fiberglass front and cut-away rear make it a Baja Bug
        first = len(m.pieces)
        m.shell("Body Cabin", (0, 0, 0), [(xf - R - 4, G + 30, G + 56, W - 2, W - 8, 0.85), (xf - R - 14, G + 30, G + 64, W - 1, W - 6, 0.85),
                                          (sx + 30, G + 30, roof - 6, W, W - 6, 0.95), (sx + 6, G + 30, roof, W, W - 7, 0.95),
                                          (sx - 18, G + 30, roof - 6, W, W - 8, 0.95), (xr + Rr * 0.3, G + 30, G + 66, W - 2, W - 10, 0.9),
                                          (xr - Rr * 0.2, G + 34, G + 54, W - 4, W - 12, 0.85)], **kw)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.outline(f"{side} Running Board", [(xf - R - 6, fy), (xr + Rr + 4, fy), (xr + Rr + 4, fy + 3), (xf - R - 6, fy + 3)], sgn * (W - 1), sgn * (W + 6),
                      color=(0.12, 0.12, 0.13), region=BODY)
            m.add(f"{side} Side Window", "Box", (sx + 6, G + 78, sgn * (W - 4.5)), (40, 12, 0.6), GLASS, region=BODY, finish=GLASSF, rot=(sgn * 8, 0, 0))
            m.add(f"{side} Door Line", "Box", (sx + 20, G + 50, sgn * (W + 0.2)), (0.6, 26, 0.4), BLACK, region=BODY)
        m.add("Windshield Glass", "Box", (sx + 38, G + 80, 0), (0.6, 18, 2 * W - 18), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, 32))
        m.add("Rear Window Glass", "Box", (sx - 24, G + 82, 0), (0.6, 10, 2 * W - 26), GLASS, region=BODY, finish=GLASSF, rot=(0, 0, -40))
        fix(m, [p["name"] for p in m.pieces[first:]])
        m.shell("Fiberglass Hood", (0, 0, 0), [(nose, G + 26, G + 38, W - 18, W - 22, 0.85), (xf + R * 0.4, G + 26, top_f, W - 12, W - 16, 0.9),
                                               (xf - R - 4, G + 30, G + 56, W - 6, W - 10, 0.9)], part="Fiberglass Front", moves=1, move_amount=60, **kw)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            hw = s["wf"] / 2 + 4
            m.shell(f"{side} Fiberglass Fender", (0, 0, sgn * (tf - 1)), [(xf + R + 6, G + 26, G + 32, hw * 0.8, hw * 0.7, 1.0),
                                                                          (xf + R * 0.4, G + 2 * R + 2, G + 2 * R + 7, hw, hw, 1.0),
                                                                          (xf - R * 0.5, G + 2 * R + 3, G + 2 * R + 8, hw, hw, 1.0),
                                                                          (xf - R - 6, G + 30, G + 2 * R + 2, hw, hw * 0.9, 1.0)], part="Fiberglass Front", **kw)
            m.rnd(f"{side} Headlight Bucket", (xf + R * 0.4 + 2, G + 2 * R + 2, sgn * (tf - 1)), 7, 5, (0.7, 0.7, 0.7), axis="x", paint=True,
                  region=BODY, part="Headlights")
            m.rnd(f"{side} Headlight Lens", (xf + R * 0.4 + 4.8, G + 2 * R + 2, sgn * (tf - 1)), 6, 0.6, LAMP, axis="x", region=BODY, finish=LIGHT,
                  part="Headlights")
            hr = s["wr"] / 2 + 3
            m.shell(f"{side} Rear Flare", (0, 0, sgn * (tr - 1)), [(xr + Rr + 6, G + 32, G + 38, hr * 0.8, hr * 0.7, 1.0), (xr + Rr * 0.3, G + 2 * Rr + 1, G + 2 * Rr + 5, hr, hr, 1.0),
                                                                   (xr - Rr * 0.4, G + 2 * Rr - 2, G + 2 * Rr + 3, hr, hr, 1.0)], part="Rear Fender Flares", **kw)
            m.box(f"{side} Tail Light", (xr - Rr * 0.4, G + 2 * Rr + 1, sgn * (tr + 1)), (3, 3, 2), (0.85, 0.08, 0.06), region=BODY, finish=LIGHT,
                  part="Tail Lights")
        m.tube("Front Bumper Bar", [(nose - 4, G + 22, W - 6), (nose + 6, G + 24, W - 12), (nose + 8, G + 36, W - 14), (nose + 8, G + 36, -(W - 14)),
                                    (nose + 6, G + 24, -(W - 12)), (nose - 4, G + 22, -(W - 6))], 3.0, fc, region=BODY, part="Front Bumper")
        m.tube("Rear Bumper Bar", [(xr - 30, G + 30, W - 10), (xr - 46, G + 32, W - 14), (xr - 46, G + 32, -(W - 14)), (xr - 30, G + 30, -(W - 10))], 3.0, fc,
               region=BODY, part="Rear Bumper")
    else:  # rail: aluminum nose and floor, spare tire on the back
        m.shell("Front Panel Shell", (0, 0, 0), [(xf + R + 14, G + 26, G + 32, 12, 10, 0.4), (xf + 4, G + 22, G + 46, 18, 16, 0.4), (xf - R - 16, G + 22, G + 52, 22, 20, 0.4)],
                (0.72, 0.74, 0.78), region=BODY, finish=13, part="Front Panel")
        m.box("Floor Sheet", ((xf - R - 16 + xr + Rr + 10) / 2, G + 15, 0), (xf - R - 16 - (xr + Rr + 10), 1.0, 50), (0.72, 0.74, 0.78), region=GEAR, finish=13,
              part="Floor Panels")
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.box(f"{side} Headlight Body", (xf + 6, G + 50, sgn * 12), (5, 6, 7), BLACK, region=BODY, edge=1.5, part="Headlights")
            m.box(f"{side} Headlight Lens", (xf + 8.6, G + 50, sgn * 12), (0.4, 5, 6), LAMP, region=BODY, finish=LIGHT, part="Headlights")
            m.box(f"{side} Tail Light", (xr - Rr - 18, G + 38, sgn * 16), (1.4, 3, 4), (0.85, 0.08, 0.06), region=BODY, finish=LIGHT, part="Tail Lights")
        m.add("Spare Tire Casing", "Round", (xr - 8, G + 80, 0), (2 * Rr * 0.9, s["wr"] * 0.8, 2 * Rr * 0.9), (0.15, 0.15, 0.16), region=BODY, smooth=True,
              rot=(0, 0, 70), finish=3, part="Spare Tire")
        m.add("Spare Tire Rim", "Round", (xr - 7.4, G + 80, 0), (Rr, s["wr"] * 0.82, Rr), s["rim_color"], region=BODY, smooth=True, rot=(0, 0, 70),
              part="Spare Tire")
    m.s, m.sx, m.fy, m.wheel_xy, m.wheel_z, m.engine_c = s, sx, fy, (wx, wy), -15.0, (cx, cy)
    return m


def buggy_upgrades(m):
    s, sx, fy = m.s, m.sx, m.fy
    st, xf, xr, R, Rr, W = s["style"], s["axf"], s["axr"], s["R"], s["Rr"], s["width"]
    cx, cy = m.engine_c
    ups = []
    # racing exhaust: a 4-into-1 header to a single chrome stinger
    hx = cx - 20
    m.tube("Racing Header Run", [(cx + 8, cy - 4, 22), (cx + 6, cy - 10, 12), (hx + 2, cy - 9, 2), (cx + 6, cy - 10, -12), (cx + 8, cy - 4, -22)], 2.8,
           CHROME, region=ENGINE, part="Racing Exhaust")
    m.tube("Racing Stinger Pipe", [(hx + 2, cy - 9, 2), (hx - 6, cy - 4, 2), (hx - 14, cy + 8, 2)], 3.4, CHROME, region=ENGINE, part="Racing Exhaust")
    m.rnd("Racing Stinger Tip", (hx - 15, cy + 10, 2), 4.6, 4, CHROME, region=ENGINE, rot=(0, 0, 35), part="Racing Exhaust")
    ups.append("Racing Exhaust")
    for sgn in (1, -1):  # dual carbs on their own manifolds, a pod filter on each
        m.rnd(f"Dual Carb {'LR'[sgn < 0]}", (cx + 2, cy + 18, sgn * 14), 5, 6, ALLOY, region=ENGINE, part="Dual Carbs")
        m.tube(f"Dual Carb Manifold {'LR'[sgn < 0]}", [(cx + 2, cy + 15, sgn * 14), (cx + 2, cy + 6, sgn * 18)], 2.2, SILVER, region=ENGINE, part="Dual Carbs")
        m.rnd(f"Pod Filter {'LR'[sgn < 0]}", (cx + 2, cy + 23.5, sgn * 14), 7, 5, (0.75, 0.12, 0.10), region=ENGINE, finish=1, part="Performance Air Filter")
    m.tube("Dual Carb Linkage", [(cx + 2, cy + 20, 14), (cx + 2, cy + 20, -14)], 0.7, CHROME, region=ENGINE, part="Dual Carbs")
    ups += ["Dual Carbs", "Performance Air Filter"]
    for sgn, side in ((1, "Left"), (-1, "Right")):  # high-back bucket seats
        m.shell(f"{side} Bucket Shell", (sx - 1, fy + 2, sgn * 15), [(10, 0, 5, 9, 10, 1.0), (0, 0, 5, 11, 11, 1.0), (-8, 0, 34, 11, 10, 1.0),
                                                                     (-11, 5, 36, 10, 9, 1.0)], (0.10, 0.10, 0.11), region=BODY, part="Bucket Seats")
    ups.append("Bucket Seats")
    # big-bore kit: fatter barrels over the stock ones
    for p in [p for p in m.pieces if p.get("part") in ("Left Cylinders", "Right Cylinders") and "Barrel" in p["name"]]:
        q = dict(p)
        q["name"] = p["name"].replace("Barrel", "Big-Bore Barrel")
        q["size"] = [round(p["size"][0] * 1.12, 2), p["size"][1], round(p["size"][2] * 1.12, 2)]
        q["color"] = list(BLACK)
        q["part"] = "Big-Bore Kit"
        m.pieces.append(q)
    ups.append("Big-Bore Kit")
    # sand flag on a whip, light bar, paddles
    top = G + (104 if st == "rail" else 70)
    m.tube("Whip Flag Pole", [(xr - Rr + 2, top, -(W - 8)), (xr - Rr + 2, top + 80, -(W - 8))], 0.8, (0.95, 0.95, 0.95), region=BODY, part="Whip Flag")
    m.add("Whip Flag Pennant", "Box", (xr - Rr - 3, top + 75, -(W - 8)), (10, 7, 0.3), (0.95, 0.42, 0.06), region=BODY, part="Whip Flag")
    ups.append("Whip Flag")
    lb_x, lb_y = (xf - R - 46, G + 108) if st == "rail" else (xf - R - 2, G + 2 * R + 18)
    m.box("Light Bar Body", (lb_x, lb_y, 0), (3, 3, 2 * W - 20), BLACK, region=BODY, part="Light Bar")
    for j in range(6):
        m.box(f"Light Bar LED {j + 1}", (lb_x + 1.6, lb_y, (j - 2.5) * (2 * W - 26) / 6), (0.4, 2, 3), LAMP, region=BODY, finish=LIGHT, part="Light Bar")
    ups.append("Light Bar")
    for sgn, side in ((1, "Left"), (-1, "Right")):
        wheel4(m, f"{side} Rear", xr, G + Rr, sgn * s["tr"], Rr + 0.6, s["wr"] + 1, Rr * 0.55, rim=s["rim_color"], style=s["rim_style"], out=sgn,
               tread="paddle", part=f"_paddle_{side}", tyre_part=f"{side} Rear Paddle Tire")
    m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_paddle_")]
    ups += ["Left Rear Paddle Tire", "Right Rear Paddle Tire"]
    if st != "rail":  # a full roll cage over the tub or the bug
        cf, cr, ch = sx + 40, sx - 14, G + (100 if st != "bug" else 104)
        fc = s["frame_color"]
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * (W - 6)
            m.tube(f"{side} Cage Hoop Leg", [(cr, fy + 4, z), (cr, ch - 6, z * 0.95), (cr - 2, ch, z * 0.9)], 3.2, fc, part="Full Roll Cage")
            m.tube(f"{side} Cage Front Leg", [(cf + 6, G + 2 * R + 4, z), (cf - 10, ch, z * 0.9), (cr - 2, ch, z * 0.9)], 3.0, fc, part="Full Roll Cage")
            m.tube(f"{side} Cage Rear Stay", [(cr, ch - 8, z * 0.9), (xr - 4, G + 2 * Rr + 4, z * 0.8)], 2.6, fc, part="Full Roll Cage")
        m.tube("Cage Hoop Bar", [(cr - 2, ch, W - 6.5), (cr - 2, ch, -(W - 6.5))], 3.0, fc, part="Full Roll Cage")
        m.tube("Cage Front Bar", [(cf - 10, ch, W - 6.5), (cf - 10, ch, -(W - 6.5))], 3.0, fc, part="Full Roll Cage")
        ups.append("Full Roll Cage")
    else:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.tube(f"{side} Nerf Bar", [(xf - R - 4, G + 18, sgn * 26), (xf - R - 8, G + 18, sgn * (s["tf"] - 2)), (xr + Rr + 8, G + 18, sgn * (s["tr"] - 4)),
                                        (xr + Rr + 4, G + 18, sgn * 26)], 2.8, SILVER, region=BODY, part="Nerf Bars")
        ups.append("Nerf Bars")
    full_range(m, ups)
    return ups


def _part_pieces(m, part):
    return [p for p in m.pieces if (p.get("part") or p["name"]) == part and not p.get("node", "").startswith("$0")]


def _copy_as(m, stock, up, color, scale=1.0):
    import copy
    src = _part_pieces(m, stock)
    for p in src:
        q = copy.deepcopy(p)
        q["name"] = f"{up} {p['name']}" if p["name"] != stock else up
        q.pop("node", None)
        q["part"] = up
        q["color"] = list(color)
        q["paint"] = False
        if scale != 1.0:
            q["size"] = [round(v * scale, 2) for v in q["size"]]
        m.pieces.append(q)
    return bool(src)


# Upgrades that swap with a stock part (full_range): they stand where it stood (buggy_rules copies its rules).
RANGE_SWAPS = [("Oil Cooler", "Big Oil Cooler"), ("Front Brakes", "Disc Brake Kit"), ("Front Bumper", "Tube Bumper")]
BUGGY_PRICES.update({"Fuel Pump": (10, 60), "Big Oil Cooler": (30, 170), "Disc Brake Kit": (60, 340), "Tube Bumper": (30, 180),
                     "Hood Pins": (5, 30), "Tow Hitch": (15, 90)})
# What a VW-powered buggy can't sensibly have (tools/kitcheck.py skip reasons, car.json "kit_skip").
AIR_COOLED = "an air-cooled VW flat four: no radiator or water pump"
KIT_SKIP = {"Radiator": AIR_COOLED, "Water pump": AIR_COOLED,
            "Oil pan": "a VW flat four has no oil pan: the sump is part of the crankcase",
            "Doors": "an open dune buggy: no doors", "Aero": "a dune buggy: no aero parts",
            "Glass": "an open dune buggy: no glass to tint"}


def full_range(m, ups):
    """The full parts range (Fett, 2026-12-13): the VW fuel pump, a bigger oil cooler, a front disc brake kit, a tube
    bumper (or bolt-on front hoop), hood pins and a tow hitch, plus kit_skip reasons for what an open, air-cooled buggy
    can't have."""
    s, xf, xr, R, Rr, W = m.s, m.s["axf"], m.s["axr"], m.s["R"], m.s["Rr"], m.s["width"]
    cx, cy = m.engine_c
    # stock: the mechanical fuel pump on the crankcase, next to the distributor
    m.rnd("Fuel Pump Body", (cx + 6, cy + 10, -4), 2.6, 4, DARK, region=ENGINE, part="Fuel Pump")
    m.tube("Fuel Pump Line", [(cx + 6, cy + 12, -4), (cx + 10, cy + 16, -2)], 0.7, BLACK, region=ENGINE, part="Fuel Pump")
    if _copy_as(m, "Oil Cooler", "Big Oil Cooler", (0.14, 0.14, 0.15), scale=1.25):
        ups.append("Big Oil Cooler")
    if _copy_as(m, "Front Brakes", "Disc Brake Kit", (0.75, 0.12, 0.10)):
        ups.append("Disc Brake Kit")
    if _copy_as(m, "Front Bumper", "Tube Bumper", s["frame_color"], scale=1.08):
        ups.append("Tube Bumper")
    else:  # no stock bumper (sand rail): a bolt-on front hoop
        m.tube("Tube Bumper Hoop", [(xf + R + 4, G + 18, W - 14), (xf + R + 10, G + 20, W - 18), (xf + R + 10, G + 20, -(W - 18)),
                                    (xf + R + 4, G + 18, -(W - 14))], 2.8, s["frame_color"], region=BODY, part="Tube Bumper")
        ups.append("Tube Bumper")
    front = next((p for p in ("Hood", "Fiberglass Front", "Front Panel") if _part_pieces(m, p)), None)
    if front:
        lo = [min(q["pos"][i] for q in _part_pieces(m, front)) for i in range(3)]
        hi = [max(q["pos"][i] + q["size"][i] / 2 for q in _part_pieces(m, front)) for i in range(3)]
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.rnd(f"{side} Hood Pin", (hi[0] - 2, hi[1] + 0.6, sgn * min(10.0, max(4.0, hi[2] * 0.6))), 1.2, 1.4, CHROME, region=BODY,
                  part="Hood Pins")
        ups.append("Hood Pins")
    m.box("Tow Hitch Receiver", (xr - Rr - 14, G + 16, 0), (8, 3, 3), BLACK, region=BODY, edge=0.6, part="Tow Hitch")
    m.rnd("Tow Hitch Ball", (xr - Rr - 18.5, G + 18, 0), 1.6, 2, CHROME, region=BODY, part="Tow Hitch")
    ups.append("Tow Hitch")
    m.kit_skip = dict(KIT_SKIP)
    if not _part_pieces(m, "Windshield"):
        m.kit_skip["Windshield"] = "an open dune buggy: no windshield"
    if not any(_part_pieces(m, b) for b in ("Front Bumper", "Rear Bumper")):
        m.kit_skip["Bumpers"] = "a sand rail: its tube frame is the bumper"
    if not front:
        m.kit_skip["Hood"] = "a sand rail: no hood"


def buggy_rules(m, ups):
    swaps = [("Muffler", ["Racing Exhaust"]), ("Exhaust Headers", ["Racing Exhaust"]), ("Carburetor", ["Dual Carbs"]),
             ("Air Cleaner", ["Performance Air Filter"]), ("Seats", ["Bucket Seats"]),
             ("Left Rear Tire", ["Left Rear Paddle Tire"]), ("Right Rear Tire", ["Right Rear Paddle Tire"])]
    deps = wheel_deps() + [
        ("Left Front Wheel", "attach", ["Front Beam", "Left Front A-Arms"]), ("Right Front Wheel", "attach", ["Front Beam", "Right Front A-Arms"]),
        ("Front Beam", "remove", ["Left Front Wheel", "Right Front Wheel", "Left Front Shock", "Right Front Shock", "Tie Rods", "Front Brakes"]),
        ("Left Front A-Arms", "remove", ["Left Front Wheel", "Left Front Shock"]), ("Right Front A-Arms", "remove", ["Right Front Wheel", "Right Front Shock"]),
        ("Front Brakes", "remove", ["Left Front Wheel", "Right Front Wheel"]), ("Rear Brakes", "remove", ["Left Rear Wheel", "Right Rear Wheel"]),
        ("Left Rear Axle", "remove", ["Left Rear Wheel", "Left Rear Shock", "Rear Brakes"]), ("Right Rear Axle", "remove", ["Right Rear Wheel", "Right Rear Shock", "Rear Brakes"]),
        ("Left Rear Wheel", "attach", ["Left Rear Axle"]), ("Right Rear Wheel", "attach", ["Right Rear Axle"]),
        ("Left Rear Trailing Arm", "remove", ["Left Rear Axle", "Left Rear Shock"]), ("Right Rear Trailing Arm", "remove", ["Right Rear Axle", "Right Rear Shock"]),
        ("Transaxle", "remove", ["Left Rear Axle", "Right Rear Axle", "Starter Motor", "Crankcase"]),
        ("Crankcase", "remove", ["Left Cylinders", "Right Cylinders", "Big-Bore Kit", "Fan Shroud", "Distributor", "Oil Cooler", "Fan Belt"]),
        ("Left Cylinders", "remove", ["Left Cylinder Head"]), ("Right Cylinders", "remove", ["Right Cylinder Head"]),
        ("Left Cylinder Head", "remove", ["Left Valve Cover", "Spark Plugs", "Exhaust Headers", "Racing Exhaust", "Carburetor", "Dual Carbs"]),
        ("Right Cylinder Head", "remove", ["Right Valve Cover", "Spark Plugs", "Exhaust Headers", "Racing Exhaust", "Carburetor", "Dual Carbs"]),
        ("Fan Shroud", "remove", ["Generator", "Carburetor", "Dual Carbs"]), ("Generator", "remove", ["Fan Belt"]),
        ("Carburetor", "remove", ["Air Cleaner"]), ("Dual Carbs", "remove", ["Performance Air Filter"]),
        ("Air Cleaner", "attach", ["Carburetor"]), ("Performance Air Filter", "attach", ["Dual Carbs"]),
        ("Exhaust Headers", "remove", ["Muffler"]), ("Muffler", "attach", ["Exhaust Headers"]),
        ("Steering Box", "remove", ["Tie Rods", "Steering Column"]), ("Steering Column", "remove", ["Steering Wheel"]),
        ("Fuel Tank", "remove", ["Hood", "Fiberglass Front", "Front Panel"]), ("Battery", "remove", ["Seats", "Bucket Seats"]),
        ("Hood", "remove", ["Headlights"]), ("Fiberglass Front", "remove", ["Headlights", "Front Bumper"]),
        ("Body Tub", "remove", ["Seats", "Bucket Seats", "Hood", "Windshield", "Rear Deck Lid", "Tail Lights", "Full Roll Cage", "Headlights"]),
        ("Rear Fender Flares", "remove", ["Tail Lights"]), ("Whip Flag", "attach", ["Rear Bumper"]),
        ("Light Bar", "attach", ["Hood", "Fiberglass Front", "Front Panel"]), ("Muffler", "remove", ["Spare Tire"]),
    ]
    import opencab  # the INTERIOR tab set (gauges, floor mats, seat covers, harness)
    oc = opencab.add(m, "buggy")
    rules = add_rules(m, swaps + oc["swaps"], deps + oc["deps"], set(ups) | set(oc["ups"]), bolts=dict(BUGGY_BOLTS, **oc["bolts"]),
                      prices=dict(BUGGY_PRICES, **oc["prices"]))
    opencab.mark(m)
    for stock, up in RANGE_SWAPS:  # the swap upgrades take the stock part's place in every rule
        if stock in rules and up in rules:
            bit = next(b for b in range(64) if not any(int(r.get("mutex", 0)) >> b & 1 for r in rules.values()))
            rules[stock]["mutex"] = int(rules[stock].get("mutex", 0)) | 1 << bit
            rules[up]["mutex"] = int(rules[up].get("mutex", 0)) | 1 << bit
            for k in ("attach", "remove"):
                if rules[stock].get(k):
                    rules[up][k] = list(rules[stock][k])
            for n, r in rules.items():
                if n != up and stock in r.get("remove", []) and up not in r["remove"]:
                    r["remove"].append(up)
    hosts = [("Fuel Pump", "Crankcase"), ("Tow Hitch", "Rear Bumper")]
    hosts.append(("Hood Pins", next((h for h in ("Hood", "Fiberglass Front", "Front Panel") if h in rules), None)))
    if "Front Bumper" not in rules:  # the bolt-on hoop of a sand rail sits on its front panel
        hosts.append(("Tube Bumper", "Front Panel"))
    for part, host in hosts:  # goes on its host; the host can't come off under it
        if part in rules and host in rules:
            rules[part].setdefault("attach", []).append(host)
            rules[host].setdefault("remove", []).append(part)
    return rules
