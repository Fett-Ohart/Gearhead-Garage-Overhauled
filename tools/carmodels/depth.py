"""Contrast and depth on every code-made car (12.33, car pass v7), through finish_car (kit.py) before the nose details
are raked (parts.rake_face) and dressed (dress.py). Beside the remodeled ("Enhanced") official cars the new cars read
as one smooth piece of paint with flat stickers for lamps and grilles; the official cars are built of separate pieces
that stand in and out of the body. So, true to the 2002-2010 cars (mostly body-color bumpers):

- lamps: each lamp lens (a nose / tail band, nose_piece) sits in a housing: a dark rim standing proud round it, so the
  lens lies at the bottom of a shallow recess; headlamps get chrome reflector rings round their bowls (where the
  lamp picture, art.headlamp, draws them), tail lamps dark dividers between their sections (art.taillamp)
- grilles: a surround (chrome or black, as the make had it) standing proud of the grille, and the make's bars in 3D
  in front of the mesh, where the picture (art.grille) draws them; lower grilles get a black rim
- bumpers: a black lower valance along the bottom of a body-color bumper (the air dam / lower fascia the real
  cars have in black or dark gray); at the back on SUVs, vans, wagons and hatchbacks (the scuff strip)
Every piece goes on the part of the piece it dresses (part and bolt counts stay), each car's own pieces win (a car
that drew its own surround, bars or valance keeps them), and the TRIM table below says where a car differs.
All in the car's own +x-forward space, before scale_model.
"""
import math

from parts import BODY, CHROME, GLASS, GLASSF, GRILLE, LIGHT, piece_box, raycast, shell, surface_x, tris_of, turn_z

RIM_DARK = (0.10, 0.10, 0.11)    # lamp housings and black trim (the official cars' black: 0.09-0.12)
BAR_DARK = (0.22, 0.22, 0.24)    # egg-crate lattice bars (dark metal over the black mesh)
VALANCE = (0.12, 0.12, 0.13)     # textured black lower fascia
CHROME_RIM = CHROME

LAMP_RIM, LAMP_DEPTH = 0.6, 0.6    # housing rim width round the lens, how far it stands proud of the lens face
# 12.36 flush lamps: a lens stands no more than LENS_PROUD out of the body under it (the cars drew them ~1 proud, so with
# the rim the housings stood ~2 out of the nose like pods); headlamps get a clear cover over the lens and reflector
# rings, flush with the housing rim, as the 2002-2010 cars' composite lamps have
LENS_PROUD = 0.3
COVER_IN, COVER_OUT = 0.35, 0.6    # the clear cover: from this far in front of the lens to this far
TAIL_DEPTH = 0.3                   # tail lamp housings: a thin dark edge, nearly flush
GRILLE_RIM, GRILLE_DEPTH = 1.3, 1.5
BAR_PROUD = 0.9                    # grille bars' face in front of the mesh

# The make's grille surround and bars (2002-2010): chrome on most American and Japanese mainstream cars, black on
# the sporty and small ones. Keys: makes as dress.make_of gives them; TRIM (by model, the file stem's start) wins.
MAKE_RIM = {"Chevrolet": "chrome", "Ford": "chrome", "Toyota": "chrome", "Honda": "chrome", "Nissan": "chrome",
            "Hyundai": "chrome", "Kia": "chrome", "Dodge": "chrome", "Chrysler": "chrome", "Volkswagen": "chrome",
            "MINI": "chrome", "Subaru": "chrome", "Plymouth": "chrome", "Mazda": "black", "Scion": "black",
            "Pontiac": "black", "Jeep": None, "Hummer": None}
