"""Duty and era kits on the official cars (2026-12-14, parts picks K3 + K2, the new cars' versions are
tools/carmodels/duty_kits.py and era_kits.py). Placed on the car's mount spots (mounts.json) by rays like the
holiday bolt-ons. Duty: Police Light Bar, Fire Chief Light Bar, Taxi Sign, Ambulance Light Bar (one roof spot: they
swap with each other), Push Bar, Siren Speaker, Spotlight, Rear Step, Wheel Lift, Wrecker Boom, per car in DUTY.
Era: Hood Pins (70s) and an Underglow Kit (2000s) on every car with a hood and a rocker spot. Ids 2320-2329 and
2337-2339 (2330-2336 are the Sleigh's systems). Each part waits on the part it sits on (attach) and that part waits
for it to come off (remove). Car space: front is -x."""
import math
import numpy as np
import fitlib
from kitlib import cyl, rbox
from holiday_parts import _spot, _box

SKIP = ("santa", "Indycar", "dbuggy")
DUTY = {"fairmont": ["police", "fire_chief", "taxi"], "torino": ["police", "fire_chief", "taxi"],
        "cammod": ["police", "fire_chief"], "bronco": ["fire_chief"], "ecoline": ["ambulance"],
        "f150": ["tow"], "F350": ["tow"]}
IDS = {"Hood Pins": 2320, "Underglow Kit": 2321, "Police Light Bar": 2322, "Fire Chief Light Bar": 2323,
       "Taxi Sign": 2324, "Ambulance Light Bar": 2325, "Push Bar": 2326, "Siren Speaker": 2327, "Spotlight": 2328,
       "Rear Step": 2329, "Wheel Lift": 2337, "Wrecker Boom": 2338}
PRICES = {"Hood Pins": (5, 40), "Underglow Kit": (20, 180), "Police Light Bar": (40, 450), "Fire Chief Light Bar": (40, 420),
          "Taxi Sign": (10, 90), "Ambulance Light Bar": (45, 480), "Push Bar": (25, 280), "Siren Speaker": (15, 160),
          "Spotlight": (10, 120), "Rear Step": (10, 90), "Wheel Lift": (80, 900), "Wrecker Boom": (120, 1500)}
REGION = {"Hood Pins": 2, "Underglow Kit": 3, "Wheel Lift": 3, "Wrecker Boom": 3}
ROOF = ["Police Light Bar", "Fire Chief Light Bar", "Taxi Sign", "Ambulance Light Bar"]
RED, WHITE, BLUE, AMBER = (0.85, 0.08, 0.08), (0.95, 0.95, 0.93), (0.15, 0.25, 0.85), (0.95, 0.55, 0.10)


def _T(*pcs):
    return np.concatenate([np.asarray(p, float).reshape(-1, 3) for p in pcs])


def _near(V, want):
    V = np.asarray(V, float).reshape(-1, 3)
    return [[float(v) for v in V[np.argmin(((V - np.asarray(w, float)) ** 2).sum(1))]] for w in want]


