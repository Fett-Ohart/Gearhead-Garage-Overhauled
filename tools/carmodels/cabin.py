"""INTERIOR tab parts for the code-made vehicles (Fett's pick B5, 2026-12-13): the same set as the official cars'
kits (tools/parts/interior.py), as Model Creator pieces, measured from the car's own pieces by ray casts (windshield
foot, roof underside, door inner faces, seats). Stock: Dash, Gauges, Stereo, Carpet, Headliner, Door Panels;
upgrades: Sport Gauges, Custom Stereo, Plush Carpet, Suede Headliner, Custom Door Panels and three seat covers
(Sheepskin, Tuck & Roll, Saddle Blanket). Every piece of these parts, the seats, the steering wheel and the fuzzy
dice are marked "interior", so MAKE CAR writes car.json "interior" and the Workshop shows them on the INTERIOR tab.

Model space: +x front, y up, +z left (the driver sits on the left, +z). Called from kit.add_kit before the rules.
Looks parts are gamified (a few clear choices that read at a glance), Fett's balance rule 2026-12-13."""
import math
import os
import sys
import tempfile

from PIL import Image

from parts import BLACK, CHROME, BODY, part_of, piece, has, tris_of, raycast
import dress

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "parts"))
import interior_tex  # noqa: E402

UV_FIT, UV_FRONT, UV_SIDE, UV_TOP = 0, 1, 2, 3
TONE = (0.20, 0.19, 0.19)

STOCK = ["Dash", "Gauges", "Stereo", "Carpet", "Headliner", "Door Panels"]
COVERS = ["Sheepskin Seat Covers", "Tuck & Roll Seat Covers", "Saddle Blanket Seat Covers"]
SWAPS = [("Gauges", ["Sport Gauges"]), ("Stereo", ["Custom Stereo"])]
# Plush Carpet, Suede Headliner and Custom Door Panels go OVER the stock ones (attach to them) rather than swapping:
# a vehicle has 32 swap bits at most and the class accessories need theirs.
OVER = [("Carpet", "Plush Carpet"), ("Headliner", "Suede Headliner"), ("Door Panels", "Custom Door Panels")]
CUSTOM = {"Sport Gauges", "Custom Stereo", "Plush Carpet", "Suede Headliner", "Custom Door Panels"} | set(COVERS)
PRICES = {"Dash": (20, 140), "Gauges": (10, 90), "Stereo": (8, 70), "Carpet": (10, 80), "Headliner": (8, 60),
          "Door Panels": (12, 90), "Sport Gauges": (40, 260), "Custom Stereo": (35, 240), "Plush Carpet": (25, 160),
          "Suede Headliner": (25, 150), "Custom Door Panels": (40, 240), "Sheepskin Seat Covers": (20, 120),
          "Tuck & Roll Seat Covers": (35, 200), "Saddle Blanket Seat Covers": (15, 90)}
INSIDE = set(STOCK) | CUSTOM | {"Seats", "Bucket Seats", "Steering Wheel", "Fuzzy Dice", "Racing Seats"}

_TEX = {}


def _pictures():
    """The interior pictures as PIL images (drawn once per process)."""
    if not _TEX:
        d = tempfile.mkdtemp(prefix="gh-int-")
        for k, f in interior_tex.all_textures(d).items():
            _TEX[k] = Image.open(os.path.join(d, f)).convert("RGB")
    return _TEX


def _wear(m, p, key, uv):
    name = dress.picture(m, "Interior " + key, _pictures()[key])
    dress.wear(p, name, uv)
    return p


def _pieces_of(m, part):
    return [p["name"] for p in m.pieces if part_of(p) == part]


def _ray(m, names, o, d):
    T = tris_of(m, names)
    if not len(T):
        return None
    t = raycast(T, o, d)
    return None if t is None else t


