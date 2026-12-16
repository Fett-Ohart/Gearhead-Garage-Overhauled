"""ATVs, side-by-sides, go-karts, minibikes and dune buggies from code: shared pieces, the parts sets with real prices
and bolt counts, and the order of work. Like bikekit.py for the bikes: every vehicle is a Model Creator file that
MAKE CAR (gh_remodel car) turns into a vehicle; the style pass (bikestyle.style) makes them sit with the Enhanced
cars. Units as the cars: 64 per meter, +x front, +z left, ground G.

Types (data/kinds): "atv" (quads and side-by-sides, ids 650-699), "kart" (ids 700-749). Minibikes are bikes (ids
542-549) and dune buggies are cars (ids 470-479). Tires are each wheel's own part, so a tire job is a real job, and
they are fat balloon tires turned from a side profile (Spin pieces) with knobs, not the bikes' round tires.
"""
import re
import math

from parts import G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, TAN, PLAIN, GRILLE, LIGHT, TREAD, \
    GLASSF, ENGINE, BODY, GEAR, FRAME, part_box, piece_box  # noqa: F401
from bikekit import BikeModel, bolt_spots, parts_list, finned_cylinder, ALLOY, SILVER, TIRE, PAINT  # noqa: F401

LAMP = (0.95, 0.95, 0.88)
ORANGE = (0.95, 0.45, 0.08)
YELLOW_SPRING = (0.92, 0.72, 0.10)
RED_SPRING = (0.72, 0.10, 0.08)


class KindModel(BikeModel):
    """A Model Creator file of any vehicle type (car.json "kind"), with the bikes' fine pieces (0.25 units), Tubes and
    Shells."""

    def __init__(self, name, engine, kind):
        super().__init__(name, engine)
        self.kind = kind

    def save(self, path):
        # the Model Creator reads at most 1000 pieces (kMaxPieces; the rest would silently go missing from the vehicle)
        assert len(self.pieces) <= 1000, (self.name, len(self.pieces))
        # one part, one mode: MAKE CAR splits a part whose pieces sit in different regions into two parts of one name
        from collections import Counter
        regions = {}
        for p in self.pieces:
            if p.get("part"):
                regions.setdefault(p["part"], Counter())[p.get("region")] += 1
        for p in self.pieces:
            if p.get("part") and len(regions[p["part"]]) > 1:
                p["region"] = regions[p["part"]].most_common(1)[0][0]
        doc = super().save(path)
        doc["kind"] = self.kind
        # The builders put "Left" parts on +z, but the game (right-handed glTF) shows +z on the vehicle's RIGHT side,
        # so the names are swapped here: a "Left Front Wheel" then sits on the left in game, as on the official cars.
        doc = swap_sides(doc)
        import json
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc

    def shell(self, name, pos, sections, color=None, **kw):
        if color is not None:
            kw["color"] = color
        return super().shell(name, pos, sections, **kw)

    def box(self, name, pos, size, color=GRAY, **kw):
        """A box with softly rounded edges (2 steps per quarter round: the cars' budget, not the 4-step default)."""
        kw.setdefault("edge", min(1.2, min(size) * 0.3))
        kw.setdefault("steps", 1 if min(size) < 3 else 2)
        return self.add(name, "Box", pos, size, color, **kw)

    def rnd(self, name, pos, d, length, color=GRAY, axis="y", **kw):
        """A cylinder along x, y or z."""
        rot = kw.pop("rot", None) or {"x": (0, 0, 90), "y": (0, 0, 0), "z": (90, 0, 0)}[axis]
        kw.setdefault("smooth", True)
        return self.add(name, "Round", pos, (d, length, d), color, rot=rot, **kw)

    def spin(self, name, pos, profile, color=GRAY, axis="z", sides=24, **kw):
        """A shape turned from a side profile [(radius, height)...] round the given axis."""
        r = max(q[0] for q in profile)
        lo, hi = min(q[1] for q in profile), max(q[1] for q in profile)
        rot = {"x": (0, 0, 90), "y": (0, 0, 0), "z": (90, 0, 0)}[axis]
        kw.setdefault("smooth", True)
        return self.add(name, "Spin", pos, (2 * r, max(hi - lo, 0.25), 2 * r), color, rot=rot,
                        points=[[round(a, 2), round(b, 2)] for a, b in profile], sides=sides, **kw)