class Maker:
    def __init__(self, kit, ctx, mounts):
        self.kit, self.ctx, self.sp, self.P = kit, ctx, mounts, self
        # hidden meshes (a spec's HIDE list, '&' nodes) are not there in the game: rays go through them
        self.skip = [n for n in ctx.cm.nodes if n.endswith('&')] + list(getattr(ctx, 'hide', []))
        k = kit
        self.black = k.material("Black", (0.07, 0.07, 0.08))
        self.dark = k.material("Dark", (0.25, 0.25, 0.27))
        self.chrome = k.material("Steel", (0.80, 0.81, 0.83), env=True)
        self.lamp = {c: k.material("Lamp", c) for c in (RED, WHITE, BLUE, AMBER)}
        self.yellow = k.material("Lamp", (0.98, 0.85, 0.20))
        self.neon = k.material("Lamp", (0.20, 0.85, 1.0))
        self.boom = k.material("Boom", (0.95, 0.70, 0.10))
        self.redpaint = k.material("Wrecker Red", (0.80, 0.10, 0.10))

    def down(self, x, z, names=None):
        h = self.ctx.cm.ray((x, 200.0, z), (0, -1, 0), names=names, skip=self.skip)
        return None if h is None else (float(h[1][1]), h[2])

    def along_x(self, y, z, front=True):
        h = self.ctx.cm.ray((-600.0 if front else 600.0, y, z), (1 if front else -1, 0, 0), skip=self.skip)
        return None if h is None else (float(h[1][0]), h[2])

    # ---- roof pieces: two feet on the roof, a base, lamps
    def roof_bar(self, lamps):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        x = (lo[0] + hi[0]) / 2 - (hi[0] - lo[0]) * 0.15   # a little toward the front (-x)
        w = min((hi[2] - lo[2]) / 2 - 4, 30)
        feet = []
        for sz in (1, -1):
            h = self.P.down(x, sz * (w - 5))
            if not h:
                return None
            feet.append((h[0], h[1], sz * (w - 5)))
        y = max(f[0] for f in feet)
        pcs = [(rbox((x - 2.5, f[0] - 0.4, f[2] - 1.5), (x + 2.5, y + 2.4, f[2] + 1.5), r=0.3), self.black, None) for f in feet]
        pcs.append((rbox((x - 4, y + 2.4, -w), (x + 4, y + 4.6, w), r=0.8), self.dark, None))
        n = len(lamps)
        for i, col in enumerate(lamps):
            z0 = -w + 1 + i * (2 * w - 2) / n
            pcs.append((rbox((x - 3.7, y + 4.6, z0 + 0.3), (x + 3.7, y + 8.2, z0 + (2 * w - 2) / n - 0.3), r=1.0),
                        self.lamp.get(col, self.yellow), None))
        bolts = [(x, f[0] + 0.0, f[2]) for f in feet]
        return pcs, sorted({f[1] for f in feet}), bolts

    def taxi_sign(self):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        x = (lo[0] + hi[0]) / 2
        feet = []
        for sz in (1, -1):
            h = self.P.down(x, sz * 9)
            if not h:
                return None
            feet.append((h[0], h[1], sz * 9))
        y = max(f[0] for f in feet)
        pcs = [(rbox((x - 2.5, f[0] - 0.4, f[2] - 1.5), (x + 2.5, y + 2.4, f[2] + 1.5), r=0.3), self.black, None) for f in feet]
        pcs.append((rbox((x - 3.5, y + 2.4, -13), (x + 3.5, y + 11.4, 13), r=2.0), self.yellow, None))
        return pcs, sorted({f[1] for f in feet}), [(x, f[0], f[2]) for f in feet]

    def spotlight(self):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        x, z = lo[0] + 6, hi[2] - 6   # the front left corner (front is -x, left +z)
        h = self.P.down(x, z)
        if not h:
            return None
        y = h[0]
        pcs = [(cyl((x, y - 0.3, z), (0, 1, 0), 1.6, 2.4), self.black, None),
               (cyl((x + 2.5, y + 4.2, z), (-1, 0, 0), 3.0, 5.0, fillet=0.8), self.chrome, None),
               (cyl((x - 2.6, y + 4.2, z), (-1, 0, 0), 2.6, 0.4), self.lamp[WHITE], None)]
        return pcs, [h[1]], [(x - 1.2, y + 0.4, z), (x + 1.2, y + 0.4, z)]

    def _front(self):
        bf = _spot(self.sp, "bumper_f")
        if not bf:
            return None
        lo, hi = _box(bf)
        return lo, hi

    def push_bar(self):
        f = self._front()
        if not f:
            return None
        lo, hi = f
        w = min((hi[2] - lo[2]) / 2 * 0.55, 26)
        yc = (lo[1] + hi[1]) / 2
        hits = []
        for sz in (1, -1):
            h = self.P.along_x(yc, sz * (w - 3), front=True)
            if not h:
                return None
            hits.append((h[0], h[1], sz * (w - 3)))
        x = min(hh[0] for hh in hits) - 2.6
        y0, y1 = lo[1] + 1, hi[1] + 12
        pcs = []
        for hx, node, z in hits:
            pcs.append((rbox((x - 1.7, y0, z - 1.7), (x + 1.7, y1, z + 1.7), r=0.6), self.black, None))
            pcs.append((rbox((x + 1.7, yc - 2, z - 2), (hx + 0.3, yc + 2, z + 2), r=0.3), self.dark, None))
        for y in (y0 + 4, y1 - 1.6):
            pcs.append((rbox((x - 1.7, y - 1.6, -w), (x + 1.7, y + 1.6, w), r=0.6), self.black, None))
        return pcs, sorted({hh[1] for hh in hits}), [(hh[0] - 0.2, yc + 1.5, hh[2]) for hh in hits]

    def siren(self):
        f = self._front()
        if not f:
            return None
        lo, hi = f
        z = (hi[2] - lo[2]) * 0.22
        yc = (lo[1] + hi[1]) / 2
        h = self.P.along_x(yc, z, front=True)
        if not h:
            return None
        x = h[0]
        pcs = [(rbox((x - 1.6, yc - 3, z - 3.5), (x + 0.3, yc + 3, z + 3.5), r=0.3), self.dark, None),
               (rbox((x - 5.2, yc - 3.5, z - 4.2), (x - 1.6, yc + 3.5, z + 4.2), r=1.0), self.black, None)]
        return pcs, [h[1]], [(x - 1.6, yc + 2, z - 2.5), (x - 1.6, yc + 2, z + 2.5)]

    def _rear(self):
        br = _spot(self.sp, "bumper_r")
        if not br:
            return None
        return _box(br)

    def rear_step(self):
        r = self._rear()
        if not r:
            return None
        lo, hi = r
        y = lo[1] + 1
        h = self.P.along_x(y + 2, 0.0, front=False)
        if not h:
            return None
        x = h[0]
        w = (hi[2] - lo[2]) * 0.25
        pcs = [(rbox((x - 1, y - 1.6, -w), (x + 9, y, w), r=0.3), self.chrome, None)]
        for sz in (1, -1):
            pcs.append((rbox((x - 2, y - 1.6, sz * w * 0.6 - 1.2), (x + 0.3, y + 3, sz * w * 0.6 + 1.2), r=0.3), self.black, None))
        return pcs, [h[1]], [(x + 0.3, y + 1.5, w * 0.6), (x + 0.3, y + 1.5, -w * 0.6)]

    def wheel_lift(self):
        r = self._rear()
        if not r:
            return None
        lo, hi = r
        y = lo[1] - 1
        h = self.P.along_x(y + 3, 0.0, front=False)
        if not h:
            return None
        x = h[0]
        pcs = [(rbox((x + 2, y - 1.5, -2.5), (x + 20, y + 1.5, 2.5), r=0.4), self.redpaint, None),
               (rbox((x - 0.3, y + 1.5, -2.5), (x + 3, y + 4.5, 2.5), r=0.3), self.dark, None),
               (rbox((x + 18, y - 1.5, -20), (x + 21, y + 1.5, 20), r=0.4), self.dark, None)]
        for sz in (1, -1):
            pcs.append((rbox((x + 21, y - 1.3, sz * 17 - 1.3), (x + 29, y + 1.3, sz * 17 + 1.3), r=0.3), self.dark, None))
        return pcs, [h[1]], [(x - 0.3, y + yy, zz) for yy in (2.2, 3.8) for zz in (1.5, -1.5)]

    def wrecker(self):
        bed = _spot(self.sp, "trunk")
        if not bed:
            return None
        lo, hi = _box(bed)
        x = hi[0] - 22   # toward the tailgate (+x is the back)
        h = self.P.down(x, 0.0)
        if not h:
            return None
        y = h[0]
        ym = y + 34
        xt, yt = hi[0] + 10, ym + 8
        ln = math.hypot(xt - x, yt - ym)
        d = np.array([xt - x, yt - ym, 0.0]) / ln
        pcs = [(rbox((x - 8, y, -14), (x + 8, y + 10, 14), r=1.0), self.redpaint, None),
               (rbox((x - 3, y + 10, -3.5), (x + 3, ym, 3.5), r=0.6), self.boom, None),
               (cyl((x, ym, 0), tuple(d), 2.5, ln), self.boom, None),
               (cyl((xt, yt, -1.5), (0, 0, 1), 2.5, 3.0), self.dark, None),
               (cyl((xt, yt - 2.5, 0), (0, -1, 0), 0.3, 14.0), self.black, None),
               (rbox((xt - 1.5, yt - 19, -0.7), (xt + 1.5, yt - 16, 0.7), r=0.2), self.chrome, None)]
        return pcs, [h[1]], [(x - 6, y + 10, -12), (x + 6, y + 10, -12), (x - 6, y + 10, 12), (x + 6, y + 10, 12)]

    def hood_pins(self):
        hood = _spot(self.sp, "hood")
        if not hood:
            return None
        lo, hi = _box(hood)
        hm = next((r['mesh'] for r in self.ctx.car_parts if r['name'] == 'Hood'), None)
        if not hm or hm not in self.ctx.cm.nodes:
            return None
        z = (hi[2] - lo[2]) / 2 - 14
        pcs, nodes, bolts = [], set(), []
        for sz in (1, -1):
            h = None
            for back in (6, 9, 12, 16, 20):
                h = self.P.down(lo[0] + back, sz * z, names=[hm])
                if h:
                    break
            if not h:
                return None
            x, y = lo[0] + back, h[0]
            pcs += [(cyl((x, y - 0.2, sz * z), (0, 1, 0), 1.6, 0.5), self.chrome, None),
                    (cyl((x, y, sz * z), (0, 1, 0), 0.4, 2.0), self.chrome, None),
                    (rbox((x + 0.4, y + 0.2, sz * z - 0.4), (x + 2.8, y + 0.6, sz * z + 0.4), r=0.1), self.chrome, None)]
            nodes.add(h[1])
            bolts.append((x + 1.0, y + 0.3, sz * z))
        return pcs, sorted(nodes), bolts

    def underglow(self):
        sp = _spot(self.sp, "side_pipes")
        if not sp:
            return None
        lo, hi = _box(sp)
        x0, x1 = lo[0] + 6, hi[0] - 6
        w = (hi[2] - lo[2]) / 2 - 8
        pcs, nodes, bolts = [], set(), []
        for sz in (1, -1):
            ys = []
            for x in (x0, x1):
                yb = self.ctx.bottom_y(x, sz * w, skip=self.skip)
                if yb is None:
                    return None
                h = self.ctx.cm.ray((x, -120.0, sz * w), (0, 1, 0), skip=self.skip)
                ys.append(yb)
                if h:
                    nodes.add(h[2])
            y = min(ys) - 1.0
            pcs.append((cyl((x0, y, sz * w), (1, 0, 0), 0.8, x1 - x0), self.neon, None))
            for x, yb in zip((x0 + 2, x1 - 2), ys):
                pcs.append((rbox((x - 0.8, y, sz * w - 1.2), (x + 0.8, yb + 0.3, sz * w + 1.2), r=0.1), self.black, None))
                bolts.append((x, yb - 0.1, sz * w))
        return pcs, sorted(nodes), bolts