def add(m, g, d):
    """Adds the interior to a code-made car (or truck, SUV, van). g: the car's shape, d: drivetrain() result."""
    if not has(m, "Windshield") or not has(m, "Left Seat"):
        return []
    added = []
    ws_lo, ws_hi = _box(m, ["Windshield"])
    xa = ws_hi[0]            # the windshield's foot (front edge, at the belt)
    yfoot = ws_lo[1] + 2.0   # the windshield stands 2 below the belt (greenhouse)
    seat = piece(m, "Left Seat")
    x_cab, y_seat, z_seat = seat["pos"]
    floor = y_seat - seat["size"][1] / 2   # the seats stand on the cabin floor
    zd = piece(m, "Steering Wheel")["pos"][2] if has(m, "Steering Wheel") else z_seat
    roof = "Roof" if has(m, "Roof") else None
    doors = [p for p in g.get("doors", []) if _pieces_of(m, p)]
    # the cabin's half width: the side glass (or door) inner face at the belt
    sw = _pieces_of(m, "Side Windows") or ["Side Windows"]
    hw = None
    for nm in (sw if has(m, "Side Windows") else []) + [n for dd in doors for n in _pieces_of(m, dd)]:
        t = _ray(m, [nm], (x_cab + 20, yfoot - 3, 0), (0, 0, 1))
        if t is not None and t > 20:
            hw = t if hw is None else min(hw, t)
    if hw is None:
        hw = g.get("core", g["hw"] - 20)
    hw -= 1.5
    # the back of the cabin: the rear window's foot, the cab back (pickups), or behind the seats
    x_rear = x_cab - 50
    if has(m, "Rear Window"):
        x_rear = max(x_rear, _box(m, ["Rear Window"])[1][0] - 4) if g["kind"] == "truck" else _box(m, ["Rear Window"])[0][0] + 4
    if g["kind"] in ("suv", "van"):
        x_rear = x_cab - 90 if g["kind"] == "suv" else x_cab - 120
    x_rear = min(x_rear, x_cab - 30)
    rk = dict(region=BODY)

    # ---- Dash: a padded shelf across the cabin under the windshield's foot
    depth, drop = 17.0, 13.0
    x_face = xa - depth
    top = yfoot - 0.6
    m.span("Dash Pad", "Box", x_face, xa + 1.0, top - drop, top, -hw, hw, color=TONE, edge=2.5, steps=2, smooth=True,
           part="Dash", **rk)
    m.span("Dash Lower", "Box", x_face + 5, xa + 1.0, top - drop - 3.0, top - drop + 0.5, -hw, hw, color=TONE, edge=1.2,
           part="Dash", **rk)
    added.append("Dash")

    # ---- Gauges: a hooded cluster in front of the driver; Sport Gauges: chrome rings, white faces, a tach pod
    gy = top - drop / 2 + 0.5
    def cluster(part, sport):
        pre = "Sport " if sport else ""
        m.span(pre + "Gauge Hood", "Box", x_face - 1.2, x_face + 5, top - drop + 3.5, top + 1.2, zd - 11, zd + 11, color=BLACK,
               edge=1.4, steps=2, smooth=True, part=part, **rk)
        for i, dz in enumerate((-5.2, 5.2)):
            if sport:
                m.add(f"{pre}Gauge Ring {i + 1}", "Round", (x_face - 1.2, gy, zd + dz), (10.2, 1.0, 10.2), CHROME,
                      rot=(0, 0, 90), part=part, **rk)
            p = m.add(f"{pre}Gauge {i + 1}", "Round", (x_face - 1.4 - (0.4 if sport else 0), gy, zd + dz), (8.6, 1.0, 8.6),
                      BLACK, rot=(0, 0, 90), part=part, **rk)
            _wear(m, p, "gauge_white" if sport else "gauge", UV_FRONT)
        if sport:
            m.add("Tach Pod", "Round", (x_face + 3, top + 2.6, zd + 1.5), (7.2, 5.0, 7.2), BLACK, rot=(0, 0, 34),
                  edge=0.8, smooth=True, part=part, **rk)
            p = m.add("Tach Face", "Round", (x_face + 1.6, top + 4.7, zd + 1.5), (6.0, 1.0, 6.0), BLACK, rot=(0, 0, 34),
                      part=part, **rk)
            _wear(m, p, "gauge_white", UV_FRONT)
    cluster("Gauges", False)
    cluster("Sport Gauges", True)
    added += ["Gauges", "Sport Gauges"]
    gb = [(x_face - 1.2, top - 2.0, zd)]
    _bolts(m, ["Gauges", "Sport Gauges"], gb)

    # ---- Stereo in the middle of the dash
    sy = top - drop / 2
    p = m.span("Radio", "Box", x_face - 0.6, x_face + 2.4, sy - 2.8, sy + 2.8, -7.5, 7.5, color=BLACK, part="Stereo", **rk)
    _wear(m, p, "radio", UV_FRONT)
    p = m.span("Head Unit", "Box", x_face - 0.9, x_face + 2.4, sy - 3.0, sy + 3.0, -8.0, 8.0, color=BLACK, part="Custom Stereo",
               **rk)
    _wear(m, p, "head_unit", UV_FRONT)
    for side, z in (("Left", hw - 7), ("Right", -(hw - 7))):
        m.add(f"{side} Tweeter", "Round", (xa - 6, top + 0.7, z), (3.6, 1.6, 3.6), BLACK, edge=0.5, smooth=True,
              part="Custom Stereo", **rk)
        m.add(f"{side} Tweeter Grille", "Round", (xa - 6, top + 1.6, z), (2.4, 1.0, 2.4), CHROME, part="Custom Stereo", **rk)
    added += ["Stereo", "Custom Stereo"]
    sb = [(x_face - 0.6, sy, 0.0)]
    _bolts(m, ["Stereo"], sb)
    _bolts(m, ["Custom Stereo"], [(b[0] - 0.3, b[1], b[2]) for b in sb])
    _bolts(m, ["Dash"], [(x_face, top - drop + 2.5, -hw + 4), (x_face, top - drop + 2.5, hw - 4)])

    # ---- Carpet: the cabin floor, dash to the back, a hump over the tunnel
    for part, key, lift, tw in (("Carpet", "carpet_wide", 0.0, 7.0), ("Plush Carpet", "plush_wide", 1.15, 7.8)):
        pre = "Plush " if part != "Carpet" else ""   # plush lies on top of the stock carpet
        p = m.span(pre + "Carpet Floor", "Box", x_rear, xa - 2.0, floor - 0.4 + lift, floor + 0.7 + lift, -hw, hw,
                   color=(1, 1, 1), part=part, **rk)
        _wear(m, p, key, UV_TOP)
        p = m.span(pre + "Carpet Tunnel", "Box", x_rear + 8, xa - 4.0, floor + 0.5 + lift, floor + 5.1 + lift * 0.7, -tw, tw,
                   color=(1, 1, 1), edge=2.5, steps=2, smooth=True, part=part, **rk)
        _wear(m, p, key, UV_TOP)
    added += ["Carpet", "Plush Carpet"]

    # ---- Headliner: under the roof, following its underside along the car
    if roof:
        rlo, rhi = _box(m, ["Roof"])
        secs = []
        xs = [rlo[0] + 3 + (rhi[0] - rlo[0] - 6) * k / 8 for k in range(9)]
        for x in xs:
            t0 = _ray(m, ["Roof"], (x, yfoot, 0), (0, 1, 0))
            if t0 is None:
                continue
            u = yfoot + t0
            zz = None
            for nm in ["Side Windows"]:
                t = _ray(m, [nm], (x, u - 2.5, 0), (0, 0, 1)) if has(m, nm) else None
                if t is not None:
                    zz = t
            if zz is None:
                zz = hw
            te = _ray(m, ["Roof"], (x, yfoot, zz * 0.85), (0, 1, 0))
            ue = yfoot + te if te is not None else u - 3
            y1 = min(u, ue + 1.0) - 0.4
            secs.append((x, y1 - 1.0, y1, zz - 1.2, zz - 1.2, 0.15))
        if len(secs) >= 2:
            from parts import shell
            low = [(x, a - 1.05, b - 1.05, c - 0.4, d - 0.4, r) for x, a, b, c, d, r in secs]   # suede: just under it
            for part, key, ss in (("Headliner", "headliner", secs), ("Suede Headliner", "suede", low)):
                p = shell(m, ("Suede " if part != "Headliner" else "") + "Headliner Panel", ss, color=(1, 1, 1), part=part,
                          **rk)
                _wear(m, p, key, UV_TOP)
            added += ["Headliner", "Suede Headliner"]

    # ---- Door panels: on the inside of each door, with an arm rest; Custom: tuck and roll and a chrome strip
    door_parts = []
    for dp in doors:
        names = _pieces_of(m, dp)
        dlo, dhi = _box(m, names)
        sgn = 1 if (dlo[2] + dhi[2]) / 2 > 0 else -1
        x0, x1 = dlo[0] + 3.0, dhi[0] - 3.0
        if x1 - x0 < 12:
            continue
        y0, y1 = floor + 3.0, yfoot - 3.0
        xm = (x0 + x1) / 2
        ta = _ray(m, names, (xm, y0 + 1, 0), (0, 0, sgn))
        tb = _ray(m, names, (xm, y1 - 1, 0), (0, 0, sgn))
        if ta is None or tb is None or min(ta, tb) < hw * 0.6:
            continue
        za, zb = sgn * ta, sgn * tb
        lean = math.degrees(math.atan2(zb - za, (y1 - 1) - (y0 + 1)))  # z change per y: + leans out at the top (left)
        zm = (za + zb) / 2 - sgn * 0.9
        side = dp.split()[0]
        tag = dp.replace("Left ", "").replace("Right ", "")
        for part, key, strip, inn, grow in (("Door Panels", "door_card", TONE, 0.0, 0.0),
                                            ("Custom Door Panels", "tuck_roll_panel", CHROME, 1.15, 0.6)):
            pre = "Custom " if part != "Door Panels" else ""   # the custom panel sits over the stock one
            p = m.add(f"{side} {pre}{tag} Panel", "Box", (xm, (y0 + y1) / 2, zm - sgn * inn), (x1 - x0, y1 - y0, 1.2 - inn * 0.17),
                      (1, 1, 1), rot=(-lean, 0, 0), edge=0.5, part=part, **rk)
            _wear(m, p, key, UV_SIDE)
            ya = y0 + (y1 - y0) * 0.55
            m.add(f"{side} {pre}{tag} Arm Rest", "Box", (x0 + (x1 - x0) * 0.6, ya, zm - sgn * (1.9 + inn)),
                  ((x1 - x0) * 0.55 + grow, 3.0 + grow, 3.2 + grow), strip if part != "Door Panels" else TONE, rot=(-lean, 0, 0),
                  edge=1.2, steps=1, smooth=True, part=part, **rk)
        door_parts.append((dp, (x0 + 3.0, y0 + (y1 - y0) * 0.55, zm - sgn * 0.6)))
    if door_parts:
        pts = [b for _, b in door_parts]
        _bolts(m, ["Door Panels"], pts)
        _bolts(m, ["Custom Door Panels"], [(x, y, z - (1 if z > 0 else -1) * 1.15) for x, y, z in pts])
        added += ["Door Panels", "Custom Door Panels"]

    # ---- Seat covers: over the stock seats, a little bigger
    seat_pieces = [p for p in m.pieces if part_of(p) == "Seats"]
    looks = (("Sheepskin Seat Covers", "sheepskin"), ("Tuck & Roll Seat Covers", "tuck_roll_seat"),
             ("Saddle Blanket Seat Covers", "saddle_blanket"))
    for part, key in looks:
        for sp in seat_pieces:
            if sp["shape"] != "Box" or sp["size"][1] < 6:
                continue
            q = {k: (list(v) if isinstance(v, list) else v) for k, v in sp.items()}
            q["name"] = f"{sp['name']} {part.split()[0]} Cover"
            q["size"] = [v + 1.0 for v in sp["size"]]
            q["part"] = part
            q.pop("node", None)
            q["edge"] = max(q.get("edge", 0), 2.0)
            q["steps"] = 2
            q["smooth"] = True
            m.pieces.append(q)
            _wear(m, q, key, UV_FIT)
    added += [p for p, _ in looks]

    _deps(m, [("Dash", "remove", ["Gauges", "Sport Gauges", "Stereo", "Custom Stereo"]),
             ("Gauges", "attach", ["Dash"]), ("Sport Gauges", "attach", ["Dash"]),
             ("Stereo", "attach", ["Dash"]), ("Custom Stereo", "attach", ["Dash"]),
             ("Carpet", "remove", ["Seats", "Bucket Seats", "Plush Carpet"]), ("Plush Carpet", "remove", ["Seats", "Bucket Seats"]),
             ("Seats", "remove", list(COVERS))] + [(cv, "attach", ["Seats"]) for cv in COVERS] + _over_deps())
    for dp, _ in door_parts:
        _deps(m, [(dp, "remove", ["Door Panels"]), ("Door Panels", "attach", [dp])])
    return added