_SIDE = re.compile(r"\b(Left|Right)\b")


def swap_sides(v):
    """Every "Left" word becomes "Right" and back, in all strings (keys too) of a model document."""
    if isinstance(v, str):
        return _SIDE.sub(lambda mt: "Right" if mt.group(1) == "Left" else "Left", v)
    if isinstance(v, list):
        return [swap_sides(x) for x in v]
    if isinstance(v, dict):
        return {swap_sides(k): swap_sides(x) for k, x in v.items()}
    return v


def mirror_z(pts):
    return [(x, y, -z) for x, y, z in pts]


# ------------------------------------------------------------------------------------------------------------------
# Balloon tires and small wheels

def tyre_profile(R, w, rim_r, bulge=0.6):
    """Side profile of a fat low-pressure tire: bead at the rim, rounded sidewall, flat-ish tread. Closed loop."""
    h = w / 2
    sh = R - (R - rim_r) * 0.18  # shoulder radius
    return [(rim_r + 0.4, -h + 0.8), (rim_r + (R - rim_r) * 0.45, -h - bulge), (sh, -h + 0.2), (R, -h * 0.55),
            (R, h * 0.55), (sh, h - 0.2), (rim_r + (R - rim_r) * 0.45, h + bulge), (rim_r + 0.4, h - 0.8),
            (rim_r + 0.4, -h + 0.8)]


