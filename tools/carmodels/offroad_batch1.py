"""Off-road batch 1: the eight quads (utility 4x4s, sport quads, a kids' quad). Real sizes, 64 units per meter.
Run: python3 -I offroad_batch1.py <out dir>
Engine sounds (reusing the bike takes): four-stroke singles -> vtwin, the Brute Force twin -> vtwin, two-strokes ->
twostroke."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroad_types import atv, atv_upgrades, atv_rules, tally, SILVER, BLACK, DARK, RED_SPRING, YELLOW_SPRING  # noqa: E402
from parts import G  # noqa: E402

GRAPHITE = (0.12, 0.12, 0.13)
WHITE_PLASTIC = (0.92, 0.92, 0.90)


def _done(m, utility):
    ups = atv_upgrades(m, utility=utility)
    atv_rules(m, ups)
    return m


def rancher():
    """2007 Honda FourTrax Rancher 420 4x4: 420 cc air-cooled four-stroke single, shaft drive to both axles, solid
    rear axle in a swingarm, 24x8-12 front and 24x10-11 rear on black steel wheels, racks front and rear,
    headlights in the nose. Wheelbase 1.25 m, length 2.03 m, seat 0.84 m."""
    return _done(atv("2007 Honda Rancher 420", "vtwin", dict(wb=80, R=19.5, wf=12.5, wr=15.5, tf=29, tr=28.5, rim=10, rim_color=GRAPHITE,
                                                              seat_y=54, bar_y=71, bar_w=31, engine="single4t", body="round", bumper="tube")), True)


def recon():
    """2005 Honda FourTrax Recon 250: 229 cc air-cooled single, two-wheel drive with a shaft to the solid rear axle,
    22x7-10 front and 22x10-9 rear, small racks. Wheelbase 1.15 m: the cheap first quad."""
    return _done(atv("2005 Honda Recon 250", "vtwin", dict(wb=74, R=17.8, wf=11, wr=15, tf=27, tr=26.5, rim=8.5, rim_color=SILVER,
                                                            seat_y=50, bar_y=68, bar_w=29, engine="single4t", drive="2wd", kick=True, body="kid", rack_style="small",
                                                            lights="nose", bumper="guard", seat_color=(0.30, 0.22, 0.14))), True)


def grizzly():
    """2004 Yamaha Grizzly 660 4x4: 660 cc liquid-cooled single, independent rear suspension, 25x8-12 / 25x10-12 on
    cast wheels, the big racks. Wheelbase 1.25 m."""
    return _done(atv("2004 Yamaha Grizzly 660", "vtwin", dict(wb=80, R=20.3, wf=12.5, wr=15.5, tf=30, tr=29.5, rim=10, rim_style="cast",
                                                               rim_color=SILVER, seat_y=56, bar_y=72, bar_w=32, engine="single4t_liquid",
                                                               rear="irs", spring=YELLOW_SPRING, body="muscle", nose="pod",
                                                               lights="pod", rack_style="big", bumper="brush")), True)


def sportsman():
    """2006 Polaris Sportsman 500 H.O.: 498 cc liquid-cooled single, belt CVT, independent rear, the big seller with
    the light pod on the bars and lamps low in the nose. 25x8-12 / 25x11-12, wheelbase 1.27 m."""
    return _done(atv("2006 Polaris Sportsman 500", "vtwin", dict(wb=81, R=20.3, wf=12.5, wr=17, tf=30, tr=29.5, rim=10, rim_style="cast",
                                                                  rim_color=GRAPHITE, seat_y=55, bar_y=72, bar_w=32, engine="single4t_liquid",
                                                                  rear="irs", lights="grille", spring=YELLOW_SPRING, body="square",
                                                                  nose="grille", rack_style="flat", bumper="wide")), True)


def brute_force():
    """2008 Kawasaki Brute Force 750 4x4i: 749 cc liquid-cooled V-twin, independent rear, 25x8-12 / 25x10-12 on cast
    alloy, light on the bars and in the fenders. Wheelbase 1.29 m."""
    return _done(atv("2008 Kawasaki Brute Force 750", "vtwin", dict(wb=83, R=20.3, wf=12.5, wr=15.5, tf=30.5, tr=30, rim=10,
                                                                     rim_style="cast", rim_color=SILVER, seat_y=56, bar_y=73, bar_w=33,
                                                                     engine="vtwin", rear="irs", lights="both", spring=RED_SPRING,
                                                                     body="sharp", bumper="guard", frame_color=(0.10, 0.10, 0.11))), True)


def banshee():
    """2002 Yamaha Banshee 350: 347 cc liquid-cooled two-stroke parallel twin from the RZ350, two expansion chambers,
    chain drive, 22x7-10 / 20x10-9, no racks: the legend of the dunes. Wheelbase 1.28 m."""
    return _done(atv("2002 Yamaha Banshee 350", "twostroke", dict(wb=82, R=17.8, Rr=16.3, wf=11, wr=16, tf=27, tr=28, rim=8.5, rim_style="cast",
                                                                   rim_color=SILVER, seat_y=52, bar_y=70, bar_w=31, engine="twostroke_twin",
                                                                   style="sport", racks=False, drive="chain", lights="fender",
                                                                   fender_flare=0.85, plastics=None, spring=RED_SPRING, tread="knobby",
                                                                   body="sport", nose="beak", bumper="nerf")), False)


def quadsport():
    """2005 Suzuki QuadSport LT-Z400: 398 cc liquid-cooled four-stroke single, chain drive, 22x7-10 / 20x10-9, the
    sport quad for the track. Wheelbase 1.13 m."""
    return _done(atv("2005 Suzuki QuadSport LT-Z400", "vtwin", dict(wb=72, R=17.8, Rr=16.3, wf=11, wr=16, tf=26, tr=27, rim=8.5,
                                                                     rim_style="cast", rim_color=DARK, seat_y=52, bar_y=70, bar_w=31,
                                                                     engine="single4t_liquid", style="sport", racks=False, drive="chain",
                                                                     fender_flare=0.85, spring=YELLOW_SPRING, body="race", lights="nose",
                                                                     bumper="nerf", seat_color=(0.08, 0.20, 0.55))), False)


def trx90():
    """2006 Honda TRX90: 86 cc air-cooled single for kids 10 and up, automatic clutch, chain drive, 18x7-8 / 18x9.5-8.
    Wheelbase 0.89 m: everything smaller."""
    return _done(atv("2006 Honda TRX90", "vtwin", dict(wb=78, R=14.6, Rr=14.6, wf=11.4, wr=15, tf=20.5, tr=20.5, rim=8.8, rim_style="cast",
                                                        rim_color=SILVER, seat_y=55, bar_y=72, bar_w=30, engine="single4t", style="sport",
                                                        racks=False, drive="chain", fender_flare=0.9, scale=0.74, spring=RED_SPRING, body="kid",
                                                        lights="nose", bumper="guard")), False)


# (folder, save id, min skill, builder): ids never change once shipped
VEHICLES = [
    ("honda_rancher_420", 650, 1, rancher),
    ("honda_recon_250", 651, 1, recon),
    ("yamaha_grizzly_660", 652, 2, grizzly),
    ("polaris_sportsman_500", 653, 1, sportsman),
    ("kawasaki_brute_force_750", 654, 2, brute_force),
    ("yamaha_banshee_350", 655, 2, banshee),
    ("suzuki_ltz400", 656, 2, quadsport),
    ("honda_trx90", 657, 1, trx90),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
