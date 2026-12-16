"""Helpers for the rare vehicles (shop growth Phase 7, V1-V30): the old cars' build that the 2000s sedan() can't give
alone. Prewar cars have a narrow body on a ladder frame with the wheels standing outside it, separate crowned fenders
that sweep down into running boards, a radiator shell standing at the front, lamps on stalks, wooden or wire spoked
wheels. prewar() starts from sedan() (hood, cowl, doors, tub, drivetrain, all the kit hooks) with W = the body's own
width, takes off the arch-cut fender panels, moves the wheels out to the real track and adds those pieces.
Units as parts.py (64 a meter, +x front, +z left in the builder; kit.finish_car swaps sides for the game)."""
import math

from parts import *  # noqa: F401,F403
from parts import G, ARCH, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, GLASSF, LIGHT, GRILLE, GEAR, ENGINE, FRAME  # noqa

BRASS = (0.80, 0.62, 0.26)
WOOD = (0.52, 0.34, 0.18)
CANVAS = (0.10, 0.10, 0.10)
NICKEL = (0.78, 0.78, 0.76)
TIRE_GRAY = (0.80, 0.80, 0.78)   # the early cars' gray-white natural rubber


def drop_names(m, names):
    names = set(names)
    m.pieces = [p for p in m.pieces if p["name"] not in names]


def rename(m, old, new):
    for p in m.pieces:
        if p["name"] == old:
            p["name"] = new
        if p.get("part") == old:
            p["part"] = new


def fender_line(ax, R, *, gap, a0, a1, x_front=None, y_front=None, x_back=None, y_back=None, n=12):
    """The fender's underside along x: a circle round the wheel (center ax, G+R; radius R+gap) from angle a0 (front,
    degrees from +x, e.g. 25) to a1 (back, e.g. 155), then straight on to (x_front, y_front) ahead and (x_back,
    y_back) behind when given. Returns [(x, y, slope_angle)] front to back."""
    cy, rr = G + R, R + gap
    pts = []
    if x_front is not None:
        xa = ax + rr * math.cos(math.radians(a0))
        ya = cy + rr * math.sin(math.radians(a0))
        for k in range(3):
            t = k / 3
            pts.append((x_front + (xa - x_front) * t, y_front + (ya - y_front) * t, a0))
    for k in range(n + 1):
        a = a0 + (a1 - a0) * k / n
        pts.append((ax + rr * math.cos(math.radians(a)), cy + rr * math.sin(math.radians(a)), a))
    if x_back is not None:
        xb = ax + rr * math.cos(math.radians(a1))
        yb = cy + rr * math.sin(math.radians(a1))
        for k in range(1, 5):
            t = k / 4
            pts.append((xb + (x_back - xb) * t, yb + (y_back - yb) * t, a1))
    pts.sort(key=lambda q: -q[0])
    out = []
    for q in pts:  # x must keep going down
        if not out or out[-1][0] - q[0] > 0.6:
            out.append(q)
    return out


def sweep_fender(m, name, line, z_in, z_out, *, thick=1.8, rnd=0.35, crown=1.6, skirt=0.0, part=None, **kw):
    """A pair of fenders following `line` (fender_line, the underside): a band of even thickness seen from the side
    (an outline: thick square to the sheet everywhere, so the ends stay thin), pushed out from z_in to z_out (the
    left one's), its top crowned across by `crown` (the outline's bulge). kw: paint, color..."""
    pts = sorted(line, key=lambda q: -q[0])
    under, over = [], []
    for k, (x, y, a) in enumerate(pts):
        # the sheet's normal: from the neighbors' slope
        xa_, ya_ = pts[max(0, k - 1)][:2]
        xb_, yb_ = pts[min(len(pts) - 1, k + 1)][:2]
        tx, ty = xb_ - xa_, yb_ - ya_
        ln = math.hypot(tx, ty) or 1.0
        nx, ny = ty / ln, -tx / ln       # left of the direction of travel (front to back): up / outward
        if ny < 0:
            nx, ny = -nx, -ny
        under.append((x, y))
        over.append((x + nx * thick, y + ny * thick))
    outline = over + list(reversed(under))   # front to back along the top, back to front along the bottom
    # counter-clockwise seen from the side (Model.outline): reverse if needed
    area = sum(outline[i][0] * outline[(i + 1) % len(outline)][1] - outline[(i + 1) % len(outline)][0] * outline[i][1]
               for i in range(len(outline)))
    if area < 0:
        outline = list(reversed(outline))
    for side, sz in (("Left", 1), ("Right", -1)):
        k = dict(kw)
        if part:
            k["part"] = f"{side} {part}"
        za, zb = (z_in, z_out) if sz > 0 else (-z_out, -z_in)
        p = m.outline(f"{side} {name}", outline, za, zb, smooth=True, **k)
        if crown > 0:   # rounded across: both side faces turn down into the band's edges in a quarter round
            p["edge"] = round(min(crown, (z_out - z_in) * 0.3), 2)
            p["steps"] = 3


