"""INTERIOR tab for the open vehicles (Fett 2026-12-13: "everything that would make sense to have an interior should
get one"): side-by-sides (ATV type) and dune buggies. No carpet or headliner on an open machine; instead the set an
off-roader really gets:

stock     Gauges (the dash dial on a side-by-side, a pod on the column on a buggy), Floor Mats (ribbed rubber)
upgrades  Sport Gauges (swap), two seat covers (side-by-sides: Camo, Saddle Blanket; buggies: Tuck & Roll, Sheepskin;
          they swap with each other), Racing Harness (red four-point belts), Sound Bar (side-by-sides, on the cage)

The seats, steering wheel and dash are marked "interior" too, so MAKE CAR writes car.json "interior" and the Workshop
shows them on the INTERIOR tab. Every new part is measured from the machine's own pieces (seats, dash, floor, cage).
Model space: +x front, y up; the game shows builder +z on the RIGHT, so the driver sits on -z. Few pieces: these models sit close to 400."""
from parts import part_of, tris_of, surface_y, surface_x
from cabin import _wear, UV_FIT, UV_FRONT, UV_TOP
from offroadkit import BLACK, CHROME, GRILLE, BODY

STRAP = (0.72, 0.10, 0.08)
COVERS = {"sxs": [("Camo Seat Covers", "camo"), ("Saddle Blanket Seat Covers", "saddle_blanket")],
          "buggy": [("Tuck & Roll Seat Covers", "tuck_roll_seat"), ("Sheepskin Seat Covers", "sheepskin")]}
PRICES = {"Gauges": (8, 60), "Sport Gauges": (30, 180), "Floor Mats": (5, 35), "Camo Seat Covers": (15, 90),
          "Saddle Blanket Seat Covers": (15, 90), "Tuck & Roll Seat Covers": (30, 170), "Sheepskin Seat Covers": (20, 120),
          "Racing Harness": (25, 150), "Sound Bar": (40, 240)}
BOLTS = {"Gauges": 2, "Sport Gauges": 3, "Floor Mats": 2, "Camo Seat Covers": 2, "Saddle Blanket Seat Covers": 2,
         "Tuck & Roll Seat Covers": 2, "Sheepskin Seat Covers": 2, "Racing Harness": 4, "Sound Bar": 2}
SEATS = ("Bench Seat", "Seat Backs", "Seats", "Racing Seats", "Bucket Seats")
INSIDE = set(PRICES) | set(SEATS) | {"Dash", "Steering Wheel"}


def _names(m, test):
    return [p["name"] for p in m.pieces if test(p)]


def _bounds(m, names):
    A = tris_of(m, names).reshape(-1, 3)
    return A.min(0), A.max(0), A


def _cover(m, p, part, key):
    """A cover over one seat piece: the same shape, a little bigger all round."""
    q = {k: (list(v) if isinstance(v, list) else v) for k, v in p.items()}
    q["name"] = f"{p['name']} {part.split()[0]} Cover"
    q["part"] = part
    q.pop("interior", None)
    if p["shape"] == "Shell":
        secs = [list(s) for s in p["sections"]]
        for s in secs:
            s[1] -= 0.3
            s[2] += 0.9
            s[3] += 0.9
            s[4] += 0.9
        lo = min(range(len(secs)), key=lambda i: secs[i][0])
        hi = max(range(len(secs)), key=lambda i: secs[i][0])
        secs[lo][0] -= 0.9
        secs[hi][0] += 0.9
        q["sections"] = secs
        q["size"] = [v + 1.8 for v in p["size"]]
    else:
        q["size"] = [v + 1.0 for v in p["size"]]
    m.pieces.append(q)
    _wear(m, q, key, UV_FIT)


