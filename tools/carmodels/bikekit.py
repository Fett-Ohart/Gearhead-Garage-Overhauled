"""Motorcycles from code: the shared bike builder, the approved bike parts set and the workshop rules (prices, real
bolt spots, what comes off first, stock vs upgrade). Bikes are Model Creator files with "kind": "bike"; MAKE CAR
(gh_remodel car) turns them into vehicles. Units as the cars: 64 per meter, +x front, +z left, ground G.

Core parts on every bike (the approved plan): crankcase, cylinder(s), cylinder head(s), rocker/valve cover(s),
carburetor, air cleaner, exhaust header(s), muffler(s), starter motor or kick lever, spark plugs, ignition coil,
battery, oil filter, fuel tank, seat, front and rear fender, headlight, tail light, turn signals, mirrors,
speedometer, license plate bracket, front and rear wheel, front and rear tire (their own parts on bikes), fork legs,
triple clamp, handlebars, front brake (caliper, disc or drum, master cylinder), rear brake, swingarm, rear shocks,
chain, sprockets, footpegs, kickstand. Each engine and body type adds its own (primary cover, radiator, fairings...).
The frame is the fixed body (never taken off), like a car's shell.
"""
import math

from parts import Model, G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, TAN, PLAIN, GRILLE, LIGHT, TREAD, \
    GLASSF, ENGINE, BODY, GEAR, FRAME, part_box, piece_box  # noqa: F401
from kit import face

TIRE = (0.13, 0.13, 0.14)
ALLOY = (0.72, 0.74, 0.78)
SILVER = (0.62, 0.63, 0.66)
GOLDEN = (0.80, 0.62, 0.22)
COOLANT = (0.12, 0.12, 0.13)
PAINT = (0.70, 0.70, 0.70)


class BikeModel(Model):
    """A Model with bike rules: pieces down to 0.25 units, Tube pieces, "kind": "bike" and the engine sound type."""

    def __init__(self, name, engine):
        super().__init__(name)
        self.engine = engine

    def add(self, name, shape, pos, size, color=GRAY, paint=False, finish=PLAIN, region=BODY, special=0, rot=(0, 0, 0),
            **extra):
        assert name not in {p["name"] for p in self.pieces}, name
        assert all(s >= 0.25 for s in size), (name, size)
        p = {"name": name, "shape": shape, "region": region, "pos": [round(v, 2) for v in pos],
             "rot": [round(v, 2) for v in rot], "size": [round(v, 2) for v in size], "color": list(color),
             "paint": paint, "finish": finish, "special": special}
        p.update(extra)
        self.pieces.append(p)
        return p

    def tube(self, name, pts, thick, color=CHROME, region=GEAR, **kw):
        """A bent pipe through pts (bike space); smooth bends."""
        lo = [min(q[i] for q in pts) for i in range(3)]
        hi = [max(q[i] for q in pts) for i in range(3)]
        c = [(lo[i] + hi[i]) / 2 for i in range(3)]
        path = [[round(q[i] - c[i], 2) for i in range(3)] for q in pts]
        size = [hi[i] - lo[i] + thick for i in range(3)]
        kw.setdefault("smooth", True)
        return self.add(name, "Tube", c, size, color, region=region, path=path, thick=round(thick, 2), **kw)

    def tube_pair(self, name, pts, thick, **kw):
        """Left (+z as given) and right (z negated) copies."""
        self.tube("Left " + name, pts, thick, **kw)
        self.tube("Right " + name, [(x, y, -z) for x, y, z in pts], thick, **kw)

    def shell(self, name, pos, sections, **kw):
        xs = [s[0] for s in sections]
        ys = [v for s in sections for v in (s[1], s[2])]
        zs = [max(s[3], s[4]) for s in sections]
        size = (max(xs) - min(xs), max(ys) - min(ys), 2 * max(zs))
        kw.setdefault("smooth", True)
        return self.add(name, "Shell", pos, size, sections=[list(s) for s in sections], **kw)

    def save(self, path):
        doc = super().save(path)
        doc["kind"] = "bike"
        doc["engine"] = self.engine
        import json
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc


def lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(len(a)))


# ------------------------------------------------------------------------------------------------------------------
# The bike's shape: one dict per bike (see bikes_batch1.py), filled in with these defaults.

DEFAULTS = dict(
    axf=50.0, axr=-46.0, Rf=21.0, Rr=21.0, wf=6.0, wr=8.0,  # axles, tire outer radius and width
    head=(30.0, G + 70.0), rake=30.0,  # top of the steering head, fork rake (degrees from upright)
    seat=(-28.0, G + 60.0), pivot=(-12.0, G + 25.0),  # seat base, swingarm pivot
    crank=(2.0, G + 26.0), wheels="wire", spokes=(36, 40), tread="street",
    front_brake="drum", rear_brake="drum", frame="cradle", frame_color=BLACK, tank="teardrop",
    seat_style="dual", fenders="valanced", bars="pullback", pegs="pegs", exhaust="twin_low",
    fairing=None, headlight="round", engine="vtwin", kick=False, starter=True,
)


def shape(**kw):
    s = dict(DEFAULTS)
    s.update(kw)
    hx, hy = s["head"]
    r = math.radians(s["rake"])
    s["fork_dir"] = (math.sin(r), -math.cos(r))  # down the fork, from the head to the axle (x forward)
    s["yf"], s["yr"] = G + s["Rf"], G + s["Rr"]
    return s


def fork_point(s, t):
    """Point t of the way from the axle (0) to the top of the fork (1)."""
    hx, hy = s["head"]
    return lerp((s["axf"], s["yf"]), (hx - 1, hy + 4), t)


# ------------------------------------------------------------------------------------------------------------------
# Frames (the fixed body)

def frame(m, s):
    """The frame tubes, made the bike's fixed body (never a workshop part)."""
    first = len(m.pieces)
    c = s["frame_color"]
    hx, hy = s["head"]
    sx, sy = s["seat"]
    px, py = s["pivot"]
    ex, ey = s["crank"]
    m.add("Steering Head", "Round", (hx - 2, hy - 6, 0), (6, 14, 6), c, region=GEAR, rot=(0, 0, -s["rake"]), smooth=True)
    if s["frame"] == "cradle":  # backbone, twin down tubes under the engine, seat rails, rear stays
        m.tube("Backbone", [(hx - 2, hy - 2, 0), (hx - 18, hy - 6, 0), (px - 2, sy + 2, 0)], 4.0, c)
        m.tube_pair("Down Tube", [(hx - 2, hy - 10, 1.5), (hx - 9, ey + 4, 5), (ex + 12, G + 9, 5.5), (px + 2, G + 9, 5.5),
                                  (px - 2, py + 2, 6), (px - 2, sy + 2, 3)], 3.2, color=c)
        m.tube_pair("Seat Rail", [(px - 2, sy + 2, 4.5), (sx - 12, sy + 3, 6.5), (s["axr"] - 14, sy + 1, 6.5)], 2.6, color=c)
        m.tube_pair("Rear Stay", [(px - 6, py + 6, 6), (s["axr"] + 6, s["yr"] + 6, 7.5), (s["axr"] - 14, sy + 1, 6.5)],
                    2.4, color=c)
    elif s["frame"] == "diamond":  # sport: twin spars from the head over the engine to the pivot, engine hangs below
        m.tube_pair("Frame Spar", [(hx - 2, hy - 6, 3), (hx - 14, hy - 10, 9), (px + 6, py + 20, 9), (px, py + 2, 8)], 4.2,
                    color=c)
        m.tube_pair("Engine Hanger", [(hx - 6, hy - 12, 4), (ex + 16, ey + 10, 7)], 2.4, color=c)
        m.tube_pair("Subframe", [(px + 2, py + 18, 7), (sx - 10, sy + 4, 6), (s["axr"] - 12, sy + 6, 4.5)], 2.2, color=c)
        m.tube_pair("Subframe Stay", [(px, py + 6, 7.5), (sx - 12, sy + 3, 6)], 1.8, color=c)
    m.tube_pair("Swingarm Pivot Plate", [(px, py - 3, 7), (px, py + 4, 7)], 3, color=c)
    names = [p["name"] for p in m.pieces[first:]]
    fix(m, names)
    return names


def fix(m, names):
    for p in m.pieces:
        if p["name"] in names:
            p["node"] = FRAME
            p.pop("part", None)


# ------------------------------------------------------------------------------------------------------------------
# Wheels, tires, brakes, fork, swingarm, shocks, chain

def wheel(m, s, where, *, part=None, tyre_part=None, spokes=None, color=None, tread=None, white=False, size=None):
    ax, y = (s["axf"], s["yf"]) if where == "Front" else (s["axr"], s["yr"])
    R, w = (s["Rf"], s["wf"]) if where == "Front" else (s["Rr"], s["wr"])
    if size:
        R, w = size
    n = spokes if spokes is not None else (s["spokes"][0] if where == "Front" else s["spokes"][1])
    part = part or f"{where} Wheel"
    tyre_part = tyre_part or f"{where} Tire"
    rim = color or s.get("rim") or (CHROME if n > 8 else ALLOY)
    m.add(f"{part} Rim", "Wheel", (ax, y, 0), (2 * R, 2 * R, w), rim, region=GEAR, spokes=n, tire=2, part=part)
    tr = tread or s["tread"]
    m.add(f"{tyre_part} Rubber", "Wheel", (ax, y, 0), (2 * R, 2 * R, w), (0.42, 0.42, 0.42) if white else TIRE,
          region=GEAR, spokes=n, tire=1, finish=TREAD if tr == "knobby" else PLAIN, part=tyre_part)
    if white:  # whitewall bands on both faces
        for side in (1, -1):
            m.add(f"{tyre_part} Whitewall {'L' if side > 0 else 'R'}", "Wheel", (ax, y, side * w * 0.36), (2 * R * 0.86, 2 * R * 0.86, 0.4),
                  WHITE, region=GEAR, spokes=3, tire=1, part=tyre_part)