def spoke_wheel(m, wheel, *, spokes=12, wood=True, color=None, hub=None, tire=TIRE_GRAY, rim_frac=0.78):
    """Turn a car's stock wheel piece into a spoked one: the piece itself becomes the tire + felloe (a Wheel with
    many spokes draws as tire + rim), wooden artillery spokes (wood=True) are boxes on the wheel's part, wire
    wheels use the Wheel's own laced spokes."""
    p = piece(m, wheel)
    (x, y, z), (D, _, W) = p["pos"], p["size"]
    R = D / 2
    sz = 1 if z > 0 else -1
    if not wood:
        # the game draws a car's stock wheel as tire + disc: the laced wire rim goes over its outer face, with the
        # hub shell the lug nuts sit on (kit.lug_ring puts them 0.15 of the diameter out)
        rr = R * rim_frac
        m.add(f"{wheel} Wire Rim", "Wheel", (x, y, z + sz * (W / 2 - 0.2)), (2 * rr + 2.0, 2 * rr + 2.0, max(1.6, W * 0.7)),
              color=color or CHROME, region=GEAR, spokes=spokes, tire=2, part=wheel, _dress=True)
        m.add(f"{wheel} Hub", "Round", (x, y, z + sz * (W / 2 + 0.3)), (D * 0.4, 1.2, D * 0.4), color=hub or CHROME,
              region=GEAR, rot=(90, 0, 0), part=wheel, _dress=True)
        return
    p["spokes"] = 3   # a few: the tire and a cast band; our wooden spokes go over it
    p["color"] = [0.10, 0.08, 0.06]
    rr = R * rim_frac
    hub_r = max(2.2, R * 0.16)
    for i in range(spokes):
        a = 360.0 * i / spokes
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
        r_mid = (hub_r + rr) / 2
        m.add(f"{wheel} Spoke {i + 1}", "Box", (x + ca * r_mid, y + sa * r_mid, z + sz * (W / 2 - 0.4)),
              (rr - hub_r + 1.0, 2.4, 2.0), color=color or WOOD, region=GEAR, rot=(0, 0, a), part=wheel, _dress=True)
    m.add(f"{wheel} Felloe", "Tube", (x, y, z + sz * (W / 2 - 0.6)), (2 * rr + 2.6, 2 * rr + 2.6, 2.6), color=color or WOOD,
          path=[[round(rr * math.cos(2 * math.pi * k / 24), 2), round(rr * math.sin(2 * math.pi * k / 24), 2), 0]
                for k in range(25)], thick=2.4, smooth=True, region=GEAR, part=wheel, _dress=True)
    m.add(f"{wheel} Hub Plate", "Round", (x, y, z + sz * (W / 2 + 0.2)), (D * 0.38, 1.0, D * 0.38),
          color=(0.12, 0.12, 0.12), region=GEAR, rot=(90, 0, 0), part=wheel, _dress=True)
    m.add(f"{wheel} Hub Cap", "Round", (x, y, z + sz * (W / 2 + 0.6)), (hub_r * 2, 1.6, hub_r * 2),
          color=hub or BRASS, region=GEAR, rot=(90, 0, 0), part=wheel, _dress=True)


def spin(m, name, pos, profile, color=GRAY, axis="x", sides=24, **kw):
    """A lathe-turned piece: profile [(radius, y)] turned round its y; axis "x" points that y back along the car
    (y low = the front), "y" keeps it up, "z" across."""
    r = max(q[0] for q in profile)
    lo, hi = min(q[1] for q in profile), max(q[1] for q in profile)
    rot = {"x": (0, 0, 90), "y": (0, 0, 0), "z": (90, 0, 0)}[axis]
    kw.setdefault("smooth", True)
    return m.add(name, "Spin", pos, (2 * r, max(hi - lo, 0.25), 2 * r), color, rot=rot,
                 points=[[round(a, 2), round(b, 2)] for a, b in profile], sides=sides, **kw)