def wheel4(m, where, x, y, z, R, w, rim_r=None, *, rim=SILVER, style="steel", tread="knobby", knobs=14, part=None,
           tyre_part=None, lugs=4, out=1):
    """One wheel of a four-wheeler: the rim (dish, barrel, lug nuts, cap) is `part`, the tire `tyre_part`.
    out: +1 on the left (+z) side, -1 on the right, so the dish faces outwards."""
    rim_r = rim_r or R * 0.52
    part = part or f"{where} Wheel"
    tyre_part = tyre_part or f"{where} Tire"
    h = w / 2
    tyre_col = (0.15, 0.15, 0.16)
    m.spin(f"{tyre_part} Casing", (x, y, z), tyre_profile(R, w, rim_r), tyre_col, region=GEAR, sides=28,
           finish=TREAD if tread in ("knobby", "mud", "paddle") else 9, part=tyre_part)
    if tread in ("knobby", "mud"):  # tread blocks across the crown, staggered left and right (one piece each: the 400-piece cap)
        big = tread == "mud"
        n = knobs if not big else max(10, knobs - 6)
        for kk in range(n):
            a = 2 * math.pi * kk / n
            zz = z + (h * 0.22 if kk % 2 == 0 else -h * 0.22)
            dr = 0.9 if not big else 1.6
            cx, cy = x + (R + dr * 0.4) * math.cos(a), y + (R + dr * 0.4) * math.sin(a)
            m.add(f"{tyre_part} Knob {kk + 1}", "Box", (cx, cy, zz),
                  (max(0.8, R * (0.17 if not big else 0.24)), dr * 1.2, h * (1.05 if not big else 1.2)), tyre_col,
                  region=GEAR, rot=(0, (12 if kk % 2 else -12) if big else 0, math.degrees(a) + 90), part=tyre_part)
    elif tread == "paddle":  # sand paddles: tall cups straight across
        for k in range(10):
            a = 2 * math.pi * k / 10
            m.add(f"{tyre_part} Paddle {k + 1}", "Box", (x + (R + 0.8) * math.cos(a), y + (R + 0.8) * math.sin(a), z),
                  (1.0, 2.6, w * 0.92), tyre_col, region=GEAR, rot=(0, 0, math.degrees(a) + 90), part=tyre_part)
    # rim: barrel, outer dish and a hub
    zo = z + out * (h - 1.2)  # outer face
    m.spin(f"{part} Barrel", (x, y, z), [(rim_r, -h + 0.9), (rim_r + 0.9, -h + 0.6), (rim_r + 0.9, -h + 1.4), (rim_r - 0.2, -h + 2.2),
                                         (rim_r - 0.2, h - 2.2), (rim_r + 0.9, h - 1.4), (rim_r + 0.9, h - 0.6), (rim_r, h - 0.9),
                                         (rim_r - 0.6, h - 0.9), (rim_r - 0.6, -h + 0.9), (rim_r, -h + 0.9)], rim, region=GEAR, part=part)
    if style == "steel":  # pressed steel dish with round holes (the holes are dark rounds)
        m.spin(f"{part} Dish", (x, y, zo - out * 1.6), [(0, 0), (rim_r * 0.35, 0), (rim_r * 0.5, out * 0.9), (rim_r * 0.8, out * 0.9),
                                                       (rim_r - 0.4, out * 2.2), (rim_r - 0.4, out * 2.4)][::1], rim, region=GEAR, part=part)
        for k in range(4):
            a = 2 * math.pi * k / 4 + 0.3
            m.rnd(f"{part} Hole {k + 1}", (x + rim_r * 0.66 * math.cos(a), y + rim_r * 0.66 * math.sin(a), zo - out * 0.6),
                  rim_r * 0.2, 0.4, (0.08, 0.08, 0.09), axis="z", region=GEAR, part=part)
    else:  # cast alloy: a few spokes
        m.spin(f"{part} Face", (x, y, zo - out * 1.2), [(0, 0), (rim_r * 0.38, 0), (rim_r * 0.4, out * 0.8), (0, out * 0.8)], rim,
               region=GEAR, part=part)
        for k in range(5 if style == "cast" else 8):
            a = 2 * math.pi * k / (5 if style == "cast" else 8)
            m.add(f"{part} Spoke {k + 1}", "Box", (x + rim_r * 0.68 * math.cos(a), y + rim_r * 0.68 * math.sin(a), zo - out * 0.9),
                  (rim_r * 0.62, max(1.0, rim_r * 0.2), 1.2), rim, region=GEAR, rot=(0, 0, math.degrees(a)), edge=0.4, steps=1, part=part)
    m.rnd(f"{part} Hub", (x, y, zo - out * 0.3), rim_r * 0.42, 1.6, DARK, axis="z", region=GEAR, part=part)
    for k in range(lugs):
        a = 2 * math.pi * k / lugs + 0.785
        m.rnd(f"{part} Lug Nut {k + 1}", (x + rim_r * 0.24 * math.cos(a), y + rim_r * 0.24 * math.sin(a), zo + out * 0.7),
              max(0.8, rim_r * 0.09), 1.2, CHROME, axis="z", region=GEAR, part=part)
    m.add(f"{part} Cap", "Ball", (x, y, zo + out * 0.6), (rim_r * 0.22, rim_r * 0.22, 1.4), CHROME, region=GEAR, smooth=True, part=part)


def coilover(m, name, a, b, d, spring=RED_SPRING, coils=7, part=None, region=GEAR):
    """A shock with its spring from point a (bottom) to b (top): body, shaft, coil rings, eyes."""
    part = part or name
    dx, dy, dz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    ln = math.sqrt(dx * dx + dy * dy + dz * dz)
    m.tube(f"{name} Body", [a, (a[0] + dx * 0.55, a[1] + dy * 0.55, a[2] + dz * 0.55)], d * 0.7, DARK, region=region, part=part)
    m.tube(f"{name} Shaft", [(a[0] + dx * 0.5, a[1] + dy * 0.5, a[2] + dz * 0.5), b], d * 0.35, CHROME, region=region, part=part)
    ux, uy, uz = dx / ln, dy / ln, dz / ln
    az = math.degrees(math.acos(max(-1, min(1, uy))))
    hz = math.hypot(ux, uz)
    by = math.degrees(math.atan2(uz, -ux)) if hz > 1e-6 else 0
    for k in range(coils):
        t = 0.18 + 0.72 * k / max(1, coils - 1)
        m.add(f"{name} Coil {k + 1}", "Round", (a[0] + dx * t, a[1] + dy * t, a[2] + dz * t), (d * 1.25, 0.7, d * 1.25), spring,
              region=region, rot=(0, by, az), smooth=True, part=part)
    for nm, q in (("Lower", a), ("Upper", b)):
        m.rnd(f"{name} {nm} Eye", q, d * 0.6, d * 0.7, DARK, axis="z", region=region, part=part)


