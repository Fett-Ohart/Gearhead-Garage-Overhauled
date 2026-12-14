"""Holiday vehicles (Fett's holiday picks, 2026-12-13): seasonal cars that come in only around their holiday and star in
the holiday story arcs (data/story/holidays.json). Run: python3 -I cars_holiday.py <out dir>
Shipped by ship_holiday.py (save ids 400-419, set "holiday", "months" for the season).
Scale: 64 game units per meter; real lengths, widths, heights and wheelbases."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
import kit  # noqa: E402
from kit import finish_car  # noqa: E402

CURTAIN = (0.34, 0.06, 0.10)  # deep burgundy velvet
CREAM = (0.90, 0.86, 0.76)
PURPLE_GLOW = (0.62, 0.22, 0.95)


def open_cockpit(m, prof, *, axf, axr, R, tw, W, ys, xc, xa, floor):
    """An open car: the solid core under the belt (sedan's "Body") cut down to a floor between the rear deck (xc) and
    the windshield foot (xa), so the seats show. Returns the new fixed-body piece names."""
    s_, hw = tw + 4, W / 2
    xr0, xf1 = axr - R - ARCH, axf + R + ARCH
    drop(m, "Body")
    core = lambda a, b: [(x, ys, prof.top(x) - 0.6, hw - s_, hw - s_, 0.0) for x in prof.xs(a, b, 40)]
    shell(m, "Body", core(xr0, xc), paint=True, smooth=False)
    shell(m, "Body Front", core(xa, xf1), paint=True, smooth=False)
    m.span("Cabin Floor", "Box", xc, xa, ys, floor, -(hw - s_), hw - s_, paint=True)
    m.span("Cabin Back Wall", "Box", xc - 1, xc + 1, floor, prof.top(xc) - 0.6, -(hw - s_), hw - s_, paint=True)
    return ["Body Front", "Cabin Floor", "Cabin Back Wall"]


def _bolts_on(names, axis=None, fracs=((0.5, 0.5),)):
    """extra_bolts for a part: spots on these pieces' outward face (axis None: across the car, z) or the top (axis 1)."""
    def fn(mm, part):
        out = []
        for n in names:
            lo, hi = part_box(mm, part, [n])
            if axis is None:
                out += kit.face(lo, hi, 2, 1 if lo[2] + hi[2] > 0 else -1, list(fracs), inset=0.4)
            else:
                out += kit.face(lo, hi, axis, 1, list(fracs), inset=0.4)
        return out
    return fn
kit.PRICES.setdefault("Purple Coach Lamps", (3, 34))   # the Midnight Hearse job's upgrade


def coachman_hearse():
    """1959-style Coachman funeral coach (V1, Halloween): a long, tall landau coach on a big late-50s chassis. Low
    wide nose with a full-width jeweled chrome grille and quad headlamps under hooded brows, a heavy chrome bumper
    with bullet guards; a long flat hood, a tall upright glasshouse whose long side windows hang pleated velvet
    curtains, a blind landau panel at the back with the chrome S bar; tall pointed tail fins carrying twin bullet
    tail lamps; a tall rear door for the casket."""
    L, W = 410, 130
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 60, G + 101
    axf, axr, R = 144, -103, 23.5
    a1 = axf - R - ARCH
    xa, xrf = 96, 66
    xrr, xc = xr + 12, xr + 7
    doors = [("Front Door", 24, a1), ("Rear Door", axr + R + ARCH, 24)]
    m, g, d, shl, parts, prof = two_box(
        "1959 Coachman Hearse", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=xa, xrf=xrf, xrr=xrr,
        xc=xc, doors=doors, rwd=True, kind="car", eng_dx=-22, cab_x=6, hood_rise=1.8, hood_crown=5, hood_inset=1.5,
        pillar=CHROME, seat_dy=18, seat_z=27, exhaust_z=34, body_line=(yb - 12, yb - 10), b_pillars=[24],
        belt_rise=0.5, nose_drop=5, hood_curve=1.2, tail_drop=1.0, nose_r=10, nose_flat=0.7, tail_r=7, tail_flat=0.74,
        lean=1.6, glass=dict(tumble=4, roof_arc=0.6, ws_bow=0.16, rw_bow=0.02, inset=3.0, c_thick=7, roof_crown=3))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)

    # the nose: a full-width jeweled grille between quad lamps under chrome brows, a heavy bumper with bullet guards
    front(m, prof, "Grille", -46, 46, ys + 17, yt - 5, proud=1.0, pair=False, color=(0.12, 0.12, 0.14), finish=GRILLE)
    for i, yy in enumerate((ys + 22, ys + 29)):
        front(m, prof, f"Grille Bar {i + 1}", -46, 46, yy - 0.8, yy + 0.8, proud=2.2, depth=1.4, pair=False,
              color=CHROME, part="Grille")
    for i in range(7):  # the jewels: little chrome studs in rows
        zz = -39 + i * 13
        front(m, prof, f"Grille Jewel {i + 1}", zz - 1.6, zz + 1.6, ys + 24.5, ys + 27.5, proud=2.6, depth=1.4,
              pair=False, color=CHROME, part="Grille")
    front(m, prof, "Grille Frame Top", -48, 48, yt - 5.5, yt - 3, proud=2.4, depth=2.2, pair=False, color=CHROME,
          part="Grille")
    for z0 in (37, 49):  # quad headlamps: two round lamps a side
        round_lamp(m, prof, "Headlight" if z0 == 37 else "Outer Headlight", z0 + 4.5, yt - 10, 9.5)
    front(m, prof, "Headlight Brow", 34, 56, yt - 4.5, yt - 2, proud=2.8, depth=2.2, color=CHROME, part="Headlights")
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 15, depth=6, wrap=12, rnd=0.5, out=1.6, color=CHROME)
    for side, sz in (("Left", 1), ("Right", -1)):  # bullet guards
        x, _ = prof.end_x(24, front=True)
        m.add(f"{side} Bumper Bullet", "Ball", (x + 6.5, ys + 10, sz * 24), (11, 7, 7), color=CHROME,
              part="Front Bumper")
    front(m, prof, "Parking Light", 30, 40, ys + 3, ys + 7, proud=6.4, depth=1.6, color=AMBER, finish=LIGHT,
          part="Front Bumper")
    # hood ornament: a chrome V on the nose
    m.add("Hood Crest", "Box", (xf - 14, yt + 2.6, 0), (6, 1.4, 9), color=CHROME, part="Hood", edge=0.6, steps=2,
          smooth=True)

    # the long sides: chrome rocker spears and a body spear along the belt
    zm = prof.side_z(yb - 11)
    m.pair("Side Spear", "Box", axr - 6, axf - 26, yb - 12, yb - 10, zm - 0.3, zm + 0.9, color=CHROME,
           rot=(-prof.lean, 0, 0))
    zr = prof.side_z(ys + 3)
    m.pair("Rocker Molding", "Box", axr + R + ARCH + 2, axf - R - ARCH - 2, ys + 1.5, ys + 5, zr - 0.3, zr + 1.0,
           color=CHROME, rot=(-prof.lean, 0, 0))

    # the landau panel: blind painted quarters over the back of the glasshouse, with the chrome S bar
    xl0, xl1 = xrr + 2, xrr + 52
    yl0, yl1 = yb + 1, yr - 5
    zl = prof.side_z(yb) - 2.6
    m.pair("Landau Panel", "Box", xl0, xl1, yl0, yl1, zl - 0.4, zl + 1.6, paint=True, edge=1.2, steps=2, smooth=True)
    ym = (yl0 + yl1) / 2
    for side, sz in (("Left", 1), ("Right", -1)):
        za, zb = sorted((sz * (zl + 1.6), sz * (zl + 2.8)))
        m.span(f"{side} Landau Bar", "Box", xl0 + 8, xl1 - 8, ym - 1.3, ym + 1.3, za, zb, color=CHROME, edge=0.8, steps=2,
               smooth=True, part=f"{side} Landau Panel")
        for i, (xx, sgn) in enumerate(((xl0 + 8, 1), (xl1 - 8, -1))):  # the S scrolls at each end of the bar
            za, zb = sorted((sz * (zl + 1.6), sz * (zl + 3.0)))
            m.span(f"{side} Landau Scroll {i + 1}", "Round", xx - 3, xx + 3, ym - 3 + sgn * 1.5, ym + 3 + sgn * 1.5, za, zb,
                   color=CHROME, rot=(90, 0, 0), part=f"{side} Landau Panel")

    # an upgrade: carriage lamps on the landau panels glowing purple (the Midnight Hearse job asks for them)
    ylamp = (yl0 + yl1) / 2 + 9
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Coach Lamp Bracket", "Box", (xl1 - 4, ylamp - 4.5, sz * (zl + 2.4)), (2.4, 3, 2.4), color=CHROME,
              part="Purple Coach Lamps")
        m.add(f"{side} Coach Lamp", "Box", (xl1 - 4, ylamp, sz * (zl + 3.4)), (3.6, 6.4, 3.6), color=PURPLE_GLOW,
              finish=LIGHT, part="Purple Coach Lamps", edge=0.6, steps=2, smooth=True)
        m.add(f"{side} Coach Lamp Cap", "Box", (xl1 - 4, ylamp + 3.8, sz * (zl + 3.4)), (4.6, 1.4, 4.6), color=CHROME,
              part="Purple Coach Lamps")
    g_custom = {"Purple Coach Lamps"}

    # pleated velvet curtains inside the long side windows, drawn open at the ends
    zi = prof.side_z(yb) - 7
    for side, sz in (("Left", 1), ("Right", -1)):
        n = 0
        for x0, x1 in ((xl1 + 2, xl1 + 22), (8, 22)):
            for k in range(4):
                n += 1
                xx = x0 + k * (x1 - x0) / 4
                m.add(f"{side} Curtain {n}", "Box", (xx + 2.2, (yb + yr) / 2 - 2, sz * (zi - (k % 2) * 0.8)),
                      (4.6, yr - yb - 9, 1.0), color=CURTAIN, part="Curtains", edge=0.4, steps=2, smooth=True)
        m.add(f"{side} Curtain Valance", "Box", ((xl1 + 24) / 2 + 6, yr - 8.5, sz * (zi + 0.4)), (24 - xl1 + 12, 3.2, 1.0),
              color=CURTAIN, part="Curtains", edge=0.4, steps=2, smooth=True)

    # the tail fins: blades standing out of the rear quarters, rising to pointed tips past the tail, twin bullet lamps
    zf = prof.side_z(yb)
    xt = xr - 3
    for side, sz in (("Left", 1), ("Right", -1)):
        pts = [(axr + 8, yb - 2), (xt, yb - 2), (xt, yb + 19), (xt + 5, yb + 22), (xt + 46, yb + 9), (axr + 8, yb + 0.5)]
        za, zb = sorted((sz * (zf - 1.0), sz * (zf + 2.4)))
        m.outline(f"{side} Tail Fin", pts, za, zb, paint=True, smooth=True, part=f"{side} Rear Quarter Panel")
        for i, yy in enumerate((yb + 15.5, yb + 9.5)):
            m.add(f"{side} Tail Light {'Upper' if i == 0 else 'Lower'}", "Round", (xt - 1.0, yy, sz * (zf + 0.7)),
                  (4.2, 3.0, 4.2), color=RED, finish=LIGHT, rot=(0, 0, 90))
    back(m, prof, "Tail Light", 50, 58, ys + 20, ys + 27, proud=1.0, depth=2, color=RED, finish=LIGHT)
    back(m, prof, "Rear Door Handle", -9, 9, ytr - 14, ytr - 11, proud=1.6, depth=1.2, pair=False, color=CHROME,
         part="Liftgate")
    back(m, prof, "Rear Door Crest", -6, 6, ytr - 4, ytr + 4, proud=1.4, depth=1.0, pair=False, color=CHROME,
         part="Liftgate")
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 14, front=False, depth=6, wrap=12, rnd=0.5, out=1.6, color=CHROME)
    back(m, prof, "License Recess", -12, 12, ys + 3, ys + 10, proud=6.2, depth=1.4, pair=False, color=DARK,
         part="Rear Bumper")
    g.update(rollbar=None, classic=True, no_fog=True, bolt_counts={"Liftgate": 4}, custom=g_custom,
             extra_bolts={"Purple Coach Lamps": _bolts_on(["Left Coach Lamp Bracket", "Right Coach Lamp Bracket"])})
    parts.update({"Left Bumper Bullet": "Front Bumper", "Right Bumper Bullet": "Front Bumper",
                  "Left Tail Light Upper": "Tail Lights", "Right Tail Light Upper": "Tail Lights",
                  "Left Tail Light Lower": "Tail Lights", "Right Tail Light Lower": "Tail Lights",
                  "Left Outer Headlight": "Headlights", "Right Outer Headlight": "Headlights"})
    return finish_car(m, g, d, shell=shl + ["Left Side Spear", "Right Side Spear", "Left Rocker Molding",
                                            "Right Rocker Molding"], parts=parts)


