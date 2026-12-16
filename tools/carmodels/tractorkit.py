"""Farm tractors (kind "tractor", ids 950-999): shared pieces, the stock tractor, upgrades, prices, bolts and the order
of work. Built like the off-road machines (offroadkit.KindModel): 64 units a meter, +x front, +z left, ground G.

tractor(name, **spec) builds a stock tractor (TRACTOR defaults, see the keys); up_*() add upgrades (custom parts);
tractor_rules(m) writes MAKE CAR's part setup (prices, bolts, swaps, remove/attach order). scale_model() shrinks a
whole model (garden tractors, riding mowers). Pick page and Fett's picks: memory tractors.md (Dec 14 2026).
"""
import math
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from offroadkit import KindModel, tyre_profile  # noqa: E402
from parts import G, BLACK, DARK, GRAY, CHROME, WHITE, RED, AMBER, GLASS, TAN, PLAIN, GRILLE, LIGHT, TREAD, GLASSF, \
    ENGINE, BODY, GEAR, part_box  # noqa: E402,F401

CAST = (0.30, 0.30, 0.31)     # cast iron (unpainted)
RUBBER = (0.10, 0.10, 0.11)
SEATPAN = (0.15, 0.15, 0.16)
YELLOW = (0.95, 0.78, 0.12)
FLAME_O = (1.0, 0.45, 0.05)
FLAME_Y = (1.0, 0.85, 0.25)
NOS_BLUE = (0.10, 0.35, 0.85)
LAMP = (0.96, 0.95, 0.86)


class TractorModel(KindModel):
    """A KindModel without the 400-piece cap (rigs-1 raised the game's cap to 1000)."""

    def save(self, path):
        assert len(self.pieces) <= 1000, (self.name, len(self.pieces))
        import json
        from bikekit import BikeModel
        doc = BikeModel.save(self, path)
        doc["kind"] = self.kind
        with open(path, "w") as f:
            json.dump(doc, f, indent=1)
        return doc

    def box(self, name, pos, size, color=GRAY, **kw):
        kw.setdefault("edge", min(1.5, min(size) * 0.3))
        kw.setdefault("steps", 1 if min(size) < 3 else 2)
        return self.add(name, "Box", pos, size, color, **kw)

    def rnd(self, name, pos, d, length, color=GRAY, axis="y", **kw):
        rot = kw.pop("rot", None) or {"x": (0, 0, 90), "y": (0, 0, 0), "z": (90, 0, 0)}[axis]
        kw.setdefault("smooth", True)
        return self.add(name, "Round", pos, (d, length, d), color, rot=rot, **kw)

    def spin(self, name, pos, profile, color=GRAY, axis="z", sides=28, **kw):
        r = max(q[0] for q in profile)
        lo, hi = min(q[1] for q in profile), max(q[1] for q in profile)
        rot = {"x": (0, 0, 90), "y": (0, 0, 0), "z": (90, 0, 0)}[axis]
        kw.setdefault("smooth", True)
        return self.add(name, "Spin", pos, (2 * r, max(hi - lo, 0.25), 2 * r), color, rot=rot,
                        points=[[round(a, 2), round(b, 2)] for a, b in profile], sides=sides, **kw)


# ------------------------------------------------------------------------------------------------------------------
# Wheels

def ag_tire(m, part, x, y, z, R, w, rim_r, *, lugs=18, out=1, color=RUBBER, white=False, pull=False, chunky=False):
    """A rear farm tire: rounded casing and chevron bar lugs across the crown (two half-bars per step, staggered)."""
    h = w / 2
    m.spin(f"{part} Casing", (x, y, z), tyre_profile(R - 1.5, w, rim_r, bulge=0.8), color, region=GEAR, sides=32,
           finish=TREAD, part=part)
    n = lugs
    lug_h = 2.6 if chunky else (3.2 if not pull else 4.2)
    lug_t = 5.0 if chunky else 2.2
    for k in range(n):
        a = 2 * math.pi * k / n
        for half, sg in (("A", 1), ("B", -1)):
            aa = a + (0.0 if sg > 0 else math.pi / n)
            cx, cy = x + (R - 1.0) * math.cos(aa), y + (R - 1.0) * math.sin(aa)
            zz = z + sg * h * 0.30
            m.add(f"{part} Lug {k + 1}{half}", "Box", (cx, cy, zz), (lug_t, lug_h, h * 0.95), color, region=GEAR,
                  rot=(0, sg * (12 if chunky else 32 if not pull else 20), math.degrees(aa) + 90), edge=0.8 if chunky else 0.5,
                  steps=1, part=part)
    if white:
        m.spin(f"{part} Whitewall", (x, y, z + out * (h + 0.3)), [(rim_r + 1.5, 0), (rim_r + (R - rim_r) * 0.55, 0),
                                                                  (rim_r + (R - rim_r) * 0.55, out * 0.5), (rim_r + 1.5, out * 0.5)],
               WHITE, region=GEAR, part=part)


def front_tire(m, part, x, y, z, R, w, rim_r, *, ribs=3, color=RUBBER, white=False, out=1):
    """A front steering tire: rounded casing with raised circumferential ribs (the classic tri-rib)."""
    h = w / 2
    m.spin(f"{part} Casing", (x, y, z), tyre_profile(R - 0.8, w, rim_r, bulge=0.5), color, region=GEAR, finish=TREAD,
           part=part)
    for k in range(ribs):
        zz = z + (k - (ribs - 1) / 2) * (w * 0.28)
        m.spin(f"{part} Rib {k + 1}", (x, y, zz), [(R - 2.5, -0.7), (R, -0.4), (R, 0.4), (R - 2.5, 0.7)], color,
               region=GEAR, part=part, sides=32)
    if white:
        m.spin(f"{part} Whitewall", (x, y, z + out * (h + 0.2)), [(rim_r + 1, 0), (rim_r + (R - rim_r) * 0.6, 0),
                                                                  (rim_r + (R - rim_r) * 0.6, out * 0.5), (rim_r + 1, out * 0.5)],
               WHITE, region=GEAR, part=part)


def ag_rim(m, part, x, y, z, rim_r, w, *, color, out=1, lugs=8, center="disc", chrome=False):
    """A farm wheel: steel rim (barrel), a painted center disc (or open spokes), hub, lug nuts and a cap."""
    h = w / 2
    rim_col = CHROME if chrome else color
    m.spin(f"{part} Rim", (x, y, z), [(rim_r, -h + 0.5), (rim_r + 1.2, -h + 0.2), (rim_r + 1.2, -h + 1.4), (rim_r - 0.3, -h + 2.2),
                                      (rim_r - 0.3, h - 2.2), (rim_r + 1.2, h - 1.4), (rim_r + 1.2, h - 0.2), (rim_r, h - 0.5),
                                      (rim_r - 0.8, h - 0.5), (rim_r - 0.8, -h + 0.5), (rim_r, -h + 0.5)], rim_col, region=GEAR, part=part,
           sides=32)
    zo = z + out * (h * 0.35)
    if center == "disc":
        m.spin(f"{part} Center", (x, y, zo), [(0, 0), (rim_r * 0.45, 0), (rim_r * 0.55, -out * 1.2), (rim_r - 0.6, -out * 1.6),
                                              (rim_r - 0.6, -out * 2.4), (0, -out * 2.4)], rim_col, region=GEAR, part=part, sides=28)
        for k in range(6 if rim_r > 20 else 4):
            a = 2 * math.pi * k / (6 if rim_r > 20 else 4) + 0.26
            m.rnd(f"{part} Hole {k + 1}", (x + rim_r * 0.74 * math.cos(a), y + rim_r * 0.74 * math.sin(a), zo - out * 0.9),
                  rim_r * 0.16, 0.6, (0.07, 0.07, 0.08), axis="z", region=GEAR, part=part)
    else:  # spokes
        for k in range(8):
            a = 2 * math.pi * k / 8
            m.add(f"{part} Spoke {k + 1}", "Box", (x + rim_r * 0.5 * math.cos(a), y + rim_r * 0.5 * math.sin(a), zo - out * 1),
                  (rim_r * 0.95, 1.6, 1.4), rim_col, region=GEAR, rot=(0, 0, math.degrees(a)), edge=0.4, steps=1, part=part)
    hub_d = max(6.0, rim_r * 0.42)
    m.rnd(f"{part} Hub", (x, y, zo + out * 0.6), hub_d, 2.6, color if not chrome else CHROME, axis="z", region=GEAR, part=part)
    for k in range(lugs):
        a = 2 * math.pi * k / lugs
        m.rnd(f"{part} Lug Nut {k + 1}", (x + hub_d * 0.36 * math.cos(a), y + hub_d * 0.36 * math.sin(a), zo + out * 2.2),
              max(0.8, hub_d * 0.1), 1.2, CHROME, axis="z", region=GEAR, part=part)
    m.add(f"{part} Cap", "Ball", (x, y, zo + out * 2.4), (hub_d * 0.42, hub_d * 0.42, 2.4), CHROME if chrome else CAST, region=GEAR,
          smooth=True, part=part)


def steel_wheel(m, part, tyre_part, x, y, z, R, w, *, color, out=1, front=False):
    """An early steel wheel: a painted band with spade lugs (rear) or a center rib (front), round spokes and a hub."""
    h = w / 2
    m.spin(f"{tyre_part} Band", (x, y, z), [(R - 3, -h), (R - 1, -h), (R - 1, h), (R - 3, h), (R - 3, -h)], color, region=GEAR, sides=32,
           paint=False, part=tyre_part)
    if front:
        m.spin(f"{tyre_part} Rib", (x, y, z), [(R - 1.2, -1), (R + 0.6, -0.5), (R + 0.6, 0.5), (R - 1.2, 1)], color, region=GEAR, part=tyre_part)
    else:
        for k in range(16):
            a = 2 * math.pi * k / 16
            m.add(f"{tyre_part} Spade {k + 1}", "Wedge", (x + R * math.cos(a), y + R * math.sin(a), z), (2.4, 3.6, w * 0.8), CAST,
                  region=GEAR, rot=(0, 0, math.degrees(a) - 90), part=tyre_part)
    n = 10 if not front else 8
    for k in range(n):
        a = 2 * math.pi * k / n
        m.add(f"{part} Spoke {k + 1}", "Round", (x + (R - 3) * 0.5 * math.cos(a), y + (R - 3) * 0.5 * math.sin(a), z + out * 1.5),
              (1.6, R - 4, 1.6), color, region=GEAR, rot=(0, 0, math.degrees(a) - 90), smooth=True, part=part)
    m.rnd(f"{part} Hub", (x, y, z + out * 2), max(6, R * 0.28), 6, CAST, axis="z", region=GEAR, part=part)
    for k in range(6):
        a = 2 * math.pi * k / 6
        m.rnd(f"{part} Lug Nut {k + 1}", (x + R * 0.09 * math.cos(a), y + R * 0.09 * math.sin(a), z + out * 5.2), 0.9, 1.2, CHROME,
              axis="z", region=GEAR, part=part)


# ------------------------------------------------------------------------------------------------------------------
# The tractor

TRACTOR = dict(
    style="rowcrop", front="wide", axr=-52.0, axf=92.0, Rr=46.0, wr=19.0, rim_r=31.0, Rf=22.0, wf=8.0, rim_f=11.5,
    track_r=52.0, track_f=40.0, hood_top=92.0, hood_w=15.0, hood_x0=-2.0, hood_x1=112.0, nose="round",
    paint=(0.72, 0.10, 0.08), rim_color=(0.92, 0.88, 0.80), seat_y=96.0, fenders="flat", stack=True, cab=False,
    chassis=CAST, engine_color=None, side_panels=True, lugs=18, white_front=False, chrome=False, lights=True,
    sound="four_small", pull=False, steel=False, crank=False, flywheel=False, pony=False, mfwd=False, deck=False,
    diesel=False, front_lugs=None,
)