def rack(m, name, x0, x1, y, zw, *, color=BLACK, bars=3, rails=True, part=None, legs=()):
    """A tube luggage rack: a hoop round the edge, cross bars, optional raised side rails and legs down to the body."""
    part = part or name
    m.tube(f"{name} Hoop", [(x0 + 3, y, zw), (x1 - 3, y, zw), (x1, y, zw - 3), (x1, y, -zw + 3), (x1 - 3, y, -zw), (x0 + 3, y, -zw),
                            (x0, y, -zw + 3), (x0, y, zw - 3), (x0 + 3, y, zw)], 2.0, color, part=part, region=BODY)
    for k in range(1, bars + 1):
        x = x0 + (x1 - x0) * k / (bars + 1)
        m.tube(f"{name} Bar {k}", [(x, y, zw - 0.5), (x, y, -zw + 0.5)], 1.4, color, part=part, region=BODY)
    if rails:
        for sgn in (1, -1):
            m.tube(f"{name} Rail {'LR'[sgn < 0]}", [(x0 + 2, y, sgn * zw), (x0 + 5, y + 3.5, sgn * zw), (x1 - 5, y + 3.5, sgn * zw),
                                                    (x1 - 2, y, sgn * zw)], 1.6, color, part=part, region=BODY)
    for k, (lx, lz, ly) in enumerate(legs):
        m.tube(f"{name} Leg {k + 1}", [(lx, y, lz), (lx, ly, lz)], 1.8, color, part=part, region=BODY)


def lamp(m, name, pos, d, *, color=LAMP, housing=BLACK, facing="x", part=None, rim=None):
    """A round lamp: housing, lens."""
    part = part or name
    sgn = 1 if facing in ("x", "+x") else -1
    m.rnd(f"{name} Housing", (pos[0] - sgn * 1.0, pos[1], pos[2]), d + 1, 2.4, housing, axis="x", region=BODY, part=part)
    m.rnd(f"{name} Lens", (pos[0] + sgn * 0.5, pos[1], pos[2]), d, 0.8, color, axis="x", region=BODY, finish=LIGHT, part=part)


def grips_and_levers(m, name, x, y, zw, color=BLACK, part=None):
    part = part or name
    for sgn, side in ((1, "Left"), (-1, "Right")):
        m.rnd(f"{name} {side} Grip", (x, y, sgn * (zw - 3.5)), 2.6, 7, (0.13, 0.13, 0.14), axis="z", region=BODY, finish=9, part=part)
        m.tube(f"{name} {side} Lever", [(x + 1.2, y + 0.8, sgn * (zw - 8)), (x + 4.5, y + 0.2, sgn * (zw - 5)), (x + 4.5, y - 0.5, sgn * (zw - 1))],
               1.0, SILVER, region=BODY, part=part)


# ------------------------------------------------------------------------------------------------------------------
# Small engines (karts, minibikes): a horizontal-shaft 4-stroke with its shroud and pull start

