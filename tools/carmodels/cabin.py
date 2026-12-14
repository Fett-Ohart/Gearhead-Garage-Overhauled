"""INTERIOR tab parts for the code-made vehicles (Fett's pick B5, 2026-12-13): the same set as the official cars'
kits (tools/parts/interior.py), as Model Creator pieces, measured from the car's own pieces by ray casts (windshield
foot, roof underside, door inner faces, seats). Stock: Dash, Gauges, Stereo, Carpet, Headliner, Door Panels;
upgrades: Sport Gauges, Custom Stereo, Plush Carpet, Suede Headliner, Custom Door Panels and three seat covers
(Sheepskin, Tuck & Roll, Saddle Blanket). Every piece of these parts, the seats, the steering wheel and the fuzzy
dice are marked "interior", so MAKE CAR writes car.json "interior" and the Workshop shows them on the INTERIOR tab.

Model space: +x front, y up; the driver sits where the Steering Wheel is (-z: the car's left as the game shows it). Called from kit.add_kit before the rules.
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
    # round two: mats, chain wheel, toppers, aluminum trim (2000s cars), subwoofer
    sub = None
    lid = next((n for n in ("Trunk Lid",) if _pieces_of(m, n)), None)
    solid = _solid(m)
    if lid:
        llo, lhi = _box(m, _pieces_of(m, lid))
        xm = (llo[0] + lhi[0]) / 2
        t = _ray(m, [n for n in solid if part_of(piece(m, n)) != lid], (xm, llo[1] - 1.0, 0), (0, -1, 0))
        if t is not None:
            yf = llo[1] - 1.0 - t
            sub = (xm, yf, min(26.0, (lhi[2] - llo[2]) * 0.55), llo[1] - yf - 2.0, False, lid)
    elif g["kind"] in ("suv", "van") or _pieces_of(m, "Liftgate") or _pieces_of(m, "Back Door"):   # the cargo area
        sub = (x_cab - 38, floor + 0.7, min(26.0, hw * 1.1), 10.0, True, None)
    added += _extras(m, dict(zd=zd, x_face=x_face, top=top, drop=drop, seat_front=x_cab + seat["size"][0] / 2,
                             floor_top=floor + 0.7, hw=hw, tunnel=7.8, glass=["Windshield"] + (["Roof"] if roof else []),
                             hang=g.get("dice"), trim=("Aluminum Dash Trim", "brushed_alu"), sub=sub), rk)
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
    more = getattr(m, "cabin_inside", set())
    for p in m.pieces:
        if part_of(p) in INSIDE or part_of(p) in more:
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
    the cab's own pieces (Dash Panel, seats, Roof, doors). Bolt counts are the rigs' (rig.json labor)."""
    if not has(m, "Dash Panel") or not has(m, "Left Seat"):
        return []
    rk = dict(region=BODY)
    dlo, dhi = _box(m, ["Dash Panel"])
    xa, y_belt, cz = dhi[0] + 4, dhi[1] - 2, dhi[2] + 6
    x_face = dlo[0]
    seat = piece(m, "Left Seat")
    y_floor = seat["pos"][1] - 18
    xc = seat["pos"][0] - 34
    zd = piece(m, "Steering Wheel")["pos"][2] if has(m, "Steering Wheel") else -28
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
        m.add("Sport Gauge Pod", "Box", (x + 2.5, y_belt + 5.5, zd - math.copysign(4, zd)), (6, 7, 16), BLACK, edge=1.2, steps=2, smooth=True,
              part="Sport Gauges", **rk)
        for i, dz in enumerate((-4.5, 0.0, 4.5)):
            q = m.add(f"Sport Pod Gauge {i + 1}", "Round", (x - 0.7, y_belt + 5.5, zd - math.copysign(4, zd) + dz), (4.2, 1.0, 4.2), BLACK,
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
    # round two: mats, chain wheel, toppers, woodgrain trim, a subwoofer box in the sleeper
    sub = None
    if has(m, "Sleeper Box"):
        slo, shi = _box(m, ["Sleeper Box"])
        sub = (slo[0] + 10, y_floor + 1.3, min(26.0, cz * 0.8), 10.0, True, None)
    wsn = [n for n in ("Windshield", "Left Windshield", "Right Windshield") if has(m, n)] + (["Roof"] if has(m, "Roof") else [])
    hang = None
    if wsn and has(m, "Roof"):
        rlo, _ = _box(m, ["Roof"])
        hang = (xa - 6, rlo[1] - 0.2)
    seat = piece(m, "Left Seat")
    added += _extras(m, dict(zd=zd, x_face=x_face, top=y_belt + 2, drop=14, seat_front=seat["pos"][0] + seat["size"][0] / 2,
                             floor_top=y_floor + 1.3, hw=cz - 5, tunnel=0.0, glass=wsn, hang=hang,
                             trim=("Woodgrain Dash Trim", "woodgrain"), sub=sub), dict(region=BODY))
    return added


# ---- Round two (Fett's picks 2026-12-13 5:17 PM CT): floor mats, chain steering wheel, dash toppers, dash trim, subwoofer
EXTRA_PRICES = {"Floor Mats": (5, 40), "Custom Floor Mats": (15, 90), "Chain Steering Wheel": (25, 160), "Hula Girl": (5, 35),
                "Bobblehead": (5, 35), "Pine Tree Air Freshener": (1, 6), "Woodgrain Dash Trim": (30, 180),
                "Aluminum Dash Trim": (30, 180), "Subwoofer Box": (45, 280)}
PRICES.update(EXTRA_PRICES)
STOCK.append("Floor Mats")
CUSTOM |= set(EXTRA_PRICES) - {"Floor Mats"}
SWAPS.append(("Steering Wheel", ["Chain Steering Wheel"]))
INSIDE |= set(EXTRA_PRICES) - {"Subwoofer Box"}   # a subwoofer in the trunk stays on the Body tab (cabin_inside adds one inside)
SKIN, PINK, GRASS = (0.80, 0.56, 0.38), (0.95, 0.40, 0.62), (0.30, 0.55, 0.16)


def _tube(m, name, pts, thick, color, **kw):
    lo = [min(q[i] for q in pts) for i in range(3)]
    hi = [max(q[i] for q in pts) for i in range(3)]
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    path = [[round(q[i] - c[i], 2) for i in range(3)] for q in pts]
    size = [max(0.25, hi[i] - lo[i] + thick) for i in range(3)]
    return m.add(name, "Tube", c, size, color, path=path, thick=round(thick, 2), smooth=True, **kw)


def _solid(m):
    return [p["name"] for p in m.pieces if p["shape"] not in ("Tube",) and part_of(p) not in INSIDE]


def _chain_wheel(m, rk):
    """A welded chain steering wheel over the stock wheel's spot: chain links round the rim, chrome spokes, a hub."""
    from parts import rotation
    sw = piece(m, "Steering Wheel")
    R = rotation(sw["rot"])
    col = lambda k: [R[i][k] for i in range(3)]
    u, v, n = col(0), col(1), col(2)       # the wheel's face plane (u, v) and its axle n
    c = sw["pos"]
    rad = sw["size"][0] / 2 - 1.6
    N = 18
    s = 2 * math.pi * rad / N
    P = lambda a, r, off=0.0: [c[i] + r * (math.cos(a) * u[i] + math.sin(a) * v[i]) + off * n[i] for i in range(3)]
    for k in range(N):
        a = 2 * math.pi * k / N
        pts = []
        for j in range(7):   # a link: a small closed oval along the rim, alternately flat and on edge
            b = 2 * math.pi * j / 6
            along, across = 0.62 * s * math.cos(b), 0.32 * s * math.sin(b)
            aa = a + along / rad
            pts.append(P(aa, rad, across) if k % 2 == 0 else P(aa, rad + across))
        _tube(m, f"Chain Link {k + 1}", pts, 0.55, CHROME, part="Chain Steering Wheel", **rk)
    for k, a in enumerate((math.pi / 2, math.pi / 2 + 2.1, math.pi / 2 - 2.1)):
        _tube(m, f"Chain Wheel Spoke {k + 1}", [P(a, 1.5), P(a, rad - 0.6)], 1.0, CHROME, part="Chain Steering Wheel", **rk)
    m.add("Chain Wheel Hub", "Wheel", c, (6.0, 6.0, 2.6), BLACK, rot=sw["rot"], part="Chain Steering Wheel", **rk)
    return [tuple(P(a, 2.0, 0.6)) for a in (0.0, 2.1, 4.2)]


def _hula(m, x, y, z, h, rk):
    add = lambda name, shape, pos, size, *a, **kw: m.add(name, shape, pos, tuple(max(0.3, v) for v in size), *a, **kw)
    k = h / 6.0
    add("Hula Girl Base", "Round", (x, y + 0.3 * k, z), (3.4 * k, 0.9 * k, 3.4 * k), BLACK, part="Hula Girl", **rk)
    add("Hula Girl Skirt", "Round", (x, y + 1.7 * k, z), (2.6 * k, 2.0 * k, 2.6 * k), GRASS, part="Hula Girl", **rk)
    add("Hula Girl Body", "Round", (x, y + 3.3 * k, z), (1.1 * k, 1.5 * k, 1.1 * k), SKIN, part="Hula Girl", **rk)
    add("Hula Girl Lei", "Round", (x, y + 3.9 * k, z), (1.6 * k, 0.45 * k, 1.6 * k), PINK, part="Hula Girl", **rk)
    add("Hula Girl Head", "Ball", (x, y + 4.75 * k, z), (1.25 * k, 1.25 * k, 1.25 * k), SKIN, part="Hula Girl", **rk)
    add("Hula Girl Hair", "Ball", (x + 0.22 * k, y + 4.9 * k, z), (1.2 * k, 1.2 * k, 1.2 * k), BLACK, part="Hula Girl", **rk)
    for sz in (-1, 1):
        _tube(m, f"Hula Girl Arm {'LR'[sz < 0]}", [(x, y + 3.75 * k, z + 0.45 * sz * k), (x - 0.2 * k, y + 4.9 * k, z + 1.3 * sz * k)],
              0.32 * k, SKIN, part="Hula Girl", **rk)


def _bobble(m, x, y, z, h, rk):
    add = lambda name, shape, pos, size, *a, **kw: m.add(name, shape, pos, tuple(max(0.3, v) for v in size), *a, **kw)
    k = h / 6.0
    yh = y + 4.4 * k
    add("Bobblehead Base", "Round", (x, y + 0.3 * k, z), (2.8 * k, 0.8 * k, 2.8 * k), BLACK, part="Bobblehead", **rk)
    add("Bobblehead Body", "Round", (x, y + 1.7 * k, z), (1.5 * k, 2.2 * k, 1.5 * k), (0.75, 0.10, 0.09), part="Bobblehead", **rk)
    add("Bobblehead Spring", "Round", (x, y + 3.1 * k, z), (0.36 * k, 0.6 * k, 0.36 * k), (0.7, 0.7, 0.72), part="Bobblehead", **rk)
    add("Bobblehead Head", "Ball", (x, yh, z), (2.6 * k, 2.6 * k, 2.6 * k), SKIN, part="Bobblehead", **rk)
    add("Bobblehead Cap", "Round", (x, yh + 0.9 * k, z), (2.5 * k, 0.75 * k, 2.5 * k), (0.10, 0.22, 0.60), part="Bobblehead", **rk)
    add("Bobblehead Visor", "Box", (x - 1.3 * k, yh + 0.65 * k, z), (1.4 * k, 0.25 * k, 1.6 * k), (0.10, 0.22, 0.60),
          part="Bobblehead", **rk)
    for sz in (-1, 1):   # eyes, looking back at the driver (-x)
        add(f"Bobblehead Eye {'LR'[sz < 0]}", "Ball", (x - 1.2 * k, yh + 0.15 * k, z + 0.42 * sz * k), (0.32 * k,) * 3, BLACK,
              part="Bobblehead", **rk)


def _pine(m, x, y_hang, z, rk):
    """A cardboard pine tree on a string from the roof just behind the windshield, flat side to the driver."""
    green = (0.10, 0.48, 0.20)
    m.add("Pine Tree String", "Box", (x, y_hang - 2.2, z), (0.3, 4.4, 0.3), (0.92, 0.92, 0.88), part="Pine Tree Air Freshener", **rk)
    yt = y_hang - 4.4
    for i, (w, hh) in enumerate(((1.6, 1.4), (2.6, 1.5), (3.4, 1.6))):
        yt -= hh * 0.85
        m.add(f"Pine Tree Tier {i + 1}", "Box", (x, yt, z), (0.3, hh, w), green, part="Pine Tree Air Freshener", **rk)
    m.add("Pine Tree Trunk", "Box", (x, yt - 1.2, z), (0.3, 0.9, 0.5), green, part="Pine Tree Air Freshener", **rk)
    return [(x, y_hang - 1.0, z), (x, yt, z)]


def _extras(m, k, rk):
    """The second round of inside parts, from the cabin measurements k (see add / add_semi)."""
    added, deps = [], []
    zd, zp = k["zd"], -k["zd"]
    x_face, top, drop = k["x_face"], k["top"], k["drop"]
    # ---- Floor Mats in the two front foot wells, on the carpet; Custom Floor Mats (checkered) over them
    xa, xb = k["seat_front"] + 1.0, min(x_face + 4.0, k["seat_front"] + 23.0)
    if xb - xa > 6:
        pts = []
        for zz in (zd, zp):
            zm = (1 if zz > 0 else -1) * max(abs(zz), k.get("tunnel", 7.0) + 8.0)
            w = min(7.0, k["hw"] * 0.3)
            y = k["floor_top"]
            p = m.span(f"{'LR'[zz < 0]} Floor Mat", "Box", xa, xb, y + 0.02, y + 0.62, zm - w, zm + w, color=(1, 1, 1), edge=0.4,
                       part="Floor Mats", **rk)
            _wear(m, p, "rubber_mat", UV_TOP)
            p = m.span(f"{'LR'[zz < 0]} Custom Floor Mat", "Box", xa - 0.3, xb + 0.3, y + 0.63, y + 0.93, zm - w - 0.3, zm + w + 0.3,
                       color=(1, 1, 1), edge=0.3, part="Custom Floor Mats", **rk)
            _wear(m, p, "checker_mat", UV_TOP)
            pts.append(((xa + xb) / 2, y + 0.62, zm))
        _bolts(m, ["Floor Mats"], pts)
        _bolts(m, ["Custom Floor Mats"], [(x, y + 0.31, z) for x, y, z in pts])
        added += ["Floor Mats", "Custom Floor Mats"]
        deps += [("Floor Mats", "attach", ["Carpet"]), ("Floor Mats", "remove", ["Custom Floor Mats"]),
                 ("Custom Floor Mats", "attach", ["Floor Mats"]), ("Carpet", "remove", ["Floor Mats", "Custom Floor Mats"])]
    # ---- Chain Steering Wheel (swaps with the stock wheel)
    if has(m, "Steering Wheel"):
        _bolts(m, ["Chain Steering Wheel"], _chain_wheel(m, rk))
        added.append("Chain Steering Wheel")
    # ---- Hula Girl and Bobblehead on the dash top (room up to the windshield), Pine Tree from the roof
    xt = x_face + 4.0
    for name, zz, fn in (("Hula Girl", zp * 0.35, _hula), ("Bobblehead", zp * 1.05, _bobble)):
        t = _ray(m, k["glass"], (xt, top + 0.2, zz), (0, 1, 0))
        h = min(7.0, (t if t is not None else 12.0) - 1.0)
        if h < 3.5:
            continue
        fn(m, xt, top, zz, h, rk)
        _bolts(m, [name], [(xt - 1.0, top, zz), (xt + 1.0, top, zz)])
        added.append(name)
        deps += [(name, "attach", ["Dash"]), ("Dash", "remove", [name])]
    if k.get("hang"):
        hx, hy = k["hang"]
        _bolts(m, ["Pine Tree Air Freshener"], _pine(m, hx, hy, zp * 0.15 + (2.5 if zp > 0 else -2.5), rk))
        added.append("Pine Tree Air Freshener")
    # ---- Dash trim: a band across the dash face, round the gauges and the radio (over the dash)
    trim, key = k["trim"]
    ya, yb = top - 4.6, top - 2.6   # on the flat of the dash face, under its rounded top edge
    cuts = sorted([(zd - 11.6, zd + 11.6), (-8.8, 8.8)])
    segs, z = [], -k["hw"] + 2.0
    for a, b in cuts + [(k["hw"] - 2.0, k["hw"] - 2.0)]:
        if a - z > 2.5:
            segs.append((z, min(a, k["hw"] - 2.0)))
        z = max(z, b)
    for i, (za, zb) in enumerate(segs):
        p = m.span(f"{trim} {i + 1}", "Box", x_face - 0.6, x_face + 0.2, ya, yb, za, zb, color=(1, 1, 1), edge=0.3, part=trim, **rk)
        _wear(m, p, key, UV_FRONT)
    if segs:
        _bolts(m, [trim], [(x_face - 0.6, (ya + yb) / 2, (za + zb) / 2) for za, zb in segs][:4])
        added.append(trim)
        deps += [(trim, "attach", ["Dash"]), ("Dash", "remove", [trim])]
    # ---- Subwoofer Box: in the trunk, or in the cargo area behind the seats (then on the INTERIOR tab)
    sp = k.get("sub")
    if sp:
        xm, yf, zw, room, inside, lid = sp
        hy, hx = min(9.0, room), 12.0
        if hy >= 5.0:
            p = m.span("Subwoofer Box", "Box", xm - hx / 2, xm + hx / 2, yf + 0.02, yf + hy, -zw / 2, zw / 2, color=(1, 1, 1), edge=0.8,
                       part="Subwoofer Box", **rk)
            _wear(m, p, "carpet", UV_FIT)
            rw = min(hy * 0.76, zw * 0.4)
            for i, zz in enumerate((-zw / 4, zw / 4)):
                m.add(f"Subwoofer Cone {i + 1}", "Round", (xm - hx / 2 - 0.3, yf + hy / 2, zz), (rw, 1.0, rw), BLACK, rot=(0, 0, 90),
                      part="Subwoofer Box", **rk)
                m.add(f"Subwoofer Ring {i + 1}", "Round", (xm - hx / 2 - 0.1, yf + hy / 2, zz), (rw + 1.2, 0.6, rw + 1.2), CHROME,
                      rot=(0, 0, 90), part="Subwoofer Box", **rk)
            _bolts(m, ["Subwoofer Box"], [(xm - hx / 2 + 1, yf, -zw / 2 + 1), (xm + hx / 2 - 1, yf, zw / 2 - 1)])
            added.append("Subwoofer Box")
            if lid:
                deps.append(("Subwoofer Box", "remove", [lid]))
            if inside:
                m.cabin_inside = getattr(m, "cabin_inside", set()) | {"Subwoofer Box"}
    _deps(m, deps)
    return added