def tractor(name, **kw):
    s = dict(TRACTOR)
    s.update(kw)
    m = TractorModel(name, s["sound"], "tractor")
    m.s = s
    P = s["paint"]
    ec = s["engine_color"] or P
    xr, xf, Rr, Rf = s["axr"], s["axf"], s["Rr"], s["Rf"]
    yr, yf = G + Rr, G + Rf
    ht, hw, hx0, hx1 = G + s["hood_top"], s["hood_w"], s["hood_x0"], s["hood_x1"]
    tr, tf = s["track_r"], s["track_f"]

    # --- rear wheels and tires ---------------------------------------------------------------------------------
    for side, sg in (("Left", 1), ("Right", -1)):
        if s["steel"]:
            steel_wheel(m, f"{side} Rear Wheel", f"{side} Rear Tire", xr, yr, sg * tr, Rr, s["wr"], color=s["rim_color"], out=sg)
        else:
            ag_tire(m, f"{side} Rear Tire", xr, yr, sg * tr, Rr, s["wr"], s["rim_r"], lugs=s["lugs"], out=sg, pull=s["pull"])
            ag_rim(m, f"{side} Rear Wheel", xr, yr, sg * tr, s["rim_r"], s["wr"] * 0.9, color=s["rim_color"], out=sg,
                   chrome=s["chrome"])

    # --- backbone: transmission / differential housing, final drives, clutch housing -----------------------
    m.box("Transmission Case", (-18, G + 50, 0), (66, 34, 30), ec, region=GEAR, paint=True, edge=4, steps=2,
          part="Transmission")
    m.box("Differential Housing", (xr, yr - 1, 0), (34, 40, 36), ec, region=GEAR, paint=True, edge=6, steps=2,
          part="Differential")
    m.box("Rockshaft Housing", (xr + 6, yr + 22, 0), (26, 8, 24), ec, region=GEAR, paint=True, edge=2, part="Hydraulic Lift")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.rnd(f"{side} Final Drive Case", (xr, yr, sg * (tr * 0.5 + 9)), 22, tr - 30, ec, axis="z", region=GEAR, paint=True,
              part=f"{side} Final Drive")
        m.rnd(f"{side} Axle Shaft", (xr, yr, sg * (tr - 12)), 9, 14, CAST, axis="z", region=GEAR, part=f"{side} Final Drive")
        m.rnd(f"{side} Brake Drum", (xr + 4, yr - 6, sg * 22), 18, 6, CAST, axis="z", region=GEAR, part=f"{side} Brake")
    # --- engine: open-sided four, the classic look ---------------------------------------------------------------
    ex1 = hx1 - 16.0
    ex0 = max(hx0 + 26.0, ex1 - 64.0)
    m.box("Clutch Housing", ((ex0 + 15) / 2, G + 48, 0), (max(10, ex0 - 15 + 6), 30, 26), ec, region=GEAR, paint=True, edge=4, part="Clutch")
    eb = G + 34
    m.box("Engine Block Body", ((ex0 + ex1) / 2, eb + 15, 0), (ex1 - ex0, 30, 22), ec, region=ENGINE, paint=True, special=1,
          edge=3, part="Engine Block")
    m.box("Oil Pan", ((ex0 + ex1) / 2, eb - 2, 0), (ex1 - ex0 - 6, 8, 20), ec, region=ENGINE, paint=True, edge=2)
    m.box("Cylinder Head Body", ((ex0 + ex1) / 2, eb + 34, 0), (ex1 - ex0 - 4, 9, 19), ec, region=ENGINE, paint=True, edge=2,
          part="Cylinder Head")
    m.box("Valve Cover Body", ((ex0 + ex1) / 2, eb + 41, 0), (ex1 - ex0 - 12, 5, 15), ec, region=ENGINE, paint=True, edge=2,
          part="Valve Cover")
    m.rnd("Oil Filler", (ex0 + 10, eb + 46, 0), 4, 4, CAST, region=ENGINE, part="Valve Cover")
    # left side: carburetor, manifold, magneto; right side: generator, starter, oil filter
    m.box("Intake Manifold", ((ex0 + ex1) / 2, eb + 26, 13.5), (ex1 - ex0 - 18, 5, 5), CAST, region=ENGINE, edge=1.5)
    m.box("Carburetor Body", ((ex0 + ex1) / 2, eb + 18, 17), (8, 9, 7), (0.70, 0.66, 0.55), region=ENGINE, edge=1.2,
          part="Carburetor")
    m.box("Magneto Body", (ex1 - 10, eb + 20, 15), (9, 10, 7), (0.12, 0.12, 0.13), region=ENGINE, edge=1.5, part="Magneto")
    m.rnd("Magneto Cap", (ex1 - 10, eb + 26.5, 15), 6, 3, (0.45, 0.2, 0.1), region=ENGINE, part="Magneto")
    for i in range(4):
        xx = ex0 + 8 + i * (ex1 - ex0 - 16) / 3
        m.tube(f"Plug Wire {i + 1}", [(ex1 - 10, eb + 28, 15), (xx, eb + 40, 11), (xx, eb + 36, 9.5)], 0.9, BLACK,
               region=ENGINE, part="Spark Plug Wires")
        m.rnd(f"Spark Plug {i + 1}", (xx, eb + 35, 9.8), 1.6, 3, WHITE, axis="z", region=ENGINE, part="Spark Plugs")
    m.box("Exhaust Manifold", ((ex0 + ex1) / 2, eb + 24, -13.5), (ex1 - ex0 - 14, 6, 5), (0.35, 0.26, 0.22), region=ENGINE,
          edge=1.5)
    m.rnd("Generator Body", (ex1 - 8, eb + 28, -15), 9, 20, (0.14, 0.14, 0.15), axis="x", region=ENGINE, part="Generator")
    m.rnd("Starter Body", (ex0 + 4, eb + 8, -15), 8, 16, (0.14, 0.14, 0.15), axis="x", region=ENGINE, special=2, part="Starter")
    m.rnd("Oil Filter Can", (ex0 + 18, eb + 10, -15), 8, 12, (0.85, 0.75, 0.2), region=ENGINE, part="Oil Filter")
    m.add("Fan Blades", "Wheel", (ex1 + 4, eb + 26, 0), (24, 24, 3), DARK, region=ENGINE, special=3, rot=(0, 90, 0), part="Fan")
    m.rnd("Water Pump Body", (ex1 + 1, eb + 20, 0), 8, 5, CAST, axis="x", region=ENGINE, part="Water Pump")
    m.box("Radiator Core", (hx1 - 6, G + 64, 0), (6, 44, 24), DARK, region=ENGINE, finish=GRILLE, part="Radiator")
    m.rnd("Radiator Cap", (hx1 - 6, ht + 2, 0), 5, 3, CHROME, region=ENGINE, part="Radiator")
    m.tube("Upper Hose", [(ex1, eb + 36, 0), (hx1 - 9, ht - 8, 0)], 3.2, BLACK, region=ENGINE, part="Radiator Hoses")
    m.tube("Lower Hose", [(ex1, eb + 12, 4), (hx1 - 9, G + 46, 4)], 3.2, BLACK, region=ENGINE, part="Radiator Hoses")
    m.box("Battery Box", (hx1 - 22, G + 44, 0), (12, 12, 18), BLACK, region=ENGINE, edge=1.2, part="Battery")

    # --- hood, grille, fuel tank -----------------------------------------------------------------------------------
    if s["nose"] == "round":  # styled 1940s-50s: rounded nose with a tall bar grille
        secs = [(hx0, ht - 16, ht, hw, hw, 0.55), (hx1 - 18, ht - 16, ht, hw, hw, 0.55), (hx1, ht - 18, ht - 1, hw - 1, hw - 1.5, 0.6)]
        m.shell("Hood Shell", ((hx0 + hx1) / 2, ht - 8, 0), [(x - (hx0 + hx1) / 2, y0 - (ht - 8), y1 - (ht - 8), w0, w1, r)
                                                            for x, y0, y1, w0, w1, r in secs], P, paint=True, region=BODY, part="Hood")
        nsecs = [(0, G + 34, ht - 2, hw - 1, hw - 1, 0.45), (8, G + 36, ht - 4, hw - 3, hw - 4, 0.6), (11, G + 40, ht - 10, hw - 6, hw - 7, 0.8)]
        m.shell("Grille Shell", (hx1 + 4, (G + 34 + ht) / 2, 0),
                [(x - 4, y0 - (G + 34 + ht) / 2, y1 - (G + 34 + ht) / 2, w0, w1, r) for x, y0, y1, w0, w1, r in nsecs],
                P, paint=True, region=BODY, part="Grille")
        for i in range(7):  # horizontal grille bars across the nose
            yy = G + 40 + i * (ht - G - 52) / 6
            m.box(f"Grille Bar {i + 1}", (hx1 + 12, yy, 0), (2, 2.2, 2 * hw - 8), (0.12, 0.12, 0.12), region=BODY, edge=0.6, part="Grille")
    else:  # square nose (utility, modern)
        m.box("Hood Top", ((hx0 + hx1) / 2, ht - 7, 0), (hx1 - hx0, 14, 2 * hw), P, paint=True, region=BODY, edge=3, steps=2,
              part="Hood")
        m.box("Grille Frame", (hx1 + 3, (G + 36 + ht) / 2, 0), (6, ht - G - 36, 2 * hw), P, paint=True, region=BODY, edge=2.5,
              part="Grille")
        m.box("Grille Mesh", (hx1 + 6.2, (G + 40 + ht) / 2 - 2, 0), (1, ht - G - 50, 2 * hw - 6), (0.1, 0.1, 0.1), region=BODY,
              finish=GRILLE, part="Grille")
    if s["side_panels"]:
        for side, sg in (("Left", 1), ("Right", -1)):
            m.box(f"{side} Hood Panel", ((hx0 + hx1) / 2 + 6, ht - 22, sg * (hw - 0.8)), (hx1 - hx0 - 30, 12, 1.6), P, paint=True,
                  region=BODY, edge=0.6, part="Side Panels")
            for j in range(4):
                m.box(f"{side} Louver {j + 1}", (hx1 - 30 - j * 7, ht - 22, sg * (hw + 0.1)), (4, 9, 0.6), (0.12, 0.12, 0.12),
                      region=BODY, edge=0.2, steps=1, part="Side Panels")
    m.rnd("Fuel Cap", (hx0 + 22, ht + 1.2, 0), 6, 2.4, CHROME, region=BODY, part="Fuel Tank")
    m.box("Fuel Tank Body", (hx0 + 30, ht - 9, 0), (50, 12, 2 * hw - 4), P, paint=True, region=BODY, edge=3, part="Fuel Tank")
    m.box("Sediment Bowl Valve", (hx0 + 14, ht - 17, 6), (3, 3, 3), (0.7, 0.62, 0.3), region=BODY, part="Fuel Tank")
    m.rnd("Sediment Bowl", (hx0 + 14, ht - 21, 6), 3.6, 4, GLASS, region=BODY, finish=GLASSF, part="Fuel Tank")
    if s["lights"]:
        for side, sg in (("Left", 1), ("Right", -1)):
            m.tube(f"{side} Light Bracket", [(hx1 - 14, ht - 14, sg * hw), (hx1 - 12, ht - 10, sg * (hw + 6))], 1.4, CAST, region=BODY,
                   part="Headlights")
            m.rnd(f"{side} Headlight Housing", (hx1 - 11, ht - 8, sg * (hw + 7)), 9, 7, P, axis="x", region=BODY, paint=True,
                  part="Headlights")
            m.rnd(f"{side} Headlight Lens", (hx1 - 7.2, ht - 8, sg * (hw + 7)), 7.4, 0.8, LAMP, axis="x", region=BODY, finish=LIGHT,
                  part="Headlights")

    # --- exhaust stack, air intake ---------------------------------------------------------------------------------
    if s["stack"]:
        sx = ex1 - 18
        m.tube("Exhaust Elbow", [(sx, eb + 24, -13.5), (sx, eb + 24, -6), (sx, ht - 2, -6)], 4.4, (0.35, 0.26, 0.22), region=ENGINE,
               part="Exhaust Stack")
        m.rnd("Muffler Can", (sx, ht + 12, -6), 7.5, 16, BLACK if not s["chrome"] else CHROME, region=ENGINE, part="Exhaust Stack")
        m.rnd("Stack Pipe", (sx, ht + 28, -6), 4.4, 18, BLACK if not s["chrome"] else CHROME, region=ENGINE, part="Exhaust Stack")
        m.box("Rain Cap", (sx + 1.5, ht + 38, -6), (5.5, 0.6, 5.5), CAST, region=ENGINE, rot=(0, 0, 25), part="Exhaust Stack")
        m.rnd("Air Intake Pipe", (sx + 14, ht + 7, 4), 4.2, 14, BLACK, region=ENGINE, part="Air Cleaner")
        m.rnd("Precleaner Bowl", (sx + 14, ht + 16, 4), 7, 6, GLASS, region=ENGINE, finish=GLASSF, part="Air Cleaner")
        m.rnd("Precleaner Cap", (sx + 14, ht + 20, 4), 7.6, 2, CAST, region=ENGINE, part="Air Cleaner")
        m.rnd("Oil Bath Cleaner", (ex0 + 6, eb + 30, 15), 9, 18, BLACK, region=ENGINE, part="Air Cleaner")
    else:  # no stack (orchard, garden, mower): the air cleaner is a canister on the engine under the hood
        m.rnd("Air Cleaner Canister", (ex0 + 6, eb + 30, 15), 8, 12, BLACK, region=ENGINE, part="Air Cleaner")

    # --- front end ------------------------------------------------------------------------------------------------
    fx = xf
    if s["front"] == "narrow":  # tricycle: a pedestal under the nose and twin wheels close together
        m.box("Front Pedestal", (fx + 6, G + 40, 0), (16, 28, 14), ec, region=GEAR, paint=True, edge=3, part="Front Pedestal")
        m.rnd("Spindle Post", (fx, yf + 8, 0), 7, 16, CAST, region=GEAR, part="Front Pedestal")
        m.rnd("Twin Axle", (fx, yf, 0), 4, 18, CAST, axis="z", region=GEAR, part="Front Axle")
        fz = 7.5
    else:
        m.box("Front Bolster", (fx + 4, G + 40, 0), (18, 14, 24), ec, region=GEAR, paint=True, edge=3, part="Front Bolster")
        m.box("Axle Beam", (fx, yf + 6, 0), (8, 7, 2 * tf - 16), ec, region=GEAR, paint=True, edge=2, part="Front Axle")
        for side, sg in (("Left", 1), ("Right", -1)):
            m.rnd(f"{side} Spindle", (fx, yf + 4, sg * (tf - 7)), 4, 12, CAST, region=GEAR, part="Front Axle")
        m.tube("Tie Rod Bar", [(fx - 8, yf + 2, tf - 8), (fx - 8, yf + 2, -tf + 8)], 1.6, CAST, region=GEAR, part="Tie Rod")
        fz = tf
    for side, sg in (("Left", 1), ("Right", -1)):
        if s["steel"]:
            steel_wheel(m, f"{side} Front Wheel", f"{side} Front Tire", fx, yf, sg * fz, Rf, s["wf"], color=s["rim_color"], out=sg, front=True)
            continue
        if s["mfwd"] or s["front_lugs"]:
            ag_tire(m, f"{side} Front Tire", fx, yf, sg * fz, Rf, s["wf"], s["rim_f"], lugs=s["front_lugs"] or 16, out=sg, pull=s["pull"])
        else:
            front_tire(m, f"{side} Front Tire", fx, yf, sg * fz, Rf, s["wf"], s["rim_f"], white=s["white_front"], out=sg)
        ag_rim(m, f"{side} Front Wheel", fx, yf, sg * fz, s["rim_f"], s["wf"] * 0.85, color=s["rim_color"], out=sg, lugs=6,
               chrome=s["chrome"])
    if s["mfwd"]:  # front-wheel assist: a driven axle housing with a center diff and a drive shaft back to the transmission
        m.box("Front Drive Housing", (fx, yf, 0), (12, 12, 2 * fz - 20), ec, region=GEAR, paint=True, edge=3, part="Front Axle")
        m.add("Front Differential Case", "Ball", (fx, yf, 0), (18, 18, 18), ec, region=GEAR, paint=True, smooth=True, part="Front Differential")
        m.rnd("Front Drive Shaft", ((fx + 10) / 2, G + 30, 0), 4, abs(fx - 10), CAST, axis="x", region=GEAR, part="Front Drive Shaft")

    # --- operator station: platform, fenders, seat, wheel, pedals, levers -----------------------------------------
    plat_y = G + 58
    m.box("Platform Deck", (xr - 2, plat_y, 0), (54, 2.4, 2 * (tr - 14)), (0.18, 0.18, 0.19), region=BODY, edge=0.6, finish=GRILLE,
          part="Platform")
    for side, sg in (("Left", 1), ("Right", -1)):
        fz0, fz1 = sg * (tr - s["wr"] / 2 - 3), sg * (tr + s["wr"] / 2 + 3)
        r_in, r_out = Rr + 3, Rr + 5.5
        if s["fenders"] == "flat":  # "flat-top" fenders: an arc with flat tops reaching over to a handrail
            pts = []
            for a in range(15, 166, 10):
                pts.append((xr + r_out * math.cos(math.radians(a)), yr + r_out * math.sin(math.radians(a))))
            for a in range(165, 14, -10):
                pts.append((xr + r_in * math.cos(math.radians(a)), yr + r_in * math.sin(math.radians(a))))
            m.outline(f"{side} Fender Arc", pts, min(fz0, fz1), max(fz0, fz1), color=P, paint=True, region=BODY, part=f"{side} Fender")
        elif s["fenders"] == "orchard":  # sweeping fenders over the whole top of the wheel, out past the tire
            pts = []
            for a in range(-5, 186, 10):
                pts.append((xr + (r_out + 3) * math.cos(math.radians(a)), yr + (r_out + 3) * math.sin(math.radians(a))))
            for a in range(185, -6, -10):
                pts.append((xr + r_in * math.cos(math.radians(a)), yr + r_in * math.sin(math.radians(a))))
            m.outline(f"{side} Fender Arc", pts, min(fz0, fz1) - sg * 2, max(fz0, fz1) + sg * 2 if sg > 0 else max(fz0, fz1),
                      color=P, paint=True, region=BODY, part=f"{side} Fender")
        elif s["fenders"] == "small":
            pts = []
            for a in range(40, 141, 10):
                pts.append((xr + r_out * math.cos(math.radians(a)), yr + r_out * math.sin(math.radians(a))))
            for a in range(140, 39, -10):
                pts.append((xr + r_in * math.cos(math.radians(a)), yr + r_in * math.sin(math.radians(a))))
            m.outline(f"{side} Fender Arc", pts, min(fz0, fz1), max(fz0, fz1), color=P, paint=True, region=BODY, part=f"{side} Fender")
        # pedals: clutch on the left, split brakes on the right
        m.tube(f"{side} Pedal Arm", [(xr + 28, G + 46, sg * 17), (xr + 34, plat_y + 6, sg * 19)], 1.6, CAST, region=BODY,
               part="Pedals")
        m.box(f"{side} Pedal Pad", (xr + 35, plat_y + 7, sg * 19), (5, 1.2, 5), CAST, region=BODY, edge=0.3, part="Pedals")
        m.box(f"{side} Step", (xr + 30, G + 40, sg * (tr - 16)), (12, 1.4, 10), (0.18, 0.18, 0.19), region=BODY, finish=GRILLE,
              edge=0.3, part="Platform")
    sy = G + s["seat_y"]
    m.tube("Seat Spring Bar", [(xr + 12, yr + 22, 0), (xr - 14, sy - 8, 0), (xr - 20, sy - 5, 0)], 2.4, CAST, region=BODY, part="Seat")
    m.add("Seat Pan", "Spin", (xr - 22, sy, 0), (26, 6, 26), SEATPAN if not s["chrome"] else CHROME, region=BODY, smooth=True,
          points=[[0, -2], [11, -2], [13, 0], [13.5, 4], [12, 4], [10, 0.5], [0, 0.5]], sides=28, rot=(0, 0, -4), part="Seat")
    m.box("Seat Cushion", (xr - 22, sy + 1.5, 0), (18, 2.4, 20), (0.10, 0.10, 0.11), region=BODY, edge=1, part="Seat")
    # steering: the shaft runs along the hood to the steering gear up front (classic row-crop)
    wx, wy = xr + 6, sy + 22
    m.tube("Steering Shaft", [(hx1 - 22, ht + 1.5, 0), (hx0 + 4, ht + 3, 0), (wx + 4, wy - 2, 0)], 2.2, CAST, region=BODY,
           part="Steering Column")
    ring = [(9.5 + 1.2 * math.cos(math.radians(a)), 1.2 * math.sin(math.radians(a))) for a in range(0, 361, 45)]
    m.add("Steering Wheel Rim", "Spin", (wx, wy, 0), (21.4, 2.4, 21.4), BLACK, region=BODY, smooth=True, rot=(0, 0, 40),
          points=[[round(a, 2), round(b, 2)] for a, b in ring], sides=24, part="Steering Wheel")
    m.rnd("Steering Hub", (wx, wy, 0), 3.4, 2.2, BLACK, region=BODY, rot=(0, 0, 40), part="Steering Wheel")
    for k in range(3):  # three spokes in the wheel's tilted plane
        a = math.radians(90 + k * 120)
        c40, s40 = math.cos(math.radians(40)), math.sin(math.radians(40))
        m.tube(f"Steering Spoke {k + 1}", [(wx, wy, 0), (wx + 9 * math.cos(a) * c40, wy + 9 * math.cos(a) * s40, 9 * math.sin(a))], 0.9,
               BLACK, region=BODY, part="Steering Wheel")
    m.box("Dash Panel", (hx0 + 2, ht - 10, 0), (2, 16, 2 * hw - 2), P, paint=True, region=BODY, edge=0.6, part="Dash")
    for j, zz in enumerate((-6, 0, 6)):
        m.rnd(f"Gauge {j + 1}", (hx0 + 0.6, ht - 7, zz), 4.4, 1, WHITE, axis="x", region=BODY, finish=LIGHT, part="Gauges")
    m.tube("Gear Shift Lever", [(hx0 - 6, G + 64, 4), (hx0 - 12, G + 86, 6)], 1.3, CAST, region=BODY, part="Gear Shift")
    m.add("Shift Knob", "Ball", (hx0 - 12, G + 87, 6), (3, 3, 3), BLACK, region=BODY, smooth=True, part="Gear Shift")
    m.tube("Hydraulic Lever", [(xr + 6, yr + 24, -10), (xr + 10, yr + 36, -14)], 1.2, CAST, region=GEAR, part="Hydraulic Lift")
    m.add("Hydraulic Knob", "Ball", (xr + 10, yr + 37, -14), (2.6, 2.6, 2.6), RED, region=GEAR, smooth=True, part="Hydraulic Lift")
    m.box("Toolbox Body", (hx0 - 4, G + 54, -16), (12, 8, 6), P, paint=True, region=BODY, edge=1, part="Toolbox")

    # --- era pieces -------------------------------------------------------------------------------------------------
    if s["crank"]:  # hand crank through the grille to the crankshaft
        m.tube("Crank Handle", [(hx1 + 6, G + 44, 0), (hx1 + 14, G + 44, 0), (hx1 + 14, G + 36, 3), (hx1 + 16, G + 34, 7)], 1.6, CAST,
               region=ENGINE, part="Hand Crank")
    if s["flywheel"]:  # the two-cylinder's big flywheel on the left side, and a hand-turn rim
        m.rnd("Flywheel Disc", ((ex0 + ex1) / 2 - 18, eb + 16, hw + 6), 32, 4, CAST, axis="z", region=ENGINE, part="Flywheel")
        m.rnd("Flywheel Hub", ((ex0 + ex1) / 2 - 18, eb + 16, hw + 9), 9, 3, P, axis="z", region=ENGINE, paint=True, part="Flywheel")
    if s["pony"]:  # little gas pony motor that spins the diesel over
        m.box("Pony Motor Block", (ex0 + 10, eb + 30, -15), (16, 10, 8), CAST, region=ENGINE, edge=1.5, part="Pony Motor")
        m.rnd("Pony Motor Tank", (ex0 + 10, eb + 38, -15), 6, 12, P, axis="x", region=ENGINE, paint=True, part="Pony Motor")
    if s["diesel"]:  # injection pump in place of the carburetor's look
        m.box("Injection Pump Body", ((ex0 + ex1) / 2 + 8, eb + 14, 16), (16, 8, 6), (0.2, 0.2, 0.22), region=ENGINE, edge=1.2, part="Injection Pump")
    if s["deck"]:  # mower deck under the belly
        m.add("Mower Deck Shell", "Spin", ((xr + xf) / 2 + 6, G + 7, 0), (90, 6, 90), P, paint=True, region=GEAR, smooth=True,
              points=[[0, 3], [40, 3], [44, 1], [45, -3], [43, -3], [42, 0], [0, 0.5]], sides=32, rot=(0, 0, 0), part="Mower Deck")
        m.box("Deck Chute", ((xr + xf) / 2 + 6, G + 6, -48), (16, 6, 10), BLACK, region=GEAR, edge=1, part="Mower Deck")

    # --- rear: drawbar, 3-point hitch, PTO -----------------------------------------------------------------------
    m.box("Drawbar Bar", (xr - 22, G + 26, 0), (44, 2.4, 6), CAST, region=GEAR, edge=0.6, part="Drawbar")
    m.rnd("Drawbar Pin", (xr - 40, G + 28, 0), 2, 5, CHROME, region=GEAR, part="Drawbar")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Lower Link", [(xr + 4, G + 34, sg * 13), (xr - 44, G + 28, sg * 18)], 2.6, ec, region=GEAR, paint=True,
               part="Three-Point Hitch")
        m.tube(f"{side} Lift Rod", [(xr - 12, yr + 22, sg * 10), (xr - 30, G + 32, sg * 16)], 1.6, CAST, region=GEAR,
               part="Three-Point Hitch")
        m.add(f"{side} Lift Arm", "Box", (xr - 6, yr + 24, sg * 10), (16, 3, 3), ec, paint=True, region=GEAR, rot=(0, 0, -20),
              edge=0.8, part="Hydraulic Lift")
    m.tube("Top Link", [(xr - 14, yr + 10, 0), (xr - 42, yr - 2, 0)], 2.4, YELLOW, region=GEAR, part="Three-Point Hitch")
    m.rnd("PTO Stub", (xr - 24, G + 40, 0), 4, 10, CHROME, axis="x", region=GEAR, part="PTO Shaft")
    m.rnd("PTO Shield", (xr - 20, G + 44, 0), 12, 6, ec, axis="x", region=GEAR, paint=True, part="PTO Shaft")
    m.box("Tail Light Body", (xr - 8, yr + Rr * 0.75, -tr - 0.5), (4, 4, 3), RED, region=BODY, finish=LIGHT, edge=0.6, part="Tail Light")
    return m