def _bolts(m, parts, pts):
    """Bolt spots of inside parts, read by kit.bolts_for (car-space points, snapped onto the part later)."""
    if not hasattr(m, "cabin_bolts"):
        m.cabin_bolts = {}
    for p in parts:
        m.cabin_bolts[p] = [tuple(b) for b in pts]


def _over_deps():
    """The upgrades that go over a stock part: they need it on, and it waits for them to come off."""
    out = []
    for stock, up in OVER:
        out.append((up, "attach", [stock]))
        if stock != "Carpet":   # the carpet's list is written with the seats
            out.append((stock, "remove", [up]))
    return out


def _deps(m, deps):
    """(part, "attach" | "remove", [names]) read by kit.add_rules (names that aren't on the car are dropped)."""
    if not hasattr(m, "cabin_deps"):
        m.cabin_deps = []
    m.cabin_deps += deps


def mark(m):
    """Every piece of an inside part shows on the INTERIOR tab."""
    for p in m.pieces:
        if part_of(p) in INSIDE:
            p["interior"] = True


def _box(m, names):
    lo, hi = [1e9] * 3, [-1e9] * 3
    from parts import piece_box
    for p in m.pieces:
        if p["name"] in names or part_of(p) in names:
            a, b = piece_box(p)
            lo = [min(x, y) for x, y in zip(lo, a)]
            hi = [max(x, y) for x, y in zip(hi, b)]
    return lo, hi


