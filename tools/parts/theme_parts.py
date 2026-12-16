"""Themed fun kits like the Sleigh's (2026-12-14, parts pick K4), each opened by a Chapter 2 story job (its reward
"unlock" key, data/story/chapter2.json): a surf wagon set for the Fairmont (job 113, "kit:surf"), a hot-rod set
for the F-150 (job 136, "kit:hotrod"), a rally set for the Escort (job 112, "kit:rally") and a mail truck set for
the Ecoline (job 139, "kit:mail"). Until then the parts stay out of the game (part "unlock", cardef.cpp
drop_locked_parts). Placed on the car's mount spots by rays (duty_era_parts.Maker). Ids 2340-2359."""
import numpy as np
import fitlib
from kitlib import cyl, rbox, sphere
from duty_era_parts import Maker, _spot, _box

THEMES = {"fairmont": ("kit:surf", ["Surfboard Rack", "Woodie Side Panels", "Hula Dash Doll"]),
          "f150": ("kit:hotrod", ["Exhaust Stacks", "Hot Rod Scoop", "Wheelie Bars"]),
          "escort": ("kit:rally", ["Rally Lights", "Mud Flaps", "Roof Vent Scoop"]),
          "ecoline": ("kit:mail", ["Amber Beacon", "Postal Mirror"])}
IDS = {"Surfboard Rack": 2340, "Woodie Side Panels": 2341, "Hula Dash Doll": 2342, "Exhaust Stacks": 2343,
       "Hot Rod Scoop": 2344, "Wheelie Bars": 2345, "Rally Lights": 2346, "Mud Flaps": 2347, "Roof Vent Scoop": 2348,
       "Amber Beacon": 2349, "Postal Mirror": 2350}
PRICES = {"Surfboard Rack": (30, 260), "Woodie Side Panels": (60, 480), "Hula Dash Doll": (2, 15), "Exhaust Stacks": (50, 380),
          "Hot Rod Scoop": (45, 340), "Wheelie Bars": (40, 300), "Rally Lights": (30, 240), "Mud Flaps": (8, 60),
          "Roof Vent Scoop": (20, 150), "Amber Beacon": (15, 120), "Postal Mirror": (10, 80)}
REGION = {"Hula Dash Doll": 2, "Wheelie Bars": 3, "Mud Flaps": 3}
ROOF = ["Surfboard Rack", "Roof Vent Scoop", "Amber Beacon"]