# ------------------------------------------------------------------------------------------------------------------
# Upgrades (all custom parts)

def up_canopy(m, color=(0.95, 0.80, 0.12), lightbar=False, beacon=False):
    s = m.s
    xr, tr = s["axr"], s["track_r"]
    top = G + s["seat_y"] + 64
    for side, sg in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} ROPS Post", [(xr - 30, G + 46, sg * (tr - 14)), (xr - 32, top, sg * (tr - 14))], 3.4, BLACK, region=BODY, part="ROPS Frame")
    m.tube("ROPS Cross Bar", [(xr - 32, top, tr - 14), (xr - 32, top, -tr + 14)], 3.4, BLACK, region=BODY, part="ROPS Frame")
    m.box("Canopy Roof", (xr - 6, top + 3, 0), (70, 2.4, 2 * tr - 10), color, region=BODY, paint=False, edge=1.2, part="Canopy")
    m.box("Canopy Lip", (xr - 6, top + 1, 0), (72, 1.2, 2 * tr - 8), color, region=BODY, edge=0.5, part="Canopy")
    if lightbar:
        m.box("Light Bar Body", (xr + 28, top + 6.5, 0), (5, 5, 2 * tr - 20), BLACK, region=BODY, edge=1, part="Light Bar")
        for k in range(10):
            zz = -tr + 14 + k * (2 * tr - 28) / 9
            m.box(f"Light Bar LED {k + 1}", (xr + 30.8, top + 6.5, zz), (0.6, 3.4, 3.4), LAMP, region=BODY, finish=LIGHT, edge=0.2,
                  steps=1, part="Light Bar")
    if beacon:
        m.rnd("Beacon Base", (xr - 34, top + 5, tr - 20), 5, 1.6, BLACK, region=BODY, part="Amber Beacon")
        m.rnd("Beacon Dome", (xr - 34, top + 8, tr - 20), 4.4, 5, AMBER, region=BODY, finish=LIGHT, part="Amber Beacon")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Work Light", (xr - 36, top - 3, sg * (tr - 10)), (3, 4, 5), BLACK, region=BODY, edge=0.6, part="Work Lights")
        m.box(f"{side} Work Light Lens", (xr - 37.8, top - 3, sg * (tr - 10)), (0.6, 3, 4), LAMP, region=BODY, finish=LIGHT, edge=0.2,
              part="Work Lights")


