"""Sleigh cabin extras (holiday thread, INTERIOR tab of Santa's Sleigh, full parts rule): the open sleigh's answer to
a car's floor mats, cup holder and gauges.

  Fur Floor Rug        a brown fur rug over the sled floor, from the front panel to Santa's sack
  Foot Warmer          an old cast-iron coal foot warmer with a wooden handle, on the floor by Santa's right boot
  Cocoa Mug Holder     a brass ring on the front panel with a red mug of cocoa and marshmallows
  Nice List Scroll     a rolled parchment on the front panel; the list is so long it hangs over the lip and curls
                       up on the floor (a quill tucked in the roll)

Their names carry the CABIN mark words of spec_santa, so interior.py's only_mark puts them on the INTERIOR tab.
Called last from spec_santa.build (ids after the cozy blanket and cushion). Car space (x front negative, y up,
z sideways); the front panel is $ftop, the sled floor $pit."""
import math
import numpy as np
import fitlib
from kitlib import rbox, tube, sweep, cyl as _cyl


def cyl(a, b, r, segs=16):
    """A closed cylinder from point a to point b."""
    d = np.subtract(b, a)
    n = float(np.linalg.norm(d))
    return _cyl(tuple(a), tuple(d / n), r, n, segs=segs)

PRICES = {"Fur Floor Rug": (4.0, 30.0), "Foot Warmer": (6.0, 45.0), "Cocoa Mug Holder": (3.0, 20.0),
          "Nice List Scroll": (3.0, 25.0)}
MARK_WORDS = ('rug', 'warmer', 'cocoa', 'nice list')


def _top(verts, x, z, r=1.5):
    """The highest point of a mesh near (x, z)."""
    q = verts[(np.abs(verts[:, 0] - x) < r) & (np.abs(verts[:, 2] - z) < r)]
    return float(q[:, 1].max())


def _add(k, c, made, name, node, pieces, mount):
    k.mesh(node, pieces)
    c.mount(node, mount)
    pid = fitlib.alloc_kit_id(fitlib.car_parts(c, k), 2, False)
    if pid >= 0:
        k.part(pid, name, 2, node, PRICES[name], custom=True)
        made.append(pid)