def add(kit, ctx, mounts):
    if ctx.car in SKIP:
        return []
    mk = Maker(kit, ctx, mounts)
    want = ["Hood Pins", "Underglow Kit"]
    for duty in DUTY.get(ctx.car, []):
        want += {"police": ["Police Light Bar", "Push Bar", "Spotlight"], "fire_chief": ["Fire Chief Light Bar", "Siren Speaker", "Push Bar"],
                 "taxi": ["Taxi Sign"], "ambulance": ["Ambulance Light Bar", "Siren Speaker", "Rear Step"],
                 "tow": ["Wrecker Boom", "Wheel Lift"]}[duty]
    makers = {"Hood Pins": mk.hood_pins, "Underglow Kit": mk.underglow,
              "Police Light Bar": lambda: mk.roof_bar([RED, RED, WHITE, BLUE, BLUE]),
              "Fire Chief Light Bar": lambda: mk.roof_bar([RED, RED, WHITE, RED, RED]),
              "Ambulance Light Bar": lambda: mk.roof_bar([RED, WHITE, AMBER, WHITE, RED]),
              "Taxi Sign": mk.taxi_sign, "Push Bar": mk.push_bar, "Siren Speaker": mk.siren, "Spotlight": mk.spotlight,
              "Rear Step": mk.rear_step, "Wheel Lift": mk.wheel_lift, "Wrecker Boom": mk.wrecker}
    have = {p['name'] for p in kit.parts} | {r['name'] for r in ctx.car_parts}
    by_mesh = {}
    for r in ctx.car_parts:
        if r['mesh']:
            by_mesh.setdefault(r['mesh'], r['id'])
    for p in kit.parts:
        by_mesh.setdefault(p['mesh'], p['id'])
    made = []
    roof_bit = 0
    for name in dict.fromkeys(want):
        if name in have:
            continue
        r = makers[name]()
        if r is None:
            continue
        pcs, nodes, bolts = r
        nodes = [n for n in nodes if n]
        if not nodes:
            continue
        pid = IDS[name]
        mesh = '$' + name.lower().replace(' ', '_')
        kit.mesh(mesh, pcs)
        ctx.mount(mesh, *nodes)
        on = [by_mesh[n] for n in nodes if n in by_mesh]
        V = np.concatenate([np.asarray(t, float).reshape(-1, 3) for t, *_ in pcs])
        mutex = 0
        if name in ROOF:
            if not roof_bit:
                roof_bit = fitlib.free_mutex_bit(fitlib.car_parts(ctx, kit))
            mutex = roof_bit
        kit.part(pid, name, REGION.get(name, 2), mesh, PRICES[name], custom=True, mutex=mutex, attach=on[:1],
                 bolts=[[float(v) for v in b] for b in bolts])
        for oid in on[:1]:   # the part it sits on waits for it to come off
            kp = next((p for p in kit.parts if p['id'] == oid), None)
            if kp is not None:
                if pid not in kp['remove']:
                    kp['remove'].append(pid)
            else:
                kit.patch(oid, remove_dep=[pid])
        made.append(name)
    return made