def parade_convertible():
    """1961-style Statesman parade convertible (V3, July 4): a long, slab-sided four-door convertible with the top
    folded away under a white boot. Razor-edged fender tops capped with chrome, a wide shallow grille in a chrome
    frame, quad lamps, a wraparound chrome windshield frame, a full rear bench for the guest of honor, a long flat
    deck, wide whitewall-friendly arches, slim tail lamps under a chrome brow."""
    L, W = 352, 128
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 12, G + 56, G + 90
    axf, axr, R = 116, -102, 22
    xa, xrf, xc = 58, 34, -76
    m, g, d, shl, parts, prof = sedan(
        "1961 Statesman Parade Convertible", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=xa, xrf=xrf,
        xrr=-56, xc=xc, bx=-12, rwd=True, eng_dx=-20, cab_x=-6, crown=3, hood_rise=1.6, seat_z=27, seat_dy=16,
        exhaust_z=34, body_line=(yb - 4, yb - 2.5), belt_rise=0.4, nose_drop=3, hood_curve=0.8, tail_drop=1.0, nose_r=6,
        nose_flat=0.84, tail_r=5, tail_flat=0.84, lean=1.0, round_ends=False,
        glass=dict(tumble=4, roof_arc=0.6, ws_bow=0.14, rw_bow=0.1, inset=3, c_thick=6, roof_crown=3))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # open top: the roof, pillars behind the windshield, rear window and side glass come out
    drop(m, "Roof", "Rear Window", "Side Windows", "Left B Pillar", "Right B Pillar", "Left C Pillar", "Right C Pillar")
    shl = [n for n in shl if n not in ("Roof", "Left B Pillar", "Right B Pillar", "Left C Pillar", "Right C Pillar")]
    shl += open_cockpit(m, prof, axf=axf, axr=axr, R=R, tw=15, W=W, ys=ys, xc=xc + 2, xa=xa - 2, floor=ys + 8)
    # a chrome frame round the windshield
    xw0, xw1 = xrf, xa
    ywt = yr - 8
    m.add("Windshield Header", "Box", (xw0 + 1, ywt, 0), (4, 2.6, W - 18), color=CHROME, edge=0.8, steps=2, smooth=True,
          part="Windshield")
    # the folded top under its white boot, behind the rear bench
    xbo = xc + 6
    m.add("Top Boot", "Box", (xbo, yb + 4, 0), (20, 8, W - 22), color=(0.94, 0.93, 0.90), edge=3.5, steps=3, smooth=True,
          part="Convertible Top")
    m.add("Top Boot Snap Strip", "Box", (xbo - 10.4, yb + 1, 0), (1.4, 1.2, W - 26), color=CHROME, part="Convertible Top")
    # the rear bench for the guest of honor, and the deck cover behind it
    m.add("Rear Seat Cushion", "Box", (xc + 30, ys + 22, 0), (26, 7, W - 30), color=(0.82, 0.12, 0.12), edge=2.5, steps=2,
          smooth=True, part="Seats")
    m.add("Rear Seat Back", "Box", (xc + 19, ys + 36, 0), (7, 24, W - 30), color=(0.82, 0.12, 0.12), rot=(0, 0, 8), edge=2.5,
          steps=2, smooth=True, part="Seats")
    # razor fender tops: chrome caps along both belts, nose to tail
    zt = prof.side_z(yb)
    m.pair("Fender Top Chrome", "Box", xr + 10, xf - 10, yb - 0.6, yb + 1.0, zt - 2.5, zt + 0.4, color=CHROME)
    # nose: the wide shallow grille in its chrome frame, quad lamps set in it
    front(m, prof, "Grille", -46, 46, ys + 18, yt - 4, proud=0.9, pair=False, color=(0.14, 0.14, 0.16), finish=GRILLE)
    for i, yy in enumerate((ys + 22, ys + 26, ys + 30)):
        front(m, prof, f"Grille Bar {i + 1}", -44, 44, yy - 0.5, yy + 0.5, proud=1.9, depth=1.2, pair=False, color=CHROME,
              part="Grille")
    front(m, prof, "Grille Frame", -48, 48, yt - 4.5, yt - 2, proud=2.2, depth=2.0, pair=False, color=CHROME, part="Grille")
    for z0, nm in ((36, "Headlight"), (47, "Outer Headlight")):
        round_lamp(m, prof, nm, z0, ys + 26, 8.5, proud=2.4)
    bumper_shell(m, "Front Bumper", prof, ys - 2, ys + 14, depth=5.5, wrap=10, rnd=0.45, out=1.4, color=CHROME)
    front(m, prof, "Parking Light", 30, 42, ys + 4, ys + 8, proud=5.8, depth=1.6, color=AMBER, finish=LIGHT, part="Front Bumper")
    # tail: slim lamps under a chrome brow, the deck's chrome trim
    back(m, prof, "Tail Light", 34, 58, ytr - 10, ytr - 4, proud=1.0, color=RED, finish=LIGHT)
    back(m, prof, "Tail Brow", 32, 60, ytr - 4, ytr - 2, proud=1.6, depth=1.6, color=CHROME, part="Tail Lights")
    back(m, prof, "Trunk Chrome", -30, 30, ytr - 9, ytr - 7, proud=1.0, depth=1.5, pair=False, color=CHROME, part="Trunk Lid")
    bumper_shell(m, "Rear Bumper", prof, ys - 2, ys + 13, front=False, depth=5.5, wrap=10, rnd=0.45, out=1.4, color=CHROME)
    back(m, prof, "License Recess", -12, 12, ys + 2, ys + 9, proud=5.8, depth=1.4, pair=False, color=DARK, part="Rear Bumper")
    zr = prof.side_z(ys + 3)
    m.pair("Rocker Molding", "Box", axr + R + ARCH + 2, axf - R - ARCH - 2, ys + 1.5, ys + 4.5, zr - 0.3, zr + 1.0,
           color=CHROME, rot=(-prof.lean, 0, 0))
    # no roof: the CB antenna stands on the deck, the roof-mounted holiday parts and spoiler stay off
    xd = xr + 30
    g.update(roof=None, classic=True, cb=(xd, surface_y(m, ["Trunk Lid"], xd, hw - 14) - 0.3, hw - 14))
    parts.update({"Left Outer Headlight": "Headlights", "Right Outer Headlight": "Headlights",
                  "Left Tail Brow": "Tail Lights", "Right Tail Brow": "Tail Lights"})
    return finish_car(m, g, d, shell=shl + ["Left Fender Top Chrome", "Right Fender Top Chrome", "Left Rocker Molding",
                                            "Right Rocker Molding"], parts=parts)


