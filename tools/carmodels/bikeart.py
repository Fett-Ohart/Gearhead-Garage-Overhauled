"""Painted picture art for the shipped bikes, so they reach the Enhanced cars' look (Fett: every new vehicle at least
as good as the Enhanced cars). Uses the Model Creator's pictures on pieces (dress.wear / art.py, the same helpers the
new cars use):

- the make's wordmark on badge pieces on both sides of the tank (and of a sport bike's side fairings, a scooter's
  body), each badge its own thin piece on the part it sits on, so paint regions stay paintable
- headlamp lenses: a round reflector with a bulb; tail lamps: red lens with reflector cells
- the license plate with lettering; MX license plates with a race number
- the speedometer: a dial face with numbers and a needle
- a small round make emblem on the engine's side cover (primary / clutch / stator / CVT cover)
Bikes are built +x forward and are not turned by MAKE CAR. Run by ship_bikes.py after bikestyle.style()."""
import zlib

from PIL import Image

import art
from art import Pic, FONT_BOLD, FONT_COND, FONT_SERIF, CHROME_HI, CHROME_MID
from dress import picture, wear, UV_FIT, UV_FRONT, UV_SIDE
from parts import piece_box, LIGHT

# make: (field color, letter color, edge color, font, text)
MAKES = {
    "Harley-Davidson": ((18, 18, 20), (236, 122, 30), CHROME_HI, FONT_COND, "HARLEY\nDAVIDSON"),
    "Honda": ((236, 236, 232), (196, 22, 30), (196, 22, 30), FONT_BOLD, "HONDA"),
    "Kawasaki": ((24, 24, 26), (64, 186, 52), (64, 186, 52), FONT_BOLD, "KAWASAKI"),
    "Yamaha": ((236, 236, 232), (30, 30, 34), (196, 22, 30), FONT_BOLD, "YAMAHA"),
    "Suzuki": ((236, 236, 232), (28, 64, 160), (196, 22, 30), FONT_BOLD, "SUZUKI"),
    "Triumph": ((20, 20, 22), CHROME_HI, CHROME_MID, FONT_SERIF, "Triumph"),
    "Norton": ((20, 20, 22), (236, 236, 232), (196, 22, 30), FONT_SERIF, "Norton"),
    "BMW": ((28, 60, 140), (240, 240, 240), CHROME_HI, FONT_BOLD, "BMW"),
    "Ducati": ((196, 22, 30), (240, 240, 240), CHROME_HI, FONT_BOLD, "DUCATI"),
    "Ural": ((24, 30, 40), (220, 186, 70), (220, 186, 70), FONT_BOLD, "URAL"),
    "Vespa": ((236, 236, 232), (40, 60, 120), CHROME_HI, FONT_SERIF, "Vespa"),
    "Vincent": ((20, 20, 22), (220, 186, 70), (220, 186, 70), FONT_SERIF, "Vincent"),
    "Indian": ((150, 24, 28), (240, 232, 200), (220, 186, 70), FONT_SERIF, "Indian"),
    "Brough": ((24, 24, 26), (236, 236, 232), CHROME_HI, FONT_SERIF, "BROUGH\nSUPERIOR"),
    "Custom": ((18, 18, 20), CHROME_HI, (220, 186, 70), FONT_SERIF, "Custom"),
}


def make_of(name):
    for k in MAKES:
        if k in name:
            return k
    return "Custom"


def seed(*a):
    return zlib.crc32("|".join(map(str, a)).encode())


