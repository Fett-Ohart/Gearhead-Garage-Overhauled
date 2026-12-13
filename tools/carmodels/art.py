"""Picture art for the code-made cars, drawn in the official cars' style (their Enhanced textures: bright cool chrome
against near-black, saturated red / amber lenses, soft hand-painted edges from the upscale, a little wear).
Each function returns a PIL RGB image; dress.py puts them on pieces as Model Creator piece pictures (embedded PNG).

- grille(make, w, h, badge): the make's grille look (Ford mesh, Chevy bar, Dodge crosshair, Toyota / Honda bars,
  Jeep / Hummer slots...), with the make's emblem in the middle when the car has no badge piece of its own
- emblem(make): round / oval badges (Ford oval, bowtie, Toyota ovals, Honda H, Dodge shield, Jeep lettering...)
- headlamp(w, h, kind), taillamp(w, h, kind): reflector bowls, lens ribs, amber / reverse sections
- plate(text), script(text): licence plates and model name plates with lettering
- wheel(style, hub_frac): the whole wheel face: tyre side wall with raised lettering, rim lip, hubcap or alloy
- chrome(w, h), handle(): chrome trim with its highlight, a door handle with its keyhole
All drawing is supersampled and softened; the seed comes from the text so every car is the same each run.
"""
import io
import math
import random
import zlib

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

SS = 3  # supersampling
FONT_BOLD = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "DejaVuSans-Bold.ttf"]
FONT_COND = ["/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf", "DejaVuSans-Bold.ttf"]
FONT_SERIF = ["/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf", "DejaVuSerif-Bold.ttf"]

CHROME_HI = (250, 252, 255)
CHROME_MID = (176, 182, 194)
CHROME_LO = (62, 66, 76)
BLACK = (8, 8, 10)
MESH = (26, 27, 30)


def font(size, kind=FONT_BOLD):
    for f in kind:
        try:
            return ImageFont.truetype(f, int(size))
        except OSError:
            continue
    return ImageFont.load_default()


def seed_of(*parts):
    return zlib.crc32("|".join(str(p) for p in parts).encode()) & 0xFFFFFFFF


# ---------------- canvas helpers ----------------

class Pic:
    """A supersampled RGB canvas; .done() gives the softened, worn picture at its real size."""

    def __init__(self, w, h, bg=BLACK, seed=0):
        self.w, self.h = int(w), int(h)
        self.im = Image.new("RGB", (self.w * SS, self.h * SS), bg)
        self.d = ImageDraw.Draw(self.im)
        self.rng = random.Random(seed)

    def S(self, v):
        return v * SS

    def box(self, x0, y0, x1, y1, fill, r=0, outline=None, width=0):
        self.d.rounded_rectangle([self.S(x0), self.S(y0), self.S(x1), self.S(y1)], radius=self.S(r), fill=fill,
                                 outline=outline, width=int(self.S(width)))

    def ellipse(self, x0, y0, x1, y1, fill, outline=None, width=0):
        self.d.ellipse([self.S(x0), self.S(y0), self.S(x1), self.S(y1)], fill=fill, outline=outline, width=int(self.S(width)))

    def circle(self, cx, cy, r, fill, outline=None, width=0):
        self.ellipse(cx - r, cy - r, cx + r, cy + r, fill, outline, width)

    def poly(self, pts, fill, outline=None, width=0):
        self.d.polygon([(self.S(x), self.S(y)) for x, y in pts], fill=fill, outline=outline, width=int(self.S(width)))

    def line(self, pts, fill, width):
        self.d.line([(self.S(x), self.S(y)) for x, y in pts], fill=fill, width=max(1, int(self.S(width))), joint="curve")

    def text(self, xy, s, size, fill, kind=FONT_BOLD, anchor="mm", stroke=0, stroke_fill=None):
        self.d.text((self.S(xy[0]), self.S(xy[1])), s, font=font(self.S(size), kind), fill=fill, anchor=anchor,
                    stroke_width=int(self.S(stroke)), stroke_fill=stroke_fill)

    def chrome_box(self, x0, y0, x1, y1, r=0, horizontal=True):
        """Chrome: bright sky band above a dark horizon, lighter ground below (vertical sheen across the bar)."""
        mask = Image.new("L", self.im.size, 0)
        ImageDraw.Draw(mask).rounded_rectangle([self.S(x0), self.S(y0), self.S(x1), self.S(y1)], radius=self.S(r), fill=255)
        self.im.paste(chrome_gradient(self.im.size, (self.S(x0), self.S(y0), self.S(x1), self.S(y1)), horizontal), (0, 0), mask)

    def paste_mask(self, img, mask):
        self.im.paste(img, (0, 0), mask)

    def done(self, soft=0.6, wear=0.04, grain=3.0):
        im = self.im.resize((self.w, self.h), Image.LANCZOS)
        if soft > 0:
            im = im.filter(ImageFilter.GaussianBlur(soft))
            im = im.filter(ImageFilter.UnsharpMask(radius=1.6, percent=60, threshold=2))
        a = np.asarray(im).astype(np.float32)
        rng = np.random.default_rng(self.rng.randrange(1 << 30))
        a += rng.normal(0, grain, a.shape[:2])[..., None]
        if wear > 0:  # a few soft dull smudges (road film), strongest low down
            yy, xx = np.mgrid[0:self.h, 0:self.w]
            film = np.zeros((self.h, self.w), np.float32)
            for _ in range(6):
                cx, cy = rng.uniform(0, self.w), rng.uniform(self.h * 0.3, self.h)
                rr = rng.uniform(0.15, 0.4) * max(self.w, self.h)
                film += np.exp(-(((xx - cx) ** 2 + (yy - cy) ** 2) / (rr * rr)))
            film = np.clip(film / max(film.max(), 1e-6), 0, 1) * wear
            a = a * (1 - film[..., None]) + np.array([92, 84, 70], np.float32) * film[..., None]
        return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))