def up_cab(m, color, lightbar=True):
    """A 1970s-style sound cab with big glass, a roof, a light bar and mirrors."""
    s = m.s
    xr, tr = s["axr"], s["track_r"]
    x0, x1 = xr - 34, s["hood_x0"] + 4
    y0, y1 = G + 60, G + s["seat_y"] + 62
    zw = tr - 12
    for nm, x in (("Rear", x0), ("Front", x1)):
        for side, sg in (("Left", 1), ("Right", -1)):
            m.box(f"{nm} {side} Cab Post", (x, (y0 + y1) / 2, sg * zw), (3, y1 - y0, 3), BLACK, region=BODY, edge=0.8, part="Cab Frame")
    m.box("Cab Roof Shell", ((x0 + x1) / 2, y1 + 3, 0), (x1 - x0 + 10, 6, 2 * zw + 8), color, paint=True, region=BODY, edge=2.5,
          steps=2, part="Cab Roof")
    m.box("Windshield Glass", (x1, (y0 + y1) / 2 + 6, 0), (1, y1 - y0 - 12, 2 * zw - 3), GLASS, finish=GLASSF, region=BODY, edge=0.2,
          part="Cab Glass")
    m.box("Rear Glass", (x0, (y0 + y1) / 2 + 10, 0), (1, y1 - y0 - 20, 2 * zw - 3), GLASS, finish=GLASSF, region=BODY, edge=0.2,
          part="Cab Glass")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Door Glass", ((x0 + x1) / 2, (y0 + y1) / 2 + 8, sg * zw), (x1 - x0 - 3, y1 - y0 - 16, 1), GLASS, finish=GLASSF,
              region=BODY, edge=0.2, part="Cab Doors")
        m.tube(f"{side} Mirror Arm", [(x1, y1 - 10, sg * zw), (x1 + 4, y1 - 6, sg * (zw + 10))], 1, BLACK, region=BODY, part="Mirrors")
        m.box(f"{side} Mirror Head", (x1 + 4, y1 - 9, sg * (zw + 11)), (1.4, 9, 6), BLACK, region=BODY, edge=0.6, part="Mirrors")
    if lightbar:
        m.box("Light Bar Body", (x1 + 2, y1 + 8, 0), (5, 5, 2 * zw - 6), BLACK, region=BODY, edge=1, part="Light Bar")
        for k in range(12):
            zz = -zw + 6 + k * (2 * zw - 12) / 11
            m.box(f"Light Bar LED {k + 1}", (x1 + 4.8, y1 + 8, zz), (0.6, 3.4, 3.4), LAMP, region=BODY, finish=LIGHT, edge=0.2, steps=1,
                  part="Light Bar")
    m.rnd("Beacon Base", (x0 + 6, y1 + 7, zw - 8), 5, 1.6, BLACK, region=BODY, part="Amber Beacon")
    m.rnd("Beacon Dome", (x0 + 6, y1 + 10, zw - 8), 4.4, 5, AMBER, region=BODY, finish=LIGHT, part="Amber Beacon")


def up_loader(m, color=None):
    """A front loader: two arms from towers by the hood to a bucket ahead of the nose."""
    s = m.s
    c = color or s["paint"]
    hx1 = s["hood_x1"]
    ht = G + s["hood_top"]
    for side, sg in (("Left", 1), ("Right", -1)):
        zz = sg * (s["hood_w"] + 10)
        m.box(f"{side} Loader Tower", (s["hood_x0"] + 18, G + 52, zz), (10, 26, 4), c, paint=True, region=BODY, edge=1, part="Loader Frame")
        m.tube(f"{side} Loader Arm", [(s["hood_x0"] + 18, G + 66, zz), (hx1 - 10, ht + 4, zz), (hx1 + 36, G + 36, zz)], 4.4, c,
               region=BODY, paint=True, part="Loader Arms")
        m.tube(f"{side} Lift Cylinder", [(s["hood_x0"] + 24, G + 46, zz), (hx1 - 4, ht - 4, zz)], 2.6, CHROME, region=BODY,
               part="Loader Arms")
    bx, bz = hx1 + 46, s["track_f"] + 9
    m.box("Bucket Bottom", (bx, G + 4, 0), (26, 2, 2 * bz), c, paint=True, region=BODY, edge=0.6, part="Loader Bucket")
    m.box("Bucket Back", (bx - 13, G + 17, 0), (2, 26, 2 * bz), c, paint=True, region=BODY, edge=0.6, rot=(0, 0, -12), part="Loader Bucket")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.outline(f"{side} Bucket Side", [(bx - 15, G + 3), (bx + 13, G + 3), (bx - 10, G + 30), (bx - 15, G + 30)], sg * bz - 1, sg * bz + 1,
                  color=c, region=BODY, part="Loader Bucket")
    m.box("Bucket Edge", (bx + 13, G + 4, 0), (3, 2.4, 2 * bz), CHROME, region=BODY, edge=0.4, part="Loader Bucket")


def up_duals(m):
    s = m.s
    xr, Rr, tr, w = s["axr"], s["Rr"], s["track_r"], s["wr"]
    for side, sg in (("Left", 1), ("Right", -1)):
        zz = sg * (tr + w + 3)
        ag_tire(m, f"{side} Dual Tire", xr, G + Rr, zz, Rr, w, s["rim_r"], lugs=s["lugs"], out=sg, pull=s["pull"])
        ag_rim(m, f"{side} Dual Wheel", xr, G + Rr, zz, s["rim_r"], w * 0.9, color=s["rim_color"], out=sg, center="spokes")


def up_wheel_weights(m, chrome=False):
    s = m.s
    xr, Rr, tr = s["axr"], s["Rr"], s["track_r"]
    for side, sg in (("Left", 1), ("Right", -1)):
        for k in range(2):
            m.rnd(f"{side} Wheel Weight {k + 1}", (xr, G + Rr, sg * (tr + s["wr"] * 0.3 + 1.6 + k * 2.4)), s["rim_r"] * 1.15, 2.2,
                  CHROME if chrome else CAST, axis="z", region=GEAR, part="Wheel Weights")


def up_front_weights(m, n=8, color=None):
    s = m.s
    hx1 = s["hood_x1"]
    c = color or CAST
    m.box("Weight Bracket", (hx1 + 16, G + 34, 0), (10, 6, 30), CAST, region=BODY, edge=1, part="Weight Bracket")
    for k in range(n):
        m.box(f"Suitcase Weight {k + 1}", (hx1 + 22, G + 42, -14 + k * (28 / (n - 1))), (14, 16, 3), c, region=BODY, edge=1,
              paint=color is not None, part="Front Weights")
        m.tube(f"Weight Handle {k + 1}", [(hx1 + 20, G + 50, -14 + k * (28 / (n - 1))), (hx1 + 24, G + 53, -14 + k * (28 / (n - 1))),
                                          (hx1 + 28, G + 50, -14 + k * (28 / (n - 1)))], 0.9, c, region=BODY, part="Front Weights")


def up_turbos(m):
    """Twin turbos on the right side of the hood with a crossover and an intercooler ahead of the radiator."""
    s = m.s
    ht = G + s["hood_top"]
    for k, xx in enumerate((58, 78)):
        m.add(f"Turbo {k + 1} Housing", "Ball", (xx, ht + 4, -s["hood_w"] - 4), (12, 12, 12), CHROME, region=ENGINE, smooth=True,
              part="Twin Turbos")
        m.add(f"Turbo {k + 1} Snail", "Spin", (xx, ht + 4, -s["hood_w"] - 9), (16, 4, 16), (0.75, 0.72, 0.68), region=ENGINE,
              smooth=True, points=[[0, -2], [8, -2], [8, 2], [0, 2]], sides=24, rot=(90, 0, 0), part="Twin Turbos")
        m.tube(f"Turbo {k + 1} Pipe", [(xx, ht + 6, -s["hood_w"] - 4), (xx, ht + 16, -s["hood_w"]), (xx + 4, ht + 18, -4)], 3.4, CHROME,
               region=ENGINE, part="Twin Turbos")
    m.box("Intercooler Core", (s["hood_x1"] + 9, ht - 10, 0), (3, 22, 2 * s["hood_w"] - 4), (0.6, 0.6, 0.62), region=ENGINE,
          finish=GRILLE, edge=0.5, part="Intercooler")


def up_blower(m):
    s = m.s
    ht = G + s["hood_top"]
    bx = 64
    m.box("Blower Case", (bx, ht + 8, 0), (34, 12, 16), (0.78, 0.78, 0.80), region=ENGINE, edge=2.5, part="Blower")
    for j in range(5):
        m.box(f"Blower Rib {j + 1}", (bx - 14 + j * 7, ht + 8, 8.3), (1.4, 10, 0.6), CHROME, region=ENGINE, edge=0.2, steps=1, part="Blower")
    m.box("Blower Scoop", (bx + 2, ht + 20, 0), (22, 10, 14), CHROME, region=ENGINE, edge=2, part="Blower Scoop")
    m.box("Scoop Mouth", (bx + 13.2, ht + 20, 0), (0.6, 7, 11), (0.05, 0.05, 0.05), region=ENGINE, edge=0.3, part="Blower Scoop")
    m.box("Blower Belt", (bx + 18, ht - 2, 7), (4, 22, 1.4), BLACK, region=ENGINE, edge=0.3, part="Blower")


def up_stacks(m, n=4, flames=True):
    """Chrome straight stacks out of the hood; flames glow out of the tops at the fair."""
    s = m.s
    ht = G + s["hood_top"]
    xs = [48 + k * 14 for k in range(n // 2)] if n > 2 else [62]
    k = 0
    for xx in xs:
        for sg in (1, -1):
            k += 1
            zz = sg * (s["hood_w"] + 2.5)
            m.tube(f"Stack {k} Pipe", [(xx, ht - 16, sg * (s["hood_w"] - 4)), (xx, ht - 10, zz), (xx - 2, ht + 40, zz)], 4.4, CHROME,
                   region=ENGINE, part="Chrome Stacks")
            m.box(f"Stack {k} Cut Tip", (xx - 2.2, ht + 42, zz), (5.4, 1.4, 5.4), CHROME, region=ENGINE, rot=(0, 0, 30), edge=0.3,
                  part="Chrome Stacks")
            if flames:
                m.add(f"Stack {k} Flame", "Spin", (xx - 2.5, ht + 54, zz), (14, 22, 14), FLAME_O, region=ENGINE, smooth=True,
                      points=[[0, -11], [5.6, -9], [7, -4], [4.4, 4], [1, 11], [0, 11]], sides=12, finish=LIGHT, part="Stack Flames")
                m.add(f"Stack {k} Flame Core", "Spin", (xx - 2.5, ht + 50, zz), (7, 14, 7), FLAME_Y, region=ENGINE, smooth=True,
                      points=[[0, -7], [3.4, -5], [3, 2], [0, 7]], sides=10, finish=LIGHT, part="Stack Flames")


def up_nitrous(m):
    s = m.s
    xr, sy = s["axr"], G + s["seat_y"]
    for k, zz in enumerate((-7, 7)):
        m.rnd(f"Nitrous Bottle {k + 1}", (xr - 38, sy + 4, zz), 7, 30, NOS_BLUE, region=BODY, part="Nitrous Kit")
        m.rnd(f"Nitrous Valve {k + 1}", (xr - 38, sy + 21, zz), 2.4, 4, CHROME, region=BODY, part="Nitrous Kit")
    m.tube("Nitrous Line", [(xr - 38, sy + 22, -7), (xr - 30, sy + 26, 0), (s["hood_x0"] + 20, G + s["hood_top"] + 2, 4)], 0.8,
           (0.85, 0.2, 0.1), region=BODY, part="Nitrous Kit")


def up_pull_hitch(m):
    s = m.s
    xr = s["axr"]
    m.box("Pulling Hitch Frame", (xr - 34, G + 30, 0), (24, 4, 12), (0.85, 0.85, 0.10), region=GEAR, edge=1, part="Pulling Hitch")
    m.tube("Pulling Hook", [(xr - 46, G + 30, 0), (xr - 50, G + 33, 0), (xr - 48, G + 37, 0)], 2.2, CHROME, region=GEAR, part="Pulling Hitch")
    for side, sg in (("Left", 1), ("Right", -1)):  # wheelie bars out the back with small wheels
        m.tube(f"{side} Wheelie Bar", [(xr - 10, G + 36, sg * 14), (xr - 78, G + 14, sg * 20)], 2.4, (0.85, 0.85, 0.10), region=GEAR,
               part="Wheelie Bars")
        m.rnd(f"{side} Wheelie Wheel", (xr - 80, G + 6, sg * 20), 12, 3, RUBBER, axis="z", region=GEAR, part="Wheelie Bars")
    m.box("Kill Switch Plate", (xr - 30, G + 66, 0), (2, 8, 8), RED, region=BODY, edge=0.5, part="Kill Switch")


def up_stereo(m):
    s = m.s
    xr = s["axr"]
    sy = G + s["seat_y"]
    m.box("Sub Box", (xr - 34, sy - 6, 0), (14, 16, 30), BLACK, region=BODY, edge=1.2, part="Party Stereo")
    for k, zz in enumerate((-7.5, 7.5)):
        m.rnd(f"Sub Cone {k + 1}", (xr - 41.4, sy - 6, zz), 11, 0.8, (0.25, 0.25, 0.27), axis="x", region=BODY, part="Party Stereo")


def up_pinstripes(m, color=(0.95, 0.85, 0.35)):
    s = m.s
    ht, hw = G + s["hood_top"], s["hood_w"]
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Pinstripe", ((s["hood_x0"] + s["hood_x1"]) / 2, ht - 13.5, sg * (hw + 0.15)), (s["hood_x1"] - s["hood_x0"] - 16, 0.5,
              0.4), color, region=BODY, edge=0.1, steps=1, part="Pinstripes")


def up_bobblehead(m):
    s = m.s
    hx0, ht = s["hood_x0"], G + s["hood_top"]
    m.rnd("Bobble Base", (hx0 + 5, ht + 0.8, 6), 3, 1, BLACK, region=BODY, part="Bobblehead")
    m.rnd("Bobble Body", (hx0 + 5, ht + 3.4, 6), 2.4, 4, (0.25, 0.45, 0.75), region=BODY, part="Bobblehead")
    m.add("Bobble Head", "Ball", (hx0 + 5, ht + 7.6, 6), (4.4, 4.4, 4.4), (0.95, 0.80, 0.65), region=BODY, smooth=True, part="Bobblehead")
    m.add("Bobble Hat", "Box", (hx0 + 5, ht + 9.8, 6), (5, 1.4, 5), (0.9, 0.1, 0.1), region=BODY, edge=0.5, part="Bobblehead")


def mark_custom(m, before):
    """Every part added after `before` pieces is an upgrade (custom)."""
    m.custom_parts = sorted({p.get("part") or p["name"] for p in m.pieces[before:]})


