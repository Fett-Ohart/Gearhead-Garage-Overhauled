"""The rare vehicles' bikes (shop growth Phase 7, V23-V26): four prewar and postwar legends on the bike builders
(bikes_types.cruiser / standard), built to the line-up's quality. Never random (car.json unlock "secret": story events
and one-off characters bring them). Shipped by ship_bikes.py with ids 590-593.
Real sizes, 64 units per meter. Run: python3 -I bikes_rare.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import cruiser, standard, shape, tally, DARK, CHROME, BLACK  # noqa: E402
from parts import G  # noqa: E402

INDIAN_RED = (0.55, 0.06, 0.05)


def _recolor(m, parts, color):
    for p in m.pieces:
        if p.get("part") in parts or p["name"] in parts:
            p["color"] = list(color)
            p.pop("paint", None)


def vincent_black_shadow():
    """1949 Vincent Black Shadow (Series C): the fastest production bike of its day, 998 cc 50-degree V-twin with
    the engine as the frame's backbone, black-enameled crankcases, 21/20 in. wire wheels, the big 150 mph
    speedometer, Girdraulic fork, chrome mudguards on a black bike. Wheelbase 1.43 m."""
    s = shape(axf=46, axr=-46, Rf=21.5, Rr=21.0, wf=4.5, wr=5.5, head=(30, G + 72), rake=27, seat=(-24, G + 56),
              pivot=(-12, G + 26), crank=(2, G + 26), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="flat", seat_style="dual", kick=True, starter=False)
    m = standard("1949 Vincent Black Shadow", "vtwin", s, motor="ltwin", exhaust="twin", fenders="chrome")
    _recolor(m, ("Front Cylinder", "Rear Cylinder", "Crankcase", "Engine Cases"), (0.06, 0.06, 0.07))
    return m


def indian_chief():
    """1946 Indian Chief: the postwar Chief with the deep skirted fenders, girder fork, the war bonnet lamp on the
    front fender, 74 cu in flathead V-twin, sprung solo saddle, Indian Red. Wheelbase 1.57 m."""
    s = shape(axf=51, axr=-50, Rf=21.0, Rr=21.0, wf=7.5, wr=7.5, head=(30, G + 70), rake=29, seat=(-26, G + 54),
              pivot=(-13, G + 24), crank=(2, G + 25), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="fatbob", bars="pullback", seat_style="solo", floorboards=True, kick=True)
    m = cruiser("1946 Indian Chief", "vtwin", s, exhaust="shorty", fenders=((14, -20, 200), (16, -15, 200)),
                fork_style="springer", oil_chrome=False)
    return m


def brough_superior_ss100():
    """1938 Brough Superior SS100: "the Rolls-Royce of motorcycles", T. E. Lawrence's bike, each one guaranteed at
    100 mph. A JAP 990 cc V-twin, the nickel-plated saddle tank, Castle fork, wire wheels with a big front drum,
    upswept fishtail pipes. Wheelbase 1.48 m."""
    s = shape(axf=48, axr=-47, Rf=21.0, Rr=21.0, wf=4.5, wr=5.0, head=(30, G + 70), rake=28, seat=(-26, G + 54),
              pivot=(-12, G + 24), crank=(2, G + 25), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="flat", seat_style="solo", kick=True, starter=False)
    m = standard("1938 Brough Superior SS100", "vtwin", s, motor="ltwin", exhaust="twin", fenders="paint")
    _recolor(m, ("Fuel Tank",), (0.78, 0.78, 0.80))
    return m


def harley_knucklehead():
    """1936 Harley-Davidson EL Knucklehead: the first overhead-valve Big Twin, the rocker covers like knuckles,
    springer fork, teardrop tank with the dash on top, sprung solo saddle, 18 in. wire wheels. Wheelbase 1.50 m."""
    s = shape(axf=49, axr=-48, Rf=20.5, Rr=20.5, wf=6.0, wr=6.5, head=(30, G + 70), rake=29, seat=(-26, G + 54),
              pivot=(-13, G + 24), crank=(2, G + 25), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="pullback", seat_style="solo", kick=True, starter=False)
    return cruiser("1936 Harley-Davidson Knucklehead", "vtwin", s, exhaust="shorty",
                   fenders=((10, 5, 175), (12, 0, 185)), fork_style="springer", oil_chrome=True)


# (folder, save id, min skill (1 = Handy), builder)
BIKES = [
    ("vincent_black_shadow", 590, 3, vincent_black_shadow),
    ("indian_chief_1946", 591, 2, indian_chief),
    ("brough_superior_ss100", 592, 3, brough_superior_ss100),
    ("harley_knucklehead_1936", 593, 2, harley_knucklehead),
]
SECRET = {b[0] for b in BIKES}

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces", tally(m))
