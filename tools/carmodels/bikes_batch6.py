"""Bike batch 6: scooters and step-throughs, the sidecar rig and the trike (bikes_types.scooter, sidecar_rig, trike).
Real sizes, 64 units per metre. Run: python3 -I bikes_batch6.py <out dir>
Engine sounds: scooters use the two-stroke takes (small and buzzy), the Ural boxer the ptwin takes."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import scooter, sidecar_rig, trike, shape, tally, DARK, SILVER, BLACK  # noqa: E402
from parts import G  # noqa: E402


def vespa_gts():
    """2008 Vespa GTS 250 i.e.: 244 cc liquid-cooled single in a swing-arm unit under steel side cowls, 12 in. wheels,
    leg shield with the horn grille, headset light. Wheelbase 1.37 m."""
    s = shape(axf=44, axr=-44, Rf=15.0, Rr=15.0, wf=7.5, wr=8.5, head=(34, G + 60), rake=27, seat=(-20, G + 44),
              pivot=(-10, G + 18), crank=(-14, G + 13), wheels="cast", spokes=(5, 5), front_brake="disc", rear_brake="drum",
              frame_color=SILVER, bars="flat", floor=G + 18)
    return scooter("2008 Vespa GTS 250", "twostroke", s, style="vespa")


def ruckus():
    """2005 Honda Ruckus: 49 cc four-stroke on a bare tube frame, fat 10 in. tyres, twin square lamps: the scooter
    everyone customises. Wheelbase 1.24 m."""
    s = shape(axf=40, axr=-40, Rf=15.3, Rr=15.6, wf=7.7, wr=8.3, head=(28, G + 56), rake=28, seat=(-16, G + 42),
              pivot=(-8, G + 18), crank=(-12, G + 13), wheels="cast", spokes=(6, 6), front_brake="drum", rear_brake="drum",
              frame_color=BLACK, bars="flat", floor=G + 17, red_spring=True)
    return scooter("2005 Honda Ruckus", "twostroke", s, style="ruckus")


def super_cub():
    """1966 Honda Super Cub C100: 50 cc horizontal OHV single, pressed-steel step-through, white leg shield, 17 in.
    wire wheels, solo saddle and rack. The best-selling motor vehicle ever. Wheelbase 1.18 m."""
    s = shape(axf=38, axr=-38, Rf=17.5, Rr=17.5, wf=4.5, wr=4.5, head=(26, G + 58), rake=27, seat=(-18, G + 46),
              pivot=(-10, G + 22), crank=(0, G + 18), spokes=(36, 36), front_brake="drum", rear_brake="drum",
              frame_color=(0.15, 0.30, 0.55), bars="flat", floor=G + 22, kick=True, starter=False)
    return scooter("1966 Honda Super Cub C100", "twostroke", s, style="cub")


def ural():
    """2008 Ural Gear-Up: 749 cc boxer twin, shaft drive, 19 in. wire wheels, a sidecar with a spare wheel on the
    right. Wheelbase 1.49 m, track 1.1 m."""
    s = shape(axf=48, axr=-47, Rf=21.9, Rr=21.9, wf=6.5, wr=6.5, head=(30, G + 76), rake=28, seat=(-26, G + 58),
              pivot=(-12, G + 28), crank=(6, G + 26), spokes=(36, 36), front_brake="disc", rear_brake="drum",
              frame_color=BLACK, swingarm_color=BLACK, tank="teardrop", seat_style="dual", bars="pullback")
    return sidecar_rig("2008 Ural Gear-Up", "ptwin", s)


def tri_glide():
    """2010 Harley-Davidson Tri Glide Ultra: the Electra Glide's front half with a batwing fairing, a car-like rear
    body and trunk, two 15 in. car tyres on a solid axle. Wheelbase 1.67 m, rear track 1.12 m."""
    s = shape(axf=54, axr=-53, Rf=20.5, Rr=20.7, wf=7, wr=13, head=(32, G + 72), rake=29, seat=(-26, G + 54),
              pivot=(-14, G + 24), crank=(2, G + 26), wheels="cast", spokes=(6, 6), front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="pullback", floorboards=True, rim=None, track=72)
    return trike("2010 Harley-Davidson Tri Glide Ultra", "vtwin", s)


BIKES = [
    ("vespa_gts250", 537, 1, vespa_gts),
    ("honda_ruckus", 538, 1, ruckus),
    ("honda_super_cub", 539, 1, super_cub),
    ("ural_gear_up", 540, 2, ural),
    ("hd_tri_glide", 541, 3, tri_glide),
]
UPRIGHT = {"ural_gear_up", "hd_tri_glide"}

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
