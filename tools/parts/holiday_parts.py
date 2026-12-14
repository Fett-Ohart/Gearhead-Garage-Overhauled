"""Holiday bolt-ons (holiday picks P1-P6) for the official cars' kits: the same twelve add-ons the new cars carry
(tools/carmodels/holiday_kit.py), placed on each car by its mount spots (mounts.json) and rays onto its own surfaces.

make_kit.py calls add(kit, ctx) after the spec and the library fitting, so every id and swap bit the kit had before
stays the same. Each part gets a free id in the body kit range (fitlib.alloc_kit_id) and is left out where the car
has no spot for it (no roof on the Indycar, no side mirrors on the official models...) or the range is full.
Official space: +x is the back of the car, y up."""
import math

import numpy as np

from kitlib import sphere, cyl, torus, tube, extrude, rbox, box, rot, xf, obox  # noqa: F401
import fitlib

SKIP_CARS = {"santa", "Indycar"}   # the Sleigh has its own kit; a race car has nowhere to put them
PRICES = {"Reindeer Antlers": (2, 15), "Reindeer Nose": (1, 6), "Roof String Lights": (3, 25), "Grille Wreath": (2, 14),
          "Pumpkin Hood Ornament": (2, 14), "Mirror Bat Wings": (2, 12), "Cobweb": (1, 6), "Parade Flags": (2, 16),
          "Bunny Ears": (2, 14), "Bunny Tail": (1, 8), "Cupid Hood Ornament": (2, 16), "Heart Lights": (3, 22)}
BULBS = [(0.95, 0.15, 0.12), (0.12, 0.75, 0.25), (0.20, 0.40, 0.95), (0.98, 0.80, 0.15)]


class Mats:
    def __init__(self, k):
        c = lambda name, rgb: k.material(name, rgb)
        self.brown = c("Antler", (0.42, 0.27, 0.14))
        self.black = c("Black", (0.07, 0.07, 0.08))
        self.nose = c("NoseRed", (0.85, 0.06, 0.06))
        self.pine = c("Pine", (0.08, 0.36, 0.14))
        self.berry = c("Berry", (0.80, 0.06, 0.10))
        self.pumpkin = c("Pumpkin", (0.92, 0.45, 0.06))
        self.stem = c("Stem", (0.25, 0.40, 0.12))
        self.web = c("Web", (0.92, 0.92, 0.94))
        self.flag_red = c("FlagRed", (0.72, 0.08, 0.12))
        self.flag_white = c("FlagWhite", (0.95, 0.95, 0.95))
        self.flag_blue = c("FlagBlue", (0.10, 0.16, 0.45))
        self.bunny = c("Bunny", (0.96, 0.95, 0.93))
        self.pink = c("BunnyPink", (0.96, 0.66, 0.74))
        self.heart = c("HeartRed", (0.88, 0.10, 0.22))
        self.gold = c("Gold", (0.86, 0.68, 0.22))
        self.chrome = c("Steel", (0.80, 0.81, 0.83))
        self.wire = c("Rubber", (0.10, 0.22, 0.10))
        self.silver = c("Steel", (0.75, 0.75, 0.78))
        self.bulbs = [k.material("Lamp", rgb) for rgb in BULBS]
        self.heart_lamps = [k.material("Lamp", (0.88, 0.10, 0.22)), k.material("Lamp", (0.98, 0.55, 0.70))]


def _heart(r, n=28):
    out = []
    for i in range(n):
        t = 2 * math.pi * i / n
        out.append((16 * math.sin(t) ** 3 * r / 17,
                    (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) * r / 17))
    return out


def _spot(mounts, name):
    return next((s for s in mounts.get("spots", []) if s["name"] == name), None)


def _box(s):
    p, sz = np.asarray(s["pos"], float), np.asarray(s["size"], float)
    return p - sz / 2, p + sz / 2


class Placer:
    def __init__(self, ctx):
        self.ctx = ctx
        self.cm = ctx.cm
        self.upgrades = {r['mesh'] for r in ctx.car_parts if r['custom']}   # the car's own bolt-ons (plow, grille bar...)

    def down(self, x, z, start=200.0):
        h = self.cm.ray((x, start, z), (0, -1, 0))
        return None if h is None else (float(h[1][1]), h[2])

    def along_x(self, y, z, front=True, far=600.0, stock=False):
        """The car's front (or back) surface at height y, side z: (x, node); stock: past the car's own bolt-ons."""
        h = self.cm.ray((-far if front else far, y, z), (1 if front else -1, 0, 0), skip=self.upgrades if stock else ())
        return None if h is None else (float(h[1][0]), h[2])


