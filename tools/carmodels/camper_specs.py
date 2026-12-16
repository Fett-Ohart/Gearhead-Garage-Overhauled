"""The camper line-up after the Shasta (rigs_campers.py ships them, ids 801+ in CAMPER_BUILDERS order).

Fett's variety rule (Dec 13 2026): nothing too alike. Each camper has its own outline, skin, openings, running gear
and inside layout; the pop-ups each fold up a different way (hard walls, canvas, A-frame, telescoping top)."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from rigkit import ALU, STEEL  # noqa: E402
from camperkit import Spec, build, CANVAS_TAN, SATIN, CREAM, PALETTES  # noqa: E402

OFFWHITE = (0.94, 0.93, 0.90)


# ---------------------------------------------------------------- helpers for the special tops ------------------
def _box_shell(m, b, name, y_top, *, part="Shell", color=None, paint=True, hw=None, rnd=0.12, roof=False, x0=None,
               x1=None, y_bot=None):
    """A straight box shell from the body bottom curve (or y_bot) to y_top over x0..x1."""
    s = b.s
    secs = []
    for x in b.xs():
        if (x0 is not None and x < x0) or (x1 is not None and x > x1):
            continue
        bt = b.bottom(x) if y_bot is None else max(y_bot, b.bottom(x))
        t = min(b.top(x), y_top)
        h = b.half(x) if hw is None else hw
        if t - bt > 1:
            secs.append((x, bt, t, h, h, rnd))
    kw = {"roof": True} if roof else {}
    shell(m, name, secs, paint=paint, color=color or s.paint, part=part, **kw)


def _galley_hatch_inside(m, b, nm, ins):
    """Teardrop galley under the rear hatch: counter across the back with a stove, sink and icebox, shelves above;
    a bulkhead, then the bed fills the cabin."""
    p = ins.pal
    ya = b.yb + 0.45 * (b.yt - b.yb)
    xg0 = b.surf_x(ya, -1) + 2
    xg1 = xg0 + 30
    ins.add("Galley Bulkhead", "Box", xg1, xg1 + 2, ins.yf, b.top(xg1) - 4, -ins.zw, ins.zw, p["wood"], "Cabinets")
    ins.add("Galley Counter", "Box", xg0 - 10, xg1, ins.yf + 20, ins.yf + 22, -ins.zw, ins.zw, p["counter"],
            "Cabinets")
    ins.add("Galley Base", "Box", xg0 - 6, xg1, ins.yf, ins.yf + 20, -ins.zw, ins.zw, p["wood"], "Cabinets")
    m.add(nm("Stove Top"), "Box", (xg0 + 2, ins.yf + 22.6, 14), (14, 1.2, 18), BLACK, region=BODY, part="Stove")
    for k, dz in enumerate((-4, 4)):
        m.add(nm("Burner"), "Round", (xg0 + 2, ins.yf + 23.4, 14 + dz), (5, 1, 5), DARK, region=BODY, part="Stove")
    m.add(nm("Sink Bowl"), "Box", (xg0 + 4, ins.yf + 21.5, -16), (12, 2, 12), ALU, region=BODY, part="Sink")
    m.add(nm("Hand Pump"), "Round", (xg0 + 12, ins.yf + 27, -16), (2, 10, 2), CHROME, region=BODY, part="Sink")
    ins.add("Icebox", "Box", xg0 + 4, xg1 - 1, ins.yf + 23, ins.yf + 40, -4, 8, CREAM, "Icebox", edge=1, steps=1)
    ins.add("Galley Shelf", "Box", xg0 + 10, xg1, b.top(xg1) - 18, b.top(xg1) - 16, -ins.zw, ins.zw, p["wood"],
            "Cabinets")
    xb1 = b.surf_x(ya, 1) - 4
    ins.bed(xg1 + 3, xb1, "B", y=6, pillow_at=1)
    ins.add("Front Cabinet", "Box", xb1 - 10, xb1, b.top(xb1 - 5) - 24, b.top(xb1 - 5) - 6, -ins.zw, ins.zw, p["wood"],
            "Cabinets")
    m.add(nm("Reading Lamp"), "Round", (xb1 - 12, b.top(xb1 - 12) - 10, ins.zw - 8), (6, 4, 6), (1.0, 0.95, 0.75),
          finish=LIGHT, region=BODY, part="Inside Lights")


def _no_layout(m, b, nm, ins):
    pass


# ---------------------------------------------------------------- the campers --------------------------------------
def teardrop_1947():
    """1947 teardrop: the tiny sleeper, a long tear-shaped profile, round-topped doors with portholes, a galley under
    the rear hatch, wheels outside the body under polished fenders."""
    s = Spec("1947 Teardrop Trailer", era="40s", L=200, W=92, H=118, floor=24, tongue=60, fr=74, fb=10, rr=124, rb=6,
             br_f=10, br_r=4, round_lo=0.2, round_up=0.45, tumble=0, paint=(0.46, 0.10, 0.12), top=(0.46, 0.10, 0.12),
             top_paint=True, belt=0.32, front_window="none", rear_window=False, door_at=0.60, door_w=34,
             door_round=True, awning=0, roof_vent=True, galley_hatch=True, wheels_out=True, td=34, tyre_w=11,
             fender="alu", ax_at=0.50, layout=[("aisle", 1)], marker_y=60)
    m = build(s, after=_galley_hatch_inside)
    return m


def scotty_1962():
    """1962 Serro Scotty Sportsman: the little bread-loaf canned ham, red under a white top, a pair of small front
    windows, an upright front and a round back, no wings."""
    s = Spec("1962 Serro Scotty Sportsman", era="60s", L=184, W=110, H=142, floor=28, tongue=50, fr=36, fb=58,
             rr=54, rb=18, round_lo=0.15, round_up=0.40, paint=(0.72, 0.14, 0.12), top=OFFWHITE, belt=0.40,
             front_window="pair", fw_y=(0.52, 0.72), left_windows=[(0.36, 30)], right_windows=[(0.22, 22)],
             door_at=0.64, door_w=30, awning=80, td=36, ax_at=0.46,
             stripes=[(0.40 * 114 + 6, 0.40 * 114 + 8, (0.95, 0.80, 0.25), False)],
             layout=[("bed", 0.40), ("galley_L|aisle_R", 0.26), ("dinette", 0.34)])
    return build(s)


def bambi_1963():
    """1963 Airstream Bambi: the polished silver bullet, curved both ways at both ends, riveted panel seams, a blue
    belt band, a low wraparound front window."""
    s = Spec("1963 Airstream Bambi", era="60s", L=262, W=118, H=158, floor=30, tongue=56, fr=96, fb=8, rr=96, rb=8,
             br_f=14, br_r=14, plan_r=80, plan_k=0.34, round_lo=0.40, round_up=0.58, tumble=9, polished=True,
             paint=(0.18, 0.36, 0.62), belt=0.34, seams=7, front_window="wide", fw_y=(0.40, 0.60),
             left_windows=[(0.30, 28), (0.62, 30)], right_windows=[(0.26, 26)], win_y=(0.48, 0.72), door_at=0.50,
             door_w=30, awning=100, td=38, ax_at=0.47, layout=[("bed", 0.34), ("galley_L|aisle_R", 0.30),
                                                                 ("dinette", 0.36)])
    return build(s)


def spartan_manor_1952():
    """1952 Spartan Manor: aircraft-aluminum box with racetrack ends, satin riveted skin with lots of seams, a
    maroon belly band, big front windows, tandem axles and a 1950s living room."""
    s = Spec("1952 Spartan Manor", era="50s", L=420, W=124, H=172, floor=32, tongue=60, fr=26, fb=102, rr=26,
             rb=102, br_f=12, br_r=12, plan_r=46, plan_k=0.42, round_lo=0.12, round_up=0.18, tumble=2,
             polished=True, metal=SATIN, paint=(0.50, 0.12, 0.14), belt=0.20, seams=13, front_window="wide",
             fw_y=(0.48, 0.74), left_windows=[(0.16, 40), (0.44, 44), (0.74, 44)],
             right_windows=[(0.20, 40), (0.84, 34)], win_y=(0.46, 0.76), door_at=0.60, door_w=32, awning=140,
             axles=2, td=40, ax_at=0.42, fender="alu",
             stripes=[(0.20 * 140 - 18, 0.20 * 140 - 2, (0.50, 0.12, 0.14), True)],
             layout=[("bed", 0.24), ("bath_L|wardrobe_R", 0.14), ("galley_L|aisle_R", 0.26), ("sofa_L|dinette_R", 0.36)])
    return build(s)


def holiday_house_1963():
    """1963 Holiday House: space-age, a front wall of glass leaning forward, flat roof, tail fins on the back
    corners, blue under white."""
    s = Spec("1963 Holiday House", era="60s", L=300, W=118, H=160, floor=30, tongue=56, fr=8, fb=118, rr=22, rb=70,
             br_f=4, br_r=10, slant=36, round_lo=0.08, round_up=0.12, tumble=1, paint=(0.20, 0.45, 0.70),
             top=OFFWHITE, belt=0.36, front_window="slant", left_windows=[(0.24, 40), (0.56, 30)],
             right_windows=[(0.22, 30)], win_y=(0.50, 0.78), door_at=0.56, door_w=30, awning=120, fins=True,
             td=38, ax_at=0.46, layout=[("bed", 0.30), ("galley_L|bath_R", 0.30), ("dinette", 0.40)])
    return build(s)


def _popup(m, b, nm, *, ybox, walls, ends, bl, lid_col, wall_col):
    """Pop-up top: base box to ybox, then walls (hard | canvas) up to the lid, bunk ends (hard | canvas) out front
    and back on platforms, lift posts at the corners."""
    s = b.s
    ylid = b.yt
    _box_shell(m, b, "Lower Shell", ybox)
    if walls == "hard":
        secs = [(x, ybox - 1, ylid - 3, b.hw - 0.4, b.hw - 0.4, 0.05) for x in b.xs()[2:-2]]
        shell(m, "Hard Walls", secs, color=wall_col, part="Hard Walls")
    else:
        secs = [(x, ybox - 1, ylid - 3, b.hw - 1.5, b.hw - 1.0, 0.08) for x in b.xs()[2:-2]]
        shell(m, "Canvas Walls", secs, color=wall_col, part="Canvas")
    m.span("Roof Lid", "Box", b.xr - 1, b.xf + 1, ylid - 3.5, ylid, -(b.hw + 1), b.hw + 1, color=lid_col, paint=True,
           region=BODY, part="Pop-up Roof", edge=1.5, steps=2, smooth=True, roof=True)
    for k, (x, sz) in enumerate(((b.xr + 5, 1), (b.xr + 5, -1), (b.xf - 5, 1), (b.xf - 5, -1))):
        m.add(f"Lift Post {k + 1}", "Box", (x, (ybox + ylid) / 2, sz * (b.hw - 2)), (2.5, ylid - ybox - 4, 2.5), ALU,
              region=BODY, part="Lift System")
    m.add("Lift Crank", "Box", (b.xr - 1.5, ybox - 16, b.hw - 20), (3, 4, 4), CHROME, region=BODY, part="Lift System")
    hh = ylid - ybox - 6
    for end, (xa, xb) in (("Front", (b.xf, b.xf + bl)), ("Rear", (b.xr - bl, b.xr))):
        m.span(f"{end} Bunk Platform", "Box", xa, xb, ybox - 4, ybox, -(b.hw - 3), b.hw - 3, color=DARK, region=BODY,
               part="Bunk Ends")
        secs = []
        for k in range(9):
            x = xa + (xb - xa) * k / 8
            u = (x - xa) / (xb - xa) if end == "Front" else (xb - x) / (xb - xa)
            h = max(10, hh * math.sqrt(max(0.0, 1 - (u * 0.92) ** 2)))
            secs.append((x, ybox, ybox + h, b.hw - 4, b.hw - 6, 0.55))
        if ends == "hard":
            shell(m, f"{end} Bunk Shell", secs, color=lid_col, paint=True, part="Bunk Ends")
        else:
            shell(m, f"{end} Bunk Tent", secs, color=wall_col, part="Canvas")
            xm = (xa + xb) / 2
            for side, sz in (("Left", 1), ("Right", -1)):
                m.add(f"{end} {side} Bunk Window", "Box", (xm, ybox + hh * 0.42, sz * (b.hw - 3.5)), ((xb - xa) * 0.5,
                      hh * 0.32, 1), (0.25, 0.30, 0.32), region=BODY, part="Canvas")
    return ybox


def apache_1968():
    """1968 Apache Eagle: the hard-side pop-up: tan walls fold up on cables, hard clamshell bunk ends front and
    back, green fiberglass box."""
    ybox = G + 92

    def top(m, b, nm):
        _popup(m, b, nm, ybox=ybox, walls="hard", ends="hard", bl=56, lid_col=(0.34, 0.52, 0.32), wall_col=CANVAS_TAN)

    def inside(m, b, nm, ins):
        for xa, xb in ((b.xf + 2, b.xf + 54), (b.xr - 54, b.xr - 2)):
            ins.add("Bunk Mattress", "Box", xa, xb, ybox, ybox + 7, -(b.hw - 6), b.hw - 6, ins.pal["mattress"], "Bed",
                    edge=2, steps=1)
    s = Spec("1968 Apache Eagle", era="60s", L=220, W=120, H=184, floor=26, tongue=60, fr=10, fb=150, rr=10, rb=150,
             br_f=8, br_r=8, paint=(0.34, 0.52, 0.32), top_paint=True, belt=0.40, belt_trim=False,
             front_window="none", rear_window=False, left_windows=[(0.30, 50), (0.70, 40)],
             right_windows=[(0.25, 40)], win_y=(0.56, 0.84), door_at=0.66, door_w=28, awning=0, roof_vent=True,
             td=36, ax_at=0.48, marker_y=56, stripes=[(40, 44, (0.90, 0.86, 0.70), False)],
             layout=[("galley_L|dinette_R", 0.62), ("sofa_L|aisle_R", 0.38)], ceiling=180)
    return build(s, top_fn=top, after=inside)


def coleman_1985():
    """1985 Coleman pop-up: the canvas tent trailer: a low white box with brown stripes, a roof that cranks up on
    four posts, canvas walls with vinyl windows and canvas bunk-end tents over pull-out beds."""
    ybox = G + 86

    def top(m, b, nm):
        _popup(m, b, nm, ybox=ybox, walls="canvas", ends="canvas", bl=60, lid_col=OFFWHITE,
               wall_col=(0.70, 0.66, 0.56))

    def inside(m, b, nm, ins):
        for xa, xb in ((b.xf + 2, b.xf + 58), (b.xr - 58, b.xr - 2)):
            ins.add("Bunk Mattress", "Box", xa, xb, ybox, ybox + 7, -(b.hw - 6), b.hw - 6, ins.pal["mattress"], "Bed",
                    edge=2, steps=1)
    s = Spec("1985 Coleman Pop-up", era="80s", L=240, W=128, H=190, floor=26, tongue=62, fr=10, fb=150, rr=10,
             rb=150, br_f=10, br_r=10, paint=OFFWHITE, top_paint=True, belt=0.40, belt_trim=False,
             front_window="none", rear_window=False, left_windows=[(0.25, 52), (0.72, 52)],
             right_windows=[(0.24, 46)], win_y=(0.56, 0.84), door_at=0.70, door_w=30, awning=0, td=36, ax_at=0.48,
             marker_y=52, stripes=[(30, 34, (0.45, 0.28, 0.16), False), (36, 38, (0.85, 0.55, 0.20), False)],
             layout=[("galley_L|dinette_R", 0.60), ("aisle", 0.40)], ceiling=186)
    return build(s, top_fn=top, after=inside)


def aframe_1998():
    """1998 A-frame camper: the walls fold up into a steep triangle, white roof panels with a ridge cap, a front
    gable window and skylights in the slopes; low box underneath."""
    ybox = G + 84
    ridge = G + 206

    def top(m, b, nm):
        _box_shell(m, b, "Lower Shell", ybox)
        secs = [(x, ybox - 1, ridge, b.hw - 0.5, 1.5, 0.0) for x in b.xs()[2:-2]]
        shell(m, "Roof Panels", secs, color=b.s.top, paint=True, part="Roof Panels", roof=True, smooth=False)
        m.add("Ridge Cap", "Box", ((b.xf + b.xr) / 2, ridge, 0), (b.xf - b.xr - 4, 2.5, 6), ALU, region=BODY,
              part="Trim")
        x = b.xf - 2
        m.add("Gable Window", "Box", (x + 0.4, ybox + 46, 0), (2, 40, 44), GLASS, finish=GLASSF, region=BODY,
              part="Front Window", edge=1, steps=2, smooth=True)
        m.add("Rear Gable Window", "Box", (b.xr + 1.6, ybox + 40, 0), (2, 30, 34), GLASS, finish=GLASSF,
              region=BODY, part="Rear Window", edge=1, steps=2, smooth=True)
        ang = math.degrees(math.atan2(b.hw, ridge - ybox))
        for side, sz in (("Left", 1), ("Right", -1)):
            for k, c in enumerate((0.32, 0.68)):
                y = ybox + 0.42 * (ridge - ybox)
                z = sz * (b.hw * (1 - 0.42) + 0.6)
                m.add(f"{side} Skylight {k + 1}", "Box", (b.at(c), y, z), (40, 34, 1.6), GLASS, finish=GLASSF,
                      region=BODY, part="Side Windows", rot=(-sz * ang, 0, 0), edge=1, steps=2, smooth=True)
            m.add(f"{side} Roof Strut", "Box", (b.at(0.5), ybox + 20, sz * (b.hw - 6)), (2, 36, 2), ALU, region=BODY,
                  part="Lift System", rot=(-sz * 30, 0, 0))
        # the door is a panel in the slope over a step-in box door
        dx = b.at(0.66)
        y = ybox + 0.32 * (ridge - ybox)
        m.add("Door Upper", "Box", (dx, y, -(b.hw * (1 - 0.32) + 0.8)), (30, 2 * 0.32 * (ridge - ybox) * 1.1, 1.6),
              b.s.top, paint=True, region=BODY, part="Door", rot=(ang, 0, 0))

    s = Spec("1998 A-frame Camper", era="90s", L=250, W=126, H=206 - 0.0, floor=26, tongue=60, fr=8, fb=160, rr=8,
             rb=160, br_f=8, br_r=8, paint=(0.86, 0.86, 0.84), top=OFFWHITE, top_paint=True, belt=0.30,
             belt_trim=False, front_window="none", rear_window=False, door_at=0.66, door_w=30, door_h=52,
             awning=0, roof_vent=False, td=38, ax_at=0.47, marker_y=50,
             stripes=[(30, 34, (0.20, 0.45, 0.48), False), (36, 38, (0.55, 0.30, 0.42), False)],
             layout=[("bed", 0.36), ("galley_L|aisle_R", 0.30), ("dinette", 0.34)], ceiling=200,
             a_frame=(G + 84, G + 206))
    return build(s, top_fn=top)


def hilo_1974():
    """1974 Hi-Lo: the telescoping trailer: the whole top half rides up on a crank over the lower half, so it tows
    low and camps tall; white with brown and orange stripes, tandem axles."""
    ysplit = G + 112

    def top(m, b, nm):
        _box_shell(m, b, "Lower Shell", ysplit + 10, hw=b.hw - 3, rnd=0.10)
        secs = []
        for x in b.xs():
            bt, t = max(ysplit, b.bottom(x)), b.top(x)
            if t - bt > 1:
                secs.append((x, bt, t, b.half(x), b.half(x) - 2, 0.25))
        shell(m, "Top Section", secs, color=b.s.top, paint=True, part="Top Section", roof=True)
        x0, x1 = b.flat_range(ysplit, ysplit + 2)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Top Seal", "Box", ((x0 + x1) / 2, ysplit + 1, sz * (b.hw + 0.3)), (x1 - x0, 3, 1.2), BLACK,
                  region=BODY, part="Top Section")
        m.add("Lift Crank", "Box", (b.xf + 1.5, ysplit - 20, 30), (3, 4, 6), CHROME, region=BODY, part="Lift System")
        m.add("Lift Crank Plate", "Box", (b.xf + 0.6, ysplit - 20, 30), (1, 12, 12), ALU, region=BODY,
              part="Lift System")

    s = Spec("1974 Hi-Lo Telescoping Trailer", era="70s", L=330, W=124, H=190, floor=30, tongue=60, fr=26, fb=120,
             rr=18, rb=128, br_f=10, br_r=8, paint=OFFWHITE, top=OFFWHITE, top_paint=True, belt=0.42,
             belt_trim=False, front_window="wide", fw_y=(0.62, 0.80), left_windows=[(0.22, 36), (0.62, 40)],
             right_windows=[(0.30, 36)], win_y=(0.60, 0.82), door_at=0.66, door_w=30, awning=110, axles=2, td=36,
             ax_at=0.45, stripes=[(96, 100, (0.45, 0.26, 0.12), False), (102, 105, (0.90, 0.50, 0.12), False),
                                  (40, 43, (0.45, 0.26, 0.12), False)],
             layout=[("bed", 0.30), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.24), ("dinette", 0.32)])
    return build(s, top_fn=top)


def scamp_1985():
    """1985 Scamp 13: the fiberglass egg: rounded every way, a bump on the nose, an eyebrow over the small front
    window, two blue belt stripes, white."""
    def after(m, b, nm, ins):
        x = b.xf - 26
        y = b.top(x)
        m.add("Nose Bump", "Ball", (x, y - 4, 0), (40, 14, 60), OFFWHITE, paint=True, region=BODY, part="Nose Cap",
              smooth=True)
        yw = b.yb + 0.66 * (b.yt - b.yb) + 6
        m.add("Eyebrow", "Box", (b.surf_x(yw, 1) + 1.4, yw, 0), (2, 3, 54), (0.18, 0.36, 0.62), region=BODY,
              part="Front Window", rot=(0, 0, b.normal_deg(yw, 1)))
    s = Spec("1985 Scamp 13", era="80s", L=212, W=118, H=152, floor=30, tongue=56, fr=84, fb=18, rr=70, rb=18,
             br_f=20, br_r=18, plan_r=70, plan_k=0.30, round_lo=0.50, round_up=0.62, tumble=10, paint=OFFWHITE,
             top=OFFWHITE, top_paint=True, belt=0.34, belt_trim=False, front_window="wide", fw_y=(0.52, 0.66),
             left_windows=[(0.30, 26), (0.60, 22)], right_windows=[(0.28, 24)], win_y=(0.50, 0.70), door_at=0.56,
             door_w=28, awning=0, td=36, ax_at=0.48,
             stripes=[(38, 41, (0.18, 0.36, 0.62), False), (44, 46, (0.18, 0.36, 0.62), False)],
             layout=[("dinette", 0.44), ("galley_L|aisle_R", 0.26), ("bed", 0.30)])
    return build(s, after=after)


def prowler_1984():
    """1984 Fleetwood Prowler: the boxy family travel trailer: white aluminum siding with brown, orange and tan
    stripes, a stone guard under the front window, tandem axles, a roof A/C, a ladder and wood-panel inside."""
    s = Spec("1984 Fleetwood Prowler", era="80s", L=380, W=124, H=176, floor=32, tongue=60, fr=34, fb=84, rr=10,
             rb=126, br_f=12, br_r=6, round_lo=0.06, round_up=0.10, tumble=1, paint=OFFWHITE, top=OFFWHITE,
             top_paint=True, belt=0.40, belt_trim=False, front_window="wide", fw_y=(0.50, 0.70), stone_guard=True,
             left_windows=[(0.18, 36), (0.48, 40), (0.80, 32)], right_windows=[(0.22, 30), (0.86, 30)],
             win_y=(0.52, 0.76), door_at=0.62, door_w=32, awning=150, ac=True, ladder=True, axles=2, td=38,
             ax_at=0.44, fender="black",
             stripes=[(50, 55, (0.42, 0.25, 0.12), False), (57, 60, (0.88, 0.46, 0.12), False),
                      (62, 64, (0.80, 0.66, 0.40), False)],
             layout=[("bed", 0.26), ("bath_R|wardrobe_L", 0.14), ("galley_L|aisle_R", 0.28), ("dinette", 0.32)])
    return build(s)


def jayflight_2006():
    """2006 Jayco Jay Flight 26BH: the modern bunkhouse: 8 ft wide, a molded front cap, a road-side slide-out,
    blue and silver swoosh decals, electric awning, roof A/C, bunks in the back."""
    s = Spec("2006 Jayco Jay Flight 26BH", era="00s", L=440, W=150, H=204, floor=36, tongue=64, fr=44, fb=110, rr=8,
             rb=156, br_f=14, br_r=6, round_lo=0.06, round_up=0.12, tumble=1, paint=OFFWHITE, top=OFFWHITE,
             top_paint=True, belt=0.40, belt_trim=False, nose_cap=True, front_window="wide", fw_y=(0.56, 0.70),
             left_windows=[(0.14, 30), (0.84, 34)], right_windows=[(0.18, 30), (0.42, 36), (0.82, 40)],
             win_y=(0.54, 0.76), door_at=0.64, door_w=32, awning=180, modern=True, ac=True, ladder=True,
             slide_out=(0.44, 100, 14), swoosh=((0.14, 0.24, 0.46), (0.60, 0.63, 0.66)), axles=2, td=44, tyre_w=14,
             ax_at=0.44, fender="black", hubcaps=False, hub=(0.78, 0.79, 0.80), spare="rear", propane=2,
             layout=[("bunks", 0.18), ("bath_R|wardrobe_L", 0.14), ("galley_R|sofa_L", 0.28), ("dinette", 0.16),
                     ("bed", 0.24)])
    return build(s)


def safari_2004():
    """2004 Airstream Safari 23: modern polished aluminum: longer, tandem axles, a wrap-around front window band,
    LED lights, roof A/C, electric awning, modern gray inside."""
    s = Spec("2004 Airstream Safari 23", era="00s", L=370, W=132, H=176, floor=32, tongue=60, fr=104, fb=10,
             rr=104, rb=10, br_f=16, br_r=16, plan_r=90, plan_k=0.30, round_lo=0.40, round_up=0.56, tumble=9,
             polished=True, paint=(0.20, 0.22, 0.26), belt=0.30, seams=10, front_window="wrap", fw_y=(0.36, 0.56),
             left_windows=[(0.30, 34), (0.66, 40)], right_windows=[(0.24, 30), (0.80, 30)], win_y=(0.48, 0.72),
             door_at=0.54, door_w=30, awning=150, modern=True, ac=True, axles=2, td=42, ax_at=0.46,
             hubcaps=False, hub=(0.80, 0.81, 0.84), propane=2,
             layout=[("bed", 0.28), ("bath_L|wardrobe_R", 0.14), ("galley_L|aisle_R", 0.26), ("dinette", 0.32)])
    return build(s)


def rpod_2014():
    """2014 Forest River R-Pod: the small rounded pod: a big curved nose with a tall front window, a square back,
    green swoosh decals, roof A/C, modern dark inside."""
    s = Spec("2014 Forest River R-Pod", era="10s", L=270, W=124, H=184, floor=38, tongue=58, fr=120, fb=34, rr=24,
             rb=118, br_f=22, br_r=8, plan_r=40, plan_k=0.18, round_lo=0.25, round_up=0.45, tumble=6,
             paint=OFFWHITE, top=OFFWHITE, top_paint=True, belt=0.40, belt_trim=False, front_window="wide",
             fw_y=(0.44, 0.78), left_windows=[(0.36, 30)], right_windows=[(0.24, 26)], win_y=(0.52, 0.74),
             door_at=0.54, door_w=30, awning=110, modern=True, ac=True,
             swoosh=((0.16, 0.50, 0.26), (0.20, 0.22, 0.24)), td=40, ax_at=0.46, fender="black", hubcaps=False,
             hub=(0.78, 0.79, 0.80), layout=[("dinette", 0.30), ("bath_R|galley_L", 0.30), ("bed", 0.40)])
    return build(s)


def offroad_teardrop_2016():
    """2016 off-road teardrop: angular and black, lifted on big all-terrain tires under flares, a roof rack, a light
    bar, a tongue box and jerry cans, the galley under the rear hatch."""
    s = Spec("2016 Off-road Teardrop", era="10s", L=210, W=100, H=160, floor=50, tongue=74, fr=56, fb=40, rr=72,
             rb=18, f_line=True, r_line=True, br_f=4, br_r=4, round_lo=0.04, round_up=0.06, tumble=0,
             paint=(0.16, 0.17, 0.18), top=(0.16, 0.17, 0.18), top_paint=True, belt=0.30, belt_trim=False,
             front_window="wide", fw_y=(0.56, 0.70), rear_window=False, left_windows=[(0.70, 22)],
             right_windows=[], door_at=0.46, door_w=34, awning=0, modern=True, roof_vent=True, roof_rack=True,
             light_bar=True, galley_hatch=True, wheels_out=True, td=58, tyre_w=18, fender="flare", hubcaps=False,
             hub=(0.12, 0.12, 0.13), jerry_cans=True, tongue_box=True, ax_at=0.50, marker_y=74,
             stripes=[(10, 12, (0.85, 0.45, 0.10), False)], layout=[("aisle", 1)])
    return build(s, after=_galley_hatch_inside)


def truck_camper_1979():
    """1979 slide-in truck camper: rides in a pickup bed, so it stands on four corner jacks off the truck; the bed
    part is narrow, the top overhangs the truck's sides and runs out over the cab as a bunk; door in the back."""
    yb_rel = 58
    narrow, wing = 48, 46

    def top(m, b, nm):
        s = b.s
        lo, up = [], []
        for x in b.xs():
            bt, t = b.bottom(x), b.top(x)
            yw = b.yb + wing
            if x < b.xf - s.nose[0] - 1 and yw - bt > 1:
                lo.append((x, bt, yw + 2, narrow, narrow, 0.10))
            ub = max(bt, yw)
            if t - ub > 1:
                up.append((x, ub, t, b.half(x), b.half(x) - 2, 0.22))
        shell(m, "Lower Shell", lo, paint=True, color=s.paint, part="Shell")
        shell(m, "Upper Shell", up, paint=True, color=s.top, part="Shell", roof=True)
        x0, x1 = b.flat_range(b.yb + wing + 2, b.yb + wing + 4)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Wing Trim", "Box", ((x0 + x1) / 2, b.yb + wing + 1, sz * (b.hw + 0.3)),
                  (x1 - x0, 2.5, 1.2), ALU, region=BODY, part="Trim")

    def inside(m, b, nm, ins):
        nl, nh = b.s.nose
        ins.bed_raised(b.xf - nl - 20, b.xf - 6, b.yb + nh + 4)
        ins.add("Bunk Floor", "Box", b.xf - nl - 20, b.xf - 6, b.yb + nh, b.yb + nh + 1, -ins.zw, ins.zw,
                ins.pal["wood"], "Floor")

    s = Spec("1979 Slide-in Truck Camper", era="70s", L=300, W=150, H=yb_rel + 150, floor=yb_rel, tongue=0, fr=24,
             fb=124, rr=10, rb=134, br_f=24, br_r=6, nose=(86, 62), round_lo=0.10, round_up=0.20, tumble=2,
             narrow=narrow, narrow_h=wing, paint=OFFWHITE, top=OFFWHITE, top_paint=True, belt=0.30,
             belt_trim=False, front_window="wide", fw_y=(0.66, 0.84), left_windows=[(0.30, 34)],
             right_windows=[(0.36, 30)], win_y=(0.52, 0.76), rear_window=False, door_rear=True, door_w=30,
             door_h=118, awning=0, hitch="none", ladder=False, marker_y=140,
             stripes=[(56, 61, (0.85, 0.45, 0.12), False), (63, 66, (0.45, 0.24, 0.12), False)],
             layout=[("galley_L|dinette_R", 0.70), ("aisle", 0.30)], inside_x=())
    return build(s, top_fn=top, after=inside)


