"""Builders for the off-road line-up: utility and sport quads (atv), side-by-sides (sxs), go-karts (kart),
minibikes (minibike) and dune buggies (buggy). Each takes a spec dict (real sizes, 64 units per meter) and returns
a KindModel with its stock parts, upgrades and rules. The line-up files (offroad_batch*.py) call these with each real
vehicle's numbers and add what makes it itself."""
import math

from offroadkit import *  # noqa: F401,F403
from offroadkit import KindModel, wheel4, coilover, rack, lamp, grips_and_levers, small_engine, add_rules, tally, \
    wheel_deps, mirror_z, LAMP, ORANGE, YELLOW_SPRING, RED_SPRING, CORNERS  # noqa: F401
from bikekit import engine_single4t, engine_single2t, engine_vtwin, finned_cylinder, fix, ALLOY, SILVER, TIRE  # noqa: F401
from parts import G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, LIGHT, GLASSF, GRILLE, TREAD, ENGINE, BODY, GEAR, \
    FRAME  # noqa: F401

PLASTIC_BLACK = (0.16, 0.16, 0.17)


def spec(defaults, **kw):
    s = dict(defaults)
    s.update(kw)
    return s


# ==================================================================================================================
# Quads

ATV = dict(
    wb=80.0, R=19.5, Rr=None, wf=12.0, wr=15.0, tf=29.0, tr=28.5, rim=10.0, rim_style="steel", rim_color=SILVER,
    seat_y=55.0, bar_y=72.0, bar_w=31.0, style="utility", engine="single4t", liquid=False, drive="4x4", rear="swingarm",
    racks=True, lights="fender", spring=RED_SPRING, frame_color=BLACK, tank_cover=True, scale=1.0, kick=False,
    bumper="tube", plastics=None, two_stroke_twin=False, fender_flare=1.0,
    body="round", nose="hood", rack_style="tube", seat_color=(0.17, 0.17, 0.18),
)

# Fender shapes: corner roundness, crown lift, width, front tip lift / reach, flat top (0..1), depth of the lower edge
BODIES = dict(
    round=dict(r=0.7, crown=0.0, wide=1.0, tip=0.0, reach=0.0, flat=0.0, drop=0.0),
    square=dict(r=0.12, crown=1.0, wide=1.05, tip=0.0, reach=2.0, flat=1.0, drop=3.0),
    sharp=dict(r=0.3, crown=2.0, wide=1.08, tip=4.0, reach=3.0, flat=0.4, drop=1.0),
    muscle=dict(r=0.5, crown=3.5, wide=1.2, tip=1.5, reach=1.0, flat=0.5, drop=4.0),
    sport=dict(r=0.85, crown=-1.0, wide=0.95, tip=2.0, reach=4.0, flat=0.0, drop=-2.0),
    race=dict(r=0.45, crown=0.0, wide=0.9, tip=8.0, reach=6.0, flat=0.0, drop=-3.0),
    kid=dict(r=0.95, crown=-1.0, wide=1.0, tip=0.0, reach=0.0, flat=0.0, drop=0.0),
)


def _fender(secs, s, k, front):
    """Reshape a fender's sections (front first) for the quad's body style."""
    b = BODIES[s["body"]]
    out = []
    n = len(secs)
    top = max(q[2] for q in secs)
    for i, (x, y0, y1, w0, w1, _) in enumerate(secs):
        mid = 0 < i < n - 1
        if mid:
            y1 = y1 + (top - y1) * b["flat"] + b["crown"] * k
            y0 = y0 - b["drop"] * k * 0.5
        elif i == 0:
            x = x + (b["reach"] * k if front else b["reach"] * 0.5 * k)
            y1 = y1 + (b["tip"] if front else b["tip"] * 0.4) * k + b["flat"] * 4 * k
            y0 = y0 + (b["tip"] if front else b["tip"] * 0.4) * k * 0.8
        else:
            y1 = y1 + b["flat"] * 4 * k
        out.append((x, y0, y1, w0 * b["wide"], w1 * b["wide"], b["r"]))
    return out


def _atv_frame(m, s):
    k = s["scale"]
    c = s["frame_color"]
    xf, xr = s["axf"], s["axr"]
    first = len(m.pieces)
    for sgn in (1, -1):
        z = sgn * 9 * k
        m.tube(f"{'LR'[sgn < 0]} Lower Rail", [(xf + 14 * k, G + 16 * k, z * 0.8), (xf - 4 * k, G + 13 * k, z), (xr + 16 * k, G + 13 * k, z),
                                             (xr - 2 * k, G + 26 * k, z), (xr - 14 * k, G + 38 * k, z * 1.1)], 3.2 * k, c, region=GEAR)
        m.tube(f"{'LR'[sgn < 0]} Upper Rail", [(xf + 12 * k, G + 34 * k, z * 0.8), (xf - 14 * k, G + 52 * k, z * 0.9), (-8 * k, G + 44 * k, z * 1.05),
                                             (xr - 14 * k, G + 41 * k, z * 1.1)], 3.0 * k, c, region=GEAR)
        m.tube(f"{'LR'[sgn < 0]} Front Post", [(xf + 14 * k, G + 16 * k, z * 0.8), (xf + 12 * k, G + 34 * k, z * 0.8)], 2.8 * k, c, region=GEAR)
        m.tube(f"{'LR'[sgn < 0]} Seat Post", [(xr + 16 * k, G + 13 * k, z), (-8 * k, G + 44 * k, z * 1.05)], 2.6 * k, c, region=GEAR)
    for nm, x, y in (("Front Cross", xf + 13 * k, G + 25 * k), ("Rear Cross", xr - 13 * k, G + 39 * k), ("Middle Cross", -8 * k, G + 44 * k)):
        m.tube(nm, [(x, y, 9 * k), (x, y, -9 * k)], 2.6 * k, c, region=GEAR)
    m.rnd("Steering Head Tube", (xf - 16 * k, G + 46 * k, 0), 4 * k, 12 * k, c, region=GEAR, rot=(0, 0, -18))
    names = [p["name"] for p in m.pieces[first:]]
    fix(m, names)


def _atv_hood(m, s, k, xf, R, tf, top_f, kw):
    """The hood between the front fenders: rounded (hood), a square grille front (grille), a raised headlight pod
    (pod) or a long low sport beak (beak)."""
    r = BODIES[s["body"]]["r"]
    nose = s["nose"]
    if nose == "grille":  # Polaris: a tall square front with a black grille and the lamps set in it
        m.shell("Hood Shell", (0, 0, 0), [(xf + R + 13 * k, top_f - 17 * k, top_f - 2 * k, 14 * k, 14 * k, 0.15),
                                          (xf + R * 0.5, top_f - 6 * k, top_f + 3 * k, tf - 2 * k, tf - 3 * k, 0.15),
                                          (xf - R * 0.5, top_f - 5 * k, top_f + 4 * k, tf - 3 * k, tf - 4 * k, 0.15),
                                          (xf - R - 2 * k, top_f - 8 * k, top_f + 4.5 * k, 12 * k, 10 * k, 0.2)], part="Front Fenders", **kw)
        m.box("Nose Grille", (xf + R + 13.8 * k, top_f - 9 * k, 0), (1.0 * k, 9 * k, 14 * k), (0.10, 0.10, 0.11), region=BODY, finish=GRILLE,
              part="Front Fenders")
        for sgn in (1, -1):
            m.box(f"{'LR'[sgn < 0]} Grille Bar", (xf + R + 14.2 * k, top_f - 9 * k, sgn * 4.6 * k), (0.8 * k, 9.4 * k, 1.2 * k), PLASTIC_BLACK,
                  region=BODY, part="Front Fenders")
    elif nose == "pod":  # Grizzly: crisp hood with a raised pod for two big round lamps
        m.shell("Hood Shell", (0, 0, 0), [(xf + R + 12 * k, top_f - 14 * k, top_f - 6 * k, 12 * k, 11 * k, r),
                                          (xf + R * 0.4, top_f - 6 * k, top_f + 3 * k, tf - 3 * k, tf - 5 * k, r),
                                          (xf - R * 0.5, top_f - 5 * k, top_f + 4 * k, tf - 4 * k, tf - 6 * k, r),
                                          (xf - R - 2 * k, top_f - 8 * k, top_f + 5 * k, 12 * k, 10 * k, r)], part="Front Fenders", **kw)
        m.shell("Headlight Pod Shell", (0, 0, 0), [(xf + R + 6 * k, top_f - 2 * k, top_f + 3 * k, 12 * k, 11 * k, 0.35),
                                                   (xf + R * 0.2, top_f + 1 * k, top_f + 7 * k, 13 * k, 11 * k, 0.35),
                                                   (xf - R * 0.4, top_f + 2 * k, top_f + 5 * k, 10 * k, 8 * k, 0.4)], part="Front Fenders", **kw)
    elif nose == "beak":  # sport: a long low pointed nose
        m.shell("Hood Shell", (0, 0, 0), [(xf + R + 17 * k, top_f - 13 * k, top_f - 10 * k, 5 * k, 4 * k, 0.9),
                                          (xf + R + 6 * k, top_f - 9 * k, top_f - 3 * k, 11 * k, 9 * k, 0.9),
                                          (xf + R * 0.2, top_f - 5 * k, top_f + 1 * k, tf - 6 * k, tf - 8 * k, 0.9),
                                          (xf - R - 2 * k, top_f - 8 * k, top_f + 3 * k, 11 * k, 9 * k, 0.9)], part="Front Fenders", **kw)
    else:
        m.shell("Hood Shell", (0, 0, 0), [(xf + R + 12 * k, top_f - 14 * k, top_f - 8 * k, 12 * k, 10 * k, max(r, 0.3)),
                                          (xf + R * 0.4, top_f - 6 * k, top_f + 2 * k, tf - 3 * k, tf - 5 * k, max(r, 0.3)),
                                          (xf - R * 0.5, top_f - 5 * k, top_f + 3 * k, tf - 4 * k, tf - 6 * k, max(r, 0.3)),
                                          (xf - R - 2 * k, top_f - 8 * k, top_f + 4 * k, 12 * k, 10 * k, max(r, 0.3))], part="Front Fenders", **kw)


