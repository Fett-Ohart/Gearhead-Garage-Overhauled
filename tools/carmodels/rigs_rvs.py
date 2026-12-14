"""Motorhomes (kind "rv", ids 850-899: an engine, an INTERIOR tab). Run: python3 -I rigs_rvs.py <out> [stem]
64 game units a meter, +x front, +z the left (road) side; the entry door is on the right (curb) side.
A 24 ft Class C is about 470 units long: the longest that still fits the workshop, a lot space and the auction well
(30 ft Class A is the limit, tested Dec 2026)."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402
import kit  # noqa: E402
from kit import modernize, tally, lug_ring, group, brakes, shocks  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, lug_wheel, rules_with, dep_adder, save_kind  # noqa: E402
from rigs_campers import BIRCH, FORMICA, LINO, CUSHION, CURTAIN, CREAM  # noqa: E402

SILVER_GREY = (0.62, 0.63, 0.66)
COACH_WHITE = (0.94, 0.94, 0.92)

RV_PRICES = {
    "Generator": (150, 1400), "House Battery": (20, 160), "Coach Shell": (600, 5000), "Cab-Over": (200, 1600),
    "Coach Windows": (30, 300), "Bunk Window": (15, 160), "Rear Window": (15, 160), "Entry Door": (60, 500),
    "Screen Door": (10, 90), "Entry Step": (10, 120), "Awning": (40, 400), "Ladder": (15, 140), "Roof Vents": (8, 80),
    "Roof Air": (150, 1200), "Clearance Lights": (4, 50), "Coach Tail Lights": (8, 90), "Side Stripes": (10, 120),
    "Dinette": (40, 360), "Kitchen": (80, 700), "Bathroom": (80, 800), "Bunk": (30, 260), "Rear Bed": (40, 320),
    "Furnace": (40, 380), "Water Heater": (40, 380), "Water Tanks": (40, 360), "Frame": (200, 1400),
    "Leveling Jacks": (60, 500), "Propane Tank": (40, 320), "Dash": (20, 200), "Floor": (30, 300),
    "Curtains": (4, 40), "Inside Lights": (4, 50), "Fridge": (40, 420), "Left Rear Wheels": (40, 320),
    "Right Rear Wheels": (40, 320), "Mud Flaps": (5, 50),
}
INSIDE = ["Dinette", "Kitchen", "Bathroom", "Bunk", "Rear Bed", "Seats", "Steering Wheel", "Dash", "Floor",
          "Curtains", "Inside Lights", "Fridge"]


def class_c(name, *, L=468, W=152, cab_w=129, axf=173, wb=256, R=25, tw=16, yr=211, engine="v8_modern",
            coach=COACH_WHITE, stripe=SILVER_GREY, stripe2=(0.20, 0.35, 0.55), coach_round=0.12, rear_r=0,
            cabover=True, duals=True, stripes="sweep", grille_col=CHROME, ladder=True, roof_air=True,
            lamps="square", badge=(0.15, 0.25, 0.70), nose_drop=4, wood=None, cushion=None, mattress=(0.70, 0.62, 0.48)):
    """A modern Class C on a cutaway van: the van's nose, hood, doors and windshield, a square coach box behind and
    over the cab (the cab-over bunk with its window, rounded nose cap), a curb-side entry door with a step and an
    awning, coach windows, a rear ladder, roof vents and a roof air conditioner, dual rear wheels."""
    m = Model(name)
    m.engine = engine
    _wood = wood or BIRCH
    _cush = cushion or CUSHION
    xf, xr = L / 2, -L / 2
    axr = axf - wb
    s = tw + 4
    hw = cab_w / 2
    cw = W / 2                                # coach half width
    ys, yh, yb, yg = G + 24, G + 80, G + 88, G + 140
    xa = axf - R - ARCH
    xb = xa - 78                              # cab back (B pillar)
    xw = xa - 40                              # windshield top
    ycb = G + 62                              # coach floor (over the rear tires)
    yt = G + yr
    prof = Profile(xf=xf, xr=xb, hw=hw, ys=ys, yb=yh, xa=xa, xc=xb, nose_drop=nose_drop, hood_curve=1.5, nose_r=10,
                   nose_flat=0.6, tail_r=3, tail_flat=0.9, lean=1.0, y_wide=ys + 0.3 * (yb - ys))
    belt = lambda x: yb
    # ---------------- the van cab (cutaway) ----------------
    m.span("Engine Bay", "Box", xa, axf + R + ARCH, ys, yh - 1, -(hw - s), hw - s, paint=True, color=coach)
    m.span("Cab Floor", "Box", xb - 2, xa, ys, yb, -(hw - s), hw - s, paint=True, color=coach)
    end_shell(m, "Front End", prof, axf + R + ARCH, front=True, tuck=2.0, rnd=0.12, paint=True, color=coach)
    side_panel(m, "Front Fender", xa, axf + R + ARCH, prof, depth=s, cuts=[(axf, G + R, R + 3)], paint=True, color=coach)
    side_panel(m, "Front Door", xb, xa, prof, top=belt, depth=s, paint=True, c=2.5, color=coach)
    wheel_arch(m, "Front Wheel", axf, R, prof, hw - s, part="Front Fender", lip=2.6)
    lid_shell(m, "Hood", prof, xa, xf - 0.8, rise=3, crown=6, inset=2, color=coach)
    m.span("Cowl", "Box", xa - 4, xa + 6, yh, yb, -(hw - 2), hw - 2, color=BLACK, finish=GRILLE)
    gz = lambda y: prof.side_z(y) - 2.5
    secs = []
    for u in (0.0, 0.34, 0.67, 1.0):
        x = xa + (xw - xa) * u
        t = yb + 0.6 + (yg + 0.8 - yb - 0.6) * min(1.0, u + 0.16 * u * (1 - u))
        secs.append((x, yb - 2, t, gz(yb - 2), gz(t), 0.06))
    shell(m, "Windshield", secs, color=GLASS, finish=GLASSF)
    shell(m, "Side Windows", [(xb + 4, yb - 2, yg + 1, gz(yb - 2), gz(yg + 1), 0.06), (xw, yb - 2, yg + 1, gz(yb - 2),
                                                                                  gz(yg + 1), 0.06)],
          smooth=False, color=GLASS, finish=GLASSF)
    zt = prof.side_z(yg)
    shell(m, "Cab Roof", [(xb - 2, yg - 1, yg + 5, zt + 0.8, zt - 3, 1.0), (xw + 1.5, yg - 1, yg + 3, zt - 0.7, zt - 4.5, 1.0)],
          paint=True, color=coach)
    bar3d_pair(m, "A Pillar", (xa - 1, yb + 0.3, gz(yb) + 0.5), (xw + 0.5, yg + 0.8, gz(yg) + 0.5), 4, 2.2, paint=True,
               color=coach)
    yt_n = prof.top(xf)
    gw_ = {"square": 30, "round": 24, "wide": 18, "small": 22}[lamps]
    front(m, prof, "Grille", -gw_, gw_, yt_n - 19, yt_n - 2, proud=0.8, pair=False, color=grille_col, finish=GRILLE)
    x0, _ = prof.end_x(0)
    if badge:
        m.add("Grille Badge", "Round", (x0 + 1.4, yt_n - 10.5, 0), (4, 1, 16), color=badge, rot=(0, 0, 90),
              part="Grille")
    if lamps == "round":
        # 1970s: big round lamps in chrome bezels
        for side, sz in (("Left", 1), ("Right", -1)):
            zc = sz * 40
            xl, _ = prof.end_x(abs(zc))
            m.add(f"{side} Headlight", "Round", (xl + 0.9, yt_n - 10, zc), (13, 1.6, 13), WHITE, finish=LIGHT,
                  rot=(0, 0, 90))
            m.add(f"{side} Headlight Bezel", "Round", (xl + 0.4, yt_n - 10, zc), (16, 1.2, 16), CHROME,
                  rot=(0, 0, 90), part="Headlights")
        front(m, prof, "Turn Signal", 50, 60, yt_n - 15, yt_n - 6, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    elif lamps == "wide":
        # sloped European nose: long thin lamps, a slot grille
        front(m, prof, "Headlight", 20, 50, yt_n - 10, yt_n - 3, proud=0.9, color=WHITE, finish=LIGHT)
        front(m, prof, "Turn Signal", 50, 60, yt_n - 10, yt_n - 3, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    elif lamps == "small":
        front(m, prof, "Headlight", 24, 40, yt_n - 16, yt_n - 5, proud=0.9, color=WHITE, finish=LIGHT)
        front(m, prof, "Turn Signal", 24, 40, yt_n - 21, yt_n - 17, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    else:
        front(m, prof, "Headlight", 32, 52, yt_n - 17, yt_n - 4, proud=0.9, color=WHITE, finish=LIGHT)
        front(m, prof, "Turn Signal", 52, 61, yt_n - 17, yt_n - 4, proud=0.7, depth=2.5, color=AMBER, finish=LIGHT)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 10, depth=7, wrap=5, rnd=0.3, out=1.5, color=CHROME)
    zm = prof.side_z(yb + 16)
    m.pair_at("Mirror", "Box", (xa - 14, yb + 16, zm + 9), (5, 22, 14), color=BLACK, part=None)
    for side in ("Left", "Right"):
        for p in m.pieces:
            if p["name"] == f"{side} Mirror":
                p["part"] = f"{side} Front Door"
    sc = engine_scale(ys, yh)
    d = m.drivetrain(axf - 10, ys + 2, axr, 40, xb + 34, ys + 30, 30, rwd=True, scale=sc, x_tail=xr + 40)
    door_handles(m, [("Front Door", xb, xa)], yb - 8, prof.side_z(yb - 8) - 0.3, color=BLACK)
    wipers(m, xa, yh + 3, hw - 8)
    m.span("Dash Top", "Box", xa - 16, xa - 2, yb - 8, yb + 2, -(hw - 8), hw - 8, color=(0.20, 0.20, 0.22), part="Dash")

    # ---------------- the coach ----------------
    # main box: from the cab back to the rear, over the rear wheels; the cab-over runs forward over the cab roof
    xn = xw + 14                                  # cab-over nose
    ybo = yg + 8                                  # cab-over bottom
    box = []
    if rear_r:
        for k in range(7):
            a = math.radians(90 * k / 6)
            x = xr + rear_r * (1 - math.sin(a))
            dy = rear_r * (1 - math.cos(a))
            box.append((x if k else xr + 0.01, ycb + dy * 0.3, yt - dy * 0.8, cw - dy * 0.15, cw - 3 - dy * 0.2,
                        coach_round))
        box.append((xb - 3, ycb, yt, cw, cw - 3, coach_round))
        shell(m, "Coach Box", box, smooth=True, paint=True, color=coach, part="Coach Shell")
    else:
        for x, r in ((xr, 0.0), (xr + 2, 0.0), (xb - 3, 0.0)):
            box.append((x, ycb, yt - (3 if r else 0), cw, cw - 3, coach_round))
        shell(m, "Coach Box", box, smooth=False, paint=True, color=coach, part="Coach Shell")
    over = []
    if cabover:
        for u in (0.0, 0.3, 0.55, 0.75, 0.9, 1.0):
            x = xb - 3 + (xn - xb + 3) * u
            k = u ** 2.2
            over.append((x, ybo + 10 * k, yt - 14 * k ** 1.5, cw - 8 * k, cw - 3 - 10 * k,
                         max(coach_round, 0.12) + 0.5 * k))
        shell(m, "Cab-Over Shell", over, paint=True, color=coach, part="Cab-Over")
        m.add("Bunk Window", "Box", (xn - 3, (ybo + yt) / 2 + 2, 0), (2, 18, 60), GLASS, finish=GLASSF, region=BODY,
              rot=(0, 0, 70), edge=0.8, steps=2, smooth=True)
    else:
        # no bunk over the cab: a sloped fiberglass fairing from the cab roof up to the coach roof
        for u in (0.0, 0.5, 1.0):
            x = xb - 3 + (xw - 4 - xb + 3) * u
            over.append((x, yg - 2 + (0 if u < 1 else 0), yt - (yt - yg - 6) * u ** 1.4, cw - 10 * u, cw - 3 - 14 * u,
                         0.3 + 0.3 * u))
        shell(m, "Cab Fairing", over, paint=True, color=coach, part="Cab-Over")
    # lower skirt with the rear wheel well
    yk = G + 30
    pts = [(xr + 2, yk), (axr - R - 8, yk)]
    pts += [(axr + (R + 6) * math.cos(math.radians(a)), G + R + (R + 6) * math.sin(math.radians(a)))
            for a in range(180, -1, -15)]
    pts += [(axr + R + 8, yk), (xb - 3, yk), (xb - 3, ycb + 2), (xr + 2, ycb + 2)]
    for side, sz in (("Left", 1), ("Right", -1)):
        m.outline(f"{side} Coach Skirt", pts, sz * (cw - 3) if sz > 0 else -cw, sz * cw if sz > 0 else -(cw - 3),
                  paint=True, color=coach, region=BODY, part="Coach Shell")
        zs0 = sz * (cw - 0.2) if sz > 0 else -(cw + 0.8)
        zs1 = sz * (cw + 0.8) if sz > 0 else -(cw - 0.2)
        if stripes == "wave":
            # our own wave: a band that dips over the rear wheel and climbs to the cab-over
            pts = [(xr + 6 + (xb - xr - 12) * k / 12, G + 92 + 10 * math.sin(k / 12 * math.pi * 1.5) + 18 * (k / 12) ** 2)
                   for k in range(13)]
            pts += [(x, y + 9) for x, y in reversed(pts)]
            m.outline(f"{side} Stripe", pts, zs0, zs1, color=stripe, region=BODY, part="Side Stripes")
            pts2 = [(x, y - 5) for x, y in pts[:13]] + [(x, y - 11) for x, y in reversed(pts[:13])]
            m.outline(f"{side} Stripe Thin", pts2, zs0, zs1, color=stripe2, region=BODY, part="Side Stripes")
            continue
        if stripes == "bands":
            for k, (yy, col) in enumerate(((G + 74, stripe), (G + 80, stripe2), (G + 86, (0.90, 0.55, 0.15)))):
                m.outline(f"{side} Stripe {k + 1}", [(xr + 6, yy), (xb - 6, yy), (xb - 6, yy + 4), (xr + 6, yy + 4)],
                          zs0, zs1, color=col, region=BODY, part="Side Stripes")
            continue
        # the sweeping side stripes (our own simple design: two bands rising toward the front)
        m.outline(f"{side} Stripe", [(xr + 6, G + 70), (xb - 40, G + 70), (xb - 6, G + 98), (xb - 6, G + 108),
                                     (xb - 46, G + 78), (xr + 6, G + 78)],
                  sz * (cw - 0.2) if sz > 0 else -(cw + 0.8), sz * (cw + 0.8) if sz > 0 else -(cw - 0.2),
                  color=stripe, region=BODY, part="Side Stripes")
        m.outline(f"{side} Stripe Thin", [(xr + 6, G + 82), (xb - 50, G + 82), (xb - 6, G + 116), (xb - 6, G + 120),
                                          (xb - 54, G + 85), (xr + 6, G + 85)],
                  sz * (cw - 0.2) if sz > 0 else -(cw + 0.8), sz * (cw + 0.8) if sz > 0 else -(cw - 0.2),
                  color=stripe2, region=BODY, part="Side Stripes")
    # coach windows: left side two, right side one plus the entry door
    for side, sz, wins in (("Left", 1, ((xr + 50, xr + 96), (xb - 120, xb - 64))),
                           ("Right", -1, ((xr + 50, xr + 96),))):
        for k, (a, b2) in enumerate(wins):
            m.add(f"{side} Coach Window {k + 1}", "Box", ((a + b2) / 2, G + 140, sz * (cw + 0.3)), (b2 - a, 30, 1.6),
                  (0.18, 0.22, 0.26), finish=GLASSF, region=BODY, part="Coach Windows", edge=1.5, steps=2, smooth=True)
            m.add(f"{side} Coach Window {k + 1} Curtain", "Box", ((a + b2) / 2, G + 150, sz * (cw - 3)),
                  (b2 - a - 4, 12, 1), CURTAIN, region=BODY, part="Curtains")
    m.add("Rear Window", "Box", (xr - 0.3, G + 146, 0), (1.6, 22, 60), (0.18, 0.22, 0.26), finish=GLASSF,
          region=BODY, edge=1.2, steps=2, smooth=True)
    dx = xb - 60
    m.add("Entry Door Panel", "Box", (dx, (ycb + G + 178) / 2 - 8, -(cw + 0.4)), (36, G + 178 - ycb + 14, 1.6), coach,
          paint=True, region=BODY, part="Entry Door", edge=0.8, steps=2, smooth=True)
    m.add("Entry Door Window", "Box", (dx, G + 150, -(cw + 1.3)), (22, 24, 1), (0.18, 0.22, 0.26), finish=GLASSF,
          region=BODY, part="Entry Door")
    m.add("Entry Door Handle", "Box", (dx - 14, G + 112, -(cw + 1.8)), (5, 3, 1.2), CHROME, region=BODY,
          part="Entry Door")
    m.add("Screen Door Frame", "Box", (dx, (ycb + G + 178) / 2 - 8, -(cw + 2.6)), (34, G + 178 - ycb + 10, 1), ALU,
          region=BODY, part="Screen Door")
    m.add("Entry Step Tread", "Box", (dx, ycb - 22, -(cw + 6)), (30, 2, 12), ALU, finish=GRILLE, region=BODY,
          part="Entry Step")
    m.add("Awning Case", "Round", (dx - 50, yt - 10, -(cw + 4)), (7, 200, 7), (0.90, 0.90, 0.90), region=BODY,
          rot=(0, 0, 90), part="Awning")
    m.add("Awning Arm Front", "Box", (dx - 50 + 96, (ycb + yt) / 2, -(cw + 1.5)), (3, yt - ycb - 14, 2),
          (0.85, 0.85, 0.85), region=BODY, part="Awning")
    m.add("Awning Arm Rear", "Box", (dx - 50 - 96, (ycb + yt) / 2, -(cw + 1.5)), (3, yt - ycb - 14, 2),
          (0.85, 0.85, 0.85), region=BODY, part="Awning")
    # roof: vents, air conditioner, ladder at the back
    for k, x in enumerate((xr + 60, xb - 60)):
        m.add(f"Roof Vent {k + 1}", "Box", (x, yt + 2, 18 * (1 if k else -1)), (22, 4, 22), (0.88, 0.88, 0.85),
              region=BODY, part="Roof Vents", edge=1, steps=1)
    if roof_air:
        m.add("Roof Air Shroud", "Box", ((xr + xb) / 2, yt + 9, 0), (54, 18, 44), (0.92, 0.92, 0.90), region=BODY,
              part="Roof Air", edge=6, steps=3, smooth=True)
    if ladder:
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Ladder Rail", "Box", (xr - 3, (ycb + yt) / 2 + 6, cw - 34 + sz * 9), (2, yt - ycb + 10, 2), ALU,
                  region=BODY, part="Ladder")
        for k in range(9):
            m.add(f"Ladder Rung {k + 1}", "Round", (xr - 3, ycb + 8 + k * 16, cw - 34), (2, 18, 2), ALU, region=BODY,
                  rot=(90, 0, 0), part="Ladder")
    # lights: coach clearance lamps up top front and back, big tail lamps
    for side, sz in (("Left", 1), ("Right", -1)):
        for k, x in enumerate((xn + 2, xr + 1)):
            m.add(f"{side} Clearance Lamp {k + 1}", "Box", (x - (3 if k == 0 else 0), yt - 6 - (10 if k == 0 else 0),
                                                              sz * (cw - 10)), (3, 4, 6), AMBER if k == 0 else RED,
                  finish=LIGHT, region=BODY, part="Clearance Lights")
        m.add(f"{side} Coach Tail Light", "Box", (xr - 0.8, G + 84, sz * (cw - 7)), (1.6, 34, 10), RED, finish=LIGHT,
              region=BODY, part="Coach Tail Lights", edge=0.6, steps=1)
    m.span("Rear Bumper", "Box", xr - 8, xr - 1, ycb - 30, ycb - 20, -(cw - 6), cw - 6, color=CHROME, edge=2, steps=2,
           smooth=True)

    # ---------------- running gear ----------------
    for side, sz in (("Left", 1), ("Right", -1)):
        m.span(f"{side} Frame Rail", "Box", xr + 6, xa, ys - 4, ys + 6, sz * 26, sz * 32, color=BLACK, region=GEAR,
               part="Frame")
    zf = hw - s / 2
    lug_wheel(m, "Left Front Wheel", axf, zf, 2 * R, tw)
    lug_wheel(m, "Right Front Wheel", axf, -zf, 2 * R, tw)
    if duals:
        lug_wheel(m, "Left Rear Wheels", axr, cw - 12, 2 * R, tw, inner=cw - 12 - tw - 1)
        lug_wheel(m, "Right Rear Wheels", axr, -(cw - 12), 2 * R, tw, inner=-(cw - 12 - tw - 1))
    else:
        lug_wheel(m, "Left Rear Wheels", axr, cw - 6 - tw / 2, 2 * R, tw)
        lug_wheel(m, "Right Rear Wheels", axr, -(cw - 6 - tw / 2), 2 * R, tw)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Mud Flap", "Box", (axr - R - 8, G + 20, sz * (cw - 18)), (1.5, 28, 30), RUBBER, region=GEAR,
              part="Mud Flaps")
    for k, (x, sz) in enumerate(((xr + 20, 1), (xr + 20, -1), (xb + 20, 1), (xb + 20, -1))):
        m.add(f"Leveling Jack {k + 1}", "Round", (x, ys - 8, sz * 34), (6, 20, 6), (0.85, 0.75, 0.10), region=GEAR,
              part="Leveling Jacks")
    m.add("Propane Tank Body", "Round", ((axr + xb) / 2, ys - 2, -(cw - 30)), (22, 50, 22), (0.90, 0.90, 0.88),
          region=GEAR, rot=(0, 0, 90), part="Propane Tank", smooth=True)
    m.span("Fresh Water Tank", "Box", axr + 34, axr + 80, ys - 10, ys + 6, -14, 22, color=(0.85, 0.85, 0.80),
           region=GEAR, part="Water Tanks", edge=2, steps=1)
    m.span("Gray Water Tank", "Box", axr - 70, axr - 34, ys - 10, ys + 4, -24, 24, color=(0.15, 0.15, 0.16),
           region=GEAR, part="Water Tanks", edge=2, steps=1)

    # ---------------- systems (ENGINE tab): generator, house battery, furnace, water heater ----------------
    m.span("Generator Case", "Box", xb - 34, xb - 6, ys - 6, ys + 18, -(cw - 2), -(cw - 34), color=(0.85, 0.85, 0.83),
           region=ENGINE, part="Generator", edge=2, steps=1)
    m.add("Generator Door Grille", "Box", (xb - 20, ys + 6, -(cw - 1.4)), (22, 18, 1), BLACK, finish=GRILLE,
          region=ENGINE, part="Generator")
    m.span("House Battery Box", "Box", xb + 6, xb + 26, ys - 8, ys + 6, 34, 52, color=BLACK, region=ENGINE,
           part="House Battery", edge=1.5, steps=1)
    m.add("Furnace Vent", "Box", (xr + 120, ycb + 20, -(cw + 0.4)), (14, 10, 1), (0.88, 0.88, 0.85), region=ENGINE,
          part="Furnace")
    m.add("Furnace Unit", "Box", (xr + 120, ycb + 20, -(cw - 12)), (22, 18, 20), DARK, region=ENGINE, part="Furnace")
    m.add("Water Heater Door", "Box", (xr + 150, ycb + 20, -(cw + 0.4)), (16, 16, 1), (0.88, 0.88, 0.85),
          region=ENGINE, part="Water Heater")
    m.add("Water Heater Tank", "Round", (xr + 150, ycb + 20, -(cw - 12)), (16, 18, 16), WHITE, region=ENGINE,
          rot=(90, 0, 0), part="Water Heater")

    # ---------------- inside (INTERIOR tab) ----------------
    yf = ycb + 2
    m.span("Coach Floor", "Box", xr + 4, xb - 4, ycb - 1, yf, -(cw - 4), cw - 4, color=LINO, region=BODY, part="Floor")
    # cab-over bunk mattress
    if cabover:
        m.span("Bunk Base", "Box", xn - 20, xb - 6, ybo + 1, ybo + 5, -(cw - 8), cw - 8, color=_wood, region=BODY, part="Bunk")
        m.span("Bunk Mattress", "Box", xn - 18, xb - 8, ybo + 5, ybo + 12, -(cw - 10), cw - 10, color=(0.35, 0.45, 0.65),
               region=BODY, part="Bunk", edge=2, steps=1)
    # dinette on the left behind the cab
    m.span("Dinette Bench Front", "Box", xb - 30, xb - 8, yf, yf + 20, 8, cw - 6, color=_cush, region=BODY,
           part="Dinette", edge=1.5, steps=1)
    m.span("Dinette Bench Rear", "Box", xb - 92, xb - 70, yf, yf + 20, 8, cw - 6, color=_cush, region=BODY,
           part="Dinette", edge=1.5, steps=1)
    m.span("Dinette Back Front", "Box", xb - 12, xb - 8, yf + 20, yf + 44, 8, cw - 6, color=_cush, region=BODY,
           part="Dinette", edge=1.5, steps=1)
    m.span("Dinette Back Rear", "Box", xb - 92, xb - 88, yf + 20, yf + 44, 8, cw - 6, color=_cush, region=BODY,
           part="Dinette", edge=1.5, steps=1)
    m.span("Dinette Table", "Box", xb - 66, xb - 34, yf + 30, yf + 32, 12, cw - 8, color=FORMICA, region=BODY,
           part="Dinette", edge=0.6, steps=1)
    # kitchen on the right behind the entry door: counter, sink, stove, fridge
    kx0, kx1 = xr + 110, xr + 176
    m.span("Kitchen Counter", "Box", kx0, kx1, yf, yf + 38, -(cw - 4), -(cw - 30), color=_wood, region=BODY,
           part="Kitchen")
    m.span("Kitchen Top", "Box", kx0 - 1, kx1 + 1, yf + 38, yf + 40, -(cw - 3), -(cw - 31), color=FORMICA, region=BODY,
           part="Kitchen")
    m.add("Kitchen Sink", "Box", (kx0 + 16, yf + 39.6, -(cw - 16)), (16, 1.4, 14), ALU, region=BODY, part="Kitchen")
    m.add("Kitchen Stove", "Box", (kx1 - 16, yf + 40.6, -(cw - 16)), (18, 1.4, 16), BLACK, region=BODY, part="Kitchen")
    m.span("Fridge Body", "Box", kx1 + 2, kx1 + 28, yf, yf + 80, -(cw - 4), -(cw - 30), color=(0.88, 0.88, 0.86),
           region=BODY, part="Fridge", edge=1.5, steps=1)
    m.span("Overhead Lockers", "Box", xr + 100, xb - 10, yt - 34, yt - 12, cw - 22, cw - 4, color=_wood, region=BODY,
           part="Kitchen")
    # bathroom at the back right: walls, toilet, shower
    m.span("Bath Wall", "Box", xr + 96, xr + 100, yf, yt - 6, -(cw - 4), -6, color=CREAM, region=BODY, part="Bathroom")
    m.add("Toilet Bowl", "Round", (xr + 80, yf + 9, -(cw - 18)), (16, 18, 14), WHITE, region=BODY, part="Bathroom")
    m.add("Toilet Tank", "Box", (xr + 72, yf + 26, -(cw - 18)), (5, 14, 14), WHITE, region=BODY, part="Bathroom")
    m.span("Shower Pan", "Box", xr + 50, xr + 70, yf, yf + 4, -(cw - 4), -(cw - 34), color=WHITE, region=BODY,
           part="Bathroom")
    # rear bed across the back left
    m.span("Rear Bed Base", "Box", xr + 4, xr + 74, yf, yf + 22, 4, cw - 4, color=_wood, region=BODY, part="Rear Bed")
    m.span("Rear Mattress", "Box", xr + 5, xr + 73, yf + 22, yf + 30, 5, cw - 5, color=mattress,
           region=BODY, part="Rear Bed", edge=2, steps=1)
    m.add("Coach Ceiling Lamp 1", "Round", (xb - 50, yt - 5, 0), (12, 3, 12), (1.0, 0.95, 0.75), finish=LIGHT,
          region=BODY, part="Inside Lights")
    m.add("Coach Ceiling Lamp 2", "Round", (xr + 130, yt - 5, 0), (12, 3, 12), (1.0, 0.95, 0.75), finish=LIGHT,
          region=BODY, part="Inside Lights")

    # ---------------- parts, bolts, rules ----------------
    group(m, {"Left Headlight": "Headlights", "Right Headlight": "Headlights", "Left Turn Signal": "Headlights",
              "Right Turn Signal": "Headlights", "Wiper*": "Windshield"})
    g = dict(kind="rv", axf=axf, axr=axr, R=R, tw=tw, wz=zf, ys=ys, yb=yb, hw=hw, core=hw - s,
             doors=["Left Front Door", "Right Front Door"], bolted_panels=["Left Front Fender", "Right Front Fender"],
             bolt_counts={}, extra_bolts={})
    brakes(m, g)
    shocks(m, g)
    frame(m, "Engine Bay", "Cab Floor", "Front End", "Cowl", "Cab Roof", "Left A Pillar", "Right A Pillar",
          "Left Frame Rail", "Right Frame Rail")
    bc = g["bolt_counts"]
    bc.update({"Generator": 4, "House Battery": 2, "Coach Shell": 0, "Cab-Over": 0, "Coach Windows": 3,
               "Bunk Window": 2, "Rear Window": 2, "Entry Door": 3, "Screen Door": 2, "Entry Step": 2, "Awning": 4,
               "Ladder": 4, "Roof Vents": 4, "Roof Air": 4, "Clearance Lights": 2, "Coach Tail Lights": 4,
               "Side Stripes": 0, "Dinette": 4, "Kitchen": 6, "Bathroom": 4, "Bunk": 2, "Rear Bed": 4, "Furnace": 2,
               "Water Heater": 2, "Water Tanks": 4, "Frame": 0, "Leveling Jacks": 4, "Propane Tank": 2, "Dash": 2,
               "Floor": 0, "Curtains": 0, "Inside Lights": 2, "Fridge": 2, "Mud Flaps": 2, "Headlights": 4,
               "Grille": 2, "Hood": 2})
    for w in ("Left Front Wheel", "Right Front Wheel"):
        g["extra_bolts"][w] = lambda mm, part: lug_ring(mm, part, 8)
    for w in ("Left Rear Wheels", "Right Rear Wheels"):
        g["extra_bolts"][w] = lambda mm, part: lug_ring(mm, part, 8)
    modernize(m)
    import rvkit; rvkit.trans_and_tank(m, axf - 10, ys + 2, sc, axr, R, W / 2)
    rules = rules_with(m, g, RV_PRICES)
    dep = dep_adder(rules)
    for s_ in ("Left", "Right"):
        dep(f"{s_} Rear Wheels", "attach", [f"{s_} Rear Brake"])
        dep(f"{s_} Rear Brake", "remove", [f"{s_} Rear Wheels"])
    dep("Screen Door", "attach", ["Entry Door"])
    dep("Entry Door", "remove", ["Screen Door"])
    dep("Rear Axle", "remove", ["Left Rear Wheels", "Right Rear Wheels"])
    m.rules = rules
    return m


def ford_e350_class_c():
    """2005 Ford E-350 Class C, 24 ft: the Super Duty van nose with its chrome grille, a square white coach over and
    behind the cab with a rounded cab-over nose, gray and blue side stripes of our own, a roof air conditioner, a rear
    ladder, an awning over the curb-side door, dual rear wheels."""
    return class_c("2005 Ford E-350 Class C", engine="v8_modern")


INSIDE = sorted(set(INSIDE) | set(__import__("rvkit").INSIDE))
from rv_specs import RV_BUILDERS  # noqa: E402

# ids 850+k in this order: never reorder, only append (saves refer to the ids)
RVS = [("ford_e350_class_c", ford_e350_class_c)] + RV_BUILDERS


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in RVS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "rv", INSIDE)
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