def small_engine(m, x, y, z, *, out=-1, color=(0.62, 0.10, 0.08), size=1.0, prefix="", big=False):
    """A 196-212 cc lawnmower-style engine with its crankshaft across the vehicle (z): block, finned cylinder leaning
    forward, fan shroud with the recoil starter on the outward side, air filter, muffler, its own fuel tank.
    out: the side the shroud (and pull start) faces (+1 left, -1 right). Parts: Engine Block (special 1), Cylinder
    Head, Recoil Starter (special 2), Air Filter, Muffler, Carburetor, Fuel Tank, Spark Plug(s)."""
    k = size * (1.12 if big else 1.0)
    m.box(prefix + "Engine Block Case", (x, y, z), (15 * k, 13 * k, 12 * k), SILVER, region=ENGINE, special=1, edge=2, part=prefix + "Engine Block")
    m.box(prefix + "Engine Block Sump", (x, y - 7.5 * k, z), (17 * k, 2.5 * k, 13 * k), SILVER, region=ENGINE, edge=0.8, part=prefix + "Engine Block")
    for j in range(6):  # finned cylinder pointing forward and up
        m.add(f"{prefix}Cylinder Fin {j + 1}", "Box", (x + (9 + j * 1.6) * k, y + (3 + j * 0.5) * k, z), (0.8 * k, 11 * k, 11 * k), SILVER,
              region=ENGINE, rot=(0, 0, 20), edge=0.3, part=prefix + "Engine Block")
    m.box(prefix + "Head Body", (x + 19.5 * k, y + 6 * k, z), (3.5 * k, 11 * k, 10.5 * k), SILVER, region=ENGINE, rot=(0, 0, 20), edge=1,
          part=prefix + "Cylinder Head")
    m.box(prefix + "Valve Cover Plate", (x + 15 * k, y + 10.5 * k, z + out * 0.5), (7 * k, 2 * k, 8 * k), DARK, region=ENGINE, edge=0.6,
          part=prefix + "Cylinder Head")
    m.rnd(prefix + "Spark Plug Body", (x + 21.5 * k, y + 8 * k, z - out * 2), 1.4 * k, 3 * k, WHITE, axis="x", region=ENGINE, part=prefix + "Spark Plug")
    zs = z + out * 8 * k  # shroud: painted fan cover on the outward side, recoil starter in its middle
    m.spin(prefix + "Shroud Shell", (x - 1 * k, y + 1.5 * k, zs), [(0, out * 2.6 * k), (8 * k, out * 2.6 * k), (10.5 * k, out * 1.2 * k),
                                                               (11 * k, -out * 1.6 * k), (10.8 * k, -out * 2.4 * k)], color, region=ENGINE,
           sides=24, part=prefix + "Engine Shroud")
    m.box(prefix + "Shroud Top", (x + 3 * k, y + 9.5 * k, z + out * 3 * k), (18 * k, 3 * k, 12 * k), color, region=ENGINE, edge=1.2,
          part=prefix + "Engine Shroud")
    m.rnd(prefix + "Recoil Cup", (x - 1 * k, y + 1.5 * k, zs + out * 3.2 * k), 7 * k, 1.6 * k, DARK, axis="z", region=ENGINE, special=2,
          part=prefix + "Recoil Starter")
    m.tube(prefix + "Pull Rope", [(x - 1 * k, y + 5.5 * k, zs + out * 3.6 * k), (x - 1 * k, y + 9 * k, zs + out * 4.4 * k)], 0.5,
           (0.85, 0.85, 0.80), region=ENGINE, part=prefix + "Recoil Starter")
    m.box(prefix + "Pull Handle", (x - 1 * k, y + 9.6 * k, zs + out * 4.4 * k), (4.5 * k, 1.4 * k, 1.4 * k), BLACK, region=ENGINE, edge=0.5,
          part=prefix + "Recoil Starter")
    m.box(prefix + "Carb Body", (x + 4 * k, y + 4 * k, z - out * 8.5 * k), (5 * k, 5 * k, 4 * k), ALLOY, region=ENGINE, edge=0.8,
          part=prefix + "Carburetor")
    m.box(prefix + "Air Filter Box", (x + 4 * k, y + 5 * k, z - out * 12.5 * k), (9 * k, 9 * k, 4 * k), BLACK, region=ENGINE, edge=1.4,
          part=prefix + "Air Filter")
    m.box(prefix + "Fuel Tank Body", (x - 3 * k, y + 13.5 * k, z - out * 1 * k), (12 * k, 6 * k, 10 * k), color, region=ENGINE, edge=2,
          part=prefix + "Fuel Tank")
    m.rnd(prefix + "Fuel Cap", (x - 6 * k, y + 17 * k, z - out * 1 * k), 3 * k, 1.2 * k, BLACK, region=ENGINE, part=prefix + "Fuel Tank")
    return {"exhaust": (x + 21 * k, y + 2 * k, z + out * 2 * k), "output": (x, y - 2 * k, z - out * 8 * k), "top": y + 17 * k}