def add(m, kind):
    """Adds the open-vehicle interior; returns dict(ups, swaps, deps, prices, bolts) for the machine's add_rules."""
    ups, swaps, deps = [], [], []
    rk = dict(region=BODY)
    seat_parts = ("Bench Seat", "Seat Backs") if kind == "sxs" else ("Seats",)
    seat_pcs = [p for p in m.pieces if part_of(p) in seat_parts and p["shape"] == "Shell"]
    backs = [p for p in seat_pcs if "Back" in p["name"]]
    cushions = [p for p in seat_pcs if p not in backs]
    # ---- Gauges
    if kind == "sxs":
        face = next(p for p in m.pieces if p["name"] == "Gauge Face")
        face["part"] = "Gauges"
        face["name"] = "Dash Dial"   # (bikestyle gives "Gauge" pieces its painted dial finish; this one has a picture)
        face["size"] = [0.6, 5.6, 7.0]
        _wear(m, face, "gauge", UV_FRONT)
        x, y, z = face["pos"]
        m.add("Sport Instrument Pod", "Box", (x - 1.4, y + 0.6, z), (2.2, 7.0, 15.0), BLACK, edge=1.0, smooth=True,
              part="Sport Gauges", **rk)
        for i, dz in enumerate((-3.6, 3.6)):
            q = m.add(f"Sport Dial {i + 1}", "Round", (x - 2.7, y + 0.6, z + dz), (6.0, 0.6, 6.0), BLACK,
                      rot=(0, 0, 90), part="Sport Gauges", **rk)
            _wear(m, q, "gauge_white", UV_FRONT)
        deps += [("Dash", "remove", ["Gauges", "Sport Gauges"]), ("Gauges", "attach", ["Dash"]),
                 ("Sport Gauges", "attach", ["Dash"])]
    else:
        wx, wy = m.wheel_xy
        z = getattr(m, "wheel_z", 15.0)  # in front of the steering wheel
        q = m.add("Instrument Pod", "Box", (wx + 7.5, wy + 2, z), (5.0, 6.0, 8.0), BLACK, edge=1.4, smooth=True, part="Gauges", **rk)
        q = m.add("Pod Dial", "Round", (wx + 4.9, wy + 2, z), (5.2, 0.6, 5.2), BLACK, rot=(0, 0, 90), part="Gauges", **rk)
        _wear(m, q, "gauge", UV_FRONT)
        m.add("Sport Instrument Pod", "Box", (wx + 7.5, wy + 2.5, z), (5.0, 6.5, 14.0), CHROME, edge=1.4, smooth=True,
              part="Sport Gauges", finish=5, **rk)
        for i, dz in enumerate((-3.4, 3.4)):
            q = m.add(f"Sport Dial {i + 1}", "Round", (wx + 4.9, wy + 2.5, z + dz), (5.4, 0.6, 5.4), BLACK,
                      rot=(0, 0, 90), part="Sport Gauges", **rk)
            _wear(m, q, "gauge_white", UV_FRONT)
        deps += [("Steering Column", "remove", ["Gauges", "Sport Gauges"]), ("Gauges", "attach", ["Steering Column"]),
                 ("Sport Gauges", "attach", ["Steering Column"])]
    ups.append("Sport Gauges")
    swaps.append(("Gauges", ["Sport Gauges"]))
    # ---- Floor Mats: in each footwell, between the seat front and the dash / pedals
    clo, chi, _ = _bounds(m, [p["name"] for p in cushions])
    x0 = chi[0] + 3
    if kind == "sxs":
        x1 = m.cage[5] - 13   # hx1: the back of the hood; the dash hangs 12 behind it
    else:
        x1 = m.wheel_xy[0] + 12
    solid = _names(m, lambda p: p["shape"] not in ("Tube", "Wheel") and part_of(p) not in INSIDE and
                   "Tire" not in (part_of(p) or ""))
    for sgn, side in ((1, "Left"), (-1, "Right")):
        zc = sgn * 16
        y = surface_y(m, solid, (x0 + x1) / 2, zc, y_from=clo[1] + 2)
        if y is None:
            y = clo[1] - 6
        q = m.span(f"{side} Floor Mat", "Box", x0, x1, y + 0.05, y + 0.85, zc - 9, zc + 9, color=(1, 1, 1), part="Floor Mats", **rk) \
            if hasattr(m, "span") else m.add(f"{side} Floor Mat", "Box", ((x0 + x1) / 2, y + 0.45, zc), (x1 - x0, 0.8, 18), (1, 1, 1),
                                             part="Floor Mats", **rk)
        _wear(m, q, "rubber_mat", UV_TOP)
    if kind == "buggy":
        deps += [("Body Tub", "remove", ["Floor Mats"]), ("Floor Panels", "remove", ["Floor Mats"])]
    # ---- Seat covers (swap with each other)
    names = []
    for part, key in COVERS[kind]:
        for p in cushions + backs:
            _cover(m, p, part, key)
        names.append(part)
    ups += names
    swaps.append((names[0], names[1:]))
    for sp in seat_parts:
        deps.append((sp, "remove", names))
    deps += [(c, "attach", [seat_parts[0]]) for c in names]
    # ---- Racing Harness: two red straps per seat, over the seat back down to the lap
    bar = next((p for p in m.pieces if p["name"] in ("Cage Shoulder Bar", "Main Hoop Bar")), None)
    for sgn, side in ((1, "Left"), (-1, "Right")):
        bk = [p["name"] for p in backs if (p["pos"][2] > 0) == (sgn > 0)] or [p["name"] for p in backs]
        lo, hi, A = _bounds(m, bk)
        top = A[A[:, 1].argmax()]
        zc = (lo[2] + hi[2]) / 2
        cy_top = _bounds(m, [p["name"] for p in cushions])[1][1]
        for j, dz in enumerate((-3.2, 3.2)):
            z = zc + dz
            ym = cy_top + (top[1] - cy_top) * 0.45
            xf = surface_x(m, bk, ym, z, front=True)
            xh = surface_x(m, bk, top[1] - 3, z, front=True)
            xf = xf if xf is not None else hi[0]
            xh = xh if xh is not None else top[0] + 1
            # from behind the seat back (where it bolts to the cage or the floor), over the top, down to the lap;
            # 1.7 off the seat so a seat cover fits under it
            pts = [(lo[0] - 1.5, top[1] - 7, z), (top[0] - 0.8, top[1] + 1.7, z), (xh + 1.7, top[1] - 3, z), (xf + 1.7, ym, z),
                   (xf + 7.0, cy_top + 2.0, zc + dz * 0.3)]
            m.tube(f"{side} Harness Strap {j + 1}", pts, 1.1, STRAP, region=BODY, part="Racing Harness", smooth=True,
                   keep_thick=True)   # flat webbing: bikestyle leaves it thin
    ups.append("Racing Harness")
    deps += [(sp, "remove", ["Racing Harness"]) for sp in SEATS]
    if bar is not None:
        cage = part_of(bar)
        deps += [("Racing Harness", "attach", [cage]), (cage, "remove", ["Racing Harness"])]
    else:
        deps += [("Racing Harness", "attach", [seat_parts[0], "Bucket Seats"])]
    # ---- Sound Bar (side-by-sides): under the cage's front bar
    fb = next((p for p in m.pieces if p["name"] == "Cage Front Bar"), None)
    if kind == "sxs" and fb is not None:
        x, y, _ = fb["pos"]
        W = m.cage[3]
        m.add("Sound Bar Body", "Box", (x - 1.5, y - 5.0, 0), (5.0, 5.0, min(36.0, 2 * W - 24)), BLACK, edge=1.6, smooth=True,
              part="Sound Bar", **rk)
        m.add("Sound Bar Grille", "Box", (x - 4.1, y - 5.0, 0), (0.6, 3.6, min(34.0, 2 * W - 26)), (0.10, 0.10, 0.11),
              finish=GRILLE, part="Sound Bar", **rk)
        ups.append("Sound Bar")
        deps += [("Sound Bar", "attach", ["Roll Cage"]), ("Roll Cage", "remove", ["Sound Bar"])]
    return dict(ups=ups, swaps=swaps, deps=deps, prices={k: PRICES[k] for k in PRICES}, bolts=dict(BOLTS))


def mark(m):
    """Every piece of an inside part shows on the INTERIOR tab."""
    for p in m.pieces:
        if part_of(p) in INSIDE:
            p["interior"] = True