def add_semi(m):
    """The semis' INTERIOR tab set (called from rig_upgrades.semi_interior): the dash's gauges become their own part,
    a stereo and CB radio, a floor carpet, a headliner, door panels, the upgrades and the seat covers, measured from
    the cab's own pieces (Dash Panel, seats, Roof, doors). Bolt counts are the rigs' (rig.json labour)."""
    if not has(m, "Dash Panel") or not has(m, "Left Seat"):
        return []
    rk = dict(region=BODY)
    dlo, dhi = _box(m, ["Dash Panel"])
    xa, y_belt, cz = dhi[0] + 4, dhi[1] - 2, dhi[2] + 6
    x_face = dlo[0]
    seat = piece(m, "Left Seat")
    y_floor = seat["pos"][1] - 18
    xc = seat["pos"][0] - 34
    zd = piece(m, "Steering Wheel")["pos"][2] if has(m, "Steering Wheel") else 28
    added = []
    # ---- Gauges: the dash's dials, now their own part with faces; Sport Gauges: chrome rings and white faces
    dials = [p for p in m.pieces if p["name"].startswith("Gauge ") and part_of(p) == "Dash"]
    for p in dials:
        p["part"] = "Gauges"
        p["size"] = [max(1.0, v) for v in p["size"]]
        p["size"][0] = p["size"][2] = 5.6
        _wear(m, p, "gauge", UV_FRONT)
    for p in list(dials):
        x, y, z = p["pos"]
        m.add("Sport " + p["name"] + " Ring", "Round", (x + 0.3, y, z), (6.8, 1.0, 6.8), CHROME, rot=(0, 0, 90),
              part="Sport Gauges", **rk)
        q = m.add("Sport " + p["name"], "Round", (x - 0.2, y, z), (5.6, 1.0, 5.6), BLACK, rot=(0, 0, 90), part="Sport Gauges",
                  **rk)
        _wear(m, q, "gauge_white", UV_FRONT)
    if dials:
        x, y, _ = dials[0]["pos"]
        m.add("Sport Gauge Pod", "Box", (x + 2.5, y_belt + 5.5, zd - 4), (6, 7, 16), BLACK, edge=1.2, steps=2, smooth=True,
              part="Sport Gauges", **rk)
        for i, dz in enumerate((-4.5, 0.0, 4.5)):
            q = m.add(f"Sport Pod Gauge {i + 1}", "Round", (x - 0.7, y_belt + 5.5, zd - 4 + dz), (4.2, 1.0, 4.2), BLACK,
                      rot=(0, 0, 90), part="Sport Gauges", **rk)
            _wear(m, q, "gauge_white", UV_FRONT)
        _bolts(m, ["Gauges", "Sport Gauges"], [(x - 0.5, y, zd)])
        added += ["Gauges", "Sport Gauges"]
    # ---- Stereo + CB radio: in the dash middle and hung under it
    sy = y_belt - 7
    p = m.span("Radio", "Box", x_face - 1.0, x_face + 2.0, sy - 2.8, sy + 2.8, -7.5, 7.5, color=BLACK, part="Stereo", **rk)
    _wear(m, p, "radio", UV_FRONT)
    m.span("CB Radio", "Box", x_face - 1.0, x_face + 7.0, y_belt - 17, y_belt - 13, -7, 7, color=(0.15, 0.15, 0.16), edge=0.6,
           part="Stereo", **rk)
    m.add("CB Mic", "Box", (x_face - 1.6, y_belt - 15, 9.5), (2.0, 4.0, 3.0), BLACK, edge=0.8, smooth=True, part="Stereo", **rk)
    p = m.span("Head Unit", "Box", x_face - 1.3, x_face + 2.0, sy - 3.0, sy + 3.0, -8.0, 8.0, color=BLACK, part="Custom Stereo",
               **rk)
    _wear(m, p, "head_unit", UV_FRONT)
    m.span("Custom CB Radio", "Box", x_face - 1.0, x_face + 7.0, y_belt - 17.5, y_belt - 12.5, -8, 8, color=CHROME, edge=0.6,
           part="Custom Stereo", **rk)
    _bolts(m, ["Stereo"], [(x_face - 1.0, sy, 0.0)])
    _bolts(m, ["Custom Stereo"], [(x_face - 1.3, sy, 0.0)])
    added += ["Stereo", "Custom Stereo"]
    # ---- Carpet: the cab floor (to the back of the sleeper if there is one)
    x_back = _box(m, ["Sleeper Box"])[0][0] + 4 if has(m, "Sleeper Box") else xc + 2
    for part, key, lift in (("Carpet", "carpet_wide", 0.0), ("Plush Carpet", "plush_wide", 1.15)):
        pre = "Plush " if part != "Carpet" else ""   # plush lies on top of the stock carpet
        p = m.span(pre + "Carpet Floor", "Box", x_back, x_face - 1, y_floor + 0.2 + lift, y_floor + 1.3 + lift, -(cz - 5), cz - 5,
                   color=(1, 1, 1), part=part, **rk)
        _wear(m, p, key, UV_TOP)
    added += ["Carpet", "Plush Carpet"]
    # ---- Headliner: under the cab roof
    if has(m, "Roof"):
        rlo, rhi = _box(m, ["Roof"])
        for part, key in (("Headliner", "headliner"), ("Suede Headliner", "suede")):
            pre = "Suede " if part != "Headliner" else ""
            dn = 1.25 if pre else 0.0   # suede: just under the stock headliner
            p = m.span(pre + "Headliner Panel", "Box", rlo[0] + 3, rhi[0] - 8, rlo[1] - 1.4 - dn, rlo[1] - 0.2 - dn,
                       -(cz - 7), cz - 7, color=(1, 1, 1), edge=0.4, part=part, **rk)
            _wear(m, p, key, UV_TOP)
        added += ["Headliner", "Suede Headliner"]
    # ---- Door panels on the inside of both doors
    doors = [d for d in ("Left Door", "Right Door") if _pieces_of(m, d)]
    pts = []
    for dp in doors:
        sgn = 1 if dp.startswith("Left") else -1
        lo, hi = _box(m, _pieces_of(m, dp))
        x0, x1 = lo[0] + 3, hi[0] - 3
        y0, y1 = y_floor + 4, y_belt - 2
        z = sgn * (cz - 4.8)
        for part, key, arm, inn, grow in (("Door Panels", "door_card", TONE, 0.0, 0.0),
                                          ("Custom Door Panels", "tuck_roll_panel", CHROME, 1.15, 0.6)):
            pre = "Custom " if part != "Door Panels" else ""   # the custom panel sits over the stock one
            p = m.add(f"{dp.split()[0]} {pre}Door Panel", "Box", ((x0 + x1) / 2, (y0 + y1) / 2, z - sgn * inn),
                      (x1 - x0, y1 - y0, 1.2 - inn * 0.17), (1, 1, 1), edge=0.5, part=part, **rk)
            _wear(m, p, key, UV_SIDE)
            ya = y0 + (y1 - y0) * 0.55
            m.add(f"{dp.split()[0]} {pre}Door Arm Rest", "Box", (x0 + (x1 - x0) * 0.6, ya, z - sgn * (2.0 + inn)),
                  ((x1 - x0) * 0.5 + grow, 3.0 + grow, 3.2 + grow), arm, edge=1.2, steps=1, smooth=True, part=part, **rk)
        pts.append((x0 + 4, y0 + (y1 - y0) * 0.55, z - sgn * 0.6))
    if pts:
        _bolts(m, ["Door Panels"], pts)
        _bolts(m, ["Custom Door Panels"], [(x, y, z - (1 if z > 0 else -1) * 1.15) for x, y, z in pts])
        added += ["Door Panels", "Custom Door Panels"]
    # ---- Seat covers on the stock seats
    for part, key in (("Sheepskin Seat Covers", "sheepskin"), ("Tuck & Roll Seat Covers", "tuck_roll_seat"),
                      ("Saddle Blanket Seat Covers", "saddle_blanket")):
        for sp in [p for p in m.pieces if part_of(p) == "Seats" and p["shape"] == "Box" and p["size"][1] >= 6 and
                   "Base" not in p["name"]]:
            q = {k: (list(v) if isinstance(v, list) else v) for k, v in sp.items()}
            q["name"] = f"{sp['name']} {part.split()[0]} Cover"
            q["size"] = [v + 1.0 for v in sp["size"]]
            q["part"] = part
            q.pop("node", None)
            m.pieces.append(q)
            _wear(m, q, key, UV_FIT)
        added.append(part)
    _deps(m, [("Dash", "remove", ["Gauges", "Sport Gauges", "Stereo", "Custom Stereo"]),
              ("Gauges", "attach", ["Dash"]), ("Sport Gauges", "attach", ["Dash"]),
              ("Stereo", "attach", ["Dash"]), ("Custom Stereo", "attach", ["Dash"]),
              ("Carpet", "remove", ["Seats", "Air-Ride Seats", "Plush Carpet"]), ("Plush Carpet", "remove", ["Seats", "Air-Ride Seats"]),
              ("Seats", "remove", list(COVERS))] + [(cv, "attach", ["Seats"]) for cv in COVERS] + _over_deps())
    for dp in doors:
        _deps(m, [(dp, "remove", ["Door Panels"]), ("Door Panels", "attach", [dp])])
    return added
