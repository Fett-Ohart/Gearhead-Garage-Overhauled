"""The naughty Sleigh parts (Enhanced, secret): unlocked for good by the "Shafted by Santa" event (badge
shafted_by_santa). Three sets on Santa's Sleigh (folder santa), called from spec_santa.build:
  Krampus: goat horns on the front, iron spikes along the rims, chains, a coal bin, red lanterns, Krampus masks
           with red eyes and horns for the reindeer.
  Sleigh Rod: a blower with flame stacks, chrome side pipes, chrome rails in place of the skis.
  Naughty List: a red underglow, the NAUGHTY plate, smoked lanterns, a sack of coal in place of the toys.
Car space (x front negative, y up, z sideways); the reindeer pull towards -x."""
import math
import numpy as np
from kitlib import tube, cyl, sphere, torus, lathe, rbox, catmull

UNLOCK = 'secret:naughty_sleigh'   # Mechanic-independent unlock key (src/naughty.h)
KRAMPUS = [194, 195, 196, 197, 198, 180]
ROD = [199, 1092, 1093, 1094]
STEALTH = [181, 182, 183, 184]
LDOOR, RDOOR, BLF, BRF, FTOP, BTOP, BOTTOM, LINING, BAG, REINS = 101, 102, 105, 106, 107, 108, 109, 118, 114, 10
LSKI, RSKI = 1001, 1002
MX_LSKI, MX_RSKI = 1 << 10, 1 << 11
MX_LANTERN = 1 << 12   # one lantern set at a time (191 Lanterns, 198 Krampus Lanterns, 183 Smoked Lanterns)
MX_SACK = 1 << 13      # toys or coal
REINDEER = ['#ren1', '#ren2', '#ren3', '#ren4', '#ren5', '#ren6', '#rudo']


def horn(base, s, size=1.0):
    """A goat horn curling back and out from base, side s (-1/+1)."""
    pts = []
    for i in range(14):
        t = i / 13
        a = t * 1.25 * math.pi
        r = (5.0 - 2.4 * t) * size
        pts.append((base[0] + (math.sin(a) * r * 0.6 + t * 5) * size, base[1] + (1 - math.cos(a)) * r * 0.8 + t * 3 * size,
                    base[2] + s * (t * 7.0 + math.sin(a) * 2.0) * size))
    out = []
    for i in range(len(pts) - 1):
        r0 = (1.9 - 1.6 * i / 13) * size
        out.append(tube([pts[i], pts[i + 1]], max(r0, 0.25), segs=10, smooth=False))
    return out


def naughty_plate(out):
    """A dented black plate with red NAUGHTY letters and a white frame line, in the kit's low-detail style."""
    import os
    from PIL import Image, ImageDraw, ImageFont
    im = Image.new('RGB', (128, 32), (22, 20, 22)); d = ImageDraw.Draw(im)
    d.rectangle((1, 1, 126, 30), outline=(200, 196, 190), width=2)
    font = None
    for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'):
        if os.path.exists(f): font = ImageFont.truetype(f, 22); break
    font = font or ImageFont.load_default()
    w = d.textlength('NAUGHTY', font=font)
    d.text(((128 - w) / 2, 3), 'NAUGHTY', fill=(205, 28, 30), font=font)
    im = im.transpose(Image.FLIP_TOP_BOTTOM)   # the plate's mapping reads the picture upside down
    im.save(os.path.join(out, 'kit_naughty.png'))
    return 'kit_naughty.png'