# ------------------------------------------------------------------------------------------------------------------
# Whole-model scaling (garden tractors, riding mowers are built full size, then shrunk)

def scale_model(m, k):
    """Scale every piece about the ground center: positions, sizes, tube paths and thickness, spin profiles and outline
    points (all local, so they scale with the size)."""
    for p in m.pieces:
        x, y, z = p["pos"]
        p["pos"] = [round(x * k, 2), round(G + (y - G) * k, 2), round(z * k, 2)]
        p["size"] = [round(max(0.25, v * k), 2) for v in p["size"]]
        if "path" in p:
            p["path"] = [[round(c * k, 2) for c in q] for q in p["path"]]
        if "thick" in p:
            p["thick"] = round(max(0.3, p["thick"] * k), 2)
        if "points" in p:
            p["points"] = [[round(c * k, 2) for c in q] for q in p["points"]]
        if "cuts" in p:
            p["cuts"] = [[round(c * k, 2) for c in q] for q in p["cuts"]]
        if "sections" in p:
            p["sections"] = [[round(q[0] * k, 2), round(q[1] * k, 2), round(q[2] * k, 2), round(q[3] * k, 2), round(q[4] * k, 2), q[5]]
                             for q in p["sections"]]
        if "edge" in p:
            p["edge"] = round(p["edge"] * k, 2)
    for key in ("axr", "axf", "Rr", "Rf", "wr", "wf", "rim_r", "rim_f", "track_r", "track_f", "hood_top", "hood_w", "hood_x0", "hood_x1",
                "seat_y"):
        if key in m.s:
            m.s[key] = m.s[key] * k
    return m


# ------------------------------------------------------------------------------------------------------------------
# Rules: prices (factory range, dollars), bolts, swaps, remove/attach order

PRICES = {
    # the super-modified puller's outrigger engines (B2)
    "Left Engine": (900, 4800), "Right Engine": (900, 4800), "Left Blower": (500, 2600), "Right Blower": (500, 2600),
    "Left Headers": (120, 700), "Right Headers": (120, 700), "Outrigger Frame": (200, 1200),
    "Engine Block": (300, 1600), "Oil Pan": (30, 180), "Cylinder Head": (120, 700), "Valve Cover": (15, 90), "Intake Manifold": (30, 160),
    "Carburetor": (40, 260), "Injection Pump": (200, 1200), "Magneto": (60, 380), "Distributor": (30, 160), "Spark Plug Wires": (8, 45),
    "Spark Plugs": (4, 24), "Exhaust Manifold": (40, 220), "Generator": (40, 240), "Alternator": (40, 240), "Starter": (40, 260),
    "Oil Filter": (4, 20), "Fan": (15, 90), "Water Pump": (30, 180), "Radiator": (80, 480), "Radiator Hoses": (8, 45), "Battery": (30, 140),
    "Hood": (120, 800), "Grille": (40, 320), "Side Panels": (40, 260), "Fuel Tank": (60, 380), "Headlights": (15, 110),
    "Exhaust Stack": (20, 140), "Air Cleaner": (20, 140), "Front Pedestal": (80, 520), "Front Bolster": (80, 520), "Front Axle": (80, 520),
    "Tie Rod": (12, 80), "Platform": (30, 200), "Left Fender": (60, 360), "Right Fender": (60, 360), "Pedals": (15, 90), "Seat": (25, 180),
    "Steering Column": (40, 260), "Steering Wheel": (15, 120), "Dash": (20, 140), "Gauges": (10, 80), "Gear Shift": (8, 50),
    "Hydraulic Lift": (120, 700), "Toolbox": (8, 60), "Drawbar": (15, 110), "Three-Point Hitch": (60, 420), "PTO Shaft": (40, 260),
    "Tail Light": (5, 40), "Transmission": (400, 2400), "Differential": (300, 1800), "Left Final Drive": (150, 900),
    "Right Final Drive": (150, 900), "Left Brake": (20, 140), "Right Brake": (20, 140), "Clutch": (60, 380),
    "Left Rear Wheel": (80, 420), "Right Rear Wheel": (80, 420), "Left Rear Tire": (120, 700), "Right Rear Tire": (120, 700),
    "Left Front Wheel": (30, 160), "Right Front Wheel": (30, 160), "Left Front Tire": (30, 180), "Right Front Tire": (30, 180),
    "Hand Crank": (10, 60), "Pony Motor": (120, 700), "Flywheel": (80, 420), "Cab Frame": (300, 1600), "ROPS Frame": (80, 480),
    # upgrades
    "Canopy": (60, 320), "Cab Roof": (150, 800), "Cab Glass": (120, 600), "Cab Doors": (120, 600), "Mirrors": (15, 90),
    "Light Bar": (40, 240), "Amber Beacon": (15, 90), "Work Lights": (20, 120), "Rear Work Lights": (20, 120), "Front Snow Blade": (60, 380), "Loader Frame": (200, 1100), "Loader Arms": (300, 1600),
    "Loader Bucket": (150, 900), "Left Dual Tire": (120, 700), "Right Dual Tire": (120, 700), "Left Dual Wheel": (80, 420),
    "Right Dual Wheel": (80, 420), "Wheel Weights": (60, 360), "Weight Bracket": (30, 180), "Front Weights": (80, 480),
    "Twin Turbos": (600, 3200), "Intercooler": (150, 800), "Blower": (900, 4800), "Blower Scoop": (60, 360), "Chrome Stacks": (120, 700),
    "Stack Flames": (60, 300), "Nitrous Kit": (300, 1600), "Pulling Hitch": (120, 700), "Hay Wagon": (250, 1400), "Rotary Cutter": (220, 1300), "Box Blade": (160, 950), "Chopped Steering Wheel": (25, 160), "Show Seat": (60, 380), "Hayride Pumpkins": (20, 90), "Scarecrow": (25, 120), "Hayride Lanterns": (15, 80), "Dozer Blade": (400, 2400), "Wheelie Bars": (150, 800), "Kill Switch": (20, 120),
    "Party Stereo": (150, 800), "Pinstripes": (40, 240), "Bobblehead": (5, 30),
}

BOLTS = {
    "Left Engine": 6, "Right Engine": 6, "Left Blower": 4, "Right Blower": 4, "Left Headers": 4, "Right Headers": 4,
    "Outrigger Frame": 6,
    "Engine Block": 6, "Oil Pan": ("ring", 8), "Cylinder Head": 8, "Valve Cover": 4, "Intake Manifold": 4, "Carburetor": 2,
    "Injection Pump": 4, "Magneto": 2, "Distributor": 2, "Spark Plug Wires": 0, "Spark Plugs": 0, "Exhaust Manifold": 4, "Generator": 2,
    "Alternator": 2, "Starter": 2, "Oil Filter": 0, "Fan": 4, "Water Pump": 4, "Radiator": 4, "Radiator Hoses": 2, "Battery": 2,
    "Hood": 4, "Grille": 4, "Side Panels": 4, "Fuel Tank": 4, "Headlights": 2, "Exhaust Stack": 2, "Air Cleaner": 2, "Front Pedestal": 6,
    "Front Bolster": 6, "Front Axle": 4, "Tie Rod": 2, "Platform": 4, "Left Fender": 4, "Right Fender": 4, "Pedals": 2, "Seat": 2,
    "Steering Column": 2, "Steering Wheel": 1, "Dash": 4, "Gauges": 2, "Gear Shift": 2, "Hydraulic Lift": 6, "Toolbox": 2, "Drawbar": 2,
    "Three-Point Hitch": 4, "PTO Shaft": 2, "Tail Light": 2, "Transmission": 8, "Differential": 8, "Left Final Drive": ("ring", 6),
    "Right Final Drive": ("ring", 6), "Left Brake": 2, "Right Brake": 2, "Clutch": 6,
    "Left Rear Wheel": ("ring", 8), "Right Rear Wheel": ("ring", 8), "Left Front Wheel": ("ring", 6), "Right Front Wheel": ("ring", 6),
    "Left Rear Tire": 0, "Right Rear Tire": 0, "Left Front Tire": 0, "Right Front Tire": 0, "Hand Crank": 0, "Pony Motor": 4,
    "Flywheel": ("ring", 6), "Cab Frame": 8, "ROPS Frame": 4,
    "Canopy": 4, "Cab Roof": 6, "Cab Glass": 4, "Cab Doors": 4, "Mirrors": 2, "Light Bar": 2, "Amber Beacon": 2, "Work Lights": 2, "Rear Work Lights": 2, "Front Snow Blade": 4,
    "Loader Frame": 6, "Loader Arms": 4, "Loader Bucket": 4, "Left Dual Tire": 0, "Right Dual Tire": 0, "Left Dual Wheel": ("ring", 8),
    "Right Dual Wheel": ("ring", 8), "Wheel Weights": ("ring", 6), "Weight Bracket": 4, "Front Weights": 2, "Twin Turbos": 6,
    "Intercooler": 4, "Blower": 8, "Blower Scoop": 4, "Chrome Stacks": 4, "Stack Flames": 0, "Nitrous Kit": 4, "Pulling Hitch": 4, "Hay Wagon": 4, "Rotary Cutter": 4, "Box Blade": 4, "Chopped Steering Wheel": 3, "Show Seat": 4, "Hayride Pumpkins": 3, "Scarecrow": 2, "Hayride Lanterns": 2, "Dozer Blade": 6,
    "Wheelie Bars": 4, "Kill Switch": 2, "Party Stereo": 4, "Pinstripes": 0, "Bobblehead": 0,
}

SIDES = ("Left", "Right")

DEPS = [
    # engine, top down
    ("Spark Plugs", "remove", ["Spark Plug Wires"]), ("Spark Plug Wires", "attach", ["Magneto", "Distributor"]),
    ("Valve Cover", "attach", ["Cylinder Head"]), ("Cylinder Head", "remove", ["Valve Cover", "Spark Plugs", "Intake Manifold", "Exhaust Manifold", "Radiator Hoses"]),
    ("Intake Manifold", "remove", ["Carburetor", "Injection Pump"]), ("Carburetor", "remove", ["Air Cleaner"]), ("Air Cleaner", "attach", ["Carburetor", "Injection Pump"]),
    ("Exhaust Manifold", "remove", ["Exhaust Stack", "Chrome Stacks", "Twin Turbos"]), ("Exhaust Stack", "attach", ["Exhaust Manifold"]),
    ("Chrome Stacks", "attach", ["Exhaust Manifold"]), ("Stack Flames", "attach", ["Chrome Stacks"]), ("Chrome Stacks", "remove", ["Stack Flames"]),
    ("Magneto", "remove", ["Spark Plug Wires"]), ("Distributor", "remove", ["Spark Plug Wires"]),
    ("Engine Block", "remove", ["Cylinder Head", "Oil Pan", "Starter", "Generator", "Alternator", "Oil Filter", "Water Pump", "Magneto",
                                "Distributor", "Carburetor", "Injection Pump", "Pony Motor", "Hand Crank", "Flywheel", "Blower"]),
    ("Cylinder Head", "attach", ["Engine Block"]), ("Oil Pan", "attach", ["Engine Block"]), ("Starter", "attach", ["Engine Block"]),
    ("Water Pump", "remove", ["Fan"]), ("Fan", "remove", ["Radiator"]), ("Fan", "attach", ["Water Pump"]),
    ("Radiator", "remove", ["Grille", "Radiator Hoses", "Intercooler"]), ("Radiator Hoses", "attach", ["Radiator"]),
    ("Blower", "remove", ["Blower Scoop", "Hood"]), ("Blower Scoop", "attach", ["Blower"]), ("Twin Turbos", "remove", ["Hood", "Intercooler"]),
    # sheet metal
    ("Hood", "remove", ["Exhaust Stack", "Chrome Stacks", "Air Cleaner", "Steering Column", "Bobblehead", "Loader Arms"]),
    ("Fuel Tank", "remove", ["Hood"]), ("Side Panels", "attach", ["Hood"]), ("Pinstripes", "attach", ["Hood", "Side Panels"]),
    ("Grille", "remove", ["Headlights", "Weight Bracket"]), ("Headlights", "attach", ["Grille", "Hood"]),
    ("Weight Bracket", "remove", ["Front Weights"]), ("Front Weights", "attach", ["Weight Bracket"]),
    ("Dash", "remove", ["Gauges", "Steering Column"]), ("Gauges", "attach", ["Dash"]), ("Steering Column", "remove", ["Steering Wheel"]),
    ("Steering Wheel", "attach", ["Steering Column"]),
    # operator station
    ("Platform", "remove", ["Seat", "Pedals", "Party Stereo", "Nitrous Kit"]), ("Seat", "attach", ["Platform"]),
    ("Right Fender", "remove", ["Tail Light"]), ("Tail Light", "attach", ["Right Fender"]),
    ("ROPS Frame", "remove", ["Canopy", "Light Bar", "Amber Beacon", "Work Lights"]), ("Canopy", "attach", ["ROPS Frame"]),
    ("Cab Frame", "remove", ["Cab Roof", "Cab Glass", "Cab Doors", "Mirrors"]), ("Cab Roof", "remove", ["Light Bar", "Amber Beacon", "Rear Work Lights"]), ("Rear Work Lights", "attach", ["Cab Roof"]),
    ("Light Bar", "attach", ["Canopy", "Cab Roof"]),
    # drivetrain
    ("Clutch", "remove", ["Gear Shift", "Pedals"]), ("Transmission", "remove", ["Gear Shift", "Clutch", "Platform"]),
    ("Differential", "remove", ["Left Final Drive", "Right Final Drive", "Hydraulic Lift", "Drawbar", "PTO Shaft", "Pulling Hitch", "Wheelie Bars"]),
    ("Hydraulic Lift", "remove", ["Three-Point Hitch"]), ("Three-Point Hitch", "attach", ["Hydraulic Lift"]),
    ("Front Axle", "remove", ["Left Front Wheel", "Right Front Wheel", "Tie Rod"]), ("Front Pedestal", "remove", ["Front Axle"]),
    ("Front Bolster", "remove", ["Front Axle", "Loader Frame"]), ("Loader Frame", "remove", ["Loader Arms"]),
    ("Loader Arms", "remove", ["Loader Bucket"]), ("Loader Bucket", "attach", ["Loader Arms"]),
    ("Drawbar", "remove", ["Hay Wagon"]), ("Hay Wagon", "attach", ["Drawbar"]),
    ("Three-Point Hitch", "remove", ["Rotary Cutter", "Box Blade"]), ("Rotary Cutter", "attach", ["Three-Point Hitch"]),
    ("Box Blade", "attach", ["Three-Point Hitch"]), ("Platform", "remove", ["Show Seat"]), ("Show Seat", "attach", ["Platform"]),
    ("Steering Column", "remove", ["Chopped Steering Wheel"]), ("Chopped Steering Wheel", "attach", ["Steering Column"]),
    ("Hay Wagon", "remove", ["Hayride Pumpkins", "Scarecrow", "Hayride Lanterns"]),
    ("Hayride Pumpkins", "attach", ["Hay Wagon"]), ("Scarecrow", "attach", ["Hay Wagon"]), ("Hayride Lanterns", "attach", ["Hay Wagon"]),
]
for _s in SIDES:
    DEPS += [
        (f"{_s} Rear Tire", "attach", [f"{_s} Rear Wheel"]), (f"{_s} Rear Wheel", "remove", [f"{_s} Rear Tire", f"{_s} Dual Wheel", "Wheel Weights"]),
        (f"{_s} Dual Tire", "attach", [f"{_s} Dual Wheel"]), (f"{_s} Dual Wheel", "remove", [f"{_s} Dual Tire"]),
        (f"{_s} Front Tire", "attach", [f"{_s} Front Wheel"]), (f"{_s} Front Wheel", "remove", [f"{_s} Front Tire"]),
        (f"{_s} Front Wheel", "attach", ["Front Axle"]), (f"{_s} Rear Wheel", "attach", [f"{_s} Final Drive"]),
        (f"{_s} Final Drive", "remove", [f"{_s} Rear Wheel", f"{_s} Brake", f"{_s} Fender"]), (f"{_s} Brake", "remove", [f"{_s} Rear Wheel"]),
    ]