def stalk_lamp(m, name, x, y, z, dia, *, depth=None, color=BLACK, rim=BRASS, stalk_to=None, part=None, lens=WHITE,
               back=False):
    """A drum lamp standing on its own: a turned bowl facing forward (+x; back=True faces it back), a rim and lens,
    on a short stalk down to stalk_to (y) when given."""
    depth = depth or dia * 0.62
    r = dia / 2
    sg = -1 if back else 1
    prof = [(0.01, depth / 2), (r * 0.45, depth * 0.45), (r * 0.80, depth * 0.25), (r * 0.98, 0.0), (r, -depth / 2)]
    p = spin(m, name + " Body", (x, y, z), prof, color, axis="x", part=part or name)
    if back:
        p["rot"] = [0, 0, -90]
    m.add(name, "Round", (x + sg * (depth / 2 + 0.3), y, z), (dia * 0.84, 0.8, dia * 0.84), color=lens, finish=LIGHT,
          rot=(0, 0, 90), **({"part": part} if part else {}))
    m.add(name + " Rim", "Round", (x + sg * (depth / 2 + 0.1), y, z), (dia + 0.6, 1.2, dia + 0.6), color=rim,
          rot=(0, 0, 90), part=part or name)
    m.add(name + " Mount", "Box", (x - sg * (depth / 2 - 0.4), y - r * 0.2, z), (2.4, r * 1.1, r * 0.9), color=color,
          part=part or name)
    if not hasattr(m, "lib_bolts"):
        m.lib_bolts = {}
    xb = x - sg * (depth / 2 + 0.8)
    m.lib_bolts.setdefault(part or name, []).extend(
        [[round(xb, 2), round(y - r * 0.2 + dy, 2), round(z, 2)] for dy in (-r * 0.25, r * 0.25)])
    if stalk_to is not None:
        m.add(name + " Stalk", "Round", (x - sg * 0.5, (y - r + stalk_to) / 2, z), (1.6, abs(y - r - stalk_to) + 1, 1.6),
              color=rim, part=part or name)


def ladder_frame(m, x0, x1, y, zr, *, h=6.0, w=3.0, color=BLACK):
    """The chassis rails (fixed body) the body and fenders sit on, with a front cross member."""
    m.pair("Frame Rail", "Box", x0, x1, y - h, y, zr - w / 2, zr + w / 2, color=color, node=FRAME)
    m.span("Front Cross Member", "Box", x1 - 4, x1, y - h, y, -zr, zr, color=color, node=FRAME)
    return ["Left Frame Rail", "Right Frame Rail", "Front Cross Member"]