class Themes(Maker):
    def __init__(self, kit, ctx, mounts):
        super().__init__(kit, ctx, mounts)
        k = kit
        self.wood = k.material("Wood", (0.50, 0.30, 0.14))
        self.board = [k.material("Board", (0.95, 0.85, 0.30)), k.material("Board", (0.20, 0.60, 0.85))]
        self.skin = k.material("Skin", (0.85, 0.60, 0.42))
        self.grass = k.material("Grass", (0.30, 0.55, 0.15))
        self.rubber = k.material("Rubber", (0.08, 0.08, 0.08))
        self.mirror = k.material("Glass", (0.70, 0.80, 0.85), env=True)

    def _roof_feet(self, xs, w):
        feet = []
        for x in xs:
            for sz in (1, -1):
                h = self.down(x, sz * w)
                if not h:
                    return None
                feet.append((x, h[0], sz * w, h[1]))
        return feet

    def surf_rack(self):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        w = min((hi[2] - lo[2]) / 2 - 5, 30)
        xs = (lo[0] + (hi[0] - lo[0]) * 0.2, lo[0] + (hi[0] - lo[0]) * 0.8)
        feet = self._roof_feet(xs, w)
        if not feet:
            return None
        y = max(f[1] for f in feet) + 3.0
        pcs = [(rbox((f[0] - 1.5, f[1] - 0.3, f[2] - 1.5), (f[0] + 1.5, y, f[2] + 1.5), r=0.3), self.black, None) for f in feet]
        for x in xs:
            pcs.append((rbox((x - 1.5, y, -w - 2), (x + 1.5, y + 1.6, w + 2), r=0.4), self.dark, None))
        L = (xs[1] - xs[0]) + 40
        for i, zc in enumerate((-w * 0.45, w * 0.45)):
            pcs.append((rbox((xs[0] - 20, y + 1.6, zc - 7), (xs[0] - 20 + L, y + 3.2, zc + 7), r=0.75, steps=3), self.board[i], None))
        return pcs, sorted({f[3] for f in feet}), [(f[0], f[1], f[2]) for f in feet]

    def woodie(self):
        sp = _spot(self.sp, "side_pipes")
        if not sp:
            return None
        lo, hi = _box(sp)
        x0, x1 = lo[0] + 4, hi[0] - 4
        pcs, nodes, bolts = [], set(), []
        for sz in (1, -1):
            zs = []
            for x in (x0, (x0 + x1) / 2, x1):
                for y in (hi[1] + 10, hi[1] + 22):
                    h = self.ctx.cm.ray((x, y, sz * 300.0), (0, 0, -sz), skip=self.skip)
                    if not h:
                        return None
                    zs.append(abs(float(h[1][2])))
                    nodes.add(h[2])
            if max(zs) - min(zs) > 4:
                return None
            z = max(zs) + 0.3
            pcs.append((rbox((x0, hi[1] + 8, sz * z - 0.4), (x1, hi[1] + 24, sz * z + 0.4), r=0.2), self.wood, None))
            for yy in (hi[1] + 8, hi[1] + 24):
                pcs.append((rbox((x0 - 1, yy - 0.8, sz * z - 0.6), (x1 + 1, yy + 0.8, sz * z + 0.6), r=0.2), self.chrome, None))
            bolts += [(x0 + 4, hi[1] + 16, sz * (z - 0.4)), (x1 - 4, hi[1] + 16, sz * (z - 0.4))]
        return pcs, sorted(nodes), bolts

    def hula(self):
        d = _spot(self.sp, "dash")
        if not d:
            return None
        lo, hi = _box(d)
        x, z = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
        h = self.ctx.cm.ray((x, hi[1] + 10, z), (0, -1, 0), skip=self.skip)
        if not h:
            return None
        y = float(h[1][1])
        pcs = [(cyl((x, y, z), (0, 1, 0), 1.2, 0.5), self.black, None),
               (cyl((x, y + 0.5, z), (0, 1, 0), 1.0, 1.6, r2=0.5), self.grass, None),
               (cyl((x, y + 2.1, z), (0, 1, 0), 0.45, 1.6), self.skin, None),
               (sphere((x, y + 4.2, z), 0.7, segs=10), self.skin, None)]
        return pcs, [h[2]], [(x - 0.8, y + 0.5, z), (x + 0.8, y + 0.5, z)]

    def stacks(self):
        bed = _spot(self.sp, "bed")
        roof = _spot(self.sp, "roof")
        if not bed or not roof:
            return None
        lo, hi = _box(bed)
        rlo, rhi = _box(roof)
        x = hi[0] + 5
        w = (hi[2] - lo[2]) / 2 - 10
        pcs, nodes, bolts = [], set(), []
        for sz in (1, -1):
            h = self.down(x, sz * w)
            if not h:
                return None
            y0, top = h[0], rhi[1] + 8
            pcs.append((cyl((x, y0, sz * w), (0, 1, 0), 2.2, top - y0), self.chrome, None))
            pcs.append((cyl((x, y0, sz * w), (0, 1, 0), 3.4, 0.8), self.dark, None))
            nodes.add(h[1])
            bolts += [(x - 2.6, y0 + 0.8, sz * w), (x + 2.6, y0 + 0.8, sz * w)]
        return pcs, sorted(nodes), bolts

    def hot_scoop(self):
        ht = _spot(self.sp, "hood_top")
        if not ht:
            return None
        lo, hi = _box(ht)
        x, z = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
        hm = next((r['mesh'] for r in self.ctx.car_parts if r['name'] == 'Hood'), None)
        h = self.down(x, z, names=[hm] if hm else None)
        if not h:
            return None
        y = h[0]
        pcs = [(rbox((x - 12, y - 0.5, z - 9), (x + 12, y + 6, z + 9), r=2.0), self.redpaint, None),
               (rbox((x - 12.6, y + 1.5, z - 7), (x - 11, y + 5, z + 7), r=0.4), self.black, None)]
        return pcs, [h[1]], [(x - 8, y + 0.2, z - 6), (x + 8, y + 0.2, z - 6), (x - 8, y + 0.2, z + 6), (x + 8, y + 0.2, z + 6)]

    def wheelie(self):
        r = self._rear()
        if not r:
            return None
        lo, hi = r
        y = (lo[1] + hi[1]) / 2
        pcs, nodes, bolts = [], set(), []
        for sz in (1, -1):
            z = (hi[2] - lo[2]) * 0.3 * sz
            h = self.along_x(y, z, front=False)
            if not h:
                return None
            x = h[0]
            pcs.append((rbox((x - 0.3, y - 2, z - 2), (x + 2, y + 2, z + 2), r=0.3), self.dark, None))
            pcs.append((cyl((x + 2, y, z), (1, -0.35, 0), 1.0, 26), self.chrome, None))
            xe, ye = x + 2 + 26 * 0.944, y - 26 * 0.33
            pcs.append((cyl((xe, ye, z - 1.5), (0, 0, 1), 3.2, 3.0), self.rubber, None))
            nodes.add(h[1])
            bolts += [(x - 0.3, y - 1, z), (x - 0.3, y + 1, z)]
        return pcs, sorted(nodes), bolts

    def rally_lights(self):
        f = self._front()
        if not f:
            return None
        lo, hi = f
        y = hi[1] + 2
        hits = []
        for zz in (-18, 18):
            h = self.along_x(hi[1] - 1.5, zz, front=True)
            if not h:
                return None
            hits.append((h[0], h[1], zz))
        x = min(hh[0] for hh in hits) - 1.5
        pcs = [(rbox((x - 1, hi[1] - 3, -26), (x + 1, y, 26), r=0.3), self.black, None)]
        for hx, node, zz in hits:
            pcs.append((rbox((x + 1, hi[1] - 3, zz - 1.2), (hx + 0.2, hi[1], zz + 1.2), r=0.2), self.dark, None))
        for zz in (-20, -7, 7, 20):
            pcs.append((cyl((x, y + 4, zz), (-1, 0, 0), 4.0, 2.4, fillet=0.6), self.black, None))
            pcs.append((cyl((x - 2.4, y + 4, zz), (-1, 0, 0), 3.4, 0.4), self.yellow, None))
        return pcs, sorted({hh[1] for hh in hits}), [(hh[0] - 0.1, hi[1] - 1.5, hh[2]) for hh in hits]

    def mud_flaps(self):
        pcs, nodes, bolts = [], set(), []
        for key in ("wheel_fl", "wheel_fr", "wheel_bl", "wheel_br"):
            sp = _spot(self.sp, key)
            if not sp:
                return None
            lo, hi = _box(sp)
            r = (hi[1] - lo[1]) / 2
            x, yc, z = hi[0] + 3, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2
            h = self.ctx.cm.ray((x, yc, z), (0, 1, 0), skip=self.skip)
            if not h:
                continue
            top = float(h[1][1])
            if top - yc > r * 1.6:
                continue
            pcs.append((rbox((x - 0.4, lo[1] + 4, z - (hi[2] - lo[2]) / 2), (x + 0.4, top + 0.2, z + (hi[2] - lo[2]) / 2), r=0.2),
                        self.rubber, None))
            nodes.add(h[2])
            bolts += [(x, top - 0.6, z - 3), (x, top - 0.6, z + 3)]
        if len(bolts) < 4:
            return None
        return pcs, sorted(nodes), bolts

    def roof_vent(self):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        x = lo[0] + (hi[0] - lo[0]) * 0.3
        h = self.down(x, 0.0)
        if not h:
            return None
        y = h[0]
        pcs = [(rbox((x - 6, y - 0.4, -8), (x + 6, y + 3.5, 8), r=1.2), self.dark, None),
               (rbox((x - 6.4, y + 0.5, -6), (x - 5.4, y + 3, 6), r=0.2), self.black, None)]
        return pcs, [h[1]], [(x - 4, y, -6), (x + 4, y, -6), (x - 4, y, 6), (x + 4, y, 6)]

    def beacon(self):
        roof = _spot(self.sp, "roof")
        if not roof:
            return None
        lo, hi = _box(roof)
        x = lo[0] + (hi[0] - lo[0]) * 0.15
        h = self.down(x, 0.0)
        if not h:
            return None
        y = h[0]
        pcs = [(cyl((x, y - 0.3, 0), (0, 1, 0), 3.6, 1.6), self.black, None),
               (cyl((x, y + 1.3, 0), (0, 1, 0), 2.8, 4.0, fillet=1.0), self.lamp[AMBER_], None)]
        return pcs, [h[1]], [(x - 3.0, y + 0.1, 0), (x + 3.0, y + 0.1, 0)]

    def postal_mirror(self):
        f = self._front()
        if not f:
            return None
        lo, hi = f
        z = hi[2] - 6
        y = (lo[1] + hi[1]) / 2
        h = self.along_x(y, z, front=True)
        if not h:
            return None
        x = h[0]
        pcs = [(rbox((x - 1.5, y - 2, z - 1.5), (x + 0.3, y + 2, z + 1.5), r=0.3), self.dark, None),
               (cyl((x - 0.8, y, z), (0, 1, 0), 0.6, 26), self.dark, None),
               (sphere((x - 1.5, y + 28, z), 4.0, segs=14), self.mirror, None),
               (cyl((x - 0.2, y + 28, z), (-1, 0, 0), 4.2, 1.2), self.black, None)]
        return pcs, [h[1]], [(x + 0.3, y - 1, z), (x + 0.3, y + 1, z)]


