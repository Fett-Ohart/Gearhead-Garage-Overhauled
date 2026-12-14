"""Helpers to write model-creator files (userdata/models/*.json) from code.

Units are the game's: x along the car (+x = front), y up (ground at -41.15), z across (+z = the car's left).
Shapes, sizes and rotations mean exactly what they mean in the model creator (src/modeler.cpp).
"""
import json

G = -41.15  # ground

BLACK = (0.09, 0.09, 0.10)
DARK = (0.30, 0.30, 0.32)
GRAY = (0.55, 0.55, 0.58)
CHROME = (0.85, 0.85, 0.88)
WHITE = (0.95, 0.95, 0.95)
RED = (0.75, 0.12, 0.10)
AMBER = (0.95, 0.50, 0.10)
GLASS = (0.55, 0.75, 0.85)
TAN = (0.55, 0.38, 0.22)
HUB = (0.70, 0.70, 0.70)  # the model creator's default wheel color: drawn as a light chrome hub

PLAIN, GRILLE, LIGHT, TREAD, GLASSF = 0, 1, 2, 3, 4
ENGINE, BODY, GEAR = 1, 2, 3


class Model:
    def __init__(self, name):
        self.name = name
        self.pieces = []
        self.trims = []  # Model Creator 2 trims: names; pieces with only=[...] are in those trims alone
        self.rules = {}  # part name -> {custom, cost, bolts, attach, remove, mutex} (MAKE CAR's part setup)
        self.library = []  # official library part ids MAKE CAR fits onto the car (tires and rims, kit.tyres_rims)
        self.engine = ""  # engine sound type (data/sound/model_engines.json): MAKE CAR writes it to car.json "engine"

    def add(self, name, shape, pos, size, color=GRAY, paint=False, finish=PLAIN, region=BODY, special=0, rot=(0, 0, 0),
            **extra):
        """extra: Model Creator 2 fields: edge (rounded box edges), smooth, part (group into one car part),
        points/cuts (outline), sections (shell), only (trims)."""
        assert name not in {p["name"] for p in self.pieces}, name
        assert all(s >= 0.25 for s in size), (name, size)   # (the Model Creator takes 0.25: the bikes' fine pieces)
        p = {"name": name, "shape": shape, "region": region,
             "pos": [round(v, 2) for v in pos], "rot": [round(v, 2) for v in rot],
             "size": [round(v, 2) for v in size], "color": list(color), "paint": paint,
             "finish": finish, "special": special}
        p.update(extra)
        self.pieces.append(p)
        return p

    def outline(self, name, pts, z0, z1, cuts=(), **kw):
        """An outline piece: pts are (x, y) in the car's side view (counter-clockwise), pushed out from z0 to z1;
        cuts are round cut-outs (x, y, radius) in the same view, e.g. wheel arches."""
        xs, ys_ = [q[0] for q in pts], [q[1] for q in pts]
        cx, cy = (min(xs) + max(xs)) / 2, (min(ys_) + max(ys_)) / 2
        local = [[round(x - cx, 2), round(y - cy, 2)] for x, y in pts]
        lc = [[round(x - cx, 2), round(y - cy, 2), round(r, 2)] for x, y, r in cuts]
        return self.add(name, "Outline", (cx, cy, (z0 + z1) / 2), (max(xs) - min(xs), max(ys_) - min(ys_), abs(z1 - z0)),
                        points=local, cuts=lc, **kw)

    def outline_pair(self, name, pts, za, zb, cuts=(), **kw):
        self.outline("Left " + name, pts, za, zb, cuts, **kw)
        self.outline("Right " + name, pts, -zb, -za, cuts, **kw)

    def span(self, name, shape, x0, x1, y0, y1, z0, z1, **kw):
        """A piece filling the box x0..x1, y0..y1, z0..z1 (shape's own axes)."""
        return self.add(name, shape, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                 (abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)), **kw)

    def pair(self, name, shape, x0, x1, y0, y1, za, zb, **kw):
        """Left (+z) and right (-z) copies: za..zb are the left one's z (both positive)."""
        rot = kw.pop("rot", (0, 0, 0))
        self.span("Left " + name, shape, x0, x1, y0, y1, za, zb, rot=rot, **kw)
        self.span("Right " + name, shape, x0, x1, y0, y1, -zb, -za, rot=(-rot[0], -rot[1], rot[2]), **kw)

    def pair_at(self, name, shape, pos, size, **kw):
        rot = kw.pop("rot", (0, 0, 0))
        self.add("Left " + name, shape, pos, size, rot=rot, **kw)
        self.add("Right " + name, shape, (pos[0], pos[1], -pos[2]), size, rot=(-rot[0], -rot[1], rot[2]), **kw)

    # -- common groups --
    def wheels(self, xf, xr, z, dia, width, hub=HUB, rear_dual=False):
        y = G + dia / 2
        for side, sz in (("Left", 1), ("Right", -1)):
            for where, x in (("Front", xf), ("Rear", xr)):
                self.add(f"{side} {where} Wheel", "Wheel", (x, y, sz * z), (dia, dia, width), color=hub, region=GEAR)

    def drivetrain(self, x_engine, y_floor, x_rear_axle, z_exhaust, x_cab, y_seat, z_seat, rwd=True, scale=1.0, x_tail=None):
        """Engine bay, exhaust and interior, the same parts the official cars have, plus the water pump, spark plug
        wires and exhaust manifolds. Returns where things went (for the parts kit)."""
        s = scale
        e = x_engine
        b = y_floor
        self.add("Engine Block", "Box", (e, b + 20 * s, 0), (64 * s, 38 * s, 44 * s), DARK, region=ENGINE, special=1)
        self.pair_at("Cylinder Head", "Box", (e, b + 44 * s, 17 * s), (60 * s, 10 * s, 16 * s), color=RED, region=ENGINE)
        self.add("Air Filter", "Round", (e, b + 55 * s, 0), (36 * s, 9 * s, 36 * s), CHROME, region=ENGINE)
        self.add("Fan", "Wheel", (e + 40 * s, b + 22 * s, 0), (32 * s, 32 * s, 4), DARK, region=ENGINE, special=3, rot=(0, 90, 0))
        self.add("Starter", "Round", (e - 20 * s, b + 6 * s, 28 * s), (11 * s, 24 * s, 11 * s), DARK, region=ENGINE, special=2, rot=(0, 0, 90))
        self.add("Alternator", "Round", (e + 30 * s, b + 38 * s, -24 * s), (14 * s, 12 * s, 14 * s), GRAY, region=ENGINE, rot=(0, 0, 90))
        self.add("Radiator", "Box", (e + 52 * s, b + 24 * s, 0), (5, 40 * s, 66 * s), DARK, finish=GRILLE, region=ENGINE)
        # on the radiator support, behind the radiator on the left (clear of the fan)
        self.add("Battery", "Box", (e + 43 * s - 2.5, b + 36 * s, 27.5 * s), (18 * s, 15 * s, 15 * s), BLACK, region=ENGINE)
        # behind the fan on the front of the block
        lp = max(1.5, min(5.0, 8 * s - 2.6))
        self.add("Water Pump", "Round", (e + 32 * s + lp / 2, b + 15 * s, 0), (12 * s, lp, 12 * s), GRAY, region=ENGINE, rot=(0, 0, 90))
        # down the outside of each head, joined by a loom along the top
        for side, sz in (("Left", 1), ("Right", -1)):
            zo = sz * (25 * s + 0.8)
            for i, xx in enumerate((-18, 0, 18)):
                self.add(f"{side} Plug Wire {i + 1}", "Box", (e + xx * s, b + 44 * s, zo), (1.6, 8 * s, 1.6), (0.15, 0.30, 0.85),
                         region=ENGINE, part="Spark Plug Wires")
            self.add(f"{side} Plug Wire Loom", "Box", (e, b + 48 * s + 0.8, zo), (40 * s, 1.6, 1.6), (0.15, 0.30, 0.85),
                     region=ENGINE, part="Spark Plug Wires")
            self.add(f"{side} Exhaust Manifold", "Box", (e - 2 * s, b + 30 * s, sz * (22 * s + 3)), (42 * s, 8 * s, 6), (0.40, 0.30, 0.25),
                     region=ENGINE, part="Exhaust Manifold")
        rear_axle = None
        if rwd:
            length = e - 32 * s - x_rear_axle
            self.add("Driveshaft", "Round", ((e - 32 * s + x_rear_axle) / 2, b + 4, 0), (6, length, 6), DARK, region=GEAR, rot=(0, 0, 90))
            self.add("Rear Axle", "Round", (x_rear_axle, b + 4, 0), (12, 2 * z_exhaust + 20, 12), DARK, region=GEAR, rot=(90, 0, 0))
        # pipe from the engine to the muffler (ahead of the rear axle), tail pipe to just past the back of the car
        xm = x_rear_axle + 38
        tail = (x_rear_axle - 60) if x_tail is None else x_tail - 3
        self.add("Exhaust Pipe", "Round", ((e - 30 * s + xm + 22) / 2, b - 2, -z_exhaust), (5, e - 30 * s - xm - 22, 5), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Muffler", "Round", (xm, b - 2, -z_exhaust), (13, 44, 13), DARK, region=GEAR, rot=(0, 0, 90))
        self.add("Tail Pipe", "Round", ((xm - 22 + tail) / 2, b - 2, -z_exhaust), (5, xm - 22 - tail, 5), CHROME, region=GEAR,
                 rot=(0, 0, 90), part="Muffler")
        self.pair_at("Seat", "Box", (x_cab, y_seat, z_seat), (34, 9, 32), color=TAN, part="Seats")
        self.pair_at("Seat Back", "Box", (x_cab - 18, y_seat + 18, z_seat), (7, 32, 32), color=TAN, rot=(0, 0, 10), part="Seats")
        # the driver on -z here: the game shows the glTF right-handed, so this model's -z ("Right" pieces) is the car's
        # left as seen in the game (12.36; as tools/parts/spec_tbird.py found for the official cars)
        self.add("Steering Wheel", "Wheel", (x_cab + 34, y_seat + 26, -z_seat), (24, 24, 3), BLACK, rot=(0, 90, -30))
        return dict(e=e, b=b, s=s, xm=xm, tail=tail, z_exhaust=z_exhaust, x_cab=x_cab, y_seat=y_seat, z_seat=z_seat, rwd=rwd,
                    x_rear_axle=x_rear_axle)

    def save(self, path):
        pieces = [{k: v for k, v in p.items() if not k.startswith("_")} for p in self.pieces]  # no working marks
        doc = {"format": 1, "name": self.name, "pieces": pieces, "car": "", "blueprint_side": "", "blueprint_top": ""}
        if self.trims:
            doc.update({"trims": self.trims, "trim_cars": [""] * len(self.trims), "trim": -1})
        if self.engine:
            doc["engine"] = self.engine
        if self.rules:
            doc["rules"] = self.rules
        if self.library:
            doc["library"] = self.library
        if getattr(self, "pictures", None):  # piece pictures (dress.py / art.py): embedded PNG files
            import base64
            doc["pictures"] = [{"name": k, "png": base64.b64encode(v).decode()} for k, v in self.pictures.items()]
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc


import math


# 12.32 de-plastic pass: the roundness of painted shells' cross-section corners (nose / tail ends, hood and deck
# lids): tight radii between flatter faces, like pressed steel, instead of one big radius everywhere
# 12.33 (car pass v7): tighter again (were 0.26, 0.3), the ends and lids still read pillowy beside the official cars
TIGHT_END, TIGHT_LID = 0.2, 0.22

ARCH = 10  # Model Creator 2 cars: fenders reach this far past the wheel on each side, with a round arch cut out
# 12.33: the arch cut-out's gap round the tire (was 3: the tires looked small and lost in their arches; real cars
# show about 3-4 cm of gap at the top of the arch, 2.4 units at 64 a meter and the 1.1 official scale)
AG = 2.4
WHEEL_INSET = 0.6  # 12.33: the tire's outer side wall this far inside the body side over the wheel (was about 2-4)


def flush_z(prof, R, tw, axs, z_old):
    """The wheels' center z (left side) with the tires' outer side walls WHEEL_INSET inside the body side over the
    wheels, like a real car's tires filling their arches (12.33; z_old: the builder's old inset z, never moved in)."""
    if prof is None:
        return z_old
    face = min(prof.side_z(G + 1.6 * R, ax) for ax in axs) - WHEEL_INSET
    return round(max(z_old, min(face - tw / 2, prof.hw - tw / 2 - 0.3)), 3)


def corner_box(x0, x1, y0, y1, c=4.0):
    """A rectangle outline with extra points c from each corner, so smoothing rounds only the corners (a small
    radius) instead of turning the whole panel into a bubble."""
    c = min(c, (x1 - x0) / 4, (y1 - y0) / 4)
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0), (x1, y0 + c), (x1, y1 - c), (x1, y1), (x1 - c, y1), (x0 + c, y1), (x0, y1),
            (x0, y1 - c), (x0, y0 + c), (x0, y0)]


def arch_panel(m, name, x0, x1, y0, y1, ax, R, za, zb, gap=3, **kw):
    """A side panel (pair) from x0..x1, y0..y1 with a wheel arch round the wheel at ax."""
    m.outline_pair(name, corner_box(x0, x1, y0, y1), za, zb, cuts=[(ax, G + R, R + gap)], paint=True, smooth=True, **kw)


def lower_body(m, *, xf, xr, axf, axr, R, tw, W, ys, yb, doors, core_name="Body", prof=None, lips=True,
               body_line=None, rocker=True, nose_tuck=4.0, tail_tuck=3.0, front_name="Front End", rear_name="Rear End",
               end_rnd=0.15):
    """Body below the belt line, shaped: a core between the wheels following the top line, nose and tail shells
    (rounded seen from above, tucking under), leaning side panels (fenders and rear quarters with round wheel
    arches, doors between them), black arch liners and wells, painted arch lips, a rounded rocker under the doors
    and an optional body line (y, or (y at the front, y at the back)). Returns the wheels' z.
    The doors should run from axr + R + ARCH to axf - R - ARCH."""
    s = tw + 4
    hw = W / 2
    if prof is None:
        prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xf, xc=xr, nose_r=6, tail_r=6, lean=1.5)
    arch_f0, arch_f1 = axf - R - ARCH, axf + R + ARCH
    arch_r0, arch_r1 = axr - R - ARCH, axr + R + ARCH
    prof.fit_ends(arch_f1, arch_r0)
    for ax in (axf, axr):  # an arch cut reaching the panel's top leaves the panel whole over the wheel: say so
        low = min(prof.top(ax + dx) for dx in (-(R + AG) * 0.6, 0, (R + AG) * 0.6))
        if low < G + 2 * R + AG + 1.5:
            import sys
            print(f"WARNING {m.name}: the body top ({low - G:.1f} up) is too low over the wheel at x={ax} "
                  f"(arch top {2 * R + AG:.1f} up): raise yb or ease nose_drop / tail_drop", file=sys.stderr)
    core = [(x, ys, prof.top(x) - 0.6, hw - s, hw - s, 0.0) for x in prof.xs(arch_r0, arch_f1, 40)]
    shell(m, core_name, core, paint=True, smooth=False)
    end_shell(m, front_name, prof, arch_f1, front=True, tuck=nose_tuck, rnd=end_rnd, paint=True)
    end_shell(m, rear_name, prof, arch_r0, front=False, tuck=tail_tuck, rnd=end_rnd, paint=True)
    side_panel(m, "Front Fender", arch_f0, arch_f1, prof, depth=s, cuts=[(axf, G + R, R + AG)], paint=True)
    side_panel(m, "Rear Quarter Panel", arch_r0, arch_r1, prof, depth=s, cuts=[(axr, G + R, R + AG)], paint=True)
    for name, x0, x1 in doors:
        side_panel(m, name, x0, x1, prof, depth=s, paint=True, c=2.5)
    wheel_arch(m, "Front Wheel", axf, R, prof, hw - s, part="Front Fender" if lips else None, gap=AG)
    wheel_arch(m, "Rear Wheel", axr, R, prof, hw - s, part="Rear Quarter Panel" if lips else None, gap=AG)
    if rocker:
        zr = prof.side_z(ys)
        m.pair("Rocker", "Box", arch_r1 - 2, arch_f0 + 2, ys - 3.5, ys + 3, zr - 6, zr - 1.4, paint=True, edge=2.4, steps=2,
               smooth=True, node=FRAME)
    if body_line is not None:
        ya, yb_ = (body_line, body_line) if isinstance(body_line, (int, float)) else body_line
        yl = lambda x: yb_ + (ya - yb_) * (x - xr) / (xf - xr)
        segs = [("Front Fender", arch_f0, arch_f1 - 3)] + [(n, x0, x1) for n, x0, x1 in doors] + \
               [("Rear Quarter Panel", arch_r0 + 6, arch_r1)]
        for n, x0, x1 in segs:
            belt_band(m, n + " Line", x0 + 0.3, x1 - 0.3, prof, yl(x0), yl(x1), paint=True, part_pair=n)
    return flush_z(prof, R, tw, (axf, axr), hw - s / 2)


