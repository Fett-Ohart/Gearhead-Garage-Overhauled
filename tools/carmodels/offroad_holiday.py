"""Holiday buggies (car kind, buggy range 470-479, "enhanced"): the Easter Bunny's Bunny Buggy (holiday pick V2, J2).
A Meyers Manx-style tub in carrot orange with a green canvas "hutch" top on four posts and a wicker egg basket on
the rear deck; Bunny Ears and a Bunny Tail are its own bolt-ons. Shipped by ship_offroad.py (module list).
Run: python3 -I offroad_holiday.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import offroad_buggies  # noqa: E402
import offroad_colors  # noqa: E402
from offroad_buggies import buggy, buggy_upgrades, buggy_rules  # noqa: E402
from offroadkit import CHROME, BODY, tally  # noqa: E402

CANVAS = (0.22, 0.52, 0.20)      # spring-green hutch top
POST = (0.92, 0.90, 0.84)
WICKER = (0.70, 0.52, 0.28)
WICKER_DARK = (0.52, 0.36, 0.18)
GRASS = (0.45, 0.78, 0.30)       # the basket's paper grass
EGGS = [(0.98, 0.70, 0.78), (0.62, 0.84, 0.95), (0.99, 0.90, 0.45), (0.74, 0.62, 0.90), (0.62, 0.90, 0.70)]
BUNNY = (0.97, 0.96, 0.94)
BUNNY_PINK = (0.96, 0.66, 0.74)
ROOF_Y = 50.0

offroad_buggies.BUGGY_PRICES.update({"Hutch Top": (40, 220), "Egg Basket": (8, 45), "Bunny Ears": (2, 14), "Bunny Tail": (1, 8)})
offroad_buggies.BUGGY_BOLTS.update({"Hutch Top": 4, "Egg Basket": 2, "Bunny Ears": 2, "Bunny Tail": 2})


def _hutch(m):
    """The canvas top on four posts set into the tub sides, with a scalloped valance front and back."""
    x0, x1, z = 30.0, -40.0, 37.0
    for side, sz in (("Left", 1), ("Right", -1)):
        for nm, x, base in (("Front", x0, -1.5), ("Rear", x1, 3.5)):
            m.tube(f"{side} Hutch {nm} Post", [(x, base, sz * z), (x, ROOF_Y - 1, sz * z)], 1.6, POST, region=BODY, part="Hutch Top")
    m.box("Hutch Canvas", ((x0 + x1) / 2, ROOF_Y, 0), (x0 - x1 + 12, 2.0, 2 * z + 6), CANVAS, region=BODY, edge=0.8, part="Hutch Top")
    m.box("Hutch Ridge", ((x0 + x1) / 2, ROOF_Y + 2.2, 0), (x0 - x1 + 8, 2.6, 10), CANVAS, region=BODY, edge=1.0, part="Hutch Top")
    for nm, x in (("Front", x0 + 6), ("Rear", x1 - 6)):
        for k in range(7):  # scallops
            zz = (k - 3) * (2 * z + 4) / 7
            m.add(f"Hutch {nm} Scallop {k + 1}", "Ball", (x, ROOF_Y - 2.6, zz), (1.2, 4.0, (2 * z + 4) / 7 * 0.92), CANVAS, region=BODY,
                  smooth=True, part="Hutch Top")


def _basket(m):
    """A wicker basket of painted eggs on the rear deck behind the seats (deck top ~4 at x -45)."""
    x, y0 = -44.0, 3.4
    m.box("Egg Basket Body", (x, y0 + 4.5, 0), (10, 9, 24), WICKER, region=BODY, edge=1.6, part="Egg Basket")
    for k in range(3):
        m.box(f"Egg Basket Weave {k + 1}", (x, y0 + 2 + k * 3, 0), (10.4, 0.8, 24.4), WICKER_DARK, region=BODY, edge=0.3, part="Egg Basket")
    m.box("Egg Basket Grass", (x, y0 + 9.2, 0), (8.6, 1.2, 22.4), GRASS, region=BODY, edge=0.4, part="Egg Basket")
    for k, zz in enumerate((-8, -4, 0, 4, 8)):
        m.add(f"Basket Egg {k + 1}", "Ball", (x + (1.5 if k % 2 else -1.5), y0 + 11.4, zz), (3.4, 4.4, 3.4), EGGS[k], region=BODY,
              smooth=True, part="Egg Basket")
    m.tube("Egg Basket Handle", [(x, y0 + 8.6, 11.5), (x, y0 + 17, 8), (x, y0 + 19.5, 0), (x, y0 + 17, -8), (x, y0 + 8.6, -11.5)], 0.9,
           WICKER_DARK, region=BODY, part="Egg Basket")


def _bunny_bits(m):
    """Bunny Ears on the hutch top, a Bunny Tail hanging from its back valance."""
    x, y = -2.0, ROOF_Y + 3.4
    m.box("Bunny Ear Band", (x, y + 0.2, 0), (4, 1.2, 14), BUNNY_PINK, region=BODY, edge=0.5, part="Bunny Ears")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Bunny Ear", "Ball", (x, y + 10.0, sz * 4.4), (4.4, 19, 6.0), BUNNY, rot=(sz * 14, 0, 0), region=BODY, smooth=True,
              part="Bunny Ears")
        m.add(f"{side} Bunny Ear Inside", "Ball", (x + 1.9, y + 10.4, sz * 4.6), (1.0, 14.5, 3.4), BUNNY_PINK, rot=(sz * 14, 0, 0), region=BODY,
              smooth=True, part="Bunny Ears")
    m.add("Bunny Tail Puff", "Ball", (-50.0, ROOF_Y - 2.0, 0), (7.0, 7.0, 7.0), BUNNY, region=BODY, smooth=True, part="Bunny Tail")


def bunny_buggy():
    """The Easter Bunny's egg buggy: a fiberglass Manx-style tub on a short VW pan, flat four out back, a canvas hutch
    top and an egg basket. Easter story (jobs 1550-1552) and Easter auctions."""
    m = buggy("Bunny Buggy", dict(style="manx", wb=130, R=19.5, Rr=23, wf=11, wr=17, tf=41, tr=44, width=40, rim_style="cast",
                                  rim_color=CHROME, tread="slick", rear_tread="knobby"))
    _hutch(m)
    _basket(m)
    ups = buggy_upgrades(m)
    m.pieces = [p for p in m.pieces if p.get("part") != "Full Roll Cage"]  # the hutch top is its roof
    ups = [u for u in ups if u != "Full Roll Cage"]
    _bunny_bits(m)
    rules = buggy_rules(m, ups + ["Bunny Ears", "Bunny Tail"])
    for part, kind, names in (("Hutch Top", "remove", ["Bunny Ears", "Bunny Tail"]), ("Bunny Ears", "attach", ["Hutch Top"]),
                              ("Bunny Tail", "attach", ["Hutch Top"]), ("Egg Basket", "attach", ["Body Tub"]),
                              ("Body Tub", "remove", ["Egg Basket", "Hutch Top"]), ("Hutch Top", "attach", ["Body Tub"])):
        lst = rules[part].setdefault(kind, [])
        lst.extend(n for n in names if n not in lst)
    rules["Hutch Top"]["bolts"] = [[30.0, -0.4, 37.0], [30.0, -0.4, -37.0], [-40.0, 4.6, 37.0], [-40.0, 4.6, -37.0]]  # post feet
    rules["Egg Basket"]["bolts"] = [[-38.8, 6.0, 9.0], [-38.8, 6.0, -9.0]]
    rules["Bunny Ears"]["bolts"] = [[-2.0, ROOF_Y + 4.3, 5.0], [-2.0, ROOF_Y + 4.3, -5.0]]
    rules["Bunny Tail"]["bolts"] = [[-50.0, ROOF_Y + 1.4, 1.2], [-50.0, ROOF_Y + 1.4, -1.2]]
    return m


offroad_colors.COLORS["bunny_buggy"] = [9, 18, 10]       # Safety Orange (carrot), Kelly Green, Dusty Rose
if not hasattr(offroad_colors, "MONTHS"):
    offroad_colors.MONTHS = {}
offroad_colors.MONTHS["bunny_buggy"] = [3, 4]             # Easter season

VEHICLES = [
    ("bunny_buggy", 479, 1, bunny_buggy),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