# per car: grille surround ("chrome" / "black" / None), rear valance (True / False), front valance
TRIM = {
    "2002 Ford Focus": dict(rim="black"), "2005 Ford Mustang": dict(rim="black"), "2003 Ford Mustang": dict(rim="black"),
    "2005 Ford GT": dict(rim="black", valance=False), "2005 Ford Escape": dict(rim="black"),
    "2008 Chevrolet Cobalt": dict(rim="black"), "2005 Chevrolet Cobalt": dict(rim="black"),
    "2010 Chevrolet Camaro": dict(rim="black"), "2005 Chevrolet Corvette": dict(rim=None, valance=False),
    "2002 Subaru Impreza": dict(rim="black"), "2004 Toyota Prius": dict(rim=None),
    "2006 Mazda MX-5": dict(rim=None, valance=False), "2002 Plymouth Prowler": dict(rim=None, valance=False),
    "2002 Pontiac Firebird": dict(rim=None), "2007 Jeep Patriot": dict(rim="black"),
    # lean: no reflector rings (the car was already near 60,000 triangles before v7)
    "2009 Honda Pilot": dict(lean=True),
}
# Side trim, true to each car (12.33): the window belt molding ("chrome" / "black"), a body-side molding on the
# doors ("black" rubbing strip, "body" body-color molding, "chrome" black with a chrome line, None: smooth doors,
# as most 2002-2010 cars) and dark lower cladding along the bottom of the doors (SUVs that had it). Default: black
# belt, no strip, no cladding. A car that builds its own Side Molding / Cladding keeps it (no strip / cladding here).
SIDE = {
    "2003 Ford Crown Victoria": dict(belt="chrome"), "2005 Chrysler 300": dict(belt="chrome"),
    "2006 Chevrolet Impala": dict(belt="chrome"), "2006 Hyundai Sonata": dict(belt="chrome", strip="body"),
    "2007 Toyota Camry": dict(belt="chrome"), "2005 Jeep Grand Cherokee": dict(belt="chrome", clad=True),
    "2004 Chevrolet Malibu": dict(strip="body"), "2003 Toyota Corolla": dict(strip="body"),
    "2003 Honda Accord": dict(strip="body"), "2005 Honda Odyssey": dict(strip="body"),
    "2004 Toyota Sienna": dict(strip="body"), "2006 Kia Sedona": dict(strip="body"),
    "2004 Ford Freestar": dict(strip="black"), "2008 Dodge Grand Caravan": dict(strip="body"),
    "2003 Ford E-150": dict(strip="black"), "2002 Chevrolet TrailBlazer": dict(clad=True),
    "2005 Chevrolet Equinox": dict(clad=True), "2007 Jeep Patriot": dict(clad=True), "2002 Jeep Liberty": dict(clad=True),
    "2004 Dodge Durango": dict(clad=True), "2004 Chevrolet Colorado": dict(strip="black"),
}
HATCH_WORDS = ("Focus ZX3", "Caliber", "Mazda3", "HHR", "PT Cruiser", "Scion", "xB", "Matrix", "Cooper", "Prius")


def _style(m, g):
    import dress
    make = dress.make_of(m)
    st = dict(rim=MAKE_RIM.get(make, "chrome"), valance=True, make=make, lean=False)
    for k, v in TRIM.items():
        if m.name.startswith(k) or k in m.name:
            st.update(v)
    st.update(belt="black", strip=None, clad=False)
    for k, v in SIDE.items():
        if m.name.startswith(k):
            st.update(v)
    kind = st["kind"] = g.get("kind", "car")
    st["rear_valance"] = kind in ("suv", "van", "wagon", "minivan", "hatch") or any(w in m.name for w in HATCH_WORDS)
    m.trim_style = st  # dress.side_trim reads the side trim from it
    return st


# ---- nose / tail bands (nose_piece's plan bands) ----