def chrome_gradient(size, rect, horizontal=True):
    """An RGB image the size of the canvas with a chrome sheen over rect (the bar's own height)."""
    W, H = size
    x0, y0, x1, y1 = rect
    t = np.linspace(0, 1, H, dtype=np.float32)
    if horizontal:
        t = np.clip((np.arange(H, dtype=np.float32) - y0) / max(1.0, y1 - y0), 0, 1)
    else:
        t = np.clip((np.arange(W, dtype=np.float32) - x0) / max(1.0, x1 - x0), 0, 1)
    # stops: top sky (light blue-white), highlight, horizon (dark), ground (mid), bottom edge (dark)
    stops = [(0.0, (190, 200, 216)), (0.22, (252, 253, 255)), (0.42, (214, 220, 230)), (0.52, (70, 74, 84)),
             (0.66, (128, 132, 140)), (0.88, (196, 200, 208)), (1.0, (96, 100, 108))]
    cols = np.zeros((len(t), 3), np.float32)
    for k in range(3):
        cols[:, k] = np.interp(t, [s[0] for s in stops], [s[1][k] for s in stops])
    if horizontal:
        arr = np.repeat(cols[:, None, :], W, axis=1)
    else:
        arr = np.repeat(cols[None, :, :], H, axis=0)
    return Image.fromarray(arr.astype(np.uint8))


def radial_chrome(size, cx, cy, r, phase=0.0):
    """Polished metal on a disc: a sky reflection on the upper half, a dark band, light ground (angle based)."""
    W, H = size
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    ang = np.arctan2(yy - cy, xx - cx) + phase
    rad = np.hypot(xx - cx, yy - cy) / max(r, 1)
    v = 0.62 + 0.30 * np.cos(ang + 2.2) + 0.12 * np.cos(3 * ang) - 0.10 * rad
    v = np.clip(v, 0.15, 1.0)
    arr = np.stack([v * 236 + 8, v * 240 + 8, v * 248 + 6], -1)
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))


def to_png(img):
    b = io.BytesIO()
    img.save(b, "PNG", optimize=True)
    return b.getvalue()


# ---------------- emblems ----------------

MAKE_COLORS = {"Ford": (24, 52, 140), "Subaru": (20, 50, 140), "Kia": (170, 20, 30), "Hyundai": (30, 50, 110),
               "Pontiac": (190, 20, 25)}


KEY = (1, 254, 3)  # a colour no badge uses: where it is left, the badge isn't (emblem_mask)