kit.PRICES.setdefault("Jingle Chimes", (4, 40))       # the ice-cream truck's tune box and roof horn
kit.PRICES.setdefault("Bumper Guards", (10, 80))      # and its rubber bumper guards


def ice_cream_truck():
    """1972-style Frosty ice-cream truck (V7, July 4): a tall boxy van with a short hood. On the curb side a big
    serving window under a striped awning and a menu board, a giant ice-cream cone on the roof, round lamps in a plain
    grille, chrome bumpers. Upgrade: the Jingle Chimes (a tune box and a roof horn)."""
    L, W = 330, 124
    xf, xr = L / 2, -L / 2
    ys = G + 20
    m, g, d, shl, parts, prof = cargo_van(
        "1972 Frosty Ice Cream Truck", L=L, W=W, axf=112, axr=-88, R=21, tw=15, ys=ys, yh=G + 76, yb=G + 84,
        yg=G + 124, yr=G + 152, xa=88, xw=58, xb=46, nose_drop=8, nose_r=8, nose_flat=0.7, hood_curve=1.0,
        hood_rise=2.5, lean=0.6, slide=None, rear_glass=True, cab_x=52, seat_dy=30, seat_z=30, eng_dx=-8, exhaust_z=38,
        mirror=(5, 18, 10), eng_scale=0.72)
    m.engine = "v8_modern"
    hw = W / 2
    yt = prof.top(xf)
    top = G + 148
    # the nose: round lamps in a plain chrome grille, chrome bumpers
    front(m, prof, "Grille", -26, 26, ys + 22, yt - 5, proud=0.9, pair=False, color=(0.16, 0.16, 0.18), finish=GRILLE)
    for i, yy in enumerate((ys + 28, ys + 35, ys + 42)):
        front(m, prof, f"Grille Bar {i + 1}", -25, 25, yy - 0.6, yy + 0.6, proud=1.8, depth=1.2, pair=False, color=CHROME,
              part="Grille")
    round_lamp(m, prof, "Headlight", 42, ys + 36, 13, proud=1.4, depth=2)
    round_lamp(m, prof, "Headlight Ring", 42, ys + 36, 15, proud=0.8, depth=1.4, color=CHROME, finish=PLAIN)
    bumper_shell(m, "Front Bumper", prof, ys - 4, ys + 10, depth=5, wrap=6, rnd=0.35, out=1.5, color=CHROME)
    step_bumper(m, "Rear Bumper", xr - 7, xr, ys - 4, ys + 8, hw + 1, color=CHROME, edge=2.5, steps=2, smooth=True)
    back(m, prof, "Tail Light", 52, 60, ys + 10, ys + 30, proud=0.8, n=1, color=RED, finish=LIGHT)
    # curb side (builder +z, the van's right once sides are swapped): the serving window, awning and menu board
    zs = prof.side_z(G + 110)
    xw0, xw1 = -66, 8
    m.span("Serving Window", "Box", xw0, xw1, G + 98, G + 128, zs - 0.6, zs + 0.4, color=GLASS, finish=GLASSF)
    m.span("Serving Counter", "Box", xw0 - 2, xw1 + 2, G + 95, G + 98, zs - 1, zs + 6, color=CHROME, part="Serving Window")
    for i in range(6):  # the striped awning: pink and white
        x0 = xw0 - 4 + i * (xw1 - xw0 + 8) / 6
        m.span(f"Awning Stripe {i + 1}", "Box", x0, x0 + (xw1 - xw0 + 8) / 6, G + 132, G + 134, zs, zs + 14,
               color=(0.95, 0.45, 0.62) if i % 2 == 0 else (0.97, 0.96, 0.94), rot=(-14, 0, 0), part="Awning")
    m.span("Menu Board", "Box", -118, -76, G + 96, G + 130, zs - 0.2, zs + 0.8, color=(0.97, 0.94, 0.84), part="Menu Board")
    for i, col in enumerate(((0.95, 0.45, 0.62), (0.55, 0.32, 0.20), (0.98, 0.92, 0.70), (0.45, 0.78, 0.55))):
        m.span(f"Menu Picture {i + 1}", "Box", -114 + (i % 2) * 18, -100 + (i % 2) * 18, G + 102 + (i // 2) * 14,
               G + 112 + (i // 2) * 14, zs + 0.8, zs + 1.2, color=col, part="Menu Board")
    # the giant cone on the roof
    xc_ = -40
    for i, dia in enumerate((4, 7, 10, 13)):  # the cone, widening upward in steps
        m.add(f"Roof Cone {i + 1}", "Round", (xc_, top + 5 + i * 6, 0), (dia, 6.2, dia), color=(0.86, 0.64, 0.34),
              part="Roof Cone")
    m.add("Roof Cone Scoop", "Ball", (xc_, top + 31, 0), (19, 15, 19), color=(0.97, 0.80, 0.86), part="Roof Cone")
    m.add("Roof Cone Cherry", "Ball", (xc_, top + 40, 0), (5, 5, 5), color=(0.85, 0.08, 0.10), part="Roof Cone")
    m.add("Roof Cone Base", "Box", (xc_, top + 1.2, 0), (14, 2.4, 14), color=CHROME, part="Roof Cone")
    # the upgrade: Jingle Chimes, a little tune box on the dash side of the roof and a horn bell
    m.add("Chime Horn", "Round", (30, top + 4.5, 0), (7, 9, 7), color=CHROME, rot=(0, 0, 90), part="Jingle Chimes")
    m.add("Chime Box", "Box", (40, top + 3, 0), (10, 5, 12), color=(0.95, 0.45, 0.62), part="Jingle Chimes", edge=1,
          steps=2, smooth=True)
    # the bumper upgrade: black rubber guards on the chrome front bumper (curbside stops all day)
    blo, bhi = part_box(m, "Front Bumper")
    for side, sgn in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Bumper Guard", "Box", (bhi[0] + 0.6, (blo[1] + bhi[1]) / 2, sgn * hw * 0.42), (3, bhi[1] - blo[1] + 3, 6),
              color=(0.08, 0.08, 0.09), part="Bumper Guards", edge=1)
    g.update(classic=True, custom={"Jingle Chimes", "Bumper Guards"},
             extra_bolts={**g.get("extra_bolts", {}),
                          "Jingle Chimes": _bolts_on(["Chime Box"], axis=1, fracs=((0.25, 0.5), (0.75, 0.5))),
                          "Bumper Guards": _bolts_on(["Left Bumper Guard", "Right Bumper Guard"], axis=0, fracs=((0.5, 0.3), (0.5, 0.7))),
                          # the bolt standard counts "Roof" parts as panels (4 or more): the base plate's four corners
                          "Roof Cone": _bolts_on(["Roof Cone Base"], axis=1, fracs=((0.1, 0.1), (0.9, 0.1), (0.9, 0.9), (0.1, 0.9)))})
    parts.update({"Left Headlight Ring": "Headlights", "Right Headlight Ring": "Headlights"})
    return finish_car(m, g, d, shell=shl, parts=parts)


WOOD = (0.52, 0.32, 0.16)
WOOD_TRIM = (0.80, 0.66, 0.42)


def wood_panel_wagon():
    """1979-style Homestead wood-panel wagon (V4, Thanksgiving): a long, square, family station wagon. Woodgrain vinyl
    panels framed in light wood trim along both sides and the tailgate, a wide egg-crate grille with stacked square
    lamps, chrome bumpers, a roof rack for the luggage, a third-row seat facing back."""
    L, W = 352, 124
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 13, G + 60, G + 96
    axf, axr, R = 110, -96, 21.5
    a1, a0 = axf - R - ARCH, axr + R + ARCH
    xa = 64
    doors = [("Front Door", -6, a1), ("Rear Door", -64, -6), ("Quarter Skin", a0, -64)]
    m, g, d, shl, parts, prof = two_box(
        "1979 Homestead Wagon", L=L, W=W, axf=axf, axr=axr, R=R, tw=15, ys=ys, yb=yb, yr=yr, xa=xa, xrf=36, xrr=xr + 10,
        xc=xr + 6, doors=doors, rwd=True, kind="car", eng_dx=-18, cab_x=-2, hood_rise=1.8, hood_crown=4, hood_inset=1.5,
        pillar=CHROME, seat_dy=17, seat_z=27, exhaust_z=34, b_pillars=[-6, -64], belt_rise=0.2, nose_drop=3,
        hood_curve=0.8, tail_drop=0.5, nose_r=5, nose_flat=0.86, tail_r=5, tail_flat=0.84, lean=1.0, round_ends=False,
        glass=dict(tumble=3.5, roof_arc=0.4, ws_bow=0.12, rw_bow=0.02, inset=3, c_thick=6, roof_crown=2.5))
    m.engine = "v8_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    # the woodgrain: a vinyl panel along each side from the front door back to the tail, framed in light trim
    zw = prof.side_z((ys + yb) / 2)
    yw0, yw1 = ys + 10, yb - 4
    for side, sz in (("Left", 1), ("Right", -1)):
        for nm, x0, x1 in (("Front Door", -4, a1 - 2), ("Rear Door", -62, -8), ("Quarter", a0 + 2, -66),
                           ("Tail", xr + 6, axr - R - ARCH - 2)):
            za, zb = sorted((sz * (zw + 0.2), sz * (zw + 0.9)))
            part = f"{side} {nm}" if nm != "Quarter" and nm != "Tail" else f"{side} Rear Quarter Panel" if nm == "Tail" else f"{side} Quarter Skin"
            m.span(f"{side} {nm} Woodgrain", "Box", x0, x1, yw0, yw1, za, zb, color=WOOD, part=part)
        za, zb = sorted((sz * (zw + 0.6), sz * (zw + 1.5)))
        m.span(f"{side} Wood Trim Top", "Box", xr + 6, a1 - 2, yw1 - 0.4, yw1 + 1.6, za, zb, color=WOOD_TRIM, edge=0.5,
               steps=1, smooth=True)
        m.span(f"{side} Wood Trim Bottom", "Box", xr + 6, a1 - 2, yw0 - 1.6, yw0 + 0.4, za, zb, color=WOOD_TRIM, edge=0.5,
               steps=1, smooth=True)
    back(m, prof, "Tailgate Woodgrain", -48, 48, ys + 20, ytr - 4, proud=0.9, depth=0.8, pair=False, color=WOOD,
         part="Liftgate")
    back(m, prof, "Tailgate Wood Trim", -50, 50, ytr - 4.5, ytr - 2.5, proud=1.3, depth=1.0, pair=False, color=WOOD_TRIM,
         part="Liftgate")
    # nose: a wide egg-crate grille, stacked square lamps, chrome bumpers
    front(m, prof, "Grille", -34, 34, ys + 18, yt - 3, proud=0.9, pair=False, color=(0.16, 0.16, 0.18), finish=GRILLE)
    for i in range(5):
        zz = -28 + i * 14
        front(m, prof, f"Grille Bar {i + 1}", zz - 0.6, zz + 0.6, ys + 18, yt - 3, proud=1.8, depth=1.2, pair=False,
              color=CHROME, part="Grille")
    front(m, prof, "Grille Frame", -36, 36, yt - 3.5, yt - 1.2, proud=2.0, depth=1.8, pair=False, color=CHROME, part="Grille")
    front(m, prof, "Headlight", 38, 54, yt - 10, yt - 2, proud=1.0, color=WHITE, finish=LIGHT)
    front(m, prof, "Lower Headlight", 38, 54, ys + 18, yt - 12, proud=1.0, color=WHITE, finish=LIGHT, part="Headlights")
    bumper_shell(m, "Front Bumper", prof, ys - 3, ys + 14, depth=5.5, wrap=9, rnd=0.4, out=1.4, color=CHROME)
    front(m, prof, "Turn Signal", 30, 44, ys + 4, ys + 8, proud=5.8, depth=1.6, color=AMBER, finish=LIGHT, part="Front Bumper")
    back(m, prof, "Tail Light", 42, 58, ys + 18, ytr - 6, proud=1.0, color=RED, finish=LIGHT)
    bumper_shell(m, "Rear Bumper", prof, ys - 3, ys + 13, front=False, depth=5.5, wrap=9, rnd=0.4, out=1.4, color=CHROME)
    # the third-row seat, facing back
    m.add("Third Row Cushion", "Box", (xr + 30, ys + 22, 0), (22, 6, W - 30), color=(0.55, 0.38, 0.22), edge=2, steps=2,
          smooth=True, part="Seats")
    m.add("Third Row Back", "Box", (xr + 41, ys + 34, 0), (6, 20, W - 30), color=(0.55, 0.38, 0.22), rot=(0, 0, -8), edge=2,
          steps=2, smooth=True, part="Seats")
    roof_rails(m, g, color=CHROME)
    g.update(classic=True)
    parts.update({"Left Lower Headlight": "Headlights", "Right Lower Headlight": "Headlights"})
    trim = [f"{s_} Wood Trim {w}" for s_ in ("Left", "Right") for w in ("Top", "Bottom")]
    return finish_car(m, g, d, shell=shl + trim + ["Left Roof Rail", "Right Roof Rail"], parts=parts)


GOLD = (0.86, 0.68, 0.22)


def gold_roadster():
    """1957-style Shamrock roadster (V6, St. Patrick's): a small two-seat sports roadster with flowing fenders, an
    oval grille mouth, round lamps faired into the front fenders, a low wraparound windshield and no top, twin humps
    behind the seats, a short round tail. Factory paint: gold."""
    L, W = 262, 104
    xf, xr = L / 2, -L / 2
    ys, yb, yr = G + 11, G + 52, G + 78
    axf, axr, R = 82, -72, 19.5
    xa, xrf, xc = 26, 4, -46
    m, g, d, shl, parts, prof = sedan(
        "1957 Shamrock Roadster", L=L, W=W, axf=axf, axr=axr, R=R, tw=13, ys=ys, yb=yb, yr=yr, xa=xa, xrf=xrf, xrr=-30,
        xc=xc, bx=-30, four_doors=False, rwd=True, eng_dx=-18, cab_x=-26, crown=8, hood_rise=2.0, seat_z=20, seat_dy=12,
        exhaust_z=20, eng_scale=0.55, body_line=None, belt_rise=2, nose_drop=9, hood_curve=1.8, tail_drop=4, nose_r=20,
        nose_flat=0.3, tail_r=16, tail_flat=0.4, lean=3.0,
        glass=dict(tumble=6, roof_arc=1.0, ws_bow=0.2, rw_bow=0.06, inset=4, c_thick=8, roof_crown=5))
    m.engine = "four_modern"
    hw = W / 2
    yt, ytr = prof.top(xf), prof.top(xr)
    drop(m, "Roof", "Rear Window", "Side Windows", "Left C Pillar", "Right C Pillar", "Left B Pillar", "Right B Pillar")
    shl = [n for n in shl if n not in ("Roof", "Left B Pillar", "Right B Pillar", "Left C Pillar", "Right C Pillar")]
    shl += open_cockpit(m, prof, axf=axf, axr=axr, R=R, tw=13, W=W, ys=ys, xc=xc + 2, xa=xa - 2, floor=ys + 6)
    m.add("Windshield Header", "Box", (xrf + 1, yr - 7, 0), (3, 2, W - 30), color=CHROME, edge=0.6, steps=2, smooth=True,
          part="Windshield")
    # the twin humps behind the seats
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Headrest Hump", "Ball", (xc - 10, yb + 3, sz * 22), (30, 10, 20), paint=True, part="Trunk Lid")
    # oval grille mouth, round lamps faired into the fenders
    x0, _ = prof.end_x(0)
    m.add("Grille", "Round", (x0 + 3.6, ys + 14, 0), (12, 1.8, 34), color=(0.14, 0.14, 0.16), finish=GRILLE, rot=(0, 0, 90))
    m.add("Grille Ring", "Round", (x0 + 3.2, ys + 14, 0), (14, 1.4, 37), color=CHROME, rot=(0, 0, 90), part="Grille")
    for i in range(4):
        zz = -12 + i * 8
        m.add(f"Grille Bar {i + 1}", "Box", (x0 + 4.4, ys + 14, zz), (1, 10, 1.2), color=CHROME, part="Grille")
    round_lamp(m, prof, "Headlight", hw - 14, yt - 5, 12, proud=1.2, depth=2)
    round_lamp(m, prof, "Headlight Ring", hw - 14, yt - 5, 14, proud=0.6, depth=1.4, color=CHROME, finish=PLAIN)
    bumper_shell(m, "Front Bumper", prof, ys - 1, ys + 8, depth=4, wrap=6, rnd=0.6, out=1.2, color=CHROME)
    round_lamp(m, prof, "Tail Light", hw - 16, ytr - 6, 8, front=False, proud=1.0, depth=1.6, color=RED)
    bumper_shell(m, "Rear Bumper", prof, ys - 1, ys + 8, front=False, depth=4, wrap=6, rnd=0.6, out=1.2, color=CHROME)
    zm = prof.side_z(yb - 6)
    m.pair("Side Spear", "Box", axr + 10, axf - 20, yb - 7, yb - 5.6, zm - 0.3, zm + 0.8, color=CHROME,
           rot=(-prof.lean, 0, 0))
    xd = xr + 24
    g.update(roof=None, classic=True, cb=(xd, surface_y(m, ["Trunk Lid"], xd, hw - 14) - 0.3, hw - 14))
    parts.update({"Left Headlight Ring": "Headlights", "Right Headlight Ring": "Headlights", "Left Headrest Hump": "Trunk Lid",
                  "Right Headrest Hump": "Trunk Lid"})
    return finish_car(m, g, d, shell=shl + ["Left Side Spear", "Right Side Spear"], parts=parts)


CARS = [("coachman_hearse", coachman_hearse), ("parade_convertible", parade_convertible),
        ("ice_cream_truck", ice_cream_truck), ("wood_panel_wagon", wood_panel_wagon), ("gold_roadster", gold_roadster)]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in CARS:
        fn().save(os.path.join(out, stem + ".json"))