def _atv_body(m, s):
    """Front fenders with the hood between them, rear fenders with the deck, footwells, tank cover and seat."""
    k = s["scale"]
    xf, xr, R = s["axf"], s["axr"], s["R"]
    tf, tr = s["tf"], s["tr"]
    top_f = G + 2 * R + 6 * k  # fender crown just over the tire
    fl = s["fender_flare"]
    pl = s["plastics"]  # plastic color (None: paint)
    kw = dict(paint=pl is None, color=pl or (0.7, 0.7, 0.7), region=BODY, smooth=True)
    # front fenders: a shell over each front wheel, joined by the hood
    for sgn, side in ((1, "Left"), (-1, "Right")):
        z = sgn * (tf + 1 * k)
        hw = (s["wf"] / 2 + 3.5 * k) * fl
        secs = [(xf + R + 9 * k, top_f - 16 * k, top_f - 12 * k, hw * 0.9, hw * 0.85, 0.7), (xf + R * 0.7, top_f - 5 * k, top_f - 1.5 * k, hw, hw * 0.95, 0.7),
                (xf, top_f - 2 * k, top_f + 1 * k, hw, hw, 0.7), (xf - R * 0.7, top_f - 6 * k, top_f - 2.5 * k, hw, hw * 0.95, 0.7),
                (xf - R - 6 * k, top_f - 16 * k, top_f - 12 * k, hw * 0.95, hw * 0.9, 0.7)]
        m.shell(f"{side} Front Fender Shell", (0, 0, z), _fender(secs, s, k, True), part="Front Fenders", **kw)
        m.shell(f"{side} Front Fender Skirt", (0, 0, z + sgn * hw * 0.92),
                [(xf + R * 0.6, top_f - 10 * k, top_f - 3 * k, 0.7, 0.7, 0.5), (xf, top_f - 7 * k, top_f, 0.7, 0.7, 0.5),
                 (xf - R * 0.6, top_f - 10 * k, top_f - 3.5 * k, 0.7, 0.7, 0.5)], part="Front Fenders", **kw)
        # rear fenders
        z = sgn * (tr + 1 * k)
        hw = (s["wr"] / 2 + 3.5 * k) * fl
        secs = [(xr + R + 10 * k, top_f - 12 * k, top_f - 9 * k, hw * 0.95, hw * 0.9, 0.7), (xr + R * 0.6, top_f - 3 * k, top_f, hw, hw, 0.7),
                (xr, top_f - 1 * k, top_f + 2 * k, hw, hw, 0.7), (xr - R * 0.7, top_f - 4 * k, top_f - 1 * k, hw, hw * 0.95, 0.7),
                (xr - R - 7 * k, top_f - 13 * k, top_f - 9 * k, hw * 0.9, hw * 0.85, 0.7)]
        m.shell(f"{side} Rear Fender Shell", (0, 0, z), _fender(secs, s, k, False), part="Rear Fenders", **kw)
        m.shell(f"{side} Rear Fender Skirt", (0, 0, z + sgn * hw * 0.92),
                [(xr + R * 0.6, top_f - 9 * k, top_f - 2 * k, 0.7, 0.7, 0.5), (xr, top_f - 6 * k, top_f + 1 * k, 0.7, 0.7, 0.5),
                 (xr - R * 0.6, top_f - 9 * k, top_f - 3 * k, 0.7, 0.7, 0.5)], part="Rear Fenders", **kw)
        # footwell: tread plate floor with a raised outer lip, from fender to fender
        fz = sgn * (tf - 4 * k)
        m.box(f"{side} Footwell Floor", (( xf - R - 6 * k + xr + R + 10 * k) / 2, G + 20 * k, fz),
              ((xf - R - 6 * k) - (xr + R + 10 * k), 1.6 * k, 15 * k), PLASTIC_BLACK, region=BODY, finish=GRILLE, part=f"{side} Footwell")
        m.box(f"{side} Footwell Lip", (((xf - R - 6 * k) + (xr + R + 10 * k)) / 2, G + 22.5 * k, sgn * (tf + 3.6 * k)),
              ((xf - R - 6 * k) - (xr + R + 10 * k), 5 * k, 1.6 * k), PLASTIC_BLACK, region=BODY, part=f"{side} Footwell")
        m.box(f"{side} Footwell Toe", (xf - R - 5 * k, G + 26 * k, fz), (2 * k, 12 * k, 15 * k), PLASTIC_BLACK, region=BODY,
              rot=(0, 0, -25), part=f"{side} Footwell")
        m.box(f"{side} Footwell Heel", (xr + R + 9 * k, G + 26 * k, fz), (2 * k, 12 * k, 15 * k), PLASTIC_BLACK, region=BODY,
              rot=(0, 0, 25), part=f"{side} Footwell")
        # side panel between seat and footwell
        m.box(f"{side} Side Panel", (-4 * k, G + 33 * k, sgn * 13 * k), (34 * k, 16 * k, 1.6 * k), part="Rear Fenders", edge=0.6, **kw)
    # hood between the front fenders, sloping down to the nose
    _atv_hood(m, s, k, xf, R, tf, top_f, kw)
    # rear deck between the rear fenders
    m.shell("Rear Deck Shell", (0, 0, 0), [(xr + R + 6 * k, top_f - 6 * k, top_f - 1 * k, 12 * k, 11 * k, 0.8),
                                           (xr, top_f - 3 * k, top_f + 1.5 * k, tr - 4 * k, tr - 5 * k, 0.8),
                                           (xr - R - 6 * k, top_f - 10 * k, top_f - 5 * k, tr - 8 * k, tr - 9 * k, 0.8)], part="Rear Fenders", **kw)
    # tank cover and seat
    sy = G + s["seat_y"] * k
    if s["tank_cover"]:
        m.shell("Tank Cover Shell", (0, 0, 0), [(xf - R - 3 * k, top_f - 2 * k, top_f + 7 * k, 10 * k, 8 * k, 0.9),
                                                (xf - R - 14 * k, top_f - 2 * k, sy + 3 * k, 11 * k, 9 * k, 0.9),
                                                (xf - R - 24 * k, top_f - 4 * k, sy + 1 * k, 11 * k, 9 * k, 0.9)], part="Tank Cover", **kw)
        m.rnd("Fuel Cap", (xf - R - 12 * k, sy + 3.6 * k, 0), 5 * k, 1.4 * k, BLACK, region=BODY, part="Tank Cover")
    m.box("Fuel Tank Body", (xf - R - 14 * k, top_f - 2 * k, 0), (18 * k, 9 * k, 18 * k), (0.85, 0.85, 0.80), region=ENGINE, edge=2.5,
          part="Fuel Tank")
    sx0, sx1 = xf - R - 24 * k, xr + R * 0.2
    m.shell("Seat Cushion", (0, 0, 0), [(sx0, sy - 6 * k, sy + 1 * k, 9 * k, 7.5 * k, 1.0), (sx0 - 8 * k, sy - 6 * k, sy + 1.8 * k, 10.5 * k, 9 * k, 1.0),
                                        ((sx0 + sx1) / 2, sy - 6 * k, sy + 1.5 * k, 11 * k, 9.5 * k, 1.0),
                                        (sx1 + 4 * k, sy - 6 * k, sy + 1.2 * k, 11 * k, 9.5 * k, 1.0), (sx1, sy - 6 * k, sy - 1 * k, 9 * k, 8 * k, 1.0)],
            color=s["seat_color"], region=BODY, part="Seat", smooth=True)
    m.box("Seat Pan", ((sx0 + sx1) / 2, sy - 6.5 * k, 0), (sx0 - sx1 + 2 * k, 1.4 * k, 20 * k), DARK, region=BODY, part="Seat")
    return top_f


def _atv_running_gear(m, s, top_f):
    k = s["scale"]
    xf, xr, R, Rr = s["axf"], s["axr"], s["R"], s["Rr"] or s["R"]
    tf, tr = s["tf"], s["tr"]
    yf, yr = G + R, G + Rr
    for sgn, side in ((1, "Left"), (-1, "Right")):
        wheel4(m, f"{side} Front", xf, yf, sgn * tf, R, s["wf"], s["rim"] * k, rim=s["rim_color"], style=s["rim_style"], out=sgn,
               tread=s.get("tread", "knobby"))
        wheel4(m, f"{side} Rear", xr, yr, sgn * tr, Rr, s["wr"], s["rim"] * k, rim=s["rim_color"], style=s["rim_style"], out=sgn,
               tread=s.get("tread", "knobby"))
        # front double wishbones: from the frame to the knuckle
        kz = sgn * (tf - s["wf"] / 2 - 2.5 * k)
        fz = sgn * 8.5 * k
        a = f"{side} Front A-Arms"
        for lvl, dy in (("Lower", -4 * k), ("Upper", 5 * k)):
            for j, dx in enumerate((-5 * k, 5 * k)):
                m.tube(f"{side} {lvl} Arm {j + 1}", [(xf + dx, yf + dy - 1 * k, fz), (xf, yf + dy, kz)], 2.0 * k, s["frame_color"], part=a)
        m.box(f"{side} Front Knuckle", (xf, yf + 0.5 * k, kz + sgn * 0.5), (4 * k, 11 * k, 2.4 * k), SILVER, region=GEAR, part=a)
        coilover(m, f"{side} Front Shock", (xf - 1 * k, yf - 2.5 * k, sgn * (tf - s["wf"] / 2 - 6 * k)),
                 (xf - 4 * k, top_f - 6 * k, sgn * 12 * k), 3.2 * k, spring=s["spring"])
        if s["drive"] == "4x4":
            m.tube(f"{side} Front CV Shaft", [(xf, yf - 1 * k, sgn * 6 * k), (xf, yf, kz)], 1.6 * k, SILVER, part=f"{side} Front CV Axle")
            m.add(f"{side} Front CV Boot In", "Ball", (xf, yf - 0.8 * k, sgn * 8 * k), (3.6 * k, 3.6 * k, 4 * k), (0.14, 0.14, 0.15),
                  region=GEAR, smooth=True, finish=9, part=f"{side} Front CV Axle")
            m.add(f"{side} Front CV Boot Out", "Ball", (xf, yf, kz - sgn * 2.6 * k), (3.6 * k, 3.6 * k, 4 * k), (0.14, 0.14, 0.15),
                  region=GEAR, smooth=True, finish=9, part=f"{side} Front CV Axle")
        # brakes inside the front wheels
        m.add(f"{side} Front Brake Drum", "Round", (xf, yf, sgn * (tf - s["wf"] / 2 + 3 * k)), (s["rim"] * 1.3 * k, 3 * k, s["rim"] * 1.3 * k),
              DARK, region=GEAR, rot=(90, 0, 0), smooth=True, part="Front Brakes")
    # steering: stem from the bars down to the tie rods
    hx, hy = xf - 16 * k, G + 46 * k
    m.tube("Steering Stem Shaft", [(hx + 2 * k, G + s["bar_y"] * k - 6 * k, 0), (hx, hy, 0), (xf - 8 * k, yf + 2 * k, 0)], 2.4 * k, SILVER,
           part="Steering Stem")
    m.tube("Tie Rod Left", [(xf - 8 * k, yf + 2 * k, 0), (xf - 5 * k, yf + 2 * k, tf - s["wf"] / 2 - 3 * k)], 1.4 * k, SILVER, part="Tie Rods")
    m.tube("Tie Rod Right", [(xf - 8 * k, yf + 2 * k, 0), (xf - 5 * k, yf + 2 * k, -(tf - s["wf"] / 2 - 3 * k))], 1.4 * k, SILVER, part="Tie Rods")
    if s["drive"] == "4x4":
        m.add("Front Diff Case", "Ball", (xf, yf - 1 * k, 0), (10 * k, 9 * k, 10 * k), SILVER, region=GEAR, smooth=True, part="Front Differential")
        m.rnd("Front Diff Cover", (xf, yf - 1 * k, 4.8 * k), 6.5 * k, 1.2 * k, SILVER, axis="z", region=GEAR, part="Front Differential")
        m.tube("Front Prop Shaft", [(xf - 4 * k, yf - 1.5 * k, -1 * k), (-6 * k, G + 20 * k, -1 * k)], 2.2 * k, SILVER, part="Front Drive Shaft")
    # rear: solid axle in a swingarm (or independent arms)
    if s["rear"] == "swingarm":
        px = xr + R + 14 * k
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.tube(f"{side} Swingarm Beam", [(px, G + 21 * k, sgn * 8 * k), (xr + 4 * k, yr + 1 * k, sgn * 9 * k), (xr - 2 * k, yr, sgn * 9 * k)], 3.4 * k,
                   s["frame_color"], part="Swingarm")
        m.rnd("Swingarm Pivot", (px, G + 21 * k, 0), 3.4 * k, 18 * k, s["frame_color"], axis="z", region=GEAR, part="Swingarm")
        m.rnd("Rear Axle Tube", (xr, yr, 0), 3.4 * k, 2 * tr - s["wr"] + 2 * k, SILVER, axis="z", region=GEAR, part="Rear Axle")
        m.rnd("Rear Axle Carrier", (xr, yr, 0), 9 * k, 16 * k, DARK, axis="z", region=GEAR, part="Rear Axle")
        if s["drive"] == "chain":  # sport quads: chain from the engine to a sprocket on the axle (left side)
            m.rnd("Rear Sprocket", (xr, yr, 9.5 * k), 15 * k, 0.8, SILVER, axis="z", region=GEAR, part="Sprockets", finish=5)
            m.rnd("Front Sprocket", (-6 * k, G + 21 * k, 9.5 * k), 6 * k, 1.0, SILVER, axis="z", region=GEAR, part="Sprockets", finish=5)
            m.tube("Chain Loop", [(-6 * k, G + 24 * k, 10 * k), (xr, yr + 7.6 * k, 10 * k), (xr - 7.8 * k, yr, 10 * k), (xr, yr - 7.6 * k, 10 * k),
                                  (-6 * k, G + 18 * k, 10 * k), (-9 * k, G + 21 * k, 10 * k), (-6 * k, G + 24 * k, 10 * k)], 1.2 * k, DARK, part="Chain")
        else:
            m.add("Rear Final Drive", "Ball", (xr + 1 * k, yr, -5 * k), (11 * k, 11 * k, 7 * k), SILVER, region=GEAR, smooth=True,
                  part="Rear Differential")
        m.add("Rear Brake Drum", "Round", (xr, yr, 6 * k), (10 * k, 3 * k, 10 * k), DARK, region=GEAR, rot=(90, 0, 0), smooth=True,
              part="Rear Brakes")
        coilover(m, "Rear Shock", (xr + 8 * k, yr + 4 * k, 0), (xr + R + 4 * k, top_f - 4 * k, 0), 4 * k, spring=s["spring"])
        if s["drive"] != "chain":
            m.tube("Rear Prop Shaft", [(-6 * k, G + 20 * k, -5 * k), (xr + 3 * k, yr, -5 * k)], 2.4 * k, SILVER, part="Rear Drive Shaft")
    else:  # independent rear suspension (Sportsman, Brute Force)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            kz = sgn * (tr - s["wr"] / 2 - 2.5 * k)
            for lvl, dy in (("Lower", -4 * k), ("Upper", 5 * k)):
                for j, dx in enumerate((-5 * k, 5 * k)):
                    m.tube(f"{side} Rear {lvl} Arm {j + 1}", [(xr + dx, yr + dy - 1 * k, sgn * 8.5 * k), (xr, yr + dy, kz)], 2.0 * k,
                           s["frame_color"], part=f"{side} Rear A-Arms")
            m.box(f"{side} Rear Knuckle", (xr, yr + 0.5 * k, kz), (4 * k, 11 * k, 2.4 * k), SILVER, region=GEAR, part=f"{side} Rear A-Arms")
            coilover(m, f"{side} Rear Shock", (xr + 1 * k, yr - 2.5 * k, sgn * (tr - s["wr"] / 2 - 6 * k)),
                     (xr + 4 * k, top_f - 5 * k, sgn * 12 * k), 3.2 * k, spring=s["spring"])
            m.tube(f"{side} Rear CV Shaft", [(xr, yr - 1 * k, sgn * 6 * k), (xr, yr, kz)], 1.6 * k, SILVER, part=f"{side} Rear CV Axle")
            m.add(f"{side} Rear CV Boot", "Ball", (xr, yr, kz - sgn * 2.6 * k), (3.6 * k, 3.6 * k, 4 * k), (0.14, 0.14, 0.15), region=GEAR,
                  smooth=True, finish=9, part=f"{side} Rear CV Axle")
        m.add("Rear Diff Case", "Ball", (xr, yr - 1 * k, 0), (10 * k, 9 * k, 10 * k), SILVER, region=GEAR, smooth=True, part="Rear Differential")
        m.add("Rear Brake Disc", "Wheel", (xr + 6 * k, yr - 1 * k, 0), (9 * k, 9 * k, 0.8), CHROME, region=GEAR, rot=(0, 90, 0), part="Rear Brakes")
        m.tube("Rear Prop Shaft", [(-6 * k, G + 20 * k, -1 * k), (xr + 4 * k, yr - 1.5 * k, -1 * k)], 2.2 * k, SILVER, part="Rear Drive Shaft")
    m.box("Skid Plate Body", (0, G + 10 * k, 0), (46 * k, 1.4 * k, 20 * k), DARK, region=GEAR, finish=5, part="Skid Plate")


