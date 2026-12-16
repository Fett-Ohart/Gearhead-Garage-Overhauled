"""Semi trailers (kind "semi_trailer", ids 900-949). Run: python3 -I rigs_trailers.py <out dir> [stem ...]
64 game units a meter, +x front (the kingpin end), +z the left side, y up from the ground G. A 53 ft van is about
1000 units long: it lives in the Truck Yard, couples to a rig's fifth wheel (src/hitch.h) and is worked on in the
workshop bay, which sizes itself from the model."""
import math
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


def _hpipe(m, name, x0, x1, y, z, dia, color, part, region=BODY):
    """A round bar lying along x from x0 to x1 (a Round's axis is y: turned 90 degrees about z)."""
    return m.add(name, "Round", ((x0 + x1) / 2, y, z), (dia, abs(x1 - x0), dia), color, region=region, rot=(0, 0, 90),
                 part=part, smooth=True)


def _chassis(m, *, L, W, td, yb, paint, xl=None, axles=2, spread=82, springs=False, under=True, tape=True,
             rear_lights_y=None, deck_rails=True):
    """What every semi trailer has: kingpin and coupler plate under the front, gladhands and light plug on the front,
    landing gear, the running gear at the back, underride guard, tail and marker lights, mud flaps, license plate.
    yb: the underside of the body or deck at the front (the coupler plate rides at yb - 10)."""
    xf, xr = L / 2, -L / 2
    hw = W / 2
    xk = xf - 58
    m.span("Upper Coupler Plate", "Box", xf - 120, xf - 6, yb - 10, yb - 2, -(hw - 12), hw - 12, color=DARK,
           region=GEAR, part="Upper Coupler")
    m.add("Kingpin Pin", "Round", (xk, yb - 16, 0), (8, 12, 8), STEEL, region=GEAR, part="Kingpin", smooth=True,
          hitch=True)
    m.add("Kingpin Collar", "Round", (xk, yb - 11, 0), (13, 3, 13), DARK, region=GEAR, part="Kingpin", smooth=True)
    m.add("Gladhand Red", "Round", (xf + 2, yb + 14, 14), (6, 4, 6), (0.80, 0.10, 0.08), region=ENGINE, rot=(0, 0, 90),
          part="Gladhands")
    m.add("Gladhand Blue", "Round", (xf + 2, yb + 14, 4), (6, 4, 6), (0.10, 0.25, 0.75), region=ENGINE, rot=(0, 0, 90),
          part="Gladhands")
    m.add("Light Plug Box", "Box", (xf + 2, yb + 14, -10), (4, 9, 9), (0.15, 0.45, 0.20), region=ENGINE, part="Light Plug")
    # the bracket they hang on, off the front of the coupler plate (tankers and tubs have no front wall there)
    m.span("Gladhand Bracket", "Box", xf - 8, xf + 0.5, yb - 4, yb + 22, -16, 20, color=DARK, region=ENGINE,
           part="Gladhands")
    xl = xf - 300 if xl is None else xl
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
    xa1 = xr + 70
    xa0 = xa1 + spread if axles == 2 else xa1
    ys = G + 74 if under else yb - 8
    _running_gear(m, xa0=xa0, xa1=xa1, hw=hw, td=td, ys=ys, axles=axles, springs=springs)
    # underride guard, lights, plate
    ug_y = G + 40
    m.span("Underride Bar", "Box", xr + 6, xr + 16, ug_y - 6, ug_y + 4, -(hw - 8), hw - 8, color=STEEL, region=GEAR,
           part="Rear Bumper", edge=1, steps=1)
    m.pair("Underride Upright", "Box", xr + 10, xr + 16, ug_y + 4, G + 74, 30, 38, color=STEEL, region=GEAR,
           part="Rear Bumper")
    for k in range(6):
        z0 = -(hw - 8) + k * (2 * (hw - 8)) / 6
        m.span(f"Bumper Tape {k + 1}", "Box", xr + 5, xr + 6, ug_y - 4, ug_y + 2, z0 + 0.5, z0 + 2 * (hw - 8) / 6 - 0.5,
               color=RED if k % 2 == 0 else WHITE, region=GEAR, part="Reflective Tape")
    ly = rear_lights_y if rear_lights_y is not None else G + 72
    m.span("Light Bar", "Box", xr + 1, xr + 8, ly - 6, ly + 6, -(hw - 4), hw - 4, color=DARK, region=BODY,
           part="Tail Lights")
    for side, sz in (("Left", 1), ("Right", -1)):
        for k, z in enumerate((hw - 16, hw - 28)):
            m.add(f"{side} Tail Light {k + 1}", "Round", (xr - 0.5, ly, sz * z), (9, 2, 9), RED, finish=LIGHT,
                  region=BODY, rot=(0, 0, 90), part="Tail Lights", smooth=True)
    m.add("License Plate", "Box", (xr - 0.5, ly - 1, -hw + 46), (1, 9, 18), (0.90, 0.88, 0.60), region=BODY,
          part="License Plate Light")
    m.add("License Plate Lamp", "Box", (xr - 1, ly + 5, -hw + 46), (2, 2, 6), CHROME, region=BODY,
          part="License Plate Light")
    return xa0, xa1