def emblem(make, w=128, h=None, seed=0, keyed=False):
    """The make's badge filling the picture (round / oval pieces show it whole; the corners are chrome-dark).
    keyed: return (picture, mask) for laying the badge on another picture."""
    h = h or w
    p = Pic(w, h, KEY if keyed else (40, 42, 48), seed or seed_of("emblem", make))
    if keyed:
        _orig_box = p.box

        def box_no_bg(x0, y0, x1, y1, fill, *a, **k):
            if fill in ((40, 42, 48), (60, 62, 68), (30, 32, 36)) and x0 <= 0 and y0 <= 0 and x1 >= w and y1 >= h:
                return  # the plate behind a shaped badge
            _orig_box(x0, y0, x1, y1, fill, *a, **k)
        p.box = box_no_bg
    cx, cy = w / 2, h / 2
    rx, ry = w / 2 - 1, h / 2 - 1
    if make == "Ford":
        p.ellipse(1, 1, w - 1, h - 1, CHROME_MID)
        p.ellipse(w * 0.05, h * 0.07, w * 0.95, h * 0.93, MAKE_COLORS["Ford"], outline=CHROME_HI, width=max(1, w * 0.02))
        p.text((cx, cy + h * 0.02), "Ford", h * 0.55, (245, 246, 250), FONT_SERIF)
    elif make == "Chevrolet":
        p.box(0, 0, w, h, (60, 62, 68))
        bw = [(0.0, 0.36), (0.32, 0.36), (0.32, 0.16), (0.68, 0.16), (0.68, 0.36), (1.0, 0.36),
              (0.94, 0.64), (0.68, 0.64), (0.68, 0.84), (0.32, 0.84), (0.32, 0.64), (0.06, 0.64)]
        pts = [(x * (w - 4) + 2, y * (h - 4) + 2) for x, y in bw]
        p.poly(pts, CHROME_HI)
        inner = [(cx + (x - cx) * 0.86, cy + (y - cy) * 0.78) for x, y in pts]
        p.poly(inner, (214, 168, 52))
        p.line([(inner[0][0], cy - h * 0.05), (inner[5][0], cy - h * 0.05)], (246, 210, 110), h * 0.04)
    elif make in ("Toyota", "Scion", "Lexus"):
        p.ellipse(1, 1, w - 1, h - 1, CHROME_MID)
        p.ellipse(w * 0.06, h * 0.08, w * 0.94, h * 0.92, (36, 38, 44))
        lw = max(1.5, w * 0.06)
        p.ellipse(w * 0.14, h * 0.18, w * 0.86, h * 0.82, None, CHROME_HI, lw)
        p.ellipse(w * 0.36, h * 0.18, w * 0.64, h * 0.62, None, CHROME_HI, lw)
        p.ellipse(w * 0.22, h * 0.3, w * 0.78, h * 0.52, None, CHROME_HI, lw)
        if make == "Scion":
            p.box(0, 0, w, h, (40, 42, 48))
            p.poly([(cx, 2), (w - 4, h * 0.25), (w - 6, h * 0.7), (cx, h - 2), (6, h * 0.7), (4, h * 0.25)], CHROME_HI)
            p.text((cx, cy), "S", h * 0.6, (30, 32, 38))
    elif make == "Honda":
        p.box(2, 2, w - 2, h - 2, CHROME_MID, r=min(w, h) * 0.2)
        p.box(w * 0.08, h * 0.08, w * 0.92, h * 0.92, (36, 38, 44), r=min(w, h) * 0.16)
        p.text((cx, cy), "H", h * 0.72, CHROME_HI, FONT_BOLD)
    elif make == "Dodge":
        p.box(0, 0, w, h, (40, 42, 48))
        p.poly([(w * 0.1, h * 0.08), (w * 0.9, h * 0.08), (w * 0.86, h * 0.6), (cx, h * 0.95), (w * 0.14, h * 0.6)], CHROME_HI)
        p.poly([(w * 0.18, h * 0.16), (w * 0.82, h * 0.16), (w * 0.78, h * 0.56), (cx, h * 0.85), (w * 0.22, h * 0.56)],
               (150, 22, 26))
        p.text((cx, h * 0.42), "RAM", h * 0.24, CHROME_HI)
    elif make in ("Jeep", "Hummer", "Plymouth", "MINI"):
        p.box(0, 0, w, h, (30, 32, 36), r=min(w, h) * 0.15)
        name = {"Jeep": "Jeep", "Hummer": "HUMMER", "Plymouth": "PLYMOUTH", "MINI": "MINI"}[make]
        p.text((cx, cy), name, min(h * 0.62, w * 1.5 / max(3, len(name))), CHROME_HI)
    elif make == "Nissan":
        p.circle(cx, cy, min(rx, ry), None, CHROME_HI, min(w, h) * 0.08)
        p.box(2, cy - h * 0.16, w - 2, cy + h * 0.16, CHROME_HI)
        p.text((cx, cy), "NISSAN", h * 0.2, (40, 42, 48))
    elif make == "Chrysler":
        p.box(0, 0, w, h, (40, 42, 48))
        p.poly([(0, cy - h * 0.1), (cx, cy - h * 0.3), (w, cy - h * 0.1), (cx, cy + h * 0.2)], CHROME_HI)
        p.ellipse(cx - w * 0.14, cy - h * 0.22, cx + w * 0.14, cy + h * 0.14, (40, 50, 110), CHROME_HI, 1)
    elif make == "Pontiac":
        p.box(0, 0, w, h, (40, 42, 48))
        p.poly([(cx, h * 0.04), (w * 0.84, h * 0.96), (cx, h * 0.74), (w * 0.16, h * 0.96)], CHROME_HI)
        p.poly([(cx, h * 0.16), (w * 0.74, h * 0.86), (cx, h * 0.68), (w * 0.26, h * 0.86)], MAKE_COLORS["Pontiac"])
    elif make == "Subaru":
        p.ellipse(1, 1, w - 1, h - 1, CHROME_MID)
        p.ellipse(w * 0.05, h * 0.07, w * 0.95, h * 0.93, MAKE_COLORS["Subaru"])
        for k, (x, y, r) in enumerate([(0.3, 0.42, 0.11), (0.52, 0.6, 0.06), (0.62, 0.42, 0.06), (0.7, 0.62, 0.06),
                                        (0.8, 0.46, 0.06), (0.44, 0.34, 0.05)]):
            p.circle(x * w, y * h, r * h, CHROME_HI)
    elif make in ("Kia", "Hyundai", "Mazda", "Mazda3", "Volkswagen"):
        p.ellipse(1, 1, w - 1, h - 1, CHROME_MID)
        p.ellipse(w * 0.06, h * 0.08, w * 0.94, h * 0.92, MAKE_COLORS.get(make, (36, 38, 44)))
        txt = {"Kia": "KIA", "Hyundai": "H", "Mazda": "M", "Mazda3": "M", "Volkswagen": "VW"}[make]
        p.text((cx, cy), txt, h * (0.5 if len(txt) > 1 else 0.66), CHROME_HI, FONT_SERIF if txt == "H" else FONT_BOLD)
    else:
        p.ellipse(1, 1, w - 1, h - 1, CHROME_HI)
        p.text((cx, cy), make[:2].upper(), h * 0.5, (40, 42, 48))
    if keyed:
        a = np.asarray(p.im).astype(np.int16)
        key = np.abs(a - np.array(KEY)).sum(-1) < 40
        mask = Image.fromarray(np.where(key, 0, 255).astype(np.uint8))
        return p.im, mask
    return p.done(soft=0.4, wear=0.0, grain=2.0)