def _atv_controls(m, s, top_f):
    k = s["scale"]
    xf, R = s["axf"], s["R"]
    bx, by, bw = xf - 13 * k, G + s["bar_y"] * k, s["bar_w"] * k
    m.tube("Handlebar Bar", [(bx - 1 * k, by - 2 * k, bw), (bx + 1 * k, by, bw - 8 * k), (bx + 2 * k, by + 1 * k, 0), (bx + 1 * k, by, -bw + 8 * k),
                             (bx - 1 * k, by - 2 * k, -bw)], 2.4 * k, s.get("bar_color", BLACK), part="Handlebars")
    m.box("Handlebar Clamp", (bx + 2 * k, by - 1 * k, 0), (4 * k, 3 * k, 8 * k), DARK, region=BODY, part="Handlebars")
    grips_and_levers(m, "Handlebar Controls", bx - 1 * k, by - 2 * k, bw, part="Handlebars")
    m.box("Thumb Throttle", (bx + 1 * k, by - 1 * k, -bw + 9 * k), (3 * k, 2 * k, 2 * k), BLACK, region=BODY, part="Handlebars")
    m.box("Master Cylinder Body", (bx + 1.5 * k, by + 0.8 * k, -bw + 11 * k), (3 * k, 2.4 * k, 3.6 * k), DARK, region=BODY, part="Master Cylinder")
    # instrument pod / handlebar light
    if s["lights"] in ("fender", "both"):
        m.shell("Pod Shell", (bx + 3 * k, by - 1.5 * k, 0), [(-4 * k, -3 * k, 3 * k, 6 * k, 5 * k, 0.9), (3 * k, -3 * k, 2 * k, 6 * k, 5 * k, 0.9),
                                                             (6 * k, -2 * k, 0.5 * k, 4 * k, 3 * k, 0.9)], color=PLASTIC_BLACK if s["plastics"] is None else s["plastics"],
                region=BODY, part="Instrument Pod")
        m.box("Pod Display", (bx + 1 * k, by + 1.8 * k, 0), (4 * k, 0.6 * k, 6 * k), (0.92, 0.92, 0.88), region=BODY, finish=8, part="Instrument Pod")
    if s["lights"] in ("bar", "both"):
        lamp(m, "Handlebar Light", (bx + 9 * k, by - 2 * k, 0), 5 * k, part="Handlebar Light")
    if s["lights"] == "grille":  # square lamps either side of the grille
        for sgn in (1, -1):
            m.box(f"{'LR'[sgn < 0]} Headlight Bezel", (xf + R + 13.6 * k, top_f - 8 * k, sgn * 10.5 * k), (1.4 * k, 5 * k, 6 * k), BLACK,
                  region=BODY, part="Headlights")
            m.box(f"{'LR'[sgn < 0]} Headlight Lens", (xf + R + 14.4 * k, top_f - 8 * k, sgn * 10.5 * k), (0.6 * k, 4 * k, 5 * k), LAMP,
                  region=BODY, finish=LIGHT, part="Headlights")
    if s["lights"] == "pod":  # two big round lamps in the hood pod
        for sgn in (1, -1):
            lamp(m, f"{'LR'[sgn < 0]} Headlight", (xf + R + 6.5 * k, top_f + 1.8 * k, sgn * 6.5 * k), 4.2 * k, part="Headlights")
    if s["lights"] in ("fender", "both", "nose"):  # in the nose, just proud of the plastic
        for sgn in (1, -1):
            z = sgn * (9 * k if s["lights"] != "nose" else 6 * k)
            m.box(f"{'LR'[sgn < 0]} Headlight Bezel", (xf + R + 12.2 * k, top_f - 11 * k, z), (1.6 * k, 4.6 * k, 8.4 * k), BLACK, region=BODY,
                  rot=(0, 0, -20), part="Headlights")
            m.box(f"{'LR'[sgn < 0]} Headlight Lens", (xf + R + 13.0 * k, top_f - 11 * k + 0.3 * k, z), (0.6 * k, 3.6 * k, 7.2 * k), LAMP, region=BODY,
                  finish=LIGHT, rot=(0, 0, -20), part="Headlights")
    xr = s["axr"]
    m.box("Tail Light Lens", (xr - R - 6 * k, top_f - 7 * k, 0), (1 * k, 3 * k, 8 * k), (0.85, 0.08, 0.06), region=BODY, finish=LIGHT,
          rot=(0, 0, 20), part="Tail Light")
    m.box("Tail Light Base", (xr - R - 5.4 * k, top_f - 7 * k, 0), (1.4 * k, 4 * k, 9.5 * k), BLACK, region=BODY, rot=(0, 0, 20), part="Tail Light")
    return bx, by, bw