def _running_gear(m, *, xa0, xa1, hw, td, ys, axles=2, springs=False, color=STEEL):
    """The back axles: subframe (a sliding tandem), axles on air ride (springs: leaf springs, the old way), duals,
    drum brakes, an air tank, mud flaps."""
    R = td / 2
    yw = G + R
    zo, zi = hw - 12, hw - 34
    xs0, xs1 = xa1 - R - 18, xa0 + R + 18
    m.pair("Slider Rail", "Box", xs0, xs1, ys - 16, ys, 24, 30, color=color, region=GEAR, part="Slider")
    for k, x in enumerate((xs0 + 10, (xs0 + xs1) / 2, xs1 - 10)):
        m.span(f"Slider Cross {k + 1}", "Box", x - 3, x + 3, ys - 14, ys - 4, -24, 24, color=color, region=GEAR,
               part="Slider")
    if not springs:
        m.pair("Slider Pin Handle", "Box", xs1 - 30, xs1 - 26, ys - 12, ys - 8, 30, 46, color=(0.85, 0.15, 0.10),
               region=GEAR, part="Slider")
    wheres = (("Front", xa0), ("Rear", xa1)) if axles == 2 else (("Rear", xa1),)
    for where, x in wheres:
        m.add(f"{where} Axle Beam", "Round", (x, yw, 0), (9, 2 * (zi - 10), 9), DARK, region=GEAR, rot=(90, 0, 0),
              part=f"{where} Axle", smooth=True)
        for side, sz in (("Left", 1), ("Right", -1)):
            lug_wheel(m, f"{side} {where} Wheels", x, sz * zo, td, 20, inner=sz * zi)
            m.add(f"{side} {where} Brake Drum", "Round", (x, yw, sz * (zi - 14)), (td * 0.52, 9, td * 0.52), DARK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
            m.add(f"{side} {where} Brake Chamber", "Round", (x - 16, yw + 10, sz * (zi - 22)), (11, 12, 11), BLACK,
                  region=GEAR, rot=(90, 0, 0), part=f"{side} {where} Brakes")
            if springs:
                m.add(f"{side} {where} Leaf Spring", "Box", (x, yw + 8, sz * 27), (70, 6, 7), DARK, region=GEAR,
                      part="Leaf Springs", edge=1, steps=1)
            else:
                m.add(f"{side} {where} Air Bag", "Round", (x - 20, (yw + ys - 16) / 2 + 4, sz * 27),
                      (16, max(4, ys - 16 - yw - 2), 16), RUBBER, region=GEAR, part="Air Ride", smooth=True)
                m.add(f"{side} {where} Trailing Arm", "Box", (x + 2, yw + 4, sz * 27), (44, 6, 7), color, region=GEAR,
                      part="Air Ride")
    m.add("Air Tank", "Round", ((xa0 + xa1) / 2 + (0 if axles == 2 else 40), ys - 21, 0), (14, 44, 14),
          (0.75, 0.75, 0.77), region=ENGINE, rot=(90, 0, 0), part="Air Tanks", smooth=True)
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Mud Flap", "Box", (xa1 - R - 12, G + 30, sz * (hw - 23)), (2, 46, 44), RUBBER, region=GEAR,
              part="Mud Flaps")
        m.add(f"{side} Mud Flap Hanger", "Box", (xa1 - R - 12, G + 55, sz * (hw + 23) / 2), (4, 4, hw - 23), ALU,
              region=GEAR, part="Mud Flaps")   # reaches in to the slider rail
        if ys - 16 > G + 57:
            m.add(f"{side} Mud Flap Bracket", "Box", (xa1 - R - 12, (G + 55 + ys - 16) / 2, sz * 27), (4, ys - 16 - G - 55, 5),
                  ALU, region=GEAR, part="Mud Flaps")


def _markers(m, *, L, hw, y, y_top=None, color_front=AMBER, zm=None):
    """Side marker lights (amber front and middle, red at the back) and the side tape along y. zm: the side's z
    where it is not the trailer's full width (a tank, a dump tub)."""
    xf, xr = L / 2, -L / 2
    hw = hw if zm is None else zm - 0.5
    for side, sz in (("Left", 1), ("Right", -1)):
        m.add(f"{side} Rear Marker", "Box", (xr + 4, y, sz * (hw + 0.8)), (5, 3, 1.5), RED, finish=LIGHT, region=BODY,
              part="Marker Lights")
        m.add(f"{side} Mid Marker", "Box", (0, y, sz * (hw + 0.8)), (5, 3, 1.5), AMBER, finish=LIGHT, region=BODY,
              part="Marker Lights")
        m.add(f"{side} Front Marker", "Box", (xf - 8, y if y_top is None else y_top, sz * (hw + 0.8)), (5, 3, 1.5),
              color_front, finish=LIGHT, region=BODY, part="Marker Lights")
        for k in range(8):
            x = xr + 40 + k * (L - 120) / 7
            m.add(f"{side} Side Tape {k + 1}", "Box", (x, y - 5, sz * (hw + 0.9)), (22, 4, 0.6),
                  RED if k % 2 == 0 else WHITE, region=BODY, part="Reflective Tape")


