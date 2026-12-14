"""The shipped farm tractors (kind "tractor", ids 950-999), Fett's picks Dec 14 2026 (pick page T1-T16, T18, T19; no
vineyard tractor). Made-up makes and our own factory colors (no real brand's look): Ironwood (gray-green, oldest),
Prairie (red), Hayfield (green and cream), Granger (gray), Sunrise (orange), Cornbelt (yellow, industrial), Homestead
(white garden line), Big Valley (blue, modern). Each gets every sensible upgrade (tractorkit.full_kit).
VEHICLES: (folder, save id, min skill, builder). Ids never change once shipped."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tractorkit as T  # noqa: E402

RED, GREEN, ORANGE, GRAY, BLUE, YEL, CREAM, WHITE = (0.70, 0.09, 0.07), (0.16, 0.42, 0.18), (0.92, 0.45, 0.08), (0.58, 0.60, 0.60), \
    (0.12, 0.28, 0.62), (0.95, 0.78, 0.12), (0.92, 0.88, 0.78), (0.94, 0.94, 0.92)
OLIVE = (0.36, 0.40, 0.30)
DARK = (0.14, 0.14, 0.15)


def done(m, **kw):  # kw: full_kit options, stock=(factory equipment)
    sw, dp = T.full_kit(m, **kw)
    T.tractor_rules(m, sw, dp)
    return m


def ironwood_1918():  # T1 iron lugger: steel wheels, hand crank, open everything, canopy over the seat comes as an upgrade
    m = T.tractor("1918 Ironwood Model K", front="wide", paint=OLIVE, engine_color=OLIVE, rim_color=(0.62, 0.12, 0.08), steel=True, crank=True,
                  nose="square", side_panels=False, lights=False, fenders="small", hood_top=96, sound="tractor_crank", Rf=24, wf=7)
    return done(m, loader=False, duals=False)


def ironwood_1929():  # T2 unstyled row-crop on spoked steel
    m = T.tractor("1929 Ironwood Row Crop", front="narrow", paint=(0.40, 0.42, 0.40), engine_color=(0.40, 0.42, 0.40), rim_color=(0.70, 0.12, 0.08),
                  steel=True, crank=True, nose="square", side_panels=False, lights=False, fenders="small", sound="tractor_crank")
    return done(m, loader=False, duals=False)


def prairie_1939():  # T3 styled row-crop (the pilot)
    m = T.tractor("1939 Prairie R", front="narrow", paint=RED, rim_color=CREAM, sound="tractor_twin")
    return done(m)


def hayfield_1947():  # T4 two-cylinder with the flywheel
    m = T.tractor("1947 Hayfield Twin", front="narrow", paint=GREEN, rim_color=CREAM, flywheel=True, crank=True, sound="tractor_twin",
                  hood_top=88, Rr=47)
    return done(m)


def granger_1949():  # T5 little gray utility
    m = T.tractor("1949 Granger Utility", front="wide", paint=GRAY, engine_color=GRAY, rim_color=(0.85, 0.2, 0.1), axr=-42, axf=72, Rr=38,
                  wr=15, rim_r=24, Rf=19, wf=7, rim_f=10, track_r=44, track_f=36, hood_top=74, hood_w=13, hood_x0=6, hood_x1=94, nose="square",
                  seat_y=80, fenders="small", side_panels=False, lugs=16)
    return done(m, duals=False)


def sunrise_1952():  # T6 orange row-crop, wide front
    m = T.tractor("1952 Sunrise WD", front="wide", paint=ORANGE, engine_color=ORANGE, rim_color=ORANGE, nose="round")
    return done(m)


def prairie_1956():  # T7 wheatland diesel with pony motor and full fenders
    m = T.tractor("1956 Prairie W-9 Diesel", front="wide", paint=RED, rim_color=CREAM, pony=True, diesel=True, fenders="orchard",
                  Rr=50, wr=20, rim_r=32, track_r=54, hood_top=98, hood_w=17, hood_x1=120, axf=98, sound="tractor_pony")
    return done(m)


def cornbelt_1958():  # T8 yellow industrial: loader + rear blade come stock
    m = T.tractor("1958 Cornbelt Industrial", front="wide", paint=YEL, engine_color=YEL, rim_color=YEL, nose="square", side_panels=False,
                  fenders="small", axr=-44, axf=78, Rr=40, wr=16, rim_r=24, Rf=22, wf=8, track_r=46, track_f=38, hood_top=80, hood_w=15,
                  hood_x0=4, hood_x1=100, seat_y=84, lugs=16)
    return done(m, stock=("loader",))


def hayfield_1963():  # T9 low-profile orchard tractor
    m = T.tractor("1963 Hayfield Orchard", front="wide", paint=GREEN, rim_color=CREAM, fenders="orchard", nose="round", hood_top=78,
                  seat_y=80, stack=False, Rr=44, track_r=50)
    return done(m, loader=False)


def homestead_1965():  # T10 garden tractor
    m = T.tractor("1965 Homestead Garden Tractor", front="wide", paint=WHITE, engine_color=DARK, rim_color=YEL, nose="square", stack=False,
                  side_panels=True, fenders="small", lugs=22, Rr=38, wr=20, rim_r=20, track_r=46, sound="scooter", deck=True)
    T.scale_model(m, 0.52)
    return done(m, garden=True, loader=False, duals=False)


def homestead_1968():  # T11 riding mower: short nose, small wheels, a deck
    m = T.tractor("1968 Homestead Rider", front="wide", paint=(0.80, 0.12, 0.10), engine_color=DARK, rim_color=WHITE, nose="square",
                  stack=False, side_panels=False, fenders="small", lugs=24, Rr=30, wr=20, rim_r=16, Rf=20, wf=10, rim_f=10, track_r=42,
                  hood_top=64, hood_x1=80, axf=70, sound="scooter", deck=True)
    T.scale_model(m, 0.5)
    return done(m, garden=True, loader=False, duals=False)


def granger_1972():  # T12 utility with ROPS
    m = T.tractor("1972 Granger 4000", front="wide", paint=BLUE, engine_color=BLUE, rim_color=GRAY, nose="square", side_panels=True,
                  fenders="flat", axr=-48, axf=86, Rr=44, wr=17, rim_r=28, Rf=22, wf=9, track_r=50, track_f=40, hood_top=86, hood_w=16,
                  hood_x1=110, sound="diesel", diesel=True)
    return done(m, stock=("canopy",))


def bigvalley_1978():  # T13 row-crop with a cab
    m = T.tractor("1978 Big Valley 4440", front="wide", paint=BLUE, rim_color=(0.75, 0.75, 0.72), nose="square", side_panels=True,
                  axr=-58, axf=100, Rr=52, wr=22, rim_r=34, Rf=26, wf=10, rim_f=13, track_r=58, track_f=44, hood_top=104, hood_w=18,
                  hood_x0=0, hood_x1=128, seat_y=104, fenders="small", diesel=True, sound="diesel")
    return done(m, stock=("cab", "front_weights"))


def bigvalley_1986():  # T14 4WD articulated: equal big wheels front and rear, long hood, cab
    m = T.tractor("1986 Big Valley 8650 4WD", front="wide", paint=BLUE, rim_color=(0.75, 0.75, 0.72), nose="square", side_panels=True,
                  axr=-120, axf=130, Rr=56, wr=24, rim_r=36, Rf=56, wf=24, rim_f=36, track_r=66, track_f=66, hood_top=118, hood_w=22,
                  hood_x0=-30, hood_x1=200, seat_y=118, fenders="small", diesel=True, sound="diesel_modern", mfwd=True, front_lugs=18)
    m.box("Articulation Joint", (-48, T.G + 50, 0), (20, 30, 28), DARK, region=T.GEAR, edge=3, part="Articulation Joint")
    return done(m, loader=False, stock=("cab", "duals"))


def granger_1995():  # T15 compact diesel with a loader
    m = T.tractor("1995 Granger 1720 Compact", front="wide", paint=ORANGE, engine_color=ORANGE, rim_color=GRAY, nose="square", mfwd=True,
                  axr=-38, axf=64, Rr=34, wr=14, rim_r=22, Rf=22, wf=10, rim_f=12, track_r=40, track_f=34, hood_top=70, hood_w=13,
                  hood_x0=4, hood_x1=86, seat_y=76, fenders="flat", diesel=True, sound="diesel_modern", lugs=18)
    return done(m, stock=("canopy", "loader"))


def bigvalley_2004():  # T16 front-wheel assist with a cab
    m = T.tractor("2004 Big Valley 7720", front="wide", paint=GREEN, rim_color=(0.75, 0.75, 0.72), nose="square", side_panels=True, mfwd=True,
                  axr=-60, axf=104, Rr=54, wr=24, rim_r=36, Rf=36, wf=16, rim_f=22, track_r=60, track_f=50, hood_top=108, hood_w=20,
                  hood_x0=0, hood_x1=134, seat_y=106, fenders="small", diesel=True, sound="diesel_modern")
    return done(m, stock=("cab", "front_weights", "wheel_weights"))


def puller_reward():  # T18 factory pulling tractor (reward)
    m = T.tractor("Earl's Pulling Tractor", front="wide", engine_color=DARK, rim_color=DARK, paint=RED, fenders="small", lugs=12, pull=True,
                  Rr=50, wr=24, rim_r=31, track_r=56, sound="v8_classic", chrome=True)
    return done(m, stock=("front_weights",))


def supermod_puller():  # B2 the moonshot: three engines side by side, three blowers, a wall of flames (rare reward)
    from tractorkit import G, CHROME, CAST, BLACK, FLAME_O, FLAME_Y, ENGINE, GEAR, LIGHT
    m = T.tractor("Triple Threat Super-Modified", front="wide", engine_color=DARK, rim_color=DARK, paint=ORANGE, fenders="small",
                  lugs=12, pull=True, Rr=50, wr=26, rim_r=31, track_r=58, hood_x1=196, axf=196, hood_w=13, nose="square",
                  side_panels=False, sound="race", chrome=True)
    for side, sg in (("Left", 1), ("Right", -1)):  # an outrigger engine each side on its own frame rails
        z = sg * 31
        m.box(f"{side} Outrigger Rail Front", (150, G + 30, z), (8, 6, 22), CAST, region=GEAR, edge=1, part="Outrigger Frame")
        m.box(f"{side} Outrigger Rail Rear", (20, G + 30, z), (8, 6, 22), CAST, region=GEAR, edge=1, part="Outrigger Frame")
        m.box(f"{side} Outrigger Beam", (85, G + 33, z), (138, 5, 6), CAST, region=GEAR, edge=1, part="Outrigger Frame")
        m.box(f"{side} Engine Block", (85, G + 50, z), (70, 28, 18), DARK, region=ENGINE, edge=3, steps=2, part=f"{side} Engine")
        m.box(f"{side} Engine Pan", (85, G + 34, z), (60, 6, 15), DARK, region=ENGINE, edge=1.5, part=f"{side} Engine")
        for k, zz in enumerate((z - 6, z + 6)):
            m.box(f"{side} Valve Cover {k + 1}", (85, G + 66, zz), (60, 5, 5), CHROME, region=ENGINE, edge=1.5, part=f"{side} Engine")
        m.box(f"{side} Blower Case", (85, G + 76, z), (32, 12, 15), (0.78, 0.78, 0.80), region=ENGINE, edge=2.5, part=f"{side} Blower")
        m.box(f"{side} Blower Scoop", (87, G + 88, z), (20, 10, 13), CHROME, region=ENGINE, edge=2, part=f"{side} Blower")
        m.box(f"{side} Scoop Mouth", (97.2, G + 88, z), (0.6, 7, 10), (0.05, 0.05, 0.05), region=ENGINE, edge=0.3, part=f"{side} Blower")
        out = z + sg * 11
        for k in range(4):  # zoomie headers out the side, flames out of each
            xx = 62 + k * 15
            m.tube(f"{side} Header {k + 1}", [(xx, G + 50, z + sg * 9), (xx, G + 50, out), (xx - 6, G + 72, out + sg * 3)], 2.6,
                   CHROME, region=ENGINE, part=f"{side} Headers")
            m.add(f"{side} Header Flame {k + 1}", "Spin", (xx - 9, G + 86, out + sg * 5), (14, 26, 14), FLAME_O, region=ENGINE,
                  smooth=True, points=[[0, -8], [4, -6], [5, -2], [3, 3], [0.6, 8], [0, 8]], sides=10, finish=LIGHT,
                  part=f"{side} Headers")
        m.rnd(f"{side} Coupler", (8, G + 50, z * 0.5), 5, 34, CHROME, axis="z", region=ENGINE, part=f"{side} Engine")
    return done(m, loader=False, duals=False, stock=("front_weights",))


def mower_racer():  # T19 riding mower turned racer
    m = T.tractor("Mower Racer", front="wide", paint=(0.95, 0.80, 0.10), engine_color=DARK, rim_color=DARK, nose="square", stack=False,
                  side_panels=False, fenders="none", lugs=20, Rr=30, wr=22, rim_r=16, Rf=20, wf=12, rim_f=10, track_r=44, hood_top=64,
                  hood_x1=80, axf=70, sound="twostroke", lights=False)
    T.scale_model(m, 0.5)
    return done(m, garden=True, loader=False, duals=False, racer=True)


def crawler_1946():  # B4 crawler: diesel with a pony motor, tracks instead of wheels, dozer blade as an upgrade
    m = T.crawler("1946 Ironwood Crawler TD", paint=(0.36, 0.40, 0.30), engine_color=(0.36, 0.40, 0.30), rim_color=(0.70, 0.12, 0.08),
                  pony=True, diesel=True, nose="square", hood_top=86, hood_x1=106, track_r=38, seat_y=84, sound="tractor_pony")
    sw, dp = T.full_kit(m, crawler=True, duals=False)
    T.tractor_rules(m, sw, dp)
    return m


VEHICLES = [
    ("ironwood_1918", 950, 3, ironwood_1918), ("ironwood_1929", 951, 3, ironwood_1929), ("prairie_r_1939", 952, 1, prairie_1939),
    ("hayfield_twin_1947", 953, 2, hayfield_1947), ("granger_utility_1949", 954, 0, granger_1949), ("sunrise_wd_1952", 955, 1, sunrise_1952),
    ("prairie_w9_1956", 956, 2, prairie_1956), ("cornbelt_industrial_1958", 957, 1, cornbelt_1958),
    ("hayfield_orchard_1963", 958, 2, hayfield_1963), ("homestead_garden_1965", 959, 0, homestead_1965),
    ("homestead_rider_1968", 960, 0, homestead_1968), ("granger_4000_1972", 961, 1, granger_1972), ("bigvalley_4440_1978", 962, 2, bigvalley_1978),
    ("bigvalley_8650_1986", 963, 3, bigvalley_1986), ("granger_1720_1995", 964, 1, granger_1995), ("bigvalley_7720_2004", 965, 2, bigvalley_2004),
    ("earls_pulling_tractor", 966, 3, puller_reward), ("mower_racer", 967, 0, mower_racer),
    ("supermod_puller", 968, 4, supermod_puller), ("ironwood_crawler_1946", 969, 2, crawler_1946),
]

# factory paint (chart numbers: 0 black, 2 blue, 6 red, 9 orange, 13 gray, 15 dark green, 18 green, 24 yellow, 25 cream, 26 white)
COLORS = {
    "ironwood_1918": [12, 13], "ironwood_1929": [13, 12], "prairie_r_1939": [6], "hayfield_twin_1947": [15, 18], "granger_utility_1949": [13],
    "sunrise_wd_1952": [9], "prairie_w9_1956": [6], "cornbelt_industrial_1958": [24], "hayfield_orchard_1963": [15, 18],
    "homestead_garden_1965": [26, 25], "homestead_rider_1968": [6, 26], "granger_4000_1972": [2, 17], "bigvalley_4440_1978": [2],
    "bigvalley_8650_1986": [2], "granger_1720_1995": [9], "bigvalley_7720_2004": [15], "earls_pulling_tractor": [6, 3, 24],
    "mower_racer": [24, 6, 0], "supermod_puller": [9, 6, 24], "ironwood_crawler_1946": [12, 13],
}

if __name__ == "__main__":
    for folder, vid, skill, fn in VEHICLES:
        m = fn()
        st = [p for p, r in m.rules.items() if not r["custom"]]
        print(f"{folder:28s} {len(m.pieces):4d} pieces {len(st):3d} stock {len(m.rules) - len(st):3d} upgrades "
              f"{sum(len(m.rules[p]['bolts']) for p in st):4d} bolts")