# ---- each maker returns (pieces, mount nodes) or None ----

def antlers(P, M, sp):
    roof = _spot(sp, "roof")
    if not roof: return None
    lo, hi = _box(roof)
    x = lo[0] + min(16.0, (hi[0] - lo[0]) * 0.22)     # near the front of the roof (front = low x)
    zc, half = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2
    beam = [(0, 0), (2.2, 0), (2.6, 6), (1.8, 11), (5.2, 15.5), (3.8, 16.6), (0.6, 12.6), (-0.6, 15.6), (-2.8, 18.8),
            (-4.0, 17.8), (-2.4, 14.6), (-2.0, 10.2), (-5.6, 13.4), (-7.4, 12.6), (-2.4, 7.6), (-0.6, 4)]
    beam = [(-u * 1.45, v * 1.45) for u, v in beam]   # tines sweep back (+x)
    pcs, on = [], []
    for sz in (1, -1):
        z = zc + sz * (half - 5)
        h = P.down(x, z)
        if not h: return None
        y, node = h
        pcs.append((obox((x, y + 0.7, z), (5, 1.6, 3.2), np.eye(3), 0.4), M.black, None))
        pcs.append((extrude(beam, -1.2, 1.2, t=(x, y + 1.3, z)), M.brown, None))
        on.append(node)
    return pcs, on


def _grille_point(P, sp, stock=False):
    rad = _spot(sp, "radiator")
    bf = _spot(sp, "bumper_f")
    if not rad and not bf: return None
    if rad:
        lo, hi = _box(rad)
        y = (lo[1] + hi[1]) / 2
        z = (lo[2] + hi[2]) / 2
    else:
        lo, hi = _box(bf)
        y, z = hi[1] + 8, (lo[2] + hi[2]) / 2
    h = P.along_x(y, z, front=True, stock=stock)
    if not h: return None
    return h[0], y, z, h[1], (hi[1] - lo[1]) if rad else 16.0


def nose(P, M, sp):
    g = _grille_point(P, sp)
    if not g: return None
    x, y, z, node, gh = g
    r = max(2.6, min(4.0, gh * 0.22))
    pcs = [(sphere((x - r + 0.5, y, z), r, 20), M.nose, None),
           (obox((x - 0.2, y, z), (1.4, 2.4, 2.4), np.eye(3), 0.3), M.black, None)]
    return pcs, [node]


def wreath(P, M, sp):
    g = _grille_point(P, sp, stock=True)   # on the grille itself, not on a plow or grille bar in front of it
    if not g: return None
    x, y, z, node, gh = g
    R = max(5.0, min(9.0, gh * 0.4))
    # a sloped nose (Escort) stands out past the grille at the ring's edge: hang the ring clear of the frontmost
    # point under it, then clip it back to the grille where the gap is smallest
    rim = []
    for i in range(16):
        a = 2 * math.pi * i / 16
        h = P.along_x(y + R * math.sin(a), z + R * math.cos(a), front=True, stock=True)
        if h: rim.append(h)
    if not rim: return None
    x = min(x, min(h[0] for h in rim) + 1.6)   # ring at x - 3.2 (tube 1.5): at least 1.6 clear of the body
    pcs = [(torus((x - 3.2, y, z), (1, 0, 0), R, 1.5, 28, 8), M.pine, None)]
    for i in range(8):
        a = 2 * math.pi * (i + 0.5) / 8
        pcs.append((sphere((x - 4.6, y + R * math.sin(a), z + R * math.cos(a)), 0.65, 8), M.berry, None))
    for sz in (1, -1):
        pcs.append((obox((x - 4.4, y - R + 0.6, z + sz * 1.8), (1.2, 2.4, 3.4), rot("x", math.radians(sz * 25)), 0.3), M.berry, None))
    pcs.append((sphere((x - 4.7, y - R + 0.6, z), 0.85, 10), M.berry, None))
    best = None
    for yc in (y - R, y + R, y - R * 0.7, y + R * 0.7):   # a clip from the ring back to the grille, where the grille is
        hc = P.along_x(yc, z, front=True, stock=True)
        if hc and hc[0] > x - 3.2 and (best is None or hc[0] - x < best[1][0] - x): best = (yc, hc)
    if best is None or best[1][0] - x > 10.0: return None
    yc, hc = best
    pcs.append((box((x - 3.2, yc - 1.0, z - 1.0), (hc[0] + 1.0, yc + 1.0, z + 1.0)), M.black, None))
    return pcs, [hc[1]]