def build(k, c):
    cm = c.cm
    pit = cm.nodes['$pit'].reshape(-1, 3)
    ftop = cm.nodes['$ftop'].reshape(-1, 3)
    bag = cm.nodes['$bag'].reshape(-1, 3)
    fur = k.material('Brown Fur', (0.36, 0.24, 0.15))
    fur_tip = k.material('Fur Tips', (0.52, 0.38, 0.26))
    iron = k.material('Cast Iron', (0.13, 0.13, 0.14))
    ember = k.material('Coal Glow', (1.0, 0.36, 0.08))
    wood = k.material('Oak Handle', (0.50, 0.32, 0.16))
    brass = k.material('Brass', (0.80, 0.62, 0.24), env=True)
    mug = k.material('Mug Red', (0.70, 0.04, 0.07))
    cocoa = k.material('Cocoa', (0.30, 0.16, 0.08))
    white = k.material('Marshmallow', (0.97, 0.96, 0.93))
    parch = k.material('Parchment', (0.93, 0.86, 0.66))
    ink = k.material('Ink', (0.10, 0.08, 0.08))
    wax = k.material('Wax Seal', (0.66, 0.03, 0.05))
    quill = k.material('Quill', (0.96, 0.95, 0.92))
    made = []

    # the sled floor slopes down toward the back: its height along x from the pit's floor corners (|z| < 6)
    low = pit[(pit[:, 1] < float(pit[:, 1].min()) + 2.5) & (np.abs(pit[:, 2]) < 6)]
    xs = np.unique(low[:, 0].round(0))
    fys = [float(low[np.abs(low[:, 0] - x) < 1.0][:, 1].min()) for x in xs]

    def fy(x):
        return float(np.interp(x, xs, fys))

    x_front = float(pit[:, 0].min())           # the inside of the front panel
    x_back = float(bag[:, 0].min())            # Santa's sack sits behind him
    hw = float(np.abs(pit[:, 2]).max()) - 0.8  # just inside the side walls

    # ---- Fur Floor Rug: a thin pelt laid along the floor, wall to wall, from the front panel to the sack
    rw = hw + 0.6
    path = [(x, fy(x) + 0.02, 0) for x in np.linspace(x_front + 0.15, x_back - 0.5, 9)]
    P = [(sweep([(-rw, 0), (rw, 0), (rw, 0.28), (-rw, 0.28)], path, up=(0, 1, 0), smooth=True), fur, None)]
    for i in range(9):                          # tufts along the front edge, where it shows
        z = -hw + 1.2 + i * (2 * hw - 2.4) / 8
        y = fy(x_front + 1.4) + 0.25
        P.append((rbox((x_front + 0.7, y, z - 0.7), (x_front + 2.2, y + 0.3, z + 0.7), 0.15), fur_tip, None))
    _add(k, c, made, "Fur Floor Rug", '$cab_rug', P, '$pit')

    # ---- Foot Warmer: by Santa's boot, clear of his legs (|z| < 7 in the footwell)
    wx0, wx1, wz0, wz1 = x_front + 1.2, x_front + 5.6, 7.6, min(hw - 0.4, 11.4)
    wy0 = max(fy(wx0), fy(wx1)) + 0.3          # on the rug
    wy1 = wy0 + 2.6
    P = [(rbox((wx0, wy0, wz0), (wx1, wy1, wz1), 0.3, steps=2), iron, None)]
    for i in range(3):                          # the pierced lid: glowing slots
        x = wx0 + 1.0 + i * (wx1 - wx0 - 2.0) / 2
        P.append((rbox((x - 0.3, wy1 - 0.05, wz0 + 0.8), (x + 0.3, wy1 + 0.06, wz1 - 0.8), 0.05), ember, None))
    zc = (wz0 + wz1) / 2
    P.append((tube([(wx0 + 0.8, wy1, zc), (wx0 + 0.8, wy1 + 1.6, zc), (wx1 - 0.8, wy1 + 1.6, zc), (wx1 - 0.8, wy1, zc)],
                   0.22, segs=8, smooth=False), iron, None))
    P.append((cyl((wx0 + 1.2, wy1 + 1.6, zc), (wx1 - 1.2, wy1 + 1.6, zc), 0.45, segs=10), wood, None))
    _add(k, c, made, "Foot Warmer", '$cab_warmer', P, '$pit')

    # ---- Cocoa Mug Holder: on the front panel's flat top, outside the blanket's drape (|z| < 11.3)
    mx, mz = 8.0, 12.6
    top = _top(ftop, mx, mz)
    r = 1.05
    P = [(rbox((mx - 1.4, top - 0.1, mz - 1.4), (mx + 1.4, top + 0.25, mz + 1.4), 0.1), brass, None)]
    P.append((cyl((mx, top + 0.25, mz), (mx, top + 2.6, mz), r, segs=16), mug, None))
    P.append((cyl((mx, top + 2.45, mz), (mx, top + 2.62, mz), r - 0.12, segs=16), cocoa, None))
    for dx, dz in ((-0.35, -0.2), (0.35, 0.25), (0.0, 0.45)):
        P.append((rbox((mx + dx - 0.25, top + 2.6, mz + dz - 0.25), (mx + dx + 0.25, top + 2.95, mz + dz + 0.25), 0.08),
                  white, None))
    ring = [(mx + (r + 0.2) * math.cos(a), top + 1.2, mz + (r + 0.2) * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 17)]
    P.append((tube(ring, 0.14, segs=6, smooth=True), brass, None))
    P.append((tube([(mx - r, top + 2.0, mz), (mx - r - 0.9, top + 1.9, mz), (mx - r - 0.9, top + 0.9, mz), (mx - r, top + 0.8, mz)],
                   0.2, segs=6, smooth=True), mug, None))   # the mug's handle, toward the reindeer
    _add(k, c, made, "Cocoa Mug Holder", '$cab_cocoa', P, '$ftop')

    # ---- Nice List Scroll: the roll on the panel top at the other side, the list over the lip and down to the floor
    sz0, sz1 = -13.6, -11.5
    sx = 7.0
    top = _top(ftop, sx, (sz0 + sz1) / 2)
    ry = top + 0.75
    P = [(cyl((sx, ry, sz0 - 0.2), (sx, ry, sz1 + 0.2), 0.7, segs=14), parch, None)]
    for z in (sz0 - 0.35, sz1 + 0.35):           # the rod's brass knobs
        P.append((cyl((sx, ry, z - 0.15), (sx, ry, z + 0.15), 0.45, segs=10), brass, None))
    lip = float(ftop[:, 0].max())
    path = [(sx + 0.5, top + 0.05), (lip - 2.0, _top(ftop, lip - 2.0, (sz0 + sz1) / 2) + 0.05), (lip + 0.15, top - 2.5),
            (lip + 0.25, fy(lip) + 3.0), (lip + 0.6, fy(lip + 0.6) + 0.8), (lip + 2.6, fy(lip + 2.6) + 0.6)]
    for (xa, ya), (xb, yb) in zip(path, path[1:]):
        lo = (min(xa, xb) - 0.06, min(ya, yb) - 0.06, sz0)
        hi = (max(xa, xb) + 0.06, max(ya, yb) + 0.06, sz1)
        P.append((rbox(lo, hi, 0.03), parch, None))
    P.append((cyl((lip + 2.6, fy(lip + 2.6) + 1.25, sz0), (lip + 2.6, fy(lip + 2.6) + 1.25, sz1), 0.65, segs=12), parch, None))  # the curl
    for i in range(7):                            # names on the list, on the hanging part (facing Santa, +x)
        y = top - 3.6 - i * 1.4
        if y < fy(lip) + 1.4:
            break
        P.append((rbox((lip + 0.32, y, sz0 + 0.3), (lip + 0.38, y + 0.18, sz1 - 0.3 - 0.4 * (i % 3)), 0.0), ink, None))
    P.append((cyl((lip + 0.3, top - 2.9, (sz0 + sz1) / 2), (lip + 0.5, top - 2.9, (sz0 + sz1) / 2), 0.45, segs=10), wax, None))
    P.append((tube([(sx - 0.4, ry + 0.3, sz1 - 0.2), (sx - 2.0, ry + 2.2, sz1 + 0.5), (sx - 3.4, ry + 4.2, sz1 + 0.9)],
                   0.18, segs=6, smooth=True), quill, None))
    _add(k, c, made, "Nice List Scroll", '$cab_list', P, '$ftop')
    return made
