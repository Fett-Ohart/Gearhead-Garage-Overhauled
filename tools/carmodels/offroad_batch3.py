"""Off-road batch 3: go-karts (kind "kart", ids 700-704). Real sizes, 64 units per meter.
Run: python3 -I offroad_batch3.py <out dir>
Engine sounds (reusing the new takes): small four-strokes -> scooter, the 100 cc racing two-stroke -> twostroke."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroad_karts import kart, kart_upgrades, kart_rules  # noqa: E402
from offroadkit import tally, SILVER, YELLOW_SPRING, RED_SPRING  # noqa: E402

GRAPHITE = (0.12, 0.12, 0.13)


def _done(m):
    kart_rules(m, kart_upgrades(m))
    return m


def dingo():
    """2005 Manco Dingo: the classic single-seat cage fun kart. 6.5 hp (196 cc) pull-start engine, centrifugal clutch and
    chain, 16x6.5-8 front and 18x9.5-8 rear knobbies, wheelbase 1.22 m."""
    return _done(kart("2005 Manco Dingo", "scooter", dict(style="cage", wb=78, R=12.5, Rr=14.5, wf=10, wr=14, tf=27, tr=29, seats=1,
                                                         cage_y=92, tread="knobby", rim_color=GRAPHITE, nose=True)))


def talon():
    """2008 Carter Brothers Talon: two-seat cage kart, 150 cc four-stroke with a belt converter, coil-over front end,
    a swingarm with a mono shock, headlights. 19x7-8 front, 20x10-8 rear."""
    return _done(kart("2008 Carter Talon 150", "scooter", dict(style="cage", wb=90, R=13.5, Rr=15, wf=11, wr=15, tf=35, tr=36, seats=2,
                                                              cage_y=98, tread="knobby", big=True, drive="cvt", suspension="front",
                                                              lights=True, spring=YELLOW_SPRING, rim_color=SILVER,
                                                              cage_shape="square", nose_shape="low", front_guard=True,
                                                              seat_color=(0.55, 0.08, 0.06))))


def spiderbox():
    """2006 Yerf-Dog Spiderbox: two-seat off-road kart with A-arm front suspension and a swingarm rear, belt drive,
    headlights. 22x11-10 rear, wheelbase 1.45 m."""
    return _done(kart("2006 Yerf-Dog Spiderbox", "scooter", dict(style="cage", wb=93, R=14, Rr=16, wf=11, wr=16, tf=37, tr=38, seats=2,
                                                                cage_y=102, tread="knobby", big=True, drive="cvt", suspension="arms",
                                                                lights=True, spring=RED_SPRING, rim_color=GRAPHITE, rim_style="cast",
                                                                engine_color=(0.95, 0.70, 0.08), cage_shape="hoop", nose_shape="hood",
                                                                rear_rack=True, seat_color=(0.32, 0.26, 0.18))))


def sprint():
    """2004 sprint kart: a 100 cc air-cooled two-stroke on the right of the seat, no suspension, a chrome-moly frame,
    nose cone, side pods and a rear bumper. 10x4.5-5 front and 11x7.1-5 rear slicks on magnesium wheels, wheelbase 1.04 m."""
    return _done(kart("2004 Sprint Kart 100", "twostroke", dict(style="sprint", wb=66, R=8.0, Rr=8.6, wf=7, wr=11, tf=35, tr=39, seats=1,
                                                               engine="twostroke", tread="slick", rim_style="cast", rim_color=(0.75, 0.75, 0.78),
                                                               frame_color=(0.12, 0.12, 0.13))))


def yard():
    """1996 backyard fun kart: a low tube frame, a 5 hp pull-start engine behind the seat, a centrifugal clutch, turf
    tires 13x5-6 and wrap-round bumpers. The first kart for a lot of kids."""
    return _done(kart("1996 Backyard Fun Kart", "scooter", dict(style="yard", wb=70, R=9.5, Rr=10, wf=8, wr=10, tf=27, tr=29, seats=1,
                                                               tread="turf", nose=True, frame_color=(0.10, 0.10, 0.11))))


VEHICLES = [
    ("manco_dingo", 700, 1, dingo),
    ("carter_talon", 701, 2, talon),
    ("yerf_dog_spiderbox", 702, 2, spiderbox),
    ("sprint_kart_100", 703, 3, sprint),
    ("backyard_fun_kart", 704, 1, yard),
]

if __name__ == "__main__":
    out = sys.argv[1]
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        m.save(os.path.join(out, folder + ".json"))
        print(folder, len(m.pieces), "pieces", tally(m))