def _finish(m, extra_bolts=None):
    g = {"kind": "semi_trailer", "bolt_counts": dict(BOLTS), "extra_bolts": {}}
    g["bolt_counts"].update(extra_bolts or {})
    for s in ("Left", "Right"):
        for a in ("Front", "Rear"):
            g["bolt_counts"][f"{s} {a} Brakes"] = 4
    for p in m.pieces:
        if p["shape"] == "Wheel" and p["region"] == GEAR and not p["name"].endswith("Inner"):
            g["extra_bolts"][p.get("part", p["name"])] = lambda mm, part: lug_ring(mm, part, 10)
    _paint_zones(m)
    modernize(m)
    trailer_rules(m, g)
    return m


# shells a customer can have painted (tankers, hoppers and dump tubs come polished or painted, so they take paint too)
PAINT_TOO = ("Tank Barrel", "Tank Head", "Dump Side", "Dump Front", "Dump Tub Floor", "Tailgate Panel", "Side Wall",
             "Front Slope", "Rear Slope", "Hopper Chute", "Hopper Cone")
LOWER = ("Main Beams", "Gooseneck", "Lower Deck", "Frame", "Headboard")


def _paint_zones(m):
    """Body Paint zones (car.json paint_zones): the box or tank is the upper color, beams/decks the lower, the roof
    its own, the rims their own."""
    for p in m.pieces:
        name, part = p["name"], p.get("part", p["name"])
        if any(k in name for k in PAINT_TOO):
            p["paint"] = True
            p["finish"] = 0  # a polished finish under paint reads as a mirror
        if p["shape"] == "Wheel":
            p["zone"] = "rim"
        elif p.get("paint"):
            p["zone"] = "roof" if "Roof" in part else "lower" if any(k in part for k in LOWER) else "upper"


BOLTS = {"Front Wall": 6, "Left Side Panel": 8, "Right Side Panel": 8, "Roof": 6, "Left Rear Door": 4,
         "Right Rear Door": 4, "Rear Frame": 6, "Rear Bumper": 4, "Tail Lights": 4, "Marker Lights": 6,
         "Clearance Lights": 6, "Reflective Tape": 2, "Kingpin": 6, "Upper Coupler": 8, "Landing Gear": 8,
         "Crank Handle": 2, "Slider": 8, "Front Axle": 6, "Rear Axle": 6, "Air Ride": 8, "Leaf Springs": 8,
         "Air Tanks": 4, "Gladhands": 2, "Light Plug": 2, "Mud Flaps": 4, "Floor": 8, "Door Seals": 2,
         "License Plate Light": 2, "Deck": 8, "Main Beams": 0, "Headboard": 6, "Winches": 6, "Stake Pockets": 2,
         "Gooseneck": 8, "Ramps": 4, "Tank": 8, "Manhole Covers": 6, "Catwalk": 4, "Hose Tubes": 4,
         "Valves": 4, "Placards": 2, "Upper Deck": 8, "Lower Deck": 8, "Hydraulic Cylinder": 6, "Dump Body": 8,
         "Tailgate": 4, "Tarp": 4, "Hoppers": 6, "Hopper Gates": 4, "Discharge Pipe": 4, "Reefer Unit": 6,
         "Reefer Fuel Tank": 4, "Vent Slats": 0, "Load Gate": 4}


def _box(m, *, L, W, H, yb, paint, posts, vintage=False, belly=None, slots=False):
    """A van body: floor, front wall, side panels with posts (vintage: rivet rows; slots: livestock vents), roof,
    rails, rear frame and swing doors with lock rods. belly: (x0, x1, drop) a drop floor between x0 and x1."""
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yt = G + H
    trim = ALU
    m.span("Floor Boards", "Box", xr + 6, xf - 6, yb, yb + 6, -(hw - 3), hw - 3, color=WOOD, region=BODY, part="Floor")
    for k in range(12):
        x = xr + 60 + k * (L - 140) / 11
        if belly and belly[0] < x < belly[1]:
            continue
        m.span(f"Floor Crossmember {k + 1}", "Box", x - 3, x + 3, yb - 8, yb, -(hw - 4), hw - 4, color=DARK,
               region=GEAR, part="Floor")
    m.span("Front Wall Panel", "Box", xf - 3, xf, yb, yt, -(hw - 2), hw - 2, color=paint, paint=True, region=BODY,
           part="Front Wall")
    m.pair("Front Corner Cap", "Box", xf - 6, xf + 0.5, yb, yt, hw - 3, hw + 0.5, color=trim, region=BODY,
           part="Front Wall", edge=1.5, steps=2)
    for side, sz in (("Left", 1), ("Right", -1)):
        z0, z1 = sz * (hw - 2), sz * hw
        m.span(f"{side} Side Panel Sheet", "Box", xr + 14, xf - 6, yb + 6, yt - 8, min(z0, z1), max(z0, z1),
               color=paint, paint=True, region=BODY, part=f"{side} Side Panel")
        if belly:
            x0, x1, drop = belly
            m.span(f"{side} Belly Side", "Box", x0, x1, yb - drop, yb + 6, min(z0, z1), max(z0, z1), color=paint,
                   paint=True, region=BODY, part=f"{side} Side Panel")
        m.add(f"{side} Top Rail", "Box", ((xr + xf) / 2 + 4, yt - 4, sz * (hw + 0.5)), (L - 20, 9, 2), trim, region=BODY,
              part="Roof", edge=0.8, steps=1)
        m.add(f"{side} Bottom Rail", "Box", ((xr + xf) / 2 + 4, yb + 4, sz * (hw + 0.6)), (L - 20, 12, 2.4), trim,
              region=BODY, part="Floor", edge=0.8, steps=1)
        for k in range(posts):
            x = xr + 22 + k * (L - 40) / (posts - 1)
            if vintage:
                m.add(f"{side} Rivet Row {k + 1}", "Box", (x, (yb + yt) / 2, sz * (hw + 0.4)), (1.2, yt - yb - 18, 0.8),
                      (0.70, 0.71, 0.73), region=BODY, part=f"{side} Side Panel")
            else:
                m.add(f"{side} Side Post {k + 1}", "Box", (x, (yb + yt) / 2, sz * (hw + 0.5)), (3, yt - yb - 16, 1),
                      (0.80, 0.81, 0.83), region=BODY, part=f"{side} Side Panel")
        if slots:  # livestock: rows of dark vent slots between the posts
            for r, y in enumerate((yb + 40, yb + 90, yt - 50)):
                m.add(f"{side} Vent Row {r + 1}", "Box", ((xr + xf) / 2, y, sz * (hw + 0.2)), (L - 60, 7, 0.6),
                      (0.06, 0.06, 0.07), region=BODY, part="Vent Slats")
    m.span("Roof Sheet", "Box", xr + 14, xf - 6, yt - 3, yt, -(hw - 2), hw - 2, color=(0.88, 0.89, 0.90), region=BODY,
           part="Roof")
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
    for k in range(3):
        m.add(f"Rear Clearance Light {k + 1}", "Box", (xr - 0.5, yt - 9, (k - 1) * 10), (1.5, 3, 5), RED, finish=LIGHT,
              region=BODY, part="Clearance Lights")
        m.add(f"Front Clearance Light {k + 1}", "Box", (xf + 0.5, yt - 9, (k - 1) * 10), (1.5, 3, 5), AMBER,
              finish=LIGHT, region=BODY, part="Clearance Lights")
    _markers(m, L=L, hw=hw, y=yb + 4, y_top=yt - 10)