def brakes(m, s):
    for where in ("Front", "Rear"):
        ax, y = (s["axf"], s["yf"]) if where == "Front" else (s["axr"], s["yr"])
        R, w = (s["Rf"], s["wf"]) if where == "Front" else (s["Rr"], s["wr"])
        kind = s["front_brake" if where == "Front" else "rear_brake"]
        z = -(w / 2 + 1.2) if where == "Rear" else (w / 2 + 1.2)  # rear brake on the right, front on the left
        if kind == "disc":
            d = R * (1.25 if where == "Front" else 0.95)
            m.add(f"{where} Brake Disc", "Wheel", (ax, y, z), (d, d, 0.8), SILVER, region=GEAR, spokes=6)
            cx, cy = (ax - d * 0.36, y + d * 0.32) if where == "Front" else (ax + d * 0.2, y + d * 0.4)
            m.add(f"{where} Brake Caliper", "Box", (cx, cy, z + (1.6 if z > 0 else -1.6)), (6, 8, 3.2), DARK, region=GEAR,
                  edge=1, rot=(0, 0, 40 if where == "Front" else -20), part=f"{where} Brake")
        else:
            m.add(f"{where} Brake Drum", "Round", (ax, y, z * 0.85), (R * 0.75, 3.5, R * 0.75), ALLOY, region=GEAR,
                  rot=(90, 0, 0), smooth=True, part=f"{where} Brake")
            m.tube(f"{where} Brake Arm", [(ax, y + R * 0.3, z * 1.2), (ax + (8 if where == "Front" else 10), y + R * 0.18, z * 1.2)],
                   1.2, DARK, part=f"{where} Brake")


def fork(m, s, color=GRAY, upside_down=False):
    hx, hy = s["head"]
    for side, z in (("Left", 1), ("Right", -1)):
        zz = z * (s["wf"] / 2 + 2.6)
        a, b = fork_point(s, 0.0), fork_point(s, 0.45)
        c, d = fork_point(s, 0.4), fork_point(s, 1.0)
        m.tube(f"{side} Fork Slider", [(a[0], a[1] - 1, zz), (b[0], b[1], zz)], 4.4, ALLOY if not upside_down else GOLDEN,
               part="Fork Legs")
        m.tube(f"{side} Fork Tube", [(c[0], c[1], zz), (d[0], d[1], zz)], 3.3, color, part="Fork Legs")
    for nm, t in (("Lower Clamp", 0.8), ("Upper Clamp", 0.98)):
        x, y = fork_point(s, t)
        m.add(nm, "Box", (x, y, 0), (7, 2.5, s["wf"] + 10), CHROME if s["bars"] != "clipon" else DARK, region=GEAR,
              rot=(0, 0, -s["rake"]), edge=1, part="Triple Clamp")
    m.add("Front Axle", "Round", (s["axf"], s["yf"], 0), (2, s["wf"] + 7, 2), CHROME, region=GEAR, rot=(90, 0, 0),
          part="Front Wheel")


def swingarm(m, s, color=BLACK):
    px, py = s["pivot"]
    for side, z in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Swingarm", [(px, py, z * 6.5), (s["axr"] + 6, s["yr"] + 0.5, z * (s["wr"] / 2 + 2.5)),
                                    (s["axr"] - 2, s["yr"], z * (s["wr"] / 2 + 2.5))], 3.2, color, part="Swingarm")
    m.add("Swingarm Cross Tube", "Round", (px - 6, py + 0.5, 0), (2.6, 12, 2.6), color, region=GEAR, rot=(90, 0, 0),
          smooth=True, part="Swingarm")
    m.add("Rear Axle", "Round", (s["axr"], s["yr"], 0), (2, s["wr"] + 8, 2), CHROME, region=GEAR, rot=(90, 0, 0),
          part="Rear Wheel")


def twin_shocks(m, s, spring=CHROME, top=None):
    sx, sy = s["seat"]
    tx, ty = top or (s["axr"] + 18, sy + 1)
    for side, z in (("Left", 1), ("Right", -1)):
        zz = z * (s["wr"] / 2 + 3.5)
        m.tube(f"{side} Shock Body", [(s["axr"] + 3, s["yr"] + 3, zz), (tx, ty, zz)], 2.6, CHROME, part="Rear Shocks")
        m.tube(f"{side} Shock Spring", [lerp((s["axr"] + 3, s["yr"] + 3, zz), (tx, ty, zz), 0.2),
                                        lerp((s["axr"] + 3, s["yr"] + 3, zz), (tx, ty, zz), 0.8)], 4.2, spring, part="Rear Shocks")


def mono_shock(m, s):
    px, py = s["pivot"]
    m.tube("Shock Body", [(px - 8, py + 2, 0), (px + 2, py + 24, 0)], 2.8, GOLDEN, part="Rear Shocks")
    m.tube("Shock Spring", [(px - 6, py + 6, 0), (px, py + 18, 0)], 4.6, RED, part="Rear Shocks")


def chain(m, s, cover=False):
    ex, ey = s["crank"]
    fx, fy = ex - 14, ey - 1
    z = s["wr"] / 2 + 1.5
    rr = s["Rr"] * 0.42
    m.add("Rear Sprocket", "Wheel", (s["axr"], s["yr"], z), (2 * rr, 2 * rr, 0.8), SILVER, region=GEAR, spokes=5,
          part="Sprockets")
    m.add("Front Sprocket", "Wheel", (fx, fy, z), (6, 6, 1), SILVER, region=GEAR, spokes=5, part="Chain")
    m.tube("Chain Top", [(fx, fy + 3, z), (s["axr"], s["yr"] + rr, z)], 1.0, DARK, part="Chain")
    m.tube("Chain Bottom", [(fx, fy - 3, z), (s["axr"], s["yr"] - rr, z)], 1.0, DARK, part="Chain")
    if cover:
        m.tube("Chain Guard", [(fx - 4, fy + 6, z + 1.2), (s["axr"] + rr + 3, s["yr"] + rr + 3, z + 1.2)], 2.0, BLACK,
               part="Chain")


def pegs(m, s, rear=False, color=BLACK):
    ex, ey = s["crank"]
    x, y = (ex - 14, ey - 4) if rear else (ex + 2, G + 15)
    for side, z in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Footpeg", [(x, y, z * 8), (x, y, z * 17)], 2.0, color, part="Footpegs")
        if rear:
            m.add(f"{side} Rearset Plate", "Box", (x + 2, y + 4, z * 8), (8, 10, 1), ALLOY, region=GEAR, edge=0.8,
                  part="Footpegs")


def floorboards(m, s):
    ex, ey = s["crank"]
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Floorboard", "Box", (ex + 10, G + 14, z * 15), (18, 1.6, 7), BLACK, region=BODY, edge=0.8,
              part="Floorboards")
        m.tube(f"{side} Floorboard Bracket", [(ex + 8, G + 13, z * 8), (ex + 8, G + 13.5, z * 12)], 1.6, CHROME,
               region=BODY, part="Floorboards")


def kickstand(m, s):
    ex, ey = s["crank"]
    m.tube("Kickstand Leg", [(ex - 6, G + 13, 7), (ex - 2, G + 1, 18)], 1.6, BLACK, part="Kickstand")


# ------------------------------------------------------------------------------------------------------------------
# Bars, lights, tank, seat, fenders, body

def bars(m, s, style=None, part="Handlebars"):
    style = style or s["bars"]
    hx, hy = s["head"]
    tx, ty = fork_point(s, 1.0)
    for side, z in (("Left", 1), ("Right", -1)):
        if style == "pullback":
            pts = [(tx - 1, ty + 2, 0), (tx, ty + 7, z * 5), (tx - 6, ty + 10, z * 13), (tx - 14, ty + 9, z * 16)]
        elif style == "ape":
            pts = [(tx - 1, ty + 2, 0), (tx + 1, ty + 8, z * 4), (tx, ty + 26, z * 9), (tx - 8, ty + 28, z * 12), (tx - 14, ty + 26, z * 15)]
        elif style == "flat":
            pts = [(tx - 1, ty + 2, 0), (tx - 2, ty + 5, z * 6), (tx - 7, ty + 6, z * 14), (tx - 10, ty + 6, z * 17)]
        elif style == "mx":
            pts = [(tx - 1, ty + 3, 0), (tx - 1, ty + 7, z * 6), (tx - 5, ty + 9, z * 15), (tx - 7, ty + 9, z * 19)]
        else:  # clip-ons under the top clamp
            pts = [(tx - 2, ty - 3, z * (s["wf"] / 2 + 2.6)), (tx - 5, ty - 4, z * 11), (tx - 8, ty - 5, z * 14.5)]
        m.tube(f"{side} Bar" if part == "Handlebars" else f"{side} {part}", pts, 2.2, CHROME if style != "clipon" else BLACK, part=part)
        e = pts[-1]
        m.add(f"{side} Grip" if part == "Handlebars" else f"{side} {part} Grip", "Round", (e[0] - 1.2, e[1], e[2] + z * 2.8),
              (2.8, 6, 2.8), BLACK, region=GEAR, rot=(90, 0, 0), smooth=True, part=part)
    return pts[-1]  # the right bar's end