def prewar(name, *, L, W, track, axf, axr, R, tw, ys, yb, yr, xa, xrf, xrr, xc, doors, hood_hw, x_rad, cowl_len=14.0,
           hood_rnd=0.35, hood_low=None, tub_x0=None, **kw):
    """sedan() as an old car: W is the body's own width (the tub), track the wheels' (center to center), hood_hw the
    narrow hood's half width from the cowl (xa + cowl_len) to the radiator (x_rad). The arch-cut fender panels,
    liners, lips, rockers, the wide hood and nose come off; plain tub sides with the given doors [(name, x0, x1)]
    go in (doors are parts, Left/Right), the cowl narrows to the hood, the wheels move out to the track.
    tub_x0: where the tub starts at the back (default: the tail shell's start); a truck cab gives its back wall here,
    and the tail shell and deck lid come off (the truck's bed goes behind it).
    Returns (m, g, d, shl, parts, prof, info); info has numbers the fenders and details need."""
    m, g, d, shl, parts, prof = sedan(name, L=L, W=W, axf=axf, axr=axr, R=R, tw=tw, ys=ys, yb=yb, yr=yr, xa=xa,
                                      xrf=xrf, xrr=xrr, xc=xc, bx=(xa + xc) / 2, four_doors=False, **kw)
    gone = [f"{s} {n}" for s in ("Left", "Right") for n in
            ("Front Fender", "Rear Quarter Panel", "Front Wheel Liner", "Front Wheel Well", "Front Wheel Lip",
             "Rear Wheel Liner", "Rear Wheel Well", "Rear Wheel Lip", "Rocker", "Door", "Quarter Skin", "Door Handle",
             "Mirror")]
    drop_names(m, gone + ["Body", "Front End", "Hood", "Wiper 1", "Wiper 2"])
    shl = [n for n in shl if n not in ("Body", "Front End", "Left Quarter Skin", "Right Quarter Skin")]
    parts = {k: v for k, v in parts.items() if "Mirror" not in k}
    s = tw + 4
    hw = W / 2
    arch_r0 = axr - R - ARCH
    if tub_x0 is not None:
        arch_r0 = tub_x0
        drop_names(m, ["Rear End", "Trunk Lid"])
        shl = [n for n in shl if n != "Rear End"]
    # the tub: core from the tail shell to the cowl, sides as fixed panels round the doors
    core = [(x, ys, prof.top(x) - 0.6, hw - s, hw - s, 0.0) for x in prof.xs(arch_r0, xa + cowl_len, 30)]
    shell(m, "Body", core, paint=True, smooth=False)
    cuts = sorted([(x0, x1) for _, x0, x1 in doors])
    segs, x = [], arch_r0 - 2
    for x0, x1 in cuts:
        if x0 - x > 1:
            segs.append((x, x0))
        x = x1
    if xa - x > 1:
        segs.append((x, xa))
    for k, (x0, x1) in enumerate(segs):
        side_panel(m, f"Body Side {k + 1}", x0, x1, prof, depth=s, paint=True, c=2.0)
        shl += [f"Left Body Side {k + 1}", f"Right Body Side {k + 1}"]
    for nm, x0, x1 in doors:
        side_panel(m, nm, x0, x1, prof, depth=s, paint=True, c=2.0)
    # cowl: from the tub's width at the windshield foot down to the hood's, rounded on top
    yh = prof.top(xa)
    hood_low = ys if hood_low is None else hood_low
    secs = []
    for k in range(7):
        f = k / 6
        x = xa + cowl_len * f
        h = hw - (hw - hood_hw) * (0.5 - 0.5 * math.cos(math.pi * f))
        y0 = ys + (hood_low - ys) * f
        secs.append((x, y0, yh - 0.4 * f, h - 0.6, h - 4.0 - 2.0 * f, 0.30))
    shell(m, "Cowl", secs, paint=True)
    shl.append("Cowl")
    # the hood: a rounded box from the cowl to the radiator, its sides down to the frame (a part: it comes off)
    secs = [(x, hood_low, yh - 0.4, hood_hw - 0.4, hood_hw - 2.5, hood_rnd)
            for x in (xa + cowl_len - 0.6, (xa + cowl_len + x_rad) / 2, x_rad - 0.4)]
    shell(m, "Hood", secs, paint=True)
    zw = track / 2
    for p in m.pieces:
        if p["shape"] == "Wheel" and p["name"] in ("Left Front Wheel", "Right Front Wheel", "Left Rear Wheel",
                                                   "Right Rear Wheel"):
            p["pos"][2] = round(zw if p["pos"][2] > 0 else -zw, 2)
    # the front beam axle and its transverse spring (the brakes' spindles reach out from it to the wheels)
    m.add("Front Axle Beam", "Round", (axf, G + R + 1.5, 0), (3.6, track - 10, 3.6), color=BLACK, region=GEAR,
          rot=(90, 0, 0), node=FRAME)
    m.add("Front Spring", "Box", (axf, ys - 4, 0), (4, 2.2, track * 0.6), color=BLACK, region=GEAR, node=FRAME,
          edge=0.8, steps=1, smooth=True)
    shl += ["Front Axle Beam", "Front Spring"]
    g["solid_axle"] = True
    door_parts = [f"{sd} {n}" for n, _, _ in doors for sd in ("Left", "Right")]
    g.update(wz=zw, doors=door_parts, bolted_panels=[])
    info = dict(tub_x0=arch_r0, zw=zw, hw=hw, s=s, yh=yh, x_hood0=xa + cowl_len, x_rad=x_rad, hood_hw=hood_hw, hood_low=hood_low)
    return m, g, d, shl, parts, prof, info