# ------------------------------------------------------------------------------------------------------------------
# Rules: prices, bolts, order of work (same shape as bikekit's)

PRICES = {
    # engine and drivetrain (ATVs share the bike engine parts' names and prices in bikekit.PRICES)
    "CVT Cover": (20, 130), "Drive Belt": (15, 90), "Front Differential": (60, 360), "Rear Differential": (60, 340),
    "Front Drive Shaft": (25, 150), "Rear Drive Shaft": (25, 150), "Left Front CV Axle": (25, 160), "Right Front CV Axle": (25, 160),
    "Left Rear CV Axle": (25, 160), "Right Rear CV Axle": (25, 160), "Rear Axle": (50, 280), "Oil Cooler": (20, 120),
    "Recoil Starter": (8, 50), "Engine Block": (60, 360), "Engine Shroud": (10, 60), "Air Filter": (4, 30), "Spark Plug": (2, 10),
    "Clutch": (15, 90), "Torque Converter": (40, 220), "Jackshaft": (10, 60), "Exhaust Header": (15, 110),
    # body
    "Front Fenders": (60, 320), "Rear Fenders": (60, 320), "Front Rack": (25, 150), "Rear Rack": (25, 160), "Tank Cover": (25, 140),
    "Headlights": (15, 90), "Handlebar Light": (10, 60), "Instrument Pod": (15, 90), "Left Footwell": (15, 90),
    "Right Footwell": (15, 90), "Front Bumper": (15, 110), "Rear Hitch": (8, 50), "Mud Flaps": (4, 30), "Hood": (40, 260),
    "Grille": (15, 90), "Dash": (30, 180), "Steering Wheel": (15, 110), "Bench Seat": (40, 240), "Seat Backs": (20, 140),
    "Roll Cage": (80, 420), "Cargo Bed": (90, 480), "Tailgate": (20, 140), "Side Nets": (10, 60), "Floor Panels": (20, 120),
    "Nose Cone": (20, 140), "Side Pods": (25, 160), "Front Panel": (15, 90), "Rear Bumper": (15, 110), "Nerf Bars": (25, 150),
    "License Plate": (4, 25), "Fiberglass Body": (200, 1100), "Body Tub": (200, 1100),
    "Seat Cover": (15, 90), "LED Light Pod": (15, 110), "Rear Grab Bar": (20, 120),
    # running gear
    "Left Front A-Arms": (30, 180), "Right Front A-Arms": (30, 180), "Left Rear A-Arms": (30, 180), "Right Rear A-Arms": (30, 180),
    "Left Front Shock": (25, 160), "Right Front Shock": (25, 160), "Left Rear Shock": (25, 160), "Right Rear Shock": (25, 160),
    "Rear Shock": (30, 190), "Steering Stem": (20, 120), "Steering Column": (20, 120), "Tie Rods": (10, 60), "Spindles": (20, 120),
    "Front Brakes": (20, 130), "Rear Brakes": (20, 130), "Rear Brake": (12, 80), "Brake Disc": (10, 60), "Swingarm": (35, 200),
    "Chain": (8, 50), "Sprockets": (8, 45), "Skid Plate": (10, 70), "Front Axle": (25, 150), "Rear Axle Bearings": (8, 50),
    "Left Front Wheel": (25, 140), "Right Front Wheel": (25, 140), "Left Rear Wheel": (25, 150), "Right Rear Wheel": (25, 150),
    "Left Front Tire": (18, 95), "Right Front Tire": (18, 95), "Left Rear Tire": (20, 110), "Right Rear Tire": (20, 110),
    "Left Middle Wheel": (25, 150), "Right Middle Wheel": (25, 150), "Left Middle Tire": (20, 110), "Right Middle Tire": (20, 110),
    "Pedals": (8, 50), "Seat": (12, 90),
    # upgrades
    "Winch": (60, 380), "Snow Plow": (90, 520), "Big-Bore Kit": (80, 460), "Slip-on Exhaust": (60, 340), "Light Bar": (30, 190),
    "Gun Boot": (25, 150), "Storage Box": (25, 160), "Brush Guard": (30, 180), "Rear Bumper Guard": (25, 150),
    "Aluminum Skid Plates": (40, 240), "Performance Air Filter": (20, 120), "Hand Guards": (15, 90),
    "Left Front Mud Tire": (40, 200), "Right Front Mud Tire": (40, 200), "Left Rear Mud Tire": (45, 220), "Right Rear Mud Tire": (45, 220),
    "Left Rear Paddle Tire": (50, 260), "Right Rear Paddle Tire": (50, 260),
    "Left Front Racing Slick": (25, 120), "Right Front Racing Slick": (25, 120), "Left Rear Racing Slick": (30, 140), "Right Rear Racing Slick": (30, 140),
    "Roof": (50, 300), "Windshield": (40, 240), "Doors": (60, 360), "Power Dump Bed": (120, 620), "Racing Seats": (60, 340),
    "Long-Travel A-Arms": (120, 640), "Big Engine": (120, 520), "Header Pipe": (20, 120), "Big Carb": (25, 140),
    "Padded Seat": (20, 120), "Chrome Fenders": (25, 140), "Headlight Kit": (15, 90), "Sissy Bar": (20, 120),
    "Dual Carbs": (90, 480), "Chrome Bumpers": (30, 180), "Full Roll Cage": (90, 480), "Bucket Seats": (60, 340),
    "Racing Exhaust": (60, 340), "Front Knobby Tire": (25, 120), "Rear Knobby Tire": (25, 130),
}

