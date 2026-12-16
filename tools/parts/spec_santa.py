"""Parts kit of Santa's Sleigh (folder santa), approved list (owner, 2026-12-12), batch 3: themed, Santa only.
The sleigh has no car systems (reindeer for an engine, skis for wheels, no bolts), so the kit is all sleigh-themed
extras: the parachute (the car's own unused $para mesh, lines to the sleigh's back), sleigh bells on the reins,
lanterns on the front corners, Christmas lights along the rims, a wreath on the front and candy cane runners that swap
the skis. No tires or rims (no wheels), no stock parts, no bolts.
Car space (x front negative, y up, z sideways); the reindeer pull toward -x."""
import math
import numpy as np
import kitparts as kp
from kitlib import tube, cyl, sphere, torus, lathe, rbox
import spec_santa_naughty as naughty
import spec_santa_cozy as cozy
import spec_santa_cabin as cabin
import spec_santa_systems as systems

LIBRARY = []    # no wheels: no tires or rims

# INTERIOR tab (interior.py): an open sleigh: the sled lining, seats, dice and the sleigh cabin extras, no car trim
CABIN = {'only_mark': True, 'mark_words': cabin.MARK_WORDS}

SHOTS = {
    75: {'look': (-10, 6, 0, 80), 'camera': '230,40,0', 'tab': 1},
    190: {'look': (90, 10, 0, 260), 'camera': '-60,30,0'},
    191: {'look': (4, 12, 0, 80), 'camera': '230,30,0'},
    192: {'look': (40, 4, 0, 130), 'camera': '-40,40,0'},
    193: {'look': (0, 1, 0, 50), 'camera': '254,15,0'},
    1090: {'look': (40, -18, 0, 130), 'camera': '60,10,0', 'tab': 3},
    160: {'look': (22, 2, 0, 90), 'camera': '215,30,0'},
    161: {'look': (34, -10, 0, 75), 'camera': '300,70,0', 'parts': '+161,-110'},
}

REINS, LINING, LDOOR, RDOOR, BLF, BRF, FTOP = 10, 118, 101, 102, 105, 106, 107
LSKI, RSKI = 1001, 1002
MX_LSKI, MX_RSKI = 1 << 10, 1 << 11