AMBER_ = (0.95, 0.55, 0.10)


def add(kit, ctx, mounts):
    theme = THEMES.get(ctx.car)
    if not theme:
        return []
    key, names = theme
    t = Themes(kit, ctx, mounts)
    t.lamp[AMBER_] = kit.material("Lamp", AMBER_)
    makers = {"Surfboard Rack": t.surf_rack, "Woodie Side Panels": t.woodie, "Hula Dash Doll": t.hula,
              "Exhaust Stacks": t.stacks, "Hot Rod Scoop": t.hot_scoop, "Wheelie Bars": t.wheelie,
              "Rally Lights": t.rally_lights, "Mud Flaps": t.mud_flaps, "Roof Vent Scoop": t.roof_vent,
              "Amber Beacon": t.beacon, "Postal Mirror": t.postal_mirror}
    by_mesh = {}
    for r in ctx.car_parts:
        if r['mesh']:
            by_mesh.setdefault(r['mesh'], r['id'])
    for p in kit.parts:
        by_mesh.setdefault(p['mesh'], p['id'])
    roof_parts = [p for p in kit.parts if p['name'] in ("Police Light Bar", "Fire Chief Light Bar", "Taxi Sign", "Ambulance Light Bar")]
    roof_bit = roof_parts[0]['mutex'] if roof_parts else 0
    made = []
    for name in names:
        r = makers[name]()
        if r is None:
            continue
        pcs, nodes, bolts = r
        nodes = [n for n in nodes if n]
        if not nodes:
            continue
        pid = IDS[name]
        mesh = '$' + name.lower().replace(' ', '_').replace('-', '')
        kit.mesh(mesh, pcs)
        ctx.mount(mesh, *nodes)
        on = [by_mesh[n] for n in nodes if n in by_mesh]
        mutex = 0
        if name in ROOF:
            if not roof_bit:
                roof_bit = fitlib.free_mutex_bit(fitlib.car_parts(ctx, kit))
            mutex = roof_bit
        kit.part(pid, name, REGION.get(name, 2), mesh, PRICES[name], custom=True, mutex=mutex, attach=on[:1],
                 bolts=[[float(v) for v in b] for b in bolts])
        kit.parts[-1]['unlock'] = key
        for oid in on[:1]:
            kp = next((p for p in kit.parts if p['id'] == oid), None)
            if kp is not None:
                if pid not in kp['remove']:
                    kp['remove'].append(pid)
            else:
                kit.patch(oid, remove_dep=[pid])
        made.append(name)
    return made
