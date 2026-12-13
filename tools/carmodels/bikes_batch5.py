"""Bike batch 5: dual-sports, a motocrosser, a supermoto, an adventure bike and two full tourers (bikes_types.dirt and
bikes_types.tourer). Real sizes, 64 units per metre. Run: python3 -I bikes_batch5.py <out dir>
Engine sounds: four-stroke singles use the vtwin takes and boxers the ptwin takes until they get their own types."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bikes_types import dirt, tourer, shape, tally, DARK, SILVER, BLACK, RED, WHITE  # noqa: E402
from parts import G  # noqa: E402

DIRT = dict(wheels="wire", tread="knobby", front_brake="disc", rear_brake="disc", tank="dirt", seat_style="dirt", bars="mx",
            frame="cradle", shocks="mono")


def xr650l():
    """2005 Honda XR650L: 644 cc air-cooled four-stroke single, the do-it-all dual-sport: 21/18 in. wire wheels,
    red plastics, round headlight. Wheelbase 1.455 m."""
    s = shape(axf=47, axr=-46, Rf=22.7, Rr=21.4, wf=5.5, wr=7.5, head=(30, G + 84), rake=27, seat=(-26, G + 68),
              pivot=(-12, G + 31), crank=(4, G + 30), spokes=(36, 36), plastic=RED, frame_color=SILVER, **DIRT)
    return dirt("2005 Honda XR650L", "vtwin", s, motor="4t")


def klr650():
    """2008 Kawasaki KLR650: 651 cc liquid-cooled single, big 23 L tank, half fairing and screen, rack: the
    round-the-world mule. Wheelbase 1.48 m."""
    s = shape(axf=48, axr=-46, Rf=22.7, Rr=21.4, wf=5.5, wr=7.5, head=(30, G + 82), rake=28, seat=(-26, G + 66),
              pivot=(-12, G + 31), crank=(4, G + 30), spokes=(36, 36), plastic=(0.20, 0.25, 0.22), frame_color=BLACK,
              **dict(DIRT, tank="bigdirt", front_brake="disc"))
    return dirt("2008 Kawasaki KLR650", "vtwin", s, motor="4tliquid", half_fairing=True)


def cr250r():
    """2002 Honda CR250R: 249 cc two-stroke motocrosser: no lights, red shrouds and number plates, aluminium frame,
    big expansion chamber. Wheelbase 1.48 m."""
    s = shape(axf=48, axr=-46, Rf=22.7, Rr=21.4, wf=5.5, wr=7.5, head=(30, G + 88), rake=27, seat=(-26, G + 70),
              pivot=(-12, G + 33), crank=(4, G + 32), spokes=(36, 36), plastic=RED, frame_color=SILVER, starter=False,
              kick=True, **DIRT)
    return dirt("2002 Honda CR250R", "twostroke", s, motor="2t", mx=True)


def drz400sm():
    """2005 Suzuki DR-Z400SM: 398 cc liquid-cooled single on 17 in. street wheels and tyres, inverted fork,
    yellow plastics: a supermoto. Wheelbase 1.46 m."""
    s = shape(axf=47, axr=-46, Rf=19.2, Rr=19.8, wf=7, wr=9.5, head=(30, G + 80), rake=26, seat=(-26, G + 64),
              pivot=(-12, G + 29), crank=(4, G + 28), spokes=(36, 36), plastic=(0.95, 0.80, 0.10), frame_color=BLACK,
              usd=True, **dict(DIRT, tread="street"))
    return dirt("2005 Suzuki DR-Z400SM", "vtwin", s, motor="4tliquid", supermoto=True)


def r1200gs():
    """2006 BMW R1200GS: 1170 cc boxer twin, shaft drive, beak fender, tall screen, cross-spoke wheels: the
    adventure bike everyone copied. Wheelbase 1.52 m."""
    s = shape(axf=49, axr=-48, Rf=21.6, Rr=21.2, wf=6.5, wr=9.5, head=(31, G + 84), rake=26, seat=(-26, G + 64),
              pivot=(-12, G + 30), crank=(6, G + 27), spokes=(36, 36), plastic=SILVER, frame_color=DARK,
              swingarm_color=SILVER, **dict(DIRT, tread="street", tank="sport", seat_style="dual", bars="pullback"))
    return dirt("2006 BMW R1200GS", "ptwin", s, motor="boxer", adventure=True)


def goldwing():
    """2006 Honda Gold Wing GL1800: 1832 cc flat six, full fairing, saddlebags and trunk, shaft drive, reverse gear.
    The heaviest bike in the game. Wheelbase 1.69 m."""
    s = shape(axf=54, axr=-54, Rf=20.0, Rr=21.0, wf=8, wr=11, head=(32, G + 74), rake=29, seat=(-28, G + 58),
              pivot=(-14, G + 28), crank=(8, G + 26), wheels="cast", spokes=(6, 6), front_brake="disc", rear_brake="disc",
              frame_color=SILVER, swingarm_color=SILVER, tank="sport", seat_style="touring", bars="pullback")
    return tourer("2006 Honda Gold Wing GL1800", "inline4", s, motor="flat6", screen_h=20)


def r1200rt():
    """2007 BMW R1200RT: 1170 cc boxer sport-tourer, electric screen, colour-matched bags, no trunk as stock.
    Wheelbase 1.485 m."""
    s = shape(axf=48, axr=-47, Rf=19.6, Rr=20.4, wf=7.5, wr=11, head=(31, G + 72), rake=27, seat=(-26, G + 58),
              pivot=(-12, G + 28), crank=(6, G + 26), wheels="cast", spokes=(5, 5), front_brake="disc", rear_brake="disc",
              frame_color=DARK, swingarm_color=SILVER, tank="sport", seat_style="dual", bars="pullback")
    return tourer("2007 BMW R1200RT", "ptwin", s, motor="boxer", trunk=False, screen_h=16)


BIKES = [
    ("honda_xr650l", 530, 1, xr650l),
    ("kawasaki_klr650", 531, 1, klr650),
    ("honda_cr250r", 532, 2, cr250r),
    ("suzuki_drz400sm", 533, 2, drz400sm),
    ("bmw_r1200gs", 534, 3, r1200gs),
    ("honda_goldwing", 535, 3, goldwing),
    ("bmw_r1200rt", 536, 3, r1200rt),
]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, bid, skill, fn in BIKES:
        m = fn()
        m.save(os.path.join(out, stem + ".json"))
        print(f"{stem}: {len(m.pieces)} pieces; stock parts/bolts, upgrades/bolts: {tally(m)}")
