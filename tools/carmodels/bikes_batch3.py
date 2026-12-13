"""Bike batch 3: standards, nakeds, cafe racers and British twins (bikes_types.standard). Real sizes, 64 units per
metre. Run: python3 -I bikes_batch3.py <out dir>"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import standard, shape, tally, RED, SILVER, DARK  # noqa: E402
from parts import G  # noqa: E402


def z1():
    """1973 Kawasaki Z1 900: 903 cc DOHC air-cooled four, four pipes and four mufflers, long box tank with a duck-tail,
    front disc, rear drum, 19/18 in. wire wheels. Wheelbase 1.49 m."""
    s = shape(axf=48, axr=-47, Rf=21.2, Rr=21.4, wf=6, wr=7.5, head=(30, G + 76), rake=26, seat=(-26, G + 60),
              pivot=(-12, G + 26), crank=(5, G + 27), spokes=(36, 40), front_brake="disc", rear_brake="drum",
              tank="box", bars="flat")
    return standard("1973 Kawasaki Z1 900", "inline4", s, motor="i4", exhaust="four")


def monster696():
    """2008 Ducati Monster 696: air-cooled 90-degree L-twin, red trellis frame, 17 in. cast wheels, single-sided
    look, inverted fork, mono shock, round headlight, bulbous tank. Wheelbase 1.45 m."""
    s = shape(axf=47, axr=-46, Rf=19.4, Rr=20.0, wf=7.5, wr=10, head=(29, G + 69), rake=24, seat=(-24, G + 56),
              pivot=(-11, G + 27), crank=(4, G + 25), wheels="cast", spokes=(3, 3), front_brake="disc", rear_brake="disc",
              frame="diamond", frame_color=RED, tank="sport", seat_style="sport", bars="flat", shocks="mono", usd=True)
    return standard("2008 Ducati Monster 696", "vtwin", s, motor="ltwin", exhaust="2into1", fenders="hugger", covers=False,
                    trellis=True)


def sv650():
    """2005 Suzuki SV650: liquid-cooled 90-degree V-twin, aluminium twin-spar frame, 17 in. cast wheels, one can on
    the right, mono shock. Wheelbase 1.43 m."""
    s = shape(axf=46, axr=-45, Rf=19.2, Rr=19.9, wf=7.5, wr=10, head=(29, G + 69), rake=25, seat=(-24, G + 56),
              pivot=(-11, G + 27), crank=(4, G + 25), wheels="cast", spokes=(3, 3), front_brake="disc", rear_brake="disc",
              frame="diamond", frame_color=SILVER, swingarm_color=SILVER, tank="sport", seat_style="sport", bars="flat",
              shocks="mono", liquid=True)
    return standard("2005 Suzuki SV650", "vtwin", s, motor="ltwin", exhaust="2into1", fenders="hugger", covers=False)


def fz6():
    """2006 Yamaha FZ6: 600 cc liquid-cooled four from the R6, half fairing, aluminium frame, 17 in. cast wheels,
    mono shock. Wheelbase 1.44 m."""
    s = shape(axf=46, axr=-46, Rf=19.2, Rr=20.0, wf=7.5, wr=11, head=(29, G + 70), rake=25, seat=(-24, G + 57),
              pivot=(-11, G + 27), crank=(5, G + 25), wheels="cast", spokes=(5, 5), front_brake="disc", rear_brake="disc",
              frame="diamond", frame_color=SILVER, swingarm_color=SILVER, tank="sport", seat_style="sport", bars="flat",
              shocks="mono")
    return standard("2006 Yamaha FZ6", "inline4", s, motor="i4liquid", exhaust="4into1", fenders="hugger", covers=False,
                    half_fairing=True)


def nighthawk750():
    """1995 Honda CB750 Nighthawk: plain air-cooled four, 4-into-2 exhaust, cast wheels 18/17 in., twin shocks,
    painted fenders. Wheelbase 1.495 m."""
    s = shape(axf=48, axr=-47, Rf=20.6, Rr=20.6, wf=6.5, wr=8, head=(30, G + 74), rake=27, seat=(-26, G + 58),
              pivot=(-12, G + 26), crank=(5, G + 27), wheels="cast", spokes=(6, 6), front_brake="disc", rear_brake="drum",
              tank="box", bars="flat")
    return standard("1995 Honda CB750 Nighthawk", "inline4", s, motor="i4", exhaust="4into2", fenders="painted")


def bonneville():
    """1969 Triumph Bonneville T120: 650 cc parallel twin, twin carbs, kick start only, chrome fenders, two pipes
    and mufflers, 19/18 in. wire wheels, drums. Wheelbase 1.39 m."""
    s = shape(axf=45, axr=-44, Rf=21.2, Rr=20.8, wf=5.5, wr=6.5, head=(28, G + 74), rake=28, seat=(-24, G + 58),
              pivot=(-12, G + 25), crank=(3, G + 26), spokes=(40, 40), front_brake="drum", rear_brake="drum",
              tank="teardrop", bars="pullback", kick=True, starter=False)
    return standard("1969 Triumph Bonneville T120", "ptwin", s, motor="ptwin", exhaust="twin")


def commando():
    """1972 Norton Commando 750 Roadster: parallel twin in the Isolastic frame, upswept peashooter mufflers, kick
    start, front disc, 19 in. wire wheels. Wheelbase 1.44 m."""
    s = shape(axf=46, axr=-45, Rf=21.2, Rr=21.2, wf=5.5, wr=6.5, head=(28, G + 74), rake=28, seat=(-24, G + 59),
              pivot=(-12, G + 25), crank=(3, G + 26), spokes=(40, 40), front_brake="disc", rear_brake="drum",
              tank="teardrop", bars="flat", kick=True, starter=False)
    return standard("1972 Norton Commando 750", "ptwin", s, motor="ptwin", exhaust="twin", peashooter=True)


def thruxton():
    """2006 Triumph Thruxton: the modern cafe racer: 865 cc parallel twin, clip-ons, bum-stop seat, rearsets,
    peashooters, 18/17 in. wire wheels. Wheelbase 1.49 m."""
    s = shape(axf=48, axr=-46, Rf=20.4, Rr=20.4, wf=6, wr=7.5, head=(29, G + 72), rake=27, seat=(-25, G + 58),
              pivot=(-12, G + 25), crank=(3, G + 26), spokes=(36, 40), front_brake="disc", rear_brake="disc",
              tank="teardrop", bars="clipon", seat_style="cafe")
    return standard("2006 Triumph Thruxton", "ptwin", s, motor="ptwin", exhaust="twin", peashooter=True, cafe=True)


def kz1000_police():
    """1985 Kawasaki KZ1000 Police: the highway patrol bike: air-cooled four, fairing with a tall screen, white
    saddlebags, pursuit lights, siren, radio box, engine guards, cast wheels. Wheelbase 1.52 m."""
    s = shape(axf=49, axr=-48, Rf=21.0, Rr=20.8, wf=6, wr=8, head=(30, G + 76), rake=27, seat=(-26, G + 60),
              pivot=(-12, G + 26), crank=(5, G + 27), wheels="cast", spokes=(7, 7), front_brake="disc", rear_brake="disc",
              tank="box", bars="pullback")
    return standard("1985 Kawasaki KZ1000 Police", "inline4", s, motor="i4", exhaust="4into2", fenders="painted", police=True)


BIKES = [
    ("kawasaki_z1", 514, 1, z1),
    ("ducati_monster_696", 515, 2, monster696),
    ("suzuki_sv650", 516, 1, sv650),
    ("yamaha_fz6", 517, 2, fz6),
    ("honda_nighthawk_750", 518, 1, nighthawk750),
    ("triumph_bonneville", 519, 1, bonneville),
    ("norton_commando", 520, 2, commando),
    ("triumph_thruxton", 521, 2, thruxton),
    ("kawasaki_kz1000_police", 522, 3, kz1000_police),
]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
