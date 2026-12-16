"""The motorhome line-up after the E-350 Class C (rigs_rvs.py ships them, ids 851+ in RV_BUILDERS order).

Fett's variety rule: three Class C's that differ (rounded 1970s fiberglass, small Toyota, sloped no-bunk LeSharo),
five Class A's (rounded front-drive GMC, boxy Brave, fiberglass Travco, modern gas Class A, polished Airstream) and
four vans (VW pop-top, high-top Roadtrek, flat-nose Econoline, the low Vixen)."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from rigkit import ALU, lug_wheel  # noqa: E402
from camperkit import CANVAS_TAN, PALETTES  # noqa: E402
import rvkit  # noqa: E402
from rvkit import rv_spec, build_rv, poptop, high_top  # noqa: E402


def _cc(*a, **k):
    """rigs_rvs.class_c, imported late (rigs_rvs imports this file)."""
    main = sys.modules.get("__main__")
    mod = main if hasattr(main, "class_c") else __import__("rigs_rvs")
    return mod.class_c(*a, **k)

OFFWHITE = (0.94, 0.93, 0.90)


# ---------------------------------------------------------------- Class C variants ---------------------------------
def minnie_winnie_1976():
    """1976 Winnebago Minnie Winnie: rounded fiberglass Class C on a 1970s Dodge cab: a big round cab-over, a round
    back, our own wave stripe in brown and gold, single rear wheels, 1970s wood and plaid inside."""
    p = PALETTES["70s"]
    return _cc("1976 Winnebago Minnie Winnie", L=420, W=148, cab_w=124, axf=150, wb=232, R=22, tw=13,
                            yr=200, engine="v8_oldtruck", coach=OFFWHITE, stripe=(0.45, 0.26, 0.12),
                            stripe2=(0.88, 0.62, 0.18), coach_round=0.45, rear_r=40, duals=False, stripes="wave",
                            grille_col=(0.80, 0.80, 0.82), roof_air=True, lamps="round", badge=None, wood=p["wood"], cushion=p["cushion"],
                            mattress=p["mattress"])


def sunrader_1985():
    """1985 Toyota Sunrader: a small fiberglass motorhome on a Toyota pickup: narrow cab, small wheels, a molded
    rounded coach with a cab-over, three rainbow bands, no ladder."""
    p = PALETTES["80s"]
    return _cc("1985 Toyota Sunrader", L=360, W=140, cab_w=108, axf=124, wb=184, R=18, tw=11, yr=188,
                            engine="four_small", coach=OFFWHITE, stripe=(0.75, 0.20, 0.12), stripe2=(0.90, 0.50, 0.12),
                            coach_round=0.40, rear_r=34, duals=False, stripes="bands", grille_col=(0.15, 0.15, 0.16),
                            ladder=False, roof_air=False, lamps="small", badge=(0.75, 0.10, 0.10), wood=p["wood"], cushion=p["cushion"],
                            mattress=p["mattress"])


def lesharo_1986():
    """1986 Winnebago LeSharo: the small front-drive Class C: no bunk over the cab, a sloped fairing from the low
    cab up to the coach roof, single rear wheels, gray and red bands, 1980s inside."""
    p = PALETTES["80s"]
    return _cc("1986 Winnebago LeSharo", L=380, W=140, cab_w=120, axf=150, wb=210, R=20, tw=12, yr=184,
                            engine="four_small", coach=(0.86, 0.86, 0.84), stripe=(0.55, 0.12, 0.12),
                            stripe2=(0.30, 0.30, 0.32), coach_round=0.20, cabover=False, duals=False,
                            grille_col=(0.15, 0.15, 0.16), lamps="wide", badge=None, nose_drop=14, ladder=False, roof_air=True, wood=p["wood"],
                            cushion=p["cushion"], mattress=p["mattress"])


# ---------------------------------------------------------------- Class A -----------------------------------------
def gmc_motorhome_1976():
    """1976 GMC Motorhome 26: low, front-drive, rounded all over: a curved front with a big windshield, tandem rear
    wheels, two-tone gold under white with a long window band."""
    s = rv_spec(
        "1976 GMC Motorhome 26", era="70s", L=500, W=150, H=170, floor=22, fr=70, fb=40, rr=50, rb=56, br_f=16,
        br_r=12, plan_r=50, plan_k=0.10, round_lo=0.20, round_up=0.48, tumble=10, paint=(0.78, 0.60, 0.24),
        top=OFFWHITE, belt=0.40, front_window="wrap", fw_y=(0.48, 0.80),
        left_windows=[(0.22, 44), (0.42, 44), (0.62, 44)], right_windows=[(0.20, 44), (0.40, 40)],
        win_y=(0.50, 0.76), door_at=0.58, door_w=32, awning=200, ac=True,
        layout=[("bed", 0.24), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.22), ("dinette_R|sofa_L", 0.26),
                ("aisle", 0.14)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_classic", axf=b.xf - 80, axr=b.xr + 130, R=20, tw=12, tandem=46,
                    x_engine=b.xf - 70, rwd=False, cockpit_x=(b.xf - 110, b.xf - 66), cab_kw=dict(x_door=b.xf - 104, door_w=40,
                    both_doors=False, ws_y=(0.48, 0.80)), lamps="square", grille=(0.20, 0.20, 0.22), grille_w=0.55)


def winnebago_brave_1972():
    """1972 Winnebago Brave: the boxy one: flat front and back, a split windshield, a broad stripe that sweeps up
    the side in our own pattern, dual rear wheels."""
    s = rv_spec("1972 Winnebago Brave", era="70s", L=430, W=150, H=192, floor=28, fr=14, fb=140, rr=8, rb=156,
                br_f=8, br_r=6, round_lo=0.06, round_up=0.10, tumble=1, paint=OFFWHITE, top=OFFWHITE, top_paint=True,
                belt=0.40, belt_trim=False, front_window="pair", fw_y=(0.50, 0.80),
                left_windows=[(0.24, 40), (0.56, 40)], right_windows=[(0.22, 36)], win_y=(0.52, 0.76),
                door_at=0.56, door_w=32, awning=170, ac=True, ladder=True,
                swoosh=((0.12, 0.12, 0.14), (0.85, 0.55, 0.12)),
                layout=[("bed", 0.26), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.24), ("dinette", 0.20),
                        ("aisle", 0.16)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_oldtruck", axf=b.xf - 70, axr=b.xr + 110, R=22, tw=13, duals=True,
                    x_engine=b.xf - 60, cockpit_x=(b.xf - 100, b.xf - 56), cab_kw=dict(x_door=b.xf - 96, door_w=38,
                    both_doors=False, ws_y=(0.50, 0.80)), lamps="round2", grille=(0.75, 0.75, 0.78), grille_w=0.6)


def dodge_travco_1966():
    """1966 Dodge Travco 270: the fiberglass "loaf": rounded front and back, a wrap windshield, a turquoise band
    with a polished belt, 1960s inside."""
    s = rv_spec("1966 Dodge Travco 270", era="60s", L=440, W=148, H=182, floor=26, fr=76, fb=56, rr=64, rb=56,
                br_f=14, br_r=12, plan_r=56, plan_k=0.16, round_lo=0.30, round_up=0.56, tumble=10,
                paint=(0.25, 0.60, 0.62), top=OFFWHITE, belt=0.38, front_window="wrap", fw_y=(0.50, 0.80),
                left_windows=[(0.26, 36), (0.56, 36)], right_windows=[(0.24, 34)], win_y=(0.52, 0.76),
                door_at=0.56, door_w=32, awning=150, rear_window=True,
                layout=[("bed", 0.26), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.24), ("dinette", 0.22),
                        ("aisle", 0.14)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_classic", axf=b.xf - 84, axr=b.xr + 110, R=21, tw=12, duals=True,
                    x_engine=b.xf - 74, cockpit_x=(b.xf - 116, b.xf - 72), cab_kw=dict(x_door=b.xf - 110, door_w=36,
                    both_doors=False, ws_y=(0.50, 0.80)), lamps="round2", grille=(0.80, 0.80, 0.82), grille_w=0.45)


def gas_class_a_2006():
    """2006 short gas Class A 26: the modern one: a molded front cap with a huge sloped windshield, a road-side
    slide-out, swoosh graphics, roof air, electric awning, ladder, modern inside."""
    s = rv_spec("2006 Gas Class A 26", era="00s", L=500, W=156, H=214, floor=34, fr=54, fb=110, rr=10, rb=172,
                br_f=16, br_r=6, round_lo=0.06, round_up=0.14, tumble=2, paint=OFFWHITE, top=OFFWHITE,
                top_paint=True, belt=0.40, belt_trim=False, front_window="wrap", fw_y=(0.42, 0.80), modern=True,
                left_windows=[(0.20, 34)], right_windows=[(0.20, 34), (0.44, 40)], win_y=(0.54, 0.76),
                door_at=0.64, door_w=32, awning=200, ac=True, ladder=True, slide_out=(0.48, 120, 14),
                swoosh=((0.42, 0.10, 0.10), (0.60, 0.60, 0.62)),
                layout=[("bed", 0.26), ("bath_R|wardrobe_L", 0.16), ("galley_R|sofa_L", 0.26), ("dinette", 0.18),
                        ("aisle", 0.14)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_modern", axf=b.xf - 76, axr=b.xr + 120, R=24, tw=14, duals=True,
                    x_engine=b.xf - 66, cockpit_x=(b.xf - 108, b.xf - 62), cab_kw=dict(x_door=b.xf - 104, door_w=38,
                    both_doors=False, ws_y=(0.42, 0.80)), lamps="square", grille=(0.15, 0.15, 0.16), grille_w=0.5,
                    bumper=(0.20, 0.20, 0.22))


def airstream_motorhome_1980():
    """1980 Airstream motorhome 280: polished aluminum Class A: curved both ways at both ends like the trailers, a
    wrap windshield, riveted seams, dual rear wheels."""
    s = rv_spec("1980 Airstream Motorhome 280", era="80s", L=500, W=150, H=184, floor=28, fr=110, fb=40, rr=100,
                rb=12, br_f=16, br_r=16, plan_r=90, plan_k=0.28, round_lo=0.40, round_up=0.56, tumble=9,
                polished=True, paint=(0.22, 0.24, 0.28), belt=0.30, seams=12, front_window="wrap", fw_y=(0.44, 0.76),
                left_windows=[(0.30, 34), (0.62, 38)], right_windows=[(0.26, 30)], win_y=(0.50, 0.72),
                door_at=0.56, door_w=30, awning=170, ac=True,
                layout=[("bed", 0.26), ("bath_L|wardrobe_R", 0.14), ("galley_L|aisle_R", 0.24), ("dinette", 0.22),
                        ("aisle", 0.14)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_oldtruck", axf=b.xf - 96, axr=b.xr + 120, R=21, tw=12, duals=True,
                    x_engine=b.xf - 86, cockpit_x=(b.xf - 128, b.xf - 84), cab_kw=dict(x_door=b.xf - 124, door_w=36,
                    both_doors=False, ws_y=(0.44, 0.76)), lamps="square", grille=(0.70, 0.71, 0.74), grille_w=0.5)


# ---------------------------------------------------------------- vans ---------------------------------------------
def westfalia_1978():
    """1978 VW Westfalia: the bay-window bus with the pop-top that lifts higher at the front, two-tone, a split
    windshield, round headlights, the engine in the back, sliding curb-side door."""
    s = rv_spec("1978 VW Westfalia Camper", era="70s", L=284, W=112, H=126, floor=22, fr=30, fb=44, rr=16, rb=80,
                br_f=10, br_r=8, round_lo=0.20, round_up=0.40, tumble=4, paint=(0.85, 0.45, 0.12), top=OFFWHITE,
                belt=0.50, belt_trim=False, front_window="wide", fw_y=(0.58, 0.86),
                left_windows=[(0.30, 34), (0.56, 34)], right_windows=[(0.30, 34)], win_y=(0.58, 0.84),
                door_at=0.50, door_w=44, roof_vent=False, rear_window=True,
                layout=[("bed", 0.40), ("galley_L|aisle_R", 0.32), ("aisle", 0.28)])
    b = rvkit.Body(s)

    def after(m, b_, nm, ins):
        poptop(m, b_, b_.xr + 40, b_.xf - 50, 46, canvas=(0.92, 0.90, 0.84), tent_front=True)
        # the VW roundel and the V on the nose
        y = b_.yb + 0.40 * (b_.yt - b_.yb)
        x = b_.surf_x(y, 1)
        m.add("Nose Roundel", "Round", (x + 0.8, y, 0), (12, 1.4, 12), CHROME, region=BODY, part="Grille",
              rot=(0, 0, 90))
    return build_rv(s, engine="flat4_vw", axf=b.xf - 34, axr=b.xr + 52, R=18, tw=10, x_engine=b.xr + 122, rwd=False,
                    muffler_axle=b.xr + 6,
                    cockpit_x=(b.xf - 50, b.xf - 22), cab_kw=dict(x_door=b.xf - 46, door_w=40, ws_y=(0.58, 0.86)),
                    generator=False, lamps="round1", grille=OFFWHITE, grille_w=0.2, lamp_y=0.30,
                    bumper=OFFWHITE, after=after)


def roadtrek_1998():
    """1998 Roadtrek 190: a Dodge van with a molded high top: a short hood, the high top rising behind the
    windshield, swoosh graphics, a rear spare, a modern little galley and fold-out bed."""
    s = rv_spec("1998 Roadtrek 190", era="90s", L=360, W=128, H=134, floor=24, fr=10, fb=36, rr=12, rb=100,
                br_f=8, br_r=6, hood=(66, 58, 44), round_lo=0.12, round_up=0.30, tumble=4, paint=OFFWHITE,
                top=OFFWHITE, top_paint=True, belt=0.42, belt_trim=False, front_window="wide", fw_y=(0.62, 0.88),
                left_windows=[(0.40, 40)], right_windows=[(0.30, 30)], win_y=(0.58, 0.82), door_at=0.56,
                door_w=40, roof_vent=False, rear_window=True, spare="rear", td=40, tyre_w=11,
                swoosh=((0.20, 0.30, 0.50), (0.60, 0.62, 0.66)),
                layout=[("bed", 0.36), ("galley_R|bath_L", 0.34), ("aisle", 0.30)])
    b = rvkit.Body(s)

    def after(m, b_, nm, ins):
        high_top(m, b_, b_.xr + 6, b_.xf - 66 - 30, 38)
        m.add("Roof Air Shroud", "Box", ((b_.xr + b_.xf) / 2 - 20, b_.yt + 44, 0), (44, 14, 36), WHITE, region=ENGINE,
              part="Roof Air", edge=5, steps=3, smooth=True)
    return build_rv(s, engine="v8_modern", axf=b.xf - 40, axr=b.xr + 76, R=20, tw=11, x_engine=b.xf - 40,
                    cockpit_x=(b.xf - 110, b.xf - 84), cab_kw=dict(x_door=b.xf - 100, door_w=44, ws_y=(0.58, 0.86)),
                    generator=True, lamps="square", grille=(0.70, 0.71, 0.74), grille_w=0.5, lamp_y=0.34,
                    bumper=(0.60, 0.61, 0.64), after=after)


def econoline_1965():
    """1965 Ford Econoline camper: the flat-nosed first Econoline with a one-piece windshield, a flat lift-up
    roof, white over a painted body, the engine between the seats, simple 1960s inside."""
    s = rv_spec("1965 Ford Econoline Camper", era="60s", L=280, W=110, H=124, floor=22, fr=20, fb=48, rr=10, rb=86,
                br_f=8, br_r=6, round_lo=0.10, round_up=0.24, tumble=3, paint=(0.32, 0.55, 0.38), top=OFFWHITE,
                belt=0.48, front_window="wide", fw_y=(0.56, 0.84), left_windows=[(0.34, 34), (0.58, 30)],
                right_windows=[(0.28, 30)], win_y=(0.58, 0.82), door_at=0.56, door_w=40, roof_vent=False,
                rear_window=True, layout=[("bed", 0.38), ("galley_L|aisle_R", 0.30), ("aisle", 0.32)])
    b = rvkit.Body(s)

    def after(m, b_, nm, ins):
        poptop(m, b_, b_.xr + 30, b_.xf - 70, 34, canvas=(0.85, 0.80, 0.66))
    return build_rv(s, engine="six_oldcar", axf=b.xf - 40, axr=b.xr + 60, R=17, tw=9, x_engine=b.xf - 70,
                    cockpit_x=(b.xf - 50, b.xf - 22), cab_kw=dict(x_door=b.xf - 44, door_w=40, ws_y=(0.56, 0.84)),
                    generator=False, lamps="round1", grille=(0.80, 0.80, 0.82), grille_w=0.55, lamp_y=0.30,
                    after=after)


def vixen_1987():
    """1987 Vixen 21: the low, sports-car-like motorhome: a long sloping nose, a fast windshield, a low roof with a
    pop-up over the back, square lamps, dark gray with a red line, the diesel four."""
    s = rv_spec("1987 Vixen 21", era="80s", L=410, W=136, H=118, floor=20, fr=14, fb=24, rr=60, rb=48,
                br_f=8, br_r=10, hood=(90, 40, 80), round_lo=0.14, round_up=0.36, tumble=5,
                paint=(0.24, 0.25, 0.27), top=(0.24, 0.25, 0.27), top_paint=True, belt=0.42, belt_trim=False,
                front_window="wide", fw_y=(0.52, 0.86), left_windows=[(0.40, 50)], right_windows=[(0.36, 36)],
                win_y=(0.52, 0.84), door_at=0.50, door_w=34, roof_vent=False, rear_window=True,
                stripes=[(18, 20, (0.80, 0.12, 0.10), False)],
                layout=[("bed", 0.36), ("galley_L|bath_R", 0.34), ("dinette", 0.30)])
    b = rvkit.Body(s)

    def after(m, b_, nm, ins):
        poptop(m, b_, b_.xr + 70, b_.xf - 90 - 90, 28, canvas=(0.50, 0.50, 0.52))
    return build_rv(s, engine="four_small", axf=b.xf - 60, axr=b.xr + 100, R=20, tw=12, x_engine=b.xf - 56,
                    cockpit_x=(b.xf - 150, b.xf - 116), cab_kw=dict(x_door=b.xf - 140, door_w=46, ws_y=(0.52, 0.86)),
                    generator=False, lamps="square", grille=(0.12, 0.12, 0.13), grille_w=0.6, lamp_y=0.30,
                    bumper=(0.18, 0.18, 0.20), after=after)


def gmc_motorhome_1973():
    """1973 GMC Motorhome 23 (rare): the first-year short coach, three feet shorter than the 1976 26-footer, in the
    launch two-tone (metallic blue under a white top with a polished belt), fewer side windows, a front dinette."""
    s = rv_spec(
        "1973 GMC Motorhome 23", era="70s", L=450, W=150, H=170, floor=22, fr=70, fb=40, rr=50, rb=56, br_f=16,
        br_r=12, plan_r=50, plan_k=0.10, round_lo=0.20, round_up=0.48, tumble=10, paint=(0.22, 0.38, 0.62),
        top=OFFWHITE, belt=0.42, front_window="wrap", fw_y=(0.48, 0.80),
        left_windows=[(0.26, 40), (0.54, 52)], right_windows=[(0.30, 40)],
        win_y=(0.50, 0.76), door_at=0.56, door_w=32, awning=170, ac=False,
        layout=[("bed", 0.26), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.22), ("dinette", 0.24),
                ("aisle", 0.14)])
    b = rvkit.Body(s)
    return build_rv(s, engine="v8_classic", axf=b.xf - 80, axr=b.xr + 115, R=20, tw=12, tandem=46,
                    x_engine=b.xf - 70, rwd=False, cockpit_x=(b.xf - 110, b.xf - 66), cab_kw=dict(x_door=b.xf - 104, door_w=40,
                    both_doors=False, ws_y=(0.48, 0.80)), lamps="round2", grille=(0.75, 0.75, 0.78), grille_w=0.55)


RV_BUILDERS = [
    ("winnebago_minnie_winnie", minnie_winnie_1976),
    ("toyota_sunrader", sunrader_1985),
    ("winnebago_lesharo", lesharo_1986),
    ("gmc_motorhome", gmc_motorhome_1976),
    ("winnebago_brave", winnebago_brave_1972),
    ("dodge_travco", dodge_travco_1966),
    ("gas_class_a", gas_class_a_2006),
    ("airstream_motorhome", airstream_motorhome_1980),
    ("vw_westfalia", westfalia_1978),
    ("roadtrek_190", roadtrek_1998),
    ("ford_econoline_camper", econoline_1965),
    ("vixen_21", vixen_1987),
    ("gmc_motorhome_1973", gmc_motorhome_1973),  # rare (secret)
]