BOLTS = {
    "CVT Cover": 10, "Drive Belt": 0, "Front Differential": 4, "Rear Differential": 4, "Front Drive Shaft": 2, "Rear Drive Shaft": 2,
    "Left Front CV Axle": 2, "Right Front CV Axle": 2, "Left Rear CV Axle": 2, "Right Rear CV Axle": 2, "Rear Axle": ("axle", 1),
    "Oil Cooler": 2, "Recoil Starter": 3, "Engine Block": 4, "Engine Shroud": 4, "Air Filter": 1, "Spark Plug": 0, "Clutch": 1,
    "Torque Converter": 3, "Jackshaft": 2, "Exhaust Header": 2,
    "Front Fenders": 8, "Rear Fenders": 8, "Front Rack": 4, "Rear Rack": 4, "Tank Cover": 4, "Headlights": 4, "Handlebar Light": 2,
    "Instrument Pod": 2, "Left Footwell": 4, "Right Footwell": 4, "Front Bumper": 4, "Rear Hitch": 2, "Mud Flaps": 2, "Hood": 4,
    "Grille": 4, "Dash": 6, "Steering Wheel": 1, "Bench Seat": 4, "Seat Backs": 4, "Roll Cage": 8, "Cargo Bed": 6, "Tailgate": 2,
    "Side Nets": 4, "Floor Panels": 6, "Nose Cone": 3, "Side Pods": 4, "Front Panel": 2, "Rear Bumper": 4, "Nerf Bars": 4,
    "License Plate": 2, "Fiberglass Body": 12, "Body Tub": 12,
    "Left Front A-Arms": 4, "Right Front A-Arms": 4, "Left Rear A-Arms": 4, "Right Rear A-Arms": 4, "Left Front Shock": 2,
    "Right Front Shock": 2, "Left Rear Shock": 2, "Right Rear Shock": 2, "Rear Shock": 2, "Steering Stem": 3, "Steering Column": 3,
    "Tie Rods": 4, "Spindles": 4, "Front Brakes": 4, "Rear Brakes": 4, "Rear Brake": 2, "Brake Disc": ("ring", 4), "Swingarm": 2,
    "Chain": 1, "Sprockets": ("ring", 4), "Skid Plate": 4, "Front Axle": 2, "Rear Axle Bearings": 4,
    "Left Front Wheel": ("ring", 4), "Right Front Wheel": ("ring", 4), "Left Rear Wheel": ("ring", 4), "Right Rear Wheel": ("ring", 4),
    "Left Middle Wheel": ("ring", 4), "Right Middle Wheel": ("ring", 4),
    "Left Front Tire": 0, "Right Front Tire": 0, "Left Rear Tire": 0, "Right Rear Tire": 0, "Left Middle Tire": 0, "Right Middle Tire": 0,
    "Pedals": 2, "Seat": 2,
    "Winch": 4, "Snow Plow": 4, "Big-Bore Kit": 4, "Slip-on Exhaust": 2, "Light Bar": 2, "Gun Boot": 4, "Storage Box": 4,
    "Brush Guard": 4, "Rear Bumper Guard": 4, "Aluminum Skid Plates": 8, "Performance Air Filter": 1, "Hand Guards": 4,
    "Left Front Mud Tire": 0, "Right Front Mud Tire": 0, "Left Rear Mud Tire": 0, "Right Rear Mud Tire": 0,
    "Left Rear Paddle Tire": 0, "Right Rear Paddle Tire": 0, "Left Front Racing Slick": 0, "Right Front Racing Slick": 0,
    "Left Rear Racing Slick": 0, "Right Rear Racing Slick": 0, "Roof": 6, "Windshield": 4, "Doors": 6, "Power Dump Bed": 6,
    "Racing Seats": 4, "Long-Travel A-Arms": 8, "Big Engine": 4, "Header Pipe": 2, "Big Carb": 2, "Padded Seat": 2,
    "Chrome Fenders": 4, "Headlight Kit": 2, "Sissy Bar": 2, "Dual Carbs": 4, "Chrome Bumpers": 8, "Full Roll Cage": 10,
    "Bucket Seats": 4, "Racing Exhaust": 4, "Front Knobby Tire": 0, "Rear Knobby Tire": 0,
}