def _atv_engine(m, s, top_f):
    """The engine under the seat (bike engine pieces), its CVT case, exhaust and battery."""
    k = s["scale"]
    xf, xr, R = s["axf"], s["axr"], s["R"]
    ex, ey = -4 * k, G + 22 * k
    es = dict(crank=(ex, ey), seat=(xr + R + 12 * k, G + s["seat_y"] * k - 6 * k), head=(xf - 12 * k, G + 54 * k), starter=True,
              kick=s["kick"])
    if s["engine"] in ("single4t", "single4t_liquid"):
        hd, port = engine_single4t(m, es, liquid=s["engine"] == "single4t_liquid")
        hx, hy = hd
    elif s["engine"] == "single2t":
        hd, _ = engine_single2t(m, es)
        hx, hy = hd
        port = (hx + 6, hy - 2)
    elif s["engine"] == "vtwin":
        heads = engine_vtwin(m, dict(es, chrome_oil=False), angles=(-38, 38), pushrods=False, oil_tank=False)
        hx, hy = heads["Front "]
        port = (hx + 6, hy - 2)
        for pc in m.pieces:  # a modern liquid-cooled twin is black and silver, not chrome
            if pc.get("part") in ("Primary Cover", "Cam Cover", "Air Cleaner") or pc["name"] in ("Primary Cover", "Cam Cover", "Air Cleaner"):
                pc["color"] = list(SILVER if pc["name"] != "Air Cleaner" else BLACK)
    else:  # two-stroke parallel twin (Banshee): two finned barrels side by side
        m.add("Crankcase Body", "Ball", (ex, ey, 0), (26, 17, 18), SILVER, region=ENGINE, special=1, smooth=True, part="Crankcase")
        m.add("Clutch Cover", "Round", (ex - 4, ey, -9.5), (14, 2.2, 14), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
        m.add("Stator Cover", "Round", (ex + 3, ey, 9.5), (10, 2.2, 10), SILVER, region=ENGINE, rot=(90, 0, 0), smooth=True)
        for sgn, nm in ((1, "Left "), (-1, "Right ")):
            hx, hy = finned_cylinder(m, nm, (ex + 3, ey + 6, sgn * 5), -8, 11, 7, color=SILVER, head=SILVER, rocker=SILVER)
            m.add(f"{nm}Spark Plug", "Round", (hx + 1, hy + 3.5, sgn * 5), (1.4, 3, 1.4), WHITE, region=ENGINE, part="Spark Plugs")
            m.add(f"{nm}Carburetor Body", "Round", (ex - 8, ey + 13, sgn * 5), (4.5, 6, 4.5), ALLOY, region=ENGINE, rot=(0, 0, 80),
                  smooth=True, part="Carburetor")
        m.add("Air Box", "Box", (es["seat"][0], es["seat"][1] - 9, 0), (12, 11, 16), BLACK, region=ENGINE, edge=2, part="Air Cleaner")
        m.tube("Kick Lever", [(ex - 6, ey + 2, -11), (ex - 13, ey + 6, -13), (ex - 20, ey + 7, -13.5)], 1.6, CHROME, region=ENGINE)
        m.add("Starter Motor", "Round", (ex - 8, ey + 9, 10), (5, 10, 5), DARK, region=ENGINE, special=2, rot=(90, 0, 0), smooth=True)
        m.add("Ignition Coil", "Round", (es["head"][0] - 14, es["head"][1] - 10, 0), (3.5, 7, 3.5), BLACK, region=ENGINE, rot=(0, 0, 90), smooth=True)
        m.add("Battery", "Box", (es["seat"][0], es["seat"][1] - 18, 5), (5, 7, 6), BLACK, region=ENGINE, edge=1)
        hx, hy = ex + 6, ey + 24
        port = (hx + 6, hy - 6)
    # CVT belt case on the left of the engine (automatic quads)
    if s["style"] == "utility":
        m.shell("CVT Case Shell", (ex + 6 * k, ey + 1 * k, 9.5 * k), [(-14 * k, -8 * k, 6 * k, 2.4 * k, 2.4 * k, 0.9), (0, -9 * k, 8 * k, 2.6 * k, 2.6 * k, 0.9),
                                                                    (12 * k, -7 * k, 5 * k, 2.4 * k, 2.4 * k, 0.9)], DARK, region=ENGINE, part="CVT Cover")
        m.tube("CVT Intake Duct", [(ex + 14 * k, ey + 4 * k, 10 * k), (xf - R - 12 * k, top_f - 8 * k, 8 * k)], 3.6 * k, BLACK, region=ENGINE, part="CVT Cover")
    # exhaust: header from the port, down the right side, back to a muffler under the rear rack
    mz = -9 * k
    ex_pts = [(port[0], port[1], -4 * k), (port[0] + 3 * k, port[1] - 6 * k, -6 * k), (ex + 4 * k, ey + 14 * k, mz), (xr + R + 4 * k, top_f - 9 * k, mz),
              (xr + 6 * k, top_f - 9 * k, mz)]
    if s["engine"] == "twostroke_twin":  # Banshee: two expansion chambers along the right and left
        for sgn, nm in ((1, "Left"), (-1, "Right")):
            m.tube(f"{nm} Chamber Pipe", [(ex + 9, ey + 10, sgn * 5), (ex + 16, ey + 6, sgn * 7), (ex + 8, ey - 2, sgn * 12), (xr + R + 10, top_f - 12, sgn * 10)],
                   4.8, SILVER, region=ENGINE, part="Expansion Chamber")
            m.rnd(f"{nm} Muffler", (xr + 4, top_f - 10, sgn * 10), 4.6, 16, SILVER, axis="x", region=ENGINE, part="Mufflers")
    else:
        m.tube("Header Pipe", ex_pts[:3], 3.2 * k, SILVER, region=ENGINE, part="Exhaust Headers")
        m.tube("Mid Pipe", ex_pts[2:4], 3.2 * k, SILVER, region=ENGINE, part="Exhaust Headers")
        m.rnd("Muffler Can", (xr + 2 * k, top_f - 9 * k, mz), 6.4 * k, 20 * k, (0.25, 0.25, 0.26), axis="x", region=ENGINE, part="Muffler")
        m.rnd("Muffler Tip", (xr - 9 * k, top_f - 9 * k, mz), 2.4 * k, 3 * k, SILVER, axis="x", region=ENGINE, part="Muffler")
    return ex, ey


def atv(name, engine_sound, s):
    """A quad. s: ATV defaults plus axf/axr from the wheelbase. Returns the model with its stock parts and upgrades."""
    s = spec(ATV, **s)
    k = s["scale"]
    s["wb"] *= k
    s["axf"], s["axr"] = s["wb"] / 2, -s["wb"] / 2
    m = KindModel(name, engine_sound, "atv")
    _atv_frame(m, s)
    top_f = _atv_body(m, s)
    _atv_running_gear(m, s, top_f)
    bx, by, bw = _atv_controls(m, s, top_f)
    _atv_engine(m, s, top_f)
    xf, xr, R = s["axf"], s["axr"], s["R"]
    rs = s["rack_style"]
    if s["racks"] and rs == "flat":  # Polaris-style: molded black plastic rack decks with tie-down slots
        for nm, x0, x1, y, zw in (("Front Rack", xf - 6 * k, xf + R + 4 * k, top_f + 4 * k, 19 * k),
                                  ("Rear Rack", xr - R - 2 * k, xr + 8 * k, top_f + 5 * k, 22 * k)):
            m.box(f"{nm} Deck", ((x0 + x1) / 2, y, 0), (x1 - x0, 2.2 * k, 2 * zw), PLASTIC_BLACK, region=BODY, edge=0.8, finish=GRILLE, part=nm)
            for sgn in (1, -1):
                m.box(f"{nm} Lip {'LR'[sgn < 0]}", ((x0 + x1) / 2, y + 1.8 * k, sgn * (zw - 1 * k)), (x1 - x0, 2.2 * k, 1.6 * k), PLASTIC_BLACK,
                      region=BODY, edge=0.5, part=nm)
            for j in range(3):
                m.box(f"{nm} Slot {j + 1}", (x0 + (x1 - x0) * (j + 1) / 4, y + 1.2 * k, 0), (2 * k, 0.4 * k, 2 * zw - 8 * k), BLACK, region=BODY,
                      part=nm)
    elif s["racks"]:
        big = rs == "big"
        small = rs == "small"
        fw, rw = (22, 24) if big else ((16, 18) if small else (20, 22))
        bars = 5 if big else (2 if small else 3)
        rack(m, "Front Rack", xf - (8 if big else 6) * k, xf + R + (6 if big else 3 if small else 4) * k, top_f + (6 if big else 4) * k, fw * k,
             bars=bars, rails=not small,
             legs=[(xf - 4 * k, 14 * k, top_f), (xf - 4 * k, -14 * k, top_f), (xf + R, 12 * k, top_f - 4 * k), (xf + R, -12 * k, top_f - 4 * k)])
        rack(m, "Rear Rack", xr - R - (5 if big else 2) * k, xr + (10 if big else 4 if small else 8) * k, top_f + (7 if big else 5) * k, rw * k,
             bars=bars + 1 if big else bars, rails=not small,
             legs=[(xr + 6 * k, 15 * k, top_f + 1 * k), (xr + 6 * k, -15 * k, top_f + 1 * k), (xr - R, 14 * k, top_f - 3 * k), (xr - R, -14 * k, top_f - 3 * k)])
    fc = s["frame_color"]
    if s["bumper"] == "brush":  # tall brush guard: a hoop up past the lamps with two uprights and a skid bar
        m.tube("Front Bumper Bar", [(xf + R + 4 * k, G + 18 * k, 15 * k), (xf + R + 15 * k, G + 20 * k, 13 * k), (xf + R + 17 * k, top_f + 2 * k, 11 * k),
                                    (xf + R + 15 * k, top_f + 5 * k, 8 * k), (xf + R + 15 * k, top_f + 5 * k, -8 * k), (xf + R + 17 * k, top_f + 2 * k, -11 * k),
                                    (xf + R + 15 * k, G + 20 * k, -13 * k), (xf + R + 4 * k, G + 18 * k, -15 * k)], 3.2 * k, fc, region=BODY, part="Front Bumper")
        for sgn in (1, -1):
            m.tube(f"{'LR'[sgn < 0]} Bumper Upright", [(xf + R + 15.5 * k, G + 22 * k, sgn * 5 * k), (xf + R + 16 * k, top_f + 4 * k, sgn * 5 * k)], 2.4 * k, fc,
                   region=BODY, part="Front Bumper")
        m.tube("Bumper Cross Bar", [(xf + R + 16.5 * k, top_f - 6 * k, 12.5 * k), (xf + R + 16.5 * k, top_f - 6 * k, -12.5 * k)], 2.2 * k, fc,
               region=BODY, part="Front Bumper")
        m.box("Bumper Skid Plate", (xf + R + 10 * k, G + 15 * k, 0), (14 * k, 1.4 * k, 22 * k), SILVER, region=BODY, finish=5, rot=(0, 0, 12),
              part="Front Bumper")
    elif s["bumper"] == "guard":  # square guard with a center plate
        m.tube("Front Bumper Bar", [(xf + R + 4 * k, G + 19 * k, 14 * k), (xf + R + 14 * k, G + 21 * k, 13 * k), (xf + R + 15 * k, G + 33 * k, 12 * k),
                                    (xf + R + 15 * k, G + 33 * k, -12 * k), (xf + R + 14 * k, G + 21 * k, -13 * k), (xf + R + 4 * k, G + 19 * k, -14 * k)],
               3.0 * k, fc, region=BODY, part="Front Bumper")
        m.box("Bumper Center Plate", (xf + R + 15 * k, G + 26 * k, 0), (1.4 * k, 10 * k, 12 * k), fc, region=BODY, edge=0.4, finish=5, part="Front Bumper")
    elif s["bumper"] == "wide":  # flat molded bumper across the nose with tow loops
        m.box("Front Bumper Beam", (xf + R + 14 * k, G + 24 * k, 0), (5 * k, 6 * k, 30 * k), PLASTIC_BLACK, region=BODY, edge=1.5, part="Front Bumper")
        for sgn in (1, -1):
            m.tube(f"{'LR'[sgn < 0]} Tow Loop", [(xf + R + 16 * k, G + 22 * k, sgn * 8 * k), (xf + R + 19 * k, G + 24 * k, sgn * 8 * k),
                                                (xf + R + 16 * k, G + 26 * k, sgn * 8 * k)], 1.2 * k, SILVER, region=BODY, part="Front Bumper")
    elif s["bumper"] == "nerf":  # sport: a small front loop and nerf bars between the wheels
        m.tube("Front Bumper Bar", [(xf + R + 4 * k, G + 20 * k, 9 * k), (xf + R + 16 * k, G + 22 * k, 6 * k), (xf + R + 16 * k, G + 22 * k, -6 * k),
                                    (xf + R + 4 * k, G + 20 * k, -9 * k)], 2.6 * k, SILVER, region=BODY, part="Front Bumper")
    if s["bumper"] == "tube":
        m.tube("Front Bumper Bar", [(xf + R + 5 * k, G + 20 * k, 14 * k), (xf + R + 13 * k, G + 23 * k, 10 * k), (xf + R + 14 * k, G + 30 * k, 8 * k),
                                    (xf + R + 14 * k, G + 30 * k, -8 * k), (xf + R + 13 * k, G + 23 * k, -10 * k), (xf + R + 5 * k, G + 20 * k, -14 * k)],
               3.0 * k, s["frame_color"], region=BODY, part="Front Bumper")
    elif s["bumper"] == "nerf":
        pass
    if s["style"] == "sport":  # front license plate on the bumper, grab bar behind the seat
        m.box("License Plate Board", (xf + R + 13 * k, G + 34 * k, 0), (1.2 * k, 9 * k, 13 * k), (0.95, 0.95, 0.95), region=BODY, edge=0.5,
              rot=(0, 0, -12), decal=True, part="License Plate")
        m.tube("Grab Bar", [(xr - 2 * k, top_f + 1 * k, 10 * k), (xr - R + 2 * k, top_f + 3 * k, 8 * k), (xr - R + 2 * k, top_f + 3 * k, -8 * k),
                            (xr - 2 * k, top_f + 1 * k, -10 * k)], 2.4 * k, s["frame_color"], region=BODY, part="Rear Bumper")
    m.box("Rear Hitch Receiver", (xr - R - 6 * k, G + 20 * k, 0), (8 * k, 3 * k, 3 * k), s["frame_color"], region=GEAR, hitch=True, part="Rear Hitch")
    m.tube("Rear Hitch Plate", [(xr - R + 2 * k, G + 22 * k, 8 * k), (xr - R - 3 * k, G + 20 * k, 0), (xr - R + 2 * k, G + 22 * k, -8 * k)], 2.4 * k,
           s["frame_color"], region=GEAR, part="Rear Hitch")
    m.s = s
    m.top_f = top_f
    m.bars = (bx, by, bw)
    return m


def atv_upgrades(m, *, utility=True):
    """The quad upgrade list: utility (winch, plow, light bar, gun boot, storage box, brush guard, mud tires, big
    bore, slip-on, skid plates, air filter, hand guards) or sport (nerf bars, paddles, slip-on, big bore...)."""
    s, k, top_f = m.s, m.s["scale"], m.top_f
    xf, xr, R, Rr = s["axf"], s["axr"], s["R"], s["Rr"] or s["R"]
    bx, by, bw = m.bars
    ups = []
    if utility:
        m.box("Winch Drum Body", (xf + R + 9 * k, G + 21 * k, 0), (6 * k, 6 * k, 14 * k), BLACK, region=BODY, edge=1.5, part="Winch")
        m.rnd("Winch Drum Cable", (xf + R + 9 * k, G + 21 * k, 0), 4.4 * k, 9 * k, (0.75, 0.75, 0.72), axis="z", region=BODY, part="Winch")
        m.box("Winch Fairlead", (xf + R + 13.5 * k, G + 21 * k, 0), (1.6 * k, 3 * k, 7 * k), SILVER, region=BODY, part="Winch")
        m.add("Winch Hook", "Tube", (xf + R + 15.5 * k, G + 20 * k, 0), (2.5 * k, 4 * k, 1.4 * k), SILVER, region=BODY,
              path=[[0, 1.6 * k, 0], [0.8 * k, -0.6 * k, 0], [0, -1.6 * k, 0], [-0.8 * k, -0.8 * k, 0]], thick=0.9, smooth=True, part="Winch")
        # snow plow: blade on two push arms
        pw = 2 * (s["tf"] + s["wf"] / 2 + 6 * k)
        for j, (dx, dy, ang) in enumerate(((0, 4, 30), (1.6, 10, 8), (0.4, 16, -18))):  # curved blade in three strips
            m.box(f"Plow Blade {j + 1}", (xf + R + 26 * k + dx * k, G + dy * k + 2 * k, 0), (2.4 * k, 6.6 * k, pw), (0.15, 0.15, 0.16),
                  region=BODY, rot=(0, 0, ang), edge=0.6, part="Snow Plow")
        m.box("Plow Wear Edge", (xf + R + 28 * k, G + 4.6 * k, 0), (1.6 * k, 2 * k, 2 * (s["tf"] + s["wf"] / 2 + 6 * k)), SILVER, region=BODY, part="Snow Plow")
        for sgn in (1, -1):
            m.tube(f"Plow Arm {'LR'[sgn < 0]}", [(xf - 6 * k, G + 12 * k, sgn * 8 * k), (xf + R + 24 * k, G + 12 * k, sgn * 14 * k)], 2.6 * k, BLACK,
                   region=BODY, part="Snow Plow")
        m.box("Light Bar Body", (bx + 4 * k, by + 4 * k, 0), (3 * k, 3 * k, 26 * k), BLACK, region=BODY, part="Light Bar")
        for j in range(6):
            m.box(f"Light Bar LED {j + 1}", (bx + 5.6 * k, by + 4 * k, (j - 2.5) * 4 * k), (0.4, 2 * k, 3 * k), LAMP, region=BODY, finish=LIGHT,
                  part="Light Bar")
        m.shell("Gun Boot Case", (xr + 2 * k, top_f + 2 * k, s["tr"] + s["wr"] / 2 + 1 * k), [(-40 * k, -2.5 * k, 2.5 * k, 2.5 * k, 2.5 * k, 1.0),
                                                                                    (0, -3.2 * k, 3.2 * k, 3.2 * k, 3.2 * k, 1.0),
                                                                                    (14 * k, -3 * k, 3 * k, 3 * k, 3 * k, 1.0)], (0.22, 0.24, 0.16),
                region=BODY, rot=(0, 0, -8), part="Gun Boot")
        m.box("Storage Box Body", (xr - R * 0.4, top_f + 12 * k, 0), (22 * k, 12 * k, 30 * k), (0.15, 0.15, 0.16), region=BODY, edge=2.5,
              part="Storage Box")
        m.box("Storage Box Lid", (xr - R * 0.4, top_f + 18.6 * k, 0), (23 * k, 1.6 * k, 31 * k), (0.15, 0.15, 0.16), region=BODY, edge=0.8,
              part="Storage Box")
        m.tube("Brush Guard Hoop", [(xf + R + 6 * k, G + 20 * k, 16 * k), (xf + R + 15 * k, G + 24 * k, 14 * k), (xf + R + 16 * k, G + 40 * k, 12 * k),
                                    (xf + R + 13 * k, G + 46 * k, 8 * k), (xf + R + 13 * k, G + 46 * k, -8 * k), (xf + R + 16 * k, G + 40 * k, -12 * k),
                                    (xf + R + 15 * k, G + 24 * k, -14 * k), (xf + R + 6 * k, G + 20 * k, -16 * k)], 3.0 * k, BLACK, region=BODY,
               part="Brush Guard")
        m.tube("Brush Guard Brace", [(xf + R + 16 * k, G + 32 * k, 13 * k), (xf + R + 16 * k, G + 32 * k, -13 * k)], 2.4 * k, BLACK, region=BODY,
               part="Brush Guard")
        ups += ["Winch", "Snow Plow", "Light Bar", "Gun Boot", "Storage Box", "Brush Guard"]
    else:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            z = sgn * (s["tf"] + 1 * k)
            m.tube(f"{side} Nerf Bar", [(xf - R + 2 * k, G + 22 * k, sgn * 12 * k), (xf - R - 2 * k, G + 18 * k, z), (xr + R + 2 * k, G + 18 * k, z),
                                        (xr + R - 2 * k, G + 22 * k, sgn * 12 * k)], 2.6 * k, SILVER, region=BODY, part="Nerf Bars")
            for j in range(5):
                x = xf - R - 6 * k - j * ((xf - R) - (xr + R) - 12 * k) / 4
                m.tube(f"{side} Nerf Net Bar {j + 1}", [(x, G + 18 * k, z), (x, G + 21 * k, sgn * 13 * k)], 1.0 * k, BLACK, region=BODY, part="Nerf Bars")
        ups += ["Nerf Bars"]
        for sgn, side in ((1, "Left"), (-1, "Right")):
            wheel4(m, f"{side} Rear", xr, G + Rr, sgn * s["tr"], Rr + 0.5, s["wr"] + 1, s["rim"] * k, rim=s["rim_color"], style=s["rim_style"],
                   out=sgn, tread="paddle", part=f"_paddle_rim_{side}", tyre_part=f"{side} Rear Paddle Tire")
        m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_paddle_rim_")]
        ups += ["Left Rear Paddle Tire", "Right Rear Paddle Tire"]
    # every quad: mud tires (utility) or slicks no; big bore, slip-on, skid plates, air filter, hand guards
    if utility:
        for c, x, y, w, z in (("Left Front", xf, G + R, s["wf"], s["tf"]), ("Right Front", xf, G + R, s["wf"], -s["tf"]),
                              ("Left Rear", xr, G + Rr, s["wr"], s["tr"]), ("Right Rear", xr, G + Rr, s["wr"], -s["tr"])):
            wheel4(m, c, x, y, z, (R if "Front" in c else Rr) + 1.0, w + 1, s["rim"] * k, rim=s["rim_color"], style=s["rim_style"],
                   out=1 if z > 0 else -1, tread="mud", part=f"_mud_rim_{c}", tyre_part=f"{c} Mud Tire")
        m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_mud_rim_")]
        ups += [f"{c} Mud Tire" for c in CORNERS]
    cyl = [p for p in m.pieces if p.get("part") == "Cylinder"]
    if cyl:  # big-bore kit: a fatter, black-finned barrel in the same place
        for p in cyl:
            q = dict(p)
            q["name"] = p["name"].replace("Barrel", "Big-Bore Barrel")
            q["size"] = [round(p["size"][0] * 1.12, 2), p["size"][1], round(p["size"][2] * 1.12, 2)]
            q["color"] = list(BLACK) if "Fin" in p["name"] else list(p["color"])
            q["part"] = "Big-Bore Kit"
            m.pieces.append(q)
        ups.append("Big-Bore Kit")
    mf = [p for p in m.pieces if p.get("part") == "Muffler"] or [p for p in m.pieces if p.get("part") == "Mufflers"]
    if mf:
        for j, m0 in enumerate(mf[:2]):  # one can per silencer (the Banshee has two)
            sfx = f" {j + 1}" if len(mf) > 1 else ""
            m.rnd(f"Slip-on Can{sfx}", (m0["pos"][0] - 2 * k, m0["pos"][1] + 1 * k, m0["pos"][2]), 6 * k, 22 * k, (0.12, 0.12, 0.13), axis="x",
                  region=ENGINE, finish=12, part="Slip-on Exhaust")
            m.rnd(f"Slip-on Tip{sfx}", (m0["pos"][0] - 14 * k, m0["pos"][1] + 1 * k, m0["pos"][2]), 3.4 * k, 3 * k, (0.7, 0.7, 0.72), axis="x",
                  region=ENGINE, part="Slip-on Exhaust")
        ups.append("Slip-on Exhaust")
    seat = [p for p in m.pieces if p.get("part") == "Seat"]
    if seat:  # every quad: a padded seat cover over the stock seat (camo on work quads, black and red on sport quads)
        for j, p in enumerate(seat):
            q = dict(p)
            q["name"] = f"Seat Cover {j + 1}" if len(seat) > 1 else "Seat Cover"
            q["size"] = [round(v * 1.05, 2) for v in p["size"]]
            q["pos"] = [p["pos"][0], round(p["pos"][1] + 0.3 * k, 2), p["pos"][2]]
            q["color"] = list((0.30, 0.32, 0.20) if utility else (0.12, 0.12, 0.13))
            q["paint"] = False
            q["part"] = "Seat Cover"
            q.pop("node", None)
            m.pieces.append(q)
        ups.append("Seat Cover")
    if not utility:  # sport quads: an LED pod on the bars and a rear grab bar
        m.box("LED Light Pod Body", (bx + 3 * k, by + 3 * k, 0), (3 * k, 3 * k, 8 * k), BLACK, region=BODY, edge=0.8, part="LED Light Pod")
        m.box("LED Light Pod Lens", (bx + 4.6 * k, by + 3 * k, 0), (0.4, 2 * k, 6.5 * k), LAMP, region=BODY, finish=LIGHT, part="LED Light Pod")
        m.tube("Rear Grab Bar", [(xr - R * 0.2, top_f + 2 * k, 10 * k), (xr - R - 2 * k, top_f + 4 * k, 9 * k), (xr - R - 2 * k, top_f + 4 * k, -9 * k),
                                 (xr - R * 0.2, top_f + 2 * k, -10 * k)], 2.2 * k, SILVER, region=BODY, part="Rear Grab Bar")
        ups += ["LED Light Pod", "Rear Grab Bar"]
    m.box("Alloy Skid Front", (s["axf"] - 4 * k, G + 9 * k, 0), (30 * k, 1.4 * k, 26 * k), (0.72, 0.74, 0.78), region=GEAR, finish=13,
          part="Aluminum Skid Plates")
    m.box("Alloy Skid Middle", (-4 * k, G + 8.6 * k, 0), (50 * k, 1.4 * k, 22 * k), (0.72, 0.74, 0.78), region=GEAR, finish=13,
          part="Aluminum Skid Plates")
    m.box("Alloy Skid Rear", (s["axr"] + 4 * k, G + 9 * k, 0), (28 * k, 1.4 * k, 22 * k), (0.72, 0.74, 0.78), region=GEAR, finish=13,
          part="Aluminum Skid Plates")
    ups.append("Aluminum Skid Plates")
    ab = [p for p in m.pieces if (p.get("part") or p["name"]) == "Air Cleaner"]
    if ab:
        p0 = ab[0]
        m.rnd("Pod Filter", (p0["pos"][0] + 2 * k, p0["pos"][1], p0["pos"][2] - 6 * k), 5 * k, 7 * k, (0.75, 0.12, 0.10), axis="z",
              region=ENGINE, finish=1, part="Performance Air Filter")
        ups.append("Performance Air Filter")
    for sgn, side in ((1, "Left"), (-1, "Right")):
        m.shell(f"{side} Hand Guard Shell", (bx + 2 * k, by - 1 * k, sgn * (bw - 3 * k)), [(-3 * k, -1 * k, 1 * k, 2 * k, 2 * k, 0.9),
                                                                                        (2 * k, -2.5 * k, 2.5 * k, 3.5 * k, 3.5 * k, 0.9),
                                                                                        (6 * k, -2 * k, 2 * k, 2.4 * k, 2.4 * k, 0.9)],
                (0.15, 0.15, 0.16), region=BODY, part="Hand Guards")
    ups.append("Hand Guards")
    return ups


def atv_rules(m, ups, extra_swaps=(), extra_deps=()):
    swaps = [("Cylinder", ["Big-Bore Kit"]), ("Muffler", ["Slip-on Exhaust"]), ("Mufflers", ["Slip-on Exhaust"]),
             ("Skid Plate", ["Aluminum Skid Plates"]), ("Air Cleaner", ["Performance Air Filter"]),
             ("Front Bumper", ["Brush Guard"])] + [(f"{c} Tire", [f"{c} Mud Tire"]) for c in CORNERS] + \
        [(f"{c} Tire", [f"{c} Paddle Tire"]) for c in ("Left Rear", "Right Rear")] + list(extra_swaps)
    # X "remove" [Y]: Y comes off before X can; X "attach" [Y]: X goes onto Y (any of them when they swap)
    deps = wheel_deps() + [
        ("Tank Cover", "remove", ["Seat"]), ("Fuel Tank", "remove", ["Tank Cover"]),
        ("Battery", "remove", ["Seat"]), ("Air Cleaner", "remove", ["Seat"]), ("Performance Air Filter", "remove", ["Seat"]),
        ("Front Fenders", "remove", ["Front Rack", "Headlights", "Brush Guard"]), ("Headlights", "attach", ["Front Fenders"]),
        ("Rear Fenders", "remove", ["Rear Rack", "Seat", "Tail Light", "Gun Boot"]), ("Tail Light", "attach", ["Rear Fenders"]),
        ("Rear Rack", "remove", ["Storage Box", "Gun Boot"]), ("Storage Box", "attach", ["Rear Rack"]), ("Gun Boot", "attach", ["Rear Rack"]),
        ("Left Front Shock", "remove", ["Front Fenders"]), ("Right Front Shock", "remove", ["Front Fenders"]),
        ("Rear Shock", "remove", ["Rear Fenders"]), ("Left Rear Shock", "remove", ["Rear Fenders"]), ("Right Rear Shock", "remove", ["Rear Fenders"]),
        ("Muffler", "remove", ["Rear Fenders"]), ("Mufflers", "remove", ["Rear Fenders"]), ("Slip-on Exhaust", "remove", ["Rear Fenders"]),
        ("Exhaust Headers", "remove", ["Right Footwell", "Muffler", "Slip-on Exhaust"]), ("Expansion Chamber", "remove", ["Right Footwell", "Mufflers", "Slip-on Exhaust"]),
        ("Muffler", "attach", ["Exhaust Headers"]), ("Slip-on Exhaust", "attach", ["Exhaust Headers", "Expansion Chamber"]),
        ("Mufflers", "attach", ["Expansion Chamber"]),
        ("CVT Cover", "remove", ["Left Footwell"]),
        ("Cylinder Head", "attach", ["Cylinder", "Big-Bore Kit"]), ("Cylinder", "remove", ["Cylinder Head"]), ("Big-Bore Kit", "remove", ["Cylinder Head"]),
        ("Cylinder Head", "remove", ["Valve Cover", "Spark Plugs", "Exhaust Headers", "Expansion Chamber", "Carburetor", "Tank Cover"]),
        ("Valve Cover", "attach", ["Cylinder Head"]), ("Spark Plugs", "attach", ["Cylinder Head"]),
        ("Carburetor", "remove", ["Air Cleaner", "Performance Air Filter", "Fuel Tank"]),
        ("Air Cleaner", "attach", ["Carburetor"]), ("Performance Air Filter", "attach", ["Carburetor"]),
        ("Crankcase", "remove", ["Cylinder", "Big-Bore Kit", "Front Cylinder", "Rear Cylinder", "CVT Cover", "Clutch Cover", "Stator Cover",
                                 "Starter Motor", "Oil Filter", "Front Drive Shaft", "Rear Drive Shaft", "Skid Plate", "Aluminum Skid Plates",
                                 "Primary Cover", "Cam Cover", "Kick Lever"]),
        ("Cylinder", "attach", ["Crankcase"]), ("Big-Bore Kit", "attach", ["Crankcase"]),
        ("Handlebars", "remove", ["Master Cylinder", "Instrument Pod", "Handlebar Light", "Light Bar", "Hand Guards"]),
        ("Master Cylinder", "attach", ["Handlebars"]), ("Hand Guards", "attach", ["Handlebars"]), ("Light Bar", "attach", ["Handlebars"]),
        ("Instrument Pod", "attach", ["Handlebars"]), ("Handlebar Light", "attach", ["Handlebars"]),
        ("Steering Stem", "remove", ["Handlebars", "Tie Rods", "Tank Cover"]), ("Handlebars", "attach", ["Steering Stem"]),
        ("Left Front A-Arms", "remove", ["Left Front Wheel", "Left Front CV Axle", "Left Front Shock"]),
        ("Right Front A-Arms", "remove", ["Right Front Wheel", "Right Front CV Axle", "Right Front Shock"]),
        ("Left Front Wheel", "attach", ["Left Front A-Arms"]), ("Right Front Wheel", "attach", ["Right Front A-Arms"]),
        ("Front Brakes", "remove", ["Left Front Wheel", "Right Front Wheel"]),
        ("Front Differential", "remove", ["Left Front CV Axle", "Right Front CV Axle", "Front Drive Shaft", "Skid Plate", "Aluminum Skid Plates"]),
        ("Left Front CV Axle", "remove", ["Left Front Wheel"]), ("Right Front CV Axle", "remove", ["Right Front Wheel"]),
        ("Swingarm", "remove", ["Rear Axle", "Rear Shock"]), ("Rear Axle", "attach", ["Swingarm"]),
        ("Rear Axle", "remove", ["Left Rear Wheel", "Right Rear Wheel", "Rear Brakes", "Rear Differential"]),
        ("Left Rear Wheel", "attach", ["Rear Axle", "Left Rear A-Arms"]), ("Right Rear Wheel", "attach", ["Rear Axle", "Right Rear A-Arms"]),
        ("Left Rear A-Arms", "remove", ["Left Rear Wheel", "Left Rear CV Axle", "Left Rear Shock"]),
        ("Right Rear A-Arms", "remove", ["Right Rear Wheel", "Right Rear CV Axle", "Right Rear Shock"]),
        ("Left Rear CV Axle", "remove", ["Left Rear Wheel"]), ("Right Rear CV Axle", "remove", ["Right Rear Wheel"]),
        ("Rear Differential", "remove", ["Left Rear CV Axle", "Right Rear CV Axle", "Rear Drive Shaft"]),
        ("Rear Brakes", "remove", ["Left Rear Wheel", "Right Rear Wheel"]),
        ("Winch", "attach", ["Front Bumper", "Brush Guard"]), ("Front Bumper", "remove", ["Winch", "Snow Plow"]),
        ("Brush Guard", "remove", ["Winch", "Snow Plow"]),
        ("Radiator", "remove", ["Front Fenders", "Coolant Hoses"]), ("Coolant Hoses", "attach", ["Radiator"]),
        ("Sprockets", "remove", ["Chain"]), ("Chain", "attach", ["Sprockets"]), ("Rear Axle", "remove", ["Sprockets", "Chain"]),
        ("Seat Cover", "attach", ["Seat"]), ("Seat", "remove", ["Seat Cover"]),
        ("LED Light Pod", "attach", ["Handlebars"]), ("Handlebars", "remove", ["LED Light Pod"]),
        ("Rear Grab Bar", "attach", ["Rear Fenders"]), ("Rear Fenders", "remove", ["Rear Grab Bar"]),
    ] + list(extra_deps)
    deps = [d for d in deps if isinstance(d, tuple)]
    return add_rules(m, swaps, deps, set(ups), bolts=ATV_BOLTS)


# Quads keep to a typical machine's 100-170 bolts: smaller engine covers than the bikes'
ATV_BOLTS = {"Cylinder Head": 4, "Valve Cover": 4, "CVT Cover": 6, "Clutch Cover": ("ring", 6), "Stator Cover": ("ring", 4),
             "Front Fenders": 6, "Rear Fenders": 6, "Tank Cover": 2, "Fuel Tank": 2, "Front Brakes": 2, "Rear Brakes": 2,
             "Tie Rods": 2, "Exhaust Headers": 2, "Front Differential": 3, "Rear Differential": 3,
             "Primary Cover": ("ring", 6), "Cam Cover": ("ring", 4), "Front Rocker Cover": 3, "Rear Rocker Cover": 3,
             "Front Cylinder Head": 3, "Rear Cylinder Head": 3, "Left Front A-Arms": 3, "Right Front A-Arms": 3,
             "Left Rear A-Arms": 3, "Right Rear A-Arms": 3, "Left Rear CV Axle": 1, "Right Rear CV Axle": 1,
             "Left Front CV Axle": 1, "Right Front CV Axle": 1}


# ==================================================================================================================
# Side-by-sides (UTVs): two abreast on a bench or buckets, a roll cage, a tilting cargo bed, engine under the bed

SXS = dict(
    wb=124.0, R=20.3, wf=12.5, wr=14.0, tf=40.0, tr=40.0, rim=10.0, rim_style="steel", rim_color=SILVER, floor_y=20.0,
    seat_y=46.0, cage_y=118.0, bed=True, bed_len=56.0, bed_style="steel", engine="single4t_liquid", rear="irs", style="utility", seats="bench",
    spring=YELLOW_SPRING, frame_color=BLACK, cage_color=BLACK, six_wheel=False, hood_len=46.0, plastics=None, width=48.0,
    nose="round", cage="standard", lamps="wide", bumper="bar",
)


def _steering_wheel(m, c, d, tilt, part="Steering Wheel"):
    """A steering wheel at c, diameter d, tilted back `tilt` degrees: rim (a closed tube ring), three spokes, hub."""
    x, y, z = c
    r = d / 2
    ca, sa = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))
    pts = []
    for i in range(17):
        a = 2 * math.pi * i / 16
        u, v = r * math.cos(a), r * math.sin(a)  # u across (z), v up the wheel's face
        pts.append((x - v * sa, y + v * ca, z + u))
    m.tube(f"{part} Rim", pts, 1.8, (0.14, 0.14, 0.15), region=BODY, part=part, finish=9)
    for k, a in enumerate((math.pi * 0.5 + math.pi, math.pi * 0.5 + math.pi + 2.1, math.pi * 0.5 + math.pi - 2.1)):
        u, v = r * math.cos(a), r * math.sin(a)
        m.tube(f"{part} Spoke {k + 1}", [(x, y, z), (x - v * sa, y + v * ca, z + u)], 1.2, DARK, region=BODY, part=part)
    m.add(f"{part} Hub", "Round", (x, y, z), (5, 2, 5), DARK, region=BODY, rot=(0, 0, 90 - tilt), smooth=True, part=part)


