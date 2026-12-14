"""Semi trailers (kind "semi_trailer", ids 900-949). Run: python3 -I rigs_trailers.py <out dir> [stem ...]
64 game units a meter, +x front (the kingpin end), +z the left side, y up from the ground G. A 53 ft van is about
1000 units long: it lives in the Truck Yard, couples to a rig's fifth wheel (src/hitch.h) and is worked on in the
workshop bay, which sizes itself from the model."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from parts import *  # noqa: E402,F401,F403
from parts import FRAME  # noqa: E402
from kit import modernize, tally, lug_ring  # noqa: E402
from rigkit import ALU, STEEL, RUBBER, lug_wheel, rules_with, dep_adder, save_kind  # noqa: E402

VAN_WHITE = (0.92, 0.92, 0.90)
WOOD = (0.45, 0.32, 0.20)

TRAILER_PRICES = {
    "Front Wall": (150, 1200), "Left Side Panel": (300, 2400), "Right Side Panel": (300, 2400), "Roof": (200, 1600),
    "Left Rear Door": (150, 1100), "Right Rear Door": (150, 1100), "Rear Frame": (200, 1400),
    "Rear Bumper": (80, 600), "Tail Lights": (10, 120), "Marker Lights": (5, 80), "Clearance Lights": (5, 60),
    "Reflective Tape": (10, 90), "Kingpin": (60, 420), "Upper Coupler": (200, 1600), "Landing Gear": (180, 1300),
    "Crank Handle": (10, 80), "Slider": (250, 1800), "Front Axle": (300, 2000), "Rear Axle": (300, 2000),
    "Air Ride": (120, 900), "Air Tanks": (40, 320), "Gladhands": (5, 50), "Light Plug": (8, 70),
    "Mud Flaps": (10, 120), "Floor": (300, 2200), "Door Seals": (10, 90), "License Plate Light": (4, 40),
}
for _s in ("Left", "Right"):
    for _a in ("Front", "Rear"):
        TRAILER_PRICES[f"{_s} {_a} Wheels"] = (200, 1300)
        TRAILER_PRICES[f"{_s} {_a} Brakes"] = (40, 300)


def _running_gear(m, *, xa0, xa1, hw, td, ys, color=STEEL):
    """The sliding tandem at the back: subframe, two axles with air ride, duals, drum brakes, air tanks, mud flaps."""
    R = td / 2
    yw = G + R
    zo, zi = hw - 12, hw - 34
    xs0, xs1 = xa1 - R - 18, xa0 + R + 18
    m.pair("Slider Rail", "Box", xs0, xs1, ys - 16, ys, 24, 30, color=color, region=GEAR, part="Slider")
    for k, x in enumerate((xs0 + 10, (xs0 + xs1) / 2, xs1 - 10)):
        m.span(f"Slider Cross {k + 1}", "Box", x - 3, x + 3, ys - 14, ys - 4, -24, 24, color=color, region=GEAR,
               part="Slider")
    m.pair("Slider Pin Handle", "Box", xs1 - 30, xs1 - 26, ys - 12, ys - 8, 30, 46, color=(0.85, 0.15, 0.10),
           region=GEAR, part="Slider")
    for where, x in (("Front", xa0), ("Rear", xa1)):
        m.add(f"{where} Axle Beam", "Round", (x, yw, 0), (9, 2 * (zi - 10), 9), DARK, region=GEAR, rot=(90, 0, 0),
              part=f"{where} Axle", smooth=True)
        for side, sz in (("Left", 1), ("Right", -1)):
            lug_wheel(m, f"{side} {where} Wheels", x, sz * zo, td, 20, inner=sz * zi)
            m.add(f"{side} {where} Brake Drum", "Round", (x, yw, sz * (zi - 14)), (td * 0.52, 9, td * 0.52), DARK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
            m.add(f"{side} {where} Brake Chamber", "Round", (x - 16, yw + 10, sz * (zi - 22)), (11, 12, 11), BLACK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
            m.add(f"{side} {where} Air Bag", "Round", (x - 20, (yw + ys - 16) / 2 + 4, sz * 27), (16, ys - 16 - yw - 2, 16),
                  RUBBER, region=GEAR, part="Air Ride", smooth=True)
            m.add(f"{side} {where} Trailing Arm", "Box", (x + 2, yw + 4, sz * 27), (44, 6, 7), color, region=GEAR,
                  part="Air Ride")
    m.add("Air Tank", "Round", ((xa0 + xa1) / 2, ys - 26, 0), (14, 44, 14), (0.75, 0.75, 0.77), region=GEAR,
          rot=(90, 0, 0), part="Air Tanks", smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Mud Flap", "Box", (xa1 - R - 12, G + 30, sz * (hw - 23)), (2, 46, 44), RUBBER, region=GEAR,
              part="Mud Flaps")
        m.add(f"{side} Mud Flap Hanger", "Box", (xa1 - R - 12, G + 55, sz * (hw - 23)), (4, 4, 46), ALU, region=GEAR,
              part="Mud Flaps")


def dry_van(name, *, L=1000, W=156, H=252, td=64, paint=VAN_WHITE, posts=26, vintage=False, reefer=False):
    """A 53 ft dry van (vintage: a riveted 40 footer). A plain box on a wooden floor, swing doors at the back with
    lock rods, a rear frame and underride guard, landing gear a third of the way back, the kingpin under the front,
    a sliding tandem at the back. Returns the model (rules set)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yb = G + 82            # bottom of the box: the coupler plate (yb - 10) rides on a rig's fifth wheel plate
    yt = G + H             # roof
    trim = ALU

    # ---------------- box ----------------
    m.span("Floor Boards", "Box", xr + 6, xf - 6, yb, yb + 6, -(hw - 3), hw - 3, color=WOOD, region=BODY, part="Floor")
    for k in range(12):
        x = xr + 60 + k * (L - 140) / 11
        m.span(f"Floor Crossmember {k + 1}", "Box", x - 3, x + 3, yb - 8, yb, -(hw - 4), hw - 4, color=DARK,
               region=GEAR, part="Floor")
    m.span("Front Wall Panel", "Box", xf - 3, xf, yb, yt, -(hw - 2), hw - 2, color=paint, paint=True, region=BODY,
           part="Front Wall")
    m.pair("Front Corner Cap", "Box", xf - 6, xf + 0.5, yb, yt, hw - 3, hw + 0.5, color=trim, region=BODY,
           part="Front Wall", edge=1.5, steps=2)
    m.pair("Side Panel", "Box", xr + 14, xf - 6, yb + 6, yt - 8, hw - 2, hw, color=paint, paint=True, region=BODY,
           part="{side} Side Panel")
    for p in m.pieces[-2:]:
        p["part"] = ("Left" if p["name"].startswith("Left") else "Right") + " Side Panel"
    m.span("Roof Sheet", "Box", xr + 14, xf - 6, yt - 3, yt, -(hw - 2), hw - 2, color=(0.88, 0.89, 0.90), region=BODY,
           part="Roof")
    for side, sz in (("Left", 1), ("Right", -1)):  # top and bottom rails, posts on the outside
        m.add(f"{side} Top Rail", "Box", ((xr + xf) / 2 + 4, yt - 4, sz * (hw + 0.5)), (L - 20, 9, 2), trim, region=BODY,
              part="Roof", edge=0.8, steps=1)
        m.add(f"{side} Bottom Rail", "Box", ((xr + xf) / 2 + 4, yb + 4, sz * (hw + 0.6)), (L - 20, 12, 2.4), trim,
              region=BODY, part="Floor", edge=0.8, steps=1)
        if vintage:  # riveted panels: rivet rows as thin strips
            for k in range(posts):
                x = xr + 20 + k * (L - 34) / (posts - 1)
                m.add(f"{side} Rivet Row {k + 1}", "Box", (x, (yb + yt) / 2, sz * (hw + 0.4)), (1.2, yt - yb - 18, 0.8),
                      (0.70, 0.71, 0.73), region=BODY, part=f"{side} Side Panel")
        else:
            for k in range(posts):
                x = xr + 22 + k * (L - 40) / (posts - 1)
                m.add(f"{side} Side Post {k + 1}", "Box", (x, (yb + yt) / 2, sz * (hw + 0.5)), (3, yt - yb - 16, 1),
                      (0.80, 0.81, 0.83), region=BODY, part=f"{side} Side Panel")
    # ---------------- back end ----------------
    m.span("Rear Header", "Box", xr, xr + 14, yt - 18, yt, -hw - 0.5, hw + 0.5, color=trim, region=BODY,
           part="Rear Frame", edge=1, steps=1)
    m.span("Rear Sill", "Box", xr, xr + 14, yb - 4, yb + 10, -hw - 0.5, hw + 0.5, color=STEEL, region=BODY,
           part="Rear Frame")
    m.pair("Rear Post", "Box", xr, xr + 14, yb + 10, yt - 18, hw - 9, hw + 0.5, color=trim, region=BODY,
           part="Rear Frame")
    dz = hw - 9
    for side, sz in (("Left", 1), ("Right", -1)):
        z0, z1 = sz * 0.6, sz * dz
        m.span(f"{side} Rear Door Panel", "Box", xr - 2, xr + 1, yb + 11, yt - 19, min(z0, z1), max(z0, z1),
               color=paint, paint=True, region=BODY, part=f"{side} Rear Door")
        for k, zz in enumerate((0.3, 0.72)):
            z = sz * dz * zz
            m.add(f"{side} Lock Rod {k + 1}", "Round", (xr - 3.5, (yb + yt) / 2 - 4, z), (2.2, yt - yb - 34, 2.2), CHROME,
                  region=BODY, part=f"{side} Rear Door", smooth=True)
            m.add(f"{side} Lock Handle {k + 1}", "Box", (xr - 4, yb + 52, z - sz * 6), (2, 2.5, 14), CHROME, region=BODY,
                  part=f"{side} Rear Door")
        for k, y in enumerate((yb + 30, (yb + yt) / 2, yt - 40)):
            m.add(f"{side} Door Hinge {k + 1}", "Box", (xr - 2.5, y, sz * (dz - 2)), (3, 6, 10), DARK, region=BODY,
                  part=f"{side} Rear Door")
        m.add(f"{side} Door Seal", "Box", (xr - 0.5, (yb + yt) / 2, sz * (dz + 0.5)), (2, yt - yb - 30, 1.5), RUBBER,
              region=BODY, part="Door Seals")
    # underride guard and lights
    ug_y = G + 40
    m.span("Underride Bar", "Box", xr + 6, xr + 16, ug_y - 6, ug_y + 4, -(hw - 8), hw - 8, color=STEEL, region=GEAR,
           part="Rear Bumper", edge=1, steps=1)
    m.pair("Underride Upright", "Box", xr + 10, xr + 16, ug_y + 4, yb - 4, 30, 38, color=STEEL, region=GEAR,
           part="Rear Bumper")
    for k in range(6):
        z0 = -(hw - 8) + k * (2 * (hw - 8)) / 6
        m.span(f"Bumper Tape {k + 1}", "Box", xr + 5, xr + 6, ug_y - 4, ug_y + 2, z0 + 0.5, z0 + 2 * (hw - 8) / 6 - 0.5,
               color=RED if k % 2 == 0 else WHITE, region=GEAR, part="Reflective Tape")
    for side, sz in (("Left", 1), ("Right", -1)):
        for k, z in enumerate((hw - 18, hw - 30)):
            m.add(f"{side} Tail Light {k + 1}", "Round", (xr - 0.5, yb + 2, sz * z), (9, 2, 9), RED, finish=LIGHT,
                  region=BODY, rot=(0, 0, 90), part="Tail Lights", smooth=True)
        m.add(f"{side} Rear Marker", "Box", (xr + 2, yt - 10, sz * (hw + 0.6)), (5, 3, 1.5), RED, finish=LIGHT,
              region=BODY, part="Marker Lights")
        m.add(f"{side} Mid Marker", "Box", ((xr + xf) / 2, yb + 4, sz * (hw + 1.6)), (5, 3, 1.5), AMBER, finish=LIGHT,
              region=BODY, part="Marker Lights")
        m.add(f"{side} Front Marker", "Box", (xf - 10, yt - 10, sz * (hw + 0.6)), (5, 3, 1.5), AMBER, finish=LIGHT,
              region=BODY, part="Marker Lights")
        for k in range(8):  # conspicuity tape along the bottom rail
            x = xr + 40 + k * (L - 120) / 7
            m.add(f"{side} Side Tape {k + 1}", "Box", (x, yb + 4, sz * (hw + 2)), (22, 4, 0.6),
                  RED if k % 2 == 0 else WHITE, region=BODY, part="Reflective Tape")
    for k in range(3):
        m.add(f"Rear Clearance Light {k + 1}", "Box", (xr - 0.5, yt - 9, (k - 1) * 10), (1.5, 3, 5), RED, finish=LIGHT,
              region=BODY, part="Clearance Lights")
        m.add(f"Front Clearance Light {k + 1}", "Box", (xf + 0.5, yt - 9, (k - 1) * 10), (1.5, 3, 5), AMBER,
              finish=LIGHT, region=BODY, part="Clearance Lights")
    m.add("License Plate", "Box", (xr - 2.5, ug_y + 18, -hw + 26), (1, 9, 18), (0.90, 0.88, 0.60), region=BODY,
          part="License Plate Light")
    m.add("License Plate Lamp", "Box", (xr - 3, ug_y + 24, -hw + 26), (2, 2, 6), CHROME, region=BODY,
          part="License Plate Light")
    # ---------------- front end: kingpin, upper coupler, gladhands, landing gear ----------------
    xk = xf - 58
    m.span("Upper Coupler Plate", "Box", xf - 120, xf - 6, yb - 10, yb - 2, -(hw - 12), hw - 12, color=DARK,
           region=GEAR, part="Upper Coupler")
    m.add("Kingpin Pin", "Round", (xk, yb - 16, 0), (8, 12, 8), STEEL, region=GEAR, part="Kingpin", smooth=True,
          hitch=True)
    m.add("Kingpin Collar", "Round", (xk, yb - 11, 0), (13, 3, 13), DARK, region=GEAR, part="Kingpin", smooth=True)
    m.add("Gladhand Red", "Round", (xf + 2, yb + 22, 14), (6, 4, 6), (0.80, 0.10, 0.08), region=GEAR, rot=(0, 0, 90),
          part="Gladhands")
    m.add("Gladhand Blue", "Round", (xf + 2, yb + 22, 4), (6, 4, 6), (0.10, 0.25, 0.75), region=GEAR, rot=(0, 0, 90),
          part="Gladhands")
    m.add("Light Plug Box", "Box", (xf + 2, yb + 22, -10), (4, 9, 9), (0.15, 0.45, 0.20), region=GEAR, part="Light Plug")
    xl = xf - 300
    leg_z = hw - 26
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Landing Leg Outer", "Box", (xl, (G + 30 + yb - 10) / 2, sz * leg_z), (9, yb - 10 - G - 30, 9), DARK,
              region=GEAR, part="Landing Gear")
        m.add(f"{side} Landing Leg Inner", "Box", (xl, G + 18, sz * leg_z), (7, 28, 7), STEEL, region=GEAR,
              part="Landing Gear")
        m.add(f"{side} Sand Shoe", "Box", (xl, G + 2, sz * leg_z), (18, 4, 14), DARK, region=GEAR, part="Landing Gear")
        m.add(f"{side} Leg Brace", "Box", (xl + 30, yb - 32, sz * leg_z), (64, 4, 4), DARK, region=GEAR,
              rot=(0, 0, -28), part="Landing Gear")
    m.span("Landing Gear Cross Shaft", "Box", xl - 2, xl + 2, yb - 40, yb - 36, -leg_z, leg_z, color=STEEL,
           region=GEAR, part="Landing Gear")
    m.add("Landing Gear Box", "Box", (xl, yb - 36, -(leg_z + 7)), (12, 14, 6), DARK, region=GEAR, part="Landing Gear")
    m.add("Crank Arm", "Box", (xl, yb - 44, -(leg_z + 12)), (3, 18, 3), STEEL, region=GEAR, part="Crank Handle")
    m.add("Crank Grip", "Round", (xl, yb - 54, -(leg_z + 16)), (3, 8, 3), BLACK, region=GEAR, rot=(90, 0, 0),
          part="Crank Handle", smooth=True)
    # ---------------- running gear ----------------
    xa1 = xr + 70
    xa0 = xa1 + 82
    _running_gear(m, xa0=xa0, xa1=xa1, hw=hw, td=td, ys=yb - 8)

    g = {"kind": "semi_trailer", "bolt_counts": {}, "extra_bolts": {}}
    g["bolt_counts"].update({
        "Front Wall": 6, "Left Side Panel": 8, "Right Side Panel": 8, "Roof": 6, "Left Rear Door": 4,
        "Right Rear Door": 4, "Rear Frame": 6, "Rear Bumper": 4, "Tail Lights": 4, "Marker Lights": 6,
        "Clearance Lights": 6, "Reflective Tape": 2, "Kingpin": 6, "Upper Coupler": 8, "Landing Gear": 8,
        "Crank Handle": 2, "Slider": 8, "Front Axle": 6, "Rear Axle": 6, "Air Ride": 8, "Air Tanks": 4,
        "Gladhands": 2, "Light Plug": 2, "Mud Flaps": 4, "Floor": 8, "Door Seals": 2, "License Plate Light": 2})
    for s in ("Left", "Right"):
        for a in ("Front", "Rear"):
            g["bolt_counts"][f"{s} {a} Brakes"] = 4
    for p in m.pieces:
        if p["shape"] == "Wheel" and p["region"] == GEAR and not p["name"].endswith("Inner"):
            g["extra_bolts"][p.get("part", p["name"])] = lambda mm, part: lug_ring(mm, part, 10)
    modernize(m)
    trailer_rules(m, g)
    return m