def open_tub(m, prof, info, *, xr_in, xc, xa, floor_up=6.0, floor_color=(0.12, 0.10, 0.08)):
    """An open car's tub: the solid core only behind the back seat (xr_in..xc), a floor from there to the cowl, so
    the seats show. Returns fixed-body names to add to the shell list."""
    hw, s, ys = info["hw"], info["s"], prof.ys
    drop_names(m, ["Body"])
    shell(m, "Body", [(x, ys, prof.top(x) - 0.6, hw - s, hw - s, 0.0) for x in prof.xs(xr_in, xc, 20)],
          paint=True, smooth=False)
    m.span("Cabin Floor", "Box", xc, xa, ys, ys + floor_up, -(hw - s), hw - s, color=floor_color)
    return ["Cabin Floor"]


def drop_greenhouse(m, shl, windshield=True):
    names = ["Roof", "Rear Window", "Side Windows", "Left A Pillar", "Right A Pillar", "Left B Pillar",
             "Right B Pillar", "Left C Pillar", "Right C Pillar"] + (["Windshield"] if windshield else [])
    drop_names(m, names)
    return [n for n in shl if n not in names]


def upright_windshield(m, x, y0, y1, half, *, frame=BRASS, lean=0.0, split=True, post_w=1.8):
    """A flat upright windshield on the cowl at x from y0 to y1 (lean: degrees back), framed, two panes (split)."""
    rot = (0, 0, -lean)
    dx = math.tan(math.radians(lean)) * (y1 - y0) / 2
    m.add("Windshield", "Box", (x - 0.7 - dx, (y0 + y1) / 2, 0), (1.0, y1 - y0 - 2, 2 * half - 2), color=GLASS,
          finish=GLASSF, rot=rot)
    rows = [("Windshield Frame Top", y1 - 0.75), ("Windshield Frame Bottom", y0 + 0.75)]
    if split:
        rows.append(("Windshield Frame Middle", (y0 + y1) / 2))
    for nm, yy in rows:
        xx = x - 0.7 - math.tan(math.radians(lean)) * (yy - y0)
        m.add(nm, "Box", (xx, yy, 0), (1.6, 1.5 if "Middle" not in nm else 1.2, 2 * half + 1), color=frame,
              rot=rot, part="Windshield")
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Windshield Post", "Box", (x - 0.7 - dx, (y0 + y1) / 2 - 1, sz * (half + post_w / 2)),
              (1.8, y1 - y0 + 2, post_w), color=frame, rot=rot, part="Windshield")


def radiator_shell(m, info, *, ys, top_rise=6.0, color=BRASS, core=(0.12, 0.12, 0.12), depth=6.0, peak=0.0,
                   cap=True, width_add=1.5, bars=0, paint=False, bar_color=None):
    """The radiator standing at the front of the hood: a shell (brass, nickel, chrome or painted) round a dark
    core (the "Grille" part), a cap on top. peak: the top rises to a point in the middle by this much (Model A)."""
    x0 = info["x_rad"]
    yh = info["yh"]
    hh = info["hood_hw"] + width_add
    m.span("Radiator Shell", "Box", x0 - 0.5, x0 + depth, ys - 2, yh + top_rise, -hh, hh, color=color, edge=1.4,
           steps=2, smooth=True, part="Grille", paint=paint)
    if peak > 0:
        m.add("Radiator Shell Peak", "Wedge", (x0 + depth / 2 - 0.2, yh + top_rise + peak / 2 - 0.2, 0),
              (depth - 0.4, peak, 2 * hh - 2), color=color, part="Grille", rot=(0, 0, 0))
    m.span("Grille", "Box", x0 + depth - 0.4, x0 + depth + 0.6, ys + 2, yh + top_rise - 4, -(hh - 4.5), hh - 4.5,
           color=core, finish=GRILLE)
    for i in range(bars):
        z = -(hh - 6) + (2 * hh - 12) * (i + 0.5) / bars
        m.add(f"Grille Bar {i + 1}", "Box", (x0 + depth + 0.9, (ys + yh + top_rise) / 2 - 1, z),
              (0.8, yh + top_rise - ys - 8, 0.9), color=bar_color or color, paint=paint and bar_color is None,
              part="Grille")
    if cap:
        m.add("Radiator Cap", "Round", (x0 + depth / 2 - 0.5, yh + top_rise + peak + 1.4, 0), (4, 3.0, 4),
              color=color if color in (BRASS, CHROME, NICKEL) else CHROME, part="Grille")
    return x0 + depth


