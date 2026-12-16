"""Under the skin (12.36): the engine bay and running gear of every code-made car, dressed to read like the Enhanced
official cars' engines instead of a few plain blocks. Every piece here joins a part the car already has (part and
bolt counts stay the same; check_car still sees the same workshop parts):

- engine: valve covers with their bolt rows on the heads, an intake (V engines: a plenum with runners down to each
  head; inline fours: a runner log along the head), the front drive (crank, water pump and alternator pulleys with
  the belt round them), oil filter and dipstick, freeze plugs on the block, exhaust manifold runners to the heads,
  radiator side tanks, cap and hoses to the engine, battery terminals and hold-down
- running gear: brake discs with a hat and a vented edge, caliper brackets and bolts, hubs, lower control arms and
  coil springs round the shocks, a catalytic converter and hangers on the exhaust
All in the car's own +x-forward space, before scale_model (finish_car runs it after the kit is added).
"""
import math

from parts import BLACK, CHROME, DARK, ENGINE, FRAME, G, GEAR, GRAY

STEEL = (0.62, 0.62, 0.64)
CAST = (0.38, 0.38, 0.40)      # cast iron / aluminum castings
BELT = (0.08, 0.08, 0.08)
HOSE = (0.10, 0.10, 0.11)
COVER = {"v8_modern": (0.12, 0.12, 0.13), "v6_modern": (0.55, 0.56, 0.58), "four_modern": (0.12, 0.12, 0.13),
         "diesel_modern": (0.20, 0.30, 0.55), "hybrid": (0.55, 0.56, 0.58)}
YELLOW = (0.95, 0.80, 0.10)


def _get(m, name):
    for p in m.pieces:
        if p["name"] == name:
            return p
    return None


def _on(p):
    if p.get("part"):
        return {"part": p["part"]}
    if p.get("node"):
        return {"node": p["node"]}
    return {"part": p["name"]}


def _add(m, name, *a, **kw):
    if any(q["name"] == name for q in m.pieces):
        return None
    p = m.add(name, *a, **kw)
    p["_dress"] = True  # part_box leaves it out (bolt spots stay on the part's own body)
    return p


def tube(m, name, pts, thick, color, region=ENGINE, **on):
    """A bent tube (hose, belt, pipe) through the car-space points pts."""
    if any(q["name"] == name for q in m.pieces):
        return None
    lo = [min(q[i] for q in pts) for i in range(3)]
    hi = [max(q[i] for q in pts) for i in range(3)]
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    path = [[round(q[i] - c[i], 3) for i in range(3)] for q in pts]
    size = [hi[i] - lo[i] + thick for i in range(3)]
    t = m.add(name, "Tube", c, [max(1.0, v) for v in size], color=color, path=path, thick=round(thick, 3), smooth=True,
              region=region, **on)
    t["size"] = [round(max(0.25, v), 3) for v in size]
    t["_dress"] = True
    return t


def _box(p):
    (x, y, z), (sx, sy, sz) = p["pos"], p["size"]
    return (x - sx / 2, y - sy / 2, z - sz / 2), (x + sx / 2, y + sy / 2, z + sz / 2)