for _s in SIDES:  # crawler track sides
    PRICES.update({f"{_s} Track": (350, 2200), f"{_s} Sprocket": (120, 700), f"{_s} Idler": (90, 520), f"{_s} Track Rollers": (110, 640),
                   f"{_s} Track Frame": (200, 1200), f"{_s} Track Guard": (25, 160)})
    BOLTS.update({f"{_s} Track": 4, f"{_s} Sprocket": ("ring", 8), f"{_s} Idler": 4, f"{_s} Track Rollers": 8, f"{_s} Track Frame": 6,
                  f"{_s} Track Guard": 4})
    DEPS += [(f"{_s} Track Frame", "remove", [f"{_s} Track Rollers", f"{_s} Idler", f"{_s} Track Guard"]),
             (f"{_s} Track Rollers", "remove", [f"{_s} Track"]), (f"{_s} Idler", "remove", [f"{_s} Track"]),
             (f"{_s} Sprocket", "remove", [f"{_s} Track"]), (f"{_s} Final Drive", "remove", [f"{_s} Sprocket"]),
             (f"{_s} Track", "remove", [f"{_s} Track Guard"]),
             (f"{_s} Track", "attach", [f"{_s} Sprocket", f"{_s} Idler", f"{_s} Track Rollers"])]

SWAPS = [("Exhaust Stack", ["Chrome Stacks"]), ("Seat", ["Racing Seat"]), ("Canopy", ["Cab Roof"]), ("ROPS Frame", ["Cab Frame"])]


def tractor_rules(m, extra_swaps=(), extra_deps=(), prices=None, bolts=None):
    """MAKE CAR's part setup for a tractor: every upgrade (m.custom_parts) is custom."""
    from offroadkit import add_rules
    regions = {}
    for pc in m.pieces:  # a part with pieces in two regions would become two parts with one name
        if pc.get("part"): regions.setdefault(pc["part"], set()).add(pc.get("region"))
    split = sorted(k for k, v in regions.items() if len(v) > 1)
    assert not split, f"{m.name}: parts in more than one region: {split}"
    p = dict(PRICES)
    p.update(prices or {})
    b = dict(BOLTS)
    b.update(bolts or {})
    return add_rules(m, SWAPS + list(extra_swaps), DEPS + list(extra_deps), set(getattr(m, "custom_parts", ())), bolts=b, prices=p)


# ------------------------------------------------------------------------------------------------------------------
# More upgrades (Fett's picks Dec 14 2026: W6-W12, H8, H11, H12, Y3-Y7)

def up_umbrella(m, color=(0.95, 0.85, 0.2)):
    s = m.s
    xr, sy = s["axr"], G + s["seat_y"]
    m.tube("Umbrella Pole", [(xr - 30, sy - 10, 8), (xr - 26, sy + 52, 6)], 1.2, CHROME, region=BODY, part="Seat Umbrella")
    for k in range(8):  # striped canopy: eight panels, every other one white
        a = 360 * k / 8
        m.add(f"Umbrella Panel {k + 1}", "Wedge", (xr - 26 + 10 * math.cos(math.radians(a)), sy + 50, 6 + 10 * math.sin(math.radians(a))),
              (20, 5, 9), color if k % 2 else WHITE, region=BODY, rot=(0, -a, -12), part="Seat Umbrella")


def up_radio(m):
    s = m.s
    m.box("Radio Body", (s["hood_x0"] - 1, G + s["hood_top"] - 20, 8), (3, 6, 10), BLACK, region=BODY, edge=0.6, part="Radio")
    m.rnd("Radio Dial", (s["hood_x0"] - 2.8, G + s["hood_top"] - 20, 8), 3, 0.6, AMBER, axis="x", region=BODY, finish=LIGHT, part="Radio")
    m.tube("Radio Antenna", [(s["hood_x0"] - 2, G + s["hood_top"] - 16, 12), (s["hood_x0"] - 6, G + s["hood_top"] + 30, 16)], 0.5, CHROME,
           region=BODY, part="Radio")


def up_turbo(m):
    s = m.s
    ht = G + s["hood_top"]
    m.add("Turbo Housing", "Ball", (s["hood_x1"] - 40, ht - 14, -s["hood_w"] - 4), (12, 12, 12), (0.62, 0.6, 0.58), region=ENGINE,
          smooth=True, part="Turbocharger")
    m.tube("Turbo Downpipe", [(s["hood_x1"] - 40, ht - 18, -s["hood_w"] - 4), (s["hood_x1"] - 40, ht - 28, -s["hood_w"])], 3.2, CAST,
           region=ENGINE, part="Turbocharger")


def up_power_steering(m):
    s = m.s
    m.rnd("Steering Pump", (s["hood_x1"] - 26, G + 50, -12), 7, 8, (0.15, 0.15, 0.16), axis="x", region=ENGINE, part="Power Steering")
    m.tube("Steering Line", [(s["hood_x1"] - 26, G + 54, -12), (s["axf"] - 6, G + 40, -10)], 1, BLACK, region=ENGINE, part="Power Steering")


def up_remotes(m):
    s = m.s
    xr, yr = s["axr"], G + s["Rr"]
    for k, zz in enumerate((-6, -2, 2, 6)):
        m.rnd(f"Remote Coupler {k + 1}", (xr - 22, yr + 14, zz), 2.2, 4, (0.85, 0.2, 0.1) if k % 2 else (0.85, 0.75, 0.1), axis="x",
              region=GEAR, part="Rear Remotes")
    m.box("Quick Hitch Frame", (xr - 46, G + 32, 0), (3, 20, 30), YELLOW, region=GEAR, edge=0.8, part="Quick Hitch")


def up_snow_blade(m):
    s = m.s
    xr = s["axr"]
    m.box("Snow Blade Moldboard", (xr - 56, G + 12, 0), (4, 22, 2 * s["track_r"] + 10), (0.95, 0.45, 0.08), region=GEAR, edge=1,
          rot=(0, 0, 12), part="Snow Blade")
    m.box("Snow Blade Edge", (xr - 58, G + 2, 0), (3, 2, 2 * s["track_r"] + 10), CHROME, region=GEAR, edge=0.3, part="Snow Blade")


def up_plow(m):
    s = m.s
    xr = s["axr"]
    m.box("Plow Beam", (xr - 64, G + 26, 0), (40, 4, 4), (0.75, 0.12, 0.10), region=GEAR, edge=1, rot=(0, 25, 0), part="Plow")
    for k, zz in enumerate((-10, 6)):
        m.add(f"Plow Bottom {k + 1}", "Wedge", (xr - 60 - k * 12, G + 8, zz), (14, 14, 8), (0.75, 0.75, 0.78), region=GEAR, rot=(0, 30, 0),
              part="Plow")
        m.tube(f"Plow Shank {k + 1}", [(xr - 60 - k * 12, G + 14, zz), (xr - 60 - k * 12, G + 26, zz)], 2, (0.75, 0.12, 0.10), region=GEAR,
               part="Plow")


HAY = (0.86, 0.74, 0.36)
BOARD = (0.55, 0.36, 0.20)



# ------------------------------------------------------------------------------------------------------------------
# The crawler (pick B4): a tracked tractor. tractor() builds the body on a low rear axle, then the wheels, tires,
# front axle and fenders come off and two track frames go on: sprocket at the rear, idler at the front, rollers and a
# loop of steel shoes. Each track side is its own set of parts (Track, Sprocket, Idler, Track Rollers, Track Frame).

CRAWLER_DROP = {"Front Axle", "Tie Rod", "Front Pedestal", "Front Bolster", "Left Fender", "Right Fender"} | \
    {f"{sd} {a} {b}" for sd in SIDES for a in ("Rear", "Front") for b in ("Tire", "Wheel")}
SHOE = (0.20, 0.20, 0.21)


def track_loop(x0, r0, x1, r1, ybase, n):
    """n points evenly along a loop round a rear wheel (x0, radius r0) and a front wheel (x1, r1), both standing on ybase:
    (x, y, angle of travel)."""
    c0, c1 = (x0, ybase + r0), (x1, ybase + r1)
    segs = []  # bottom run, front wrap, top run, rear wrap
    segs.append(("line", (x0, ybase), (x1, ybase)))
    segs.append(("arc", c1, r1, -math.pi / 2, math.pi / 2))
    segs.append(("line", (x1, ybase + 2 * r1), (x0, ybase + 2 * r0)))
    segs.append(("arc", c0, r0, math.pi / 2, 3 * math.pi / 2))
    lens = [math.dist(a[1], a[2]) if a[0] == "line" else a[2] * (a[4] - a[3]) for a in segs]
    total = sum(lens)
    out = []
    for k in range(n):
        d = total * k / n
        for sg, ln in zip(segs, lens):
            if d <= ln:
                if sg[0] == "line":
                    (ax, ay), (bx, by) = sg[1], sg[2]
                    t = d / ln
                    out.append((ax + (bx - ax) * t, ay + (by - ay) * t, math.atan2(by - ay, bx - ax)))
                else:
                    (cx, cy), r, a0, a1 = sg[1], sg[2], sg[3], sg[4]
                    a = a0 + d / r
                    out.append((cx + r * math.cos(a), cy + r * math.sin(a), a + math.pi / 2))
                break
            d -= ln
    return out


def crawler(name, *, track_w=18.0, xs=-56.0, rs=22.0, xi=62.0, ri=17.0, shoes=44, **kw):
    """A crawler tractor: tractor() keys plus the track layout (sprocket at xs radius rs, idler at xi radius ri)."""
    kw.setdefault("Rr", rs + 2)
    kw.setdefault("axr", xs)
    kw.setdefault("front", "wide")
    m = tractor(name, **kw)
    m.pieces = [pc for pc in m.pieces if pc.get("part") not in CRAWLER_DROP]
    s = m.s
    tr = s["track_r"]
    s["crawler"] = True
    yb = G + 1.5
    for side, sg in (("Left", 1), ("Right", -1)):
        z = sg * tr
        m.box(f"{side} Track Frame Rail", ((xs + xi) / 2, G + 14, z), (xi - xs - 10, 7, 8), s["chassis"], region=GEAR, edge=1.2,
              part=f"{side} Track Frame")
        m.tube(f"{side} Track Frame Brace", [(xs + 10, G + 16, z), (xs + 20, G + 40, sg * (tr * 0.5))], 3.2, s["chassis"], region=GEAR,
               part=f"{side} Track Frame")
        m.rnd(f"{side} Sprocket Disc", (xs, G + 1.5 + rs, z), rs - 4, 5, CAST, axis="z", region=GEAR, part=f"{side} Sprocket")
        for t in range(12):  # sprocket teeth
            a = 2 * math.pi * t / 12
            m.box(f"{side} Sprocket Tooth {t + 1}", (xs + (rs - 3) * math.cos(a), G + 1.5 + rs + (rs - 3) * math.sin(a), z), (4, 4, 4),
                  CAST, region=GEAR, edge=0.6, rot=(0, 0, math.degrees(a)), part=f"{side} Sprocket")
        m.rnd(f"{side} Sprocket Hub", (xs, G + 1.5 + rs, z + sg * 3.5), 7, 3, s["paint"], axis="z", region=GEAR, paint=True,
              part=f"{side} Sprocket")
        m.rnd(f"{side} Idler Wheel", (xi, G + 1.5 + ri, z), ri - 3, track_w - 4, CAST, axis="z", region=GEAR, part=f"{side} Idler")
        m.rnd(f"{side} Idler Hub", (xi, G + 1.5 + ri, z + sg * (track_w / 2 - 1)), 6, 2.5, s["paint"], axis="z", region=GEAR,
              paint=True, part=f"{side} Idler")
        for r in range(4):
            xx = xs + rs + 6 + r * (xi - xs - rs - ri - 12) / 3
            m.rnd(f"{side} Track Roller {r + 1}", (xx, G + 9.5, z), 6.5, track_w - 6, CAST, axis="z", region=GEAR,
                  part=f"{side} Track Rollers")
        m.rnd(f"{side} Carrier Roller", ((xs + xi) / 2, G + 1.5 + 2 * ri - 3, z), 4.5, track_w - 6, CAST, axis="z", region=GEAR,
              part=f"{side} Track Rollers")
        for k, (x, y, a) in enumerate(track_loop(xs, rs, xi, ri, yb, shoes)):
            m.box(f"{side} Track Shoe {k + 1}", (x, y, z), (9.2, 2.4, track_w), SHOE, region=GEAR, edge=0.5, rot=(0, 0, math.degrees(a)),
                  part=f"{side} Track")
            if k % 2 == 0:
                nx, ny = math.sin(a), -math.cos(a)  # outward from the loop
                m.box(f"{side} Track Grouser {k + 1}", (x + nx * 2, y + ny * 2, z), (2, 2.4, track_w), SHOE, region=GEAR, edge=0.3,
                      rot=(0, 0, math.degrees(a)), part=f"{side} Track")
        m.box(f"{side} Track Guard", ((xs + xi) / 2, G + 2 * ri + 10, z), (xi - xs + 8, 1.6, track_w + 4), s["paint"], region=BODY, paint=True,
              edge=0.5, part=f"{side} Track Guard")
    return m


