"""The Sleigh's own stock systems (2026-12-14, parts pick A5): the Sleigh had fun upgrades but almost nothing to
repair, so the December Sleigh jobs get real work: Rudolph's Nose Lamp, Left/Right Runner Brake on the skis, the
Lantern Battery under the seat, the Harness bar the reins hook to, the Nav Compass on the front panel and the
Booster Fuel Cells under the back. Stock kit parts (Enhanced only), ids 2330-2337, each with 2+ bolts on its own
surface; the part it sits on waits for it to come off. Car space: x front negative (the reindeer pull toward -x)."""
import numpy as np
from kitlib import cyl, sphere, rbox

NOSE, LBRAKE, RBRAKE, BATTERY, HARNESS, COMPASS, CELLS = 2330, 2331, 2332, 2333, 2334, 2335, 2336
RUDOLF, REINS, LINING, FTOP, BOTTOM, LSKI, RSKI = 9, 10, 118, 107, 109, 1001, 1002
LANTERNS, LCANDY, RCANDY = 191, 1090, 1091


def _tris(*pcs):
    return np.concatenate([np.asarray(p, float).reshape(-1, 3) for p in pcs])


def _bolts(V, want):
    """The mesh vertex nearest each wanted spot: bolts sit on the part's own surface."""
    V = np.asarray(V, float).reshape(-1, 3)
    return [[float(v) for v in V[np.argmin(((V - np.asarray(w)) ** 2).sum(1))]] for w in want]