def roof_lights(P, M, sp):
    roof = _spot(sp, "roof")
    if not roof: return None
    lo, hi = _box(roof)
    zc, half = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2 - 3
    xa, xb = lo[0] + 5, hi[0] - 5
    ring = [(xa + (xb - xa) * i / 7, zc + half) for i in range(8)]
    ring += [(xb, zc + half - 2 * half * i / 5) for i in range(1, 6)]
    ring += [(xb - (xb - xa) * i / 7, zc - half) for i in range(1, 8)]
    ring += [(xa, zc - half + 2 * half * i / 5) for i in range(1, 5)]
    pts, on = [], set()
    for x, z in ring:
        h = P.down(x, z)
        if not h: return None
        pts.append((x, h[0] + 0.7, z)); on.add(h[1])
    pcs = [(tube(pts + [pts[0]], 0.25, segs=6, per=2), M.wire, None)]
    for i, (x, y, z) in enumerate(pts):
        pcs.append((xf(sphere((0, 0, 0), 1.2, 10), np.diag([1.0, 1.3, 1.0]), (x, y + 1.4, z)), M.bulbs[i % 4], None))
    return pcs, sorted(on)


def _hood_point(P, sp):
    ht = _spot(sp, "hood_top")
    if not ht: return None
    lo, hi = _box(ht)
    zc = (lo[2] + hi[2]) / 2
    x = (lo[0] + hi[0]) / 2
    h = P.down(x, zc)
    if not h: return None
    y0 = h[0]
    best = (x, h[0], h[1])
    while True:   # walk forward along the hood while it stays near the same height
        x -= 2.0
        h = P.down(x, zc)
        if not h or abs(h[0] - y0) > 7.0: break
        best = (x, h[0], h[1])
    x = best[0] + 7.0
    h = P.down(x, zc)
    return (x, h[0], zc, h[1]) if h else None


def pumpkin(P, M, sp):
    hp = _hood_point(P, sp)
    if not hp: return None
    x, y, z, node = hp
    pcs = [(cyl((x, y - 0.2, z), (0, 1, 0), 2.5, 1.2, segs=16), M.black, None)]
    for dz, w in ((-2.2, 2.4), (2.2, 2.4), (0, 2.8)):
        pcs.append((xf(sphere((0, 0, 0), 1.0, 18), np.diag([3.1, 3.2, w]), (x, y + 4.0, z + dz)), M.pumpkin, None))
    pcs.append((cyl((x, y + 6.8, z), (0, 1, 0), 0.6, 2.2, segs=8), M.stem, None))
    fx = x - 3.0
    for sz in (1, -1):
        pcs.append((extrude([(0, 0.7), (-0.7, -0.5), (0.7, -0.5)], -0.3, 0.3, R=rot("y", math.pi / 2), t=(fx, y + 5.0, z + sz * 1.3)), M.black, None))
    pcs.append((obox((fx, y + 2.8, z), (0.6, 0.8, 3.4), np.eye(3), 0.1), M.black, None))
    return pcs, [node]


def cupid(P, M, sp):
    hp = _hood_point(P, sp)
    if not hp: return None
    x, y, z, node = hp
    pcs = [(cyl((x, y - 0.2, z), (0, 1, 0), 2.5, 1.2, segs=16), M.chrome, None),
           (cyl((x, y + 0.8, z), (0, 1, 0), 0.5, 3.0, segs=8), M.chrome, None),
           (extrude(_heart(4.2), -0.8, 0.8, R=rot("y", math.pi / 2), t=(x, y + 7.2, z)), M.heart, None),
           (tube([(x - 0.2, y + 5.0, z - 6.2), (x - 0.2, y + 9.2, z + 6.2)], 0.25, segs=6, smooth=False), M.gold, None),
           (extrude([(0, 1.0), (-0.9, -0.8), (0.9, -0.8)], -0.3, 0.3, R=rot("y", math.pi / 2) @ rot("x", -math.atan2(4.2, 12.4) + math.pi / 2), t=(x - 0.2, y + 9.6, z + 6.9)), M.gold, None)]
    return pcs, [node]


