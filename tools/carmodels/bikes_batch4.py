"""Bike batch 4: sport bikes, 600s, litre bikes and the speed king (bikes_types.sport). Real sizes, 64 units per
metre. Run: python3 -I bikes_batch4.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import sport, shape, tally, DARK, SILVER, BLACK  # noqa: E402
from parts import G  # noqa: E402

SPORT = dict(wheels="cast", front_brake="disc", rear_brake="disc", frame="diamond", tank="sport", seat_style="sport",
             bars="clipon", usd=True)


def zx6r():
    """2005 Kawasaki Ninja ZX-6R: 636 cc liquid-cooled four, sharp twin-headlight nose with ram air, inverted fork,
    17 in. cast wheels, side can. Wheelbase 1.40 m."""
    s = shape(axf=45, axr=-45, Rf=19.0, Rr=20.0, wf=7.5, wr=11.5, head=(29, G + 70), rake=24, seat=(-24, G + 58),
              pivot=(-11, G + 28), crank=(6, G + 25), spokes=(6, 6), frame_color=DARK, swingarm_color=DARK, **SPORT)
    return sport("2005 Kawasaki Ninja ZX-6R", "inline4", s, ram_air=True)


def gsxr750():
    """2006 Suzuki GSX-R750: the Gixxer: 750 cc four, aluminium twin-spar frame, stacked nose lights, side can.
    Wheelbase 1.40 m."""
    s = shape(axf=45, axr=-45, Rf=19.0, Rr=20.0, wf=7.5, wr=11.5, head=(29, G + 70), rake=24, seat=(-24, G + 58),
              pivot=(-11, G + 28), crank=(6, G + 25), spokes=(3, 3), frame_color=SILVER, swingarm_color=SILVER, **SPORT)
    return sport("2006 Suzuki GSX-R750", "inline4", s, ram_air=True)


def hayabusa():
    """2002 Suzuki Hayabusa: 1299 cc four, the speed king: long rounded nose with stacked headlights, long tail,
    twin cans. Wheelbase 1.485 m."""
    s = shape(axf=48, axr=-47, Rf=19.0, Rr=20.0, wf=7.5, wr=12, head=(30, G + 70), rake=24, seat=(-26, G + 56),
              pivot=(-12, G + 27), crank=(6, G + 25), spokes=(3, 3), frame_color=SILVER, swingarm_color=SILVER,
              **dict(SPORT, usd=False))
    return sport("2002 Suzuki Hayabusa", "inline4", s, nose="round", ram_air=True)


def r1():
    """2004 Yamaha YZF-R1: 998 cc four, underseat twin cans, sharp nose, inverted fork. Wheelbase 1.395 m."""
    s = shape(axf=45, axr=-44, Rf=19.0, Rr=20.0, wf=7.5, wr=12, head=(29, G + 70), rake=24, seat=(-24, G + 59),
              pivot=(-11, G + 28), crank=(6, G + 25), spokes=(5, 5), frame_color=SILVER, swingarm_color=SILVER, **SPORT)
    return sport("2004 Yamaha YZF-R1", "inline4", s, underseat=True, twin_can=True, ram_air=True)


def cbr600rr():
    """2005 Honda CBR600RR: best-selling 600, centre-up exhaust under the tail, sharp nose. Wheelbase 1.39 m."""
    s = shape(axf=44, axr=-45, Rf=19.0, Rr=20.0, wf=7.5, wr=11, head=(29, G + 70), rake=24, seat=(-24, G + 59),
              pivot=(-11, G + 28), crank=(6, G + 25), spokes=(3, 3), frame_color=SILVER, swingarm_color=SILVER, **SPORT)
    return sport("2005 Honda CBR600RR", "inline4", s, underseat=True)


def cbr900rr():
    """1993 Honda CBR900RR Fireblade: the 90s sport bike: rounder fairing, twin round-ish lights, right-side can,
    right-way-up fork. Wheelbase 1.405 m."""
    s = shape(axf=45, axr=-45, Rf=19.4, Rr=19.8, wf=7.5, wr=11, head=(29, G + 71), rake=24, seat=(-24, G + 58),
              pivot=(-11, G + 28), crank=(6, G + 25), spokes=(3, 3), frame_color=SILVER, swingarm_color=SILVER,
              **dict(SPORT, usd=False))
    return sport("1993 Honda CBR900RR Fireblade", "inline4", s, nose="round")


def gpz900r():
    """1984 Kawasaki GPz900R (Ninja 900): the first Ninja: boxy 80s fairing with a square headlight, 16 in. front
    wheel, steel frame. Wheelbase 1.495 m."""
    s = shape(axf=48, axr=-47, Rf=18.6, Rr=20.0, wf=7, wr=9.5, head=(30, G + 72), rake=28, seat=(-26, G + 58),
              pivot=(-12, G + 27), crank=(6, G + 25), spokes=(3, 3), frame_color=BLACK, swingarm_color=BLACK,
              **dict(SPORT, usd=False))
    return sport("1984 Kawasaki GPz900R", "inline4", s, nose="boxy")


BIKES = [
    ("kawasaki_zx6r", 523, 2, zx6r),
    ("suzuki_gsxr750", 524, 3, gsxr750),
    ("suzuki_hayabusa", 525, 3, hayabusa),
    ("yamaha_r1", 526, 3, r1),
    ("honda_cbr600rr", 527, 2, cbr600rr),
    ("honda_cbr900rr", 528, 2, cbr900rr),
    ("kawasaki_gpz900r", 529, 2, gpz900r),
]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