def master_cylinder(m, s, grip_end):
    x, y, z = grip_end
    m.add("Master Cylinder", "Box", (x + 1, y + 1.5, -abs(z) + 6), (3.5, 3, 4), DARK, region=GEAR, edge=0.8)
    m.tube("Brake Lever", [(x + 2, y, -abs(z) + 4), (x + 1, y - 0.5, -abs(z) - 2)], 0.9, ALLOY, part="Master Cylinder")


def headlight(m, s, style=None, color=CHROME):
    hx, hy = s["head"]
    x, y = fork_point(s, 0.86)
    style = style or s["headlight"]
    if style == "round":
        m.add("Headlight Bucket", "Ball", (x + 7, y, 0), (12, 11, 11), color, region=BODY, smooth=True, part="Headlight")
        m.add("Headlight Lens", "Round", (x + 12.5, y, 0), (9.5, 1.2, 9.5), WHITE, region=BODY, finish=LIGHT,
              rot=(0, 0, -90), smooth=True, part="Headlight")
    m.add("Speedometer", "Round", (x - 1, y + 9, 0), (6, 3, 6), CHROME, region=BODY, rot=(0, 0, -25), smooth=True)
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Front Signal", "Ball", (x + 4, y - 4, z * 9), (4, 3, 3), AMBER, region=BODY, finish=LIGHT,
              smooth=True, part="Turn Signals")


def mirrors(m, s, grip_ends):
    for side, (x, y, z) in zip(("Left", "Right"), grip_ends):
        m.tube(f"{side} Mirror Stem", [(x + 4, y + 1, z * 0.8), (x + 3, y + 9, z * 0.8)], 0.7, CHROME, region=BODY,
               part="Mirrors")
        m.add(f"{side} Mirror Head", "Round", (x + 3, y + 10.5, z * 0.8), (5, 1.2, 4), CHROME, region=BODY,
              rot=(0, 0, 80), smooth=True, part="Mirrors")


def tail(m, s, x, y, plate=True):
    m.add("Tail Light Lens", "Box", (x, y, 0), (3, 3, 7), RED, region=BODY, finish=LIGHT, rot=(0, 0, 25), edge=1,
          part="Tail Light")
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Rear Signal", "Ball", (x + 2, y - 1, z * 8), (4, 3, 3), AMBER, region=BODY, finish=LIGHT,
              smooth=True, part="Turn Signals")
        m.tube(f"{side} Rear Signal Stalk", [(x + 3, y - 1, z * 2), (x + 2, y - 1, z * 6.5)], 0.8, BLACK, region=BODY,
               part="Turn Signals")
    if plate:
        m.add("License Plate", "Box", (x - 1, y - 7, 0), (0.6, 7, 11), WHITE, region=BODY, rot=(0, 0, 20),
              part="License Plate Bracket")
        m.tube("License Plate Arm", [(x + 2, y - 2, 0), (x - 0.5, y - 4.5, 0)], 1.2, BLACK, region=BODY,
               part="License Plate Bracket")


def tank(m, s, style=None, name="Fuel Tank", part=None):
    hx, hy = s["head"]
    style = style or s["tank"]
    kw = dict(paint=True, region=BODY)
    if part:
        kw["part"] = part
    if style == "teardrop":
        x, y = hx - 22, hy - 2
        m.shell(name, (x, y, 0), [(-20, -6, 4, 6, 5, 0.9), (-10, -8, 7, 10, 8, 0.85), (6, -8, 8, 11, 9, 0.85),
                                  (18, -6, 6, 9, 7, 0.9), (22, -3, 3, 5, 4, 0.9)], **kw)
        cap = (x + 2, y + 8.5)
    elif style == "fatbob":
        x, y = hx - 22, hy - 3
        m.shell(name, (x, y, 0), [(-22, -7, 4, 8, 7, 0.9), (-10, -9, 8, 12, 11, 0.85), (8, -9, 9, 13, 11, 0.85),
                                  (20, -7, 7, 11, 9, 0.9), (24, -3, 3, 7, 5, 0.9)], **kw)
        cap = (x + 4, y + 9.5)
    elif style == "box":  # 1970s inline-four: long, flatter top, knee dents
        x, y = hx - 24, hy - 3
        m.shell(name, (x, y, 0), [(-22, -6, 3, 8, 6, 0.75), (-10, -8, 7, 11, 8, 0.75), (8, -8, 8, 11, 9, 0.75),
                                  (20, -6, 6, 10, 8, 0.8), (24, -2, 3, 7, 5, 0.85)], **kw)
        cap = (x + 6, y + 8.5)
    elif style == "sport":
        x, y = hx - 20, hy - 2
        m.shell(name, (x, y, 0), [(-20, -7, 3, 8, 6, 0.7), (-6, -8, 7, 13, 9, 0.7), (10, -8, 8, 14, 10, 0.7),
                                  (20, -4, 6, 10, 7, 0.8)], **kw)
        cap = (x + 2, y + 8.5)
    elif style == "dirt":  # narrow and high, sweeping down to the seat
        x, y = hx - 18, hy - 1
        m.shell(name, (x, y, 0), [(-16, -4, 2, 6, 5, 0.8), (-6, -8, 6, 9, 7, 0.8), (8, -8, 7, 10, 7, 0.8),
                                  (16, -5, 5, 8, 6, 0.85)], **kw)
        cap = (x + 4, y + 7.5)
    elif style == "bigdirt":
        x, y = hx - 18, hy
        m.shell(name, (x, y, 0), [(-17, -6, 3, 8, 6, 0.8), (-6, -10, 8, 12, 9, 0.8), (8, -10, 9, 13, 9, 0.8),
                                  (17, -6, 6, 10, 7, 0.85)], **kw)
        cap = (x + 4, y + 9.5)
    m.add(f"{name} Cap", "Round", (cap[0], cap[1], 0), (5, 1.2, 5), CHROME, region=BODY, smooth=True,
          part=part or name)


def seat(m, s, style=None, name="Seat", part=None):
    sx, sy = s["seat"]
    style = style or s["seat_style"]
    kw = dict(color=BLACK, region=BODY)
    if part:
        kw["part"] = part
    if style == "dual":
        m.shell(name, (sx - 4, sy + 4, 0), [(-20, -3, 4, 9, 9, 0.9), (-6, -4, 3, 11, 10, 0.9), (8, -4, 3, 10, 8, 0.9),
                                            (20, -4, 5, 6, 4, 0.9)], **kw)
    elif style == "solo":
        m.shell(name, (sx + 4, sy + 4, 0), [(-12, -2, 5, 10, 10, 0.9), (0, -3, 3, 10, 9, 0.9), (12, -3, 2, 5, 4, 0.9)], **kw)
        for side, z in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} {name} Spring", [(sx - 5, sy - 1, z * 5), (sx - 5, sy + 3, z * 5)], 2.0, CHROME, region=BODY,
                   part=part or name)
    elif style == "cafe":  # flat seat with a bum-stop hump
        m.shell(name, (sx - 2, sy + 4, 0), [(-16, -3, 6, 8, 7, 0.8), (-10, -3, 8, 8, 7, 0.8), (-6, -3, 3, 9, 9, 0.9),
                                            (10, -3, 2, 9, 8, 0.9), (16, -3, 3, 6, 4, 0.9)], **kw)
    elif style == "sport":
        m.shell(name, (sx + 2, sy + 4, 0), [(-14, -3, 3, 7, 6, 0.8), (0, -3, 2, 10, 8, 0.85), (12, -3, 2, 8, 6, 0.85)], **kw)
    elif style == "dirt":
        m.shell(name, (sx, sy + 4, 0), [(-24, -3, 3, 6, 5, 0.85), (-6, -3, 3, 7, 6, 0.85), (10, -4, 4, 7, 6, 0.85),
                                        (24, -5, 6, 5, 4, 0.9)], **kw)
    elif style == "touring":  # big stepped two-up seat: deep rider bucket, raised passenger pad
        m.shell(name, (sx - 4, sy + 4, 0), [(-22, -3, 9, 11, 10, 0.9), (-12, -4, 8, 12, 11, 0.9), (-4, -4, 3, 13, 12, 0.9),
                                            (10, -4, 3, 12, 10, 0.9), (20, -4, 6, 8, 6, 0.9)], **kw)


def fender(m, name, x, y, r, w, a0, a1, thick=1.9, gap=1.6, paint=True, color=PAINT, part=None, n=16):
    ro, ri = r + gap + thick, r + gap
    pts = [(x + ro * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + ro * math.sin(math.radians(a0 + (a1 - a0) * i / n)))
           for i in range(n + 1)]
    pts += [(x + ri * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + ri * math.sin(math.radians(a0 + (a1 - a0) * i / n)))
            for i in range(n, -1, -1)]
    pts = pts[::-1]
    kw = dict(paint=paint, smooth=True, region=BODY, color=color)
    if part:
        kw["part"] = part
    m.outline(name, pts, -w / 2, w / 2, **kw)


def side_covers(m, s, painted=True):
    ex, ey = s["crank"]
    px, py = s["pivot"]
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Side Cover", "Ball", (px - 4, py + 20, z * 8.5), (14, 11, 2.5), PAINT, paint=painted, region=BODY,
              smooth=True, part="Side Covers")


# ------------------------------------------------------------------------------------------------------------------
# Engines