def sxs(name, engine_sound, s):
    s = spec(SXS, **s)
    xf, xr = s["wb"] / 2, -s["wb"] / 2
    s["axf"], s["axr"] = xf, xr
    R, tf, tr, W = s["R"], s["tf"], s["tr"], s["width"]
    m = KindModel(name, engine_sound, "atv")
    fc = s["frame_color"]
    fy, sy = G + s["floor_y"], G + s["seat_y"]
    top_f = G + 2 * R + 7
    kw = dict(paint=s["plastics"] is None, color=s["plastics"] or (0.7, 0.7, 0.7), region=BODY, smooth=True)
    # frame: two main rails, cross members (the fixed body)
    first = len(m.pieces)
    for sgn in (1, -1):
        m.tube(f"{'LR'[sgn < 0]} Main Rail", [(xf + R + 10, G + 18, sgn * 14), (xf, G + 14, sgn * 16), (xr, G + 14, sgn * 16),
                                            (xr - R - 6, G + 20, sgn * 14)], 3.6, fc, region=GEAR)
        m.tube(f"{'LR'[sgn < 0]} Front Post", [(xf + R + 10, G + 18, sgn * 14), (xf + R + 8, G + 38, sgn * 14)], 3.0, fc, region=GEAR)
    for nm, x in (("Front Cross", xf + R + 9), ("Dash Cross", xf - R - 8), ("Seat Cross", xr + R + 18), ("Rear Cross", xr - R - 5)):
        m.tube(nm, [(x, G + 16, 15), (x, G + 16, -15)], 3.0, fc, region=GEAR)
    m.box("Floor Pan", ((xf - R - 8 + xr + R + 18) / 2, fy, 0), ((xf - R - 8) - (xr + R + 18), 1.4, 2 * W - 8), DARK, region=GEAR,
          finish=GRILLE, edge=0.5)
    fix(m, [p["name"] for p in m.pieces[first:]])
    # wheels and suspension
    corners = [("Front", xf, tf, s["wf"]), ("Rear", xr, tr, s["wr"])]
    if s["six_wheel"]:
        corners.append(("Middle", xr + 2 * R + 6, tr, s["wr"]))
    for where, x, t, w in corners:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            wheel4(m, f"{side} {where}", x, G + R, sgn * t, R, w, s["rim"], rim=s["rim_color"], style=s["rim_style"], out=sgn,
                   tread=s.get("tread", "knobby"))
    for where, x, t, w in corners[:2]:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            kz = sgn * (t - w / 2 - 2.5)
            a = f"{side} {where} A-Arms"
            for lvl, dy in (("Lower", -4), ("Upper", 5)):
                for j, dx in enumerate((-6, 6)):
                    m.tube(f"{side} {where} {lvl} Arm {j + 1}", [(x + dx, G + R + dy - 1, sgn * 14), (x, G + R + dy, kz)], 2.2, fc, part=a)
            m.box(f"{side} {where} Knuckle", (x, G + R + 0.5, kz), (4.5, 12, 2.6), SILVER, region=GEAR, part=a)
            coilover(m, f"{side} {where} Shock", (x - 1, G + R - 2.5, sgn * (t - w / 2 - 7)), (x - 3, top_f - 2, sgn * 18), 3.6, spring=s["spring"])
            m.tube(f"{side} {where} CV Shaft", [(x, G + R - 1, sgn * 6), (x, G + R, kz)], 1.8, SILVER, part=f"{side} {where} CV Axle")
            m.add(f"{side} {where} CV Boot", "Ball", (x, G + R, kz - sgn * 2.8), (4, 4, 4.4), (0.14, 0.14, 0.15), region=GEAR, smooth=True,
                  finish=9, part=f"{side} {where} CV Axle")
        m.add(f"{where} Diff Case", "Ball", (x, G + R - 1, 0), (11, 10, 11), SILVER, region=GEAR, smooth=True, part=f"{where} Differential")
        m.add(f"{where} Brake Disc", "Round", (x + (4 if where == "Front" else -4), G + R - 1, 0), (10, 0.8, 10), CHROME, region=GEAR,
              rot=(0, 0, 90), smooth=True, part=f"{where} Brakes")
    m.tube("Front Prop Shaft", [(xf - 5, G + R - 1.5, -2), (xr + R + 14, G + 20, -2)], 2.4, SILVER, part="Front Drive Shaft")
    if s["six_wheel"]:  # Gator 6x4: a chain-driven middle axle
        xm = corners[2][1]
        m.rnd("Middle Axle Tube", (xm, G + R, 0), 4, 2 * tr - s["wr"], SILVER, axis="z", region=GEAR, part="Rear Axle")
        m.tube("Middle Drive Chain", [(xm, G + R + 3, 8), (xr, G + R + 3, 8), (xr, G + R - 3, 8), (xm, G + R - 3, 8), (xm, G + R + 3, 8)], 1.2, DARK,
               part="Chain")
    # body: hood over the front, front fenders, grille, bumper, lights
    hx0, hx1 = xf + R + 12, xf - R - 6
    nose = s["nose"]
    if nose == "box":  # Mule / Gator: a flat-topped hood with an upright front face
        hood = [(hx0, top_f - 16, top_f + 2, W - 12, W - 12, 0.25), (hx0 - 3, top_f - 16, top_f + 4, W - 8, W - 8, 0.25),
                (xf - R * 0.4, top_f - 6, top_f + 5, W - 7, W - 7, 0.3), (hx1, top_f - 2, top_f + 7, W - 8, W - 8, 0.3)]
    elif nose == "sport":  # RZR: a low pointed nose that rises to the cowl
        hood = [(hx0 + 4, top_f - 16, top_f - 11, W - 26, W - 28, 0.8), (xf + R * 0.6, top_f - 12, top_f - 4, W - 14, W - 18, 0.8),
                (xf - R * 0.3, top_f - 8, top_f + 2, W - 8, W - 11, 0.8), (hx1, top_f - 2, top_f + 6, W - 8, W - 10, 0.8)]
    elif nose == "bubble":  # Rhino: a round, bulging hood
        hood = [(hx0 + 1, top_f - 15, top_f - 6, W - 16, W - 22, 1.0), (xf + R * 0.5, top_f - 8, top_f + 4, W - 7, W - 12, 1.0),
                (xf - R * 0.4, top_f - 5, top_f + 6, W - 6, W - 10, 1.0), (hx1, top_f - 2, top_f + 7, W - 8, W - 11, 1.0)]
    else:
        hood = [(hx0, top_f - 14, top_f - 4, W - 12, W - 16, 0.7), (xf + R * 0.5, top_f - 6, top_f + 2, W - 6, W - 10, 0.7),
                (xf - R * 0.4, top_f - 4, top_f + 4, W - 6, W - 9, 0.7), (hx1, top_f - 2, top_f + 6, W - 8, W - 10, 0.7)]
    m.shell("Hood Shell", (0, 0, 0), hood, part="Hood", moves=1, move_amount=55, **kw)
    for sgn, side in ((1, "Left"), (-1, "Right")):
        z = sgn * (tf + 1)
        hw = s["wf"] / 2 + 3.5
        m.shell(f"{side} Front Fender Shell", (0, 0, z), [(xf + R + 8, top_f - 16, top_f - 12, hw, hw * 0.9, 0.7), (xf + R * 0.6, top_f - 4, top_f - 1, hw, hw, 0.7),
                                                          (xf, top_f - 2, top_f + 1, hw, hw, 0.7), (xf - R * 0.7, top_f - 5, top_f - 2, hw, hw, 0.7),
                                                          (xf - R - 6, top_f - 18, top_f - 14, hw, hw * 0.9, 0.7)], part="Front Fenders", **kw)
        if s["lamps"] == "square":  # square sealed beams set in the flat front face
            m.box(f"{side} Headlight Bezel", (hx0 + 0.6, top_f - 6, sgn * (W - 20)), (1.4, 7.5, 9), (0.75, 0.75, 0.75), region=BODY, part="Headlights")
            m.box(f"{side} Headlight Lens", (hx0 + 1.4, top_f - 6, sgn * (W - 20)), (0.6, 6, 7.5), LAMP, region=BODY, finish=LIGHT, part="Headlights")
        elif s["lamps"] == "round":  # twin round lamps in the bubble nose
            m.rnd(f"{side} Headlight Bezel", (hx0 - 1.5, top_f - 6, sgn * (W - 25)), 4.2, 1.6, BLACK, axis="x", region=BODY, part="Headlights")
            m.rnd(f"{side} Headlight Lens", (hx0 - 0.6, top_f - 6, sgn * (W - 25)), 3.4, 0.6, LAMP, axis="x", region=BODY, finish=LIGHT, part="Headlights")
        elif s["lamps"] == "slim":  # angry slits swept back along the nose
            m.box(f"{side} Headlight Bezel", (xf + R * 0.6 + 1, top_f - 7, sgn * (W - 16)), (10, 2.6, 4), BLACK, region=BODY, rot=(0, sgn * 18, -12),
                  part="Headlights")
            m.box(f"{side} Headlight Lens", (xf + R * 0.6 + 1, top_f - 6.6, sgn * (W - 15.5)), (9, 1.8, 3.2), LAMP, region=BODY, finish=LIGHT,
                  rot=(0, sgn * 18, -12), part="Headlights")
        else:
            m.box(f"{side} Headlight Bezel", (hx0 - 0.6, top_f - 7, sgn * (W - 22)), (1.6, 5, 11), BLACK, region=BODY, rot=(0, 0, -25), part="Headlights")
            m.box(f"{side} Headlight Lens", (hx0 + 0.2, top_f - 6.8, sgn * (W - 22)), (0.6, 4, 9.6), LAMP, region=BODY, finish=LIGHT, rot=(0, 0, -25),
                  part="Headlights")
    m.box("Grille Panel", (hx0 + 0.4, top_f - 12, 0), (1.2, 7, 2 * W - 44), (0.12, 0.12, 0.13), region=BODY, finish=GRILLE, rot=(0, 0, -15),
          part="Grille")
    if s["bumper"] == "guard":  # full-width square guard that wraps the lamps
        m.tube("Front Bumper Bar", [(hx0 - 2, G + 20, W - 14), (hx0 + 6, G + 20, W - 16), (hx0 + 6, top_f - 1, W - 16), (hx0 + 6, top_f - 1, -(W - 16)),
                                    (hx0 + 6, G + 20, -(W - 16)), (hx0 - 2, G + 20, -(W - 14))], 3.4, fc, region=BODY, part="Front Bumper")
        m.tube("Front Bumper Cross", [(hx0 + 6, G + 28, W - 16), (hx0 + 6, G + 28, -(W - 16))], 3.0, fc, region=BODY, part="Front Bumper")
    elif s["bumper"] == "skid":  # sport: a short low hoop
        m.tube("Front Bumper Bar", [(hx0, G + 18, 14), (hx0 + 7, G + 21, 10), (hx0 + 7, G + 21, -10), (hx0, G + 18, -14)], 3.0, fc, region=BODY,
               part="Front Bumper")
    else:
        m.tube("Front Bumper Bar", [(hx0 - 2, G + 20, 18), (hx0 + 5, G + 22, 15), (hx0 + 6, G + 30, 13), (hx0 + 6, G + 30, -13), (hx0 + 5, G + 22, -15),
                                    (hx0 - 2, G + 20, -18)], 3.4, fc, region=BODY, part="Front Bumper")
    # dash, steering, seats
    m.shell("Dash Shell", (0, 0, 0), [(hx1 + 2, top_f - 2, top_f + 8, W - 9, W - 10, 0.6), (hx1 - 8, top_f - 8, top_f + 10, W - 9, W - 10, 0.6),
                                      (hx1 - 12, top_f - 14, top_f + 4, W - 10, W - 11, 0.6)], (0.18, 0.18, 0.19), region=BODY, part="Dash")
    m.box("Gauge Face", (hx1 - 11.5, top_f + 4, -18), (0.6, 5, 7), (0.92, 0.92, 0.88), region=BODY, finish=8, part="Dash")
    # driver on builder -z: the game shows builder +z on the vehicle's right (Left/Right names are swapped at save)
    _steering_wheel(m, (hx1 - 18, top_f + 10, -18), 15, 32)
    m.tube("Steering Column Shaft", [(hx1 - 18, top_f + 10, -18), (hx1 - 8, top_f - 4, -18), (xf - 4, G + R + 4, -6)], 2.4, SILVER, part="Steering Column")
    m.tube("Tie Rod L", [(xf - 6, G + R + 2, -6), (xf - 6, G + R + 2, tf - s["wf"] / 2 - 3)], 1.6, SILVER, part="Tie Rods")
    m.tube("Tie Rod R", [(xf - 6, G + R + 2, -6), (xf - 6, G + R + 2, -(tf - s["wf"] / 2 - 3))], 1.6, SILVER, part="Tie Rods")
    sx = xr + R + 26  # seat base, front edge further forward
    seat_col = (0.17, 0.17, 0.18)
    if s["seats"] == "bench":
        m.shell("Bench Cushion", (0, 0, 0), [(sx + 12, sy - 6, sy, W - 10, W - 11, 1.0), (sx - 2, sy - 6, sy + 1.5, W - 9, W - 10, 1.0),
                                             (sx - 14, sy - 6, sy + 1, W - 9, W - 10, 1.0)], seat_col, region=BODY, part="Bench Seat")
        m.box("Bench Base", (sx - 1, (fy + sy - 6) / 2, 0), (26, sy - 6 - fy, 2 * W - 22), DARK, region=BODY, part="Bench Seat", **({"paint": False}))
    else:
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.shell(f"{side} Bucket Cushion", (0, 0, sgn * 18), [(sx + 12, sy - 7, sy - 1, 10, 9, 1.0), (sx - 2, sy - 8, sy + 1, 11, 10, 1.0),
                                                                 (sx - 14, sy - 8, sy + 1, 11, 10, 1.0)], seat_col, region=BODY, part="Bench Seat")
        m.box("Seat Base", (sx - 1, (fy + sy - 7) / 2, 0), (26, sy - 7 - fy, 2 * W - 22), DARK, region=BODY, part="Bench Seat")
    for sgn, side in ((1, "Left"), (-1, "Right")):
        m.shell(f"{side} Seat Back", (0, 0, sgn * 18), [(sx - 16, sy - 2, sy + 26, 10, 9, 1.0), (sx - 19, sy - 2, sy + 28, 10.5, 9.5, 1.0),
                                                        (sx - 21, sy, sy + 26, 9.5, 8.5, 1.0)], seat_col, region=BODY, rot=(0, 0, 12), part="Seat Backs")
    # roll cage
    cy = G + s["cage_y"]
    cf, cr = hx1 - 6, sx - 26
    cc = s["cage_color"]
    for sgn, side in ((1, "Left"), (-1, "Right")):
        z = sgn * (W - 6)
        if s["cage"] == "square":  # upright ROPS: near-vertical posts, flat top
            m.tube(f"{side} Cage Side", [(cf, top_f + 2, z), (cf - 8, cy - 6, z * 0.97), (cf - 12, cy, z * 0.97), (cr + 2, cy, z * 0.97), (cr, cy - 4, z),
                                         (cr, fy + 4, z)], 3.6, cc, part="Roll Cage")
        elif s["cage"] == "sport":  # low cage that sweeps back over the box to the rear frame
            m.tube(f"{side} Cage Side", [(cf, top_f + 2, z), (cf - 26, cy, z * 0.95), (cr + 4, cy, z * 0.95), (cr - 2, cy - 6, z), (cr, fy + 4, z)], 3.6, cc,
                   part="Roll Cage")
            m.tube(f"{side} Cage Rear Leg", [(cr + 2, cy - 2, z * 0.9), (cr - s["bed_len"] - 6, top_f + 2, z * 0.8)], 3.0, cc, part="Roll Cage")
        else:
            m.tube(f"{side} Cage Side", [(cf, top_f + 2, z), (cf - 22, cy, z * 0.97), (cr + 6, cy, z * 0.97), (cr, cy - 8, z), (cr, fy + 4, z)], 3.6, cc,
                   part="Roll Cage")
        m.tube(f"{side} Cage Brace", [(cr, cy - 12, z), (cr - 14, sy + 4, z * 0.8)], 2.6, cc, part="Roll Cage")
        m.tube(f"{side} Grab Handle", [(cf - 4, top_f + 8, z * 0.95), (cf - 10, top_f + 18, z * 0.92)], 1.8, cc, part="Roll Cage")
    for nm, x, y in (("Cage Front Bar", cf - 22, cy), ("Cage Rear Bar", cr + 6, cy), ("Cage Shoulder Bar", cr, cy - 26)):
        m.tube(nm, [(x, y, W - 6), (x, y, -(W - 6))], 3.2, cc, part="Roll Cage")
    m.tube("Cage X Brace", [(cr, cy - 10, W - 8), (cr, sy + 10, -(W - 8))], 2.4, cc, part="Roll Cage")
    for sgn, side in ((1, "Left"), (-1, "Right")):  # side nets on the cage openings
        for j in range(4):
            m.tube(f"{side} Net Strap {j + 1}", [(sx + 6 - j * 6, sy + 2, sgn * (W - 5)), (sx + 2 - j * 6, sy + 20, sgn * (W - 5))], 0.9, BLACK,
                   region=BODY, part="Side Nets")
        m.tube(f"{side} Net Top", [(sx + 8, sy + 20, sgn * (W - 5)), (sx - 20, sy + 20, sgn * (W - 5))], 1.0, BLACK, region=BODY, part="Side Nets")
    # rear fenders and the cargo bed
    for sgn, side in ((1, "Left"), (-1, "Right")):
        z = sgn * (tr + 1)
        hw = s["wr"] / 2 + 3.5
        m.shell(f"{side} Rear Fender Shell", (0, 0, z), [(xr + R + 6, top_f - 14, top_f - 10, hw, hw * 0.9, 0.7), (xr + R * 0.5, top_f - 3, top_f, hw, hw, 0.7),
                                                         (xr - R * 0.5, top_f - 3, top_f, hw, hw, 0.7), (xr - R - 6, top_f - 12, top_f - 8, hw, hw * 0.9, 0.7)],
                part="Rear Fenders", **kw)
        m.box(f"{side} Tail Light", (xr - R - 7, top_f - 4, sgn * (W - 8)), (1.2, 5, 6), (0.85, 0.08, 0.06), region=BODY, finish=LIGHT, part="Tail Lights")
    if s["bed"]:
        bx0, bx1 = cr - 4, cr - 4 - s["bed_len"]
        by = top_f + 2
        bm = bx0 + 2  # hinge at the back of the bed (dumps by lifting the front)
        m.box("Bed Floor", ((bx0 + bx1) / 2, by, 0), (bx0 - bx1, 1.6, 2 * W - 6), (0.16, 0.16, 0.17), region=BODY, finish=GRILLE,
              part="Cargo Bed", moves=3, move_amount=40)
        bst = s["bed_style"]
        bh = 7.0 if bst == "sport" else (16.0 if bst == "plastic" else 14.0)  # wall height
        bkw = dict(color=PLASTIC_BLACK, edge=1.2) if bst in ("plastic", "sport") else {k2: v for k2, v in kw.items() if k2 != "region"}
        m.box("Bed Front Wall", (bx0 - 0.8, by + bh / 2, 0), (1.6, bh, 2 * W - 6), (0.16, 0.16, 0.17), region=BODY, part="Cargo Bed")
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.box(f"{side} Bed Side", ((bx0 + bx1) / 2, by + bh / 2, sgn * (W - 3.8)), (bx0 - bx1, bh, 1.6 if bst == "steel" else 3.0), region=BODY,
                  part="Cargo Bed", **bkw)
            m.box(f"{side} Bed Rail Cap", ((bx0 + bx1) / 2, by + bh + 0.5, sgn * (W - 3.8)), (bx0 - bx1, 1.4, 2.6 if bst == "steel" else 4.0), BLACK,
                  region=BODY, part="Cargo Bed")
            if bst == "plastic":  # molded stake pockets along the top
                for j in range(2):
                    m.box(f"{side} Stake Pocket {j + 1}", (bx0 - 6 - j * (bx0 - bx1 - 12), by + bh + 1.4, sgn * (W - 3.8)), (3, 1.0, 3), (0.08, 0.08, 0.09),
                          region=BODY, part="Cargo Bed")
        m.box("Tailgate Panel", (bx1 + 0.8, by + bh / 2, 0), (1.6, bh, 2 * W - 9), region=BODY, part="Tailgate", moves=4, move_amount=85, **bkw)
        m.box("Tailgate Latch", (bx1, by + bh - 2, 0), (0.8, 2, 8), BLACK, region=BODY, part="Tailgate")
    # engine under the bed, CVT on the left, exhaust out the back
    ex, ey = xr + R + 4, G + 24
    es = dict(crank=(ex, ey), seat=(xr + 6, top_f - 6), head=(cr, sy), starter=True, kick=False)
    if s["engine"] == "vtwin":
        engine_vtwin(m, dict(es, chrome_oil=False), angles=(-38, 38), pushrods=False, oil_tank=False)
        port = (ex + 12, ey + 18)
    else:
        hd, port = engine_single4t(m, es, liquid=s["engine"] == "single4t_liquid")
    m.shell("CVT Case Shell", (ex + 4, ey + 1, 11), [(-14, -8, 6, 2.6, 2.6, 0.9), (0, -9, 8, 2.8, 2.8, 0.9), (12, -7, 5, 2.6, 2.6, 0.9)], DARK,
            region=ENGINE, part="CVT Cover")
    m.tube("Header Pipe", [(port[0], port[1], -4), (port[0] + 3, port[1] - 6, -8), (ex - 6, ey + 10, -16), (xr - 4, top_f - 10, -20)], 3.4, SILVER,
           region=ENGINE, part="Exhaust Headers")
    m.rnd("Muffler Can", (xr - 12, top_f - 10, -20), 7, 20, (0.25, 0.25, 0.26), axis="x", region=ENGINE, part="Muffler")
    if s["engine"] == "vtwin":  # (the liquid single brings its own radiator)
        m.box("Radiator Core", (hx0 - 6, top_f - 10, 0), (2.4, 12, 2 * W - 50), DARK, region=ENGINE, finish=GRILLE, part="Radiator")
        m.tube("Coolant Hose", [(hx0 - 7, top_f - 14, 6), (ex + 10, ey + 12, 6)], 2, BLACK, region=ENGINE, part="Coolant Hoses")
    m.box("Battery Box", (sx - 1, fy + 8, -W + 20), (8, 9, 7), BLACK, region=ENGINE, edge=1, part="Battery")
    m.box("Fuel Tank Body", (sx - 1, fy + 9, W - 22), (16, 12, 12), (0.85, 0.85, 0.80), region=ENGINE, edge=2.5, part="Fuel Tank")
    m.box("Skid Plate Body", (0, G + 11, 0), (2 * R + 40, 1.4, 30), DARK, region=GEAR, finish=5, part="Skid Plate")
    m.box("Rear Hitch Receiver", (xr - R - 8, G + 20, 0), (8, 3.2, 3.2), fc, region=GEAR, hitch=True, part="Rear Hitch")
    m.s, m.top_f = s, top_f
    m.cage = (cf, cr, cy, W, hx0, hx1, sx, sy)
    return m


