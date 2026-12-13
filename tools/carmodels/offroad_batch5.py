"""Off-road batch 5: dune buggies (car kind, ids 470-473, "enhanced": Enhanced only). Real sizes, 64 units per metre.
Run: python3 -I offroad_batch5.py <out dir>
Engine sound: the air-cooled VW flat four (flat4_vw, the Doom Buggy's) on every one."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroad_buggies import buggy, buggy_upgrades, buggy_rules  # noqa: E402
from offroadkit import tally, SILVER, CHROME, YELLOW_SPRING, RED_SPRING  # noqa: E402


def _done(m):
    buggy_rules(m, buggy_upgrades(m))
    return m


def manx():
    """1968 Meyers Manx: the original fibreglass dune buggy tub on a shortened (80 in.) VW pan, exposed 1600 cc flat
    four, chrome five-spoke wheels, wide rear tyres, headlight pods. 165-15 front, 10.00-15 rear."""
    return _done(buggy("1968 Meyers Manx", dict(style="manx", wb=130, R=19.5, Rr=23, wf=11, wr=17, tf=41, tr=44, width=40,
                                               rim_style="cast", rim_color=CHROME, tread="slick", rear_tread="knobby")))


def sand_rail():
    """2005 long-travel sand rail: a chrome-moly tube chassis and cage, long-travel A-arms in front and trailing arms
    behind, a built 2180 cc VW, aluminium nose and floor, spare on the back. Wheelbase 2.6 m."""
    return _done(buggy("2005 Long-Travel Sand Rail", dict(style="rail", wb=166, R=20, Rr=24, wf=10, wr=16, tf=46, tr=48, width=36,
                                                         rim_style="spoke", rim_color=(0.15, 0.15, 0.16), tread="knobby", rear_tread="knobby",
                                                         spring=YELLOW_SPRING)))


def baja_bug():
    """1974 Baja Bug: a Beetle with a fibreglass front, cut rear fenders, the engine out in the open, tube bumpers,
    big tyres and raised suspension. 94.5 in. wheelbase."""
    return _done(buggy("1974 Volkswagen Baja Bug", dict(style="bug", wb=150, R=20, Rr=22.5, wf=11, wr=15, tf=42, tr=44, width=40,
                                                       rim_style="steel", rim_color=SILVER, tread="knobby", rear_tread="knobby")))


def imp():
    """1971 Empi Imp: the street buggy, a longer fibreglass body with full fenders, a windshield, chrome bumpers and a
    rear deck lid over the engine, tan vinyl seats. Wheelbase 2.03 m."""
    return _done(buggy("1971 Empi Imp", dict(style="imp", wb=130, R=19.5, Rr=21.5, wf=10, wr=14, tf=42, tr=44, width=42,
                                            rim_style="cast", rim_color=CHROME, tread="slick", rear_tread="slick")))


VEHICLES = [
    ("meyers_manx", 470, 2, manx),
    ("long_travel_sand_rail", 471, 3, sand_rail),
    ("vw_baja_bug", 472, 2, baja_bug),
    ("empi_imp", 473, 2, imp),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