def wordmark(make, w, h):
    field, ink, edge, fnt, text = MAKES[make]
    p = Pic(w, h, (60, 62, 68), seed("badge", make, w, h))
    p.chrome_box(0, 0, w, h, r=min(w, h) * 0.35)
    p.box(h * 0.12, h * 0.12, w - h * 0.12, h * 0.88, field, r=min(w, h) * 0.3, outline=edge, width=max(0.8, h * 0.05))
    lines = text.split("\n")
    n = max(len(t) for t in lines)
    size = h * 0.6 / len(lines)
    room = (w - h * 0.5) * art.SS
    while size > 4 and max(art.font(p.S(size), fnt).getlength(t) for t in lines) > room:
        size *= 0.94  # measured: wide letters (KAWASAKI) must still fit
    for k, t in enumerate(lines):
        y = h / 2 + (k - (len(lines) - 1) / 2) * size * 1.05
        p.text((w / 2 + 0.8, y + 0.8), t, size, (0, 0, 0), fnt)
        p.text((w / 2, y), t, size, ink, fnt)
    return p.done(soft=0.4, wear=0.02, grain=2)


def roundel(make, w=64):
    field, ink, edge, fnt, text = MAKES[make]
    p = Pic(w, w, (60, 62, 68), seed("roundel", make))
    p.circle(w / 2, w / 2, w / 2 - 0.5, CHROME_MID)
    p.circle(w / 2, w / 2, w * 0.42, field, outline=edge, width=w * 0.04)
    s = text if len(text) <= 3 else text[0]
    p.text((w / 2, w / 2), s, w * (0.5 if len(s) == 1 else 0.3), ink, fnt)
    return p.done(soft=0.4, wear=0.0, grain=2)


def headlens(w=96):
    p = Pic(w, w, (40, 42, 48), seed("bikehead", w))
    m = Image.new("L", p.im.size, 0)
    from PIL import ImageDraw
    ImageDraw.Draw(m).ellipse([p.S(1), p.S(1), p.S(w - 1), p.S(w - 1)], fill=255)
    p.paste_mask(art.radial_chrome(p.im.size, p.S(w / 2), p.S(w / 2), p.S(w / 2)), m)
    p.circle(w / 2, w / 2, w * 0.2, (240, 242, 250), outline=(120, 124, 136), width=w * 0.03)
    p.circle(w * 0.44, w * 0.42, w * 0.07, (255, 255, 255))
    for k in range(1, 4):  # lens rings
        p.circle(w / 2, w / 2, w * (0.22 + k * 0.08), None, (255, 255, 255), 0.5)
    return p.done(soft=0.5, wear=0.02)


def gauge(w=96):
    p = Pic(w, w, (20, 20, 22), seed("gauge", w))
    c = w / 2
    p.circle(c, c, w / 2 - 0.5, CHROME_MID)
    p.circle(c, c, w * 0.44, (16, 16, 18))
    import math
    for k in range(13):
        a = math.radians(225 - k * 22.5)
        r0, r1 = w * (0.34 if k % 2 else 0.30), w * 0.40
        p.line([(c + r0 * math.cos(a), c - r0 * math.sin(a)), (c + r1 * math.cos(a), c - r1 * math.sin(a))], (236, 236, 230), w * 0.015)
        if k % 2 == 0:
            rt = w * 0.23
            p.text((c + rt * math.cos(a), c - rt * math.sin(a)), str(k * 10), w * 0.08, (236, 236, 230))
    a = math.radians(160)
    p.line([(c, c), (c + w * 0.36 * math.cos(a), c - w * 0.36 * math.sin(a))], (236, 60, 30), w * 0.025)
    p.circle(c, c, w * 0.04, (60, 60, 64))
    p.text((c, c + w * 0.2), "MPH", w * 0.07, (200, 200, 196))
    return p.done(soft=0.45, wear=0.0, grain=2)


def number_plate(num, w=96, h=80):
    p = Pic(w, h, (240, 240, 236), seed("mxnum", num))
    p.box(0, 0, w, h, (240, 240, 236), r=min(w, h) * 0.3)
    p.text((w / 2, h / 2 + 2), num, h * 0.7, (16, 16, 18), FONT_COND)
    return p.done(soft=0.4, wear=0.05)


def plate_text(m):
    return "%dMC%02d" % (seed(m.name) % 9 + 1, seed(m.name, 2) % 100)