def sxs_upgrades(m, *, sport=False):
    s, top_f = m.s, m.top_f
    cf, cr, cy, W, hx0, hx1, sx, sy = m.cage
    xf, xr, R = s["axf"], s["axr"], s["R"]
    ups = []
    m.box("Roof Panel", ((cf - 22 + cr + 6) / 2, cy + 2.6, 0), ((cf - 22) - (cr + 6) + 6, 2.2, 2 * W - 8), (0.15, 0.15, 0.16), region=BODY, edge=1,
          part="Roof")
    m.box("Windshield Glass", (cf - 11, (top_f + cy) / 2 + 2, 0), (1.0, cy - top_f - 6, 2 * W - 16), GLASS, region=BODY, finish=GLASSF,
          rot=(0, 0, 36), edge=0.5, part="Windshield")
    for sgn, side in ((1, "Left"), (-1, "Right")):
        m.box(f"{side} Half Door", (sx + 4, sy - 2, sgn * (W - 2.5)), (32, 22, 1.6), region=BODY, moves=2, move_amount=60,
              paint=s["plastics"] is None, color=s["plastics"] or (0.7, 0.7, 0.7), part="Doors")
    m.box("Light Bar Body", (cf - 22, cy + 4, 0), (3, 3, 40), BLACK, region=BODY, part="Light Bar")
    for j in range(8):
        m.box(f"Light Bar LED {j + 1}", (cf - 20.4, cy + 4, (j - 3.5) * 4.8), (0.4, 2, 3.6), LAMP, region=BODY, finish=LIGHT, part="Light Bar")
    m.box("Winch Drum Body", (hx0 + 4, G + 22, 0), (6, 6, 15), BLACK, region=BODY, edge=1.5, part="Winch")
    m.rnd("Winch Drum Cable", (hx0 + 4, G + 22, 0), 4.6, 10, (0.75, 0.75, 0.72), axis="z", region=BODY, part="Winch")
    m.box("Winch Fairlead", (hx0 + 8, G + 22, 0), (1.6, 3, 7), SILVER, region=BODY, part="Winch")
    ups += ["Roof", "Windshield", "Doors", "Light Bar", "Winch"]
    if not sport:
        pw = 2 * (s["tf"] + s["wf"] / 2 + 6)
        for j, (dx, dy, ang) in enumerate(((0, 4, 30), (1.6, 10, 8), (0.4, 16, -18))):
            m.box(f"Plow Blade {j + 1}", (hx0 + 22 + dx, G + dy + 2, 0), (2.4, 6.6, pw), (0.15, 0.15, 0.16), region=BODY, rot=(0, 0, ang), edge=0.6,
                  part="Snow Plow")
        for sgn in (1, -1):
            m.tube(f"Plow Arm {'LR'[sgn < 0]}", [(xf - 10, G + 12, sgn * 10), (hx0 + 20, G + 12, sgn * 16)], 2.8, BLACK, region=BODY, part="Snow Plow")
        if s["bed"]:
            bx0 = cr - 4
            m.tube("Dump Ram", [(bx0 - 8, G + 18, 0), (bx0 - 18, top_f, 0)], 3.6, (0.15, 0.15, 0.16), region=BODY, part="Power Dump Bed")
            m.rnd("Dump Ram Rod", (bx0 - 19, top_f + 1, 0), 1.8, 4, CHROME, region=BODY, part="Power Dump Bed")
            ups.append("Power Dump Bed")
        ups.append("Snow Plow")
    else:  # sport: racing buckets, long-travel arms (the front arms, longer and silver)
        for sgn, side in ((1, "Left"), (-1, "Right")):
            m.shell(f"{side} Racing Bucket", (0, 0, sgn * 18), [(sx + 12, sy - 8, sy + 2, 10, 9, 1.0), (sx - 6, sy - 9, sy + 3, 11, 10, 1.0),
                                                                 (sx - 16, sy - 4, sy + 28, 11, 10, 1.0), (sx - 19, sy, sy + 30, 10, 9, 1.0)],
                    (0.12, 0.12, 0.13), region=BODY, part="Racing Seats", finish=12)
        ups.append("Racing Seats")
    for c in CORNERS:
        z = (s["tf"] if "Front" in c else s["tr"]) * (1 if c.startswith("Left") else -1)
        x = xf if "Front" in c else xr
        w = s["wf"] if "Front" in c else s["wr"]
        wheel4(m, c, x, G + R, z, R + 1.0, w + 1, s["rim"], rim=s["rim_color"], style=s["rim_style"], out=1 if z > 0 else -1, tread="mud",
               part=f"_mud_rim_{c}", tyre_part=f"{c} Mud Tire")
    m.pieces = [p for p in m.pieces if not p.get("part", "").startswith("_mud_rim_")]
    ups += [f"{c} Mud Tire" for c in CORNERS]
    m.tube("Brush Guard Hoop", [(hx0 + 2, G + 20, 20), (hx0 + 10, G + 24, 18), (hx0 + 11, G + 42, 16), (hx0 + 8, G + 48, 10), (hx0 + 8, G + 48, -10),
                                (hx0 + 11, G + 42, -16), (hx0 + 10, G + 24, -18), (hx0 + 2, G + 20, -20)], 3.2, BLACK, region=BODY, part="Brush Guard")
    ups.append("Brush Guard")
    mf = [p for p in m.pieces if p.get("part") == "Muffler"]
    if mf:
        m0 = mf[0]
        m.rnd("Slip-on Can", (m0["pos"][0] - 2, m0["pos"][1] + 1, m0["pos"][2]), 6.5, 22, (0.12, 0.12, 0.13), axis="x", region=ENGINE, finish=12,
              part="Slip-on Exhaust")
        ups.append("Slip-on Exhaust")
    ab = [p for p in m.pieces if (p.get("part") or p["name"]) == "Air Cleaner"]
    if ab:  # a red pod filter in place of the airbox, as the quads
        p0 = ab[0]
        m.rnd("Pod Filter", (p0["pos"][0] + 2, p0["pos"][1], p0["pos"][2] - 6), 5.5, 8, (0.75, 0.12, 0.10), axis="z", region=ENGINE, finish=1,
              part="Performance Air Filter")
        ups.append("Performance Air Filter")
    return ups


