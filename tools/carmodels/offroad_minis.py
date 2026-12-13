"""Minibikes (bike kind, ids 542-549): the 1970s backyard classics (Rupp, Taco), today's pull-start pit bikes (Baja
Doodle Bug, Coleman CT200U) and Honda's little Z50 Monkey. Units as the cars: 64 per meter, +x front, +z left.

minibike(name, sound, spec) builds the stock bike; mini_upgrades adds the upgrades (six or more); mini_rules the order
of work. Small horizontal-shaft engines come from offroadkit.small_engine; the Z50 has its own little OHC single with
the cylinder lying forward.
"""
import math

from offroadkit import (KindModel, G, BLACK, DARK, CHROME, WHITE, LAMP, LIGHT, ENGINE, BODY, GEAR, SILVER, ALLOY,
                        RED_SPRING, wheel4, coilover, rack, small_engine, add_rules, lamp, grips_and_levers)
from bikekit import fix, fender, common_deps

MINI = dict(
    wb=60.0, R=10.5, Rr=None, wf=8.0, wr=9.0, head=(22.0, 38.0), rake=22.0, bar_y=58.0, bar_w=17.0, seat=(-14.0, 31.0, 30.0),
    engine="small", big=False, fork="rigid", rear="rigid", tread="turf", fenders="none", lights=False, rim_style="steel",
    rim_color=SILVER, engine_color=(0.62, 0.10, 0.08), spring=CHROME, kickstand=True, bars="high", fat=False, folding=False,
    frame="loop", seat_style="pad", seat_color=(0.15, 0.15, 0.16), rear_rack=False, front_plate=False, crossbar=False,
    skid=False,
)

MINI_PRICES = {
    "Engine Block": (40, 230), "Cylinder Head": (15, 90), "Recoil Starter": (6, 35), "Engine Shroud": (8, 45), "Air Filter": (3, 18),
    "Carburetor": (12, 70), "Muffler": (8, 50), "Exhaust Headers": (8, 50), "Fuel Tank": (12, 80), "Spark Plug": (2, 8),
    "Clutch": (12, 60), "Chain": (6, 30), "Sprockets": (6, 35), "Rear Brake": (10, 60), "Fork Legs": (20, 120),
    "Triple Clamp": (10, 60), "Handlebars": (8, 50), "Seat": (10, 70), "Front Fender": (8, 50), "Rear Fender": (8, 55), "License Plate": (4, 20), "Skid Plate": (8, 45),
    "Headlight": (8, 45), "Tail Light": (4, 25), "Kickstand": (3, 15), "Swingarm": (20, 110), "Rear Shocks": (15, 90),
    "Front Wheel": (12, 70), "Rear Wheel": (14, 80), "Front Tire": (6, 35), "Rear Tire": (7, 40), "Crankcase": (60, 300),
    "Cylinder": (20, 110), "Kick Lever": (4, 20), "Spark Plugs": (2, 8), "Air Cleaner": (4, 25), "Chain Guard": (4, 25),
    # upgrades
    "Front Knobby Tire": (8, 45), "Rear Knobby Tire": (9, 50), "Big Carb": (20, 110), "Performance Air Filter": (4, 25),
    "Header Pipe": (15, 90), "Padded Seat": (15, 90), "Sissy Bar": (12, 70), "Chrome Fenders": (20, 120), "Headlight Kit": (12, 70),
}

MINI_BOLTS = {
    "Engine Block": 4, "Cylinder Head": 4, "Recoil Starter": 3, "Engine Shroud": 3, "Air Filter": 1, "Carburetor": 2, "Muffler": 2,
    "Exhaust Headers": 2, "Fuel Tank": 2, "Spark Plug": 0, "Clutch": 1, "Chain": 1, "Sprockets": ("ring", 4), "Rear Brake": 2,
    "Fork Legs": 2, "Triple Clamp": 2, "Handlebars": 4, "Seat": 2, "Front Fender": 2, "Rear Fender": 2, "License Plate": 2, "Skid Plate": 3, "Headlight": 2,
    "Tail Light": 2, "Kickstand": 1, "Swingarm": 2, "Rear Shocks": 4, "Front Wheel": ("axle", 1), "Rear Wheel": ("axle", 1),
    "Front Tire": 0, "Rear Tire": 0, "Crankcase": 6, "Cylinder": 4, "Kick Lever": 1, "Spark Plugs": 0, "Air Cleaner": 2,
    "Chain Guard": 2, "Valve Cover": 2,
    "Front Knobby Tire": 0, "Rear Knobby Tire": 0, "Big Carb": 2, "Performance Air Filter": 1, "Header Pipe": 2, "Padded Seat": 2,
    "Sissy Bar": 2, "Chrome Fenders": 4, "Headlight Kit": 2,
}