# ---------------- grilles ----------------

def grille(make, w, h, badge=True, seed=0, surround=True):
    """The make's grille. badge: put the emblem in the middle (the car has no badge piece there). surround: the
    chrome rim drawn round it (False: the car has a 3D surround, depth.py)."""
    p = Pic(w, h, MESH, seed or seed_of("grille", make, w, h))
    rim = max(1.5, min(w, h) * 0.06)
    if make in ("Ford", "Mercury", "Lincoln"):
        # fine egg-crate mesh, chrome surround
        cell = max(4.0, h / 5.5)
        y = rim
        row = 0
        while y < h - rim:
            x = rim + (cell / 2 if row % 2 else 0)
            while x < w - rim:
                p.box(x + 0.8, y + 0.8, x + cell - 0.8, y + cell * 0.7 - 0.8, (4, 4, 6), r=1)
                p.line([(x + 1, y + 0.6), (x + cell - 1, y + 0.6)], (110, 114, 124), 0.5)
                x += cell
            y += cell * 0.7
            row += 1
    elif make == "Chevrolet":
        # two openings of horizontal slats split by a wide body-colour-ish bar carrying the bowtie
        n = max(3, int(h / 6))
        for k in range(n):
            y0 = rim + (h - 2 * rim) * k / n
            p.box(rim, y0 + 1, w - rim, y0 + (h - 2 * rim) / n - 1, (6, 6, 8))
            p.line([(rim, y0 + 0.8), (w - rim, y0 + 0.8)], (90, 94, 104), 0.6)
        p.chrome_box(0, h * 0.40, w, h * 0.62)
    elif make in ("Dodge", "Ram", "Plymouth"):
        # crosshair: four openings of fine mesh behind a thick chrome cross
        cell = max(3.5, h / 7)
        for yy in np.arange(rim, h - rim, cell * 0.7):
            for xx in np.arange(rim, w - rim, cell):
                p.box(xx + 0.6, yy + 0.6, xx + cell - 0.6, yy + cell * 0.7 - 0.6, (4, 4, 6), r=0.8)
        p.chrome_box(w / 2 - max(2, w * 0.035), 0, w / 2 + max(2, w * 0.035), h, horizontal=False)
        p.chrome_box(0, h / 2 - max(1.5, h * 0.08), w, h / 2 + max(1.5, h * 0.08))
    elif make in ("Jeep", "Hummer"):
        # vertical slots in a body-dark panel, chrome-ringed
        p.box(0, 0, w, h, (34, 35, 38))
        n = 7
        sw = (w - 2 * rim) / (n * 1.6)
        for k in range(n):
            x0 = rim + (w - 2 * rim) * (k + 0.5) / n - sw / 2
            p.chrome_box(x0 - 1, rim - 1, x0 + sw + 1, h - rim + 1, r=sw / 2 + 1, horizontal=False)
            p.box(x0, rim, x0 + sw, h - rim, (4, 4, 6), r=sw / 2)
    elif make in ("Toyota", "Scion", "Nissan", "Hyundai", "Kia", "Mazda", "Mazda3", "Subaru", "Volkswagen"):
        # three or four bright horizontal bars over dark mesh
        cell = max(3.0, h / 8)
        for yy in np.arange(rim, h - rim, cell):
            for xx in np.arange(rim, w - rim, cell):
                p.circle(xx + cell / 2, yy + cell / 2, cell * 0.32, (3, 3, 5))
        nb = 3 if h < 30 else 4
        for k in range(nb):
            yc = rim + (h - 2 * rim) * (k + 0.5) / nb
            p.chrome_box(rim, yc - max(1.0, h * 0.045), w - rim, yc + max(1.0, h * 0.045), r=1)
    elif make == "Honda":
        # a heavy chrome top bar, dark slats below
        n = max(3, int(h / 6))
        for k in range(n):
            y0 = rim + (h - 2 * rim) * k / n
            p.box(rim, y0 + 1.2, w - rim, y0 + (h - 2 * rim) / n - 1.2, (5, 5, 7))
        p.chrome_box(0, 0, w, h * 0.28)
    elif make in ("Pontiac",):
        # twin nostrils of honeycomb
        cell = max(3.0, h / 6)
        for yy in np.arange(rim, h - rim, cell * 0.8):
            for xx in np.arange(rim + (yy // cell % 2) * cell / 2, w - rim, cell):
                p.circle(xx, yy + cell / 2, cell * 0.36, (3, 3, 5))
        p.box(w / 2 - w * 0.06, 0, w / 2 + w * 0.06, h, (60, 14, 16))
    elif make == "Chrysler":
        n = max(4, int(h / 4))
        for k in range(n):
            y0 = rim + (h - 2 * rim) * k / n
            p.chrome_box(rim, y0 + 0.6, w - rim, y0 + (h - 2 * rim) / n * 0.55)
    elif make == "MINI":
        cell = max(3.0, h / 5)
        for yy in np.arange(rim, h - rim, cell):
            for xx in np.arange(rim, w - rim, cell):
                p.poly([(xx + cell / 2, yy), (xx + cell, yy + cell / 2), (xx + cell / 2, yy + cell), (xx, yy + cell / 2)], (3, 3, 5))
    else:
        for k in range(int(h / 5)):
            y0 = rim + k * 5
            p.box(rim, y0 + 1, w - rim, y0 + 4, (5, 5, 7))
    # surround
    mask = Image.new("L", p.im.size, 0)
    md = ImageDraw.Draw(mask)
    md.rectangle([0, 0, p.im.size[0], p.im.size[1]], fill=255)
    md.rounded_rectangle([p.S(rim), p.S(rim), p.S(w - rim), p.S(h - rim)], radius=p.S(rim), fill=0)
    if make not in ("Jeep", "Hummer") and surround:
        p.paste_mask(chrome_gradient(p.im.size, (0, 0, p.im.size[0], p.im.size[1])), mask)
    if badge:
        bh = min(h * 0.62, w * 0.3)
        bw = bh * (1.0 if make in ("Honda", "Dodge", "Pontiac", "Nissan", "Scion") else 1.6 if make != "Chevrolet" else 2.2)
        e, em = emblem(make, int(bw), int(bh), keyed=True)
        p.im.paste(e, (int(p.S(w / 2 - bw / 2)), int(p.S(h / 2 - bh / 2))), em)
    return p.done(soft=0.5, wear=0.05)


# ---------------- lamps ----------------

def headlamp(w, h, kind="composite", seed=0):
    """A clear composite headlamp: chrome reflector, one or two bowls (projector look), an amber corner."""
    p = Pic(w, h, (150, 156, 168), seed or seed_of("head", w, h, kind))
    p.box(0, 0, w, h, (60, 64, 74), r=min(w, h) * 0.18)
    m = Image.new("L", p.im.size, 0)
    ImageDraw.Draw(m).rounded_rectangle([p.S(1), p.S(1), p.S(w - 1), p.S(h - 1)], radius=p.S(min(w, h) * 0.16), fill=255)
    p.paste_mask(radial_chrome(p.im.size, p.S(w / 2), p.S(h / 2), p.S(max(w, h) / 2)), m)
    n = 1 if kind == "round" or w < h * 1.5 else 2
    amber = kind != "round" and w > h * 1.4
    span = w * (0.78 if amber else 1.0)
    for k in range(n):
        cx = span * (k + 0.5) / n + (w - span if amber else 0) * 0
        cy = h / 2
        r = min(span / n, h) * 0.40
        p.circle(cx, cy, r * 1.12, (70, 74, 86))
        rc = radial_chrome(p.im.size, p.S(cx), p.S(cy), p.S(r), phase=1.0)
        mm = Image.new("L", p.im.size, 0)
        ImageDraw.Draw(mm).ellipse([p.S(cx - r), p.S(cy - r), p.S(cx + r), p.S(cy + r)], fill=255)
        p.paste_mask(rc, mm)
        p.circle(cx, cy, r * 0.42, (236, 240, 248), outline=(120, 124, 136), width=max(0.6, r * 0.08))
        p.circle(cx - r * 0.12, cy - r * 0.14, r * 0.16, (255, 255, 255))
    if amber:
        p.box(span + 1, h * 0.18, w - 1.5, h * 0.82, (236, 128, 26), r=2)
        for yy in np.arange(h * 0.22, h * 0.8, max(2, h / 8)):
            p.line([(span + 2, yy), (w - 2, yy)], (255, 178, 70), 0.5)
    # lens ribs and a glare
    for xx in np.arange(2, w - 2, max(2.5, w / 18)):
        p.line([(xx, 2), (xx, h - 2)], (255, 255, 255, 40), 0.4)
    p.box(w * 0.08, h * 0.08, w * 0.5, h * 0.2, (255, 255, 255), r=h * 0.06)
    return p.done(soft=0.6, wear=0.03)


def taillamp(w, h, kind="wide", seed=0):
    """A red lamp: a darker brake section with reflector cells, a brighter lamp, a white reverse block (and amber
    on the wide ones), divided by chrome / dark bars like the official tail lamps."""
    p = Pic(w, h, (70, 6, 8), seed or seed_of("tail", w, h, kind))
    p.box(0, 0, w, h, (120, 10, 12), r=min(w, h) * 0.12)
    tall = h > w * 1.2
    if tall:
        secs = [(0.0, 0.42, (206, 24, 22)), (0.44, 0.70, (238, 238, 232)), (0.72, 1.0, (180, 14, 16))]
        for a, b, c in secs:
            p.box(1.5, a * h + 1.2, w - 1.5, b * h - 1.2, c, r=2)
    else:
        secs = [(0.0, 0.55, (210, 26, 22)), (0.57, 0.78, (238, 238, 232)), (0.80, 1.0, (240, 120, 26))]
        for a, b, c in secs:
            p.box(a * w + 1.2, 1.5, b * w - 1.2, h - 1.5, c, r=2)
    # reflector cells in the red
    cell = max(2.2, min(w, h) / 7)
    for yy in np.arange(2, h - 2, cell):
        for xx in np.arange(2, w - 2, cell):
            px = p.im.getpixel((int(p.S(xx)), int(p.S(yy))))
            if px[0] > 150 and px[1] < 60:
                p.poly([(xx, yy + cell / 2), (xx + cell / 2, yy), (xx + cell, yy + cell / 2), (xx + cell / 2, yy + cell)],
                       (192, 20, 20))
                p.circle(xx + cell / 2, yy + cell / 2, cell * 0.14, (236, 70, 60))
    p.box(w * 0.06, h * 0.06, w * 0.94, h * 0.06 + max(1.5, h * 0.1), (255, 170, 160), r=1)  # top glare
    return p.done(soft=0.6, wear=0.03)


# ---------------- plates and lettering ----------------

def plate(text, band="GEARHEAD", seed=0):
    """A licence plate: off-white with a red band and dark blue embossed characters, in a dark frame with bolts."""
    w, h = 256, 128
    p = Pic(w, h, (14, 14, 16), seed or seed_of("plate", text))
    p.box(4, 4, w - 4, h - 4, (236, 236, 226), r=10)
    p.box(4, 4, w - 4, 30, (176, 30, 32), r=10)
    p.box(4, 20, w - 4, 30, (176, 30, 32))
    p.text((w / 2, 17), band, 18, (250, 250, 246))
    p.text((w / 2 + 1.5, 77 + 1.5), text, 46, (150, 150, 146), FONT_COND)  # emboss shadow
    p.text((w / 2, 77), text, 46, (28, 44, 112), FONT_COND)
    p.text((w / 2, 113), "2002-2010  CLASSIC GARAGE", 11, (90, 90, 96))
    for x in (40, w - 40):
        p.circle(x, 17, 4, (200, 202, 210), outline=(80, 80, 86), width=1)
    return p.done(soft=0.45, wear=0.06)


def script(text, w=256, h=48, seed=0):
    """A model name in chrome letters on a dark name plate."""
    p = Pic(w, h, (22, 22, 26), seed or seed_of("script", text))
    size = min(h * 0.7, w * 1.6 / max(4, len(text)))
    mask = Image.new("L", p.im.size, 0)
    ImageDraw.Draw(mask).text((p.S(w / 2), p.S(h / 2)), text, font=font(p.S(size), FONT_BOLD), fill=255, anchor="mm")
    p.paste_mask(chrome_gradient(p.im.size, (0, p.S(h / 2 - size / 2), p.im.size[0], p.S(h / 2 + size / 2))), mask)
    return p.done(soft=0.35, wear=0.0, grain=2)


# ---------------- wheels ----------------

def _arc_text(p, cx, cy, r, text, size, color, start=-90.0, bottom=False):
    """Letters round a circle, centred on start degrees: clockwise over the top, or (bottom) counter-clockwise
    under the bottom so they read left to right there too."""
    f = font(p.S(size), FONT_COND)
    widths = [f.getlength(ch) / p.S(1) for ch in text]
    total = sum(widths) + 0.6 * size * (len(text) - 1) * 0.1
    sg = -1 if bottom else 1
    a = start - sg * math.degrees(total / r) / 2
    for ch, cw in zip(text, widths):
        mid = a + sg * math.degrees((cw / 2) / r)
        glyph = Image.new("L", (int(p.S(size * 1.4)), int(p.S(size * 1.4))), 0)
        ImageDraw.Draw(glyph).text((glyph.size[0] / 2, glyph.size[1] / 2), ch, font=f, fill=255, anchor="mm")
        glyph = glyph.rotate(-(mid + 90) + (180 if bottom else 0), resample=Image.BICUBIC)
        x = cx + r * math.cos(math.radians(mid))
        y = cy + r * math.sin(math.radians(mid))
        col = Image.new("RGB", glyph.size, color)
        p.im.paste(col, (int(p.S(x) - glyph.size[0] / 2), int(p.S(y) - glyph.size[1] / 2)), glyph)
        a += sg * math.degrees((cw + size * 0.06) / r)


def wheel(style="alloy5", hub_frac=0.62, brand="GEARHEAD", size_text="P215/60R16", seed=0):
    """The whole wheel face (the disc covers the tyre): side wall with raised lettering, rim lip, then the wheel.
    styles: alloy5, alloy7, alloy_multi (many thin spokes), steel_cover (a full hubcap like the officials'),
    truck_chrome (a chrome 6-slot truck wheel), steel_black."""
    w = 256
    p = Pic(w, w, (0, 0, 0), seed or seed_of("wheel", style, brand))
    c = w / 2
    R = w / 2 - 1
    rr = R * hub_frac  # where the rim starts
    p.circle(c, c, R, (34, 34, 36))
    p.circle(c, c, R * 0.97, (44, 44, 47))
    p.circle(c, c, rr + R * 0.10, (30, 30, 32))  # bead area
    _arc_text(p, c, c, (R + rr) / 2 + 2, brand, R * 0.11, (118, 118, 122), -90)
    _arc_text(p, c, c, (R + rr) / 2 + 2, size_text, R * 0.075, (98, 98, 102), 90, bottom=True)
    # rim lip
    lip = radial_chrome(p.im.size, p.S(c), p.S(c), p.S(rr))
    m = Image.new("L", p.im.size, 0)
    ImageDraw.Draw(m).ellipse([p.S(c - rr), p.S(c - rr), p.S(c + rr), p.S(c + rr)], fill=255)
    p.paste_mask(lip, m)
    face_r = rr * 0.9
    p.circle(c, c, face_r, (50, 52, 58))
    face = radial_chrome(p.im.size, p.S(c), p.S(c), p.S(face_r), phase=0.6)
    fm = Image.new("L", p.im.size, 0)
    fd = ImageDraw.Draw(fm)
    if style in ("alloy5", "alloy7", "alloy_multi"):
        n = {"alloy5": 5, "alloy7": 7, "alloy_multi": 10}[style]
        fd.ellipse([p.S(c - face_r), p.S(c - face_r), p.S(c + face_r), p.S(c + face_r)], fill=255)
        # windows between spokes
        win = Image.new("L", p.im.size, 0)
        wd = ImageDraw.Draw(win)
        half = {5: 24, 7: 16, 10: 10}[n]
        for k in range(n):
            a = -90 + 360 * k / n + 180 / n
            r0, r1 = face_r * 0.36, face_r * 0.9
            pts = []
            for t in np.linspace(-half, half, 9):
                pts.append((c + r1 * math.cos(math.radians(a + t)), c + r1 * math.sin(math.radians(a + t))))
            for t in np.linspace(half * 0.7, -half * 0.7, 7):
                pts.append((c + r0 * math.cos(math.radians(a + t)), c + r0 * math.sin(math.radians(a + t))))
            wd.polygon([(p.S(x), p.S(y)) for x, y in pts], fill=255)
        win = win.filter(ImageFilter.GaussianBlur(p.S(0.6)))
        fm = Image.fromarray(np.clip(np.asarray(fm, np.int16) - np.asarray(win, np.int16), 0, 255).astype(np.uint8))
        p.paste_mask(face, fm)
        dark = Image.new("RGB", p.im.size, (14, 14, 16))
        p.paste_mask(dark, win.point(lambda v: int(v * 0.92)))
        p.circle(c, c, face_r * 0.30, (120, 124, 134))
        p.circle(c, c, face_r * 0.22, (220, 224, 232), outline=(90, 94, 104), width=1.2)
    elif style == "steel_cover":
        fd.ellipse([p.S(c - face_r), p.S(c - face_r), p.S(c + face_r), p.S(c + face_r)], fill=255)
        p.paste_mask(face, fm)
        p.circle(c, c, face_r * 0.82, None, (96, 100, 110), 1.6)
        for k in range(10):
            a = math.radians(360 * k / 10 - 90)
            x, y = c + face_r * 0.66 * math.cos(a), c + face_r * 0.66 * math.sin(a)
            p.circle(x, y, face_r * 0.09, (60, 62, 70))
        p.circle(c, c, face_r * 0.34, (232, 236, 244), outline=(110, 114, 124), width=1.5)
    elif style == "truck_chrome":
        fd.ellipse([p.S(c - face_r), p.S(c - face_r), p.S(c + face_r), p.S(c + face_r)], fill=255)
        p.paste_mask(face, fm)
        for k in range(6):
            a = math.radians(360 * k / 6 - 90)
            x, y = c + face_r * 0.62 * math.cos(a), c + face_r * 0.62 * math.sin(a)
            p.ellipse(x - face_r * 0.14, y - face_r * 0.14, x + face_r * 0.14, y + face_r * 0.14, (16, 16, 18))
        p.circle(c, c, face_r * 0.36, (230, 234, 242), outline=(90, 94, 104), width=2)
    else:  # steel_black
        p.circle(c, c, face_r, (40, 40, 44))
        for k in range(8):
            a = math.radians(360 * k / 8)
            x, y = c + face_r * 0.6 * math.cos(a), c + face_r * 0.6 * math.sin(a)
            p.circle(x, y, face_r * 0.1, (8, 8, 10))
        p.circle(c, c, face_r * 0.3, (210, 214, 222))
    return p.done(soft=0.55, wear=0.05)


def chrome(w=64, h=16):
    p = Pic(w, h, CHROME_MID, seed_of("chrome", w, h))
    p.chrome_box(0, 0, w, h)
    return p.done(soft=0.4, wear=0.0, grain=1.5)


def handle(w=96, h=32):
    p = Pic(w, h, CHROME_MID, seed_of("handle"))
    p.chrome_box(0, 0, w, h, r=h * 0.4)
    p.box(w * 0.08, h * 0.62, w * 0.78, h * 0.86, (30, 30, 34), r=h * 0.1)  # finger recess shadow
    p.circle(w * 0.88, h * 0.5, h * 0.26, (200, 204, 212), outline=(80, 84, 92), width=1)
    p.box(w * 0.875, h * 0.36, w * 0.89, h * 0.64, (20, 20, 22))
    return p.done(soft=0.4, wear=0.0, grain=1.5)