def build(k, c, m, rims, lantern_spots):
    cm = c.cm
    c.tex['naughty_plate'] = naughty_plate(c.out)
    iron = k.material('Black Iron', (0.09, 0.08, 0.08), tex=c.tex['cast_iron'])
    bone = k.material('Horn', (0.52, 0.42, 0.30))
    blood = k.material('Krampus Red', (0.42, 0.03, 0.03))
    ember = k.material('Ember', (1.0, 0.22, 0.05))
    coal = k.material('Coal', (0.05, 0.05, 0.055))
    fur = k.material('Black Fur', (0.08, 0.07, 0.07))
    chain = k.material('Chain Steel', (0.62, 0.62, 0.64), env=True)
    smoke = k.material('Smoked Glass', (0.16, 0.13, 0.13))
    glow = k.material('Underglow', (1.0, 0.10, 0.12))
    plate = k.material('Naughty Plate', (1, 1, 1), tex=c.tex['naughty_plate'])
    Pr = c.price

    # ================= Krampus =================
    # Horns: a pair of big goat horns rising off the sloped front panel
    P = []
    for s in (-1, 1):
        x = c.hit_x(2.0, s * 8.0, -220, names=['$ftop'])
        base = (x + 1.0, 2.0, s * 8.0)
        P.append((sphere(base, 2.8, segs=12), iron, None))
        for t in horn(base, s, 1.9): P.append((t, bone, None))
    k.mesh('$khorns', P); c.mount('$khorns', '$ftop')
    k.part(194, 'Krampus Horns', 2, '$khorns', Pr('Santa\'s Hat', 'Helper Elf', scale=2.0), custom=True, attach=[FTOP])

    # Iron spikes along both rims
    P = []
    for s in (-1, 1):
        pts = rims[s]
        P.append((tube([(x, y + 0.5, z) for x, y, z in pts], 0.55, segs=6), iron, None))
        for (x, y, z) in pts[1:-1:2]:
            P.append((lathe([(0, 0), (1.0, 0), (0.0, 3.6)], (x, y + 0.6, z), (0, 1, s * 0.25), 8), iron, None))
    k.mesh('$kspikes', P); c.mount('$kspikes', '$ldoor', '$rdoor', '$blfender', '$brfender')
    k.part(195, 'Iron Spikes', 2, '$kspikes', Pr('Front Panel', 'Back Panel', scale=1.2), custom=True, attach=[LDOOR, RDOOR, BLF, BRF])

    # Chains: two sagging loops on each side, hung from the rim
    P = []
    for s in (-1, 1):
        pts = rims[s]
        z = pts[0][2] + s * 1.2
        for xa, xb in ((6.0, 30.0), (32.0, 56.0)):
            ya = np.interp(xa, [p[0] for p in pts], [p[1] for p in pts]) - 0.5
            yb = np.interp(xb, [p[0] for p in pts], [p[1] for p in pts]) - 0.5
            n = 11
            for i in range(n):
                t = (i + 0.5) / n
                x = xa + (xb - xa) * t
                y = ya + (yb - ya) * t - 7.0 * math.sin(math.pi * t)
                ax = (0, 0, 1) if i % 2 else (0, 1, 0)
                P.append((torus((x, y, z), ax, 1.25, 0.4, segs=10, rsegs=5), chain, None))
    k.mesh('$kchains', P); c.mount('$kchains', '$ldoor', '$rdoor')
    k.part(196, 'Krampus Chains', 2, '$kchains', Pr('Reins', 'Sleigh Bells', scale=1.0) if False else Pr('Reins', scale=1.4), custom=True,
           attach=[LDOOR, RDOOR])

    # Coal bin: an iron-strapped box heaped with coal on the back panel
    P = []
    x0, x1, y0 = 71.5, 83.0, 13.3
    P.append((rbox((x0, y0, -9.0), (x1, y0 + 6.5, 9.0), 0.6), iron, None))
    for z in (-9.2, -3.0, 3.0, 9.2):
        P.append((rbox((x0 - 0.2, y0 - 0.2, z - 0.5), (x1 + 0.2, y0 + 6.8, z + 0.5), 0.2), blood, None))
    for z in (-9.6, 9.6):
        P.append((torus(((x0 + x1) / 2, y0 + 4.0, z), (0, 0, 1), 1.8, 0.35, segs=12, rsegs=5), chain, None))
    rng = np.random.default_rng(1225)
    for i in range(46):
        q = (rng.uniform(x0 + 1.5, x1 - 1.5), y0 + 6.5 + rng.uniform(-0.3, 2.6), rng.uniform(-7.8, 7.8))
        P.append((sphere(q, rng.uniform(0.9, 1.6), segs=6), coal, None))
    for i in range(6):
        q = (rng.uniform(x0 + 2, x1 - 2), y0 + 7.4 + rng.uniform(0, 1.4), rng.uniform(-6, 6))
        P.append((sphere(q, 0.7, segs=6), ember, None))
    k.mesh('$kcoalbin', P); c.mount('$kcoalbin', '$btop')
    k.part(197, 'Coal Bin', 2, '$kcoalbin', Pr('Bag O Toys', scale=1.2), custom=True, attach=[BTOP])

    # Krampus lanterns: the iron poles end in a horn hook, red glass
    P = []
    for s, (x0, y0, z0) in lantern_spots:
        pole = [(x0, y0 - 0.4, z0), (x0, y0 + 8.0, z0 + s * 1.0), (x0 - 1.5, y0 + 13.0, z0 + s * 1.5), (x0 - 5.0, y0 + 14.0, z0 + s * 1.5),
                (x0 - 7.0, y0 + 16.0, z0 + s * 1.5)]
        P.append((rbox((x0 - 1.6, y0 - 0.6, z0 - 1.2), (x0 + 1.6, y0 + 0.6, z0 + 1.2), 0.3), iron, None))
        P.append((tube(pole, 0.55, segs=8), iron, None))
        lx, ly, lz = x0 - 5.0, y0 + 11.8, z0 + s * 1.5
        P.append((lathe([(0, 1.8), (1.2, 1.6), (2.1, 0.6), (2.1, 0.2), (0, 0.2)], (lx, ly - 0.4, lz), (0, 1, 0), 6), iron, None))
        P.append((lathe([(0, -4.6), (1.7, -4.6), (1.7, -0.4), (0, -0.4)], (lx, ly - 0.4, lz), (0, 1, 0), 6), ember, None))
        P.append((lathe([(0, -5.6), (2.1, -5.6), (2.1, -4.6), (0, -4.6)], (lx, ly - 0.4, lz), (0, 1, 0), 6), iron, None))
        P.append((lathe([(0, -5.6), (0.8, -5.6), (0.0, -7.6)], (lx, ly - 0.4, lz), (0, 1, 0), 6), iron, None))
    k.mesh('$klanterns', P); c.mount('$klanterns', '$ldoor', '$rdoor')
    k.part(198, 'Krampus Lanterns', 2, '$klanterns', Pr('Front Panel', 'Back Panel', 'Left Door', scale=1.3), custom=True,
           attach=[LDOOR, RDOOR], mutex=MX_LANTERN)

    # Krampus masks for the reindeer: black fur hood, little horns, glowing red eyes
    P = []
    for n in REINDEER:
        V = cm.nodes[n].reshape(-1, 3)
        x0 = float(V[:, 0].min()); zc = float((V[:, 2].min() + V[:, 2].max()) / 2)
        H = V[(V[:, 0] < x0 + 9) & (V[:, 1] > 8) & (V[:, 1] < 20)]
        hx, hy = float(H[:, 0].mean()), float(H[:, 1].max())
        zc = float(H[:, 2].mean())
        hm = H.mean(0)
        P.append((sphere((float(hm[0]) + 1.0, float(hm[1]) + 1.6, zc), 3.4, segs=10), fur, None))
        for s in (-1, 1):
            P.append((sphere((hx - 1.6, hy - 0.8, zc + s * 1.5), 0.55, segs=8), ember, None))
            for t in horn((hx + 1.5, hy + 1.2, zc + s * 1.2), s, 0.35): P.append((t, bone, None))
    k.mesh('#kmasks', P); c.mount('#kmasks', *REINDEER)
    k.part(180, 'Krampus Masks', 1, '#kmasks', Pr('Reins', scale=2.0), custom=True, attach=[1, 2, 3, 4, 5, 7, 9])

    # ================= Sleigh Rod =================
    # Blower: a supercharger on the back panel with two flame stacks
    P = []
    bx, by = 77.0, 13.3
    P.append((rbox((bx - 4.5, by, -4.0), (bx + 4.5, by + 2.0, 4.0), 0.5), m.chrome, None))
    P.append((rbox((bx - 3.6, by + 2.0, -3.4), (bx + 3.6, by + 7.5, 3.4), 0.9), m.chrome, None))
    for i in range(7):
        P.append((rbox((bx - 3.9, by + 2.6 + i * 0.7, -3.7), (bx + 3.9, by + 2.9 + i * 0.7, 3.7), 0.1), m.dark, None))
    P.append((rbox((bx - 2.6, by + 7.5, -2.6), (bx + 2.6, by + 9.6, 2.6), 0.6), m.black, None))
    P.append((rbox((bx - 3.0, by + 9.6, -3.0), (bx + 3.0, by + 10.4, 3.0), 0.3), m.chrome, None))
    for s in (-1, 1):
        base = (bx + 2.0, by + 2.0, s * 7.0)
        P.append((cyl(base, (0.25, 1, s * 0.12), 1.0, 9.0, segs=12), m.chrome, None))
        tip = (base[0] + 2.3, base[1] + 9.0, base[2] + s * 1.1)
        for j, (r, h, mat) in enumerate(((1.0, 3.0, ember), (0.6, 4.5, m.yellow))):
            P.append((lathe([(0, 0), (r, 0), (0, h)], tip, (0.2, 1, 0), 8), mat, None))
    piv = np.array([bx, by, 0.0])
    P = [((np.asarray(t) - piv) * 1.45 + piv, mat, uv) for t, mat, uv in P]   # a big, proud blower
    k.mesh('$rblower', P); c.mount('$rblower', '$btop')
    k.part(199, 'Sleigh Rod Blower', 2, '$rblower', Pr('Super Sled 2000', scale=0.6), custom=True, attach=[BTOP])

    # Chrome side pipes under the doors, front to back
    P = []
    for s in (-1, 1):
        z = s * 18.0
        path = [(4.0, -10.0, s * 15.5), (8.0, -12.5, z), (40.0, -12.5, z), (82.0, -11.5, z), (86.0, -10.5, z)]
        P.append((tube(path, 1.25, segs=14), m.chrome, None))
        for x in (14.0, 48.0, 76.0):
            P.append((rbox((x - 0.6, -13.6, z - s * 3.6 if s < 0 else z - 3.6), (x + 0.6, -11.4, z + 3.6 if s < 0 else z - 0.2), 0.2), m.chrome, None))
        P.append((lathe([(0, 0), (1.25, 0), (1.6, 1.8), (1.2, 2.0), (0.9, 0.2), (0, 0.2)], (86.0, -10.5, z), (1, 0.2, 0), 14), m.chrome, None))
    k.mesh('$rpipes', P); c.mount('$rpipes', '$bottom')
    k.part(1094, 'Chrome Side Pipes', 2, '$rpipes', Pr('Left Booster', scale=0.5), custom=True, attach=[BOTTOM])

    # Chrome rails: low, straight tube runners with a tight curl (swap the skis, like the candy canes)
    def rail(s):
        zc = s * 13.25
        path = [(80.0, -22.6, zc), (40.0, -22.6, zc), (8.0, -22.4, zc), (1.0, -20.0, zc), (-1.0, -16.0, zc), (2.0, -13.6, zc), (4.4, -15.4, zc)]
        C = catmull(path, per=6)
        P = [(tube([tuple(p) for p in C], 1.15, segs=14, smooth=True), m.chrome, None)]
        for xs in (18.0, 46.0, 70.0):
            zt = s * 10.0
            yt = c.bottom_y(xs, zt, names=['$bottom']) + 0.6
            P.append((tube([(xs, -22.0, zc), (xs, -18.0, s * 11.8), (xs, yt, zt)], 0.8, segs=10), m.chrome, None))
        return P
    k.mesh('^lrail', rail(-1)); c.mount('^lrail', '$bottom')
    k.mesh('^rrail', rail(1)); c.mount('^rrail', '$bottom')
    rc = Pr('Left Ski', 'Center Ski', scale=1.8)
    k.part(1092, 'Left Chrome Rail', 3, '^lrail', rc, custom=True, mutex=MX_LSKI, stands_for=[LSKI])
    k.part(1093, 'Right Chrome Rail', 3, '^rrail', rc, custom=True, mutex=MX_RSKI, stands_for=[RSKI])

    # ================= Naughty List =================
    # Underglow: a bright red tube under each side and across the back
    P = []
    for s in (-1, 1):
        P.append((tube([(6.0, -15.8, s * 14.0), (80.0, -15.8, s * 14.0)], 0.6, segs=8), glow, None))
    P.append((tube([(82.0, -15.8, -13.5), (82.0, -15.8, 13.5)], 0.6, segs=8), glow, None))
    k.mesh('$sglow', P); c.mount('$sglow', '$bottom')
    k.part(181, 'Red Underglow', 2, '$sglow', Pr('Christmas Lights', scale=1.0) if False else Pr('Front Panel', scale=0.8), custom=True,
           attach=[BOTTOM])

    # NAUGHTY plate on the back panel, in a chrome frame
    P = []
    xb = 83.9
    P.append((rbox((xb, 6.4, -6.4), (xb + 0.6, 10.2, 6.4), 0.3), m.chrome, None))
    def plate_uv(Pp, N):
        return np.stack([1.0 - (Pp[:, 2] + 6.0) / 12.0, (Pp[:, 1] - 6.8) / 3.0], 1)
    P.append((rbox((xb + 0.5, 6.8, -6.0), (xb + 0.8, 9.8, 6.0), 0.05), plate, plate_uv))
    k.mesh('$splate', P); c.mount('$splate', '$btop')
    k.part(182, 'NAUGHTY Plate', 2, '$splate', Pr('Front Panel', scale=0.4), custom=True, attach=[BTOP])

    # Smoked lanterns: the stock lantern shape, black poles, smoked glass
    P = []
    for s, (x0, y0, z0) in lantern_spots:
        pole = [(x0, y0 - 0.4, z0), (x0, y0 + 8.0, z0 + s * 1.0), (x0 - 1.5, y0 + 13.0, z0 + s * 1.5), (x0 - 5.0, y0 + 14.0, z0 + s * 1.5)]
        P.append((rbox((x0 - 1.6, y0 - 0.6, z0 - 1.2), (x0 + 1.6, y0 + 0.6, z0 + 1.2), 0.3), m.black, None))
        P.append((tube(pole, 0.5, segs=8), m.black, None))
        lx, ly, lz = x0 - 5.0, y0 + 11.8, z0 + s * 1.5
        P.append((lathe([(0, 1.6), (1.0, 1.4), (1.9, 0.6), (1.9, 0.2), (0, 0.2)], (lx, ly - 0.4, lz), (0, 1, 0), 8), m.black, None))
        P.append((lathe([(0, -4.4), (1.6, -4.4), (1.6, -0.4), (0, -0.4)], (lx, ly - 0.4, lz), (0, 1, 0), 8), smoke, None))
        P.append((lathe([(0, -5.2), (1.9, -5.2), (1.9, -4.4), (0, -4.4)], (lx, ly - 0.4, lz), (0, 1, 0), 8), m.black, None))
    k.mesh('$slanterns', P); c.mount('$slanterns', '$ldoor', '$rdoor')
    k.part(183, 'Smoked Lanterns', 2, '$slanterns', Pr('Front Panel', 'Back Panel', 'Left Door'), custom=True, attach=[LDOOR, RDOOR],
           mutex=MX_LANTERN)

    # Sack of coal: a lumpy black sack in the toy bag's place, coal spilling at the neck
    P = []
    rng = np.random.default_rng(666)
    cx, cy = 53.5, -2.0
    for i in range(22):
        a = rng.uniform(0, 2 * math.pi); h = rng.uniform(-8, 10)
        r = 8.5 * math.sqrt(max(0.05, 1 - (h / 12) ** 2))
        P.append((sphere((cx + math.cos(a) * r * 0.55, cy + h, math.sin(a) * r * 0.8), rng.uniform(3.4, 4.8), segs=8), fur, None))
    P.append((cyl((cx, cy + 11.0, 0), (0, 1, 0), 2.4, 2.5, segs=10), fur, None))
    P.append((torus((cx, cy + 12.0, 0), (0, 1, 0), 2.6, 0.6, segs=12, rsegs=5), blood, None))
    for i in range(10):
        P.append((sphere((cx + rng.uniform(-2, 2), cy + 14.0 + rng.uniform(0, 1.8), rng.uniform(-2, 2)), rng.uniform(0.7, 1.2), segs=6), coal, None))
    k.mesh('$scoal', P); c.mount('$scoal', '$pit')
    k.part(184, 'Sack of Coal', 2, '$scoal', Pr('Bag O Toys'), custom=True, attach=[LINING], mutex=MX_SACK)

    k.patch(BAG, mutex=MX_SACK)
    k.patch(FTOP, remove_dep=[194]); k.patch(BTOP, remove_dep=[197, 199, 182])
    k.patch(LDOOR, remove_dep=[195, 196, 198, 183]); k.patch(RDOOR, remove_dep=[195, 196, 198, 183])
    k.patch(BLF, remove_dep=[195]); k.patch(BRF, remove_dep=[195])
    k.patch(BOTTOM, remove_dep=[1094, 181]); k.patch(LINING, remove_dep=[184])