def up_dozer(m):
    """Dozer blade on push arms ahead of the tracks."""
    s = m.s
    c = s["paint"]
    tr, hx1 = s["track_r"], s["hood_x1"]
    bx = hx1 + 30
    for side, sg in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Push Arm", [(10, G + 16, sg * (tr + 12)), (bx - 4, G + 14, sg * (tr + 12))], 3.4, c, region=BODY, paint=True,
               part="Dozer Blade")
        m.tube(f"{side} Blade Cylinder", [(hx1 - 10, G + 52, sg * (s["hood_w"] + 4)), (bx - 6, G + 30, sg * (tr - 10))], 2.4, CHROME,
               region=BODY, part="Dozer Blade")
    m.box("Dozer Moldboard", (bx, G + 18, 0), (4, 34, 2 * tr + 36), c, region=BODY, paint=True, edge=1, rot=(0, 0, -8), part="Dozer Blade")
    m.box("Dozer Cutting Edge", (bx + 3, G + 2, 0), (3, 3, 2 * tr + 36), CHROME, region=BODY, edge=0.4, part="Dozer Blade")


def up_hay_wagon(m):
    """Hay Wagon (holiday thread's Halloween hayride, and job 308's hay rides): a short flatbed wagon on the Drawbar,
    with plank rails and three bales. Holiday parts (pumpkins, scarecrow, lanterns) attach to it."""
    s = m.s
    xr = s["axr"]
    x0, x1, w = xr - 74, xr - 190, 34          # bed front/back (+x front), half width
    xm, deck = (x0 + x1) / 2, G + 26
    m.tube("Wagon Tongue", [(xr - 40, G + 28, 0), (x0 + 4, deck - 4, 0)], 2.2, CAST, region=GEAR, part="Hay Wagon")
    m.box("Wagon Frame", (xm, deck - 5, 0), (x0 - x1 - 10, 4, 2 * w - 8), CAST, region=GEAR, edge=0.8, part="Hay Wagon")
    m.box("Wagon Bed", (xm, deck, 0), (x0 - x1, 3, 2 * w), BOARD, region=GEAR, edge=0.6, part="Hay Wagon")
    for k, xx in enumerate((x0 - 16, x1 + 16)):
        for side, sg in (("Left", 1), ("Right", -1)):
            m.rnd(f"Wagon Tire {k + 1}{side[0]}", (xx, G + 11, sg * (w - 2)), 11, 6, RUBBER, axis="z", region=GEAR, part="Hay Wagon")
            m.rnd(f"Wagon Hub {k + 1}{side[0]}", (xx, G + 11, sg * (w + 1.5)), 5, 2, RED, axis="z", region=GEAR, part="Hay Wagon")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Wagon Rail", (xm, deck + 16, sg * (w - 1)), (x0 - x1 - 4, 3, 2), BOARD, region=GEAR, edge=0.4, part="Hay Wagon")
        for j in range(4):
            xx = x1 + 4 + j * (x0 - x1 - 8) / 3
            m.box(f"{side} Wagon Post {j + 1}", (xx, deck + 9, sg * (w - 1)), (2.4, 16, 2.4), BOARD, region=GEAR, edge=0.3, part="Hay Wagon")
    m.box("Wagon Rail Back", (x1 + 1, deck + 16, 0), (2, 3, 2 * w - 2), BOARD, region=GEAR, edge=0.4, part="Hay Wagon")
    for j, (bx, bz, by) in enumerate(((xm + 26, 12, 0), (xm + 26, -12, 0), (xm - 20, 0, 0))):
        m.box(f"Hay Bale {j + 1}", (bx, deck + 8 + by, bz), (36, 13, 20), HAY, region=GEAR, edge=2.5, part="Hay Wagon")
        m.box(f"Hay Bale {j + 1} Twine", (bx, deck + 8 + by, bz), (2, 13.4, 20.4), (0.55, 0.40, 0.20), region=GEAR, edge=0.2,
              part="Hay Wagon")


PUMPKIN = (0.92, 0.45, 0.06)
FLANNEL = (0.62, 0.12, 0.10)
BURLAP = (0.74, 0.62, 0.42)
DENIM = (0.20, 0.28, 0.48)
FLAME = (1.0, 0.62, 0.16)


def up_hayride(m):
    """Halloween hayride dressing for the Hay Wagon (holiday thread, job 1505): jack-o'-lanterns, a scarecrow riding the
    back bale and two lanterns on the front posts. All three attach to the Hay Wagon."""
    s = m.s
    xr = s["axr"]
    x0, x1, w = xr - 74, xr - 190, 34
    xm, deck = (x0 + x1) / 2, G + 26
    top = deck + 1.5                                   # top of the bed boards
    prof = [(0.1, -5.6), (3.6, -5.2), (6.2, -3.4), (7.0, 0.0), (6.2, 3.4), (3.6, 5.2), (0.1, 5.6)]
    for k, (px, pz) in enumerate(((x1 + 11, 22), (x1 + 11, -22), (x0 - 12, 20))):
        y = top + 5.6
        m.spin(f"Jack-o'-Lantern {k + 1}", (px, y, pz), prof, PUMPKIN, axis="y", sides=12, region=GEAR, part="Hayride Pumpkins")
        m.rnd(f"Jack-o'-Lantern {k + 1} Stem", (px, y + 6.4, pz), 1.6, 2.4, (0.25, 0.40, 0.12), region=GEAR, part="Hayride Pumpkins")
        face = -1 if px < xm else 1                    # the back pumpkins look back, the front one forward
        fx = px + face * 6.6
        for ez in (-2.2, 2.2):
            m.box(f"Jack-o'-Lantern {k + 1} Eye {'L' if ez > 0 else 'R'}", (fx, y + 1.6, pz + ez), (1.2, 1.8, 1.6), FLAME,
                  region=GEAR, finish=LIGHT, edge=0.2, part="Hayride Pumpkins")
        m.box(f"Jack-o'-Lantern {k + 1} Grin", (fx, y - 1.8, pz), (1.2, 1.4, 5.0), FLAME, region=GEAR, finish=LIGHT, edge=0.2,
              part="Hayride Pumpkins")
    # the scarecrow sits on the back bale (bale 3: x = xm - 20, top deck + 14.5), legs over its front edge
    sx, sy = xm - 20, deck + 14.5
    m.box("Scarecrow Shirt", (sx - 2, sy + 7, 0), (7, 13, 10), FLANNEL, region=GEAR, edge=1.2, part="Scarecrow")
    m.box("Scarecrow Sleeves", (sx - 2, sy + 11, 0), (3, 3, 24), FLANNEL, region=GEAR, edge=0.8, part="Scarecrow")
    for sz in (1, -1):
        m.box(f"Scarecrow Straw Hand {'L' if sz > 0 else 'R'}", (sx - 2, sy + 11, sz * 13.2), (2.2, 2.6, 2.4), HAY, region=GEAR,
              edge=0.6, part="Scarecrow")
        m.box(f"Scarecrow Leg {'L' if sz > 0 else 'R'}", (sx + 5, sy + 1.6, sz * 2.6), (12, 3.2, 3.6), DENIM, region=GEAR, edge=0.8,
              part="Scarecrow")
        m.box(f"Scarecrow Straw Foot {'L' if sz > 0 else 'R'}", (sx + 11.8, sy + 0.2, sz * 2.6), (2, 3, 3), HAY, region=GEAR,
              edge=0.6, part="Scarecrow")
    m.add("Scarecrow Head", "Ball", (sx - 2, sy + 17.5, 0), (8, 8, 8), BURLAP, region=GEAR, smooth=True, part="Scarecrow")
    m.rnd("Scarecrow Hat Brim", (sx - 2, sy + 20.8, 0), 13, 0.8, (0.45, 0.34, 0.18), region=GEAR, part="Scarecrow")
    m.rnd("Scarecrow Hat Crown", (sx - 2, sy + 23.2, 0), 7, 4.2, (0.45, 0.34, 0.18), region=GEAR, part="Scarecrow")
    for ez in (-1.5, 1.5):
        m.box(f"Scarecrow Eye {'L' if ez > 0 else 'R'}", (sx + 2.0, sy + 18.4, ez), (0.6, 1.0, 1.0), BLACK, region=GEAR, edge=0.2,
              part="Scarecrow")
    # lanterns stand on the two front posts (post 4: x = x0 - 4, top deck + 17)
    for side, sg in (("Left", 1), ("Right", -1)):
        lx, lz, ly = x0 - 4, sg * (w - 1), deck + 17
        m.box(f"{side} Lantern Base", (lx, ly + 0.5, lz), (3.4, 1, 3.4), BLACK, region=GEAR, edge=0.3, part="Hayride Lanterns")
        m.box(f"{side} Lantern Glass", (lx, ly + 3, lz), (2.6, 4, 2.6), FLAME, region=GEAR, finish=LIGHT, edge=0.3, part="Hayride Lanterns")
        m.box(f"{side} Lantern Cap", (lx, ly + 5.4, lz), (3.4, 0.9, 3.4), BLACK, region=GEAR, edge=0.3, part="Hayride Lanterns")
        m.rnd(f"{side} Lantern Handle", (lx, ly + 6.6, lz), 2.4, 0.5, BLACK, axis="z", region=GEAR, part="Hayride Lanterns")


def up_rotary_cutter(m):
    """W12: a rotary cutter (bush hog) on the 3-point: a round deck with a gearbox and a tail wheel."""
    s = m.s
    xr = s["axr"]
    cx = xr - 78
    m.add("Rotary Cutter Deck", "Spin", (cx, G + 10, 0), (60, 10, 60), (0.70, 0.12, 0.08), region=GEAR, smooth=True, paint=False,
          points=[[0, 4], [26, 4], [29, 2], [30, -4], [28.5, -4], [27, 1], [0, 2]], sides=28, part="Rotary Cutter")
    m.box("Rotary Cutter Gearbox", (cx + 4, G + 17, 0), (10, 8, 10), (0.20, 0.20, 0.21), region=GEAR, edge=1, part="Rotary Cutter")
    m.tube("Rotary Cutter A-Frame", [(xr - 40, G + 34, 0), (cx + 18, G + 16, 10)], 2.2, (0.70, 0.12, 0.08), region=GEAR, part="Rotary Cutter")
    m.tube("Rotary Cutter Driveline", [(xr - 36, G + 26, 0), (cx + 6, G + 20, 0)], 1.6, CHROME, region=GEAR, part="Rotary Cutter")
    m.rnd("Rotary Cutter Tail Wheel", (cx - 34, G + 6, 0), 6, 4, RUBBER, axis="z", region=GEAR, part="Rotary Cutter")


def up_box_blade(m):
    """W12: a box blade on the 3-point: a scraper box with ripper shanks in front."""
    s = m.s
    xr, tr = s["axr"], s["track_r"]
    bx = xr - 66
    w = 2 * tr - 8
    m.box("Box Blade Back", (bx - 12, G + 12, 0), (3, 20, w), (0.95, 0.50, 0.08), region=GEAR, edge=0.8, part="Box Blade")
    m.box("Box Blade Front", (bx + 10, G + 12, 0), (3, 14, w), (0.95, 0.50, 0.08), region=GEAR, edge=0.8, part="Box Blade")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Box Blade End", (bx - 1, G + 12, sg * (w / 2)), (24, 20, 2.4), (0.95, 0.50, 0.08), region=GEAR, edge=0.6, part="Box Blade")
    for k in range(4):
        zz = -w / 2 + 10 + k * (w - 20) / 3
        m.box(f"Box Blade Shank {k + 1}", (bx + 14, G + 8, zz), (2.4, 18, 2.4), CAST, region=GEAR, edge=0.3, rot=(0, 0, 15), part="Box Blade")
    m.tube("Box Blade Top Link", [(xr - 34, G + 40, 0), (bx, G + 22, 0)], 2.0, CAST, region=GEAR, part="Box Blade")


def up_chopped_wheel(m):
    """H11: a small chopped steering wheel in place of the stock one."""
    s = m.s
    wx, wy = s["axr"] + 6, G + s["seat_y"] + 22
    ring = [(6.0 + 1.3 * math.cos(math.radians(a)), 1.3 * math.sin(math.radians(a))) for a in range(0, 361, 45)]
    m.add("Chopped Wheel Rim", "Spin", (wx, wy, 0), (14.6, 2.6, 14.6), (0.12, 0.12, 0.13), region=BODY, smooth=True, rot=(0, 0, 40),
          points=[[round(a, 2), round(b, 2)] for a, b in ring], sides=24, part="Chopped Steering Wheel")
    m.rnd("Chopped Wheel Hub", (wx, wy, 0), 3.0, 2.4, CHROME, region=BODY, rot=(0, 0, 40), part="Chopped Steering Wheel")
    c40, s40 = math.cos(math.radians(40)), math.sin(math.radians(40))
    for k in range(3):
        a = math.radians(90 + k * 120)
        m.tube(f"Chopped Wheel Spoke {k + 1}", [(wx, wy, 0), (wx + 5.6 * math.cos(a) * c40, wy + 5.6 * math.cos(a) * s40, 5.6 * math.sin(a))], 0.9,
               CHROME, region=BODY, part="Chopped Steering Wheel")