def _z50_engine(m, x, y):
    """Honda's 49 cc OHC single: the cylinder lies almost flat, pointing forward; kick start on the right, the carb under
    the cylinder, a high chrome exhaust with a heat shield on the right."""
    m.add("Crankcase Body", "Ball", (x, y, 0), (17, 14, 11), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.rnd("Clutch Cover", (x - 2, y, -6), 11, 1.6, SILVER, axis="z", region=ENGINE, part="Crankcase")
    m.rnd("Stator Cover", (x + 1, y, 6), 8, 1.6, SILVER, axis="z", region=ENGINE, part="Crankcase")
    for k in range(6):
        m.add(f"Cylinder Fin {k + 1}", "Round", (x + 10 + k * 1.3, y + 3, 0), (8.5, 0.6, 8.5), SILVER, region=ENGINE, rot=(0, 0, 80),
              smooth=True, part="Cylinder")
    m.rnd("Barrel Core", (x + 13, y + 3, 0), 5.5, 9, DARK, axis="x", region=ENGINE, part="Cylinder")
    m.box("Head Body", (x + 19.5, y + 3.6, 0), (3.5, 8.5, 8.5), SILVER, region=ENGINE, rot=(0, 0, -10), edge=1, part="Cylinder Head")
    m.box("Cam Cover Body", (x + 21.6, y + 4, 0), (1.4, 5, 5), SILVER, region=ENGINE, edge=0.5, part="Valve Cover")
    m.rnd("Spark Plug Body", (x + 18, y + 8.2, 0), 1.2, 2.4, WHITE, region=ENGINE, part="Spark Plugs")
    m.rnd("Carb Body", (x + 11, y - 3, 3), 3.2, 3.6, ALLOY, axis="z", region=ENGINE, part="Carburetor")
    m.box("Air Cleaner Box", (x + 2, y + 9, 3), (8, 6, 6), BLACK, region=ENGINE, edge=1.4, part="Air Cleaner")
    m.tube("Kick Lever Arm", [(x - 4, y + 1, -7), (x - 10, y + 5, -8), (x - 14, y + 6, -8.5)], 1.4, CHROME, region=ENGINE, special=2,
           part="Kick Lever")
    return (x + 21, y + 1, -3), (x - 3, y - 1, -6.5)


def minibike(name, sound, s):
    s = dict(MINI, **s)
    s["Rr"] = s["Rr"] or s["R"]
    xf, xr = s["wb"] / 2, -s["wb"] / 2
    s["axf"], s["axr"] = xf, xr
    R, Rr = s["R"], s["Rr"]
    m = KindModel(name, sound, "bike")
    hx, hy = s["head"][0], G + s["head"][1]
    sx, sy, sl = s["seat"][0], G + s["seat"][1], s["seat"][2]
    paint = dict(paint=True, color=(0.7, 0.7, 0.7), region=FRAME_REGION)
    # frame (fixed, painted): two lower rails cradling the engine, a top tube from the head under the seat to the axle
    first = len(m.pieces)
    m.rnd("Head Tube", (hx, hy, 0), 3.2, 9, (0.7, 0.7, 0.7), rot=(0, 0, s["rake"]), paint=True, region=GEAR)
    low = G + (6 if s["fat"] else 7)
    m.tube_pair("Frame Lower Rail", [(hx - 1, hy - 3, 2), (hx - 6, low + 8, 5), (6, low, 6), (xr + 10, low + 1, 6), (xr + 1, G + Rr, 5)], 2.6,
                **paint)
    if s["frame"] == "step":  # step-through: the top tube dives down to the engine and back up under the seat
        m.tube("Frame Top Tube", [(hx - 1, hy + 2, 0), (hx - 8, low + 16, 0), (sx + sl / 2 + 4, low + 14, 0), (sx + sl / 2, sy - 5, 0),
                                  (sx - sl / 2, sy - 5, 0), (xr + 2, G + Rr + 2, 0)], 3.0, **paint)
    elif s["frame"] == "box":  # square-tube look: straight runs and sharp bends
        m.tube("Frame Top Tube", [(hx - 1, hy + 2, 0), (hx - 4, sy - 2, 0), (sx + sl / 2 + 2, sy - 5, 0), (sx - sl / 2, sy - 5, 0), (xr - 2, sy - 5, 0),
                                  (xr + 2, G + Rr + 2, 0)], 2.6, **paint)
        m.tube_pair("Frame Down Brace", [(hx - 4, sy - 2, 1), (2, low + 2, 6)], 2.2, **paint)
    else:
        m.tube("Frame Top Tube", [(hx - 1, hy + 2, 0), (sx + sl / 2 + 2, sy - 5, 0), (sx - sl / 2, sy - 5, 0), (xr + 2, G + Rr + 2, 0)], 2.8, **paint)
    m.tube_pair("Frame Seat Stay", [(sx + sl / 2 - 2, sy - 5, 1), (xr + 1, G + Rr, 5)], 2.0, **paint)
    m.box("Engine Plate", (0, low + 1.4, 0), (24, 1.2, 12), (0.7, 0.7, 0.7), paint=True, region=GEAR, edge=0.4)
    fix(m, [p["name"] for p in m.pieces[first:]])
    # wheels
    for where, x, rr, w in (("Front", xf, R, s["wf"]), ("Rear", xr, Rr, s["wr"])):
        wheel4(m, where, x, G + rr, 0, rr, w, rr * 0.55, rim=s["rim_color"], style=s["rim_style"], out=1, tread=s["tread"], knobs=12,
               lugs=3, part=f"{where} Wheel", tyre_part=f"{where} Tire")
    # fork and bars
    a = math.radians(s["rake"])
    for side, z in (("Left", s["wf"] / 2 + 1.8), ("Right", -(s["wf"] / 2 + 1.8))):
        m.tube(f"{side} Fork Leg", [(hx + 1.5, hy - 2, z * 0.8), (xf, G + R, z)], 2.4 if s["fork"] == "tele" else 2.0, CHROME if s["fork"] == "tele" else (0.7, 0.7, 0.7),
               paint=s["fork"] != "tele", part="Fork Legs")
        if s["fork"] == "tele":
            mx, my = (hx + 1.5 + xf) / 2, (hy - 2 + G + R) / 2
            for k in range(5):
                m.add(f"{side} Fork Spring {k + 1}", "Round", (mx + (k - 2) * 1.6 * math.sin(a), my + (k - 2) * 1.6 * math.cos(a), z),
                      (3.6, 0.6, 3.6), CHROME, region=GEAR, rot=(0, 0, s["rake"]), smooth=True, part="Fork Legs")
    m.box("Triple Clamp Top", (hx - 1, hy + 4, 0), (4, 1.6, s["wf"] + 6), SILVER, region=GEAR, edge=0.5, part="Triple Clamp")
    m.box("Triple Clamp Bottom", (hx + 1, hy - 4, 0), (4, 1.6, s["wf"] + 6), SILVER, region=GEAR, edge=0.5, part="Triple Clamp")
    bx, by, bw = hx - 6, G + s["bar_y"], s["bar_w"]
    if s["bars"] == "high":
        bpts = [(hx - 1, hy + 5, 3), (hx - 2, by - 4, 6), (bx, by, bw - 2), (bx - 2, by, bw)]
    else:  # low, flat bars (the Z50's fold down)
        bpts = [(hx - 1, hy + 5, 3), (hx - 3, by - 1, 7), (bx, by, bw)]
    m.tube_pair("Handlebar Half", bpts, 2.0, color=CHROME, part="Handlebars")
    grips_and_levers(m, "Handlebars", bx - 1, by, bw + 3)
    # seat
    ss = s["seat_style"]
    if ss == "banana":  # long seat that kicks up at the back
        secs = [(sl / 2 + 2, -2, 1.5, 5, 4.5, 1.0), (sl / 4, -2.5, 2.5, 6.5, 6, 1.0), (-sl / 4, -2.5, 3.5, 6.5, 6, 1.0), (-sl / 2 - 2, -1, 7, 5, 4.5, 1.0)]
    elif ss == "square":  # flat square pad
        secs = [(sl / 2, -2, 3, 7, 7, 0.25), (-sl / 2, -2, 3, 7, 7, 0.25)]
    else:
        secs = [(sl / 2, -2, 1.5, 6, 5.5, 1.0), (sl / 4, -2.5, 3, 7, 6.5, 1.0), (-sl / 4, -2.5, 3, 7, 6.5, 1.0), (-sl / 2, -2, 2, 6, 5, 1.0)]
    m.shell("Seat Cushion", (sx, sy, 0), secs, s["seat_color"], region=BODY, part="Seat")
    if ss == "banana":
        m.tube("Seat Grab Loop", [(sx - sl / 2 + 4, sy - 3, 6), (sx - sl / 2 - 4, sy + 6, 4), (sx - sl / 2 - 4, sy + 6, -4), (sx - sl / 2 + 4, sy - 3, -6)],
               1.4, CHROME, region=BODY, part="Seat")
    if s["crossbar"]:
        m.tube("Handlebar Crossbar", [(bx - 1, by - 4, bw - 5), (bx - 1, by - 4, -(bw - 5))], 1.6, CHROME, region=BODY, part="Handlebars")
        m.box("Crossbar Pad", (bx - 1, by - 4, 0), (3.4, 3.4, 8), BLACK, region=BODY, edge=1.0, part="Handlebars")
    m.box("Seat Pan", (sx, sy - 3.5, 0), (sl - 2, 1.2, 11), DARK, region=BODY, part="Seat")
    # engine, exhaust, drive
    if s["engine"] == "z50":
        ex, ey = 2.0, low + 10
        port, out_pt = _z50_engine(m, ex, ey)
        m.tube("Exhaust Header Pipe", [port, (port[0] + 2, port[1] - 4, -5), (ex + 4, low + 2, -7), (ex - 8, low + 6, -8)], 2.0, CHROME, region=ENGINE,
               part="Exhaust Headers")
        m.rnd("Muffler Can", (xr + 14, sy - 8, -9), 4.4, 20, CHROME, axis="x", rot=(0, 0, 84), region=ENGINE, part="Muffler")
        m.box("Muffler Heat Shield", (xr + 15, sy - 6.5, -11), (16, 3.6, 0.8), CHROME, region=ENGINE, rot=(0, 0, -6), edge=0.3, part="Muffler")
        m.tube("Muffler Link", [(ex - 8, low + 6, -8), (xr + 25, sy - 8, -9)], 2.0, CHROME, region=ENGINE, part="Exhaust Headers")
        # teardrop tank over the top tube
        m.shell("Fuel Tank Shell", (hx - 13, hy - 2, 0), [(9, -4, 2, 3, 4, 1.0), (3, -6, 5, 6, 7, 1.0), (-5, -6, 4.5, 6, 6.5, 1.0),
                                                          (-10, -4, 2, 4, 4, 1.0)], paint=True, color=(0.7, 0.7, 0.7), region=BODY, part="Fuel Tank")
        m.rnd("Fuel Cap", (hx - 12, hy + 3.6, 0), 3, 1, CHROME, region=BODY, part="Fuel Tank")
        drive_z = -6.5
        clutch = out_pt
    else:
        ex, ey = -2.0, low + 9 * (1.12 if s["big"] else 1.0)
        e = small_engine(m, ex, ey, 0.0, out=1, color=s["engine_color"], big=s["big"])
        port = e["exhaust"]
        m.tube("Exhaust Header Pipe", [port, (port[0] + 1, port[1] - 4, port[2] - 4), (port[0] - 4, port[1] - 6, -9)], 1.8, SILVER, region=ENGINE,
               part="Exhaust Headers")
        m.rnd("Muffler Can", (port[0] - 10, port[1] - 6, -9.5), 4.6, 11, (0.25, 0.25, 0.26), axis="x", region=ENGINE, part="Muffler")
        drive_z = -8.5
        clutch = (ex, ey - 2, drive_z)
        m.rnd("Clutch Drum", (ex, ey - 2, drive_z), 6, 2.6, (0.55, 0.55, 0.57), axis="z", region=ENGINE, part="Clutch")
    m.rnd("Rear Sprocket", (xr, G + Rr, drive_z), Rr * 0.9, 0.8, DARK, axis="z", region=GEAR, part="Sprockets")
    m.tube("Drive Chain", [(clutch[0] + 2, clutch[1] + 2, drive_z), (xr, G + Rr + Rr * 0.45, drive_z), (xr, G + Rr - Rr * 0.45, drive_z),
                           (clutch[0] - 2, clutch[1] - 2, drive_z)], 0.8, DARK, part="Chain")
    m.rnd("Brake Drum", (xr, G + Rr, 5.5), Rr * 0.7, 2, (0.55, 0.55, 0.57), axis="z", region=GEAR, part="Rear Brake")
    m.tube("Brake Band Arm", [(xr + Rr * 0.5, G + Rr - 2, 6), (xr + Rr + 8, low + 4, 6)], 1.2, SILVER, part="Rear Brake")
    if s["rear"] == "shocks":
        m.tube_pair("Swingarm Leg", [(xr + 22, low + 3, 5), (xr, G + Rr, 5.5)], 2.4, color=(0.7, 0.7, 0.7), paint=True, part="Swingarm")
        for sgn, side in ((1, "Left"), (-1, "Right")):
            coilover(m, f"{side} Shock", (xr + 3, G + Rr + 2, sgn * 7), (xr + 10, sy - 4, sgn * 6), 2.6, spring=s["spring"], coils=5,
                     part="Rear Shocks")
    # fenders, lights
    if s["fenders"] in ("chrome", "painted"):
        col = CHROME if s["fenders"] == "chrome" else (0.7, 0.7, 0.7)
        fender(m, "Front Fender Blade", xf, G + R, R, s["wf"] + 2, 20, 150, thick=1.0, gap=1.4, paint=s["fenders"] != "chrome", color=col,
               part="Front Fender", n=10)
    if s["fenders"] in ("chrome", "painted", "rear"):
        col = CHROME if s["fenders"] == "chrome" else (0.7, 0.7, 0.7)
        fender(m, "Rear Fender Blade", xr, G + Rr, Rr, s["wr"] + 2, 15, 120, thick=1.0, gap=1.4, paint=s["fenders"] != "chrome", color=col,
               part="Rear Fender", n=10)
    if s["lights"]:
        lamp(m, "Headlight", (hx + 4, hy + 2, 0), 6, housing=CHROME, part="Headlight")
        m.box("Tail Light Lens", (xr - Rr * 0.6, G + Rr + Rr + 3, 0), (1.2, 2.4, 4), (0.85, 0.08, 0.06), region=BODY, finish=LIGHT, part="Tail Light")
    if s["rear_rack"]:  # small flat carrier behind the seat
        rack(m, "Rear Carrier", xr - Rr * 0.4, sx - sl / 2 + 1, sy - 2, 6, color=CHROME, bars=2, rails=False, part="Rear Fender",
             legs=[(xr - Rr * 0.2, 5, G + Rr + 4), (xr - Rr * 0.2, -5, G + Rr + 4)])
    if s["front_plate"]:  # dirt-bike license plate on the bars
        m.box("License Plate Board", (hx + 4, hy + 3, 0), (1.0, 9, 11), (0.95, 0.95, 0.92), region=BODY, edge=1.5, rot=(0, 0, -20), decal=True,
              part="License Plate")
    if s["skid"]:
        m.box("Skid Plate", (ex, low - 2.2, 0), (20, 1.2, 10), SILVER, region=GEAR, edge=0.4, finish=5, rot=(0, 0, 4), part="Skid Plate")
    if s["kickstand"]:
        m.tube("Kickstand Leg", [(ex - 6, low + 2, 6), (ex - 3, G + 0.6, 13)], 1.4, BLACK, part="Kickstand")
    m.s, m.low, m.port = s, low, port
    m.bar = (bx, by, bw)
    return m


FRAME_REGION = GEAR


def mini_upgrades(m):
    s, low = m.s, m.low
    xf, xr, R, Rr = s["axf"], s["axr"], s["R"], s["Rr"]
    sx, sy, sl = s["seat"][0], G + s["seat"][1], s["seat"][2]
    ups = []
    # knobby tires (bigger blocks when the stock tires are already knobbies)
    tread = "mud" if s["tread"] in ("knobby", "mud") else "knobby"
    for where, x, rr, w in (("Front", xf, R, s["wf"]), ("Rear", xr, Rr, s["wr"])):
        wheel4(m, where, x, G + rr, 0, rr + 0.4, w + 0.5, rr * 0.55, rim=s["rim_color"], style=s["rim_style"], out=1, tread=tread, knobs=12,
               lugs=3, part=f"_up_rim_{where}", tyre_part=f"{where} Knobby Tire")
    m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_up_rim_")]
    ups += ["Front Knobby Tire", "Rear Knobby Tire"]
    carb = [p for p in m.pieces if p.get("part") == "Carburetor"]
    if carb:
        p0 = carb[0]
        m.rnd("Big Carb Body", tuple(p0["pos"]), 4.6, 5.4, (0.80, 0.80, 0.82), axis="z", region=ENGINE, part="Big Carb")
        m.rnd("Big Carb Bell", (p0["pos"][0], p0["pos"][1], p0["pos"][2] + (3.6 if p0["pos"][2] >= 0 else -3.6)), 5.4, 1.4, CHROME, axis="z",
              region=ENGINE, part="Big Carb")
        ups.append("Big Carb")
    af = [p for p in m.pieces if p.get("part") in ("Air Filter", "Air Cleaner")]
    if af:
        p0 = af[0]
        m.rnd("Pod Filter", tuple(p0["pos"]), 5.5, 6, (0.75, 0.12, 0.10), axis="z", region=ENGINE, finish=1, part="Performance Air Filter")
        ups.append("Performance Air Filter")
    px, py, pz = m.port
    m.tube("Header Pipe Run", [(px, py, pz), (px + 1.5, py - 3, pz - 3), (px - 4, py + 2, -9), (sx - sl / 2 - 2, sy - 2, -9.5)], 2.0, CHROME, region=ENGINE,
           part="Header Pipe")
    m.rnd("Header Pipe Tip", (sx - sl / 2 - 3.5, sy - 2, -9.5), 2.6, 3, CHROME, axis="x", region=ENGINE, part="Header Pipe")
    ups.append("Header Pipe")
    m.shell("Padded Seat Cushion", (sx, sy + 0.6, 0), [(sl / 2, -2, 2.5, 6.5, 6, 1.0), (sl / 4, -2.5, 4.5, 7.5, 7, 1.0), (-sl / 4, -2.5, 4.5, 7.5, 7, 1.0),
                                                     (-sl / 2, -2, 6, 6.5, 5.5, 1.0)], (0.10, 0.10, 0.11), region=BODY, part="Padded Seat")
    for k in range(4):  # tuck-and-roll pleats
        m.box(f"Padded Seat Pleat {k + 1}", (sx + sl / 2 - 5 - k * (sl - 10) / 3, sy + 5.4, 0), (1.0, 0.6, 12), (0.82, 0.82, 0.80), region=BODY,
              part="Padded Seat")
    ups.append("Padded Seat")
    m.tube("Sissy Bar Hoop", [(sx - sl / 2 + 3, sy - 3, 6), (sx - sl / 2 - 1, sy + 18, 5), (sx - sl / 2 - 1, sy + 18, -5), (sx - sl / 2 + 3, sy - 3, -6)],
           1.6, CHROME, region=BODY, part="Sissy Bar")
    m.add("Sissy Bar Pad", "Box", (sx - sl / 2 - 0.4, sy + 13, 0), (1.6, 6, 9), (0.12, 0.12, 0.13), region=BODY, part="Sissy Bar")
    ups.append("Sissy Bar")
    fender(m, "Chrome Front Fender", xf, G + R, R + 0.4, s["wf"] + 2.6, 20, 160, thick=0.9, gap=1.6, paint=False, color=CHROME,
           part="Chrome Fenders", n=10)
    fender(m, "Chrome Rear Fender", xr, G + Rr, Rr + 0.4, s["wr"] + 2.6, 10, 130, thick=0.9, gap=1.6, paint=False, color=CHROME,
           part="Chrome Fenders", n=10)
    ups.append("Chrome Fenders")
    if not s["lights"]:
        hx, hy = s["head"][0], G + s["head"][1]
        lamp(m, "Headlight Kit Lamp", (hx + 4, hy + 2, 0), 5.5, housing=CHROME, part="Headlight Kit")
        ups.append("Headlight Kit")
    return ups


def mini_rules(m, ups):
    swaps = [("Front Tire", ["Front Knobby Tire"]), ("Rear Tire", ["Rear Knobby Tire"]), ("Carburetor", ["Big Carb"]),
             (["Air Filter", "Air Cleaner"], ["Performance Air Filter"]), ("Muffler", ["Header Pipe"]), ("Seat", ["Padded Seat"]),
             (["Front Fender", "Rear Fender"], ["Chrome Fenders"])]
    deps = common_deps(m) + [
        ("Front Knobby Tire", "attach", ["Front Wheel"]), ("Rear Knobby Tire", "attach", ["Rear Wheel"]),
        ("Front Wheel", "remove", ["Front Tire", "Front Knobby Tire"]), ("Rear Wheel", "remove", ["Rear Tire", "Rear Knobby Tire", "Rear Brake"]),
        ("Rear Brake", "attach", ["Rear Wheel"]), ("Clutch", "remove", ["Chain"]),
        ("Engine Block", "remove", ["Cylinder Head", "Recoil Starter", "Engine Shroud", "Clutch", "Carburetor", "Big Carb", "Exhaust Headers",
                                    "Header Pipe"]),
        ("Cylinder Head", "remove", ["Spark Plug", "Exhaust Headers", "Header Pipe", "Engine Shroud"]), ("Spark Plug", "attach", ["Cylinder Head"]),
        ("Engine Shroud", "remove", ["Recoil Starter", "Fuel Tank"]), ("Recoil Starter", "attach", ["Engine Shroud"]),
        ("Big Carb", "attach", ["Engine Block", "Cylinder"]), ("Big Carb", "remove", ["Air Filter", "Air Cleaner", "Performance Air Filter"]),
        ("Performance Air Filter", "attach", ["Carburetor", "Big Carb"]), ("Air Filter", "attach", ["Carburetor", "Big Carb"]),
        ("Muffler", "attach", ["Exhaust Headers"]), ("Header Pipe", "attach", ["Cylinder Head"]),
        ("Exhaust Headers", "remove", ["Muffler"]), ("Cylinder Head", "remove", ["Header Pipe"]),
        ("Crankcase", "remove", ["Kick Lever", "Cylinder", "Exhaust Headers", "Header Pipe"]), ("Kick Lever", "attach", ["Crankcase"]),
        ("Fuel Tank", "remove", ["Seat", "Padded Seat"]), ("Seat", "remove", ["Sissy Bar"]), ("Padded Seat", "remove", ["Sissy Bar"]),
        ("Sissy Bar", "attach", ["Seat", "Padded Seat"]),
        ("Headlight Kit", "attach", ["Triple Clamp"]), ("Headlight", "attach", ["Triple Clamp"]),
        ("Triple Clamp", "remove", ["Headlight Kit"]), ("Chrome Fenders", "remove", ["Tail Light"]),
        ("Rear Shocks", "attach", ["Swingarm"]), ("License Plate", "attach", ["Triple Clamp"]), ("Triple Clamp", "remove", ["License Plate"]),
        ("Skid Plate", "remove", ["Engine Block"]),
    ]
    return add_rules(m, swaps, deps, set(ups), bolts=MINI_BOLTS, prices=MINI_PRICES)