def toy_hauler_2007():
    """2007 toy hauler: a garage on wheels: the back wall is a ramp door that folds down, a rubber-floored garage
    with fold-up couches and tie-downs, a fuel station, red and black graphics, the living area up front."""
    def after(m, b, nm, ins):
        x = b.at(0.20)
        m.add("Fuel Door", "Box", (x, b.yb + 24, b.hw + 0.4), (14, 14, 1), (0.25, 0.25, 0.27), region=ENGINE,
              part="Fuel Station")
        m.add("Fuel Tank", "Box", (x, b.yb - 10, 30), (40, 14, 30), BLACK, region=ENGINE, part="Fuel Station", edge=2,
              steps=1)
        m.add("Generator Door", "Box", (b.at(0.80), b.yb + 22, b.hw + 0.4), (34, 22, 1), (0.85, 0.85, 0.82),
              region=ENGINE, part="Fuel Station", finish=GRILLE)
    s = Spec("2007 Toy Hauler 26", era="00s", L=430, W=150, H=206, floor=34, tongue=64, fr=46, fb=110, rr=6, rb=164,
             br_f=14, br_r=4, round_lo=0.06, round_up=0.12, tumble=1, paint=OFFWHITE, top=OFFWHITE,
             top_paint=True, belt=0.40, belt_trim=False, nose_cap=True, front_window="wide", fw_y=(0.58, 0.70),
             left_windows=[(0.80, 30)], right_windows=[(0.40, 30), (0.84, 36)], win_y=(0.56, 0.76),
             rear_window=False, door_at=0.64, door_w=32, awning=150, modern=True, ac=True, ramp_door=True,
             swoosh=((0.70, 0.12, 0.10), (0.16, 0.16, 0.18)), axles=2, td=46, tyre_w=15, ax_at=0.40,
             fender="black", hubcaps=False, hub=(0.20, 0.20, 0.22), propane=2,
             layout=[("garage", 0.42), ("bath_R|galley_L", 0.20), ("dinette", 0.16), ("bed", 0.22)])
    return build(s, after=after)