def fenders_boards(m, info, *, axf, axr, R, ys, front=dict(), rear=dict(), yrb, x_rb0, x_rb1, width=16.0, inset=9.0,
                   color=None, mat=(0.16, 0.16, 0.16), apron=True, thick=1.8, crown=1.6, rnd=0.45):
    """Front fenders (sweeping down to the running boards), rear fenders, the boards and the splash aprons under the
    body. color None: body paint, else that fixed color (black fenders on a colored body). Returns shell names."""
    zw, hw = info["zw"], info["hw"]
    zi, zo = zw - inset, zw - inset + width
    paint = dict(paint=True) if color is None else dict(color=color)
    fa = dict(gap=4, a0=28, a1=150, x_front=axf + R + 14, y_front=G + R + 10, x_back=x_rb1, y_back=yrb + 1)
    fa.update(front)
    sweep_fender(m, "Front Fender", fender_line(axf, R, **fa), zi, zo, thick=thick, crown=crown, rnd=rnd,
                 part="Front Fender", **paint)
    ra = dict(gap=4, a0=35, a1=170, x_front=x_rb0, y_front=yrb + 1)
    ra.update(rear)
    sweep_fender(m, "Rear Fender", fender_line(axr, R, **ra), zi, zo, thick=thick, crown=crown, rnd=rnd,
                 part="Rear Fender", **paint)
    m.pair("Running Board", "Box", x_rb0 - 2, x_rb1 + 2, yrb - 1.6, yrb + 1.2, zi + 1, zo - 1, **paint)
    for side in ("Left", "Right"):
        sz = 1 if side == "Left" else -1
        m.add(f"{side} Running Board Mat", "Box", ((x_rb0 + x_rb1) / 2, yrb + 1.4, sz * (zi + zo) / 2),
              (x_rb1 - x_rb0 - 8, 0.4, zo - zi - 6), color=mat, part=f"{side} Running Board")
    out = []
    if apron and zi + 2 - (hw - 6) > 0.5:
        m.pair("Splash Apron", "Box", x_rb0 - 2, x_rb1 + 2, yrb - 1, ys + 2, hw - 6, zi + 2, **paint)
        out = ["Left Splash Apron", "Right Splash Apron"]
    return out


def lamp_bar_lamps(m, info, *, x, y, z, dia, bar_y, color=BLACK, rim=BRASS, bar_color=BLACK):
    """Headlamps standing on a cross bar between the front fenders (the prewar way)."""
    zw = info["zw"]
    m.span("Lamp Bar", "Box", x - 5, x - 3, bar_y - 1, bar_y + 1, -(zw - 6), zw - 6, color=bar_color, node=FRAME)
    for side, sz in (("Left", 1), ("Right", -1)):
        stalk_lamp(m, f"{side} Headlight", x, y, sz * z, dia, stalk_to=bar_y, part="Headlights", color=color, rim=rim)
    return ["Lamp Bar"]


def spare_on_back(m, x, y, R, *, tire=TIRE_GRAY, wire=True, part="Spare Tire", cover=None):
    """A spare wheel standing on the tail (facing back)."""
    m.add(part, "Wheel", (x, y, 0), (2 * R, 2 * R, 5), color=CHROME if wire else WOOD, region=GEAR,
          spokes=36 if wire else 3, rot=(0, 90, 0), part=part)
    m.add("Spare Mount", "Box", (x + 4, y, 0), (6, 4, 4), color=BLACK, region=GEAR, part=part)
    m.add(part + " Hub", "Round", (x - 2.4, y, 0), (2 * R * 0.4, 1.2, 2 * R * 0.4), color=CHROME, rot=(0, 0, 90),
          region=GEAR, part=part)
    if cover:
        m.add("Spare Cover", "Round", (x - 2.2, y, 0), (2 * R * 0.9, 1.4, 2 * R * 0.9), color=cover, rot=(0, 0, 90),
              region=GEAR, part=part)


def old_finish(m):
    """After finish_car on an old car: the kit's modern yellow shocks in black like the rest of the chassis."""
    for p in m.pieces:
        if p.get("part") in ("Front Shocks", "Rear Shocks"):
            c = p["color"]
            if c[0] > 0.6 and c[1] > 0.5 and c[2] < 0.3:
                p["color"] = [0.10, 0.10, 0.11]
    return m