def dry_van(name, *, L=1000, W=156, H=252, td=64, paint=VAN_WHITE, posts=26, vintage=False, reefer=False,
            livestock=False, springs=False):
    """A van: 53 ft dry van, reefer (a refrigeration unit on the front wall and its fuel tank underneath), 1960s
    riveted 40 footer (vintage, leaf springs), or a pot-belly livestock trailer (vent slats, dropped belly)."""
    m = Model(name)
    yb = G + 82
    belly = (-L / 2 + 230, L / 2 - 200, 30) if livestock else None
    _box(m, L=L, W=W, H=H, yb=yb, paint=paint, posts=posts, vintage=vintage, belly=belly, slots=livestock)
    _chassis(m, L=L, W=W, td=td, yb=yb, paint=paint, springs=springs, rear_lights_y=yb + 2, xl=L / 2 - (300 if L > 800 else 240))
    if reefer:
        xf = L / 2
        m.span("Reefer Housing", "Box", xf, xf + 22, G + H - 92, G + H - 6, -60, 60, color=(0.93, 0.93, 0.93),
               region=ENGINE, part="Reefer Unit", edge=4, steps=3)
        m.span("Reefer Grille", "Box", xf + 22, xf + 23, G + H - 80, G + H - 30, -46, 46, color=(0.15, 0.15, 0.16),
               finish=GRILLE, region=ENGINE, part="Reefer Unit")
        m.add("Reefer Badge", "Box", (xf + 23, G + H - 20, 0), (1, 6, 28), (0.15, 0.30, 0.65), region=ENGINE,
              part="Reefer Unit")
        m.add("Reefer Fuel Tank Body", "Round", (xf - 230, G + 52, -40), (22, 56, 22), ALU, region=ENGINE,
              rot=(0, 0, 90), part="Reefer Fuel Tank", smooth=True)
        m.add("Reefer Fuel Tank Strap", "Box", (xf - 230, G + 52, -40), (3, 24, 24), DARK, region=ENGINE,
              part="Reefer Fuel Tank")
        for k, dz in enumerate((8, -8)):   # straps up to the floor crossmembers
            m.add(f"Reefer Fuel Tank Hanger {k + 1}", "Box", (xf - 230, (G + 62 + yb) / 2, -40 + dz), (4, yb - G - 62, 3),
                  DARK, region=ENGINE, part="Reefer Fuel Tank")
    if livestock:
        x0, x1, _ = belly
        m.span("Load Gate Panel", "Box", -L / 2 - 2, -L / 2 + 1, yb + 11, yb + 60, -50, 50, color=(0.65, 0.66, 0.68),
               region=BODY, part="Load Gate")
    return _finish(m)