def engine(m, d):
    blk = _get(m, "Engine Block")
    if blk is None or d is None:
        return 0
    kind = getattr(m, "engine", "") or "v8_modern"
    s = d["s"]
    (bx0, by0, bz0), (bx1, by1, bz1) = _box(blk)
    made = 0
    cov = COVER.get(kind, BLACK)
    cyl = {"v8_modern": 4, "v6_modern": 3, "diesel_modern": 4, "four_modern": 4, "hybrid": 4}.get(kind, 4)
    v_engine = kind in ("v8_modern", "v6_modern", "diesel_modern")
    # valve covers on each head, a row of hold-down bolts along each, ribs across the top
    for side, sz in (("Left", 1), ("Right", -1)):
        h = _get(m, f"{side} Cylinder Head")
        if h is None:
            continue
        on = _on(h)
        (hx0, hy0, hz0), (hx1, hy1, hz1) = _box(h)
        ln, wd = (hx1 - hx0) * 0.92, (hz1 - hz0) * 0.86
        top = hy1
        hc = (hz0 + hz1) / 2
        _add(m, f"{side} Valve Cover", "Box", ((hx0 + hx1) / 2, top + 1.6 * s, hc), (ln, 3.2 * s + 0.3, wd), color=cov,
             region=ENGINE, edge=round(1.2 * s, 2), steps=2, smooth=True, **on)
        n_b = 4 if ln > 30 else 3
        for k in range(n_b):
            x = hx0 + (hx1 - hx0) * (k + 0.5) / n_b
            for j, f in enumerate((0.12, 0.88)):
                z = hz0 + (hz1 - hz0) * f
                _add(m, f"{side} Valve Cover Bolt {k + 1}{'ab'[j]}", "Round", (x, top + 0.4, z), (1.4, 1.2, 1.4),
                     color=CHROME, region=ENGINE, **on)
        for k in range(3):
            x = hx0 + (hx1 - hx0) * (0.3 + 0.2 * k)
            _add(m, f"{side} Valve Cover Rib {k + 1}", "Box", (x, top + 3.4 * s, hc), (1.0, 0.8, wd * 0.7), color=cov,
                 region=ENGINE, **on)
        # oil filler cap on the left cover
        if sz == 1:
            _add(m, "Oil Filler Cap", "Round", (hx0 + (hx1 - hx0) * 0.75, top + 3.4 * s + 0.8, hc), (4.5 * s + 1, 1.6, 4.5 * s + 1),
                 color=YELLOW, region=ENGINE, **on)
        made += 1
        # exhaust manifold runners from the head down to the manifold log
        em = _get(m, f"{side} Exhaust Manifold")
        if em is not None:
            (ex0, ey0, ez0), (ex1, ey1, ez1) = _box(em)
            zo = ez1 if sz == 1 else ez0
            for k in range(cyl):
                x = ex0 + (ex1 - ex0) * (k + 0.5) / cyl
                tube(m, f"{side} Exhaust Runner {k + 1}", [(x, hy0 + 2 * s, hz1 if sz == 1 else hz0),
                                                           (x, (hy0 + ey1) / 2, zo + sz * 0.6), (x, ey1 - 1.0, zo - sz * 1.0)],
                     2.6 * s + 0.6, (0.42, 0.32, 0.26), **_on(em))
    # intake: V engines a plenum between the heads with runners to each; fours a log with runners on the left head
    af = _get(m, "Air Filter")
    on_i = _on(af) if af is not None else _on(blk)
    yi = by1 + 7 * s
    if v_engine:
        _add(m, "Intake Plenum", "Box", ((bx0 + bx1) / 2, yi + 4 * s, 0), ((bx1 - bx0) * 0.8, 6 * s + 0.5, 12 * s + 0.5),
             color=CAST, region=ENGINE, edge=round(1.5 * s, 2), steps=2, smooth=True, **on_i)
        for side, sz in (("Left", 1), ("Right", -1)):
            for k in range(cyl):
                x = bx0 + (bx1 - bx0) * (0.18 + 0.64 * (k + 0.5) / cyl)
                tube(m, f"{side} Intake Runner {k + 1}", [(x, yi + 4 * s, sz * 5 * s), (x, yi + 3 * s, sz * 10 * s),
                                                          (x, by1 + 4.5 * s, sz * 13 * s)], 3.2 * s + 0.5, CAST, **on_i)
        _add(m, "Throttle Body", "Round", (bx1 - 2 * s, yi + 4 * s, 0), (7 * s + 1, 4 * s + 0.5, 7 * s + 1), color=STEEL,
             region=ENGINE, rot=(0, 0, 90), **on_i)
    else:
        h = _get(m, "Left Cylinder Head")
        zc = h["pos"][2] if h else 17 * s
        _add(m, "Intake Log", "Round", ((bx0 + bx1) / 2, yi + 2 * s, zc + 10 * s), (6 * s + 0.5, (bx1 - bx0) * 0.8, 6 * s + 0.5),
             color=CAST, region=ENGINE, rot=(0, 0, 90), **on_i)
        for k in range(cyl):
            x = bx0 + (bx1 - bx0) * (0.18 + 0.64 * (k + 0.5) / cyl)
            tube(m, f"Intake Runner {k + 1}", [(x, yi + 2 * s, zc + 10 * s), (x, yi, zc + 6 * s), (x, by1 + 4 * s, zc + 2 * s)],
                 3.0 * s + 0.5, CAST, **on_i)
    # the front drive: crank, water pump and alternator pulleys, the belt round them
    xf = bx1
    crank = (xf + 1.2, by0 + 8 * s, 0.0)
    wp_p = _get(m, "Water Pump")
    alt = _get(m, "Alternator")
    pul = [("Crank Pulley", crank, 9 * s + 1, _on(blk))]
    if wp_p is not None:
        wx, wy, wz = wp_p["pos"]
        pul.append(("Water Pump Pulley", (xf + 1.2, wy + 4 * s, wz), 7 * s + 1, _on(wp_p)))
    if alt is not None:
        ax_, ay, az = alt["pos"]
        pul.append(("Alternator Pulley", (xf + 1.2, ay, az), 5 * s + 1, _on(alt)))
    for nm, (x, y, z), dia, on in pul:
        _add(m, nm, "Round", (x, y, z), (dia, 1.6, dia), color=STEEL, region=ENGINE, rot=(0, 0, 90), **on)
    if len(pul) >= 3:
        # belt: round the outside of the pulleys (a loop through their outer points)
        cx = sum(q[1][1] for q in pul) / len(pul)
        cz = sum(q[1][2] for q in pul) / len(pul)
        pts = []
        order = sorted(pul, key=lambda q: math.atan2(q[1][1] - cx, q[1][2] - cz))
        for nm, (x, y, z), dia, on in order:
            a = math.atan2(y - cx, z - cz)
            for da in (-0.6, 0.0, 0.6):
                r = dia / 2 + 0.3
                pts.append((x + 1.0, y + r * math.sin(a + da), z + r * math.cos(a + da)))
        pts.append(pts[0])
        tube(m, "Drive Belt", pts, 0.8, BELT, **_on(alt if alt is not None else blk))
    # oil filter low on the block side, dipstick with its yellow loop
    _add(m, "Oil Filter", "Round", (bx0 + (bx1 - bx0) * 0.35, by0 + 7 * s, bz1 + 3 * s), (7 * s + 1, 9 * s + 1, 7 * s + 1),
         color=(0.15, 0.25, 0.70), region=ENGINE, rot=(90, 0, 0), **_on(blk))
    tube(m, "Dipstick Tube", [(bx0 + (bx1 - bx0) * 0.2, by0 + 10 * s, bz1), (bx0 + (bx1 - bx0) * 0.2, by1 + 2 * s, bz1 + 2 * s),
                              (bx0 + (bx1 - bx0) * 0.22, by1 + 8 * s, bz1 + 1 * s)], 0.9, STEEL, **_on(blk))
    tube(m, "Dipstick Handle", [(bx0 + (bx1 - bx0) * 0.22 - 1.2, by1 + 8 * s, bz1 + 1 * s),
                                (bx0 + (bx1 - bx0) * 0.22, by1 + 9.8 * s, bz1 + 1 * s),
                                (bx0 + (bx1 - bx0) * 0.22 + 1.2, by1 + 8 * s, bz1 + 1 * s)], 0.7, YELLOW, **_on(blk))
    # freeze plugs along each block side
    for side, sz in (("Left", 1), ("Right", -1)):
        for k in range(3):
            x = bx0 + (bx1 - bx0) * (0.25 + 0.25 * k)
            _add(m, f"{side} Freeze Plug {k + 1}", "Round", (x, by0 + 14 * s, sz * (bz1 + 0.2)), (4 * s + 0.6, 0.6, 4 * s + 0.6),
                 color=STEEL, region=ENGINE, rot=(90, 0, 0), **_on(blk))
    # radiator: side tanks, cap, hoses to the engine
    rad = _get(m, "Radiator")
    if rad is not None:
        (rx0, ry0, rz0), (rx1, ry1, rz1) = _box(rad)
        on = _on(rad)
        for side, z in (("Left", rz1), ("Right", rz0)):
            _add(m, f"Radiator {side} Tank", "Box", ((rx0 + rx1) / 2, (ry0 + ry1) / 2, z - (2.5 if z > 0 else -2.5)),
                 (rx1 - rx0 + 1.2, ry1 - ry0, 5), color=BLACK, region=ENGINE, edge=0.8, steps=1, smooth=True, **on)
        _add(m, "Radiator Cap", "Round", ((rx0 + rx1) / 2, ry1 + 0.8, rz1 - 2.5), (3.4, 1.6, 3.4), color=STEEL, region=ENGINE, **on)
        # upper hose: radiator top (left tank) to the thermostat on the front of the heads; lower: right tank to the pump
        th = (bx1 - 2 * s, by1 + 3 * s, 4 * s)
        tube(m, "Upper Radiator Hose", [(rx0 - 0.5, ry1 - 4, rz1 - 2.5), ((rx0 + th[0]) / 2, ry1 - 3, (rz1 + th[2]) / 2), th],
             3.2 * s + 0.6, HOSE, **on)
        lo = (xf + 0.5, by0 + 12 * s, -6 * s)
        tube(m, "Lower Radiator Hose", [(rx0 - 0.5, ry0 + 5, rz0 + 2.5), ((rx0 + lo[0]) / 2, ry0 + 4, (rz0 + lo[2]) / 2), lo],
             3.2 * s + 0.6, HOSE, **on)
    # battery: terminals, cables, hold-down bar
    bat = _get(m, "Battery")
    if bat is not None:
        (ax0, ay0, az0), (ax1, ay1, az1) = _box(bat)
        on = _on(bat)
        for nm, z, col in (("Battery Plus Terminal", az0 + 2.5, (0.80, 0.10, 0.08)), ("Battery Minus Terminal", az1 - 2.5, BLACK)):
            _add(m, nm, "Round", (ax1 - 3, ay1 + 0.8, z), (2.6, 1.6, 2.6), color=col, region=ENGINE, **on)
        _add(m, "Battery Hold-Down", "Box", ((ax0 + ax1) / 2, ay1 + 0.4, (az0 + az1) / 2), (1.6, 0.8, az1 - az0 + 1),
             color=DARK, region=ENGINE, **on)
    return made


