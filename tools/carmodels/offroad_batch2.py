"""Off-road batch 2: side-by-sides (ATV type, ids 658-662). Real sizes, 64 units per metre.
Run: python3 -I offroad_batch2.py <out dir>
Engine sounds (reusing the bike takes): singles and V-twins -> vtwin, parallel twins -> ptwin."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroad_types import sxs, sxs_upgrades, sxs_rules, tally, SILVER, BLACK, DARK, RED_SPRING, YELLOW_SPRING  # noqa: E402

GRAPHITE = (0.12, 0.12, 0.13)
DEERE_GREEN = (0.13, 0.40, 0.17)
DEERE_YELLOW = (0.95, 0.76, 0.10)


def _done(m, sport=False):
    sxs_rules(m, sxs_upgrades(m, sport=sport))
    return m


def mule():
    """2003 Kawasaki Mule 3010 4x4: 617 cc liquid-cooled V-twin under the bed, bench seat for two, steel cargo bed
    with a tailgate, 24x8-12 / 24x10-11. Wheelbase 1.88 m, length 2.98 m: the ranch workhorse."""
    return _done(sxs("2003 Kawasaki Mule 3010", "vtwin", dict(wb=120, R=19.5, wf=12.5, wr=15, tf=39, tr=39, rim_color=GRAPHITE, engine="vtwin",
                                                               cage_y=116, bed_len=58, seats="bench", width=48,
                                                               nose="box", lamps="square", bumper="guard", cage="square")))


def ranger():
    """2006 Polaris Ranger 700 XP: 683 cc parallel twin, independent rear, bench seat, dump bed. 25x10-12 / 25x11-12,
    wheelbase 1.94 m."""
    return _done(sxs("2006 Polaris Ranger 700", "ptwin", dict(wb=124, R=20.3, wf=13, wr=14.5, tf=40, tr=40, rim_style="cast", rim_color=GRAPHITE,
                                                               engine="vtwin", cage_y=118, bed_len=56, seats="bench", width=48,
                                                               bed_style="plastic")))


def rhino():
    """2005 Yamaha Rhino 660: 660 cc liquid-cooled single, two bucket seats, small bed: the first sporty side-by-side.
    25x8-12 / 25x10-12, wheelbase 1.84 m."""
    return _done(sxs("2005 Yamaha Rhino 660", "vtwin", dict(wb=118, R=20.3, wf=12.5, wr=15, tf=38, tr=38, rim_style="cast", rim_color=SILVER,
                                                             engine="single4t_liquid", cage_y=116, bed_len=44, seats="buckets", width=46,
                                                             nose="bubble", lamps="round", bed_style="plastic")))


def rzr():
    """2008 Polaris RZR 800: 760 cc twin, 50 in. wide for the trails, bucket seats, a short box behind the cage, cast
    wheels. 25x8-12 / 25x10-12, wheelbase 1.96 m."""
    return _done(sxs("2008 Polaris RZR 800", "ptwin", dict(wb=125, R=20.3, wf=12.5, wr=15, tf=33, tr=33, rim_style="cast", rim_color=DARK,
                                                            engine="vtwin", cage_y=110, bed_len=30, seats="buckets", width=40.6, spring=RED_SPRING,
                                                            style="sport", nose="sport", lamps="slim", bumper="skid", cage="sport", bed_style="sport")), sport=True)


def gator():
    """2004 John Deere Gator 6x4: an air-cooled twin, six wheels with the middle and rear axles driven, green plastic
    and yellow wheels, bench seat, big bed. 22x9.5-8 all round, length 2.94 m."""
    return _done(sxs("2004 John Deere Gator 6x4", "vtwin", dict(wb=126, R=17.5, wf=14, wr=14, tf=38, tr=38, rim_color=DEERE_YELLOW,
                                                                 engine="single4t", cage_y=114, bed_len=62, seats="bench", width=48,
                                                                 six_wheel=True, plastics=DEERE_GREEN, rear="solid", tread="turf",
                                                                 nose="box", lamps="square", cage="square")))


VEHICLES = [
    ("kawasaki_mule_3010", 658, 1, mule),
    ("polaris_ranger_700", 659, 2, ranger),
    ("yamaha_rhino_660", 660, 2, rhino),
    ("polaris_rzr_800", 661, 3, rzr),
    ("john_deere_gator_6x4", 662, 1, gator),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