def finned_cylinder(m, prefix, base, ang, bore, fins, color=GRAY, head=GRAY, part=None, rocker=CHROME, head_part=None,
                    rocker_part=None):
    a = math.radians(ang)
    ux, uy = -math.sin(a), math.cos(a)
    cyl = part or f"{prefix}Cylinder"
    m.add(cyl if part is None else f"{prefix}Cylinder Barrel", "Round", (base[0] + ux * 10, base[1] + uy * 10, base[2]),
          (bore * 0.72, 18, bore * 0.72), DARK, region=ENGINE, rot=(0, 0, ang), smooth=True, **({} if part is None else {"part": cyl}))
    for k in range(fins):
        t = 3 + k * 2.4
        sz = bore - k * 0.12
        m.add(f"{prefix}Cylinder Fin {k + 1}", "Round", (base[0] + ux * t, base[1] + uy * t, base[2]), (sz, 0.9, sz), color,
              region=ENGINE, rot=(0, 0, ang), smooth=True, part=cyl)
    h = 3 + fins * 2.4 + 2.5
    hp = head_part or f"{prefix}Cylinder Head"
    m.add(f"{prefix}Head Block", "Box", (base[0] + ux * h, base[1] + uy * h, base[2]), (bore + 0.5, 5.5, bore + 0.5), head,
          region=ENGINE, rot=(0, 0, ang), edge=1.5, part=hp)
    for k in range(3):
        m.add(f"{prefix}Head Fin {k + 1}", "Box", (base[0] + ux * (h - 1.6 + k * 1.6), base[1] + uy * (h - 1.6 + k * 1.6), base[2]),
              (bore + 2.5, 0.7, bore + 2.5), head, region=ENGINE, rot=(0, 0, ang), part=hp)
    rp = rocker_part or f"{prefix}Rocker Cover"
    m.add(f"{prefix}Rocker Box", "Ball", (base[0] + ux * (h + 4), base[1] + uy * (h + 4), base[2]), (bore - 0.5, 5, bore - 2.5),
          rocker, region=ENGINE, rot=(0, 0, ang), smooth=True, part=rp)
    return (base[0] + ux * h, base[1] + uy * h)