def trailer_rules(m, g):
    rules = rules_with(m, g, TRAILER_PRICES)
    dep = dep_adder(rules)
    for s in ("Left", "Right"):
        for a in ("Front", "Rear"):
            dep(f"{s} {a} Wheels", "attach", [f"{s} {a} Brakes"])
            dep(f"{s} {a} Brakes", "remove", [f"{s} {a} Wheels"])
            dep(f"{s} {a} Brakes", "attach", [f"{a} Axle"])
        dep(f"{s} Rear Door", "attach", ["Rear Frame"])
    dep("Front Axle", "remove", ["Left Front Wheels", "Right Front Wheels", "Left Front Brakes", "Right Front Brakes"])
    dep("Rear Axle", "remove", ["Left Rear Wheels", "Right Rear Wheels", "Left Rear Brakes", "Right Rear Brakes"])
    dep("Front Axle", "attach", ["Slider"])
    dep("Rear Axle", "attach", ["Slider"])
    dep("Air Ride", "attach", ["Front Axle", "Rear Axle"])
    dep("Slider", "remove", ["Front Axle", "Rear Axle", "Air Ride", "Air Tanks"])
    dep("Kingpin", "attach", ["Upper Coupler"])
    dep("Upper Coupler", "remove", ["Kingpin"])
    dep("Crank Handle", "attach", ["Landing Gear"])
    dep("Landing Gear", "remove", ["Crank Handle"])
    dep("Rear Frame", "remove", ["Left Rear Door", "Right Rear Door", "Door Seals"])
    dep("Door Seals", "attach", ["Rear Frame"])
    dep("Tail Lights", "attach", ["Rear Frame"])
    m.rules = rules
    return rules


SPECS = [
    ("wabash_dry_van", "2005 Wabash 53 ft Dry Van", dict()),
]


def _maker(name, kw):
    return lambda: dry_van(name, **kw)


TRAILERS = [(stem, _maker(name, kw)) for stem, name, kw in SPECS]


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in TRAILERS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "semi_trailer")
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