def sxs_rules(m, ups):
    swaps = [("Muffler", ["Slip-on Exhaust"]), ("Air Cleaner", ["Performance Air Filter"]), ("Front Bumper", ["Brush Guard"]), ("Bench Seat", ["Racing Seats"]),
             ("Seat Backs", ["Racing Seats"]), ("Skid Plate", ["Aluminum Skid Plates"])] + \
        [(f"{c} Tire", [f"{c} Mud Tire"]) for c in CORNERS]
    corners = CORNERS + (("Left Middle", "Right Middle") if m.s["six_wheel"] else ())
    deps = wheel_deps(corners) + [
        ("Hood", "remove", ["Front Fenders"]) and ("Front Fenders", "remove", ["Hood"]),
        ("Headlights", "remove", ["Hood"]), ("Grille", "remove", ["Front Bumper", "Brush Guard"]), ("Radiator", "remove", ["Grille", "Hood", "Coolant Hoses"]),
        ("Coolant Hoses", "attach", ["Radiator"]),
        ("Dash", "remove", ["Steering Wheel"]), ("Steering Column", "remove", ["Steering Wheel", "Dash", "Tie Rods"]),
        ("Steering Wheel", "attach", ["Steering Column"]),
        ("Bench Seat", "remove", ["Seat Backs"]), ("Battery", "remove", ["Bench Seat", "Racing Seats"]),
        ("Fuel Tank", "remove", ["Bench Seat", "Racing Seats"]),
        ("Roll Cage", "remove", ["Roof", "Windshield", "Light Bar", "Side Nets", "Doors", "Seat Backs", "Racing Seats"]),
        ("Roof", "attach", ["Roll Cage"]), ("Windshield", "attach", ["Roll Cage"]), ("Light Bar", "attach", ["Roll Cage"]),
        ("Doors", "attach", ["Roll Cage"]), ("Side Nets", "attach", ["Roll Cage"]),
        ("Cargo Bed", "remove", ["Tailgate", "Power Dump Bed"]), ("Tailgate", "attach", ["Cargo Bed"]),
        ("Power Dump Bed", "attach", ["Cargo Bed"]),
        ("Rear Fenders", "remove", ["Cargo Bed", "Tail Lights"]), ("Tail Lights", "attach", ["Rear Fenders"]),
        ("Crankcase", "remove", ["Cargo Bed", "Cylinder", "CVT Cover", "Clutch Cover", "Stator Cover", "Starter Motor", "Oil Filter",
                                 "Front Drive Shaft", "Skid Plate", "Front Cylinder", "Rear Cylinder", "Primary Cover", "Cam Cover"]),
        ("Cylinder", "attach", ["Crankcase"]), ("Cylinder", "remove", ["Cylinder Head"]), ("Cylinder Head", "attach", ["Cylinder"]),
        ("Cylinder Head", "remove", ["Valve Cover", "Spark Plugs", "Exhaust Headers", "Carburetor", "Cargo Bed"]),
        ("Valve Cover", "attach", ["Cylinder Head"]), ("Spark Plugs", "attach", ["Cylinder Head"]),
        ("Carburetor", "remove", ["Air Cleaner", "Performance Air Filter"]), ("Air Cleaner", "attach", ["Carburetor"]), ("Air Cleaner", "remove", ["Cargo Bed"]),
        ("Performance Air Filter", "attach", ["Carburetor"]), ("Performance Air Filter", "remove", ["Cargo Bed"]),
        ("Muffler", "attach", ["Exhaust Headers"]), ("Slip-on Exhaust", "attach", ["Exhaust Headers"]),
        ("Exhaust Headers", "remove", ["Muffler", "Slip-on Exhaust"]),
        ("CVT Cover", "remove", ["Cargo Bed"]),
        ("Winch", "attach", ["Front Bumper", "Brush Guard"]), ("Front Bumper", "remove", ["Winch", "Snow Plow"]), ("Brush Guard", "remove", ["Winch", "Snow Plow"]),
        ("Front Differential", "remove", ["Left Front CV Axle", "Right Front CV Axle", "Front Drive Shaft", "Skid Plate"]),
        ("Rear Differential", "remove", ["Left Rear CV Axle", "Right Rear CV Axle"]),
        ("Front Brakes", "remove", ["Front Differential"]), ("Rear Brakes", "remove", ["Rear Differential"]),
        ("Sprockets", "remove", ["Chain"]), ("Chain", "attach", ["Rear Axle"]),
    ]
    for where in ("Front", "Rear"):
        for side in ("Left", "Right"):
            deps += [(f"{side} {where} A-Arms", "remove", [f"{side} {where} Wheel", f"{side} {where} CV Axle", f"{side} {where} Shock"]),
                     (f"{side} {where} Wheel", "attach", [f"{side} {where} A-Arms"]),
                     (f"{side} {where} CV Axle", "remove", [f"{side} {where} Wheel"])]
    deps += [("Left Front Shock", "remove", ["Hood"]), ("Right Front Shock", "remove", ["Hood"]),
             ("Left Rear Shock", "remove", ["Cargo Bed"]), ("Right Rear Shock", "remove", ["Cargo Bed"])]
    deps = [d for d in deps if isinstance(d, tuple)]
    import opencab  # the INTERIOR tab set (gauges, floor mats, seat covers, harness, sound bar)
    oc = opencab.add(m, "sxs")
    rules = add_rules(m, swaps + oc["swaps"], deps + oc["deps"], set(ups) | set(oc["ups"]), bolts=dict(SXS_BOLTS, **oc["bolts"]),
                      prices=oc["prices"])
    opencab.mark(m)
    return rules


SXS_BOLTS = dict(ATV_BOLTS, **{"Roll Cage": 8, "Cargo Bed": 4, "Hood": 2, "Dash": 4, "Bench Seat": 4, "Seat Backs": 4,
                               "Front Fenders": 4, "Rear Fenders": 4, "Side Nets": 4, "Grille": 2, "Tail Lights": 2, "Headlights": 2})