def running_gear(m, g):
    R, wz, tw = g["R"], g["wz"], g["tw"]
    made = 0
    for where, ax in (("Front", g["axf"]), ("Rear", g["axr"])):
        for side, sz in (("Left", 1), ("Right", -1)):
            part = f"{side} {where} Brake"
            disc = _get(m, f"{part} Disc")
            if disc is not None:
                on = _on(disc)
                x, y, z = disc["pos"]
                dia = disc["size"][0]
                _add(m, f"{part} Hat", "Round", (x, y, z + sz * 1.2), (dia * 0.45, 1.6, dia * 0.45), color=CAST, region=GEAR,
                     rot=(90, 0, 0), **on)
                _add(m, f"{part} Vent Ring", "Round", (x, y, z - sz * 1.3), (dia * 0.96, 0.9, dia * 0.96), color=DARK,
                     region=GEAR, rot=(90, 0, 0), **on)
                for k in range(5):
                    a = 2 * math.pi * k / 5
                    _add(m, f"{part} Stud {k + 1}", "Round", (x + dia * 0.12 * math.cos(a), y + dia * 0.12 * math.sin(a),
                                                               z + sz * 2.4), (1.0, 1.6, 1.0), color=CHROME, region=GEAR,
                         rot=(90, 0, 0), **on)
                made += 1
            cal = _get(m, f"{part} Caliper")
            if cal is not None:
                on = _on(cal)
                x, y, z = cal["pos"]
                _add(m, f"{part} Caliper Bracket", "Box", (x - 1.5, y - 0.5, z - sz * 2.6), (4, 10, 1.6), color=CAST,
                     region=GEAR, **on)
                for j, dy in enumerate((-2.8, 2.8)):
                    _add(m, f"{part} Caliper Bolt {j + 1}", "Round", (x - 3.2, y + dy, z - sz * 3.6), (1.4, 1.2, 1.4),
                         color=CHROME, region=GEAR, rot=(90, 0, 0), **on)
            # coil spring round the shock, lower control arm from the frame to the spindle
            shock = _get(m, f"{side} {where} Shock")
            if shock is not None:
                on = _on(shock)
                x, y, z = shock["pos"]
                h = shock["size"][1]
                r = 3.2
                pts = []
                turns, n = 5, 40
                for i in range(n + 1):
                    a = 2 * math.pi * turns * i / n
                    pts.append((x + r * math.cos(a), y - h * 0.35 + h * 0.7 * i / n, z + r * math.sin(a)))
                tube(m, f"{side} {where} Coil Spring", pts, 1.1, (0.75, 0.15, 0.10), region=GEAR, **on)
            sp = _get(m, f"{side} {where} Spindle")
            if sp is not None and not g.get("solid_axle"):   # (old cars: beam axles, rarekit.py)
                x, y, z = sp["pos"]
                zi = g["core"] - 8
                zo = abs(z) + sp["size"][1] / 2 - 3
                for k, dx in enumerate((-R * 0.35, R * 0.35)):
                    tube(m, f"{side} {where} Control Arm {k + 1}", [(x + dx, y - R * 0.45, sz * (zi - 6)),
                                                                     (x + dx * 0.3, y - R * 0.40, sz * (zi + zo) / 2),
                                                                     (x, y - R * 0.30, sz * zo)], 2.0, DARK, region=GEAR,
                         node=FRAME)
    # catalytic converter and hangers on the exhaust
    pipe = _get(m, "Exhaust Pipe")
    if pipe is not None and not g.get("solid_axle"):   # (no converter on the prewar cars)
        on = _on(pipe)
        x, y, z = pipe["pos"]
        ln = pipe["size"][1]
        _add(m, "Catalytic Converter", "Round", (x + ln * 0.3, y, z), (10, 20, 8), color=STEEL, region=GEAR,
             rot=(0, 0, 90), edge=2, smooth=True, **on)
        _add(m, "Catalytic Heat Shield", "Box", (x + ln * 0.3, y + 4.2, z), (22, 0.6, 11), color=GRAY, region=GEAR, **on)
        for k, f in enumerate((-0.1, -0.35)):
            _add(m, f"Exhaust Hanger {k + 1}", "Box", (x + ln * f, y + 3.5, z), (1.0, 5, 1.0), color=BLACK, region=GEAR, **on)
    return made


def under(m, g, d):
    return dict(engine=engine(m, d), gear=running_gear(m, g))