def flatbed(name, *, L=1000, W=156, td=64, paint=(0.20, 0.22, 0.25), step=False, lowboy=False):
    """Open decks: a flatbed (wooden deck on two main beams, headboard, winches and straps along the side), a step
    deck (a short upper deck over the kingpin, the rest lower), or an RGN lowboy (a gooseneck that comes off the
    front, a low well, the axles under a short rear deck)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yb = G + 82
    if lowboy:
        y_well = G + 28
        x_neck, x_well = xf - 170, xr + 250
        # gooseneck: a raised neck that rides on the fifth wheel and drops to the well
        m.span("Gooseneck Top", "Box", x_neck, xf, yb, yb + 22, -(hw - 18), hw - 18, color=paint, paint=True,
               region=BODY, part="Gooseneck", edge=3, steps=2)
        m.span("Gooseneck Drop", "Box", x_neck - 24, x_neck, y_well + 10, yb + 22, -(hw - 18), hw - 18, color=paint,
               paint=True, region=BODY, part="Gooseneck")
        for sz in (1, -1):
            _hpipe(m, ("Left" if sz > 0 else "Right") + " Gooseneck Ram", x_neck - 6, x_neck + 50, yb + 30, sz * 34, 8,
                   CHROME, "Gooseneck")
        m.span("Well Deck", "Box", x_well, x_neck - 24, y_well, y_well + 10, -hw, hw, color=WOOD, region=BODY,
               part="Deck")
        m.pair("Well Beam", "Box", x_well, x_neck - 24, y_well - 8, y_well + 12, hw - 6, hw, color=paint, paint=True,
               region=BODY, part="Main Beams")
        m.span("Rear Deck", "Box", xr + 4, x_well, yb - 6, yb + 4, -hw, hw, color=WOOD, region=BODY, part="Deck")
        m.pair("Rear Deck Beam", "Box", xr + 4, x_well, yb - 14, yb + 4, hw - 6, hw, color=paint, paint=True,
               region=BODY, part="Main Beams")
        m.span("Well Ramp", "Box", x_well - 4, x_well + 4, y_well, yb, -hw + 10, hw - 10, color=paint, paint=True,
               region=BODY, part="Main Beams")
        for k in range(10):
            x = x_well + 16 + k * (x_neck - 40 - x_well) / 9
            m.pair(f"Stake Pocket {k + 1}", "Box", x - 3, x + 3, y_well, y_well + 8, hw, hw + 2, color=DARK,
                   region=BODY, part="Stake Pockets")
        xa0, xa1 = _chassis(m, L=L, W=W, td=td, yb=yb, paint=paint, xl=x_neck + 60, under=False,
                            rear_lights_y=yb - 2)
        _markers(m, L=L, hw=hw, y=y_well + 4, y_top=yb + 8)
        return _finish(m)
    y_up = yb
    y_lo = G + 66 if step else yb
    x_step = xf - 160 if step else xf
    if step:
        m.span("Upper Deck Boards", "Box", x_step, xf - 2, y_up, y_up + 8, -hw, hw, color=WOOD, region=BODY,
               part="Upper Deck")
        m.span("Step Riser", "Box", x_step - 4, x_step + 2, y_lo, y_up + 8, -hw, hw, color=paint, paint=True,
               region=BODY, part="Upper Deck")
        m.span("Lower Deck Boards", "Box", xr + 2, x_step - 4, y_lo, y_lo + 8, -hw, hw, color=WOOD, region=BODY,
               part="Lower Deck")
        m.pair("Upper Beam", "Box", x_step, xf, y_up - 16, y_up, 26, 32, color=paint, paint=True, region=BODY,
               part="Main Beams")
        m.pair("Lower Beam", "Box", xr + 2, x_step, y_lo - 22, y_lo, 26, 32, color=paint, paint=True, region=BODY,
               part="Main Beams")
        m.pair("Ramp", "Box", xr - 40, xr + 2, G + 2, G + 8, 30, 52, color=ALU, region=BODY, part="Ramps",
               rot=(0, 0, 0))
        for p in m.pieces[-2:]:  # loading ramps stand stowed upright at the back
            p["pos"][0] = xr + 10; p["pos"][1] = y_lo + 36; p["size"] = [4, 60, 22]
    else:
        m.span("Deck Boards", "Box", xr + 2, xf - 2, yb, yb + 8, -hw, hw, color=WOOD, region=BODY, part="Deck")
        m.pair("Main Beam", "Box", xr + 2, xf, yb - 30, yb, 24, 30, color=paint, paint=True, region=BODY,
               part="Main Beams")
    m.pair("Side Rail", "Box", xr + 2, x_step - 4 if step else xf - 2, y_lo - 6, y_lo + 8, hw - 3, hw + 1, color=ALU,
           region=BODY, part="Deck", edge=1, steps=1)
    if step:
        m.pair("Upper Side Rail", "Box", x_step, xf - 2, y_up - 6, y_up + 8, hw - 3, hw + 1, color=ALU, region=BODY,
               part="Upper Deck", edge=1, steps=1)
    # headboard (headache rack) at the front, winches along the right side, stake pockets along both
    m.span("Headboard Frame", "Box", xf - 8, xf - 2, y_up + 8, y_up + 90, -(hw - 4), hw - 4, color=ALU, region=BODY,
           part="Headboard", edge=1.5, steps=1)
    for k in range(5):
        z = -(hw - 14) + k * (2 * (hw - 14)) / 4
        m.add(f"Headboard Slat {k + 1}", "Box", (xf - 9, y_up + 49, z), (2, 78, 4), (0.65, 0.66, 0.68), region=BODY,
              part="Headboard")
    n = 12
    for k in range(n):
        x = xr + 30 + k * ((x_step - 30 if step else xf - 60) - xr - 30) / (n - 1)
        y = y_lo if x < x_step else y_up
        m.add(f"Winch {k + 1}", "Round", (x, y - 10, -(hw - 1)), (9, 12, 9), DARK, region=BODY, rot=(0, 0, 90),
              part="Winches", smooth=True)
        m.pair(f"Stake Pocket {k + 1}", "Box", x + 18, x + 24, y - 6, y + 2, hw + 1, hw + 2.5, color=DARK, region=BODY,
               part="Stake Pockets")
    xa0, xa1 = _chassis(m, L=L, W=W, td=td, yb=yb, paint=paint, under=True, rear_lights_y=y_lo - 2)
    _markers(m, L=L, hw=hw, y=y_lo + 1, y_top=y_up + 1)
    return _finish(m)


def tanker(name, *, L=880, W=152, td=64, color=ALU, kind="fuel"):
    """A frameless tank: fuel (an oval aluminum barrel in compartments, manhole covers under a rail, hose tubes
    and valves underneath), dry bulk (a round tank on three cone hoppers, discharge pipe) or end dump (a half-round
    tub on a hoist that tips at the back, a roll tarp and tailgate)."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yb = G + 82
    if kind == "dump":
        ytop = G + 220
        # an open half-round tub: a rounded floor, sides leaning out, a front wall; the top stays open
        m.span("Dump Tub Floor", "Box", xr + 10, xf - 60, yb + 4, yb + 50, -(hw - 18), hw - 18, color=color,
               region=BODY, part="Dump Body", edge=20, steps=5, smooth=True)
        for side, sz in (("Left", 1), ("Right", -1)):
            m.add(f"{side} Dump Side", "Box", ((xr + xf - 50) / 2, (yb + 30 + ytop) / 2, sz * (hw - 10)),
                  (xf - xr - 70, ytop - yb - 30, 4), color, region=BODY, rot=(sz * 12, 0, 0), part="Dump Body",
                  edge=1.5, steps=1)
            m.add(f"{side} Dump Top Rail", "Box", ((xr + xf - 50) / 2, ytop, sz * (hw - 2)), (xf - xr - 70, 6, 6),
                  (0.70, 0.71, 0.73), region=BODY, part="Dump Body", edge=1.5, steps=1)
        m.span("Dump Front", "Box", xf - 64, xf - 56, yb + 4, ytop + 14, -(hw - 6), hw - 6, color=color, region=BODY,
               part="Dump Body", edge=6, steps=3)
        _hpipe(m, "Tarp Roll", xr + 10, xf - 64, ytop + 5, 0, 8, (0.10, 0.12, 0.10), "Tarp")
        m.span("Dump Load", "Box", xr + 30, xf - 80, yb + 40, ytop - 40, -(hw - 24), hw - 24,
               color=(0.42, 0.36, 0.30), region=BODY, part="Dump Body", edge=14, steps=4, smooth=True)
        m.span("Tarp Arm", "Box", xf - 70, xf - 66, yb + 20, ytop + 8, hw - 2, hw + 2, color=DARK, region=BODY,
               part="Tarp")
        m.span("Tailgate Panel", "Box", xr + 4, xr + 12, yb + 10, ytop - 6, -(hw - 10), hw - 10, color=color,
               region=BODY, part="Tailgate", edge=4, steps=2)
        m.pair("Tailgate Hinge", "Box", xr + 2, xr + 14, ytop - 10, ytop - 2, hw - 14, hw - 6, color=DARK, region=BODY,
               part="Tailgate")
        m.add("Hoist Cylinder", "Round", (xf - 40, (yb + ytop) / 2, 0), (18, ytop - yb - 10, 18), CHROME, region=BODY,
              part="Hydraulic Cylinder", smooth=True)
        m.add("Hoist Base", "Box", (xf - 40, yb + 4, 0), (30, 8, 40), DARK, region=BODY, part="Hydraulic Cylinder")
        m.pair("Frame Rail", "Box", xr + 4, xf - 2, yb - 16, yb + 4, 24, 30, color=DARK, region=GEAR,
               part="Main Beams")
        _chassis(m, L=L, W=W, td=td, yb=yb, paint=color, under=True, rear_lights_y=yb - 6)
        _markers(m, L=L, hw=hw, y=yb + 84, y_top=yb + 90, zm=hw - 8)
        return _finish(m)
    yc = G + 150 if kind == "fuel" else G + 168
    rh = 66 if kind == "fuel" else 74
    m.add("Tank Barrel", "Round", (0, yc, 0), (W - 4, L - 40, rh * 2), color, region=BODY, rot=(0, 0, 90),
          part="Tank", smooth=True)
    for k, x in enumerate((xf - 22, xr + 22)):
        m.add(f"Tank Head {k + 1}", "Ball", (x, yc, 0), (24, rh * 2 - 2, W - 6), color, region=BODY, part="Tank",
              smooth=True)
    for k in range(5):  # tank bands
        x = xr + 40 + k * (L - 80) / 4
        m.add(f"Tank Band {k + 1}", "Round", (x, yc, 0), (W - 2, 4, rh * 2 + 2), (0.70, 0.71, 0.73), region=BODY,
              rot=(0, 0, 90), part="Tank", smooth=True)
    hatches = 4 if kind == "fuel" else 3
    for k in range(hatches):
        x = xr + 120 + k * (L - 240) / (hatches - 1)
        m.add(f"Manhole Cover {k + 1}", "Round", (x, yc + rh - 2, 0), (34, 8, 34), (0.62, 0.63, 0.65), region=BODY,
              part="Manhole Covers", smooth=True)
    if kind == "fuel":
        m.pair("Rollover Rail", "Box", xr + 70, xf - 70, yc + rh + 2, yc + rh + 12, 24, 28, color=ALU, region=BODY,
               part="Catwalk")
        m.span("Catwalk Grate", "Box", xr + 70, xf - 70, yc + rh - 1, yc + rh + 2, -18, 18, color=(0.45, 0.46, 0.48),
               region=BODY, part="Catwalk")
        m.add("Ladder", "Box", (xr + 60, yc, hw - 6), (4, rh * 2, 14), ALU, region=BODY, part="Catwalk")
        for sz in (1, -1):
            zt = rh - 14   # tucked under the tank's lower curve
            _hpipe(m, ("Left" if sz > 0 else "Right") + " Hose Tube", xr + 140, xf - 260,
                   yc - (W / 2 - 2) * math.sqrt(1 - (zt / rh) ** 2) - 4, sz * zt, 10, ALU, "Hose Tubes")
        for k in range(4):
            x = xr + 220 + k * 90
            m.add(f"Valve {k + 1}", "Round", (x, G + 74, -(hw - 20)), (10, 12, 10), (0.55, 0.30, 0.10), region=BODY,
                  part="Valves", smooth=True)
        for k, (x, z) in enumerate(((xr + 10.6, 0), (xf - 10.6, 0))):
            m.add(f"Placard {k + 1}", "Box", (x, yc - 20, 0), (1, 18, 18), (0.85, 0.30, 0.10), region=BODY,
                  part="Placards", rot=(45, 0, 0))
        m.pair("Side Placard", "Box", -40, -22, yc - 20, yc - 2, rh - 0.5, rh + 0.5, color=(0.85, 0.30, 0.10), region=BODY,
               part="Placards")
    else:  # dry bulk: three hoppers under the tank, a discharge pipe along the bottom
        for k in range(3):
            x = xr + 230 + k * 200
            m.add(f"Hopper Cone {k + 1}", "Round", (x, G + 96, 0), (70, 40, 70), color, region=BODY, part="Hoppers",
                  smooth=True)
            m.add(f"Hopper Gate {k + 1}", "Box", (x, G + 72, 0), (16, 8, 16), DARK, region=BODY, part="Hopper Gates")
        _hpipe(m, "Discharge Pipe Run", xr + 10, xf - 200, G + 71, -(hw - 30), 10, ALU, "Discharge Pipe")
    # tank saddles carry the coupler plate and the axles
    m.span("Front Saddle", "Box", xf - 140, xf - 10, yb - 4, yc - rh + 8, -(hw - 20), hw - 20, color=DARK, region=GEAR,
           part="Main Beams")
    m.span("Rear Saddle", "Box", xr + 20, xr + 240, G + 74, yc - rh + 8, -(hw - 24), hw - 24, color=DARK, region=GEAR,
           part="Main Beams")
    _chassis(m, L=L, W=W, td=td, yb=yb, paint=color, under=True, rear_lights_y=G + 74)
    _markers(m, L=L, hw=hw, y=yc, y_top=yc + 10, zm=rh)
    return _finish(m)