def add(k, c):
    cm = c.cm
    red = k.material('NoseRed', (0.90, 0.06, 0.06))
    brass = k.material('Brass', (0.80, 0.62, 0.22), env=True)
    leather = k.material('Leather', (0.30, 0.15, 0.07))
    iron = k.material('Iron', (0.22, 0.22, 0.24))
    glass = k.material('Glass', (0.75, 0.85, 0.90))
    green = k.material('Holly Green', (0.07, 0.42, 0.12))
    tank = k.material('Fuel Red', (0.72, 0.10, 0.08))
    made = []

    # ---- Rudolph's Nose Lamp: a red bulb on the lead reindeer's nose (its farthest point forward)
    R = cm.nodes['#rudo'].reshape(-1, 3)
    tip = R[np.argmin(R[:, 0])]
    b = tip + np.array([-0.9, 0, 0])
    nose = _tris(sphere(tuple(b), 2.2, segs=14), cyl(tuple(b + (1.6, 0, 0)), (1, 0, 0), 1.2, 1.4))
    k.mesh('$rudnose', [(sphere(tuple(b), 2.2, segs=14), red, None), (cyl(tuple(b + (1.6, 0, 0)), (1, 0, 0), 1.2, 1.4), brass, None)])
    c.mount('$rudnose', '#rudo')
    k.part(NOSE, "Rudolph's Nose Lamp", 2, '$rudnose', (5, 40), attach=[RUDOLF],
           bolts=_bolts(nose, [b + (1.6, 1.0, 0), b + (1.6, -1.0, 0)]))
    k.patch(RUDOLF, remove_dep=[NOSE])
    made.append(NOSE)

    # ---- Runner brakes: an iron shoe on top of each ski toward the back, with a lever up to the body side
    for pid, ski, node, z in ((LBRAKE, LSKI, '^lski', -11.2), (RBRAKE, RSKI, '^rski', 11.4)):
        x = 62.0
        y = c.top_y(x, z, names=[node])
        if y is None:
            continue
        shoe = rbox((x - 4, y, z - 2.2), (x + 4, y + 2.6, z + 2.2), r=0.6)
        lever = rbox((x - 0.8, y + 2.6, z - 0.8), (x + 0.8, y + 9.0, z + 0.8), r=0.3)
        mesh = '^lbrake' if pid == LBRAKE else '^rbrake'
        k.mesh(mesh, [(shoe, iron, None), (lever, iron, None)])
        c.mount(mesh, node)
        side = 'Left' if pid == LBRAKE else 'Right'
        cand = LCANDY if pid == LBRAKE else RCANDY
        k.part(pid, f'{side} Runner Brake', 3, mesh, (15, 110), attach=[ski],
               bolts=_bolts(shoe, [(x - 3, y + 2.6, z), (x + 3, y + 2.6, z)]))
        k.patch(ski, remove_dep=[pid])
        for p in k.parts:   # the candy cane runner stands for the ski: it waits for the brake too
            if p['id'] == cand and pid not in p['remove']:
                p['remove'].append(pid)
        made.append(pid)

    # ---- Lantern Battery: a box on the sled floor under the seat, right side
    x, z = 30.0, 9.0
    y = c.top_y(x, z, names=['$pit'], start=0.0)
    if y is not None:
        box = rbox((x - 4, y, z - 3), (x + 4, y + 5.5, z + 3), r=0.5)
        posts = _tris(cyl((x - 2, y + 5.5, z), (0, 1, 0), 0.7, 0.9), cyl((x + 2, y + 5.5, z), (0, 1, 0), 0.7, 0.9))
        k.mesh('$sbattery', [(box, green, None), (posts, brass, None)])
        c.mount('$sbattery', '$pit')
        k.part(BATTERY, 'Lantern Battery', 2, '$sbattery', (10, 80), attach=[LINING],
               bolts=_bolts(box, [(x - 3.5, y + 5.5, z - 2.5), (x + 3.5, y + 5.5, z + 2.5)]))
        k.patch(LINING, remove_dep=[BATTERY])
        for p in k.parts:   # the lanterns run off it
            if p['id'] == LANTERNS and BATTERY not in p['attach']:
                p['attach'].append(BATTERY)
        made.append(BATTERY)

    # ---- Harness: a leather-wrapped bar across the sleigh's nose, where the reins hook on
    F = cm.nodes['$ftop'].reshape(-1, 3)
    y = 3.0
    hx = c.hit_x(y, 0.0, -60.0, names=['$ftop'])   # the panel's face at the bar's height
    x = (hx if hx is not None else float(F[:, 0].min())) - 0.9
    bar = cyl((x, y, -12.5), (0, 0, 1), 1.0, 25.0)
    rings = _tris(cyl((x - 1.0, y, -8.0), (1, 0, 0), 1.4, 0.6), cyl((x - 1.0, y, 8.0), (1, 0, 0), 1.4, 0.6))
    k.mesh('#harness', [(bar, leather, None), (rings, brass, None)])
    c.mount('#harness', '$ftop')
    k.part(HARNESS, 'Harness', 1, '#harness', (20, 150), attach=[FTOP],
           bolts=_bolts(bar, [(x + 1.0, y, -10.0), (x + 1.0, y, 10.0)]))
    k.patch(REINS, remove_dep=[HARNESS])
    made.append(HARNESS)

    # ---- Nav Compass: a brass binnacle on top of the front panel
    x, z = 9.0, 0.0
    y = c.top_y(x, z, names=['$ftop'])
    if y is not None:
        base = cyl((x, y - 0.2, z), (0, 1, 0), 2.6, 1.6)
        dome = sphere((x, y + 1.6, z), 1.9, segs=12)
        k.mesh('$compass', [(base, brass, None), (dome, glass, None)])
        c.mount('$compass', '$ftop')
        k.part(COMPASS, 'Nav Compass', 1, '$compass', (10, 90), attach=[FTOP],
               bolts=_bolts(base, [(x - 2.2, y + 1.4, z), (x + 2.2, y + 1.4, z)]))
        made.append(COMPASS)
    k.patch(FTOP, remove_dep=[HARNESS] + ([COMPASS] if COMPASS in made else []))

    # ---- Booster Fuel Cells: two red tanks on the bottom paneling under the back
    x = 76.0
    cells, tops = [], []
    for z in (-6.0, 6.0):
        y = c.top_y(x, z, names=['$bottom'], start=4.0)
        if y is None:
            cells = []
            break
        cells.append(cyl((x, y, z), (0, 1, 0), 3.2, 8.0, fillet=1.0))
        tops.append((x, y + 8.0, z))
    if cells:
        T = _tris(*cells)
        k.mesh('$fuelcells', [(T, tank, None)])
        c.mount('$fuelcells', '$bottom')
        k.part(CELLS, 'Booster Fuel Cells', 2, '$fuelcells', (40, 300), attach=[BOTTOM], bolts=_bolts(T, tops))
        k.patch(BOTTOM, remove_dep=[CELLS])
        made.append(CELLS)
    return made