def fifth_wheel_1996():
    """1996 short fifth-wheel: the raised gooseneck front rides over a pickup bed on a pin box; it stands on its
    landing jacks; teal and mauve 1990s stripes, tandem axles, bedroom up in the nose."""
    def inside(m, b, nm, ins):
        nl, nh = b.s.nose
        ins.bed_raised(b.xf - nl - 4, b.xf - 8, b.yb + nh + 4)
        ins.add("Nose Floor", "Box", b.xf - nl - 4, b.xf - 8, b.yb + nh, b.yb + nh + 1, -ins.zw, ins.zw,
                ins.pal["floor"], "Floor")
        ins.add("Bedroom Step", "Box", b.xf - nl - 22, b.xf - nl - 2, ins.yf, ins.yf + 28, -ins.zw, ins.zw * 0.2,
                ins.pal["wood"], "Cabinets")
    s = Spec("1996 Short Fifth-Wheel 24", era="90s", L=470, W=150, H=210, floor=40, tongue=0, fr=36, fb=128,
             rr=8, rb=162, br_f=18, br_r=6, nose=(116, 54), round_lo=0.06, round_up=0.12, tumble=1,
             paint=OFFWHITE, top=OFFWHITE, top_paint=True, belt=0.40, belt_trim=False, front_window="wide",
             fw_y=(0.70, 0.84), left_windows=[(0.16, 36), (0.50, 40)], right_windows=[(0.22, 34), (0.62, 30)],
             win_y=(0.50, 0.74), door_at=0.66, door_w=32, awning=170, ac=True, ladder=True, hitch="fifth",
             axles=2, td=42, ax_at=0.30, fender="black", propane=2,
             stripes=[(46, 51, (0.16, 0.52, 0.52), False), (53, 55, (0.62, 0.36, 0.48), False),
                      (120, 123, (0.16, 0.52, 0.52), False)],
             layout=[("sofa_L|dinette_R", 0.38), ("galley_L|aisle_R", 0.32), ("bath_L|wardrobe_R", 0.30)])
    return build(s, after=inside)