def _rear_glass(P, sp):
    w = _spot(sp, "windshield_r")
    if not w: return None
    return _box(w)


def _on_glass(P, y, z, out=0.5):
    h = P.along_x(y, z, front=False)
    return None if h is None else ((h[0] + out, y, z), h[1])


def cobweb(P, M, sp):
    g = _rear_glass(P, sp)
    if g is None: return None
    lo, hi = g
    hy, hz = hi[1] - lo[1], hi[2] - lo[2]
    yc, zc = hi[1] - hy * 0.2, lo[2] + hz * 0.2
    span = min(hy * 0.55, hz * 0.30)
    spokes, on = [], set()
    pcs = []
    for a in (-90, -60, -30, 0):
        pts = []
        for t in (0.0, 0.34, 0.67, 1.0):
            r = span * t
            q = _on_glass(P, yc + r * math.sin(math.radians(a)), zc + r * math.cos(math.radians(a)))
            if q is None: return None
            pts.append(q[0]); on.add(q[1])
        spokes.append(pts)
        pcs.append((tube(pts, 0.18, segs=5, per=2, smooth=False), M.web, None))
    for j in (1, 2, 3):
        ring = [s[j] for s in spokes]
        pcs.append((tube(ring, 0.15, segs=5, per=3), M.web, None))
    sp_ = spokes[1][2]
    pcs.append((xf(sphere((0, 0, 0), 0.8, 10), np.diag([1.0, 1.1, 1.0]), (sp_[0] + 0.6, sp_[1] - 1.2, sp_[2])), M.black, None))
    return pcs, sorted(on)


def heart_lights(P, M, sp):
    g = _rear_glass(P, sp)
    if g is None: return None
    lo, hi = g
    y = hi[1] - (hi[1] - lo[1]) * 0.22
    zc, zr = (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) * 0.30
    pts, on = [], set()
    for i in range(9):
        z = zc - zr + 2 * zr * i / 8
        q = _on_glass(P, y - 2.2 * math.sin(math.pi * i / 8), z, out=0.7)
        if q is None: return None
        pts.append(q[0]); on.add(q[1])
    pcs = [(tube(pts, 0.18, segs=5, per=3), M.silver, None)]
    for i, (x, yy, z) in enumerate(pts):
        pcs.append((extrude(_heart(3.4), -0.6, 0.6, R=rot("y", math.pi / 2), t=(x + 0.6, yy - 2.0, z)), M.heart_lamps[i % 2], None))
    return pcs, sorted(on)


def parade_flags(P, M, sp):
    hp = _hood_point(P, sp)
    bf = _spot(sp, "bumper_f")
    if not hp or not bf: return None
    x, _, zc, _ = hp
    lo, hi = _box(bf)
    half = (hi[2] - lo[2]) / 2
    x -= 1.0
    pcs, on = [], []
    for sz in (1, -1):
        z = zc + sz * (half - 12)
        h = P.down(x, z)
        if not h: return None
        y, node = h
        on.append(node)
        pcs.append((obox((x, y + 0.5, z), (2.4, 1.0, 2.4), np.eye(3), 0.2), M.black, None))
        pcs.append((cyl((x, y, z), (0, 1, 0), 0.5, 22, segs=8), M.chrome, None))
        pcs.append((sphere((x, y + 22.2, z), 0.9, 8), M.gold, None))
        fx = x + 7.6
        for k in range(7):
            pcs.append((box((fx - 7, y + 20.4 - k * 1.3 - 0.65, z - 0.4), (fx + 7, y + 20.4 - k * 1.3 + 0.65, z + 0.4)),
                        M.flag_red if k % 2 == 0 else M.flag_white, None))
        pcs.append((box((x + 0.6, y + 15.8, z - 0.5 + sz * 0.1), (x + 6.6, y + 21.05, z + 0.5 + sz * 0.1)), M.flag_blue, None))
    return pcs, on