def add_rules(m, swaps, deps, custom, bolts=None, prices=None):
    """As bikekit.add_rules, with these parts' prices and bolts on top of the bike ones."""
    import bikekit
    present = parts_list(m)
    allp = dict(bikekit.PRICES)
    allp.update(PRICES)
    allp.update(prices or {})
    allb = dict(bikekit.BOLTS)
    allb.update(BOLTS)
    allb.update(bolts or {})
    rules = {}
    for p in present:
        r = {"custom": p in custom}
        if p in allp:
            r["cost"] = list(allp[p])
        r["bolts"] = bolt_spots(m, p, allb.get(p, 2))
        rules[p] = r
    bit = 0
    for stock, ups in swaps:
        stocks = stock if isinstance(stock, (list, tuple)) else [stock]
        ups = [u for u in ups if u in present]
        stocks = [x for x in stocks if x in present]
        if not stocks or not ups:
            continue
        for x in stocks:
            for u in ups:
                rules[u]["mutex"] = rules[u].get("mutex", 0) | (1 << bit)
            rules[x]["mutex"] = rules[x].get("mutex", 0) | (1 << bit)
            bit += 1
    assert bit <= 64, bit
    for part, kind, names in deps:
        names = [n for n in names if n in present and n != part]
        if part in present and names:
            lst = rules[part].setdefault(kind, [])
            lst.extend(n for n in names if n not in lst)
    m.rules = rules
    return rules


def tally(m):
    stock = [p for p, r in m.rules.items() if not r["custom"]]
    custom = [p for p, r in m.rules.items() if r["custom"]]
    return (len(stock), sum(len(m.rules[p]["bolts"]) for p in stock), len(custom), sum(len(m.rules[p]["bolts"]) for p in custom))


CORNERS = ("Left Front", "Right Front", "Left Rear", "Right Rear")


def wheel_deps(corners=CORNERS, extra_tyres=("Mud Tire", "Paddle Tire", "Racing Slick")):
    d = []
    for c in corners:
        tires = [f"{c} Tire"] + [f"{c} {t}" for t in extra_tyres]
        for t in tires:
            d.append((t, "attach", [f"{c} Wheel"]))
        d.append((f"{c} Wheel", "remove", tires))
    return d
