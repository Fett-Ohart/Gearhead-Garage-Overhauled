"""Off-road batch 4: minibikes (bike kind, ids 542-546). Real sizes, 64 units per metre.
Run: python3 -I offroad_batch4.py <out dir>
Engine sounds (reusing the new takes): every one is a small four-stroke -> scooter (the Super Cub's family)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroad_minis import minibike, mini_upgrades, mini_rules  # noqa: E402
from offroadkit import tally, SILVER, CHROME, RED_SPRING  # noqa: E402


def _done(m):
    mini_rules(m, mini_upgrades(m))
    return m


def rupp():
    """1971 Rupp Roadster 2: the deluxe 1970s minibike. 4 hp Tecumseh, a sprung front fork and rear shocks, chrome
    fenders, headlight and tail light, high bars. 4.10x6 tyres, wheelbase 0.94 m."""
    return _done(minibike("1971 Rupp Roadster 2", "scooter", dict(wb=60, R=10.5, wf=8, wr=9, head=(22, 38), bar_y=58, seat=(-14, 31, 30),
                                                                 fork="tele", rear="shocks", fenders="chrome", lights=True, tread="turf",
                                                                 spring=RED_SPRING)))


def taco():
    """1972 Taco 22: the simple, tough minibike. 3 hp Briggs & Stratton, rigid frame and fork, a rear fender and
    nothing else to break. 4.10x5 tyres, wheelbase 0.86 m."""
    return _done(minibike("1972 Taco 22", "scooter", dict(wb=55, R=9.7, wf=8, wr=8.5, head=(20, 35), bar_y=53, seat=(-12, 28, 26),
                                                         fenders="rear", tread="turf", engine_color=(0.22, 0.24, 0.20), kickstand=False,
                                                         frame="step", seat_style="banana", seat_color=(0.90, 0.88, 0.82))))


def doodle_bug():
    """2008 Baja Doodle Bug: the 97 cc pull-start minibike sold everywhere, with folding bars and tiny 4.10-4 tyres.
    Wheelbase 0.84 m."""
    return _done(minibike("2008 Baja Doodle Bug", "scooter", dict(wb=54, R=8.5, wf=8, wr=8, head=(19, 32), bar_y=48, bar_w=15,
                                                                 seat=(-12, 26, 24), fenders="rear", tread="turf",
                                                                 engine_color=(0.12, 0.12, 0.13), rim_color=(0.12, 0.12, 0.13),
                                                                 frame="box", seat_style="square", rear_rack=True)))


def ct200u():
    """2010 Coleman CT200U: a 196 cc trail minibike on fat 145/70-6 balloon knobbies, rigid frame, no fenders.
    Wheelbase 0.97 m."""
    return _done(minibike("2010 Coleman CT200U", "scooter", dict(wb=62, R=11.7, wf=12, wr=13, head=(22, 38), bar_y=54, bar_w=18,
                                                                seat=(-14, 30, 28), fat=True, big=True, tread="knobby",
                                                                engine_color=(0.15, 0.15, 0.16), rim_color=(0.12, 0.12, 0.13),
                                                                kickstand=True, fenders="painted", front_plate=True, crossbar=True, skid=True,
                                                                bars="high", seat_color=(0.08, 0.08, 0.09))))


def z50():
    """1978 Honda Z50A Monkey: Honda's 49 cc OHC single with the cylinder lying forward, three-speed with an
    automatic clutch, telescopic fork and rear shocks, folding bars, headlight. 3.50-8 knobbies, wheelbase 0.89 m."""
    return _done(minibike("1978 Honda Z50 Monkey", "scooter", dict(wb=57, R=12.4, wf=7.5, wr=8, head=(20, 40), rake=24, bar_y=52, bar_w=15,
                                                                  bars="low", seat=(-13, 33, 26), engine="z50", fork="tele", rear="shocks",
                                                                  fenders="painted", lights=True, tread="knobby", rim_color=SILVER)))


VEHICLES = [
    ("rupp_roadster_2", 542, 1, rupp),
    ("taco_22", 543, 1, taco),
    ("baja_doodle_bug", 544, 1, doodle_bug),
    ("coleman_ct200u", 545, 1, ct200u),
    ("honda_z50_monkey", 546, 2, z50),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