def build(k, c):
    cm = c.cm
    m = kp.mats(k, c.tex)
    white = k.material('Candy White', (0.95, 0.95, 0.93))
    green = k.material('Holly Green', (0.07, 0.42, 0.12))
    gold = k.material('Gold', (0.86, 0.66, 0.16), env=True)
    leather = k.material('Leather', (0.30, 0.15, 0.07))
    bulbs = [m.red, green, m.yellow, m.nblue]

    # ---- Sleigh bells: a leather strap along each rein near the sleigh, gold bells hanging from it
    R = cm.nodes['#reins'].reshape(-1, 3)
    P = []
    for s in (-1, 1):
        S = R[R[:, 2] * s > 4.0]
        def at(x):   # the rein strip's center near x (the strips run straight from the sleigh to the last pair's collars)
            Q = S[np.abs(S[:, 0] - x) < 0.6]
            return Q.mean(axis=0)
        p0, p1 = at(float(S[:, 0].max())), at(-14.5)
        P.append((tube([tuple(p0 + (-0.6, 0.15, 0)), tuple(p1 + (0, 0.15, 0))], 0.55, segs=8, smooth=False), leather, None))
        for t in np.linspace(0.12, 0.92, 6):
            p = p0 + (p1 - p0) * t
            b = p + np.array([0.0, -1.9, 0.0])
            P.append((cyl(tuple(p + (0, -0.2, 0)), (0, -1, 0), 0.25, 0.9), gold, None))
            P.append((sphere(tuple(b), 1.15, segs=12), gold, None))
            P.append((cyl(tuple(b + (0, -0.9, 0)), (0, -1, 0), 0.45, 0.35), m.dark, None))
    k.mesh('#bells', P); c.mount('#bells', '#reins')

    # ---- Rim profile of the sides (z -14.3 / +14.3): topmost vertex per x slice of the doors and back fenders
    def rim(names, s):
        V = np.concatenate([cm.nodes[n].reshape(-1, 3) for n in names])
        pts = []
        for x in np.arange(3.0, 81.0, 3.0):
            Q = V[np.abs(V[:, 0] - x) < 1.6]
            if len(Q):
                q = Q[np.argmax(Q[:, 1])]
                pts.append((x, float(q[1]), float(q[2])))
        return pts
    rims = {-1: rim(['$ldoor', '$blfender'], -1), 1: rim(['$rdoor', '$brfender'], 1)}

    # ---- Lanterns on curved iron poles at the two front corners of the rim
    P = []
    for s in (-1, 1):
        x0, y0, z0 = rims[s][1]
        base = (x0, y0 - 0.4, z0)
        pole = [base, (x0, y0 + 8.0, z0 + s * 1.0), (x0 - 1.5, y0 + 13.0, z0 + s * 1.5), (x0 - 5.0, y0 + 14.0, z0 + s * 1.5)]
        P.append((rbox((x0 - 1.6, y0 - 0.6, z0 - 1.2), (x0 + 1.6, y0 + 0.6, z0 + 1.2), 0.3), m.black, None))
        P.append((tube(pole, 0.5, segs=8), m.black, None))
        lx, ly, lz = x0 - 5.0, y0 + 14.0 - 2.2, z0 + s * 1.5
        P.append((cyl((lx, ly + 2.2, lz), (0, -1, 0), 0.25, 1.0), m.black, None))
        P.append((lathe([(0, 1.6), (1.0, 1.4), (1.9, 0.6), (1.9, 0.2), (0, 0.2)], (lx, ly - 0.4, lz), (0, 1, 0), 8), m.black, None))
        P.append((lathe([(0, -4.4), (1.6, -4.4), (1.6, -0.4), (0, -0.4)], (lx, ly - 0.4, lz), (0, 1, 0), 8), m.lamp, None))
        P.append((lathe([(0, -5.2), (1.9, -5.2), (1.9, -4.4), (0, -4.4)], (lx, ly - 0.4, lz), (0, 1, 0), 8), m.black, None))
    k.mesh('$lanterns', P); c.mount('$lanterns', '$ldoor', '$rdoor')

    # ---- Christmas lights: a green wire on each rim with colored bulbs, red/green/yellow/blue in turn
    P = []
    for s in (-1, 1):
        pts = rims[s]
        P.append((tube([(x, y + 0.35, z) for x, y, z in pts], 0.3, segs=6), green, None))
        for i, (x, y, z) in enumerate(pts[1:-1]):
            b = np.array([x, y + 1.3, z + s * 0.6])
            P.append((cyl((x, y + 0.4, z), (0, 1, s * 0.5), 0.4, 0.8), green, None))
            P.append((sphere(tuple(b), 0.75, segs=10), bulbs[i % 4], None))
    k.mesh('$xlights', P); c.mount('$xlights', '$ldoor', '$rdoor', '$blfender', '$brfender')

    # ---- Wreath on the sloped front panel, with a red bow
    y_c = 0.4
    xf_ = c.hit_x(y_c, 0.0, -220, names=['$ftop'])
    n = np.array([-1.0, 0.42, 0.0]); n /= np.linalg.norm(n)
    cen = np.array([xf_, y_c, 0.0]) + n * 1.05
    P = [(torus(tuple(cen), tuple(n), 3.3, 1.15, segs=24, rsegs=8), green, None)]
    for j in range(10):
        a = 2 * math.pi * (j + 0.3) / 10
        P.append((sphere(tuple(cen + n * 0.9 + np.array([0.0, math.cos(a) * 3.3, math.sin(a) * 3.3])), 0.45, segs=8), m.red, None))
    bow = cen + n * 0.9 + np.array([0.0, -3.3, 0.0])
    for s in (-1, 1):
        P.append((tube([tuple(bow), tuple(bow + (0.0, 0.8, s * 1.8)), tuple(bow + (0.0, -0.6, s * 2.0)), tuple(bow)], 0.45, segs=8), m.red, None))
        P.append((tube([tuple(bow), tuple(bow + (0.0, -2.4, s * 1.2))], 0.35, segs=6), m.red, None))
    k.mesh('$wreath', P); c.mount('$wreath', '$ftop')

    # ---- Candy cane runners (swap the skis): red and white striped runner with the curl at the front, two struts
    def runner(s):
        zc = s * 13.25
        path = [(80.0, -21.6, zc), (50.0, -21.6, zc), (20.0, -21.6, zc), (8.0, -21.0, zc), (1.5, -18.0, zc), (-0.5, -13.5, zc),
                (1.5, -10.0, zc), (5.0, -9.6, zc), (6.5, -12.0, zc), (4.8, -13.6, zc)]
        from kitlib import catmull
        C = catmull(path, per=6)
        P = []
        step = 3
        for i in range(0, len(C) - 1, step):
            seg = C[i:i + step + 1]
            if len(seg) < 2: continue
            P.append((tube([tuple(p) for p in seg], 1.45, segs=12, smooth=False), m.red if (i // step) % 2 else white, None))
        for xs in (22.0, 66.0):
            zt = s * 10.0
            yt = c.bottom_y(xs, zt, names=['$bottom']) + 0.6
            P.append((tube([(xs, -21.0, zc), (xs, -17.0, s * 11.5), (xs, yt, zt)], 0.9, segs=10), white, None))
            P.append((tube([(xs, -19.5, s * 12.6), (xs, -17.5, s * 11.2)], 0.95, segs=10, smooth=False), m.red, None))
        return P
    k.mesh('^lcandy', runner(-1)); c.mount('^lcandy', '$bottom')
    k.mesh('^rcandy', runner(1)); c.mount('^rcandy', '$bottom')

    # ================================================================ part records
    Pr = c.price
    k.part(75, 'Sleigh Bells', 1, '#bells', Pr('Reins', 'Donner', scale=1.5), custom=True, attach=[REINS])
    k.part(190, 'Parachute', 2, '$para', Pr('Sled Lining', 'Bottom Paneling', 'Bag O Toys', scale=1.5), custom=True, attach=[LINING])
    k.part(191, 'Lanterns', 2, '$lanterns', Pr('Front Panel', 'Back Panel', 'Left Door'), custom=True, attach=[LDOOR, RDOOR],
           mutex=naughty.MX_LANTERN)
    k.part(192, 'Christmas Lights', 2, '$xlights', Pr('Santa\'s Hat', 'Helper Elf', 'Front Panel', scale=2.0), custom=True,
           attach=[LDOOR, RDOOR, BLF, BRF])
    k.part(193, 'Wreath', 2, '$wreath', Pr('Santa\'s Hat', 'Santa\'s Goggles', 'Helper Elf'), custom=True, attach=[FTOP])
    runner_cost = Pr('Left Ski', 'Center Ski', scale=1.6)
    k.part(1090, 'Left Candy Cane Runner', 3, '^lcandy', runner_cost, custom=True, mutex=MX_LSKI, stands_for=[LSKI])
    k.part(1091, 'Right Candy Cane Runner', 3, '^rcandy', runner_cost, custom=True, mutex=MX_RSKI, stands_for=[RSKI])

    k.patch(LSKI, mutex=MX_LSKI); k.patch(RSKI, mutex=MX_RSKI)
    k.patch(REINS, remove_dep=[75])
    k.patch(LINING, remove_dep=[190])
    k.patch(LDOOR, remove_dep=[191, 192]); k.patch(RDOOR, remove_dep=[191, 192])
    k.patch(BLF, remove_dep=[192]); k.patch(BRF, remove_dep=[192])
    k.patch(FTOP, remove_dep=[193])

    # the secret naughty Sleigh sets (Shafted by Santa)
    naughty.build(k, c, m, rims, [(s, rims[s][1]) for s in (-1, 1)])
    cozy.build(k, c)   # the plaid blanket and velvet cushion (INTERIOR tab, full parts rule)
    cabin.build(k, c)  # fur rug, foot warmer, cocoa mug, Nice List scroll (INTERIOR tab)
    systems.add(k, c)  # A5: the Sleigh's own stock systems (nose lamp, runner brakes, battery, harness, compass, fuel cells)