def hopper(name, *, L=880, W=156, H=240, td=64, color=ALU):
    """A grain hopper: open-top box with sloped sides over two hopper chutes, a roll tarp on top."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yb = G + 82
    yt = G + H
    m.pair("Side Wall", "Box", xr + 20, xf - 20, yb + 40, yt, hw - 3, hw, color=color, region=BODY,
           part="Dump Body")
    for p in m.pieces[-2:]:
        p["part"] = ("Left" if p["name"].startswith("Left") else "Right") + " Side Panel"
    m.span("Front Slope", "Box", xf - 30, xf - 18, yb + 10, yt, -hw, hw, color=color, region=BODY, part="Front Wall")
    m.span("Rear Slope", "Box", xr + 18, xr + 30, yb + 10, yt, -hw, hw, color=color, region=BODY, part="Rear Frame")
    for k, x in enumerate((-110, 110)):
        m.add(f"Hopper Chute {k + 1}", "Box", (x, yb + 6, 0), (170, 70, W - 20), color, region=BODY, part="Hoppers",
              edge=20, steps=4)
        m.add(f"Hopper Gate {k + 1}", "Box", (x, yb - 31, 0), (40, 8, 30), DARK, region=BODY, part="Hopper Gates")
    m.span("Tarp Cover", "Box", xr + 20, xf - 20, yt, yt + 6, -(hw - 2), hw - 2, color=(0.12, 0.20, 0.12), region=BODY,
           part="Tarp", edge=3, steps=2)
    m.span("Tarp Crank", "Box", xf - 30, xf - 22, yb + 40, yt - 20, hw, hw + 4, color=DARK, region=BODY, part="Tarp")
    m.pair("Top Rail", "Box", xr + 20, xf - 20, yt - 6, yt, hw, hw + 1.5, color=CHROME, region=BODY, part="Roof")
    m.pair("Frame Rail", "Box", xf - 220, xf - 2, yb - 10, yb + 6, 24, 30, color=DARK, region=GEAR, part="Main Beams")
    m.pair("Rear Frame Rail", "Box", xr + 4, xr + 260, G + 66, G + 82, 24, 30, color=DARK, region=GEAR,
           part="Main Beams")
    _chassis(m, L=L, W=W, td=td, yb=yb, paint=color, under=True, rear_lights_y=yb + 20)
    _markers(m, L=L, hw=hw, y=yb + 46, y_top=yt - 10)
    return _finish(m)


def car_hauler(name, *, L=980, W=156, td=64, paint=(0.70, 0.12, 0.10)):
    """An open two-level car carrier: a low lower deck, an upper deck on posts, loading ramps at the back."""
    m = Model(name)
    xf, xr = L / 2, -L / 2
    hw = W / 2
    yb = G + 82
    y_lo, y_up = G + 60, G + 200
    m.pair("Lower Rail", "Box", xr + 4, xf - 120, y_lo, y_lo + 12, hw - 18, hw, color=paint, paint=True, region=BODY,
           part="Lower Deck")
    m.pair("Lower Track", "Box", xr + 4, xf - 120, y_lo + 12, y_lo + 14, 30, 52, color=(0.50, 0.51, 0.53), region=BODY,
           part="Lower Deck")
    m.span("Neck Deck", "Box", xf - 130, xf - 4, yb, yb + 10, -hw, hw, color=paint, paint=True, region=BODY,
           part="Lower Deck")
    m.pair("Upper Rail", "Box", xr + 4, xf - 10, y_up, y_up + 12, hw - 18, hw, color=paint, paint=True, region=BODY,
           part="Upper Deck")
    m.pair("Upper Track", "Box", xr + 4, xf - 10, y_up + 12, y_up + 14, 30, 52, color=(0.50, 0.51, 0.53), region=BODY,
           part="Upper Deck")
    for k in range(7):
        x = xr + 20 + k * (L - 60) / 6
        m.pair(f"Deck Post {k + 1}", "Box", x - 4, x + 4, y_lo + 12, y_up, hw - 6, hw, color=paint, paint=True,
               region=BODY, part="Upper Deck")
    m.pair("Load Ramp", "Box", xr - 70, xr + 4, G + 2, G + 8, 30, 52, color=ALU, region=BODY, part="Ramps")
    for p in m.pieces[-2:]:  # stowed upright at the back
        p["pos"][0] = xr - 2; p["pos"][1] = y_lo + 40; p["size"] = [3, 70, 22]
    m.add("Headrack", "Box", (xf - 6, (y_lo + y_up) / 2 + 10, 0), (4, y_up - y_lo, W - 20), paint, paint=True,
          region=BODY, part="Headboard")
    _chassis(m, L=L, W=W, td=td, yb=yb, paint=paint, under=True, rear_lights_y=y_lo + 4)
    _markers(m, L=L, hw=hw, y=y_lo + 6, y_top=yb + 4)
    return _finish(m)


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


# The line-up (agreed with the parts-range thread Dec 13 2026): stem, name, builder, look. Names are the real
# models; the shapes are our own simplified builds. Append only: ids follow this order from 900.
SPECS = [
    ("wabash_dry_van", "2005 Wabash 53 ft Dry Van", dry_van, dict()),
    ("utility_reefer", "2008 Utility 3000R Reefer", dry_van, dict(reefer=True, paint=(0.95, 0.95, 0.95), posts=18)),
    ("fontaine_flatbed", "2006 Fontaine 48 ft Flatbed", flatbed, dict(L=940)),
    ("transcraft_step_deck", "2004 Transcraft 48 ft Step Deck", flatbed, dict(L=940, step=True,
                                                                             paint=(0.12, 0.13, 0.15))),
    ("trail_king_lowboy", "2007 Trail King RGN Lowboy", flatbed, dict(L=960, lowboy=True, paint=(0.85, 0.55, 0.10))),
    ("heil_fuel_tanker", "2003 Heil 9,000 Gallon Fuel Tanker", tanker, dict(kind="fuel")),
    ("cottrell_car_hauler", "2005 Cottrell Car Hauler", car_hauler, dict()),
    ("wilson_livestock", "2002 Wilson Pace Setter Livestock", dry_van, dict(livestock=True, paint=ALU, L=980)),
    ("mac_end_dump", "2009 MAC End Dump", tanker, dict(kind="dump", L=720, color=(0.78, 0.79, 0.81))),
    ("fruehauf_40ft_van", "1965 Fruehauf 40 ft Van", dry_van, dict(L=780, H=232, vintage=True, springs=True,
                                                                   posts=22, paint=(0.80, 0.81, 0.83))),
    ("timpte_hopper", "2001 Timpte Super Hopper", hopper, dict()),
    ("dry_bulk_tanker", "2006 Dry Bulk Pneumatic Tanker", tanker, dict(kind="bulk", L=840, color=(0.88, 0.88, 0.86))),
    ("pup_trailer", "2004 28 ft Pup Trailer", dry_van, dict(L=540, posts=14)),
]


def _maker(fn, name, kw):
    return lambda: fn(name, **kw)


TRAILERS = [(stem, _maker(fn, name, kw)) for stem, name, fn, kw in SPECS]


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for stem, fn in TRAILERS:
        if len(sys.argv) > 2 and stem not in sys.argv[2:]:
            continue
        m = fn()
        save_kind(m, os.path.join(out, stem + ".json"), "semi_trailer")
        print(f"{stem}: {len(m.pieces)} pieces, stock parts / bolts, aftermarket parts / bolts: {tally(m)}")
