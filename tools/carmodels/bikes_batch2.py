"""Bike batch 2: cruisers, choppers, baggers and the police bike (bikes_types.cruiser). Real sizes, 64 units per meter.
Run: python3 -I bikes_batch2.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import cruiser, shape, tally, DARK, CHROME, BLACK  # noqa: E402
from parts import G  # noqa: E402


def sportster883():
    """2004 Harley-Davidson Sportster 883: 883 cc Evolution twin, rubber mounted, peanut tank, 19/16 in. wire wheels,
    staggered shorty duals, drag bars. Wheelbase 1.52 m."""
    s = shape(axf=49, axr=-48, Rf=21.2, Rr=20.6, wf=5.5, wr=8, head=(30, G + 74), rake=30, seat=(-26, G + 56),
              pivot=(-13, G + 24), crank=(2, G + 26), spokes=(40, 40), front_brake="disc", rear_brake="disc",
              tank="teardrop", bars="flat")
    return cruiser("2004 Harley-Davidson Sportster 883", "vtwin", s, exhaust="staggered", fenders=((8, 30, 140), (11, 15, 165)))


def fatboy():
    """2005 Harley-Davidson Fat Boy: Twin Cam 88B, solid cast disc wheels 16/16 in., shotgun duals, fat bob tank,
    floorboards, softail (hidden shocks), wide valanced fenders. Wheelbase 1.63 m."""
    s = shape(axf=53, axr=-51, Rf=20.8, Rr=21, wf=8.5, wr=9.5, head=(31, G + 72), rake=32, seat=(-28, G + 54),
              pivot=(-14, G + 22), crank=(2, G + 25), spokes=(0, 0), rim=CHROME, front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="pullback", floorboards=True, shocks="hidden")
    return cruiser("2005 Harley-Davidson Fat Boy", "vtwin", s, exhaust="shotgun", fenders=((12, 8, 168), (15, 0, 180)),
                   oil_chrome=True, belt=True)


def shadow_vlx():
    """2005 Honda Shadow VLX 600: 583 cc 52-degree V-twin (black finish), 19/16 in. wire wheels, low seat, staggered
    duals. Wheelbase 1.605 m."""
    s = shape(axf=52, axr=-50, Rf=21.0, Rr=20.4, wf=5.5, wr=7.5, head=(30, G + 70), rake=34, seat=(-26, G + 52),
              pivot=(-13, G + 22), crank=(2, G + 24), spokes=(36, 36), front_brake="disc", rear_brake="drum",
              tank="teardrop", bars="pullback")
    return cruiser("2005 Honda Shadow VLX 600", "vtwin", s, exhaust="staggered", fenders=((10, 15, 158), (13, 0, 178)),
                   engine_color=(0.15, 0.15, 0.16))


def vstar650():
    """2006 Yamaha V-Star 650 Custom: 649 cc 70-degree air-cooled V-twin, 18/15 in. wire wheels, shaft drive look,
    staggered duals, pullback bars. Wheelbase 1.625 m."""
    s = shape(axf=53, axr=-51, Rf=20.5, Rr=19.8, wf=6, wr=8, head=(31, G + 71), rake=35, seat=(-27, G + 52),
              pivot=(-13, G + 22), crank=(2, G + 24), spokes=(40, 40), front_brake="disc", rear_brake="drum",
              tank="teardrop", bars="pullback", floorboards=True)
    return cruiser("2006 Yamaha V-Star 650 Custom", "vtwin", s, exhaust="staggered", fenders=((10, 12, 160), (14, 0, 180)),
                   backrest=True)


def rebel250():
    """2005 Honda Rebel 250: 234 cc parallel twin, the small beginner cruiser, 18/15 in. wire wheels, drums front and
    back, twin pipes. Wheelbase 1.45 m."""
    s = shape(axf=47, axr=-46, Rf=19.5, Rr=18.6, wf=5, wr=6.5, head=(28, G + 66), rake=31, seat=(-24, G + 50),
              pivot=(-12, G + 22), crank=(2, G + 23), spokes=(36, 36), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="pullback")
    return cruiser("2005 Honda Rebel 250", "ptwin", s, exhaust="staggered", fenders=((8, 25, 150), (10, 10, 170)),
                   engine_color=(0.15, 0.15, 0.16))


def m109r():
    """2007 Suzuki Boulevard M109R: 1783 cc liquid-cooled V-twin, radiator, inverted fork, cast wheels with a 240
    rear tire, single shock, drag bars, short fenders. Wheelbase 1.71 m."""
    s = shape(axf=55, axr=-54, Rf=21.0, Rr=22.0, wf=8, wr=15, head=(31, G + 72), rake=33, seat=(-28, G + 55),
              pivot=(-14, G + 24), crank=(2, G + 26), wheels="cast", spokes=(5, 5), front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="flat", shocks="mono", usd=True)
    return cruiser("2007 Suzuki Boulevard M109R", "vtwin", s, exhaust="staggered", fenders=((9, 40, 140), (17, 30, 160)),
                   radiator=True, engine_color=(0.15, 0.15, 0.16), strut=False)


def softail_springer():
    """2008 Harley-Davidson Softail Springer: springer front end, 21 in. wire front wheel, 16 in. rear, hidden
    shocks, fat bob tank, staggered duals. Wheelbase 1.635 m."""
    s = shape(axf=54, axr=-51, Rf=22.5, Rr=20.8, wf=4.5, wr=8.5, head=(32, G + 74), rake=32, seat=(-28, G + 54),
              pivot=(-14, G + 22), crank=(2, G + 25), spokes=(40, 40), front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="pullback", shocks="hidden")
    return cruiser("2008 Harley-Davidson Softail Springer", "vtwin", s, exhaust="staggered", fenders=((6, 40, 135), (13, 5, 175)),
                   fork_style="springer", oil_chrome=True)


def chopper():
    """1970 custom chopper on a Shovelhead: raked and stretched (40 degrees), long fork, skinny 21 in. front, ape
    hangers, king-and-queen seat, peanut tank, rigid look, shotgun pipes. Wheelbase 1.90 m."""
    s = shape(axf=66, axr=-56, Rf=22.5, Rr=21.5, wf=4, wr=9, head=(40, G + 80), rake=42, seat=(-26, G + 54),
              pivot=(-14, G + 22), crank=(2, G + 25), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="ape", shocks="hidden", kick=True, chrome_oil=True)
    return cruiser("1970 Custom Chopper", "vtwin", s, exhaust="shotgun", fenders=((5, 50, 120), (11, 30, 150)),
                   oil_chrome=True)


def electra_glide():
    """2005 Harley-Davidson Electra Glide Classic: the full dresser, batwing fairing with windshield, hard saddlebags,
    tour pack with backrest, floorboards, engine guard, 16 in. wire wheels, true duals. Wheelbase 1.613 m."""
    s = shape(axf=52, axr=-51, Rf=20.8, Rr=20.8, wf=6.5, wr=7.5, head=(31, G + 72), rake=26, seat=(-28, G + 56),
              pivot=(-14, G + 24), crank=(2, G + 26), spokes=(40, 40), front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="pullback", floorboards=True)
    return cruiser("2005 Harley-Davidson Electra Glide Classic", "vtwin", s, exhaust="shotgun",
                   fenders=((11, 5, 170), (14, 0, 180)), batwing=True, bags=True, tour_pack=True, guard=True)


def electra_glide_police():
    """2006 Harley-Davidson Electra Glide Police: the dresser in police trim: pursuit lights, siren, radio box in
    place of the tour pack, cast wheels, white paint. Wheelbase 1.613 m."""
    s = shape(axf=52, axr=-51, Rf=20.8, Rr=20.8, wf=6.5, wr=7.5, head=(31, G + 72), rake=26, seat=(-28, G + 56),
              pivot=(-14, G + 24), crank=(2, G + 26), wheels="cast", spokes=(6, 6), front_brake="disc", rear_brake="disc",
              tank="fatbob", bars="pullback", floorboards=True)
    return cruiser("2006 Harley-Davidson Electra Glide Police", "vtwin", s, exhaust="shotgun",
                   fenders=((11, 5, 170), (14, 0, 180)), batwing=True, bags=True, police=True, guard=True)


# (folder, save id, min skill (1 = Handy), builder)
BIKES = [
    ("hd_sportster_883", 504, 1, sportster883),
    ("hd_fat_boy", 505, 2, fatboy),
    ("honda_shadow_vlx", 506, 1, shadow_vlx),
    ("yamaha_vstar_650", 507, 1, vstar650),
    ("honda_rebel_250", 508, 1, rebel250),
    ("suzuki_m109r", 509, 3, m109r),
    ("hd_softail_springer", 510, 2, softail_springer),
    ("custom_chopper", 511, 3, chopper),
    ("hd_electra_glide", 512, 3, electra_glide),
    ("hd_electra_glide_police", 513, 3, electra_glide_police),
]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