def clipper_1936():
    """1936 Airstream Clipper (rare): the first riveted aluminum travel trailer, an aircraft-style shell with a long
    tapered tail that runs lower than the Bambi's, a split front window pair, small high side windows, lots of panel
    seams, no belt band color, a door near the back, a 1930s birch and mohair inside. No awning (it had none)."""
    s = Spec("1936 Airstream Clipper", era="40s", L=330, W=118, H=162, floor=30, tongue=58, fr=104, fb=6, rr=150, rb=4,
             br_f=14, br_r=10, plan_r=96, plan_k=0.40, round_lo=0.44, round_up=0.62, tumble=11, polished=True,
             paint=(0.30, 0.30, 0.32), belt=0.30, belt_trim=True, seams=12, front_window="pair", fw_y=(0.44, 0.62),
             left_windows=[(0.40, 22), (0.62, 22), (0.80, 20)], right_windows=[(0.48, 22), (0.74, 20)],
             win_y=(0.54, 0.74), rear_window=False, door_at=0.24, door_w=28, awning=0, td=34, ax_at=0.50,
             fender="alu", layout=[("bed", 0.30), ("galley_L|aisle_R", 0.26), ("dinette", 0.44)])
    return build(s)


CAMPER_BUILDERS = [
    ("teardrop_1947", teardrop_1947),
    ("serro_scotty", scotty_1962),
    ("airstream_bambi", bambi_1963),
    ("spartan_manor", spartan_manor_1952),
    ("holiday_house", holiday_house_1963),
    ("apache_eagle", apache_1968),
    ("coleman_popup", coleman_1985),
    ("aframe_camper", aframe_1998),
    ("hilo_trailer", hilo_1974),
    ("scamp_13", scamp_1985),
    ("fleetwood_prowler", prowler_1984),
    ("jayco_jay_flight", jayflight_2006),
    ("airstream_safari", safari_2004),
    ("forest_river_rpod", rpod_2014),
    ("offroad_teardrop", offroad_teardrop_2016),
    ("truck_camper", truck_camper_1979),
    ("toy_hauler", toy_hauler_2007),
    ("fifth_wheel", fifth_wheel_1996),
    ("airstream_clipper_1936", clipper_1936),  # rare (secret)
]