def bunny_ears(P, M, sp):
    roof = _spot(sp, "roof")
    if not roof: return None
    lo, hi = _box(roof)
    x = (lo[0] + hi[0]) / 2 - (hi[0] - lo[0]) * 0.12
    zc = (lo[2] + hi[2]) / 2
    h = P.down(x, zc)
    if not h: return None
    y, node = h
    pcs = [(obox((x, y + 0.6, zc), (4, 1.2, 14), np.eye(3), 0.4), M.pink, None)]
    for sz in (1, -1):
        R = rot("x", math.radians(-sz * 14))
        pcs.append((xf(sphere((0, 0, 0), 1.0, 18), R @ np.diag([2.2, 9.5, 3.0]), (x, y + 10.0, zc + sz * 4.4)), M.bunny, None))
        pcs.append((xf(sphere((0, 0, 0), 1.0, 14), R @ np.diag([0.5, 7.2, 1.7]), (x - 1.9, y + 10.4, zc + sz * 4.6)), M.pink, None))
    return pcs, [node]


def bunny_tail(P, M, sp):
    br = _spot(sp, "bumper_r")
    if not br: return None
    lo, hi = _box(br)
    y = hi[1] + 7
    z = (lo[2] + hi[2]) / 2 + (hi[2] - lo[2]) * 0.30
    h = P.along_x(y, z, front=False)
    if not h: return None
    x, node = h
    pcs = [(sphere((x + 2.8, y, z), 3.25, 18), M.bunny, None),
           (obox((x + 0.3, y, z), (1.0, 2.4, 2.4), np.eye(3), 0.2), M.black, None)]
    return pcs, [node]


MAKERS = [("Reindeer Antlers", antlers), ("Reindeer Nose", nose), ("Roof String Lights", roof_lights),
          ("Grille Wreath", wreath), ("Pumpkin Hood Ornament", pumpkin), ("Cobweb", cobweb), ("Parade Flags", parade_flags),
          ("Bunny Ears", bunny_ears), ("Bunny Tail", bunny_tail), ("Cupid Hood Ornament", cupid), ("Heart Lights", heart_lights)]
# official kits are short of the 64 swap bits once the INTERIOR tab and class accessories take theirs: the reindeer nose
# and the wreath go on together (the nose shows through the ring: a Rudolph wreath), only the two hood ornaments swap,
# and a car left with fewer than KEEP_FREE bits gets no cupid ornament at all (no bit spent)
SWAP_GROUP = ("Pumpkin Hood Ornament", "Cupid Hood Ornament")
KEEP_FREE = 7


def add(kit, ctx, mounts):
    """Adds the holiday bolt-ons that fit this car to its kit; returns their names."""
    if ctx.car in SKIP_CARS: return []
    P, M = Placer(ctx), Mats(kit)
    made = []
    for name, fn in MAKERS:
        r = fn(P, M, mounts)
        if r is None: continue
        pcs, on = r
        parts = fitlib.car_parts(ctx, kit)
        if any(fitlib.role_words(q["name"]) == fitlib.role_words(name) for q in parts): continue
        pid = fitlib.alloc_kit_id(parts, 2, False)
        if pid < 0: break
        node = "$" + name.lower().replace(" ", "_")
        kit.mesh(node, pcs)
        kit.part(pid, name, 2, node, PRICES[name], custom=True)
        ctx.mount(node, *on)
        made.append((name, pid))
    ids = dict(made)
    group = [ids[n] for n in SWAP_GROUP if n in ids]
    if len(group) > 1:
        used = 0
        for q in fitlib.car_parts(ctx, kit): used |= q["mutex"]
        if 64 - bin(used).count("1") < KEEP_FREE + 1:   # no bit to spare: leave the cupid out
            cupid = ids["Cupid Hood Ornament"]
            kit.parts[:] = [p for p in kit.parts if p["id"] != cupid]
            made = [(n, i) for n, i in made if i != cupid]
        else:
            bit = fitlib.free_mutex_bit(fitlib.car_parts(ctx, kit))
            for p in kit.parts:
                if p["id"] in group: p["mutex"] |= bit
    return [n for n, _ in made]