def engine_vtwin(m, s, angles=(-22.5, 22.5), pushrods=True, oil_tank=True):
    """Shovelhead-style 45-degree big twin: crankcase, two finned cylinders with heads and rocker boxes, pushrod
    tubes, primary and cam covers, carb on the right, oil tank under the seat, kick and electric start. angles:
    the cylinders' lean from upright (front, rear); (-70, 20) makes a 90-degree L-twin (Ducati, SV650)."""
    ex, ey = s["crank"]
    m.add("Crankcase Body", "Ball", (ex, ey, 0), (30, 20, 14), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.add("Gearbox Case", "Box", (ex - 18, ey + 1, 0), (13, 13, 12), SILVER, region=ENGINE, edge=2, part="Crankcase")
    heads = {}
    for nm, ang in (("Front ", angles[0]), ("Rear ", angles[1])):
        a = math.radians(ang)
        heads[nm] = finned_cylinder(m, nm, (ex - math.sin(a) * 8, ey + math.cos(a) * 8, 0), ang, 14, 8)
        # pushrod tubes up the right side of each cylinder
        b = (ex - math.sin(a) * 6, ey + math.cos(a) * 6)
        if pushrods:
          m.tube(f"{nm}Pushrod Tube", [(b[0], b[1], -6.5), (heads[nm][0] - math.sin(a) * -1, heads[nm][1] - 2, -6.5)], 1.6,
               CHROME, region=ENGINE, part="Pushrod Tubes")
        m.add(f"{nm}Spark Plug", "Round", (heads[nm][0], heads[nm][1], 8.2), (1.6, 3, 1.6), WHITE, region=ENGINE,
              rot=(90, 0, 0), part="Spark Plugs")
    m.add("Primary Cover", "Round", (ex - 13, ey - 1, 9.5), (30, 2.6, 13), CHROME, region=ENGINE, rot=(90, 0, 0), smooth=True)
    m.add("Cam Cover", "Ball", (ex + 7, ey + 1, -8.2), (12, 10, 2.6), CHROME, region=ENGINE, smooth=True)
    m.add("Carburetor Body", "Box", (ex, ey + 21, -6.5), (6, 6, 5), GRAY, region=ENGINE, edge=1, part="Carburetor")
    m.add("Air Cleaner", "Round", (ex, ey + 21, -11), (14, 2.6, 14), CHROME, region=ENGINE, rot=(90, 0, 0), smooth=True)
    if s["starter"]:
        m.add("Starter Motor", "Round", (ex - 15, ey + 8, -7.5), (6, 12, 6), DARK, region=ENGINE, special=2, rot=(0, 0, 90),
              smooth=True)
    m.tube("Kick Lever", [(ex - 20, ey + 4, -8), (ex - 26, ey + 8, -10), (ex - 34, ey + 9, -10.5)], 1.6, CHROME,
           region=ENGINE, special=2 if not s["starter"] else 0)
    m.add("Ignition Coil", "Round", (s["head"][0] - 16, s["head"][1] - 14, 0), (4, 8, 4), BLACK, region=ENGINE,
          rot=(0, 0, 90), smooth=True)
    sx, sy = s["seat"]
    if oil_tank:
        m.add("Oil Tank", "Round", (sx + 10, sy - 16, -7.5), (10, 15, 10), CHROME if s.get("chrome_oil") else BLACK,
              region=ENGINE, smooth=True)
    m.add("Oil Filter", "Round", (ex + 14, ey - 6, -6.5), (4, 6, 4), (0.20, 0.25, 0.60), region=ENGINE, rot=(0, 0, 70),
          smooth=True)
    m.add("Battery", "Box", (sx + 10, sy - 14, 4), (7, 9, 8), BLACK, region=ENGINE, edge=1)
    return heads


def engine_inline4(m, s, liquid=False):
    """Across-the-frame four leaning forward: crankcase with oil pan, finned block, head and cam cover, four carbs
    with one air box, clutch and stator covers."""
    ex, ey = s["crank"]
    lean = -20 if not liquid else -32
    a = math.radians(lean)
    ux, uy = -math.sin(a), math.cos(a)
    m.add("Crankcase Body", "Box", (ex, ey, 0), (26, 15, 26), SILVER, region=ENGINE, special=1, edge=4, part="Crankcase")
    m.add("Oil Pan", "Box", (ex + 1, ey - 9.5, 0), (18, 4, 18), SILVER, region=ENGINE, edge=1.5)
    m.add("Clutch Cover", "Round", (ex - 8, ey + 1, -14), (14, 2.4, 14), CHROME if not liquid else SILVER, region=ENGINE,
          rot=(90, 0, 0), smooth=True)
    m.add("Stator Cover", "Round", (ex + 2, ey, 14), (11, 2.4, 11), CHROME if not liquid else SILVER, region=ENGINE,
          rot=(90, 0, 0), smooth=True)
    bx, by = ex + 3 + ux * 9, ey + 6 + uy * 9
    if not liquid:
        m.add("Cylinder Block Core", "Box", (bx, by, 0), (15, 15, 26), DARK, region=ENGINE, rot=(0, 0, lean), part="Cylinders")
        for k in range(6):
            t = -6 + k * 2.4
            m.add(f"Block Fin {k + 1}", "Box", (bx + ux * t, by + uy * t, 0), (19, 0.8, 29), GRAY, region=ENGINE,
                  rot=(0, 0, lean), part="Cylinders")
    else:
        m.add("Cylinder Block Core", "Box", (bx, by, 0), (15, 14, 24), SILVER, region=ENGINE, rot=(0, 0, lean), edge=2,
              part="Cylinders")
    hx_, hy_ = bx + ux * 10, by + uy * 10
    m.add("Head Block", "Box", (hx_, hy_, 0), (16, 6, 27), GRAY if not liquid else SILVER, region=ENGINE, rot=(0, 0, lean),
          edge=1.5, part="Cylinder Head")
    m.add("Valve Cover", "Box", (hx_ + ux * 4.5, hy_ + uy * 4.5, 0), (13, 3, 24), CHROME if not liquid else BLACK,
          region=ENGINE, rot=(0, 0, lean), edge=1.2)
    for k in range(4 if not liquid else 2):
        z = (-9 + k * 6) if not liquid else (-5 + k * 10)
        m.add(f"Spark Plug {k + 1}", "Round", (hx_ + ux * 7.5, hy_ + uy * 7.5, z), (1.5, 2.6, 1.5), WHITE, region=ENGINE,
              rot=(0, 0, lean), part="Spark Plugs")
    # carbs behind the head, air box behind them
    cx, cy = hx_ - 10, hy_ - 1
    for k in range(4 if not liquid else 2):
        z = (-9 + k * 6) if not liquid else (-5 + k * 10)
        m.add(f"Carb {k + 1}", "Round", (cx, cy, z), (5, 7, 5), ALLOY, region=ENGINE, rot=(0, 0, 80), smooth=True,
              part="Carburetor")
    m.add("Air Box", "Box", (cx - 8, cy + 3, 0), (9, 10, 20), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
    if s["starter"]:
        m.add("Starter Motor", "Round", (ex - 8, ey + 9, 9), (5.5, 12, 5.5), DARK, region=ENGINE, special=2, rot=(90, 0, 0),
              smooth=True)
    m.add("Ignition Coil", "Box", (s["head"][0] - 14, s["head"][1] - 14, 0), (4, 5, 10), BLACK, region=ENGINE, edge=1)
    m.add("Oil Filter", "Round", (ex + 10, ey - 6, 0), (6, 5, 6), SILVER if liquid else (0.20, 0.25, 0.60),
          region=ENGINE, rot=(0, 0, 90), smooth=True)
    sx, sy = s["seat"]
    m.add("Battery", "Box", (sx + 6, sy - 10, 0), (6, 8, 8), BLACK, region=ENGINE, edge=1)
    if liquid:
        hx, hy = s["head"]
        m.add("Radiator Core", "Box", (hx - 4, hy - 26, 0), (2.5, 18, 22), DARK, region=ENGINE, finish=GRILLE,
              rot=(0, 0, -12), part="Radiator")
        m.add("Radiator Tank", "Box", (hx - 4, hy - 16.5, 0), (3.5, 2.5, 22), BLACK, region=ENGINE, rot=(0, 0, -12),
              part="Radiator")
        m.tube("Upper Hose", [(hx - 5, hy - 18, -9), (hx - 14, hy - 20, -9), (hx_ + 2, hy_ + 2, -9)], 2.0, COOLANT,
               region=ENGINE, part="Coolant Hoses")
        m.tube("Lower Hose", [(hx - 5, hy - 34, 9), (ex + 12, ey - 2, 9)], 2.0, COOLANT, region=ENGINE, part="Coolant Hoses")
    return (hx_, hy_), (ux, uy)


def engine_ptwin(m, s, lean=-12, color=SILVER):
    """British-style upright parallel twin (Bonneville, Commando, Thruxton): crankcase, one finned block with two
    bores, head with two rocker boxes, two carbs behind, timing and primary covers, kick and/or electric start."""
    ex, ey = s["crank"]
    a = math.radians(lean)
    ux, uy = -math.sin(a), math.cos(a)
    m.add("Crankcase Body", "Ball", (ex, ey, 0), (26, 16, 15), color, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.add("Gearbox Case", "Box", (ex - 16, ey, 0), (11, 12, 12), color, region=ENGINE, edge=2, part="Crankcase")
    m.add("Primary Cover", "Ball", (ex - 9, ey - 1, 8.5), (28, 12, 3), CHROME if s.get("chrome_primary", True) else color,
          region=ENGINE, smooth=True)
    m.add("Timing Cover", "Ball", (ex + 4, ey + 1, -8.5), (12, 10, 2.6), CHROME, region=ENGINE, smooth=True, part="Cam Cover")
    bx, by = ex + 2 + ux * 9, ey + 6 + uy * 9
    m.add("Cylinder Block Core", "Box", (bx, by, 0), (12, 15, 18), DARK, region=ENGINE, rot=(0, 0, lean), part="Cylinders")
    for k in range(7):
        t = -6 + k * 2.2
        m.add(f"Block Fin {k + 1}", "Box", (bx + ux * t, by + uy * t, 0), (16, 0.8, 21), color, region=ENGINE,
              rot=(0, 0, lean), edge=0.3, part="Cylinders")
    hx_, hy_ = bx + ux * 10, by + uy * 10
    m.add("Head Block", "Box", (hx_, hy_, 0), (15, 5.5, 21), color, region=ENGINE, rot=(0, 0, lean), edge=1.5,
          part="Cylinder Head")
    for k in range(3):
        m.add(f"Head Fin {k + 1}", "Box", (hx_ + ux * (k * 1.6 - 1.6), hy_ + uy * (k * 1.6 - 1.6), 0), (18, 0.7, 23), color,
              region=ENGINE, rot=(0, 0, lean), part="Cylinder Head")
    for k, z in enumerate((5, -5)):
        m.add(f"Rocker Box {k + 1}", "Ball", (hx_ + ux * 4, hy_ + uy * 4, z), (11, 4, 8), CHROME, region=ENGINE,
              rot=(0, 0, lean), smooth=True, part="Valve Cover")
        m.add(f"Spark Plug {k + 1}", "Round", (hx_ + ux * 2 + 3, hy_ + uy * 2, z), (1.5, 2.6, 1.5), WHITE, region=ENGINE,
              rot=(0, 0, lean - 60), part="Spark Plugs")
        m.add(f"Carb {k + 1}", "Round", (hx_ - 11, hy_ - 2, z), (5, 7, 5), ALLOY, region=ENGINE, rot=(0, 0, 80), smooth=True,
              part="Carburetor")
    sx, sy = s["seat"]
    m.add("Air Box", "Box", (sx + 10, sy - 10, 0), (9, 10, 14), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
    if s["starter"]:
        m.add("Starter Motor", "Round", (ex - 10, ey + 9, 7), (5.5, 11, 5.5), DARK, region=ENGINE, special=2, rot=(90, 0, 0),
              smooth=True)
    m.tube("Kick Lever", [(ex - 18, ey + 3, -8), (ex - 24, ey + 7, -10), (ex - 31, ey + 8, -10.5)], 1.6, CHROME,
           region=ENGINE, special=2 if not s["starter"] else 0)
    m.add("Ignition Coil", "Round", (s["head"][0] - 14, s["head"][1] - 12, 0), (3.5, 7, 3.5), BLACK, region=ENGINE,
          rot=(0, 0, 90), smooth=True)
    m.add("Oil Tank", "Round", (sx + 10, sy - 18, -7), (9, 13, 9), BLACK, region=ENGINE, smooth=True)
    m.add("Oil Filter", "Round", (ex + 12, ey - 6, -5), (4, 6, 4), (0.20, 0.25, 0.60), region=ENGINE, rot=(0, 0, 70),
          smooth=True)
    m.add("Battery", "Box", (sx + 10, sy - 16, 5), (6, 8, 7), BLACK, region=ENGINE, edge=1)
    return (hx_, hy_), (ux, uy)


def engine_single4t(m, s, liquid=False):
    """Four-stroke single (thumper: XR650L, KLR650, DR-Z400): crankcase, finned (or smooth, liquid-cooled) barrel,
    head with a valve cover, carb behind, header out of the front, electric start and kick."""
    ex, ey = s["crank"]
    m.add("Crankcase Body", "Ball", (ex, ey, 0), (25, 17, 13), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.add("Clutch Cover", "Round", (ex - 4, ey, -7.5), (14, 2.2, 14), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
    m.add("Stator Cover", "Round", (ex + 3, ey, 7.5), (10, 2.2, 10), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
    ang = -12
    a = math.radians(ang)
    ux, uy = -math.sin(a), math.cos(a)
    base = (ex + 3, ey + 6, 0)
    if liquid:
        m.add("Barrel Core", "Round", (base[0] + ux * 9, base[1] + uy * 9, 0), (12, 18, 12), SILVER, region=ENGINE,
              rot=(0, 0, ang), smooth=True, part="Cylinder")
    else:
        for k in range(8):
            t = 2 + k * 2.2
            m.add(f"Barrel Fin {k + 1}", "Round", (base[0] + ux * t, base[1] + uy * t, 0), (14 - k * 0.1, 0.9, 14 - k * 0.1),
                  SILVER, region=ENGINE, rot=(0, 0, ang), smooth=True, part="Cylinder")
        m.add("Barrel Core", "Round", (base[0] + ux * 10, base[1] + uy * 10, 0), (9.5, 19, 9.5), DARK, region=ENGINE,
              rot=(0, 0, ang), smooth=True, part="Cylinder")
    h = 20
    hd = (base[0] + ux * h, base[1] + uy * h)
    m.add("Head Core", "Box", (hd[0], hd[1], 0), (14, 6, 13), SILVER, region=ENGINE, rot=(0, 0, ang), edge=1.5,
          part="Cylinder Head")
    m.add("Valve Cover", "Box", (hd[0] + ux * 4, hd[1] + uy * 4, 0), (11, 2.6, 10), DARK if liquid else SILVER, region=ENGINE,
          rot=(0, 0, ang), edge=1)
    m.add("Spark Plug", "Round", (hd[0] + 4, hd[1] + 1, -6.5), (1.6, 3, 1.6), WHITE, region=ENGINE, rot=(90, 0, 0),
          part="Spark Plugs")
    m.add("Carburetor Body", "Round", (base[0] - 12, base[1] + 17, 0), (5, 7, 5), ALLOY, region=ENGINE, rot=(0, 0, 80),
          smooth=True, part="Carburetor")
    sx, sy = s["seat"]
    m.add("Air Box", "Box", (sx + 12, sy - 9, 0), (12, 11, 14), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
    m.tube("Intake Boot", [(base[0] - 15, base[1] + 17, 0), (sx + 18, sy - 9, 0)], 3.5, BLACK, region=ENGINE, part="Air Cleaner")
    if s["starter"]:
        m.add("Starter Motor", "Round", (ex - 8, ey + 9, 6), (5, 10, 5), DARK, region=ENGINE, special=2, rot=(90, 0, 0), smooth=True)
    if s.get("kick"):
        m.tube("Kick Lever", [(ex - 6, ey + 2, -9), (ex - 13, ey + 6, -11), (ex - 20, ey + 7, -11.5)], 1.6, CHROME,
               region=ENGINE, special=2 if not s["starter"] else 0)
    m.add("Ignition Coil", "Round", (s["head"][0] - 14, s["head"][1] - 10, 0), (3.5, 7, 3.5), BLACK, region=ENGINE,
          rot=(0, 0, 90), smooth=True)
    m.add("Oil Filter", "Round", (ex + 10, ey - 4, 7), (4, 5, 4), (0.25, 0.25, 0.27), region=ENGINE, rot=(90, 0, 0), smooth=True)
    m.add("Battery", "Box", (sx + 12, sy - 18, 5), (5, 7, 6), BLACK, region=ENGINE, edge=1)
    if liquid:
        hx, hy = s["head"]
        for side, z in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Radiator", "Box", (hx - 10, hy - 22, z * 7), (3, 14, 6), DARK, region=ENGINE, rot=(0, 20 * z, -10),
                  finish=GRILLE, part="Radiator")
        m.tube("Coolant Hose", [(hx - 11, hy - 28, 4), (hd[0] + 2, hd[1] - 2, 4)], 1.8, BLACK, region=ENGINE, part="Coolant Hoses")
    port = (hd[0] + ux * -2 + 7, hd[1] - 2)
    return hd, port


def engine_boxer(m, s, cylinders="out"):
    """Flat twin sticking out of both sides (BMW R1200GS / RT): crankcase, two horizontal cylinders with heads and
    valve covers, shaft drive housing on the right, throttle bodies, header pipes from the front of each head."""
    ex, ey = s["crank"]
    m.add("Crankcase Body", "Box", (ex, ey + 2, 0), (24, 18, 16), SILVER, region=ENGINE, special=1, edge=4, part="Crankcase")
    m.add("Gearbox Case", "Box", (ex - 16, ey + 2, 0), (12, 14, 13), SILVER, region=ENGINE, edge=2, part="Crankcase")
    heads = []
    for side, z in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Cylinder Barrel", "Round", (ex + 4, ey + 2, z * 13), (10, 9, 10), SILVER, region=ENGINE, rot=(90, 0, 0),
              smooth=True, part="Cylinders")
        m.add(f"{side} Cylinder Head Block", "Box", (ex + 4, ey + 2, z * 19.5), (12, 11, 5), SILVER, region=ENGINE, edge=2,
              part="Cylinder Head")
        m.add(f"{side} Valve Cover", "Box", (ex + 4, ey + 2, z * 23), (10, 9, 2.5), BLACK, region=ENGINE, edge=1, part="Valve Cover")
        m.add(f"{side} Spark Plug", "Round", (ex + 4, ey - 3, z * 21), (1.5, 2.6, 1.5), WHITE, region=ENGINE, part="Spark Plugs")
        m.add(f"{side} Throttle Body", "Round", (ex - 4, ey + 8, z * 15), (4.5, 7, 4.5), ALLOY, region=ENGINE, rot=(0, 0, 70),
              smooth=True, part="Carburetor")
        heads.append((ex + 9, ey + 1, z * 19))
    sx, sy = s["seat"]
    m.add("Air Box", "Box", (ex - 6, ey + 18, 0), (14, 9, 14), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
    m.add("Starter Motor", "Round", (ex - 8, ey + 12, -6), (5, 10, 5), DARK, region=ENGINE, special=2, rot=(90, 0, 0), smooth=True)
    m.add("Ignition Coil", "Box", (s["head"][0] - 14, s["head"][1] - 14, 0), (4, 5, 8), BLACK, region=ENGINE, edge=1)
    m.add("Oil Filter", "Round", (ex + 12, ey - 6, 0), (6, 5, 6), SILVER, region=ENGINE, rot=(0, 0, 90), smooth=True)
    m.add("Oil Pan", "Box", (ex + 1, ey - 8, 0), (18, 4, 14), SILVER, region=ENGINE, edge=1.5)
    m.add("Battery", "Box", (sx + 8, sy - 10, 0), (6, 8, 8), BLACK, region=ENGINE, edge=1)
    return heads


def engine_single2t(m, s):
    """Air-cooled two-stroke single: crankcase, tall finned barrel and head (no valve cover), reed valve and carb
    behind, kick lever only, expansion chamber in front."""
    ex, ey = s["crank"]
    m.add("Crankcase Body", "Ball", (ex, ey, 0), (24, 17, 13), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
    m.add("Clutch Cover", "Round", (ex - 4, ey, -7.5), (14, 2.2, 14), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
    m.add("Stator Cover", "Round", (ex + 3, ey, 7.5), (10, 2.2, 10), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
    ang = -10
    a = math.radians(ang)
    ux, uy = -math.sin(a), math.cos(a)
    base = (ex + 3, ey + 6, 0)
    for k in range(9):
        t = 2 + k * 2.2
        m.add(f"Barrel Fin {k + 1}", "Round", (base[0] + ux * t, base[1] + uy * t, 0), (13.5 - k * 0.1, 0.9, 13.5 - k * 0.1),
              SILVER, region=ENGINE, rot=(0, 0, ang), smooth=True, part="Cylinder")
    m.add("Barrel Core", "Round", (base[0] + ux * 11, base[1] + uy * 11, 0), (9, 21, 9), DARK, region=ENGINE,
          rot=(0, 0, ang), smooth=True, part="Cylinder")
    h = 2 + 9 * 2.2 + 2
    hd = (base[0] + ux * h, base[1] + uy * h)
    for k in range(4):
        m.add(f"Head Fin {k + 1}", "Round", (hd[0] + ux * k * 1.6, hd[1] + uy * k * 1.6, 0), (15 - k * 1.2, 0.9, 15 - k * 1.2),
              SILVER, region=ENGINE, rot=(0, 0, ang), smooth=True, part="Cylinder Head")
    m.add("Head Core", "Round", (hd[0] + ux * 2.5, hd[1] + uy * 2.5, 0), (9, 6, 9), SILVER, region=ENGINE, rot=(0, 0, ang),
          smooth=True, part="Cylinder Head")
    m.add("Spark Plug", "Round", (hd[0] + ux * 6.5, hd[1] + uy * 6.5, 0), (1.6, 3, 1.6), WHITE, region=ENGINE,
          rot=(0, 0, ang), part="Spark Plugs")
    m.add("Reed Valve", "Box", (base[0] - 8, base[1] + 6, 0), (3, 6, 6), DARK, region=ENGINE, edge=0.8)
    m.add("Carburetor Body", "Round", (base[0] - 12, base[1] + 7, 0), (5, 6, 5), ALLOY, region=ENGINE, rot=(0, 0, 80),
          smooth=True, part="Carburetor")
    sx, sy = s["seat"]
    m.add("Air Box", "Box", (sx + 12, sy - 9, 0), (12, 11, 14), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
    m.tube("Intake Boot", [(base[0] - 15, base[1] + 7, 0), (sx + 18, sy - 9, 0)], 3.5, BLACK, region=ENGINE,
           part="Air Cleaner")
    m.tube("Kick Lever", [(ex - 6, ey + 2, -9), (ex - 13, ey + 6, -11), (ex - 20, ey + 7, -11.5)], 1.6, CHROME, region=ENGINE,
           special=2)
    m.add("Ignition Coil", "Round", (s["head"][0] - 14, s["head"][1] - 10, 0), (3.5, 7, 3.5), BLACK, region=ENGINE,
          rot=(0, 0, 90), smooth=True)
    m.add("Oil Filter", "Round", (sx + 12, sy - 18, -6), (4, 6, 4), (0.25, 0.25, 0.27), region=ENGINE, smooth=True)
    m.add("Battery", "Box", (sx + 12, sy - 18, 5), (5, 7, 6), BLACK, region=ENGINE, edge=1)
    return hd, (ux, uy)


# ------------------------------------------------------------------------------------------------------------------
# Rules: prices, bolts, order of work, stock vs upgrade

PRICES = {
    "Crankcase": (90, 420), "Front Cylinder": (30, 160), "Rear Cylinder": (30, 160), "Cylinders": (60, 300), "Cylinder": (30, 150),
    "Front Cylinder Head": (30, 170), "Rear Cylinder Head": (30, 170), "Cylinder Head": (40, 260),
    "Front Rocker Cover": (10, 70), "Rear Rocker Cover": (10, 70), "Valve Cover": (12, 80), "Pushrod Tubes": (5, 40),
    "Carburetor": (25, 220), "Air Cleaner": (5, 45), "Exhaust Headers": (20, 160), "Mufflers": (20, 150), "Muffler": (15, 110),
    "Expansion Chamber": (25, 160), "Starter Motor": (15, 90), "Kick Lever": (4, 30), "Spark Plugs": (2, 12),
    "Ignition Coil": (6, 45), "Battery": (10, 60), "Oil Filter": (2, 15), "Primary Cover": (15, 110), "Cam Cover": (10, 80),
    "Oil Tank": (15, 110), "Oil Pan": (12, 80), "Clutch Cover": (10, 70), "Stator Cover": (8, 60), "Radiator": (30, 160),
    "Coolant Hoses": (4, 30), "Reed Valve": (8, 50),
    "Fuel Tank": (30, 240), "Seat": (12, 110), "Front Fender": (10, 90), "Rear Fender": (12, 110), "Headlight": (10, 70),
    "Tail Light": (5, 35), "Turn Signals": (4, 30), "Mirrors": (3, 25), "Speedometer": (10, 70), "License Plate Bracket": (2, 15),
    "Floorboards": (12, 70), "Side Covers": (8, 50), "Upper Fairing": (40, 280), "Side Fairings": (50, 320), "Belly Pan": (15, 90),
    "Windshield": (12, 70), "Seat Cowl": (15, 90), "License Plates": (5, 30), "Skid Plate": (8, 50),
    "Front Wheel": (30, 200), "Rear Wheel": (35, 220), "Front Tire": (15, 90), "Rear Tire": (18, 110), "Fork Legs": (40, 240),
    "Triple Clamp": (15, 110), "Handlebars": (8, 70), "Front Brake": (12, 80), "Front Brake Disc": (15, 90),
    "Master Cylinder": (10, 60), "Rear Brake": (10, 70), "Rear Brake Disc": (12, 70), "Swingarm": (30, 180),
    "Rear Shocks": (20, 140), "Chain": (10, 60), "Sprockets": (8, 50), "Footpegs": (4, 30), "Kickstand": (5, 30),
    # upgrades (pay more than stock, resell well, the car rule)
    "Drag Pipes": (60, 360), "Fishtail Mufflers": (50, 280), "Ape Hangers": (30, 180), "Solo Seat": (40, 220),
    "Sissy Bar": (25, 150), "Saddlebags": (60, 380), "Windshield": (30, 180), "Chrome Primary Cover": (40, 220),
    "Front Whitewall Tire": (30, 160), "Rear Whitewall Tire": (35, 190), "Performance Air Cleaner": (25, 160),
    "Cafe Fairing": (50, 300), "Clip-ons": (30, 160), "Bum-Stop Seat": (40, 230), "Rearsets": (40, 260),
    "Megaphone Mufflers": (50, 300), "4-into-1 Exhaust": (90, 520), "Bar-End Mirrors": (15, 90), "Fork Gaiters": (10, 60),
    "Slip-on Exhaust": (60, 360), "Double-Bubble Screen": (25, 140), "Fender Eliminator": (20, 120), "Frame Sliders": (20, 120),
    "Steering Damper": (40, 260), "Front Sport Tire": (35, 180), "Rear Sport Tire": (40, 220), "Performance Air Filter": (20, 140),
    "Performance Expansion Chamber": (60, 340), "Hand Guards": (15, 90), "Big Tank": (60, 320), "Rack and Panniers": (40, 260),
    "High Front Fender": (15, 90), "Motocross Bars": (25, 140),
    # batches 2-6: touring, police, scooter, sidecar and trike parts, more upgrades
    "Batwing Fairing": (60, 380), "Tour Pack": (50, 320), "Police Lights": (30, 180), "Siren": (20, 120),
    "Radio Box": (25, 150), "Engine Guard": (20, 120), "Lower Fairings": (30, 180), "Backrest": (20, 120),
    "Body Panels": (60, 360), "Floor Panel": (15, 90), "Leg Shield": (20, 140), "Front Basket": (8, 50), "Cargo Rack": (10, 70),
    "Sidecar Body": (120, 700), "Sidecar Frame": (60, 300), "Sidecar Wheel": (30, 200), "Sidecar Tire": (15, 90),
    "Sidecar Fender": (10, 70), "Rear Body": (120, 650), "Rear Axle": (60, 320), "Left Rear Wheel": (35, 220),
    "Right Rear Wheel": (35, 220), "Left Rear Tire": (18, 110), "Right Rear Tire": (18, 110), "Trunk Lid": (30, 180),
    "Aluminum Cases": (80, 460), "Crash Bars": (25, 160), "Adventure Screen": (20, 120), "Heated Grips": (15, 90),
    "Fog Lights": (20, 140), "Chrome Package": (60, 340), "Sport Exhaust": (80, 460), "Velocity Stacks": (20, 140),
    "Spotlights": (20, 140), "Big Bore Kit": (90, 520), "Lowered Shocks": (40, 220), "Custom Paint Tank": (60, 320),
    "Knobby Tires": (35, 200), "Supermoto Wheels": (90, 480), "Fork Brace": (20, 120), "Radiator Guards": (25, 140), "Steering Damper": (40, 260), "Belt Drive": (60, 320),
    "Drive Shaft": (40, 240), "Final Drive": (50, 300), "Radiator Shrouds": (12, 80), "Trunk": (60, 360),
    "CVT Cover": (20, 120), "Engine Cowl": (15, 90), "Headset": (30, 180), "Horn Cover": (8, 50), "Center Stand": (10, 60),
    "Sidecar Screen": (20, 120),
}

# A part's real bolt count; where they go is worked out from its pieces (n spots on its outward face) unless a
# shape is named: "axle" (one nut on the left end of the axle), "ring" (a circle on the outward face).
BOLTS = {
    "Crankcase": 4, "Front Cylinder": 4, "Rear Cylinder": 4, "Cylinders": 8, "Cylinder": 4,
    "Front Cylinder Head": 4, "Rear Cylinder Head": 4, "Cylinder Head": 10, "Front Rocker Cover": 6, "Rear Rocker Cover": 6,
    "Valve Cover": 10, "Pushrod Tubes": 2, "Carburetor": 2, "Air Cleaner": 3, "Exhaust Headers": 4, "Mufflers": 4,
    "Muffler": 2, "Expansion Chamber": 3, "Starter Motor": 2, "Kick Lever": 1, "Spark Plugs": 0, "Ignition Coil": 2,
    "Battery": 2, "Oil Filter": 0, "Primary Cover": ("ring", 12), "Cam Cover": ("ring", 9), "Oil Tank": 3, "Oil Pan": 10,
    "Clutch Cover": ("ring", 9), "Stator Cover": ("ring", 6), "Radiator": 3, "Coolant Hoses": 4, "Reed Valve": 4,
    "Fuel Tank": 4, "Seat": 2, "Front Fender": 4, "Rear Fender": 6, "Headlight": 2, "Tail Light": 2, "Turn Signals": 4,
    "Mirrors": 2, "Speedometer": 2, "License Plate Bracket": 2, "Floorboards": 4, "Side Covers": 2, "Upper Fairing": 6,
    "Side Fairings": 10, "Belly Pan": 4, "Windshield": 4, "Seat Cowl": 4, "License Plates": 3, "Skid Plate": 4,
    "Front Wheel": ("axle", 1), "Rear Wheel": ("axle", 1), "Front Tire": 0, "Rear Tire": 0, "Fork Legs": 4, "Triple Clamp": 3,
    "Handlebars": 4, "Front Brake": 2, "Front Brake Disc": ("ring", 5), "Master Cylinder": 2, "Rear Brake": 2,
    "Rear Brake Disc": ("ring", 4), "Swingarm": 1, "Rear Shocks": 4, "Chain": 1, "Sprockets": ("ring", 5), "Footpegs": 2,
    "Kickstand": 1,
    "Drag Pipes": 4, "Fishtail Mufflers": 4, "Ape Hangers": 4, "Solo Seat": 2, "Sissy Bar": 4, "Saddlebags": 6, "Windshield": 4,
    "Chrome Primary Cover": ("ring", 12), "Front Whitewall Tire": 0, "Rear Whitewall Tire": 0, "Performance Air Cleaner": 3,
    "Cafe Fairing": 4, "Clip-ons": 2, "Bum-Stop Seat": 2, "Rearsets": 4, "Megaphone Mufflers": 4, "4-into-1 Exhaust": 6,
    "Bar-End Mirrors": 2, "Fork Gaiters": 0, "Slip-on Exhaust": 2, "Double-Bubble Screen": 4, "Fender Eliminator": 2,
    "Frame Sliders": 2, "Steering Damper": 2, "Front Sport Tire": 0, "Rear Sport Tire": 0, "Performance Air Filter": 1,
    "Performance Expansion Chamber": 3, "Hand Guards": 4, "Big Tank": 4, "Rack and Panniers": 6, "High Front Fender": 4,
    "Motocross Bars": 4,
    "Batwing Fairing": 8, "Tour Pack": 6, "Police Lights": 4, "Siren": 2, "Radio Box": 4, "Engine Guard": 4,
    "Lower Fairings": 6, "Backrest": 2, "Body Panels": 12, "Floor Panel": 6, "Leg Shield": 6, "Front Basket": 2,
    "Cargo Rack": 4, "Sidecar Body": 8, "Sidecar Frame": 6, "Sidecar Wheel": ("axle", 1), "Sidecar Tire": 0,
    "Sidecar Fender": 3, "Rear Body": 10, "Rear Axle": 6, "Left Rear Wheel": ("axle", 1), "Right Rear Wheel": ("axle", 1),
    "Left Rear Tire": 0, "Right Rear Tire": 0, "Trunk Lid": 4, "Aluminum Cases": 6, "Crash Bars": 4, "Adventure Screen": 4,
    "Heated Grips": 2, "Fog Lights": 4, "Chrome Package": 8, "Sport Exhaust": 4, "Velocity Stacks": 4, "Spotlights": 4,
    "Big Bore Kit": 8, "Lowered Shocks": 4, "Custom Paint Tank": 4, "Knobby Tires": 0, "Supermoto Wheels": 2,
    "Fork Brace": 4, "Radiator Guards": 4, "Steering Damper": 2, "Belt Drive": 2, "Drive Shaft": 4, "Final Drive": ("ring", 6), "Radiator Shrouds": 4, "Trunk": 6,
    "CVT Cover": 8, "Engine Cowl": 4, "Headset": 4, "Horn Cover": 2, "Center Stand": 2, "Sidecar Screen": 4,
}


def parts_list(m):
    out = []
    for p in m.pieces:
        q = p.get("part") or (p["name"] if p.get("node") != FRAME else None)
        if q and q not in out:
            out.append(q)
    return out


def bike_box(m):
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in m.pieces:
        a, b = piece_box(p)
        lo = [min(x, y) for x, y in zip(lo, a)]
        hi = [max(x, y) for x, y in zip(hi, b)]
    return lo, hi


def bolt_spots(m, part, spec):
    if not spec:
        return []
    kind, n = spec if isinstance(spec, tuple) else ("face", spec)
    lo, hi = part_box(m, part)
    if kind == "axle":  # the axle nut: left end of the axle, at the wheel center
        y = (lo[1] + hi[1]) / 2
        x = (lo[0] + hi[0]) / 2
        return [[round(x, 2), round(y, 2), round(hi[2] + 0.5, 2)]]
    if kind == "ring":  # round covers, discs, sprockets: a circle on the outward (z) face
        cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
        zf = hi[2] + 0.4 if (lo[2] + hi[2]) >= 0 else lo[2] - 0.4
        r = min(hi[0] - lo[0], hi[1] - lo[1]) * 0.38
        return [[round(cx + r * math.cos(2 * math.pi * k / n + 0.4), 2), round(cy + r * math.sin(2 * math.pi * k / n + 0.4), 2),
                 round(zf, 2)] for k in range(n)]
    # n spots on the face looking out of the bike: sideways for most bike parts (you work on a bike from its sides)
    clo, chi = bike_box(m)
    best, axis, sign = -1, 2, 1
    for a in range(3):
        c, cc, ch = (lo[a] + hi[a]) / 2, (clo[a] + chi[a]) / 2, max((chi[a] - clo[a]) / 2, 1)
        score = abs(c - cc) / ch * (1.6 if a == 2 else 1.0)
        if score > best:
            best, axis, sign = score, a, (1 if c >= cc else -1)
    if abs((lo[2] + hi[2]) / 2) < 1.0 and axis == 2:  # centered parts (tank, seat, fenders): bolts on top
        axis, sign = 1, 1
    ua = (axis + 1) % 3
    long_u = (hi[ua] - lo[ua]) >= (hi[(axis + 2) % 3] - lo[(axis + 2) % 3])
    fr = [((k + 0.5) / n, 0.5) if long_u else (0.5, (k + 0.5) / n) for k in range(n)]
    return face(lo, hi, axis, sign, fr, inset=0.8)


def add_rules(m, swaps, deps, custom, bolts=None):
    """bolts: this bike's own counts where it differs from BOLTS. swaps: [(stock part, [upgrades])], deps: [(part, "attach"|"remove", [parts])], custom: the upgrades."""
    present = parts_list(m)
    rules = {}
    for p in present:
        r = {"custom": p in custom}
        if p in PRICES:
            r["cost"] = list(PRICES[p])
        r["bolts"] = bolt_spots(m, p, (bolts or {}).get(p, BOLTS.get(p, 2)))
        rules[p] = r
    bit = 0
    for stock, ups in swaps:
        stocks = stock if isinstance(stock, (list, tuple)) else [stock]
        ups = [u for u in ups if u in present]
        stocks = [x for x in stocks if x in present]
        if not stocks or not ups:
            continue
        for x in stocks:  # one bit per stock part, so stock parts of a group never swap with each other
            for u in ups:
                rules[u]["mutex"] = rules[u].get("mutex", 0) | (1 << bit)
            rules[x]["mutex"] = rules[x].get("mutex", 0) | (1 << bit)
            bit += 1
    assert bit <= 64
    for part, kind, names in deps:
        names = [n for n in names if n in present and n != part]
        if part in present and names:
            lst = rules[part].setdefault(kind, [])
            lst.extend(n for n in names if n not in lst)
    m.rules = rules
    return rules


def common_deps(m):
    """The order of work every bike shares (only names it has count)."""
    d = []
    for w in ("Front", "Rear"):
        d += [(f"{w} Tire", "attach", [f"{w} Wheel"]), (f"{w} Wheel", "remove", [f"{w} Tire"]),
              (f"{w} Whitewall Tire", "attach", [f"{w} Wheel"]), (f"{w} Wheel", "remove", [f"{w} Whitewall Tire"]),
              (f"{w} Sport Tire", "attach", [f"{w} Wheel"]), (f"{w} Wheel", "remove", [f"{w} Sport Tire"]),
              (f"{w} Brake Disc", "attach", [f"{w} Wheel"]), (f"{w} Wheel", "remove", [f"{w} Brake Disc", f"{w} Brake"])]
    d += [("Sprockets", "attach", ["Rear Wheel"]), ("Rear Wheel", "remove", ["Sprockets", "Chain"]),
          ("Chain", "attach", ["Sprockets"]),
          ("Swingarm", "remove", ["Rear Wheel", "Rear Shocks"]), ("Rear Wheel", "attach", ["Swingarm"]),
          ("Fork Legs", "remove", ["Front Wheel", "Front Fender", "High Front Fender", "Fork Gaiters"]),
          ("Front Wheel", "attach", ["Fork Legs"]), ("Fork Gaiters", "attach", ["Fork Legs"]),
          ("Triple Clamp", "remove", ["Fork Legs", "Handlebars", "Ape Hangers", "Clip-ons", "Motocross Bars", "Headlight",
                                      "Steering Damper"]),
          ("Fork Legs", "attach", ["Triple Clamp"]),
          ("Master Cylinder", "attach", ["Handlebars", "Ape Hangers", "Clip-ons", "Motocross Bars"]),
          ("Handlebars", "remove", ["Master Cylinder", "Mirrors"]), ("Ape Hangers", "remove", ["Master Cylinder", "Mirrors"]),
          ("Clip-ons", "remove", ["Master Cylinder", "Bar-End Mirrors"]), ("Motocross Bars", "remove", ["Master Cylinder", "Hand Guards"]),
          ("Hand Guards", "attach", ["Motocross Bars", "Handlebars"]), ("Bar-End Mirrors", "attach", ["Clip-ons", "Handlebars"]),
          ("Fuel Tank", "remove", ["Seat", "Solo Seat", "Bum-Stop Seat", "Side Fairings"]),
          ("Big Tank", "remove", ["Seat", "Side Fairings"]),
          ("Battery", "remove", ["Seat", "Solo Seat", "Bum-Stop Seat", "Side Covers"]),
          ("Air Cleaner", "attach", ["Carburetor"]), ("Performance Air Cleaner", "attach", ["Carburetor"]),
          ("Performance Air Filter", "attach", ["Carburetor"]),
          ("Carburetor", "remove", ["Air Cleaner", "Performance Air Cleaner", "Performance Air Filter", "Fuel Tank", "Big Tank"]),
          ("Mufflers", "attach", ["Exhaust Headers"]), ("Muffler", "attach", ["Exhaust Headers"]),
          ("Megaphone Mufflers", "attach", ["Exhaust Headers"]), ("Fishtail Mufflers", "attach", ["Exhaust Headers"]),
          ("Slip-on Exhaust", "attach", ["Exhaust Headers"]),
          ("Exhaust Headers", "remove", ["Mufflers", "Muffler", "Megaphone Mufflers", "Fishtail Mufflers", "Slip-on Exhaust", "Belly Pan"]),
          ("Headlight", "remove", ["Upper Fairing", "Cafe Fairing"]), ("Windshield", "attach", ["Upper Fairing"]),
          ("Double-Bubble Screen", "attach", ["Upper Fairing"]), ("Upper Fairing", "remove", ["Windshield", "Double-Bubble Screen", "Mirrors"]),
          ("Radiator", "remove", ["Side Fairings", "Coolant Hoses"]), ("Coolant Hoses", "attach", ["Radiator"]),
          ("Seat Cowl", "attach", ["Seat"]), ("Seat", "remove", ["Seat Cowl"]),
          ("Sissy Bar", "attach", ["Rear Fender"]), ("Rear Fender", "remove", ["Sissy Bar", "Tail Light", "License Plate Bracket", "Saddlebags"]),
          ("Tail Light", "attach", ["Rear Fender"]), ("Saddlebags", "attach", ["Rear Shocks"]),
          ("Rear Shocks", "remove", ["Saddlebags", "Rack and Panniers"]),
          ("Spark Plugs", "attach", ["Front Cylinder Head", "Rear Cylinder Head", "Cylinder Head"]),
          ("Chrome Primary Cover", "attach", ["Crankcase"]), ("Primary Cover", "attach", ["Crankcase"])]
    for c in ("Front ", "Rear ", ""):
        cyl = f"{c}Cylinder"
        d += [(f"{cyl} Head", "attach", [cyl]), (cyl, "remove", [f"{cyl} Head"]),
              (f"{c}Rocker Cover", "attach", [f"{cyl} Head"]),
              (f"{cyl} Head", "remove", [f"{c}Rocker Cover", "Spark Plugs", "Exhaust Headers", "Drag Pipes", "4-into-1 Exhaust",
                                         "Expansion Chamber", "Performance Expansion Chamber", "Pushrod Tubes"]),
              (cyl, "attach", ["Crankcase"])]
    d += [("Cylinders", "attach", ["Crankcase"]), ("Cylinders", "remove", ["Cylinder Head"]),
          ("Cylinder Head", "attach", ["Cylinders"]), ("Valve Cover", "attach", ["Cylinder Head"]),
          ("Cylinder Head", "remove", ["Valve Cover", "Carburetor"]),
          ("Crankcase", "remove", ["Front Cylinder", "Rear Cylinder", "Cylinders", "Cylinder", "Primary Cover", "Chrome Primary Cover",
                                   "Cam Cover", "Starter Motor", "Oil Pan", "Clutch Cover", "Stator Cover", "Chain", "Kick Lever",
                                   "Skid Plate", "Belly Pan"])]
    return d