def modernize(m):
    """Model Creator 2 finish on a whole model: rounded edges on boxes (bigger on paint), smooth shading, wheels
    smooth, and the usual groups made one part (grille bars with their grille, seat backs with their seats)."""
    for p in m.pieces:
        if p["shape"] == "Box" and "edge" not in p:
            least = min(p["size"])
            want = 1.5 if p["paint"] else 1.0  # 12.33: painted boxes were 3 round (a soap-bar edge on every corner)
            e = min(want, least / 2 - 0.05)
            if e >= 0.4:
                p["edge"] = round(e, 2)
                p["smooth"] = True
        if p["shape"] == "Box" and p.get("edge", 0) > 0 and "steps" not in p:
            # rounding steps where they are seen: small or hidden pieces get a chamfer (smooth shading rounds it),
            # body panels 2 steps, only big curves 3 (each step costs triangles on every edge and corner)
            e, least = p["edge"], min(p["size"])
            if p["region"] != BODY or least < 5 or e < 1.6:
                p["steps"] = 1
            elif p["paint"] and e >= 2.5:
                p["steps"] = 3
            else:
                p["steps"] = 2
        if p["shape"] in ("Wheel", "Round", "Ball"):
            p["smooth"] = True
        n = p["name"]
        if n.startswith("Grille ") and "part" not in p and n != "Grille Badge":
            p["part"] = "Grille"
        if n.endswith("Seat Back") and "part" not in p:
            p["part"] = n[: -len(" Back")]
    if any(p["name"] == "Grille" for p in m.pieces):
        for p in m.pieces:
            if p["name"] == "Grille":
                p["part"] = "Grille"


CREASE = 40.0  # 12.32: Model Creator crease angle on painted body shells and panels (the usual smoothing is 50)
SHOULDER = 24.0  # 12.32: the lit shoulder over the side's character line (Model Creator shoulder, degrees)


def crisp(m, g=None):
    """The de-plastic pass's shading (12.32): painted body shells and side panels keep hard normals where their faces
    meet at more than CREASE degrees (lid edges, the rim round a panel, a raked nose's top edge), so the highlights
    stop at feature lines instead of melting across them (Model Creator crease); and the sides get a character line
    under the belt with a lit shoulder over it (Model Creator shoulder), the same line across every panel."""
    for p in m.pieces:
        if p["shape"] in ("Shell", "Outline") and p["paint"] and p["region"] == BODY and p.get("smooth"):
            p.setdefault("crease", CREASE)
    prof = getattr(m, "prof", None)
    if prof is None or (g or {}).get("kind") == "van":  # full-size vans: plain slab sides (and long panels whose
        return                                          # line cuts would cost the most triangles)
    # the shoulder line (shading): under the belt by 0.3 of the side's height, rising with the belt toward the back;
    # painted body pieces facing out above it shade as if leaning up SHOULDER degrees (a lit shoulder over a crisp line)
    d = max(5.0, 0.3 * (prof.yb - prof.ys))
    slope = -prof.belt_rise / max(1.0, prof.xa - prof.xc)
    y0 = prof.yb - d - slope * prof.xa
    for p in m.pieces:
        if not p["paint"] or p["region"] != BODY or p["shape"] in ("Wheel", "Tube") or "shoulder" in p:
            continue
        lo, hi = piece_box(p)
        if lo[1] > prof.yb + 2 or hi[1] < y0 + slope * (lo[0] + hi[0]) / 2 - 1:
            continue
        if max(abs(lo[2]), abs(hi[2])) < prof.hw - 4.0:  # inside the side panels (the core shell): unseen, and every
            continue                                     # triangle the line crosses costs two more
        p["shoulder"] = [round(y0, 3), round(slope, 5), SHOULDER]


def curve_sides(m):
    """Every side outline still flat that leans with the body (doors, panels, strips a car added itself) gets the
    Profile's curve (Profile.curve), so it lies on the curved side like the panels side_panel made."""
    prof = getattr(m, "prof", None)
    if prof is None or prof.lean < 0.3:
        return
    for p in m.pieces:
        if p["shape"] != "Outline" or "bulge" in p or "Flare" in p["name"]:
            continue
        rx, ry, rz = p["rot"]
        if abs(abs(rx) - prof.lean) < 0.02 and abs(ry) < 1e-6 and abs(rz) < 1e-6 and abs(p["pos"][2]) > 0.5 * prof.hw:
            prof.curve(p)


def euler(M):
    """Model Creator angles (degrees, rotation() order: y, then x, then z) of the rotation matrix M."""
    sx = max(-1.0, min(1.0, -M[1][2]))
    return (math.degrees(math.asin(sx)), math.degrees(math.atan2(M[0][2], M[2][2])),
            math.degrees(math.atan2(M[1][0], M[1][1])))