def up_show_seat(m):
    """R7: a cushioned tuck-and-roll show seat on the pan."""
    s = m.s
    xr, sy = s["axr"], G + s["seat_y"]
    red = (0.62, 0.08, 0.08)
    m.box("Show Seat Base", (xr - 22, sy + 1.5, 0), (20, 4, 22), red, region=BODY, edge=1.6, part="Show Seat")
    for k in range(4):  # tuck-and-roll pleats
        m.add(f"Show Seat Roll {k + 1}", "Round", (xr - 22, sy + 4.2, -7.5 + k * 5), (19, 2.4, 4.4), red, region=BODY, smooth=True,
              rot=(0, 0, 90), part="Show Seat")
    m.box("Show Seat Back", (xr - 33, sy + 10, 0), (4, 16, 22), red, region=BODY, edge=1.8, rot=(0, 0, 12), part="Show Seat")
    m.box("Show Seat Piping", (xr - 22, sy + 3.6, 0), (20.4, 0.8, 22.4), (0.92, 0.88, 0.80), region=BODY, edge=0.3, part="Show Seat")


def up_racing_seat(m):
    s = m.s
    xr, sy = s["axr"], G + s["seat_y"]
    m.box("Racing Seat Pan", (xr - 22, sy + 1, 0), (18, 3, 18), (0.12, 0.12, 0.13), region=BODY, edge=1, part="Racing Seat")
    m.box("Racing Seat Back", (xr - 31, sy + 11, 0), (3, 20, 18), (0.12, 0.12, 0.13), region=BODY, edge=1, rot=(0, 0, 10), part="Racing Seat")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Seat Bolster", (xr - 24, sy + 6, sg * 9.5), (16, 10, 2), (0.85, 0.1, 0.1), region=BODY, edge=0.8, part="Racing Seat")


def up_underglow(m, color=(0.2, 0.6, 1.0)):
    s = m.s
    for side, sg in (("Left", 1), ("Right", -1)):
        m.box(f"{side} Glow Strip", ((s["axr"] + s["axf"]) / 2, G + 22, sg * 16), (s["axf"] - s["axr"] - 40, 1, 1.4), color, region=GEAR,
              finish=LIGHT, edge=0.3, part="Underglow")


def up_big_cam(m):
    s = m.s
    m.box("Big Cam Carb", (s["hood_x1"] - 50, G + 62, 18), (10, 11, 9), CHROME, region=ENGINE, edge=1.4, part="Big-Cam Kit")


def up_tires(m, style):
    """Tire swaps (custom parts per corner): turf, pull (cut pulling rears), big (one step of big rubber), monster (four
    equal giant wheels), whitewall (show fronts)."""
    s = m.s
    xr, xf, Rr, Rf = s["axr"], s["axf"], s["Rr"], s["Rf"]
    names = []
    for side, sg in (("Left", 1), ("Right", -1)):
        if style == "turf":
            n = f"{side} Rear Turf Tire"
            ag_tire(m, n, xr, G + Rr, sg * s["track_r"], Rr, s["wr"] + 2, s["rim_r"], lugs=28, out=sg)
            for p in m.pieces:
                if p.get("part") == n and "Lug" in p["name"]:
                    p["size"][1] = 1.2
        elif style == "pull":
            n = f"{side} Rear Pulling Tire"
            ag_tire(m, n, xr, G + Rr, sg * s["track_r"], Rr + 2, s["wr"] + 4, s["rim_r"], lugs=12, out=sg, pull=True)
        elif style == "big":
            n = f"{side} Rear Big Tire"
            ag_tire(m, n, xr, G + Rr, sg * (s["track_r"] + 3), Rr * 1.12, s["wr"] + 6, s["rim_r"], lugs=s["lugs"], out=sg)
        elif style == "monster":
            n = f"{side} Rear Monster Tire"
            ag_tire(m, n, xr, G + Rr, sg * (s["track_r"] + 6), Rr * 1.15, s["wr"] + 12, s["rim_r"], lugs=16, out=sg, chunky=True)
            if s["front"] != "narrow":  # (a narrow twin front has no room for monster fronts: rears only)
                f = f"{side} Front Monster Tire"
                ag_tire(m, f, xf, G + Rf, sg * (s["track_f"] + 8), Rr * 1.15, s["wr"] + 12, s["rim_f"], lugs=16, out=sg, chunky=True)
                names.append(f)
        elif style == "rubber":  # Y5: 1930s rubber conversion over the steel wheel centers (steel-wheeled tractors)
            n = f"{side} Rear Rubber Tire"
            ag_tire(m, n, xr, G + Rr, sg * s["track_r"], Rr, s["wr"], Rr - 9, lugs=s["lugs"], out=sg)
            f = f"{side} Front Rubber Tire"
            fz = 7.5 if s["front"] == "narrow" else s["track_f"]   # on the stock front wheel (twins sit close)
            front_tire(m, f, xf, G + Rf, sg * fz, Rf, s["wf"], Rf - 6, out=sg)
            names.append(f)
        elif style == "whitewall":
            n = f"{side} Front Whitewall Tire"
            fz = 7.5 if s["front"] == "narrow" else s["track_f"]   # on the stock front wheel (twins sit close)
            front_tire(m, n, xf, G + Rf, sg * fz, Rf + 0.4, s["wf"] + 0.4, s["rim_f"], white=True, out=sg)
        names.append(n)
    return names


def tire_swaps(m):
    """Swaps and attach order for whatever tire upgrades the model has."""
    have = {p.get("part") for p in m.pieces}
    swaps, deps = [], []
    for side in SIDES:
        rear = [f"{side} Rear {t} Tire" for t in ("Turf", "Pulling", "Big", "Monster", "Rubber") if f"{side} Rear {t} Tire" in have]
        if rear:
            swaps.append((f"{side} Rear Tire", rear))
            for t in rear:
                deps.append((t, "attach", [f"{side} Rear Wheel"]))
            deps.append((f"{side} Rear Wheel", "remove", rear))
        front = [f"{side} Front {t} Tire" for t in ("Whitewall", "Monster", "Rubber") if f"{side} Front {t} Tire" in have]
        if front:
            swaps.append((f"{side} Front Tire", front))
            for t in front:
                deps.append((t, "attach", [f"{side} Front Wheel"]))
            deps.append((f"{side} Front Wheel", "remove", front))
        big = [t for t in (f"{side} Rear Monster Tire", f"{side} Rear Big Tire") if t in have]
        if big and f"{side} Fender" in have:  # (oversize rubber hits the stock fender: it comes off)
            swaps.append((f"{side} Fender", big))
    return swaps, deps


def up_rear_work_lights(m):
    """Cab tractors (the cab's light bar and beacon are stock): two work lamps on the back of the cab roof, aimed at the
    implement."""
    lo, hi = part_box(m, "Cab Roof")
    for side, sg in (("Left", 1), ("Right", -1)):
        z = sg * (hi[2] - 8)
        m.box(f"{side} Rear Work Light", (lo[0] - 1.5, hi[1] - 2, z), (3, 4, 5), BLACK, region=BODY, edge=0.6, part="Rear Work Lights")
        m.box(f"{side} Rear Work Light Lens", (lo[0] - 3.1, hi[1] - 2, z), (0.4, 3, 4), LAMP, region=BODY, finish=LIGHT, part="Rear Work Lights")


def up_garden_blade(m):
    """Garden tractors: a front snow blade on push arms under the nose."""
    s = m.s
    xf, tf = s["axf"], s.get("track_f", s["track_r"])
    m.box("Front Blade Moldboard", (xf + s["Rf"] + 10, G + 6, 0), (2.4, 10, 2 * tf + 6), (0.95, 0.45, 0.08), region=GEAR, edge=0.6,
          rot=(0, 0, -12), part="Front Snow Blade")
    for side, sg in (("Left", 1), ("Right", -1)):
        m.tube(f"{side} Blade Push Arm", [(xf - 10, G + 6, sg * 6), (xf + s["Rf"] + 8, G + 6, sg * 10)], 1.6, BLACK, region=GEAR,
               part="Front Snow Blade")


def full_kit(m, *, cab=False, loader=True, duals=True, hot=True, show=True, garden=False, stock=(), crawler=False, racer=False):
    """Every sensible upgrade for this tractor (FULL PARTS RULE), as custom parts. Returns the extra swaps.
    stock: equipment this tractor comes with from the factory ("cab", "canopy", "loader", "duals", "front_weights",
    "wheel_weights"): built first as stock parts, and not offered again as upgrades. racer: a racing mower (no
    implements, weights or fenders). Sets m.kit_skip (tools/kitcheck.py) for standard items it can't sensibly have."""
    m.kit_skip = {}
    if "cab" in stock:
        m.kit_skip["Canopy or cab"] = "it has a factory cab"
    if "canopy" in stock:
        m.kit_skip["Canopy or cab"] = "it has a factory ROPS and canopy"
    if "front_weights" in stock and ("wheel_weights" in stock or crawler):
        m.kit_skip["Weights"] = "its factory weights are already on"
    if racer:
        m.kit_skip.update({"Fenders": "a racing mower: no fenders", "Loader or implement": "a racing mower: no implements",
                           "Weights": "a racing mower: no ballast"})
    if crawler:
        why = "a crawler runs on tracks: no wheels, tires or front axle"
        m.kit_skip.update({k: why for k in ("Front axle", "Rear wheels", "Rear tires", "Front wheels", "Front tires")})
        m.kit_skip["Fenders"] = "a crawler: track guards instead of fenders"
    for st in stock:
        {"cab": lambda: up_cab(m, (0.92, 0.92, 0.92)), "canopy": lambda: up_canopy(m, color=(0.15, 0.15, 0.15)),
         "loader": lambda: up_loader(m), "duals": lambda: up_duals(m), "front_weights": lambda: up_front_weights(m, 10),
         "wheel_weights": lambda: up_wheel_weights(m)}[st]()
    n = len(m.pieces)
    if "cab" in stock:
        up_rear_work_lights(m)
    elif not cab and "canopy" not in stock:
        up_canopy(m, color=(0.15, 0.15, 0.15), lightbar=True, beacon=True)
    elif not cab:  # canopy is stock: the light bar and beacon are still upgrades
        top = G + m.s["seat_y"] + 64
        xr, tr = m.s["axr"], m.s["track_r"]
        m.box("Light Bar Body", (xr + 28, top + 6.5, 0), (5, 5, 2 * tr - 20), BLACK, region=BODY, edge=1, part="Light Bar")
        m.rnd("Beacon Dome", (xr - 34, top + 8, tr - 20), 4.4, 5, AMBER, region=BODY, finish=LIGHT, part="Amber Beacon")
    else:
        up_cab(m, (0.92, 0.92, 0.92))
    if "loader" in stock:
        loader = False
    if "duals" in stock:
        duals = False
    if crawler:  # tracks, no wheels: no wheel weights, duals or tire upgrades; a dozer blade instead of the loader
        duals = False
        loader = False
        up_dozer(m)
    if not garden:
        if "wheel_weights" not in stock and not crawler:
            up_wheel_weights(m, chrome=False)
        if "front_weights" not in stock:
            up_front_weights(m, 8)
        up_turbo(m)
        up_power_steering(m)
        up_remotes(m)
        up_snow_blade(m)
        up_plow(m)
        up_hay_wagon(m)
        up_hayride(m)
    elif not racer:  # garden tractors take wheel weights and a front snow blade too
        up_wheel_weights(m)
        up_garden_blade(m)
    if loader and not garden:
        up_loader(m)
    if duals and not garden:
        up_duals(m)
    if show:
        up_pinstripes(m)
        up_bobblehead(m)
        up_umbrella(m)
        up_radio(m)
        if not crawler:
            up_tires(m, "whitewall")
    up_racing_seat(m)
    up_underglow(m)
    up_big_cam(m)
    up_stereo(m)
    if hot:
        up_stacks(m, 4, flames=True)
        up_nitrous(m)
        up_pull_hitch(m)
        if not garden:
            up_twin = up_turbos
            up_twin(m)
            up_blower(m)
            if not crawler:
                up_tires(m, "pull")
                up_tires(m, "monster")
    if not crawler:
        up_tires(m, "turf" if garden else "big")
    if m.s.get("steel"):
        up_tires(m, "rubber")
    if not garden:
        up_rotary_cutter(m)
        up_box_blade(m)
    up_chopped_wheel(m)
    up_show_seat(m)
    mark_custom(m, n)
    swaps = [("Exhaust Stack", ["Chrome Stacks"]), ("Seat", ["Racing Seat"]), ("Turbocharger", ["Twin Turbos"]),
             ("Air Cleaner", ["Blower"]), ("Weight Bracket", ["Loader Frame"]), ("Drawbar", ["Pulling Hitch", "Quick Hitch"]),
             ("Snow Blade", ["Plow", "Wheelie Bars", "Rotary Cutter", "Box Blade"]), ("Plow", ["Rotary Cutter", "Box Blade"]),
             ("Rotary Cutter", ["Box Blade"]), ("Seat", ["Show Seat"]), ("Racing Seat", ["Show Seat"]), ("Steering Wheel", ["Chopped Steering Wheel"]), ("Weight Bracket", ["Dozer Blade"]), ("Hay Wagon", ["Plow", "Snow Blade", "Wheelie Bars", "Pulling Hitch", "Rotary Cutter", "Box Blade"]), ("Seat Umbrella", ["Canopy", "Cab Roof"]), ("Left Dual Wheel", ["Left Rear Monster Tire"]),
             ("Right Dual Wheel", ["Right Rear Monster Tire"])]
    if "cab" in stock:  # no umbrella or canopy over a cab
        swaps = [x for x in swaps if x[0] != "Seat Umbrella"]
    ts, td = tire_swaps(m)
    return swaps + ts, td