def _badge_piece(name, part, pos, size, rot=(0, 0, 0)):
    return {"name": name, "shape": "Box", "region": 2, "pos": [round(v, 2) for v in pos], "rot": list(rot),
            "size": [round(v, 2) for v in size], "color": [1, 1, 1], "paint": False, "finish": 0, "special": 0,
            "part": part, "smooth": False, "edge": 0.3}


def _side_badges(m, host, make, length=0.36, height=0.32, up=0.12):
    lo, hi = piece_box(host)
    L, H = (hi[0] - lo[0]) * length, (hi[1] - lo[1]) * height
    if L < 3 or H < 1.2:
        return []
    cx, cy = (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2 + (hi[1] - lo[1]) * up
    part = host.get("part") or host["name"]
    W = max(64, min(256, int(L * 8 / 8) * 8))
    Hp = max(24, min(96, int(W * H / L / 8) * 8))
    name = picture(m, f"badge {make} {W}x{Hp}", wordmark(make, W, Hp))
    out = []
    sides = (("Left", hi[2] - 0.1), ("Right", lo[2] + 0.1))  # flat badge just proud of the curved side
    for side in ("Left", "Right"):  # a one-sided host (a scooter's Left Side Cowl) gets one badge, on its outer face
        if host["name"].startswith(side + " "):
            sides = [s for s in sides if s[0] == side]
    others = [q for q in m.pieces if q is not host and q.get("name") != host["name"]]
    for side, z in sides:
        for q in others:  # a piece in front of the badge spot (a side cover over the fairing): sit just proud of it
            qlo, qhi = piece_box(q)
            if qlo[0] < cx + L / 2 and qhi[0] > cx - L / 2 and qlo[1] < cy + H / 2 and qhi[1] > cy - H / 2:
                if side == "Left" and z - 3 < qhi[2] < z + 3 and qhi[2] > z - 0.4:
                    z = qhi[2] + 0.1
                elif side == "Right" and z - 3 < qlo[2] < z + 3 and qlo[2] < z + 0.4:
                    z = qlo[2] - 0.1
        bare = host["name"].split(" ", 1)[1] if host["name"].split(" ", 1)[0] in ("Left", "Right") else host["name"]
        b = _badge_piece(f"{side} {bare} Badge", part, (cx, cy, z), (L, H, 0.5))
        if host.get("node") == "$0Body" and not host.get("part"):   # a fixed body (parts.FRAME): the badge stays with it
            b["part"] = None
            b["node"] = host["node"]
        wear(b, name, UV_SIDE)
        out.append(b)
    return out


def dress_bike(m):
    make = make_of(m.name)
    names = {p["name"] for p in m.pieces}
    new = []
    # 1. wordmarks on the tank (or the scooter's biggest painted side piece) and on side fairings
    tanks = [p for p in m.pieces if p["name"] == "Fuel Tank" and p.get("paint")]
    hosts = tanks or sorted((p for p in m.pieces if p.get("paint") and p["shape"] in ("Box", "Shell", "Ball")),
                            key=lambda p: -(p["size"][0] * p["size"][1]))[:1]
    if not tanks and hosts and hosts[0]["name"].split(" ", 1)[0] in ("Left", "Right"):
        twin = hosts[0]["name"].replace("Left ", "\0").replace("Right ", "Left ").replace("\0", "Right ")
        hosts += [p for p in m.pieces if p["name"] == twin]
    for h in hosts:
        new += _side_badges(m, h, make)
    for p in m.pieces:
        if p["name"] in ("Left Side Fairing",) and p.get("paint"):
            lo, hi = piece_box(p)
            if hi[0] - lo[0] > 12:
                q = dict(p, name="Side Fairing")
                for b in _side_badges(m, q, make, 0.5, 0.22, -0.05):
                    if b["name"].startswith("Left"):
                        b["name"] = "Left Fairing Badge"
                        b["part"] = p.get("part") or p["name"]
                        new.append(b)
        if p["name"] == "Right Side Fairing" and p.get("paint"):
            lo, hi = piece_box(p)
            if hi[0] - lo[0] > 12:
                for b in _side_badges(m, dict(p, name="Side Fairing"), make, 0.5, 0.22, -0.05):
                    if b["name"].startswith("Right"):
                        b["name"] = "Right Fairing Badge"
                        b["part"] = p.get("part") or p["name"]
                        new.append(b)
    # 2. lamps
    head = picture(m, "bike headlamp", headlens())
    for p in m.pieces:
        n = p["name"]
        if p.get("finish") == LIGHT and ("Headlight" in n or "Headlamp" in n or n.endswith(" Lamp Lens")) and "Bucket" not in n and "Tail" not in n:
            lo, hi = piece_box(p)
            w, h = hi[2] - lo[2], hi[1] - lo[1]
            if w > h * 1.6 or h > w * 1.6:
                W, H = 128, max(32, int(128 * h / max(w, 1) / 8) * 8)
                wear(p, picture(m, f"bike headlamp {W}x{H}", art.headlamp(W, H, "composite")), UV_FRONT)
            else:
                wear(p, head, UV_FRONT)
        elif p.get("finish") == LIGHT and ("Tail" in n and ("Lens" in n or "Lamp" in n or n == "Tail Light")):
            lo, hi = piece_box(p)
            w, h = max(hi[2] - lo[2], 1), max(hi[1] - lo[1], 1)
            W, H = (96, max(32, int(96 * h / w / 8) * 8)) if w >= h else (max(32, int(96 * w / h / 8) * 8), 96)
            wear(p, picture(m, f"bike tail {W}x{H}", art.taillamp(W, H, "tall" if h > w * 1.2 else "wide")), UV_FRONT)
            p["color"] = [1.0, 0.92, 0.92]
    # 3. plates
    for p in m.pieces:
        n = p["name"]
        if n == "License Plate":
            wear(p, picture(m, "plate", art.plate(plate_text(m), band=make.upper()[:12])), UV_FRONT)
        elif n == "Front License Plate":
            wear(p, picture(m, "mx number", number_plate(str(seed(m.name) % 89 + 10))), UV_FRONT)
        elif n in ("Left License Plate", "Right License Plate"):
            wear(p, picture(m, "mx number", number_plate(str(seed(m.name) % 89 + 10))), UV_SIDE)
        elif n == "Speedometer":
            wear(p, picture(m, "gauge", gauge()), UV_FIT)
    # 4. a round emblem on the engine's left or right side cover
    for cover in ("Primary Cover", "Stator Cover", "Clutch Cover", "CVT Cover", "Left Engine Cover", "Timing Cover"):
        if cover in names:
            p = next(q for q in m.pieces if q["name"] == cover)
            lo, hi = piece_box(p)
            d = min(hi[0] - lo[0], hi[1] - lo[1]) * 0.42
            if d < 2:
                continue
            left = (lo[2] + hi[2]) / 2 > 0
            z = hi[2] + 0.2 if left else lo[2] - 0.2
            b = {"name": "Engine Badge", "shape": "Round", "region": p["region"], "rot": [90, 0, 0],
                 "pos": [round((lo[0] + hi[0]) / 2, 2), round((lo[1] + hi[1]) / 2, 2), round(z, 2)],
                 "size": [round(d, 2), 0.5, round(d, 2)], "color": [1, 1, 1], "paint": False, "finish": 0,
                 "special": 0, "part": p.get("part") or p["name"], "smooth": True}
            wear(b, picture(m, f"roundel {make}", roundel(make)), UV_SIDE)
            new.append(b)
            break
    taken = {p["name"] for p in m.pieces}
    for b in new:
        if b["name"] not in taken:
            m.pieces.append(b)
            taken.add(b["name"])
    return m