def turn_z(p, deg, about=None):
    """Turn a piece about the car's z axis (through `about`, default its own center) by deg degrees."""
    if abs(deg) < 1e-4:
        return
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    Rz = [[c, -s, 0], [s, c, 0], [0, 0, 1]]
    R = rotation(p["rot"])
    M = [[sum(Rz[i][k] * R[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    rx, ry, rz = euler(M)
    p["rot"] = [round(rx, 3), round(ry, 3), round(rz, 3)]
    if about is not None:
        dx, dy = p["pos"][0] - about[0], p["pos"][1] - about[1]
        p["pos"][0] = round(about[0] + c * dx - s * dy, 3)
        p["pos"][1] = round(about[1] + s * dx + c * dy, 3)


RAKE_SKIP = ("Bumper", "Guard", "Push Bar", "Bull Bar", "Spare Tire", "Hitch", "Winch", "Light Bar", "Mirror")


def rake_face(m):
    """Details on the nose and tail (lamps, grilles, badges, strips: anything whose outer side is at the end surface
    as drawn) follow the raked face (Profile.face_rake / tail_rake, 12.29): moved back by the face's set-back over
    their height and leaned with it. Pieces standing well out (bars, guards), bumpers and shells stay."""
    prof = getattr(m, "prof", None)
    if prof is None:
        return
    for front in (True, False):
        if prof.rake(front) <= 0:
            continue
        sgn = 1 if front else -1
        end = prof.xf if front else prof.xr
        y_top = prof.top(end)
        y_lo = prof.face_lo if front else prof.tail_lo
        for p in m.pieces:
            if p["shape"] in ("Wheel", "Shell") or p["region"] == ENGINE or p.get("bulge") or p.get("bow"):
                continue
            if any(w in p["name"] for w in RAKE_SKIP) or p.get("_raked"):
                continue
            lo, hi = piece_box(p)
            if hi[1] <= y_lo + 0.3 or lo[1] > y_top + 1.0:
                continue
            outer = hi[0] if front else lo[0]
            zq = 0.0 if lo[2] <= 0 <= hi[2] else min(abs(lo[2]), abs(hi[2]))
            ex = prof.end_x(zq, front)[0]
            if not -3.0 <= sgn * (outer - ex) <= 4.8:
                continue
            y0, y1 = min(lo[1], y_top), min(hi[1], y_top)
            o0, o1 = prof.face_off(y0, front), prof.face_off(y1, front)
            lean = math.degrees(math.atan2(o1 - o0, max(0.5, y1 - y0)))
            turn_z(p, sgn * lean)
            p["pos"][0] = round(p["pos"][0] - sgn * (o0 + o1) / 2, 3)
            p["_raked"] = True
    for p in m.pieces:
        p.pop("_raked", None)


def follow_side(m):
    """Side details placed against the side's middle curve (Profile.side_z without x: pickups' tail lamps, slots,
    mirrors, cladding boxes...) follow the side's curve along the car (bow, narrower toward the ends), so near the
    tail they neither float nor sink (12.29). Curved panels, shells, wheels, the cabin and nose / tail details
    stay."""
    prof = getattr(m, "prof", None)
    if prof is None or prof.bow <= 0:
        return
    for p in m.pieces:
        if p["shape"] in ("Wheel", "Shell") or p.get("bulge") or p.get("bow") or p["region"] in (ENGINE, GEAR):
            continue
        if any(w in p["name"] for w in ("Wheel ", "Hub", "Tire", "Tire", "Spare")) and "Wheel Liner" not in p["name"] \
                and "Wheel Well" not in p["name"]:
            continue
        if p["shape"] == "Outline" and abs(abs(p["rot"][0]) - 90) < 1:  # drawn seen from above: nose / tail bands
            continue
        lo, hi = piece_box(p)
        xc, yc, zc = ((lo[i] + hi[i]) / 2 for i in range(3))
        if abs(zc) < 0.4 * prof.hw or yc > prof.top(xc) + 1.5 and "Mirror" not in p["name"]:
            continue
        if (prof.nose_r > 0 and xc > prof.xf - 0.8 * prof.nose_r) or (prof.tail_r > 0 and xc < prof.xr + 0.8 * prof.tail_r):
            continue
        zs = prof.side_z(yc)
        zo = max(abs(lo[2]), abs(hi[2]))
        zi = min(abs(lo[2]), abs(hi[2])) if lo[2] * hi[2] > 0 else 0.0
        if not (zs - 3.0 <= zo <= zs + 9.0 and zi > zs - 9.0):
            continue
        dz = prof.bow_at(xc) - prof.bow  # <= 0: the side is narrower here than in the middle
        if abs(dz) < 0.05:
            continue
        p["pos"][2] = round(p["pos"][2] + (dz if p["pos"][2] > 0 else -dz), 3)


def door_handles(m, doors, y, z, color=CHROME, prof=None):
    """Small handles near the back edge of each door (pairs); with a Profile on its curved side at height y
    (z is then where the plain side would be, unused)."""
    for name, x0, x1 in doors:
        if prof is not None:
            z = prof.side_z(y) - 0.3  # follow_side moves it onto the curve at its x
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} {name} Handle", "Box", (x0 + 9, y, sz * (z + 0.8)), (9, 2.5, 1.6), color=color, edge=0.7,
                  smooth=True, part=f"{side} {name}")


def wipers(m, xa, y, hz):
    for i, zz in enumerate((hz * 0.45, -hz * 0.15)):
        m.add(f"Wiper {i + 1}", "Box", (xa - 6, y + 1.2, zz), (3, 1.2, hz * 0.8), color=BLACK, rot=(0, 12, 0), part="Wipers")


def slope_bar(m, name, xa, ya, xb, yb, z, thick=4, depth=3, **kw):
    """A bar from (xa, ya) to (xb, yb) at side z, as a pair (left at +z)."""
    dx, dy = xb - xa, yb - ya
    ang = math.degrees(math.atan2(dy, dx))
    length = math.hypot(dx, dy)
    m.pair_at(name, "Box", ((xa + xb) / 2, (ya + yb) / 2, z), (length, thick, depth), rot=(0, 0, ang), **kw)


ROOF_RND = 0.5  # 12.33: the roof's cross-section corners (were fully round, 1.0: a pillow-edged roof)


def greenhouse(m, *, xa, xrf, xrr, xc, yb, yr, Wc, b_pillars=(), pillar_color=None, roof_color=None, roof_t=4,
               prof=None, tumble=0.0, roof_arc=0.0, ws_bow=0.12, rw_bow=0.12, inset=None, a_thick=3.5, c_thick=4.0,
               roof_crown=3.0, roof_over=1.0, b_color=BLACK, quarter=False, roof_fall=0.0):
    """Glass cabin over the belt line: windshield (sloping from xrf back at the roof to xa at the belt), side
    windows, rear window (xrr at the roof down to xc at the belt), roof and pillars.
    With a Profile: lofted shells standing on the belt line (prof.top), the glass `inset` in from the body side
    (else Wc / 2 from the middle) and `tumble` narrower at the roof, the windshield and rear window bowed out
    (ws_bow / rw_bow), the roof arched along the car (roof_arc) and crowned across it (roof_crown), pillars
    lying on the glass (A and C pillars in pillar_color, else paint; B pillars and posts in b_color, None: paint).
    roof_fall: the roof falls this much from its front to its back (fastbacks: the roof runs on into the rear window).
    Returns dict(under=roof underside line, hz=glass half width at the roof, roof=(x0, x1,
    top, half))."""
    if prof is None:
        _greenhouse_boxes(m, xa=xa, xrf=xrf, xrr=xrr, xc=xc, yb=yb, yr=yr, Wc=Wc, b_pillars=b_pillars,
                          pillar_color=pillar_color, roof_color=roof_color, roof_t=roof_t)
        return dict(under=lambda x: yr - roof_t, hz=Wc / 2, roof=(xrr - 1, xrf + 1, yr, Wc / 2 + 1))
    pk = {"paint": True} if pillar_color is None else {"color": pillar_color}
    bk = {"paint": True} if b_color is None else {"color": b_color}
    rk = {"paint": True} if roof_color is None else {"color": roof_color}
    gk = dict(color=GLASS, finish=GLASSF)
    belt = prof.top
    # body shaping pass (12.28): a little more tumblehome, the roof a little more arched along the car, the glass
    # and the roof curved across (shell bow)
    tumble += 1.2
    roof_arc += 0.8
    ws_bow += 0.05
    L, xm = max(1.0, xrf - xrr), (xrf + xrr) / 2
    under = lambda x: yr - roof_t - roof_arc * min(1.0, (2 * (x - xm) / L) ** 2) - roof_fall * min(1.0, max(0.0, (xrf - x) / L))
    hzb = (lambda x: Wc / 2) if inset is None else (lambda x: prof.side_z(belt(x)) - inset)

    def hz(x, y):
        h = max(1.0, under(x) - belt(x))
        return hzb(x) - tumble * (y - belt(x)) / h

    def sloped(name, x0, x1, bow, ytop_end, bubble=False):
        """Windshield / rear window: from the belt at x0 up to the roof at x1. bubble (12.36, long fastback hatch
        glass): the glass rounds down into its sides and narrows at the top, as the big hatch glasses do, instead
        of standing on the deck with flat upright glass sides."""
        secs = []
        for u in (0.0, 0.34, 0.67, 1.0):
            x = x0 + (x1 - x0) * u
            b = belt(x)
            f = u + bow * u * (1 - u) * 2
            t = b + 0.6 + (ytop_end - b - 0.6) * min(1.0, f)
            if bubble:
                k = min(1.0, (t - b) / 12.0)
                secs.append((x, b - 2, t, hz(x, b - 2), hz(x, t) - 3.0 * k, 0.06 + 0.34 * k))
            else:
                secs.append((x, b - 2, t, hz(x, b - 2), hz(x, t), 0.06))
        shell(m, name, secs, bow=1.2, **gk)
        if bubble:  # painted sail panels over the glass's sides, from the deck up to just under its rounded top
            n = 8
            xs_ = [x0 + (x1 - x0) * k / n for k in range(n + 1)]
            tops = []
            for x in xs_:
                u = (x - x0) / (x1 - x0)
                b = belt(x)
                f = u + bow * u * (1 - u) * 2
                tops.append(b + 0.6 + (ytop_end - b - 0.6) * min(1.0, f) - 2.2)
            pts = [(x, belt(x) - 1.0) for x in xs_] + [(x, max(t, belt(x) - 0.2)) for x, t in reversed(list(zip(xs_, tops)))]
            if x1 > x0:
                pts = [(x, y) for x, y in reversed(pts)]
            xm_ = (x0 + x1) / 2
            ym_ = (belt(xm_) + tops[n // 2]) / 2
            zo = hz(xm_, ym_) + 0.2
            lean = math.degrees(math.atan2(hz(xm_, belt(xm_)) - hz(xm_, tops[n // 2]), max(1.0, tops[n // 2] - belt(xm_))))
            for side, sz in (("Left", 1), ("Right", -1)):
                m.outline(f"{side} Sail Panel", pts, sz * zo, sz * (zo + 1.2), rot=(-sz * lean, 0, 0), smooth=True, paint=True,
                          node=FRAME)

    sloped("Windshield", xa, xrf, ws_bow, under(xrf) + 0.8)
    xs = prof.xs(xrr, xrf, 30)
    shell(m, "Side Windows", [(x, belt(x) - 2, under(x) + 1, hz(x, belt(x) - 2), hz(x, under(x) + 1), 0.06) for x in xs],
          smooth=len(xs) > 2, **gk)
    flat_back = xrr - xc <= 1
    if not flat_back:
        sloped("Rear Window", xc, xrr, rw_bow, under(xrr) + 0.8, bubble=xrr - xc > 60 and not quarter)
    if quarter and not flat_back:  # hatchbacks: side glass under a long rear window, its top just under that glass
        secs = []
        for u in (0.12, 0.4, 0.7, 1.0):
            x = xc + (xrr - xc) * u
            b = belt(x)
            f = u + rw_bow * u * (1 - u) * 2
            t = b + 0.6 + (under(xrr) + 0.8 - b - 0.6) * min(1.0, f) - 1.6
            if t > b + 1.5:
                secs.append((x, b - 2, t, hz(x, b - 2) - 0.4, hz(x, t) - 0.4, 0.06))
        if len(secs) >= 2:
            shell(m, "Quarter Windows", secs, smooth=False, node=FRAME, **gk)
    # roof: overhangs the glass a little, crowned, its ends rolled over
    rx = [xrr - 1.5] + prof.xs(xrr + 1.5, xrf - 1.0, 25) + [xrf + 2.0]
    secs = []
    for i, x in enumerate(rx):
        end = i in (0, len(rx) - 1)
        u = under(min(max(x, xrr), xrf))
        w0 = hz(min(max(x, xrr), xrf), u) + roof_over - (1.5 if end else 0)
        t = u + roof_t - (roof_t * 0.6 if end else 0)
        secs.append((x, u - 0.6, t, w0, max(2.0, w0 - roof_crown), ROOF_RND))
    shell(m, "Roof", secs, bow=round(min(1.8, 0.32 * roof_crown + 0.6), 3), **rk)
    # pillars on the glass
    def edge_bar(name, a, b, thick, depth, toward):
        """A pillar along the glass edge a-b, its outer edge on that line: shifted thick/2 toward `toward`
        (a point on the side-window side) and stopped short of the roof by the same."""
        dx, dy = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(dx, dy)
        nx, ny = -dy / ln, dx / ln
        if (toward[0] - a[0]) * nx + (toward[1] - a[1]) * ny < 0:
            nx, ny = -nx, -ny
        k = thick / 2 - 0.6
        tx, ty = dx / ln, dy / ln
        cut = k * abs(ty) / max(abs(tx), 0.3)  # keep the shifted top corner under the roof line
        a2 = (a[0] + nx * k, a[1] + ny * k, a[2])
        b2 = (b[0] + nx * k - tx * cut, b[1] + ny * k - ty * cut, b[2])
        bar3d_pair(m, name, a2, b2, thick, depth, **pk)

    za, zt = hz(xa, belt(xa)) + 0.5, hz(xrf, under(xrf)) + 0.5
    mid = ((xrr + xrf) / 2, (belt(xm) + under(xm)) / 2)
    edge_bar("A Pillar", (xa - 1, belt(xa) + 0.3, za), (xrf + 0.5, under(xrf) + 0.8, zt), a_thick, 2.0, mid)
    if not flat_back:
        edge_bar("C Pillar", (xc + 1, belt(xc) + 0.3, hz(xc, belt(xc)) + 0.5),
                 (xrr - 0.5, under(xrr) + 0.8, hz(xrr, under(xrr)) + 0.5), c_thick, 2.4, mid)
    else:
        x = xrr + 2.5
        bar3d_pair(m, "C Pillar", (x, belt(x) - 0.5, hz(x, belt(x)) + 0.5), (x, under(x) + 0.8, hz(x, under(x)) + 0.5), 5, 2.4, **pk)
    for i, x in enumerate(b_pillars):
        nm = "B Pillar" if i == 0 else f"{'CDEF'[i - 1]} Post"
        bar3d_pair(m, nm, (x, belt(x) - 0.5, hz(x, belt(x)) + 0.5), (x, under(x) + 0.8, hz(x, under(x)) + 0.5), 5, 2.4, **bk)
    return dict(under=under, hz=hz(xm, under(xm)), roof=(xrr - 1, xrf + 1, under(xm) + roof_t, hz(xm, under(xm)) + roof_over))


def _greenhouse_boxes(m, *, xa, xrf, xrr, xc, yb, yr, Wc, b_pillars=(), pillar_color=None, roof_color=None, roof_t=4):
    """Glass cabin over the belt line: windshield (sloping from xrf back at the roof to xa at the belt),
    side windows, rear window (xrr at the roof down to xc at the belt), roof and pillars."""
    top = yr - roof_t
    hz = Wc / 2
    pk = {"paint": True} if pillar_color is None else {"color": pillar_color}
    rk = {"paint": True} if roof_color is None else {"color": roof_color}
    m.span("Windshield", "Wedge", xrf, xa, yb, top, -hz, hz, color=GLASS, finish=GLASSF)
    m.span("Side Windows", "Box", xrr, xrf, yb, top, -hz, hz, color=GLASS, finish=GLASSF)
    if xrr - xc > 1:
        m.span("Rear Window", "Wedge", xc, xrr, yb, top, -hz, hz, color=GLASS, finish=GLASSF, rot=(0, 180, 0))
    m.span("Roof", "Box", xrr - 1, xrf + 1, top, yr, -(hz + 1), hz + 1, **rk)
    slope_bar(m, "A Pillar", xrf, top, xa, yb, hz, **pk)
    if xrr - xc > 1:
        slope_bar(m, "C Pillar", xc, yb, xrr, top, hz, **pk)
    else:
        m.pair("C Pillar", "Box", xrr, xrr + 5, yb, top, hz - 1, hz + 1, **pk)
    for i, x in enumerate(b_pillars):
        nm = "B Pillar" if i == 0 else f"{'CDEF'[i - 1]} Post"
        m.pair(nm, "Box", x - 2.5, x + 2.5, yb, top, hz - 1, hz + 1, **pk)


def flare(m, name, ax, R, y_top, z0, z1, color=BLACK, edge=None, paint=False):
    """A fender flare over a wheel (pairs): a round arch band following the tire, its top at y_top, a little past
    level at both ends, pushed out from z0 to z1. edge: rounding of its rims (None: a small one; 0: sharp);
    paint: body color (a painted wheel-arch bulge)."""
    import math
    yc = y_top - R - 3  # the wheel's center
    r_in, r_out = R + 1.2, R + 6.5
    a0, a1, n = math.radians(-12), math.radians(192), 9
    outer = [(ax + r_out * math.cos(a0 + (a1 - a0) * i / n), yc + r_out * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]
    inner = [(ax + r_in * math.cos(a1 - (a1 - a0) * i / n), yc + r_in * math.sin(a1 - (a1 - a0) * i / n)) for i in range(n + 1)]
    kw = {"edge": 1.0 if edge is None else edge}
    if kw["edge"] > 0:
        kw["steps"] = 1  # one rounding step: the band's many sides already read round
    if paint:
        kw["paint"] = True
    m.outline_pair(name, [(round(x, 2), round(y, 2)) for x, y in outer + inner], z0, z1, color=color, smooth=True, **kw)


def engine_scale(ys, ytop):
    return max(0.5, min(1.0, (ytop - ys - 4) / 60))


FRAME = "$0Body"  # mesh node drawn with the car but not a part (the body shell, pillars, roof: never taken off)


def frame(m, *names):
    """Make these pieces part of the car's fixed shell instead of workshop parts."""
    for p in m.pieces:
        if p["name"] in names:
            p["node"] = FRAME
            p.pop("part", None)


def piece(m, name):
    for p in m.pieces:
        if p["name"] == name:
            return p
    raise KeyError(name)


def has(m, name):
    return any(p["name"] == name for p in m.pieces)


def part_of(p):
    """The workshop part a piece belongs to (None for the fixed shell)."""
    if p.get("node", "").startswith("$0"):
        return None
    return p.get("part") or p["name"]


def rotation(rot):
    ax, ay, az = (math.radians(a) for a in rot)
    cx, sx, cy, sy, cz, sz = math.cos(ax), math.sin(ax), math.cos(ay), math.sin(ay), math.cos(az), math.sin(az)
    Rx = [[1, 0, 0], [0, cx, -sx], [0, sx, cx]]
    Ry = [[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]
    Rz = [[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]
    mul = lambda A, B: [[sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mul(mul(Ry, Rx), Rz)


def piece_box(p):
    """Axis-aligned box (lo, hi) round a piece, turned as the model creator turns it."""
    hx, hy, hz = (v / 2 for v in p["size"])
    if p["shape"] == "Wheel":
        hz *= 1.04
    R = rotation(p["rot"])
    lo, hi = [1e9] * 3, [-1e9] * 3
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                c = (sx * hx, sy * hy, sz * hz)
                w = [sum(R[i][k] * c[k] for k in range(3)) + p["pos"][i] for i in range(3)]
                lo = [min(a, b) for a, b in zip(lo, w)]
                hi = [max(a, b) for a, b in zip(hi, w)]
    return lo, hi


def part_box(m, part, names=None):
    """Box round every piece of a part (or only the named pieces of it). Detail pieces marked _dress (under.py: hoses,
    belts, pulleys...) are left out, so bolt spots stay on the part's own body."""
    lo, hi = [1e9] * 3, [-1e9] * 3
    for p in m.pieces:
        if part_of(p) != part or (names and p["name"] not in names) or (not names and p.get("_dress")):
            continue
        a, b = piece_box(p)
        lo = [min(x, y) for x, y in zip(lo, a)]
        hi = [max(x, y) for x, y in zip(hi, b)]
    if lo[0] > hi[0]:
        raise KeyError(part)
    return lo, hi


# ---- the game's own shapes, rebuilt here (same math as src/modeler.cpp) for placing things on curved surfaces ----

def _catmull(secs):
    """shell_sections(): 3 extra sections between each pair on a Catmull-Rom curve (smooth shells)."""
    s = sorted(secs, key=lambda q: q[0])
    if len(s) < 3:
        return s
    out = []
    for i in range(len(s) - 1):
        p0, p1, p2, p3 = s[max(i - 1, 0)], s[i], s[i + 1], s[min(i + 2, len(s) - 1)]
        for k in range(4):
            t = k / 4
            t2, t3 = t * t, t * t * t
            q = [0.5 * (2 * p1[m] + (-p0[m] + p2[m]) * t + (2 * p0[m] - 5 * p1[m] + 4 * p2[m] - p3[m]) * t2 +
                        (-p0[m] + 3 * p1[m] - 3 * p2[m] + p3[m]) * t3) for m in range(6)]
            if k > 0:
                q[0] = p1[0] + (p2[0] - p1[0]) * t
            q[2] = max(q[2], q[1] + 0.5)
            q[3] = max(q[3], 0.5)
            q[4] = max(q[4], 0.5)
            q[5] = min(max(q[5], 0.0), 1.0)
            out.append(q)
    out.append(list(s[-1]))
    return out


def _ring(s, bulge=0.0, bow=0.0):
    """section_ring(): a rounded trapezoid as (z, y) points, 4 corners x 5 points; bulge bows the two straight
    sides out, bow the top up and the bottom down, as parabolas (5 more points each, at most 12% of the side)."""
    y0, y1, w0, w1 = s[1], s[2], s[3], s[4]
    h = y1 - y0
    r = max(0.01, min(max(s[5], 0.0), 1.0) * 0.5 * min(h, 2 * w0, 2 * w1))
    cs = ((w0 - r, y0 + r, -math.pi / 2), (w1 - r, y1 - r, 0), (-(w1 - r), y1 - r, math.pi / 2), (-(w0 - r), y0 + r, math.pi))
    out = []

    def side(a, b, amount, o):
        ln = math.hypot(b[0] - a[0], b[1] - a[1])
        d = max(-0.12 * ln, min(0.12 * ln, amount))
        for k in range(1, 6):
            t = k / 6
            f = d * 4 * t * (1 - t)
            out.append((a[0] + (b[0] - a[0]) * t + o[0] * f, a[1] + (b[1] - a[1]) * t + o[1] * f))
    for ci, (cz, cy, a0) in enumerate(cs):
        out += [(cz + r * math.cos(a0 + math.pi / 2 * k / 4), cy + r * math.sin(a0 + math.pi / 2 * k / 4)) for k in range(5)]
        nz, ny, na = cs[(ci + 1) % 4]
        b = (nz + r * math.cos(na), ny + r * math.sin(na))
        if ci in (0, 2) and bulge:
            side(out[-1], b, bulge, (1 if ci == 0 else -1, 0))
        if ci in (1, 3) and bow:
            side(out[-1], b, bow, (0, 1 if ci == 1 else -1))
    return out


def _densify(v, hx, hy):
    out = []
    for i in range(len(v)):
        a, b = v[i], v[(i + 1) % len(v)]
        out.append(a)
        n = min(64, max(math.ceil(abs(b[0] - a[0]) / hx - 1e-3), math.ceil(abs(b[1] - a[1]) / hy - 1e-3)))
        out += [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in range(1, n)]
    return out


def _refine(pts, tris, hx, hy):
    """refine_face(): split inner edges (both triangles at once) until no edge crosses more than a band."""
    pts, tris = list(pts), [list(t) for t in tris]
    bad = lambda a, b: abs(pts[a][0] - pts[b][0]) > hx * 1.01 or abs(pts[a][1] - pts[b][1]) > hy * 1.01
    for _ in range(24):
        if len(tris) >= 4000:
            break
        edges = {}
        for t, tr in enumerate(tris):
            for k in range(3):
                a, b = tr[k], tr[(k + 1) % 3]
                edges.setdefault((min(a, b), max(a, b)), []).append(t)
        used, add, anyc = set(), [], False
        for (e0, e1), ts in sorted(edges.items()):
            if len(ts) != 2 or not bad(e0, e1) or ts[0] in used or ts[1] in used:
                continue
            mi = len(pts)
            pts.append(((pts[e0][0] + pts[e1][0]) / 2, (pts[e0][1] + pts[e1][1]) / 2))
            for t in ts:
                tr = tris[t]
                for k in range(3):
                    if {tr[k], tr[(k + 1) % 3]} == {e0, e1}:
                        p0, p1, o = tr[k], tr[(k + 1) % 3], tr[(k + 2) % 3]
                        tris[t] = [p0, mi, o]
                        add.append([mi, p1, o])
                        used.add(t)
                        break
            anyc = True
        tris += add
        if not anyc:
            break
    return pts, tris


def _bulged_outline_tris(p):
    """bulged_outline(): the outline (sharp edged) with its faces cut finer and bent out by bulge / bow."""
    v = outline_shape(p)
    xs_, ys_ = [q[0] for q in v], [q[1] for q in v]
    by = p.get("bulge_y") or [0, 0]
    bx = p.get("bow_x") or [0, 0]
    by0, by1 = (min(by), max(by)) if by[0] != by[1] else (min(ys_), max(ys_))
    bx0, bx1 = (min(bx), max(bx)) if bx[0] != bx[1] else (min(xs_), max(xs_))
    bulge, bow = p.get("bulge", 0.0), p.get("bow", 0.0)
    hy = max(1.5, (by1 - by0) / 10) if bulge else 1e9
    hx = max(3.0, (bx1 - bx0) / 16) if bow else 1e9
    v = _densify(v, max(hx, 3.0), hy)
    h = max(p["size"][2], 1) / 2
    pts, tris = _refine(v, _triangulate(v), hx, hy)
    T = []
    for a, b, c in tris:
        T += [((*pts[a], h), (*pts[b], h), (*pts[c], h)), ((*pts[a], -h), (*pts[c], -h), (*pts[b], -h))]
    for i in range(len(v)):
        a, b = v[i], v[(i + 1) % len(v)]
        T += [((*a, -h), (*b, -h), (*b, h)), ((*a, -h), (*b, h), (*a, h))]
    R = rotation(p["rot"])
    zdir_z = R[2][2]
    pz = p["pos"][2]
    sgn = 1.0 if abs(pz) < 1 or zdir_z * pz >= 0 else -1.0
    ym, yh = (by0 + by1) / 2, max((by1 - by0) / 2, 0.5)
    xm, xh = (bx0 + bx1) / 2, max((bx1 - bx0) / 2, 0.5)

    def bend(q):
        sy = max(-1.0, min(1.0, (q[1] - ym) / yh))
        sx = max(-1.0, min(1.0, (q[0] - xm) / xh))
        return (q[0], q[1], q[2] + sgn * (bulge * (1 - sy * sy) + bow * (1 - sx * sx)))
    return [tuple(bend(q) for q in t) for t in T]


def _chaikin(v, rounds):
    for _ in range(rounds):
        nxt = []
        for i in range(len(v)):
            a, b = v[i], v[(i + 1) % len(v)]
            nxt += [(0.75 * a[0] + 0.25 * b[0], 0.75 * a[1] + 0.25 * b[1]), (0.25 * a[0] + 0.75 * b[0], 0.25 * a[1] + 0.75 * b[1])]
        v = nxt
    return v


def _cut_circle(v, cx, cy, r):
    n = len(v)
    inside = lambda p: (p[0] - cx) ** 2 + (p[1] - cy) ** 2 < r * r
    xs = []
    for i in range(n):
        a, b = v[i], v[(i + 1) % n]
        dx, dy, fx, fy = b[0] - a[0], b[1] - a[1], a[0] - cx, a[1] - cy
        A, B, C = dx * dx + dy * dy, 2 * (fx * dx + fy * dy), fx * fx + fy * fy - r * r
        disc = B * B - 4 * A * C
        if A < 1e-9 or disc <= 0:
            continue
        sq = math.sqrt(disc)
        ts = ((-B - sq) / (2 * A), (-B + sq) / (2 * A))
        for t in ts:
            if 1e-5 < t < 1 - 1e-5:
                xs.append((i, t, t == ts[0]))
    if len(xs) < 2 or all(inside(p) for p in v):
        return v
    start = next(i for i in range(n) if not inside(v[i]))
    by_edge = [sorted([x for x in xs if x[0] == i], key=lambda x: x[1]) for i in range(n)]
    out, inn, entry = [], False, (0, 0)
    for k in range(n):
        i = (start + k) % n
        if not inn:
            out.append(v[i])
        for e, t, entering in by_edge[i]:
            a, b = v[e], v[(e + 1) % n]
            p = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
            if not inn and entering:
                out.append(p)
                entry, inn = p, True
            elif inn and not entering:
                a0, a1 = math.atan2(entry[1] - cy, entry[0] - cx), math.atan2(p[1] - cy, p[0] - cx)
                while a1 >= a0:
                    a1 -= 2 * math.pi
                steps = max(2, int((a0 - a1) / (math.pi / 16)))
                for s in range(1, steps):
                    a = a0 + (a1 - a0) * s / steps
                    out.append((cx + r * math.cos(a), cy + r * math.sin(a)))
                out.append(p)
                inn = False
    return out if len(out) >= 3 else v


def _area2(v):
    return sum(v[i][0] * v[(i + 1) % len(v)][1] - v[(i + 1) % len(v)][0] * v[i][1] for i in range(len(v)))


def outline_shape(p):
    """outline_shape(): the drawing (smoothed when the piece is smooth) with its cut-outs taken out, counter-clockwise."""
    v = [tuple(q) for q in p["points"]]
    if _area2(v) < 0:
        v.reverse()
    if p.get("smooth"):
        v = _chaikin(v, 2)
    for c in p.get("cuts", []):
        v = _cut_circle(v, *c)
    return v


def _triangulate(v):
    idx = list(range(len(v)))
    cr = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    tris, guard = [], 0
    while len(idx) > 3 and guard < 100000:
        guard += 1
        for k in range(len(idx)):
            ia, ib, ic = idx[k - 1], idx[k], idx[(k + 1) % len(idx)]
            a, b, c = v[ia], v[ib], v[ic]
            if cr(a, b, c) <= 1e-7:
                continue
            if any(cr(a, b, v[q]) >= 0 and cr(b, c, v[q]) >= 0 and cr(c, a, v[q]) >= 0 for q in idx if q not in (ia, ib, ic)):
                continue
            tris.append((ia, ib, ic))
            idx.pop(k)
            break
        else:
            tris.append((idx[-1], idx[0], idx[1]))
            idx.pop(0)
    if len(idx) == 3:
        tris.append(tuple(idx))
    return tris


def piece_tris(p):
    """The piece's triangles in car space (numpy, n x 3 x 3). Boxes are drawn with sharp edges (rounded edges sit
    at most edge * 0.3 inside); wheels, rounds and balls as their boxes."""
    import numpy as np
    shape = p["shape"]
    T = []
    if shape == "Tube":  # thin lines (12.32 shut lines): nothing to hit or stand on
        return np.zeros((0, 3, 3))
    if shape in ("Mesh", "Original"):  # parts library pieces (partlib.py): their own triangles around pos, at size base
        V = np.array(p["mesh"]["pos"], dtype=float).reshape(-1, 3)
        V = V * (np.array(p["size"]) / np.maximum(np.array(p.get("base", p["size"])), 1e-6))
        R = np.array(rotation(p["rot"]))
        A = (V @ R.T + np.array(p["pos"])).reshape(-1, 3, 3)
        area = np.linalg.norm(np.cross(A[:, 1] - A[:, 0], A[:, 2] - A[:, 0]), axis=1)
        return A[area > 1e-6]
    if shape == "Shell":
        secs = _catmull(p["sections"]) if p.get("smooth") else sorted(p["sections"], key=lambda q: q[0])
        rings = [[(s[0], y, z) for z, y in _ring(s, p.get("bulge", 0.0), p.get("bow", 0.0))] for s in secs]
        n = len(rings[0])
        for i in range(len(rings) - 1):
            for k in range(n):
                a, b, c, d = rings[i][k], rings[i][(k + 1) % n], rings[i + 1][(k + 1) % n], rings[i + 1][k]
                T += [(a, c, b), (a, d, c)]
        for i in (0, len(rings) - 1):
            s = secs[i]
            mid = (s[0], (s[1] + s[2]) / 2, 0)
            for k in range(n):
                T.append((mid, rings[i][k], rings[i][(k + 1) % n]))
    elif shape == "Outline" and (p.get("bulge") or p.get("bow")):
        T = _bulged_outline_tris(p)
    elif shape == "Outline":
        v = outline_shape(p)
        h = max(p["size"][2], 1) / 2
        for a, b, c in _triangulate(v):
            T += [((*v[a], h), (*v[b], h), (*v[c], h)), ((*v[a], -h), (*v[c], -h), (*v[b], -h))]
        for i in range(len(v)):
            a, b = v[i], v[(i + 1) % len(v)]
            T += [((*a, -h), (*b, -h), (*b, h)), ((*a, -h), (*b, h), (*a, h))]
    else:
        hx, hy, hz = (s / 2 for s in p["size"])
        c = [(sx * hx, sy * hy, sz * hz) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
        for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
            T += [(c[q[0]], c[q[1]], c[q[2]]), (c[q[0]], c[q[2]], c[q[3]])]
    A = np.array(T, dtype=float).reshape(-1, 3)
    R = np.array(rotation(p["rot"]))
    A = (A @ R.T + np.array(p["pos"])).reshape(-1, 3, 3)
    area = np.linalg.norm(np.cross(A[:, 1] - A[:, 0], A[:, 2] - A[:, 0]), axis=1)
    return A[area > 1e-6]


def raycast(T, origin, direction):
    """Distance along the ray to the first triangle it hits (None: misses)."""
    import numpy as np
    o, d = np.array(origin, float), np.array(direction, float)
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    e1, e2 = b - a, c - a
    pv = np.cross(d, e2)
    det = np.einsum("td,td->t", e1, pv)
    ok = np.abs(det) > 1e-9
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
    tv = o - a
    u = np.einsum("td,td->t", tv, pv) * inv
    qv = np.cross(tv, e1)
    v = (qv @ d) * inv
    t = np.einsum("td,td->t", e2, qv) * inv
    hit = ok & (u >= -1e-6) & (v >= -1e-6) & (u + v <= 1 + 1e-6) & (t > 1e-6)
    return float(t[hit].min()) if hit.any() else None


def tris_of(m, names):
    import numpy as np
    return np.concatenate([piece_tris(p) for p in m.pieces if p["name"] in names])


def surface_y(m, names, x, z, y_from=500.0):
    """Height of the top surface of the named pieces at (x, z) (None: nothing there)."""
    t = raycast(tris_of(m, names), (x, y_from, z), (0, -1, 0))
    return None if t is None else y_from - t


def surface_tilt(m, names, x, z, sx, sz, n=4):
    """The top surface of the named pieces under an sx by sz patch centered on (x, z), as a plane: (y at the center,
    rot) where rot = (roll about x, 0, pitch about z) in degrees lays a flat piece along it (None: no surface)."""
    pts = []
    for i in range(n + 1):
        for j in range(n + 1):
            dx, dz = sx * (i / n - 0.5), sz * (j / n - 0.5)
            y = surface_y(m, names, x + dx, z + dz)
            if y is not None:
                pts.append((dx, dz, y))
    if len(pts) < 3:
        return None
    k = len(pts)
    mx, mz, my = (sum(q[0] for q in pts) / k, sum(q[1] for q in pts) / k, sum(q[2] for q in pts) / k)
    sxx = sum((q[0] - mx) ** 2 for q in pts) or 1e-6
    szz = sum((q[1] - mz) ** 2 for q in pts) or 1e-6
    sxz = sum((q[0] - mx) * (q[1] - mz) for q in pts)
    sxy = sum((q[0] - mx) * (q[2] - my) for q in pts)
    szy = sum((q[1] - mz) * (q[2] - my) for q in pts)
    det = sxx * szz - sxz * sxz or 1e-6
    a = (sxy * szz - szy * sxz) / det  # dy/dx
    b = (szy * sxx - sxy * sxz) / det  # dy/dz
    y0 = my - a * mx - b * mz
    return y0, (round(-math.degrees(math.atan(b)), 2), 0, round(math.degrees(math.atan(a)), 2))


def surface_y_in(m, names, x, z, step=2.0):
    """surface_y at (x, z), or nearer the middle line where the surface is narrower there: (y, z used)."""
    sgn = 1 if z >= 0 else -1
    zz = abs(z)
    while zz >= 0:
        y = surface_y(m, names, x, sgn * zz)
        if y is not None:
            return y, sgn * zz
        zz -= step
    return None, z


def surface_x(m, names, y, z, front=True, far=2000.0):
    """The front (or back) surface of the named pieces along x at height y, side z."""
    x0 = far if front else -far
    t = raycast(tris_of(m, names), (x0, y, z), (-1 if front else 1, 0, 0))
    return None if t is None else (x0 - t if front else x0 + t)


# ---- body shaping (Model Creator 2 shells and outlines): rounded noses and tails, crowned panels, tumblehome ----

class Profile:
    """A car body's shape for the shaping helpers: the top line along x (hood falling to the nose, belt rising to
    the back, deck falling to the tail), the half width along x (nose and tail rounded seen from above: the middle
    `flat` part of the end is straight, the corners a quarter ellipse `r` deep), and the lean of the body sides
    (tumblehome: the side is widest at y_wide and leans in above it by `lean` degrees)."""

    def __init__(self, *, xf, xr, hw, ys, yb, xa, xc, belt_rise=0.0, nose_drop=0.0, tail_drop=0.0, nose_r=10.0,
                 nose_flat=0.5, tail_r=8.0, tail_flat=0.55, lean=3.0, y_wide=None, hood_curve=1.7, deck_curve=1.7,
                 bulge=None, bow=None, roll=None, tail_roll=None, round_ends=True, face_rake=None, tail_rake=None,
                 face_lo=None, tail_lo=None, shoulder=None):
        self.xf, self.xr, self.hw, self.ys, self.yb, self.xa, self.xc = xf, xr, hw, ys, yb, xa, xc
        self.belt_rise, self.nose_drop, self.tail_drop = belt_rise, nose_drop, tail_drop
        self.nose_r0, self.tail_r0, self.nose_flat0, self.tail_flat0 = nose_r, tail_r, nose_flat, tail_flat
        if round_ends:  # body shaping pass (12.28): rounder corners seen from above than the first cars had
            if nose_r > 0:
                nose_r, nose_flat = min(nose_r * 1.35 + 2.0, 0.30 * (xf - xr)), nose_flat * 0.88
            if tail_r > 0:
                tail_r, tail_flat = min(tail_r * 1.3 + 1.5, 0.25 * (xf - xr)), tail_flat * 0.9
        self.nose_r, self.nose_flat, self.tail_r, self.tail_flat = nose_r, nose_flat, tail_r, tail_flat
        self.lean = lean
        self.y_wide = ys + 0.3 * (yb - ys) if y_wide is None else y_wide
        self.hood_curve, self.deck_curve = hood_curve, deck_curve
        H, L = max(1.0, yb - ys), max(1.0, xf - xr)
        # curved sides (Model Creator bulge / bow): the side bows out across its height (widest a little under the
        # middle, tucking in to the rocker and to the belt) and along the car (narrower at the ends)
        # (12.32 de-plastic pass: about 60% of the first curve, so the side reads as a flat pressed panel)
        self.bulge = min(2.1, max(0.85, 0.038 * H)) if bulge is None else bulge
        # shoulder (12.29): how far under the belt the side's bulge runs out; 0 = the old curve (still a little bulge
        # at the belt), higher = the side tucks in more as it rolls into the belt (rounder shoulders)
        # (the whole curve moves down, so its height and the panels' triangle bands stay the same)
        self.shoulder = (0.1 if round_ends else 0.0) if shoulder is None else shoulder
        self.b_lo, self.b_hi = ys - (0.2 + self.shoulder) * H, yb + (0.1 - self.shoulder) * H
        self.bow = min(1.5, max(0.55, 0.0038 * L)) if bow is None else bow
        self.w_lo, self.w_hi = xr - 0.3 * L, xf + 0.3 * L
        self.hp = hw - 0.75 * self.bulge - 0.8 * self.bow  # the leaning plane the curves stand on
        # the hood's (deck's) edge rolls down into the nose (tail) over the last few units
        self.roll = min(2.6, 0.05 * H) if roll is None else roll
        self.tail_roll = min(2.0, 0.04 * H) if tail_roll is None else tail_roll
        # raked face (12.29): under the hood (deck) edge the nose (tail) leans back by face_rake (tail_rake) degrees
        # from face_lo (tail_lo) up, so lamps and grilles sit on a sloped face instead of a wall (0: upright)
        # (upright by default: square noses (Wrangler), tails with little rounding (pickup tailgates, van doors))
        self.face_rake = (0.0 if not round_ends else 4.0 if nose_flat >= 0.85 else 13.0) if face_rake is None else face_rake
        self.tail_rake = (8.0 if round_ends and tail_r > 3 else 0.0) if tail_rake is None else tail_rake
        self.face_lo = ys + 0.45 * (yb - nose_drop - ys) if face_lo is None else face_lo
        self.tail_lo = ys + 0.45 * (yb + belt_rise - tail_drop - ys) if tail_lo is None else tail_lo

    def fit_ends(self, x_front_in=None, x_rear_in=None):
        """Keep the rounder ends (round_ends) inside the nose / tail shells: a corner may not reach back past where
        the shell starts (x_front_in / x_rear_in), unless the car drew it so itself."""
        if x_front_in is not None and self.nose_r > self.nose_r0:
            room = self.xf - x_front_in - 1.0
            if self.nose_r > room:
                self.nose_r = max(self.nose_r0, room)
        if x_rear_in is not None and self.tail_r > self.tail_r0:
            room = x_rear_in - self.xr - 1.0
            if self.tail_r > room:
                self.tail_r = max(self.tail_r0, room)

    def bulge_at(self, y):
        s = max(-1.0, min(1.0, (y - (self.b_lo + self.b_hi) / 2) / max(0.5, (self.b_hi - self.b_lo) / 2)))
        return self.bulge * (1 - s * s)

    def bow_at(self, x=None):
        if x is None:
            return self.bow
        s = max(-1.0, min(1.0, (x - (self.w_lo + self.w_hi) / 2) / max(0.5, (self.w_hi - self.w_lo) / 2)))
        return self.bow * (1 - s * s)

    def _roll(self, x):
        for end, rl, sgn in ((self.xf, self.roll, 1), (self.xr, self.tail_roll, -1)):
            ln = 3.2 * rl
            d = (end - x) * sgn
            if rl > 0 and d < ln:
                u = 1 - max(0.0, d) / ln
                return rl * (1 - math.sqrt(max(0.0, 1 - u * u)))
        return 0.0

    def top(self, x):
        """The body's top line: hood at the front, belt along the cabin, deck at the back."""
        if x >= self.xa:
            f = min(1.0, (x - self.xa) / max(1.0, self.xf - self.xa))
            return self.yb - self.nose_drop * f ** self.hood_curve - self._roll(x)
        if x >= self.xc:
            return self.yb + self.belt_rise * (self.xa - x) / max(1.0, self.xa - self.xc)
        f = min(1.0, (self.xc - x) / max(1.0, self.xc - self.xr))
        return self.yb + self.belt_rise - self.tail_drop * f ** self.deck_curve - self._roll(x)

    def half(self, x):
        """Half width seen from above."""
        for end, r, flat in ((self.xf, self.nose_r, self.nose_flat), (self.xr, self.tail_r, self.tail_flat)):
            d = (end - x) if end > 0 else (x - end)  # distance in from that end
            if d < r and r > 0:
                u = 1 - max(d, 0) / r
                return self.hw * flat + self.hw * (1 - flat) * math.sqrt(max(0.0, 1 - u * u))
        return self.hw

    def end_x(self, z, front=True, y=None):
        """Where the nose (or tail) surface is at side z, seen from above, and its slope dx/dz there. y: at that
        height on the raked face (None: the face's foot, as drawn seen from above)."""
        end, r, flat = (self.xf, self.nose_r, self.nose_flat) if front else (self.xr, self.tail_r, self.tail_flat)
        sgn = 1 if front else -1
        if y is not None:
            end -= sgn * self.face_off(y, front)
        a = self.hw * (1 - flat)
        t = (abs(z) - self.hw * flat) / max(a, 1e-6)
        if t <= 0 or r <= 0:
            return end, 0.0
        t = min(t, 0.999)
        back = r * (1 - math.sqrt(1 - t * t))
        slope = r * t / math.sqrt(1 - t * t) / a  # d(back)/d|z|
        return end - sgn * back, -sgn * slope * (1 if z >= 0 else -1)

    def rake(self, front=True):
        return self.face_rake if front else self.tail_rake

    def face_off(self, y, front=True):
        """How far the raked nose (tail) face is set back from the end at height y."""
        a, lo = (self.face_rake, self.face_lo) if front else (self.tail_rake, self.tail_lo)
        if a <= 0 or y <= lo:
            return 0.0
        return math.tan(math.radians(a)) * (y - lo)

    def face_y(self, d, front=True):
        """The height at which the raked face is d in from the end (None: upright face)."""
        a, lo = (self.face_rake, self.face_lo) if front else (self.tail_rake, self.tail_lo)
        if a <= 0:
            return None
        return lo + d / math.tan(math.radians(a))

    def half_y(self, x, y):
        """Half width seen from above at x, at height y: the rounded ends move back up the raked faces."""
        if x >= (self.xf + self.xr) / 2:
            return self.half(min(self.xf, x + self.face_off(y, True)))
        return self.half(max(self.xr, x - self.face_off(y, False)))

    def plane_z(self, y):
        """The leaning plane under the curved side (left side) at height y."""
        return self.hp - math.tan(math.radians(self.lean)) * (y - self.y_wide)

    def side_z(self, y, x=None):
        """The body side's outer z (left side) at height y (at x along the car; None: the middle)."""
        return self.plane_z(y) + self.bulge_at(y) + self.bow_at(x)

    def shell_bulge(self, y0, y1, rnd):
        """A shell's side bulge matching the curved side between y0 and y1 (corners rnd round)."""
        r = max(0.0, min(1.0, rnd)) * 0.5 * (y1 - y0)
        a, b = y0 + r, y1 - r
        return max(0.0, self.bulge_at((a + b) / 2) - (self.bulge_at(a) + self.bulge_at(b)) / 2)

    def curve(self, p):
        """Give a side outline (leaning with the body, drawn in the side view) the side's bulge and bow, in its own
        space, so every panel along the side lies on one curved surface."""
        p["bulge"] = round(self.bulge, 3)
        p["bulge_y"] = [round(self.b_lo - p["pos"][1], 2), round(self.b_hi - p["pos"][1], 2)]
        p["bow"] = round(self.bow, 3)
        p["bow_x"] = [round(self.w_lo - p["pos"][0], 2), round(self.w_hi - p["pos"][0], 2)]

    def xs(self, x0, x1, step=10.0):
        """Sample points from x0 to x1, closer near the rounded ends."""
        n = max(1, int(math.ceil(abs(x1 - x0) / step)))
        return [x0 + (x1 - x0) * k / n for k in range(n + 1)]


def bar3d(m, name, a, b, thick=4, depth=3, **kw):
    """A box from point a to point b (car space), thick x depth across: depth runs roughly along z."""
    d = [b[i] - a[i] for i in range(3)]
    ln = math.sqrt(sum(v * v for v in d))
    az = math.degrees(math.asin(max(-1.0, min(1.0, d[1] / ln))))
    ay = math.degrees(math.atan2(-d[2], d[0]))
    return m.add(name, "Box", tuple((a[i] + b[i]) / 2 for i in range(3)), (ln, thick, depth), rot=(0, ay, az), **kw)


def bar3d_pair(m, name, a, b, thick=4, depth=3, **kw):
    bar3d(m, "Left " + name, a, b, thick, depth, **kw)
    bar3d(m, "Right " + name, (a[0], a[1], -a[2]), (b[0], b[1], -b[2]), thick, depth, **kw)


def shell(m, name, secs, z=0.0, smooth=True, **kw):
    """A SHELL piece from cross-sections given in car space: (x, bottom y, top y, half width bottom, half width top,
    roundness 0..1). The piece is centered on the sections, so its box is the box round them."""
    x0, x1 = min(s[0] for s in secs), max(s[0] for s in secs)
    y0, y1 = min(s[1] for s in secs), max(s[2] for s in secs)
    hz = max(max(s[3], s[4]) for s in secs)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    local = [[round(s[0] - cx, 2), round(s[1] - cy, 2), round(s[2] - cy, 2), round(s[3], 2), round(s[4], 2), round(s[5], 3)]
             for s in secs]
    return m.add(name, "Shell", (cx, cy, z), (max(1, x1 - x0), max(1, y1 - y0), max(1, 2 * hz)), sections=local, smooth=smooth, **kw)


def lean_pos(prof, cy, h):
    """Outline center z for a left side panel leaning by prof.lean whose outer face passes through
    (y_wide, hw): see Model.outline (the piece turns about its own center)."""
    a = -math.radians(prof.lean)
    yl = (prof.y_wide - cy + math.sin(a) * h) / math.cos(a)
    return prof.hp - math.cos(a) * h - math.sin(a) * yl


def side_panel(m, name, x0, x1, prof, *, y0=None, top=None, depth=None, cuts=(), c=4.0, step=14.0, out=0.0, **kw):
    """A pair of body side panels from x0 to x1 (x0 < x1): bottom y0 (prof.ys), top following top(x) (prof.top),
    leaning with the body, `depth` thick inwards from the body side (`out` further out), round cut-outs as in
    Model.outline. kw goes to both pieces (paint, part...)."""
    y0 = prof.ys if y0 is None else y0
    top = prof.top if top is None else top
    xs = prof.xs(x1, x0, step)
    c = min(c, (x1 - x0) / 4)
    pts = [(x0 + c, y0), (x1 - c, y0), (x1, y0), (x1, y0 + c)]
    pts += [(x1, top(x1) - c)] + [(x, top(x)) for x in xs] + [(x0, top(x0) - c)]
    pts += [(x0, y0 + c), (x0, y0)]
    ys_ = [q[1] for q in pts]
    cy = (min(ys_) + max(ys_)) / 2
    depth = depth if depth is not None else 4.0
    zc = lean_pos(prof, cy, depth / 2) + out
    for side, sz in (("Left", 1), ("Right", -1)):
        prof.curve(m.outline(f"{side} {name}", pts, sz * (zc - depth / 2), sz * (zc + depth / 2), cuts,
                             rot=(-sz * prof.lean, 0, 0), smooth=True, **kw))


def arc_pts(cx, cy, r0, r1, a0, a1, n=14):
    """A curved band (counter-clockwise): radius r0..r1 round (cx, cy) from angle a0 to a1 (degrees)."""
    outer = [(cx + r1 * math.cos(math.radians(a0 + (a1 - a0) * k / n)), cy + r1 * math.sin(math.radians(a0 + (a1 - a0) * k / n)))
             for k in range(n + 1)]
    inner = [(cx + r0 * math.cos(math.radians(a1 - (a1 - a0) * k / n)), cy + r0 * math.sin(math.radians(a1 - (a1 - a0) * k / n)))
             for k in range(n + 1)]
    return outer + inner


def wheel_arch(m, name, ax, R, prof, z_in, part=None, gap=AG, lip=2.2, y_cut=None):
    """Round wheel arch dressing on both sides: a black liner round the arch and a back wall behind the wheel
    (fixed body), and a painted lip round the opening standing out of the panel (part of `part`, None: no lip)."""
    cy = G + R
    rr = R + gap
    yc = prof.ys if y_cut is None else y_cut
    s = max(-0.95, min(0.95, (yc - cy) / rr))
    a0 = math.degrees(math.asin(s))
    a1 = 180 - a0
    zo = prof.side_z(cy + rr * 0.7)
    # liner: covers the cut-out's walls from the inner side of the panels to just under the panel face
    m.outline_pair(name + " Liner", arc_pts(ax, cy, rr - 0.7, rr + 0.3, a0, a1, 16), z_in, zo - 0.8, color=BLACK, node=FRAME)
    pts = arc_pts(ax, cy, 0, rr, a0, a1, 16)[:17] + [(ax, cy + rr * s)]
    m.outline_pair(name + " Well", pts, z_in - 0.6, z_in + 0.4, color=BLACK, node=FRAME)
    if part and lip > 0:
        lp = arc_pts(ax, cy, rr - 0.6, rr + lip, a0, a1, 18)
        ys_ = [q[1] for q in lp]
        ycen = (min(ys_) + max(ys_)) / 2
        zc = lean_pos(prof, ycen, 0.9) + 0.9
        for side, sz in (("Left", 1), ("Right", -1)):
            prof.curve(m.outline(f"{side} {name} Lip", lp, sz * (zc - 0.9), sz * (zc + 0.9), rot=(-sz * prof.lean, 0, 0),
                                 paint=True, smooth=True, part=f"{side} {part}"))


def plan_band(m, name, pts, y0, y1, **kw):
    """An outline drawn seen from above: pts are (x, z) in car space (any order round), pushed up from y0 to y1."""
    xs, zs = [q[0] for q in pts], [q[1] for q in pts]
    cx, cz = (min(xs) + max(xs)) / 2, (min(zs) + max(zs)) / 2
    local = [[round(x - cx, 2), round(z - cz, 2)] for x, z in pts]
    return m.add(name, "Outline", (cx, (y0 + y1) / 2, cz), (max(xs) - min(xs), max(zs) - min(zs), y1 - y0), points=local,
                 cuts=[], rot=(90, 0, 0), **kw)


def nose_piece(m, name, prof, z0, z1, y0, y1, depth=2.0, proud=1.0, front=True, pair=True, n=None, **kw):
    """A lamp, grille or strip on the nose (or tail) from z0 to z1 (left side, z0 < z1), following the rounded end
    seen from above, its face `proud` out of the body and `depth` deep. pair: Left/Right copies, else one piece."""
    sgn = 1 if front else -1
    n = n or max(2, int(abs(z1 - z0) / 4))
    zs = [z0 + (z1 - z0) * k / n for k in range(n + 1)]
    outer = [(prof.end_x(z, front)[0] + sgn * proud, z) for z in zs]
    inner = [(prof.end_x(z, front)[0] + sgn * (proud - depth), z) for z in reversed(zs)]
    pts = outer + inner
    if not pair:
        return plan_band(m, name, pts, y0, y1, **kw)
    plan_band(m, "Left " + name, pts, y0, y1, **kw)
    plan_band(m, "Right " + name, [(x, -z) for x, z in pts], y0, y1, **kw)


def end_shell(m, name, prof, x_in, *, front=True, y0=None, top=None, rnd=0.15, tuck=0.0, step=16.0, rnd_end=None,
              **kw):
    """The body's nose (front=True) or tail as one shell from x_in to the end: full width at x_in, rounded corners
    seen from above, top following prof.top, sides leaning and curving with the body (prof.side_z, the shell's
    bulge), the bottom tucking up by `tuck` at the end. The cross-section's corners round from rnd at x_in (to meet
    the fenders' edges) to rnd_end at the end (default: a well rounded nose)."""
    end = prof.xf if front else prof.xr
    r = prof.nose_r if front else prof.tail_r
    y0 = prof.ys if y0 is None else y0
    top = prof.top if top is None else top
    rnd_end = max(rnd, min(TIGHT_END, rnd + 0.12)) if rnd_end is None else rnd_end
    if r > (prof.nose_r0 if front else prof.tail_r0):  # rounder than drawn: keep the corner inside the shell
        r = max(prof.nose_r0 if front else prof.tail_r0, min(r, abs(end - x_in) - 0.5))
    sgn = 1 if front else -1
    xs = prof.xs(x_in, end - sgn * r, step)[:-1]
    ds = [r * (1 - u) for u in (0.0, 0.5, 0.8, 0.95, 1.0)]
    # the raked face (12.29): the top comes down the sloped face over the last few units; sections along it
    off_top = prof.face_off(top(end), front)
    if off_top > 0.4:
        ds += [off_top + 1.2, off_top + 0.4] + [off_top * k for k in (0.85, 0.6, 0.35, 0.12)]
    kf = max(1.0, min(2.4, 0.075 * (top(end) - y0)))  # the hood edge's roundness where it turns down the face
    ds = sorted({round(d, 3) for d in ds if d < abs(end - x_in) - 0.5}, reverse=True)
    xs += [end - sgn * d for d in ds]
    secs = []
    for x in xs:
        d = abs(end - x)
        f = abs(x - x_in) / max(1.0, abs(end - x_in))
        b = y0 + tuck * f ** 3
        t = top(x)
        fy = prof.face_y(d, front)
        if fy is not None and fy - t < kf:  # on the raked face, its top edge rounded (smooth minimum)
            h = max(0.0, min(1.0, 0.5 + 0.5 * (fy - t) / kf))
            t = max(b + 2.0, fy * (1 - h) + t * h - kf * h * (1 - h))
        kb = prof.half_y(x, b) - prof.hw
        kt = prof.half_y(x, t) - prof.hw
        rr = rnd + (rnd_end - rnd) * f ** 1.5
        # the section's straight sides run between its corners' ends (r up / down from the bottom / top), so the
        # widths are the curved side's there (12.29: the nose met the fenders up to 1.5 units in)
        r_ = rr * 0.5 * (t - b)
        secs.append((x, b, t, prof.side_z(b + r_, x) + kb, prof.side_z(t - r_, x) + kt, rr))
    first = secs[0]  # the bulge that matches the fenders where the shell meets them
    return shell(m, name, secs, bulge=round(prof.shell_bulge(first[1], first[2], first[5]), 3), **kw)


def lid_shell(m, name, prof, x0, x1, *, rise=2.5, inset=1.5, crown=5.0, sink=8.0, rnd=TIGHT_LID, end_drop=1.0, step=15.0,
              arch=None, **kw):
    """A crowned hood or deck lid from x0 to x1 on top of the body: follows prof.top and the rounded ends (its edge
    `inset` in from the curved side at the top), its top `crown` narrower than its bottom (rounded shoulders) and
    arched across by `arch` (default from crown), `sink` deep into the body. The end nearer the car's end drops by
    end_drop so its edge rolls over."""
    crown *= 0.55  # 12.32: a flat lid with a crisp edge, not a pillow
    lo, hi = min(x0, x1), max(x0, x1)
    front = abs(hi - prof.xf) < abs(lo - prof.xr)
    # the lid ends where the raked face (12.29) starts under it
    if front:
        hi = min(hi, prof.xf - prof.face_off(prof.top(prof.xf), True) - 0.6)
    else:
        lo = max(lo, prof.xr + prof.face_off(prof.top(prof.xr), False) + 0.6)
    xs = prof.xs(lo, hi, step)
    outer = hi if front else lo  # the end at the nose / tail
    secs = []
    for x in xs:
        e = end_drop if abs(x - outer) < 1e-6 else 0.0
        t = prof.top(x)
        w = prof.half_y(x, t) - prof.hw + prof.side_z(t, x) - inset
        secs.append((x, t - sink, t + rise - e, w - 0.6 * e, max(2.0, w - crown - e), rnd))
    arch = 0.32 / 0.55 * crown if arch is None else arch  # the same arch across as before 12.32
    return shell(m, name, secs, paint=True, bow=round(arch, 3), **kw)


def bumper_shell(m, name, prof, y0, y1, *, front=True, depth=5.0, wrap=8.0, rnd=0.6, out=1.2, **kw):
    """A wrap-round bumper blended into the body: the nose (or tail) curve pushed out by `depth`, its corners
    well rounded (at least rnd 0.6), running `wrap` (and a little more) past the corner along the sides and
    easing back into the curved body side there instead of ending in a step."""
    sgn = 1 if front else -1
    end = prof.xf if front else prof.xr
    r = prof.nose_r if front else prof.tail_r
    # 12.33: tighter corners again (front 0.3-0.4, rear 0.28-0.34 read as pillows next to the official bumpers)
    if front:  # 12.32: a crisp top edge and a flatter face (was a round tube: rnd at least 0.6, bulge 0.6)
        rnd, bulge, slope, top_in = min(max(rnd * 0.4, 0.18), 0.24), 0.18, 0.0, 0.6
    else:  # 12.29: rear bumpers were thick tubes on hatchbacks / SUVs: a flatter face, its top leaning into the tail
        rnd, bulge, slope, top_in = min(max(rnd * 0.4, 0.17), 0.22), 0.1, 0.2, 1.4
        out = min(out, 0.6)
    wrap = wrap + 6.0
    ym = (y0 + y1) / 2
    x_start = end - sgn * (r + wrap)
    us = (0.0, 0.35, 0.7, 0.9, 1.0)
    xs = [x_start, x_start + sgn * 4.0, x_start + sgn * wrap * 0.55] + \
         [end - sgn * r * (1 - u) + sgn * depth * min(1.0, 0.35 + u) for u in us]
    secs = []
    for i, x in enumerate(xs):
        ease = (0.0, 0.45, 0.85)[i] if i < 3 else 1.0
        u = 0.0 if i < 3 else us[i - 3]
        xb = x - sgn * depth * (0 if i < 3 else min(1.0, 0.35 + u))
        w = prof.half(xb) - prof.hw + prof.side_z(ym, xb) + out * ease - (0.8 if i == 0 else 0.0)
        t = y1 - slope * (y1 - y0) * u ** 1.5
        secs.append((x, y0, t, w, w - top_in, rnd))
    return shell(m, name, secs, bulge=bulge, **kw)


def belt_band(m, name, x0, x1, prof, y0, y1=None, height=2.4, part_pair=None, **kw):
    """A body line along the side (pair): a thin band from (x0, y0) to (x1, y1) standing out of the leaning panel.
    part_pair: the band belongs to "<side> <part_pair>"."""
    y1 = y0 if y1 is None else y1
    pts = [(x0, y0 - height / 2), (x1, y1 - height / 2), (x1, y1 + height / 2), (x0, y0 + height / 2)]
    zc = lean_pos(prof, (y0 + y1) / 2, 0.6) + 0.75
    for side, sz in (("Left", 1), ("Right", -1)):
        k = dict(kw)
        if part_pair:
            k["part"] = f"{side} {part_pair}"
        prof.curve(m.outline(f"{side} {name}", pts, sz * (zc - 0.6), sz * (zc + 0.6), rot=(-sz * prof.lean, 0, 0),
                             smooth=True, **k))


# ---- whole bodies: the shared sedan / coupe and pickup builders ----

SHELL = ["Body", "Front End", "Rear End", "Roof", "Left A Pillar", "Right A Pillar", "Left B Pillar", "Right B Pillar",
         "Left C Pillar", "Right C Pillar"]


def sedan(name, *, L, W, axf, axr, R, tw, ys, yb, yr, xa, xrf, xrr, xc, bx, four_doors=True, rwd=True, eng_dx=-20,
          cab_x=-10, hood_rise=2.5, deck_rise=2.0, pillar=BLACK, side_pipes=False, spoiler="trunk", body_line=None,
          crown=5.0, glass=None, exhaust_z=32, seat_dy=18, seat_z=26, eng_scale=None, **shape):
    """The shared sedan / coupe body, shaped: a Profile (shape: belt_rise, nose_drop, tail_drop, nose_r, nose_flat,
    tail_r, tail_flat, lean...) gives the lower body (rounded nose and tail, leaning sides, round arches with lips,
    rocker, body line), crowned hood and trunk lid, and a lofted greenhouse (glass: tumble, roof_arc, ws_bow,
    rw_bow, inset, c_thick...). Drivetrain, mirrors, handles, wipers. Front and back details are each car's own.
    Returns (model, g, d, shell, parts, prof)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xc, **shape)
    m.prof = prof
    a0, a1 = axr + R + ARCH, axf - R - ARCH
    if four_doors:
        doors = [("Front Door", bx, a1), ("Rear Door", a0, bx)]
    else:
        doors = [("Door", bx, a1)]
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, doors=doors, prof=prof,
                   body_line=body_line)
    shell = list(SHELL)
    if not four_doors:  # the side behind a long coupe door, up to the rear arch
        side_panel(m, "Quarter Skin", a0, bx, prof, depth=tw + 4, paint=True, c=2.5)
        shell += ["Left Quarter Skin", "Right Quarter Skin"]
    m.wheels(axf, axr, z, 2 * R, tw)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=hood_rise, crown=crown)
    lid_shell(m, "Trunk Lid", prof, xr + 0.8, xc, rise=deck_rise, crown=crown * 0.8, end_drop=deck_rise)
    gh = greenhouse(m, xa=xa, xrf=xrf, xrr=xrr, xc=xc, yb=yb, yr=yr, Wc=W - 12, b_pillars=[bx] if four_doors else [],
                    b_color=pillar, prof=prof, **(glass or {}))
    xm_ = xa - 8
    zt = prof.side_z(prof.top(xm_))
    m.pair_at("Mirror", "Box", (xm_, prof.top(xm_) + 3.6, zt + 2.2), (9, 7, 6.4), color=BLACK if pillar == BLACK else GRAY,
              paint=pillar != BLACK)
    s = engine_scale(ys, yb) if eng_scale is None else eng_scale  # smaller: a lower engine under a low hood
    d = m.drivetrain(axf + eng_dx, ys + 2, axr, exhaust_z, cab_x, ys + seat_dy, seat_z, rwd=rwd, scale=s, x_tail=xr)
    door_handles(m, doors, yb - 7, 0, prof=prof)
    wipers(m, xa, prof.top(xa) + hood_rise, hw - 10)
    door_parts = [f"{sd} {n}" for n, _, _ in doors for sd in ("Left", "Right")]
    front_door = "Front Door" if four_doors else "Door"
    xcb, zcb = xr + 14, hw - 16
    g = dict(kind="car", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=gh["roof"], dice=(xrf - 7, gh["under"](xrf - 7) - 0.6),
             cb=(xcb, surface_y(m, ["Trunk Lid"], xcb, zcb) - 0.3, zcb),
             spoiler=spoiler, trunk="Trunk Lid", side_pipes=side_pipes, doors=door_parts,
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    parts = {"Left Mirror": f"Left {front_door}", "Right Mirror": f"Right {front_door}"}
    return m, g, d, shell, parts, prof


def front(m, prof, name, z0, z1, y0, y1, proud=1.0, depth=3.0, pair=True, **kw):
    """A detail on the nose (lamps, grille...): see nose_piece."""
    return nose_piece(m, name, prof, z0, z1, y0, y1, depth=depth, proud=proud, front=True, pair=pair, **kw)


def back(m, prof, name, z0, z1, y0, y1, proud=1.0, depth=3.0, pair=True, **kw):
    return nose_piece(m, name, prof, z0, z1, y0, y1, depth=depth, proud=proud, front=False, pair=pair, **kw)


def truck_cab(m, *, prof, axf, axr, R, tw, cab_back, bed_front, xa, xrf, yr, b_pillar=None, rear_door=None, lip=3.0,
              tumble=5.0, roof_arc=0.6, crown=6.0, hood_rise=3.0, bed_floor=None, tailgate_bottom=None):
    """The shared pickup body, shaped: a cab on a frame with a rounded nose shell, leaning fenders, doors and bed
    sides with round arches and lips, a crowned hood, a lofted cab greenhouse with tumblehome and a flat back
    window, the bed (floor, front wall, frame, tailgate, rail caps). rear_door: x where a crew cab's rear door
    starts (doors are then "Front Door" / "Rear Door", else one "Door"). Returns (wheels z, door list, greenhouse)."""
    xf, xr, hw, ys, yb = prof.xf, prof.xr, prof.hw, prof.ys, prof.yb
    s = tw + 4
    a1 = axf - R - ARCH
    prof.fit_ends(axf + R + ARCH, None)
    m.span("Cab Floor", "Box", cab_back, axf + R + ARCH, ys, yb - 1, -(hw - s), hw - s, paint=True)
    end_shell(m, "Front End", prof, axf + R + ARCH, front=True, tuck=2.0, rnd=0.12, paint=True)
    side_panel(m, "Front Fender", axf - R - ARCH, axf + R + ARCH, prof, depth=s, cuts=[(axf, G + R, R + AG)], paint=True)
    if rear_door is None:
        doors = [("Door", cab_back + 2, a1)]
    else:
        doors = [("Front Door", rear_door, a1), ("Rear Door", cab_back + 2, rear_door)]
    for n, x0, x1 in doors:
        side_panel(m, n, x0, x1, prof, depth=s, paint=True, c=2.5)
    side_panel(m, "Cab Corner", cab_back, cab_back + 2, prof, depth=s, paint=True, c=0.5)
    wheel_arch(m, "Front Wheel", axf, R, prof, hw - s, part="Front Fender", lip=lip)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=hood_rise, crown=crown, inset=1.0)
    gh = greenhouse(m, xa=xa, xrf=xrf, xrr=cab_back, xc=cab_back - 1, yb=yb, yr=yr, Wc=2 * hw - 10,
                    b_pillars=[b_pillar] if b_pillar is not None else [], prof=prof, tumble=tumble, roof_arc=roof_arc,
                    ws_bow=0.08, inset=3.0, pillar_color=BLACK, roof_crown=4.0)
    # the bed
    fl = G + 56 if bed_floor is None else bed_floor
    m.span("Bed Floor", "Box", xr + 4, bed_front, fl, fl + 4, -(hw - s), hw - s, color=DARK)
    m.span("Frame", "Box", xr + 10, bed_front, ys, fl, -(hw - s - 6), hw - s - 6, color=BLACK)
    m.span("Bed Front Wall", "Box", bed_front - 3, bed_front, fl + 4, yb, -(hw - s), hw - s, paint=True)
    side_panel(m, "Bed Side", xr, bed_front, prof, depth=s, cuts=[(axr, G + R, R + AG)], paint=True, c=2.5)
    wheel_arch(m, "Rear Wheel", axr, R, prof, hw - s, part="Bed Side", lip=lip)
    tb = ys + 6 if tailgate_bottom is None else tailgate_bottom
    m.span("Tailgate", "Box", xr, xr + 4, tb, yb, -(hw - s), hw - s, paint=True, edge=1.2, steps=1, smooth=True)
    zr = prof.side_z(yb)
    m.pair("Bed Rail Cap", "Box", xr, bed_front, yb - 0.5, yb + 2, hw - s, zr + 0.6, color=BLACK, edge=0.9, steps=1, smooth=True)
    z = flush_z(prof, R, tw, (axf, axr), hw - s / 2)
    m.wheels(axf, axr, z, 2 * R, tw)
    return z, doors, gh


def two_box(name, *, L, W, axf, axr, R, tw, ys, yb, yr, xa, xrf, xrr, xc, doors, rwd=True, kind="suv", eng_dx=-18,
            cab_x=-10, hood_rise=2.5, hood_crown=5.0, hood_inset=1.5, pillar=BLACK, glass=None, exhaust_z=32, seat_dy=18,
            seat_z=26, body_line=None, b_pillars=None, liftgate=True, mirror=(9, 7, 6.4), lips=True, eng_scale=None,
            **shape):
    """The shared two-box body (SUVs, wagons, hatchbacks, minivans), shaped like sedan(): a Profile (shape: belt_rise,
    nose_drop, tail_drop, nose_r, nose_flat, tail_r, tail_flat, lean...) gives the lower body, a crowned hood and a
    lofted greenhouse running back to an upright (xc close to xrr) or raked (xc well behind xrr) rear window; the
    tail below it is a Liftgate panel (liftgate=True). doors: [(name, x0, x1)] between the arches (rear doors may be
    "Sliding Door"). The Profile's xc is the rear window's foot, so the belt rises from xa to xc and the tail falls
    behind it. Drivetrain, mirrors, handles, wipers. Returns (model, g, d, shell, parts, prof)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    shape.setdefault("tail_rake", 6.0 if liftgate else 0.0)  # two-box tails stand nearly upright
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=xc, **shape)
    m.prof = prof
    z = lower_body(m, xf=xf, xr=xr, axf=axf, axr=axr, R=R, tw=tw, W=W, ys=ys, yb=yb, doors=doors, prof=prof,
                   body_line=body_line, lips=lips)
    shell_ = list(SHELL)
    m.wheels(axf, axr, z, 2 * R, tw)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=hood_rise, crown=hood_crown, inset=hood_inset)
    bp = [q[1] for q in doors[:-1]] if b_pillars is None else b_pillars  # behind every door but the last
    gh = greenhouse(m, xa=xa, xrf=xrf, xrr=xrr, xc=xc, yb=yb, yr=yr, Wc=W - 12, b_pillars=bp, b_color=pillar, prof=prof,
                    **(glass or {}))
    yt_r = prof.top(xr)
    if liftgate:  # the tail panel under the rear window
        nose_piece(m, "Liftgate", prof, -(hw * prof.tail_flat + 2), hw * prof.tail_flat + 2, ys + 17, yt_r - 0.5,
                   depth=2.0, proud=0.7, front=False, pair=False, paint=True)
    xm_ = xa - 8
    zt = prof.side_z(prof.top(xm_))
    m.pair_at("Mirror", "Box", (xm_, prof.top(xm_) + mirror[1] / 2, zt + mirror[2] / 2 - 1), mirror,
              color=BLACK if pillar == BLACK else GRAY, paint=pillar != BLACK)
    s = engine_scale(ys, yb) if eng_scale is None else eng_scale  # smaller: a lower engine under a low hood
    d = m.drivetrain(axf + eng_dx, ys + 2, axr, exhaust_z, cab_x, ys + seat_dy, seat_z, rwd=rwd, scale=s, x_tail=xr)
    door_handles(m, [q for q in doors if q[0].endswith("Door") and q[0] != "Sliding Door"], yb - 7, 0,
                 color=BLACK if pillar == BLACK else CHROME, prof=prof)
    wipers(m, xa, prof.top(xa) + hood_rise, hw - 10)
    door_parts = [f"{sd} {n}" for n, _, _ in doors for sd in ("Left", "Right") if n.endswith("Door")]
    x0r, x1r, yrt, half = gh["roof"]
    xb_ = cab_x - 30
    g = dict(kind=kind, axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - tw - 4,
             roof=gh["roof"], dice=(xrf - 7, gh["under"](xrf - 7) - 0.6),
             cb=(x0r + 12, surface_y(m, ["Roof"], x0r + 12, half - 10) - 0.3, half - 10),
             spoiler="roof", doors=door_parts, bolted_panels=["Left Front Fender", "Right Front Fender"],
             rollbar=(xb_, prof.top(xb_) - 0.6, gh["under"](xb_) - 2.5, gh["hz"] - 7))
    parts = {"Left Mirror": f"Left {doors[0][0]}", "Right Mirror": f"Right {doors[0][0]}"}
    if liftgate:
        g["bolt_counts"] = {"Liftgate": 2}
    return m, g, d, shell_, parts, prof


def pod_fender(m, name, ax, R, prof, *, z_in, z_out, x_back=None, x_front=None, y_low=None, thick=4.0, rnd=0.9,
               part=None, n=9, flat=0.7, fall=0.0048, **kw):
    """A retro pontoon fender (pair): a rounded pod arching over the wheel at ax from x_back to x_front, standing out
    from z_in to z_out (left side), its underside following the wheel opening, its ends dropping to y_low. flat: the
    top's width against the bottom's (lower: a rounder, more bulging pod); fall: how fast the top falls away from
    over the wheel (lower: a longer, flatter crown like a 1940s truck)."""
    cy = G + R
    rr = R + 3.5
    x_back = ax - R - 12 if x_back is None else x_back
    x_front = ax + R + 12 if x_front is None else x_front
    y_low = prof.ys + 4 if y_low is None else y_low
    secs = []
    for k in range(n + 1):
        x = x_back + (x_front - x_back) * k / n
        dx = x - ax
        under = cy + math.sqrt(max(0.0, rr * rr - dx * dx)) if abs(dx) < rr else y_low
        under = max(y_low, under)
        top_ = max(under + thick, cy + rr + thick - fall * dx * dx)
        end = k in (0, n)
        hwid = (z_out - z_in) / 2 * (0.6 if end else 1.0)
        secs.append((x, under, top_ - (thick * 0.5 if end else 0), hwid, hwid * flat, rnd))
    for side, sz in (("Left", 1), ("Right", -1)):
        k = dict(kw)
        if part:
            k["part"] = f"{side} {part}"
        shell(m, f"{side} {name}", secs, z=sz * (z_in + z_out) / 2, **k)


# ---- details shared by later cars (batches 5-7): round lamps, grille bars, cladding, side slots, the pickup builder ----

def round_lamp(m, prof, name, z, y, dia, *, depth=1.6, proud=0.8, front=True, pair=True, **kw):
    """A round lamp (or badge, fog lamp...) on the nose (front=True) or tail at side z, height y, set into the rounded
    end so its face stands `proud` out of the body. pair: Left/Right copies (z > 0 is the left one), else one piece
    named `name`. Color and finish in kw (default white light)."""
    kw.setdefault("color", WHITE)
    kw.setdefault("finish", LIGHT)
    x, _ = prof.end_x(z, front)
    sgn = 1 if front else -1
    pos = (x + sgn * (proud - depth / 2), y, z)
    if pair:
        return m.pair_at(name, "Round", pos, (dia, depth, dia), rot=(0, 0, 90), **kw)
    return m.add(name, "Round", pos, (dia, depth, dia), rot=(0, 0, 90), **kw)


def grille_bars(m, prof, name, z, ys_, *, h=1.6, proud=2.0, depth=1.6, color=CHROME, front=True):
    """Horizontal bars across a grille (or a tail panel) from -z to z, one at each height in ys_, named
    '<name> 1', '<name> 2'... Returns {piece: "Grille"} for finish_car's parts."""
    out = {}
    for i, y in enumerate(ys_):
        nm = f"{name} {i + 1}"
        nose_piece(m, nm, prof, -z, z, y - h / 2, y + h / 2, depth=depth, proud=proud, front=front, pair=False, color=color)
        out[nm] = "Grille"
    return out


def cladding(m, prof, segments, top, *, color=(0.40, 0.40, 0.42), depth=1.0, out=0.9, y0=None):
    """Plastic cladding along the bottom of the body sides: one thin leaning panel on each (name, x0, x1) segment, up
    to height `top` (a number or a function of x). Returns {"<side> <name> Cladding": "<side> <name>"} so each
    strip comes off with its door / panel."""
    t = top if callable(top) else (lambda x: top)
    res = {}
    for n, x0, x1 in segments:
        side_panel(m, n + " Cladding", x0 + 0.5, x1 - 0.5, prof, y0=y0, top=t, depth=depth, out=out, color=color, c=1.5)
        for s in ("Left", "Right"):
            res[f"{s} {n} Cladding"] = f"{s} {n}"
    return res


def side_slots(m, prof, name, x0, y0, y1, *, n=3, pitch=5.0, width=3.0, slant=-12, color=BLACK, **kw):
    """Gills / vents on the body sides (pairs): n slots from x0 backwards, each `width` long, from y0 to y1, turned
    `slant` degrees, lying on the leaning side. Returns the piece names (left and right)."""
    zs = prof.side_z((y0 + y1) / 2)
    names = []
    for i in range(n):
        x = x0 - i * pitch
        m.pair(f"{name} {i + 1}", "Box", x - width, x, y0, y1, zs - 1.5, zs + 0.7, color=color, rot=(-prof.lean, 0, slant), **kw)
        names += [f"Left {name} {i + 1}", f"Right {name} {i + 1}"]
    return names


def pickup(name, *, L, W, axf, axr, R, tw, ys, yb, yr, xa, xrf, cab_back, b_pillar=None, rear_door=None, lip=3.0,
           tumble=5.0, roof_arc=0.6, crown=6.0, hood_rise=3.0, bed_floor=None, tailgate_bottom=None, eng_dx=-18, cab_x=0,
           seat_dy=18, seat_z=28, exhaust_z=34, mirror=(6, 12, 9), mirror_color=BLACK, handle_color=BLACK,
           rear_bumper=CHROME, tail=(32, 2), y_side_pipes=None, eng_scale=None, **shape):
    """The shared pickup, whole: truck_cab() on a Profile (shape: nose_drop, hood_curve, nose_r, nose_flat, lean...;
    xc is the cab back), a box rear bumper (rear_bumper: its color, None: none), tail lamps up the bed corners
    (tail = (height, from the top)), tailgate handle, mirrors on the doors, drivetrain, handles, wipers and the kit
    shape g (truck: lift kit, roll bar in the bed, light bar on the cab). doors: rear_door x makes a crew cab.
    Front details are each truck's own. Returns (model, g, d, shell, parts, prof) like sedan()."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    s = tw + 4
    bed_front = cab_back - 2
    shape.setdefault("tail_r", 0)
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yb, xa=xa, xc=cab_back, **shape)
    m.prof = prof
    z, doors, gh = truck_cab(m, prof=prof, axf=axf, axr=axr, R=R, tw=tw, cab_back=cab_back, bed_front=bed_front, xa=xa,
                             xrf=xrf, yr=yr, b_pillar=b_pillar, rear_door=rear_door, lip=lip, tumble=tumble,
                             roof_arc=roof_arc, crown=crown, hood_rise=hood_rise, bed_floor=bed_floor,
                             tailgate_bottom=tailgate_bottom)
    if rear_bumper is not None:
        step_bumper(m, "Rear Bumper", xr - 8, xr, ys - 4, ys + 9, prof.side_z(ys + 2, xr) + 1.0, color=rear_bumper)
    th, tt = tail
    zt = prof.side_z(yb - tt - th / 2)  # follow_side moves them onto the curve at the tail
    m.pair("Tail Light", "Box", xr - 1.5, xr + 0.5, yb - tt - th, yb - tt, hw - s + 2, zt - 1.2, color=RED, finish=LIGHT)
    m.span("Tailgate Handle", "Box", xr - 1, xr, yb - 6, yb - 3, -8, 8, color=BLACK, part="Tailgate")
    zm = prof.side_z(yb)
    m.pair_at("Mirror", "Box", (xa - 10, yb + mirror[1] * 0.6, zm + mirror[2] / 2 - 0.5), mirror, color=mirror_color)
    sc = engine_scale(ys, yb) if eng_scale is None else eng_scale
    d = m.drivetrain(axf + eng_dx, ys + 4, axr, exhaust_z, cab_x, ys + seat_dy, seat_z, rwd=True, scale=sc, x_tail=xr)
    door_handles(m, doors, yb - 10, 0, color=handle_color, prof=prof)
    wipers(m, xa, prof.top(xa) + hood_rise, hw - 8)
    door_parts = [f"{sd} {n}" for n, _, _ in doors for sd in ("Left", "Right")]
    g = dict(kind="truck", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=gh["roof"], dice=(xrf - 7, gh["under"](xrf - 7) - 0.6), cb=(bed_front - 10, yb + 2, hw - s / 2),
             side_pipes=True, y_side_pipes=ys - 6 if y_side_pipes is None else y_side_pipes,
             rollbar=(bed_front - 12, yb + 2, yb + 30, hw - s / 2), doors=door_parts,
             bolted_panels=["Left Front Fender", "Right Front Fender"])
    shell_ = ["Cab Floor", "Front End", "Roof", "Left A Pillar", "Right A Pillar", "Left C Pillar", "Right C Pillar",
              "Bed Floor", "Frame", "Bed Front Wall", "Left Cab Corner", "Right Cab Corner"]
    if b_pillar is not None:
        shell_ += ["Left B Pillar", "Right B Pillar"]
    parts = {"Left Mirror": f"Left {doors[0][0]}", "Right Mirror": f"Right {doors[0][0]}",
             "Left Bed Rail Cap": "Left Bed Side", "Right Bed Rail Cap": "Right Bed Side"}
    return m, g, d, shell_, parts, prof


def step_bumper(m, name, x0, x1, y0, y1, hz, front=False, **kw):
    """A bar bumper (pickups, SUVs, vans) filling x0..x1, y0..y1, hz to each side, rounded and blended (12.29: these
    were boxes): its outer face crowned, its corners round seen from above, wrapping back toward the body at the
    ends, its outer edges rolled. kw: color etc. (a box's edge / steps / smooth are dropped)."""
    for k in ("edge", "steps", "smooth"):
        kw.pop(k, None)
    d, h = x1 - x0, y1 - y0
    out, inn = (x1, x0) if front else (x0, x1)
    sg = 1 if front else -1
    c = min(6.0, 0.7 * d)  # how far the corners round back
    rs = [(0.0, 1.5, 0.08), (0.12, 0.0, 0.0), (0.55, 0.0, 0.0), (0.85, c * 0.37, 0.04), (1.0, c, 0.1)]
    secs = [(inn + sg * d * f, y0 + h * e, y1 - h * e, hz - w, hz - w - 0.5, 0.5) for f, w, e in rs]
    if not front:
        secs.reverse()
    return shell(m, name, secs, bulge=round(min(0.6, 0.05 * h), 3), bow=round(min(0.8, 0.06 * h), 3), **kw)


def cargo_van(name, *, L, W, axf, axr, R, tw, ys, yh, yb, yg, yr, xa, xw, xb, nose_drop=4.0, nose_r=10.0, nose_flat=0.6,
              hood_curve=1.5, hood_rise=3.0, lean=1.0, slide=None, rear_glass=True, cab_x=10, seat_dy=26, seat_z=30,
              eng_dx=-10, exhaust_z=40, rwd=True, mirror=(5, 18, 10), roof_over=0.8, roof_crown=4.0, cowl=True,
              eng_scale=None):
    """The shared full-size van (E-Series style, also high-roof Sprinter style): a short crowned hood (cowl top yh)
    ahead of a tall box. The windshield rises from xa at the belt yb to xw at the glass top yg; the box and its roof go
    up to yr (yr well above yg: a high roof whose front overhangs the windshield). Cab side glass from xb back to the
    windshield, front doors from xb to the hood, a side panel behind, the sliding door (slide = (x0, x1)) on the right,
    twin rear doors with windows (rear_glass). Returns (model, g, d, shell, parts, prof) like sedan(); the nose details
    are each van's own."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    s = tw + 4
    hw = W / 2
    top = yr - 4
    prof = Profile(xf=xf, xr=xr, hw=hw, ys=ys, yb=yh, xa=xa, xc=xr, nose_drop=nose_drop, hood_curve=hood_curve,
                   nose_r=nose_r, nose_flat=nose_flat, tail_r=3, tail_flat=0.9, lean=lean, y_wide=ys + 0.3 * (yb - ys))
    m.prof = prof
    belt = lambda x: yb
    prof.fit_ends(axf + R + ARCH, axr - R - ARCH)
    m.span("Engine Bay", "Box", xa, axf + R + ARCH, ys, yh - 1, -(hw - s), hw - s, paint=True)
    m.span("Body", "Box", axr - R - 2, xa, ys, yb, -(hw - s), hw - s, paint=True)
    end_shell(m, "Front End", prof, axf + R + ARCH, front=True, tuck=2.0, rnd=0.12, paint=True)
    end_shell(m, "Rear End", prof, axr - R - ARCH, front=False, top=belt, tuck=1.5, rnd=0.1, paint=True)
    side_panel(m, "Front Fender", xa, axf + R + ARCH, prof, depth=s, cuts=[(axf, G + R, R + AG)], paint=True)
    side_panel(m, "Rear Quarter Panel", axr - R - ARCH, axr + R + ARCH, prof, top=belt, depth=s, cuts=[(axr, G + R, R + AG)],
               paint=True)
    side_panel(m, "Front Door", xb, xa, prof, top=belt, depth=s, paint=True, c=2.5)
    side_panel(m, "Side Panel", axr + R + ARCH, xb, prof, top=belt, depth=s, paint=True, c=2.5)
    wheel_arch(m, "Front Wheel", axf, R, prof, hw - s, part="Front Fender", lip=2.6)
    wheel_arch(m, "Rear Wheel", axr, R, prof, hw - s, part="Rear Quarter Panel", lip=2.6)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=hood_rise, crown=6, inset=2)
    if cowl:
        m.span("Cowl", "Box", xa - 4, xa + 6, yh, yb, -(hw - 2), hw - 2, color=BLACK, finish=GRILLE)
    z = flush_z(prof, R, tw, (axf, axr), hw - s / 2)
    m.wheels(axf, axr, z, 2 * R, tw)
    zb, zt = prof.side_z(yb - 1), prof.side_z(top)
    gz = lambda y: prof.side_z(y) - 2.5  # cab glass a little in from the body side
    # the box behind the cab glass, and over it when the roof is high
    shell(m, "Cargo Box", [(xr, yb - 1, top, zb, zt, 0.22), (xb - 2.5, yb - 1, top, zb, zt, 0.22)], smooth=False, paint=True)
    secs = []
    for u in (0.0, 0.34, 0.67, 1.0):
        x = xa + (xw - xa) * u
        t = yb + 0.6 + (yg + 0.8 - yb - 0.6) * min(1.0, u + 0.16 * u * (1 - u))
        secs.append((x, yb - 2, t, gz(yb - 2), gz(t), 0.06))
    shell(m, "Windshield", secs, color=GLASS, finish=GLASSF)
    shell(m, "Side Windows", [(xb - 2.5, yb - 2, yg + 1, gz(yb - 2), gz(yg + 1), 0.06), (xw, yb - 2, yg + 1, gz(yb - 2),
                                                                                       gz(yg + 1), 0.06)],
          smooth=False, color=GLASS, finish=GLASSF)
    w0 = zt + roof_over
    if top - yg > 6:  # high roof: a painted band over the cab glass reaching forward over the windshield
        xh = xw - 4
        shell(m, "Roof Front", [(xb - 3, yg + 0.5, top, gz(yg), zt, 0.2), (xw, yg + 0.5, top, gz(yg), zt, 0.2),
                                (xh, yg + 3, top - 2, gz(yg) - 3, zt - 3, 0.6)], smooth=False, paint=True)
        xroof = xh
    else:
        xroof = xw
    shell(m, "Roof", [(xr, top - 1, yr - 1, w0, w0 - roof_crown, 1.0), (xr + 3, top - 1, yr, w0, w0 - roof_crown, 1.0),
                      (xroof - 3, top - 1, yr, w0, w0 - roof_crown, 1.0),
                      (xroof + 1.5, top - 1, yr - 2.2, w0 - 1.5, w0 - roof_crown - 1.5, 1.0)], paint=True)
    bar3d_pair(m, "A Pillar", (xa - 1, yb + 0.3, gz(yb) + 0.5), (xw + 0.5, yg + 0.8, gz(yg) + 0.5), 4, 2.2, paint=True)
    bar3d_pair(m, "B Pillar", (xb - 2.5, yb - 0.5, gz(yb) + 1.2), (xb - 2.5, yg + 0.8, gz(yg) + 1.2), 5, 2.6, paint=True)
    zc = lean_pos(prof, (ys + top) / 2, 0.5) + 0.6
    parts = {"Left Mirror": "Left Front Door", "Right Mirror": "Right Front Door"}
    doors = ["Left Front Door", "Right Front Door"]
    if slide:
        x0, x1 = slide
        # on +z: the curb side, the car's right as the game shows it (kit.swap_sides names it "Right" at the end)
        m.outline("Left Sliding Door", corner_box(x0, x1, ys + 4, min(top - 6, yg + 4), 2.0), zc - 0.5, zc + 0.5,
                  rot=(-prof.lean, 0, 0), smooth=True, paint=True)
        zh = prof.side_z(yb - 4.5)
        m.span("Left Sliding Door Handle", "Box", x1 - 9, x1 - 3, yb - 6, yb - 3, zh + 1.0, zh + 2.2, color=BLACK)
        parts["Left Sliding Door Handle"] = "Left Sliding Door"
        doors.append("Left Sliding Door")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Rear Door", "Box", xr - 1, xr, ys + 4, top - 4, *sorted((sz * 0.5, sz * (hw - 3))), paint=True)
        if rear_glass:
            m.span(f"{side} Rear Door Window", "Box", xr - 2, xr - 1, yb + 6, min(top - 14, yg), *sorted((sz * 5, sz * (hw - 9))),
                   color=GLASS, finish=GLASSF)
            parts[f"{side} Rear Door Window"] = f"{side} Rear Door"
    zm = prof.side_z(yb + mirror[1] / 2)
    m.pair_at("Mirror", "Box", (xa - 14, yb + mirror[1] / 2 + 2, zm + mirror[2] / 2 + 0.5), mirror, color=BLACK)
    sc = engine_scale(ys, yh) if eng_scale is None else eng_scale
    d = m.drivetrain(axf + eng_dx, ys + 2, axr, exhaust_z, cab_x, ys + seat_dy, seat_z, rwd=rwd, scale=sc, x_tail=xr)
    door_handles(m, [("Front Door", xb, xa)], yb - 8, 0, color=BLACK, prof=prof)
    wipers(m, xa, yh + 3, hw - 8)

    def rear_door_bolts(mm, part):
        from kit import face  # kit imports this module
        lo, hi = part_box(mm, part, [part])
        v = 0.92 if (lo[2] + hi[2]) > 0 else 0.08
        return face(lo, hi, 0, -1, [(0.2, v), (0.8, v)])
    g = dict(kind="van", axf=axf, axr=axr, R=R, tw=tw, wz=z, ys=ys, yb=yb, hw=hw, core=hw - s,
             roof=(xr, xroof + 1, yr, w0 - roof_crown), dice=(xw - 7, yg - 0.6),
             cb=(xroof - 10, surface_y(m, ["Roof"], xroof - 10, hw - 12) - 0.3, hw - 12), side_pipes=True,
             doors=doors, bolted_panels=["Left Front Fender", "Right Front Fender"],
             extra_bolts={"Left Rear Door": rear_door_bolts, "Right Rear Door": rear_door_bolts})
    shell_ = ["Engine Bay", "Body", "Front End", "Rear End", "Cowl", "Cargo Box", "Roof", "Roof Front", "Left A Pillar",
              "Right A Pillar", "Left B Pillar", "Right B Pillar", "Left Side Panel", "Right Side Panel"]
    return m, g, d, shell_, parts, prof


# ---- details shared by batches 8 on: truck hood domes, roof rails, running boards, slot grilles ----

def drop(m, *names):
    """Take pieces out again (a helper's door handles on doors that have none, ...)."""
    m.pieces[:] = [p for p in m.pieces if p["name"] not in names]


def hood_bulge(m, name, prof, xa, xf, yb, rise, w0, w1, fall=None):
    """A raised middle on a hood (power dome): a crowned block from the cowl to the nose, `rise` over the belt at the
    cowl, w0 wide at its foot and w1 on top (half widths). fall: how much it drops toward the nose (default rise).
    Part of the Hood. Returns its top line."""
    fall = rise if fall is None else fall
    top = lambda x: yb + rise - fall * max(0.0, (x - xa) / (xf - xa)) ** 2
    shell(m, name, [(x, prof.top(x) - 4, top(x), w0, w1, 1.0) for x in prof.xs(xa + 2, xf - 3, 30)], paint=True, part="Hood")
    return top


def roof_rails(m, g, *, color=(0.60, 0.60, 0.62), inset=3.0, trim=28.0, h=2.2, posts=False):
    """Stock roof side rails along the roof's edges (the kit's roof rack crossbars sit on them). posts: raised rails
    on end posts (older SUVs). Returns the piece names (for the shell)."""
    x0r, x1r, yrt, half = g["roof"]
    names = []
    for side, sz in (("Left", 1), ("Right", -1)):
        lift = 2.6 if posts else 0.0
        m.add(f"{side} Roof Side Rail", "Box", ((x0r + x1r) / 2 - 4, yrt + 0.6 + lift, sz * (half - inset)),
              (x1r - x0r - trim, h, 2.6), color=color, edge=0.9, steps=1, smooth=True)
        names.append(f"{side} Roof Side Rail")
        if posts:
            for i, xx in enumerate(((x0r + x1r) / 2 - 4 - (x1r - x0r - trim) / 2 + 3, (x0r + x1r) / 2 - 4 + (x1r - x0r - trim) / 2 - 3)):
                m.add(f"{side} Roof Rail Post {i + 1}", "Box", (xx, yrt + 1.2, sz * (half - inset)), (5, 3.4, 3), color=BLACK)
                names.append(f"{side} Roof Rail Post {i + 1}")
    return names


def running_board(m, prof, x0, x1, y, *, color=BLACK, out=4.0, w=10.0, h=4.0):
    """Running boards (pair) under the doors from x0 to x1, top at y. Returns the piece names (for the shell)."""
    zr = prof.side_z(y)
    m.pair("Running Board", "Box", x0, x1, y - h, y, zr - w + out, zr + out, color=color, edge=1.5, steps=1, smooth=True)
    return ["Left Running Board", "Right Running Board"]


def slot_grille(m, prof, z, y0, y1, n=7, *, bar=None, color=CHROME, mesh=(0.10, 0.10, 0.11), proud=1.2, name="Grille"):
    """A grille of n upright slots (Jeep style): dark openings from -z to z, y0 to y1, with n + 1 posts between and
    round them. Returns {piece: "Grille"} for finish_car's parts."""
    front(m, prof, name, -z, z, y0, y1, proud=proud, pair=False, color=mesh, finish=GRILLE)
    pitch = 2 * z / n
    bar = pitch * 0.38 if bar is None else bar
    out = {}
    for i in range(n + 1):
        zc = -z + i * pitch
        nm = f"{name} Post {i + 1}"
        front(m, prof, nm, zc - bar / 2, zc + bar / 2, y0 - 1, y1 + 1, proud=proud + 1.2, depth=2.0, pair=False, n=1,
              color=color)
        out[nm] = "Grille"
    for nm, ya, yb_ in ((f"{name} Top", y1, y1 + 1.8), (f"{name} Low", y0 - 1.8, y0)):
        front(m, prof, nm, -z - bar / 2, z + bar / 2, ya, yb_, proud=proud + 1.2, depth=2.0, pair=False, color=color)
        out[nm] = "Grille"
    return out


def flares(m, prof, R, axf, axr, z0, z1, *, name="Fender Flare", rear="Rear Quarter Panel", **kw):
    """flare() over both wheels; returns the parts mapping (front flares with the fenders, rear with `rear`). Painted
    flares get a small rounding (one step) unless told: the default big rounding triples their triangles."""
    kw.setdefault("edge", 1.0)
    for where, ax in (("Front", axf), ("Rear", axr)):
        flare(m, f"{where} {name}", ax, R, G + 2 * R + 3, z0, z1, **kw)
    return {f"Left Front {name}*": "Left Front Fender", f"Right Front {name}*": "Right Front Fender",
            f"Left Rear {name}*": f"Left {rear}", f"Right Rear {name}*": f"Right {rear}"}


def spare_back_door(m, prof, R, *, frac=0.76, z=0.0, y=None, cover=None, tail=(24, 4)):
    """A side-hinged back door (two_box(liftgate=False)) carrying the spare tire, tail lamps in the corners beside it:
    the door spans frac of the tail's half width, the spare at side z, height y (default yb - 16), cover: a color
    for a cover over it (None: a bare tire), tail = (lamp height, from the belt). Returns the parts mapping; the
    car's g wants bolt_counts {"Back Door": 2}."""
    hw, ys, yb, xr = prof.hw, prof.ys, prof.yb, prof.xr
    ytr = prof.top(xr)
    y = yb - 16 if y is None else y
    back(m, prof, "Back Door", -(hw * frac - 1), hw * frac - 1, ys + 12, ytr - 0.5, proud=0.7, depth=2, pair=False,
         paint=True, n=8)
    th, tt = tail
    back(m, prof, "Tail Light", hw * frac, hw - 1, yb - tt - th, yb - tt, proud=1.0, n=1, color=RED, finish=LIGHT)
    xb = prof.end_x(z, front=False)[0]
    m.add("Spare Tire", "Wheel", (xb - 10, y, z), (2 * R - 6, 2 * R - 6, 15), color=GRAY, rot=(0, 90, 0))
    m.add("Spare Tire Carrier", "Box", (xb - 1.8, y, z), (3.4, 10, 10), color=BLACK)
    out = {"Spare Tire Carrier": "Back Door"}
    if cover is not None:
        m.add("Spare Tire Cover", "Round", (xb - 10.5, y, z), (2 * R - 4, 16, 2 * R - 4), color=cover, rot=(0, 0, 90))
        m.add("Spare Tire Cover Badge", "Round", (xb - 18.8, y, z), (10, 1, 10), color=CHROME, rot=(0, 0, 90))
        out.update({"Spare Tire Cover": "Spare Tire", "Spare Tire Cover Badge": "Spare Tire"})
    return out
