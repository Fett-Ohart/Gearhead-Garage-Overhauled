"""Shared builder for the Class A motorhomes and camper vans (kind "rv"): the body is a camperkit Body (profile,
plan rounding, skin, windows, door, awning, roof gear), plus what a motorhome adds: a drivable front (windshield,
headlights, grille, bumper, cab doors, mirrors, wipers), an engine and drivetrain like the official cars, front and
rear axles (duals optional), brakes and shocks, a generator and house systems, cab seats and dash inside.

The Class C motorhomes keep their own builder (rigs_rvs.class_c): a van cab with a coach box on it."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402,F401
import kit  # noqa: E402
from kit import modernize, lug_ring, group, brakes, shocks  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, lug_wheel, rules_with, dep_adder  # noqa: E402
import camperkit as ck  # noqa: E402
from camperkit import Spec, Body, Names, PALETTES, CANVAS_TAN  # noqa: E402

RV_EXTRA_PRICES = {
    "Generator": (150, 1400), "House Battery": (20, 160), "Leveling Jacks": (60, 500), "Water Tanks": (40, 360),
    "Headlights": (20, 220), "Grille": (30, 300), "Front Bumper": (40, 400), "Windshield": (80, 700),
    "Left Cab Door": (80, 700), "Right Cab Door": (80, 700), "Left Mirror": (15, 160), "Right Mirror": (15, 160),
    "Seats": (60, 600), "Steering Wheel": (15, 160), "Dash": (40, 400), "Pop-top": (120, 1000),
    "High Top": (150, 1300), "Roof Air": (150, 1200), "Mud Flaps": (5, 50), "Spare Tire": (20, 200),
    "Left Rear Wheels": (40, 320), "Right Rear Wheels": (40, 320), "Bike Rack": (20, 200), "Front Cap": (150, 1300),
    "Rear Cap": (100, 900), "Wipers": (5, 50), "Front Shocks": (20, 160), "Rear Shocks": (20, 160),
    "Engine Cover": (40, 320), "Fuel Tank": (40, 380), "Transmission": (180, 1500),
}
RV_PRICES = {k: (int(a * 1.2), int(b * 1.2)) for k, (a, b) in ck.CAMPER_PRICES.items()}
RV_PRICES.update(RV_EXTRA_PRICES)
INSIDE = ck.INSIDE + ["Seats", "Steering Wheel", "Dash", "Engine Cover"]
BOLTS = dict(ck.BOLTS)
BOLTS.update({"Generator": 3, "House Battery": 2, "Leveling Jacks": 2, "Water Tanks": 2, "Headlights": 2, "Grille": 2,
              "Front Bumper": 3, "Windshield": 0, "Left Cab Door": 3, "Right Cab Door": 3, "Left Mirror": 2,
              "Right Mirror": 2, "Seats": 3, "Steering Wheel": 1, "Dash": 2, "Pop-top": 3, "High Top": 3,
              "Roof Air": 2, "Mud Flaps": 1, "Spare Tire": 1, "Bike Rack": 2, "Front Cap": 3, "Rear Cap": 2,
              "Wipers": 1, "Engine Cover": 2, "Fuel Tank": 2, "Transmission": 3})


def rv_spec(name, **kw):
    """A camperkit Spec for a motorhome body: no hitch, no tongue."""
    kw.setdefault("hitch", "none")
    kw.setdefault("tongue", 0)
    kw.setdefault("awning", 0)
    return Spec(name, **kw)


def front_face(m, b, *, grille=(0.12, 0.12, 0.13), grille_w=0.5, lamps="round2", lamp_y=0.16, bumper=CHROME,
               bumper_y=0.04, ws_dark=False):
    """Headlights, grille, turn signals and bumper on the front surface; mirrors and wipers."""
    s = b.s
    hgt = b.yt - b.yb
    yl = b.yb + lamp_y * hgt
    xl = b.surf_x(yl, 1)
    hz = b.half(xl - 2)
    ang = b.normal_deg(yl, 1)
    gw = 2 * hz * grille_w
    m.add("Grille Panel", "Box", (xl + 0.6, yl, 0), (1.6, 0.11 * hgt + 8, gw), grille, finish=GRILLE, region=BODY,
          part="Grille", rot=(0, 0, ang), edge=0.8, steps=1)
    m.add("Grille Surround", "Box", (xl + 0.3, yl, 0), (1.2, 0.11 * hgt + 11, gw + 3), CHROME, region=BODY,
          part="Grille", rot=(0, 0, ang))
    for side, sz in (("Left", 1), ("Right", -1)):
        zc = sz * (gw / 2 + (hz - gw / 2) * 0.5)
        if lamps == "round2":
            for k, dz in enumerate((-4.5, 4.5)):
                m.add(f"{side} Headlight {k + 1}", "Round", (xl + 0.8, yl + 2, zc + dz), (8, 1.6, 8), WHITE,
                      finish=LIGHT, region=BODY, part="Headlights", rot=(0, 0, 90 + ang))
        elif lamps == "round1":
            m.add(f"{side} Headlight", "Round", (xl + 0.8, yl + 2, zc), (11, 1.6, 11), WHITE, finish=LIGHT,
                  region=BODY, part="Headlights", rot=(0, 0, 90 + ang))
        else:
            m.add(f"{side} Headlight", "Box", (xl + 0.8, yl + 2, zc), (1.6, 8, 16), WHITE, finish=LIGHT, region=BODY,
                  part="Headlights", rot=(0, 0, ang), edge=1, steps=1)
        m.add(f"{side} Turn Signal", "Box", (xl + 0.7, yl - 6, zc), (1.4, 3.5, 10), AMBER, finish=LIGHT, region=BODY,
              part="Headlights", rot=(0, 0, ang))
    yb_ = b.yb + bumper_y * hgt
    xb = b.surf_x(yb_ + 3, 1)
    hz = b.half(xb - 2)
    m.span("Front Bumper", "Box", xb, xb + 6, yb_ - 4, yb_ + 6, -(hz - 2), hz - 2, color=bumper, region=BODY, edge=2,
           steps=2, smooth=True)
    m.add("Front Plate", "Box", (xb + 6.4, yb_ + 1, 0), (1, 9, 20), (0.95, 0.85, 0.30), region=BODY,
          part="Front Bumper")


def cab(m, b, *, x_door, door_w=46, both_doors=True, ws_y=(0.48, 0.86), mirror_y=0.62):
    """Cab doors with their windows, mirrors and wipers. x_door: cab door centre."""
    s = b.s
    hgt = b.yt - b.yb
    for side, sz in (("Left", 1), ("Right", -1)):
        if side == "Right" and not both_doors:
            continue
        y0, y1 = b.yb + 4, b.yb + ws_y[1] * hgt - 4
        # keep the door on the straight part of the side (curved noses would push a flat door out of the body)
        fx0, fx1 = b.flat_range(y0 + 2, min(y1, b.yt - 8))
        if x_door + door_w / 2 > fx1:
            x_door = fx1 - door_w / 2
        y1 = min(y1, b.top(x_door + door_w / 2) - 6, b.top(x_door - door_w / 2) - 6)
        # two-tone bodies: the door is painted below the belt and takes the upper shell colour above it
        yb_ = b.belt if (not s.top_paint and y0 + 6 < b.belt < y1 - 6) else y1
        z, lean = b.skin(x_door, (y0 + yb_) / 2)
        m.add(f"{side} Cab Door Panel", "Box", (x_door, (y0 + yb_) / 2, sz * (z + 0.3)), (door_w, yb_ - y0, 1.6), s.paint,
              paint=True, region=BODY, part=f"{side} Cab Door", edge=0.8, steps=2, smooth=True)
        if yb_ < y1:
            zu, lu = b.skin(x_door, (yb_ + y1) / 2)
            m.add(f"{side} Cab Door Upper", "Box", (x_door, (yb_ + y1) / 2, sz * (zu + 0.3)), (door_w, y1 - yb_, 1.6),
                  s.top, region=BODY, part=f"{side} Cab Door", edge=0.8, steps=2, smooth=True, rot=(-sz * lu, 0, 0))
        ya, yc = b.yb + ws_y[0] * hgt, y1 - 3
        z2, l2 = b.skin(x_door, (ya + yc) / 2)
        m.add(f"{side} Cab Window", "Box", (x_door + 2, (ya + yc) / 2, sz * (z2 + 1.2)), (door_w - 10, yc - ya, 1),
              GLASS, finish=GLASSF, region=BODY, part=f"{side} Cab Door", rot=(-sz * l2, 0, 0))
        m.add(f"{side} Cab Door Handle", "Box", (x_door - door_w / 2 + 6, ya - 6, sz * (z2 + 1.9)), (6, 2, 1.2), CHROME,
              region=BODY, part=f"{side} Cab Door")
        ym = b.yb + mirror_y * hgt
        xm = x_door + door_w / 2 + 4
        zm = b.half(xm)
        m.add(f"{side} Mirror Arm", "Box", (xm, ym, sz * (zm + 5)), (2, 2, 10), BLACK, region=BODY,
              part=f"{side} Mirror")
        m.add(f"{side} Mirror Head", "Box", (xm, ym - 4, sz * (zm + 10)), (4, 20, 10), BLACK, region=BODY,
              part=f"{side} Mirror", edge=1, steps=1)
    yw = b.yb + ws_y[0] * hgt + 2
    xw = b.surf_x(yw, 1)
    for k, dz in enumerate((-1, 1)):
        m.add(f"Wiper {k + 1}", "Box", (xw + 1.6, yw, dz * b.hw * 0.3), (1, 1.4, b.hw * 0.5), BLACK, region=BODY,
              part="Wipers", rot=(20 * dz, 0, b.normal_deg(yw, 1)))


def poptop(m, b, x0, x1, h, canvas=CANVAS_TAN, lid=None, part="Pop-top", tent_front=False):
    """A roof that lifts: a lid on canvas walls over x0..x1."""
    yt = min(b.top(x0 + 2), b.top(x1 - 2))
    hz = min(b.half(x0), b.half(x1)) - 6
    lid = lid or b.s.top
    if tent_front:
        secs = [(x, yt - 1, yt + h * (0.15 + 0.85 * (x - x0) / (x1 - x0)), hz - 1, hz - 2, 0.1)
                for x in (x0, (x0 + x1) / 2, x1)]
    else:
        secs = [(x, yt - 1, yt + h - 3, hz - 1.5, hz - 2, 0.08) for x in (x0 + 2, x1 - 2)]
    shell(m, "Pop-top Canvas", secs, color=canvas, part=part, smooth=False)
    if tent_front:
        m.add("Pop-top Lid", "Box", ((x0 + x1) / 2, yt + h * 0.58 + 1.5, 0), (math.hypot(x1 - x0, h * 0.85) + 4, 3,
              2 * hz + 2), lid, paint=True, region=BODY, part=part, rot=(0, 0, math.degrees(math.atan2(h * 0.85, x1 - x0))),
              edge=1.5, steps=2, smooth=True, roof=True)
    else:
        m.span("Pop-top Lid", "Box", x0 - 2, x1 + 2, yt + h - 3, yt + h, -(hz + 1), hz + 1, color=lid, paint=True,
               region=BODY, part=part, edge=2, steps=2, smooth=True, roof=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Pop-top Window", "Box", ((x0 + x1) / 2, yt + h * 0.5, sz * (hz - 1.2)), ((x1 - x0) * 0.4, h * 0.35,
              1), (0.25, 0.30, 0.32), region=BODY, part=part)


def high_top(m, b, x0, x1, h, color=None):
    """A raised fibreglass roof over x0..x1 with rounded front and back."""
    secs = []
    for k in range(11):
        u = k / 10
        x = x0 + (x1 - x0) * u
        e = min(u, 1 - u) * 2
        hh = h * min(1.0, 0.25 + 1.6 * e)
        yt = b.top(x)
        hz = b.half(x) - 4
        secs.append((x, yt - 2, yt + hh, hz, hz - 8, 0.45))
    shell(m, "High Top Shell", secs, color=color or b.s.top, paint=True, part="High Top", roof=True)


def running_gear(m, b, *, axf, axr, R, tw, duals=False, ys=None, wz=None, tandem=0.0):
    """Front and rear axles; wheels sit flush with the body side; frame rails; mud flaps."""
    s = b.s
    ys = b.yb if ys is None else ys
    wz = wz if wz is not None else b.hw - tw / 2 + 1
    lug_wheel(m, "Left Front Wheel", axf, wz, 2 * R, tw)
    lug_wheel(m, "Right Front Wheel", axf, -wz, 2 * R, tw)
    if tandem:
        for side, sz in (("Left", 1), ("Right", -1)):
            lug_wheel(m, f"{side} Rear Wheel A", axr + tandem / 2, sz * wz, 2 * R, tw, part=f"{side} Rear Wheels")
            lug_wheel(m, f"{side} Rear Wheel B", axr - tandem / 2, sz * wz, 2 * R, tw, part=f"{side} Rear Wheels")
    elif duals:
        lug_wheel(m, "Left Rear Wheels", axr, wz, 2 * R, tw, inner=wz - tw - 1)
        lug_wheel(m, "Right Rear Wheels", axr, -wz, 2 * R, tw, inner=-(wz - tw - 1))
    else:
        lug_wheel(m, "Left Rear Wheel", axr, wz, 2 * R, tw)
        lug_wheel(m, "Right Rear Wheel", axr, -wz, 2 * R, tw)
    for side, sz in (("Left", 1), ("Right", -1)):
        arches = [("Front", axf)] + ([("Rear A", axr + tandem / 2), ("Rear B", axr - tandem / 2)] if tandem else
                                     [("Rear", axr)])
        for where, ax in arches:
            m.outline(f"{side} {where} Arch Trim", arc_pts(ax, G + R, R + 1.5, R + 4, 0, 180, 14),
                      sz * (b.hw - 1) if sz > 0 else -(b.hw + 0.6), sz * (b.hw + 0.6) if sz > 0 else -(b.hw - 1),
                      color=BLACK, region=BODY, part="Trim", smooth=True)
        m.add(f"{side} Mud Flap", "Box", (axr - R - 6, G + 14, sz * (wz - 2)), (1.5, 24, tw + 4), RUBBER, region=GEAR,
              part="Mud Flaps")
        m.span(f"{side} Frame Rail", "Box", b.xr + 10, axf + R, G + R - 2, G + R + 8, sz * 24, sz * 30, color=BLACK,
               region=GEAR, part="Frame")
    return wz


def _bx(p):
    (x, y, z), (a, b, c) = p["pos"], p["size"]
    return (x - a / 2, y - b / 2, z - c / 2), (x + a / 2, y + b / 2, z + c / 2)


def _clear(m, lo, hi, skip=("Lower Shell",)):
    for p in m.pieces:
        if p["name"] in skip:
            continue
        a, b = _bx(p)
        if all(lo[i] < b[i] - 0.5 and a[i] + 0.5 < hi[i] for i in range(3)):
            return False
    return True


def trans_and_tank(m, xe, yfl, sc, axr, R, hw):
    """Stock Transmission behind the engine and a Fuel Tank hung under the left frame rail where it is clear."""
    ok = ("Lower Shell", "Engine Cover Hump", "Driveshaft", "Engine Block")
    best = None
    for h in (16 * sc, 14 * sc, 12 * sc, 10 * sc):
        for dx in (48, 44, 40, 36, 52, 56, 32, 28, 60, 66, 72):
            xc = xe - dx * sc
            yb_ = yfl + 1
            while yb_ > G + 8 and not _clear(m, (xc - 17 * sc, yb_, -10 * sc), (xc + 17 * sc, yb_ + h, 10 * sc), ok):
                yb_ -= 1
            if _clear(m, (xc - 17 * sc, yb_, -10 * sc), (xc + 17 * sc, yb_ + h, 10 * sc), ok):
                best = (xc, yb_, h)
                break
        if best:
            break
    if best is None:
        # short-nosed vans: slide the fresh water tank back out of the transmission's way
        xc, h = xe - 48 * sc, 12 * sc
        for p in m.pieces:
            if p["name"] == "Fresh Water Tank":
                lo_, hi_ = _bx(p)
                p["pos"][0] -= hi_[0] - (xc - 17 * sc) + 3
        yb_ = yfl + 1
        while yb_ > G + 8 and not _clear(m, (xc - 17 * sc, yb_, -10 * sc), (xc + 17 * sc, yb_ + h, 10 * sc), ok):
            yb_ -= 1
        best = (xc, yb_, h)
    xc, yb_, h = best
    m.add("Transmission Case", "Box", (xc, yb_ + h / 2 + 1.5, 0), (34 * sc, h - 3, 20 * sc), (0.55, 0.55, 0.57),
          region=ENGINE, part="Transmission", edge=2, smooth=True)
    m.add("Transmission Pan", "Box", (xc, yb_ + 1.5, 0), (28 * sc, 3, 16 * sc), DARK, region=ENGINE,
          part="Transmission")
    y0, y1 = G + R - 14, G + R - 3
    z0, z1 = 6, min(36, hw - 6)
    best = None
    for dx in range(0, 400, 6):
        for xt in (axr - R - 26 - dx, axr + R + 26 + dx):
            if _clear(m, (xt - 20, y0, z0), (xt + 20, y1, z1)):
                best = xt
                break
        if best is not None:
            break
    xt = best if best is not None else axr - R - 26
    zc, zw, yc = (z0 + z1) / 2, z1 - z0, (y0 + y1) / 2
    m.add("Fuel Tank Body", "Box", (xt, yc, zc), (40, y1 - y0, zw), (0.22, 0.22, 0.23), region=GEAR, part="Fuel Tank",
          edge=2, smooth=True)
    for nm_, dx in (("Front", 12), ("Rear", -12)):
        m.add(f"Fuel Tank Strap {nm_}", "Box", (xt + dx, yc, zc), (2, y1 - y0 + 1, zw + 1), BLACK, region=GEAR,
              part="Fuel Tank")

def systems(m, b, *, axf, axr, R, generator=True):
    s = b.s
    zc = b.hw
    if generator:
        x = b.xr + 30
        m.span("Generator Case", "Box", x - 16, x + 16, G + R - 6, G + R + 20, -(zc - 1), -(zc - 34),
               color=(0.85, 0.85, 0.83), region=ENGINE, part="Generator", edge=2, steps=1)
        m.add("Generator Door Grille", "Box", (x, G + R + 7, -(zc + 0.4)), (26, 18, 1), BLACK, finish=GRILLE,
              region=ENGINE, part="Generator")
    xm = (axf + axr) / 2
    m.span("House Battery Box", "Box", xm + 20, xm + 40, G + R - 6, G + R + 8, 30, 48, color=BLACK, region=ENGINE,
           part="House Battery", edge=1.5, steps=1)
    m.add("Propane Tank Body", "Round", (xm - 30, G + R, -(zc - 26)), (20, 46, 20), (0.90, 0.90, 0.88), region=GEAR,
          rot=(0, 0, 90), part="Propane Tank", smooth=True)
    m.span("Fresh Water Tank", "Box", xm - 10, xm + 20, G + R - 8, G + R + 6, -12, 20, color=(0.85, 0.85, 0.80),
           region=GEAR, part="Water Tanks", edge=2, steps=1)
    yv = b.yb + 0.25 * (b.yt - b.yb)
    for nm_, x, prt, sz_ in (("Furnace", xm - 50, "Furnace", (14, 10)), ("Water Heater", xm - 80, "Water Heater", (16, 16))):
        m.add(f"{nm_} Door", "Box", (x, yv, b.hw + 0.4), (sz_[0], sz_[1], 1), (0.88, 0.88, 0.85), region=ENGINE,
              part=prt)
        m.add(f"{nm_} Unit", "Box", (x, yv, b.hw - 11), (18, 16, 18), DARK, region=ENGINE, part=prt)
    for k, (x, sz) in enumerate(((b.xr + 30, 1), (b.xr + 30, -1), (axf - R - 20, 1), (axf - R - 20, -1))):
        m.add(f"Leveling Jack {k + 1}", "Round", (x, G + R - 4, sz * 32), (6, 18, 6), (0.85, 0.75, 0.10),
              region=GEAR, part="Leveling Jacks")


def cockpit(m, b, *, x_seat, x_dash, pal, seat_col=None, y_floor=None):
    """Driver and passenger seats, steering wheel, dash, an engine cover between the seats (Class A / vans)."""
    yf = (b.yb + 2) if y_floor is None else y_floor
    sc = seat_col or pal["cushion"]
    zz = b.hw * 0.48
    m.span("Dash Top", "Box", x_dash - 14, x_dash, yf + 36, yf + 48, -(b.hw - 8), b.hw - 8, color=(0.20, 0.20, 0.22),
           region=BODY, part="Dash", edge=1.5, steps=1)
    m.span("Engine Cover Hump", "Box", x_seat - 4, x_dash - 10, yf, yf + 18, -12, 12, color=(0.25, 0.25, 0.27),
           region=BODY, part="Engine Cover", edge=3, steps=2, smooth=True)


def finish_rv(m, b, *, axf, axr, R, tw, wz, ys, duals, core=None, engine_part_x=None, extra_deps=(), tandem=0.0):
    s = b.s
    group(m, {"Left Headlight*": "Headlights", "Right Headlight*": "Headlights", "Left Turn Signal": "Headlights",
              "Right Turn Signal": "Headlights", "Wiper*": "Wipers"})
    core = core if core is not None else b.hw - 8
    g = dict(kind="rv", axf=axf, axr=axr, R=R, tw=tw, wz=wz, ys=ys, yb=b.yb, hw=b.hw, core=core,
             doors=[], bolted_panels=[], bolt_counts={}, extra_bolts={})
    brakes(m, g)
    shocks(m, g)
    names = {p["name"] for p in m.pieces}
    frame(m, *[n for n in ("Left Frame Rail", "Right Frame Rail") if n in names])
    parts_ = {p.get("part") or p["name"] for p in m.pieces}
    for prt in parts_:
        if prt in BOLTS:
            g["bolt_counts"][prt] = BOLTS[prt]
    if tandem:
        for sd in ("Left", "Right"):
            g["extra_bolts"][f"{sd} Rear Wheels"] = (lambda q: lambda mm, part: lug_ring(mm, f"{q} Rear Wheel A", 5)
                                                     + lug_ring(mm, f"{q} Rear Wheel B", 5))(sd)
    for w in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel", "Left Rear Wheels",
              "Right Rear Wheels"):
        if w in names and w not in g["extra_bolts"]:
            n = 8 if duals else 5
            g["extra_bolts"][w] = (lambda nn: lambda mm, part: lug_ring(mm, part, nn))(n)
    modernize(m)
    rules = rules_with(m, g, RV_PRICES)
    dep = dep_adder(rules)
    rw = "Rear Wheels" if duals else "Rear Wheel"
    for sd in ("Left", "Right"):
        dep(f"{sd} {rw}", "attach", [f"{sd} Rear Brake"])
        dep(f"{sd} Rear Brake", "remove", [f"{sd} {rw}"])
    dep("Screen Door", "attach", ["Door"])
    dep("Door", "remove", ["Screen Door"])
    dep("Table", "attach", ["Dinette"])
    dep("Dinette", "remove", ["Table"])
    dep("Sink", "attach", ["Cabinets"])
    dep("Stove", "attach", ["Cabinets"])
    dep("Microwave", "attach", ["Cabinets"])
    dep("Cabinets", "remove", ["Sink", "Stove", "Microwave"])
    for a, k, ns in extra_deps:
        dep(a, k, ns)
    m.rules = rules
    return m


def build_rv(s, *, engine, axf, axr, R=22, tw=13, duals=False, tandem=0.0, rwd=True, muffler_axle=None, x_engine=None, front=None, cab_kw=None,
             cockpit_x=None, after=None, generator=True, lamps="round2", grille=(0.12, 0.12, 0.13), grille_w=0.5,
             lamp_y=0.16, bumper=CHROME, ys=None):
    """A Class A or camper van from its body spec."""
    m = Model(s.name)
    m.engine = engine
    b = Body(s)
    nm = Names(m)
    pal = PALETTES[s.era]
    ck.body(m, b, nm)
    dx = ck.openings(m, b, pal, nm)
    ck.extras(m, b, pal, dx, nm)
    front_face(m, b, grille=grille, grille_w=grille_w, lamps=lamps, lamp_y=lamp_y, bumper=bumper)
    if cab_kw is not None:
        cab(m, b, **cab_kw)
    ys = b.yb if ys is None else ys
    wz = running_gear(m, b, axf=axf, axr=axr, R=R, tw=tw, duals=duals, ys=ys, tandem=tandem)
    xe = axf - 4 if x_engine is None else x_engine
    room = min(b.top(xe - 30), b.top(xe), b.top(xe + 30)) - 3 - (G + R - 10)
    sc = max(0.5, min(engine_scale(G + R - 4, G + R + 54), room / 62))
    xs_ = cockpit_x[0] if cockpit_x else xe - 60
    m.drivetrain(xe, G + R - 10, axr if muffler_axle is None else muffler_axle, 30, xs_, b.yb + 12, b.hw * 0.48,
                 rwd=rwd, scale=sc, x_tail=(b.xr + 30) if muffler_axle is None else muffler_axle + 10)
    systems(m, b, axf=axf, axr=axr, R=R, generator=generator)
    ins = ck.interior(m, b, pal, nm)
    trans_and_tank(m, xe, G + R - 10, sc, axr, R, b.hw)
    if cockpit_x:
        cockpit(m, b, x_seat=cockpit_x[0], x_dash=cockpit_x[1], pal=pal)
    if after:
        after(m, b, nm, ins)
    return finish_rv(m, b, axf=axf, axr=axr, R=R, tw=tw, wz=wz, ys=ys, duals=duals or bool(tandem), tandem=tandem)