def _band(p):
    """A nose / tail band drawn by nose_piece: (front, y0, y1, z0, z1, proud, depth) in car space, or None."""
    if p["shape"] != "Outline" or [round(v) for v in p["rot"]] != [90, 0, 0] or p.get("bulge") or p.get("bow"):
        return None
    pts = p.get("points") or []
    if len(pts) < 6 or len(pts) % 2:
        return None
    cx, cy, cz = p["pos"]
    h = p["size"][2]
    n = len(pts) // 2
    outer = [(x + cx, z + cz) for x, z in pts[:n]]
    inner = [(x + cx, z + cz) for x, z in pts[n:]]
    zs = [q[1] for q in outer]
    if abs(zs[-1] - zs[0]) < 1.0:
        return None
    front = cx > 0
    sgn = 1 if front else -1
    proud = sgn * (outer[n // 2][0] - inner[n - 1 - n // 2][0])  # the band's depth front to back
    return dict(front=front, sgn=sgn, y0=cy - h / 2, y1=cy + h / 2, z0=min(zs), z1=max(zs), outer=outer, depth=proud)


def _face_x(b, z):
    """The band's outer face x at z (interpolated along its outer curve; held at the ends)."""
    o = sorted(b["outer"], key=lambda q: q[1])
    if z <= o[0][1]:
        return o[0][0]
    for (xa, za), (xb, zb) in zip(o, o[1:]):
        if za <= z <= zb:
            return xa + (xb - xa) * (z - za) / max(1e-6, zb - za)
    return o[-1][0]


def _strip(m, name, b, prof, za, zb, y0, y1, out, back, n=None, **kw):
    """A band like b's from za to zb (za < zb), y0..y1, its face `out` in front of b's face (back: depth behind it),
    following the nose curve (prof.end_x) past b's own ends."""
    sgn = b["sgn"]
    n = n or max(2, int(abs(zb - za) / 6))
    zs = [za + (zb - za) * k / n for k in range(n + 1)]

    def fx(z):
        if b["z0"] - 0.01 <= z <= b["z1"] + 0.01 or prof is None:
            return _face_x(b, z)
        zc = min(max(z, b["z0"]), b["z1"])  # past the band's end: the nose curve, offset as at the band's end
        return _face_x(b, zc) + (prof.end_x(z, b["front"])[0] - prof.end_x(zc, b["front"])[0])
    outer = [(fx(z) + sgn * out, z) for z in zs]
    inner = [(fx(z) - sgn * back, z) for z in reversed(zs)]
    return _plan(m, name, outer + inner, y0, y1, **kw)


def _plan(m, name, pts, y0, y1, **kw):
    """parts.plan_band, also for pieces thinner than Model.add allows (1 unit; the Model Creator takes 0.25)."""
    xs, zs = [q[0] for q in pts], [q[1] for q in pts]
    cx, cz = (min(xs) + max(xs)) / 2, (min(zs) + max(zs)) / 2
    local = [[round(x - cx, 3), round(z - cz, 3)] for x, z in pts]
    size = [max(xs) - min(xs), max(zs) - min(zs), y1 - y0]
    p = m.add(name, "Outline", (cx, (y0 + y1) / 2, cz), [max(1.0, v) for v in size], points=local, cuts=[], rot=(90, 0, 0),
              **kw)
    p["size"] = [round(max(0.3, v), 3) for v in size]
    return p


def _on(p):
    """Where a dressing piece of p goes: p's part (or p's node when it has no part)."""
    kw = {}
    if p.get("part"):
        kw["part"] = p["part"]
    elif p.get("node"):
        kw["node"] = p["node"]
    else:
        kw["part"] = p["name"]  # p is its own part: the dressing joins it
    return kw


def _rim(m, p, b, prof, width, out, color, label):
    """A housing / surround round band b: top and bottom rails and two end posts standing `out` proud of its face."""
    on = _on(p)
    nm = p["name"]
    za, zb = b["z0"] - width, b["z1"] + width
    back = b["depth"] + 0.6
    top = None if prof is None else prof.top(prof.xf if b["front"] else prof.xr) + 0.9
    if top is None or b["y1"] + width <= top:  # a lamp reaching the top of the body: no rail standing over it
        _strip(m, f"{nm} {label} Top", b, prof, za, zb, b["y1"], b["y1"] + width, out, back, color=color, smooth=False,
               **on)
    _strip(m, f"{nm} {label} Bottom", b, prof, za, zb, b["y0"] - width, b["y0"], out, back, color=color, smooth=False, **on)
    for k, (z0, z1) in enumerate(((za, b["z0"]), (b["z1"], zb))):
        if max(abs(z0), abs(z1)) >= max(abs(za), abs(zb)) - 0.01:
            continue  # 12.36: no post at the outboard end, where the lamp wraps the corner (it stood out like a block)
        _strip(m, f"{nm} {label} Side {k + 1}", b, prof, z0, z1, b["y0"], b["y1"], out, back, n=1, color=color,
               smooth=False, **on)


def _ring(m, name, b, cz, cy, r, thick, color, on, k=9):
    """A chrome ring (closed tube) lying on band b's face round (cz, cy)."""
    pts = []
    for i in range(k + 1):
        a = 2 * math.pi * i / k
        z, y = cz + r * math.cos(a), cy + r * math.sin(a)
        pts.append((_face_x(b, z) + b["sgn"] * 0.15, y, z))
    lo = [min(q[i] for q in pts) for i in range(3)]
    hi = [max(q[i] for q in pts) for i in range(3)]
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    path = [[round(q[i] - c[i], 3) for i in range(3)] for q in pts]
    size = [hi[i] - lo[i] + thick for i in range(3)]
    t = m.add(name, "Tube", c, [max(1.0, v) for v in size], color=color, path=path, thick=round(thick, 3), smooth=False,
              **on)
    t["size"] = [round(max(0.25, v), 3) for v in size]
    return t


def _flush_side(m, p, body):
    """Move a side lamp in until its outer face stands LENS_PROUD out of the body side at its middle."""
    lo, hi = piece_box(p)
    sgn = 1 if (lo[2] + hi[2]) / 2 > 0 else -1
    x, y = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    far = 2000.0
    t_l = raycast(tris_of(m, [p["name"]]), (x, y, sgn * far), (0, 0, -sgn))
    t_b = raycast(tris_of(m, body), (x, y, sgn * far), (0, 0, -sgn))
    if t_l is None or t_b is None:
        return 0
    over = (t_b - t_l) - LENS_PROUD
    if over <= 0.05:
        return 0
    p["pos"][2] = round(p["pos"][2] - sgn * min(over, 3.0), 3)
    return 1


def flush_lamps(m):
    """12.36: after rake_face, each housed lamp (its lens and the rim, rings, cover and dividers lamps() put round it)
    moves back until the lens face stands LENS_PROUD out of the painted body under it, measured at the lens's middle
    (never forward, at most 3 units). The cars drew their lenses ~1 proud of the nose, which with the housing made
    pods standing out of the body."""
    body = [q["name"] for q in m.pieces if q.get("paint") and q["region"] == BODY]
    if not body:
        return 0
    dress_words = (" Lamp Rim", " Reflector Ring", " Glass Cover", " Divider")
    moved = 0
    for p in list(m.pieces):
        if p["finish"] != LIGHT or p["region"] != BODY:
            continue
        n = p["name"]
        kids = [q for q in m.pieces if q is not p and q["name"].startswith(n + " ") and
                any(w in q["name"][len(n):] for w in dress_words)]
        if "Sweep" in n:  # a lamp wrapping round the fender: set into the side the same way
            moved += _flush_side(m, p, body)
            continue
        if not kids:
            continue
        lo, hi = piece_box(p)
        front = (lo[0] + hi[0]) / 2 > 0
        sgn = 1 if front else -1
        zm, h = (lo[2] + hi[2]) / 2, hi[1] - lo[1]
        ys = (lo[1] + 0.2 * h, lo[1] + 0.8 * h)

        def faces():
            out = []
            for y in ys:
                lx, bx = surface_x(m, [n], y, zm, front=front), surface_x(m, body, y, zm, front=front)
                if lx is None or bx is None:
                    return None
                out.append((lx, bx))
            return out
        f = faces()
        if f is None:
            continue
        # lean the lamp with the body under it (a lamp up on the nose's roll into the hood: its top would stand out)
        dy = ys[1] - ys[0]
        d = math.degrees(math.atan((f[1][0] - f[0][0]) / dy) - math.atan((f[1][1] - f[0][1]) / dy))
        if 0.5 < abs(d) <= 30:
            piv = list(p["pos"])
            for q in [p] + kids:
                turn_z(q, d, about=piv)
            f = faces() or f
        over = min(sgn * (lx - bx) for lx, bx in f) - LENS_PROUD
        if over <= 0.05:
            continue
        step = sgn * min(over, 3.0)
        for q in [p] + kids:
            q["pos"][0] = round(q["pos"][0] - step, 3)
        moved += 1
    return moved


def _conform(m, p, b, body, prof):
    """12.36: reshape lamp band p (seen from above) to the painted body under it at its middle height: the lens face
    LENS_PROUD out of the body all along, also round the rounded corners where a band drawn on the plan curve stood
    out of the side like a block; its outer end pulled in to where the body still is. Allows for rake_face moving it
    back afterwards. Returns the band as it is then."""
    pts = p.get("points") or []
    n = len(pts) // 2
    if not body or n < 2:
        return b
    front, sgn = b["front"], b["sgn"]
    ym = (b["y0"] + b["y1"]) / 2
    o = 0.0
    if prof is not None and prof.rake(front) > 0:
        y_top = prof.top(prof.xf if front else prof.xr)
        o = (prof.face_off(b["y0"], front) + prof.face_off(min(b["y1"], y_top), front)) / 2
    cx, _, cz = p["pos"]
    outer = [(x + cx, z + cz) for x, z in pts[:n]]
    zs = [q[1] for q in outer]
    mid = sum(zs) / n
    new = []
    for (x, z) in outer:
        zz, bx = z, None
        for _ in range(12):
            bx = surface_x(m, body, ym, zz, front=front)
            if bx is not None and sgn * (bx - x) > -12.0:
                break
            bx = None
            zz += 0.5 if zz < mid else -0.5  # off the body here: step in toward the lamp's middle
        if bx is None:
            new.append((x, z))
            continue
        new.append((min(x, bx + o + LENS_PROUD) if front else max(x, bx - o - LENS_PROUD), zz))
    d = b["depth"]
    pts2 = new + [(x - sgn * d, z) for x, z in reversed(new)]
    xs, zs2 = [q[0] for q in pts2], [q[1] for q in pts2]
    ncx, ncz = (min(xs) + max(xs)) / 2, (min(zs2) + max(zs2)) / 2
    p["points"] = [[round(x - ncx, 3), round(z - ncz, 3)] for x, z in pts2]
    p["pos"][0], p["pos"][2] = round(ncx, 3), round(ncz, 3)
    p["size"][0], p["size"][1] = round(max(0.3, max(xs) - min(xs)), 3), round(max(0.3, max(zs2) - min(zs2)), 3)
    return _band(p) or b


def lamps(m, prof, lean=False):
    made = 0
    body = [q["name"] for q in m.pieces if q.get("paint") and q["region"] == BODY]
    for p in list(m.pieces):
        if p["finish"] != LIGHT or p["region"] != BODY:
            continue
        n = p["name"]
        if any(w in n for w in ("Bar", "Police", "Marker", "Seam", "Cover", "Fog", "Reflector", "Third", "Roof")):
            continue
        b = _band(p)
        if b is None:
            continue
        w, h = b["z1"] - b["z0"], b["y1"] - b["y0"]
        if w < 3.0 or h < 2.5:
            continue
        head = b["front"]
        on = _on(p)
        b = _conform(m, p, b, body, prof)
        _rim(m, p, b, prof, LAMP_RIM, LAMP_DEPTH if head else TAIL_DEPTH, RIM_DARK, "Lamp Rim")
        if head:  # the clear cover (named Glass: the game's glass material)
            _strip(m, f"{n} Glass Cover", b, prof, b["z0"], b["z1"], b["y0"], b["y1"], COVER_OUT, -COVER_IN, color=GLASS,
                   finish=GLASSF, smooth=False, **on)
        made += 1
        if head and n in ("Left Headlight", "Right Headlight") and not lean:  # the main lamps (a second pair: rim only)
            # the reflector bowls as art.headlamp draws them: one, or two side by side, the amber corner outboard
            n_b = 1 if w < h * 1.5 else 2
            amber = w > h * 1.4
            span = w * (0.78 if amber else 1.0)
            left = (b["z0"] + b["z1"]) / 2 > 0
            for k in range(n_b):
                u = span * (k + 0.5) / n_b
                cz = b["z0"] + u if left else b["z1"] - u  # from the inboard end out
                r = min(span / n_b, h) * 0.40
                _ring(m, f"{n} Reflector Ring {k + 1}", b, cz, (b["y0"] + b["y1"]) / 2, r * 1.08, max(0.25, r * 0.1),
                      CHROME, on)
        elif not head:
            # dividers between the lamp's sections (art.taillamp): tall lamps across, wide ones up
            if h > w * 1.2:
                for k, f in enumerate((0.43, 0.71)):
                    y = b["y1"] - f * h
                    _strip(m, f"{n} Divider {k + 1}", b, prof, b["z0"], b["z1"], y - 0.25, y + 0.25, 0.35, 0.3,
                           color=RIM_DARK, smooth=False, **on)
            elif w >= 8:  # wide: red, then the white reverse lamp, then amber outboard
                left = (b["z0"] + b["z1"]) / 2 > 0
                for k, f in enumerate((0.56, 0.79)):
                    z = b["z0"] + f * w if left else b["z1"] - f * w
                    _strip(m, f"{n} Divider {k + 1}", b, prof, z - 0.25, z + 0.25, b["y0"], b["y1"], 0.35, 0.3, n=1,
                           color=RIM_DARK, smooth=False, **on)
    return made


GRILLE_SKIP = ("Grille Bar", "Grille Post", "Grille Slot", "Grille Cross", "Grille Wing", "Grille Port", "Grille Ring",
               "Grille Bowtie Bar")


def _bars(make, h):
    """The make's grille bars as art.grille draws them: [(top fraction, bottom fraction, vertical?)]; vertical bars
    give (left fraction, right fraction, True)."""
    hp = h * 6.5  # the picture's height in pixels (dress.grille_pictures: 6.5 a unit)
    rim = max(1.5, hp * 0.06) / hp
    if make in ("Toyota", "Scion", "Nissan", "Hyundai", "Kia", "Mazda", "Subaru", "Volkswagen"):
        nb = 3 if hp < 30 else 4
        hh = max(1.0 / hp, 0.045)
        return [(rim + (1 - 2 * rim) * (k + 0.5) / nb - hh, rim + (1 - 2 * rim) * (k + 0.5) / nb + hh, False)
                for k in range(nb)]
    if make == "Chevrolet":
        return [(0.40, 0.62, False)]
    if make == "Honda":
        return [(0.0, 0.28, False)]
    if make == "Chrysler":
        return [(rim + (1 - 2 * rim) * k / 4 + 0.03, rim + (1 - 2 * rim) * k / 4 + 0.12, False) for k in range(4)]
    if make in ("Dodge", "Ram", "Plymouth"):
        return [(0.5 - 0.08, 0.5 + 0.08, False), (0.5 - 0.035, 0.5 + 0.035, True)]
    if make in ("Ford", "Mercury", "Lincoln", "MINI"):  # egg-crate: a coarse lattice in front of the fine mesh
        return [(f - 0.025, f + 0.025, False) for f in (0.36, 0.64)] + \
               [(f - 0.012, f + 0.012, True) for f in (0.2, 0.4, 0.6, 0.8)]
    return []


def grilles(m, prof, st):
    names = {p["name"] for p in m.pieces}
    own_rim = any(n.startswith("Grille Surround") for n in names) or \
        sum(n.startswith("Grille Frame") for n in names) >= 2
    own_bars = any(any(n.startswith(k) or n.startswith("Left " + k) for k in GRILLE_SKIP) for n in names)
    done = []
    for p in list(m.pieces):
        if p["finish"] != GRILLE or p["region"] != BODY:
            continue
        n = p["name"]
        lower = "Lower" in n or p.get("part") in ("Front Bumper",)
        if n != "Grille" and not lower:
            continue
        b = _band(p)
        if b is None or not b["front"]:
            continue
        w, h = b["z1"] - b["z0"], b["y1"] - b["y0"]
        if w < 8 or h < 3:
            continue
        if lower:
            _rim(m, p, b, prof, 0.9, 1.0, RIM_DARK, "Rim")
            done.append(n)
            continue
        color = {"chrome": CHROME_RIM, "black": RIM_DARK}.get(st["rim"])
        if color is not None and not own_rim:
            _rim(m, p, b, prof, GRILLE_RIM, GRILLE_DEPTH, color, "Surround")
            p["_no_surround"] = True  # dress.grille_pictures: the picture without its painted surround
        if own_bars:
            continue
        bar_color = CHROME if st["rim"] != "black" else RIM_DARK
        on = _on(p)
        for k, (f0, f1, vert) in enumerate(_bars(st["make"], h)):
            if vert:
                za, zb = b["z0"] + f0 * w, b["z0"] + f1 * w
                za, zb = min(za, zb), max(max(za, zb), min(za, zb) + 0.5)
                _strip(m, f"Grille Bar {k + 1}", b, prof, za, zb, b["y0"] + 0.2, b["y1"] - 0.2, BAR_PROUD, 0.4, n=1,
                       color=BAR_DARK if st["make"] in ("Ford", "MINI") else bar_color, smooth=False, **on)
            else:
                y1, y0 = b["y1"] - f0 * h, b["y1"] - f1 * h
                y0 = min(y0, y1 - 0.5)
                _strip(m, f"Grille Bar {k + 1}", b, prof, b["z0"] + 0.2, b["z1"] - 0.2, y0, y1, BAR_PROUD, 0.4,
                       color=BAR_DARK if st["make"] in ("Ford", "MINI") else bar_color, smooth=False, **on)
        done.append(n)
    return done


# ---- bumpers ----

def _valance(m, p, frac, front, cap=5.0):
    """A black band along the bottom of bumper shell p: its sections cut off at frac of their height, a hair
    outside the bumper (the same plan shape, the end pushed out as much)."""
    cx, cy = p["pos"][0], p["pos"][1]
    secs = sorted(([s[0] + cx, s[1] + cy, s[2] + cy, s[3], s[4], s[5]] for s in p["sections"]), key=lambda s: s[0])
    out = []
    end = secs[-1][0] if front else secs[0][0]
    for x, b, t, w0, w1, r in secs:
        hgt = t - b
        hv = min(cap, max(2.4, frac * hgt))
        if hv > hgt - 1.0:
            return None
        f = hv / hgt
        rr = min(1.0, r * hgt / hv)  # keep the bumper's bottom corner radius
        xe = x + (0.12 if front else -0.12) * (1 if abs(x - end) < 1e-6 else 0)
        out.append((xe, b - 0.1, b + hv, w0 + 0.12, w0 + (w1 - w0) * f + 0.12, round(rr, 3)))
    kw = dict(color=VALANCE, smooth=False, bulge=p.get("bulge", 0.0))  # black hides the facets (a smooth shell costs 4x)
    kw.update(_on(p))
    return shell(m, ("Front" if front else "Rear") + " Valance Lip", out, **kw)


def bumpers(m, st):
    names = {p["name"] for p in m.pieces}
    made = []
    for where, want in (("Front", st["valance"]), ("Rear", st["valance"] and st["rear_valance"])):
        if not want or f"{where} Bumper" not in names:
            continue
        if any(n.endswith(f"{where} Valance") or n == "Lower Valance" and where == "Front" for n in names):
            continue
        p = next(q for q in m.pieces if q["name"] == f"{where} Bumper")
        if p["shape"] != "Shell" or not p["paint"] or not p.get("sections"):
            continue
        big = st["kind"] in ("suv", "truck")  # the tall dark lower fascia of the SUVs and trucks
        if _valance(m, p, 0.42 if big else 0.28, where == "Front", cap=7.5 if big else 5.0) is not None:
            made.append(where)
    return made


def hidden_lips(m):
    """Painted wheel-arch lips wholly under a fender flare or arch bulge (the flare covers the arch's edge from R + 1.2
    out): they cost about 750 triangles each and are never seen, so they go (they are pieces of the fender / quarter
    part, so no part or bolt changes). Keeps the heavy SUVs under 60,000 triangles with their v7 lamps."""
    from parts import piece_box
    gone = []
    for p in list(m.pieces):
        n = p["name"]
        if not n.endswith(" Wheel Lip"):
            continue
        side, where = n.split()[:2]
        lo, hi = piece_box(p)
        for q in m.pieces:
            qn = q["name"]
            if not (qn.startswith(f"{side} {where} ") and any(k in qn for k in ("Fender Flare", "Arch Bulge"))):
                continue
            qlo, qhi = piece_box(q)
            outer = (lambda a, b: max(abs(a[2]), abs(b[2])))
            if qlo[0] <= lo[0] + 1.0 and qhi[0] >= hi[0] - 1.0 and outer(qlo, qhi) >= outer(lo, hi) - 0.2 and \
                    qhi[1] >= hi[1] - 0.5:
                m.pieces.remove(p)
                gone.append(n)
                break
    return gone


# ---- lower cladding ----

CLAD = (0.17, 0.17, 0.18)   # unpainted textured plastic (the official cars' black trim is 0.09-0.12; cladding greyer)


def cladding(m, g, st):
    """Dark lower cladding along the bottom of each door (SIDE clad): a side panel (parts.side_panel, leaning and
    following the body like the doors) a little proud of the door, on the door's own part, 22% of its height."""
    from parts import part_box, part_of, side_panel
    prof = getattr(m, "prof", None)
    if not st.get("clad") or prof is None or any("Cladding" in p["name"] for p in m.pieces):
        return []
    made = []
    have = {part_of(p) for p in m.pieces}
    for d in g.get("doors", []):
        if not d.startswith("Left ") or d not in have:
            continue
        dn = d[len("Left "):]
        lo, hi = part_box(m, f"Left {dn}")
        x0, x1 = lo[0] + 0.6, hi[0] - 0.6
        h = max(5.0, min(11.0, 0.22 * (hi[1] - lo[1])))
        if x1 - x0 < 10:
            continue
        y0 = lo[1] + 0.4
        n0 = len(m.pieces)
        side_panel(m, dn + " Cladding", x0, x1, prof, y0=y0, top=lambda x, y0=y0, h=h: y0 + h, depth=1.0, out=0.6,
                   color=CLAD, c=1.0, paint=False)
        for p in m.pieces[n0:]:
            p["part"] = ("Left " if p["name"].startswith("Left ") else "Right ") + dn
            p.pop("node", None)
        made.append(dn)
    return made


def depth(m, g):
    """Every touch above (finish_car, after the parts are grouped, before rake_face and dress)."""
    prof = getattr(m, "prof", None)
    st = _style(m, g)
    return dict(lamps=lamps(m, prof, st["lean"]), grilles=grilles(m, prof, st), bumpers=bumpers(m, st), lips=hidden_lips(m),
                clad=cladding(m, g, st))
