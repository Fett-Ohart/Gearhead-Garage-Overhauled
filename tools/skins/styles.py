"""The UI style kits for make_skins.py. Each style draws its texture, header, plates, tabs and arrows at 4x.

A style is close to the mockup Fett picked on the style page (gearhead-rebuild-builds/ui-overhaul/skin_*.png).
"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 4
CREST_W = 166 * S  # the sign-in plate's left end holds the Overhauled crest (signin_crest), the style's title the rest
FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts')
_rng = np.random.default_rng(7)


def font(name, size):
    return ImageFont.truetype(os.path.join(FONTS, name), int(size * S))


def noise(w, h, amt, base, streak=False, blur=0):
    n = _rng.normal(0, amt, (h, w, 1))
    if streak:
        n = np.repeat(_rng.normal(0, amt, (h, 1, 1)), w, 1) * 0.7 + n * 0.5
    a = np.clip(np.array(base, float)[None, None, :] + n, 0, 255).astype('uint8')
    im = Image.fromarray(a, 'RGB')
    return im.filter(ImageFilter.GaussianBlur(blur)) if blur else im


def bevel(d, b, hi, lo, wdt=1.5):
    x0, y0, x1, y1 = b
    for i in range(int(wdt * S)):
        d.line([(x0 + i, y1 - i), (x0 + i, y0 + i), (x1 - i, y0 + i)], fill=hi)
        d.line([(x1 - i, y0 + i), (x1 - i, y1 - i), (x0 + i, y1 - i)], fill=lo)


def fit_font(d, text, name, size, max_w, max_h):
    """The font at the size (in 640x480 points) or smaller, so the text fits."""
    while size > 5:
        f = font(name, size)
        l, t, r, b = d.multiline_textbbox((0, 0), text, font=f, align='center')
        if r - l <= max_w and b - t <= max_h:
            return f
        size -= 0.5
    return font(name, 5)


def label_fit(d, text, name, size, b, pad_x, pad_y, min_size=9):
    """The label in one line, or in two when one line would come out smaller than min_size."""
    x0, y0, x1, y1 = b
    f = fit_font(d, text, name, size, (x1 - x0) - pad_x, (y1 - y0) - pad_y)
    l, tp, r, bt = d.multiline_textbbox((0, 0), text, font=f, align='center')
    if (f.size >= min_size * S and r - l <= (x1 - x0) - pad_x) or ' ' not in text:
        return text, f
    words = text.split(' ')
    best = None
    for i in range(1, len(words)):
        t = ' '.join(words[:i]) + '\n' + ' '.join(words[i:])
        f2 = fit_font(d, t, name, size, (x1 - x0) - pad_x, (y1 - y0) - pad_y)
        if not best or f2.size > best[1].size:
            best = (t, f2)
    def fits(t, fo):
        l, tp, r, bt = d.multiline_textbbox((0, 0), t, font=fo, align='center')
        return r - l <= (x1 - x0) - pad_x and bt - tp <= (y1 - y0) - pad_y
    one, two = fits(text, f), fits(*best)
    if two and not one:  # one line overflows even at the smallest size: two lines
        return best
    return best if best[1].size > f.size else (text, f)


def text_c(d, b, s, f, fill, shadow=None, off=1):
    x0, y0, x1, y1 = b
    l, t, r, bt = d.multiline_textbbox((0, 0), s, font=f, align='center')
    x = (x0 + x1 - (r - l)) / 2 - l
    y = (y0 + y1 - (bt - t)) / 2 - t
    if shadow:
        d.multiline_text((x + off * S * 0.75, y + off * S * 0.75), s, font=f, fill=shadow, align='center')
    d.multiline_text((x, y), s, font=f, fill=fill, align='center')


def rivets(d, b, col=(200, 200, 205), r=1.6, inset=4.5):
    x0, y0, x1, y1 = b
    r *= S
    i = inset * S
    if x1 - x0 < 6 * i or y1 - y0 < 3 * i:
        return
    for cx, cy in [(x0 + i, y0 + i), (x1 - i, y0 + i), (x0 + i, y1 - i), (x1 - i, y1 - i)]:
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=col, outline=(40, 40, 44))


def arrow_poly(b, way, m):
    x0, y0, x1, y1 = b
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    w, h = (x1 - x0) / 2 - m, (y1 - y0) / 2 - m
    s = min(w, h)
    return {'up': [(cx, cy - s), (cx - s, cy + s * 0.7), (cx + s, cy + s * 0.7)],
            'down': [(cx, cy + s), (cx - s, cy - s * 0.7), (cx + s, cy - s * 0.7)],
            'right': [(cx + s, cy), (cx - s * 0.7, cy - s), (cx - s * 0.7, cy + s)],
            'left': [(cx - s, cy), (cx + s * 0.7, cy - s), (cx + s * 0.7, cy + s)]}[way]


class Style:
    id = ''
    name = ''
    unlock = ''          # unlock goal id (Settings "Style unlocks"); '' = always open
    accent = (230, 180, 40)
    text_light = (226, 224, 218)  # painted hint lettering on the panels
    contrast = 0.8       # how much of the original panels' light and shade shows through the texture

    def texture(self, w, h):
        return noise(w, h, 8, (60, 60, 64))

    paper = (238, 234, 222)   # the sign-in screen's paper and ink
    ink = (52, 54, 58)

    def header(self, img, title):
        pass

    def signin_header(self, img):
        pass

    def plate(self, img, d, b, label, pressed):
        pass

    def tab(self, img, d, b, label, selected):
        self.plate(img, d, b, label, selected)

    def arrow(self, img, d, b, way, pressed):
        self.plate(img, d, b, '', pressed)
        d.polygon(arrow_poly(b, way, 5 * S), fill=(30, 26, 12))

    def decorate(self, img, screen, d):
        """Extra art on a screen's background (same layout), after the header, before the buttons."""

    # A style with its own layout (layout = {screen: {'moves': [...], 'wide': [...]}}, see make_skins.compose):
    layout = None

    def layout_bg(self, w, h):
        return self.texture(w, h)

    def layout_frame(self, img, d, kind, b):
        pass

    def square(self, img, d, b, which):
        self.plate(img, d, b, 'Repair' if which == 'repair' else 'Scrap', False)

    pointer = ((232, 182, 42), (30, 30, 34))  # the pointers' fill and rim
    pointer_pixels = 0                          # > 0: blocky pointers, that many pixels across
    click = 'clank'                             # make_skins.click_wav kind

    card = None  # own layout: tools shown on cards of this color (None: moved as they are)

    def card_frame(self, img, d, b):
        pass


class Steel(Style):
    """2. Steel and stencil (the Enhanced default): brushed steel, rivets, yellow enamel, stencil lettering."""
    id, name = 'steel', 'Steel and Stencil'
    accent = (232, 182, 42)
    contrast = 0.85
    STENCIL = 'BlackOpsOne-Regular.ttf'

    def texture(self, w, h):
        im = noise(w, h, 9, (66, 68, 73), streak=True)
        d = ImageDraw.Draw(im)
        for y in range(0, h, 120 * S):  # panel seams
            d.line([(0, y), (w, y)], fill=(44, 46, 50), width=S)
        return im

    def steel(self, img, b, base):
        x0, y0, x1, y1 = [int(v) for v in b]
        if x1 - x0 < 2 or y1 - y0 < 2:
            return
        img.paste(noise(x1 - x0, y1 - y0, 8, base, streak=True), (x0, y0))
        d = ImageDraw.Draw(img)
        bevel(d, (x0, y0, x1 - 1, y1 - 1), tuple(min(255, c + 70) for c in base), tuple(max(0, c - 80) for c in base))
        rivets(d, (x0, y0, x1, y1))

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 38 * S), fill=(30, 31, 34))
        d.rectangle((0, 37 * S, img.width, 39 * S), fill=self.accent)
        f = font(self.STENCIL, 24)
        d.text((8 * S, 4 * S), 'GEARHEAD GARAGE', font=f, fill=(20, 16, 6))
        d.text((7 * S, 3 * S), 'GEARHEAD GARAGE', font=f, fill=self.accent)
        fm = font('Oswald.ttf', 10)
        l, t, r, bt = d.textbbox((0, 0), 'MECHANIC:', font=fm)
        d.text((388 * S - (r - l) - 4 * S, 8 * S), 'MECHANIC:', font=fm, fill=(150, 152, 156))
        text_c(d, (470 * S, 0, 636 * S, 38 * S), title, fit_font(d, title, self.STENCIL, 26, 160 * S, 34 * S), (98, 101, 107))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        self.steel(img, (0, 0, x1, y1), (70, 72, 77))
        d = ImageDraw.Draw(img)
        d.rectangle((0, y1, x1, y1 + 2 * S), fill=self.accent)
        f = fit_font(d, 'GEARHEAD GARAGE', self.STENCIL, 38, x1 - CREST_W - 30 * S, 50 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE', f, self.accent, (20, 16, 6), off=1.5)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        base = (190, 148, 34) if pressed else (226, 178, 44)
        self.steel(img, (x0, y0, x1, y1), base)
        if label:
            off = S if pressed else 0
            t, f = label_fit(d, label.upper(), self.STENCIL, 12, b, 10 * S, 6 * S)
            text_c(d, (x0 + off, y0 + off, x1 + off, y1 + off), t, f, (32, 26, 10), (246, 218, 128))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        self.steel(img, b, (214, 168, 40) if selected else (118, 121, 126))
        f = fit_font(d, label.upper(), self.STENCIL, 17, (x1 - x0) - 8 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, (26, 22, 10) if selected else (52, 54, 58),
               (240, 210, 120) if selected else (168, 170, 174))

    def arrow(self, img, d, b, way, pressed):
        self.steel(img, b, (190, 148, 34) if pressed else (226, 178, 44))
        d.polygon(arrow_poly(b, way, 4 * S), fill=(32, 26, 10))


def glossy(d, b, top, bot, r=6, edge=(200, 205, 215)):
    x0, y0, x1, y1 = [int(v) for v in b]
    hgt = max(1, y1 - y0)
    for i in range(hgt):
        t = i / hgt
        d.line([(x0, y0 + i), (x1, y0 + i)], fill=tuple(int(top[k] + (bot[k] - top[k]) * t) for k in range(3)))
    d.rounded_rectangle((x0, y0, x1, y1), r * S, outline=edge, width=S)
    d.line([(x0 + r * S, y0 + 2 * S), (x1 - r * S, y0 + 2 * S)], fill=(255, 255, 255), width=S)


def mech_label(d, text, f, fill, x=388):
    """The 'MECHANIC' label, right-aligned before where the game writes the name. Kept right of x 336: the
    header columns 303-333 are the ones Wide Screen repeats."""
    while f.size > 5 * S and d.textbbox((0, 0), text, font=f)[2] > (x - 340) * S:
        f = f.font_variant(size=f.size - S // 2)
    l, t, r, bt = d.textbbox((0, 0), text, font=f)
    d.text((x * S - (r - l) - 4 * S, 19 * S - (bt - t) / 2 - t), text, font=f, fill=fill)


def title_r(d, title, fname, size, fill, shadow=None):
    text_c(d, (470 * S, 0, 636 * S, 36 * S), title, fit_font(d, title, fname, size, 160 * S, 32 * S), fill, shadow)


def hazard_fill(img, b, stripe=8, yel=(245, 196, 0), blk=(20, 20, 20)):
    x0, y0, x1, y1 = [int(v) for v in b]
    w, h = x1 - x0, y1 - y0
    if w < 2 or h < 2:
        return
    layer = Image.new('RGB', (w, h), yel)
    dd = ImageDraw.Draw(layer)
    for k in range(-h, w, stripe * 2 * S):
        dd.polygon([(k, h), (k + stripe * S, h), (k + stripe * S + h, 0), (k + h, 0)], fill=blk)
    img.paste(layer, (x0, y0))


class Hazard(Style):
    """9. Safety (hazard stripes): shop-floor paint, yellow and black, green safety signs. Always open."""
    click = 'buzz'
    pointer = ((245, 196, 0), (20, 20, 20))
    id, name = 'hazard', 'Safety First'
    accent = (245, 196, 0)
    contrast = 0.75
    F = 'Anton-Regular.ttf'
    paper, ink = (250, 246, 228), (24, 24, 24)
    YEL, BLK, GRN = (245, 196, 0), (20, 20, 20), (0, 120, 60)

    def texture(self, w, h):
        return noise(w, h, 6, (104, 112, 106), blur=1.5)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 34 * S), fill=self.BLK)
        hazard_fill(img, (0, 34 * S, img.width, 39 * S), 5)
        d.text((8 * S, 1 * S), 'GEARHEAD GARAGE', font=font(self.F, 25), fill=self.YEL)
        mech_label(d, 'ON DUTY:', font(self.F, 11), (180, 180, 180))
        d.rectangle((476 * S, 5 * S, 632 * S, 29 * S), fill=self.GRN)
        text_c(d, (476 * S, 5 * S, 632 * S, 29 * S), title, fit_font(d, title, self.F, 18, 148 * S, 22 * S), (255, 255, 255))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=self.BLK)
        hazard_fill(img, (0, y1 - 8 * S, x1, y1 + 2 * S), 6)
        f = fit_font(d, 'GEARHEAD GARAGE', self.F, 40, x1 - CREST_W - 30 * S, 60 * S)
        text_c(d, (CREST_W, 0, x1, y1 - 8 * S), 'GEARHEAD GARAGE', f, self.YEL)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        d.rectangle(b, fill=(214, 170, 0) if pressed else self.YEL, outline=self.BLK, width=2 * S)
        if label:
            off = S if pressed else 0
            t, f = label_fit(d, label.upper(), self.F, 13, b, 10 * S, 6 * S)
            text_c(d, (x0 + off, y0 + off, x1 + off, y1 + off), t, f, self.BLK)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        if selected:
            hazard_fill(img, b, 6)
            d.rectangle((x0 + 4 * S, y0 + 4 * S, x1 - 4 * S, y1 - 4 * S), fill=self.YEL)
            col = self.BLK
        else:
            d.rectangle(b, fill=(70, 75, 72), outline=self.YEL, width=S)
            col = (225, 225, 215)
        f = fit_font(d, label.upper(), self.F, 16, (x1 - x0) - 12 * S, (y1 - y0) - 8 * S)
        text_c(d, b, label.upper(), f, col)

    def arrow(self, img, d, b, way, pressed):
        d.rectangle(b, fill=(214, 170, 0) if pressed else self.YEL, outline=self.BLK, width=2 * S)
        d.polygon(arrow_poly(b, way, 5 * S), fill=self.BLK)


class Pegboard(Style):
    """3. Pegboard and tool chest: brown pegboard walls, red tool-chest drawers with chrome pulls."""
    click = 'tock'
    pointer = ((178, 34, 30), (255, 248, 235))
    id, name = 'peg', 'Pegboard'
    unlock = 'jobs25'
    accent = (255, 228, 160)
    text_light = (255, 244, 220)
    contrast = 0.7
    F = 'BebasNeue-Regular.ttf'
    paper, ink = (250, 240, 214), (110, 24, 20)
    RED, CREAM = (178, 34, 30), (255, 248, 235)

    def texture(self, w, h):
        im = noise(w, h, 7, (156, 118, 78), blur=1)
        d = ImageDraw.Draw(im)
        st = 16 * S
        for y in range(6 * S, h, st):
            for x in range(6 * S, w, st):
                d.ellipse((x - 1.6 * S, y - 1.6 * S, x + 1.6 * S, y + 1.6 * S), fill=(104, 76, 48))
        return im

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 39 * S), fill=self.RED)
        d.rectangle((0, 35 * S, img.width, 39 * S), fill=(120, 20, 18))
        d.text((9 * S, 0), 'GEARHEAD GARAGE', font=font(self.F, 36), fill=(90, 10, 10))
        d.text((8 * S, -1 * S), 'GEARHEAD GARAGE', font=font(self.F, 36), fill=self.CREAM)
        mech_label(d, 'MECHANIC', font(self.F, 14), (255, 210, 200))
        title_r(d, title, self.F, 34, (235, 120, 110))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=self.RED)
        d.rectangle((0, y1 - 5 * S, x1, y1 + 2 * S), fill=(120, 20, 18))
        f = fit_font(d, 'GEARHEAD GARAGE', self.F, 56, x1 - CREST_W - 30 * S, 70 * S)
        text_c(d, (CREST_W, 0, x1, y1 - 4 * S), 'GEARHEAD GARAGE', f, self.CREAM, (90, 10, 10), off=1.5)

    def drawer(self, d, b, col):
        x0, y0, x1, y1 = b
        d.rounded_rectangle(b, 4 * S, fill=col, outline=(60, 10, 10), width=S)
        d.line([(x0 + 3 * S, y0 + 2 * S), (x1 - 3 * S, y0 + 2 * S)], fill=tuple(min(255, c + 60) for c in col), width=S)

    def chrome_bar(self, d, b):
        x0, y0, x1, y1 = [int(v) for v in b]
        for i in range(max(1, y1 - y0)):
            v = int(150 + 100 * (1 - abs(i / max(1, y1 - y0) - 0.35) * 2))
            d.line([(x0, y0 + i), (x1, y0 + i)], fill=(v, v, min(255, v + 8)))

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        self.drawer(d, b, (146, 26, 22) if pressed else self.RED)
        h = y1 - y0
        pull = max(2 * S, min(5 * S, h // 6))
        if h > 16 * S:
            self.chrome_bar(d, (x0 + 8 * S, y1 - pull - 3 * S, x1 - 8 * S, y1 - 3 * S))
            tb = (x0, y0, x1, y1 - pull - 2 * S)
        else:
            tb = b
        if label:
            off = S if pressed else 0
            t, f = label_fit(d, label.upper(), self.F, 15, tb, 10 * S, 4 * S)
            text_c(d, (tb[0] + off, tb[1] + off, tb[2] + off, tb[3] + off), t, f, self.CREAM, (90, 10, 10))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        d.rounded_rectangle(b, 5 * S, fill=(250, 240, 210) if selected else (205, 190, 155), outline=(80, 60, 30), width=S)
        cy = (y0 + y1) / 2
        d.ellipse((x0 + 6 * S, cy - 3 * S, x0 + 12 * S, cy + 3 * S), fill=(120, 90, 50))
        tb = (x0 + 12 * S, y0, x1, y1)
        f = fit_font(d, label.upper(), self.F, 20, (x1 - x0) - 18 * S, (y1 - y0) - 6 * S)
        text_c(d, tb, label.upper(), f, self.RED if selected else (90, 70, 45))

    def arrow(self, img, d, b, way, pressed):
        self.drawer(d, b, (44, 44, 48) if pressed else (64, 64, 68))
        d.polygon(arrow_poly(b, way, 5 * S), fill=(240, 240, 240))


class Chrome(Style):
    """4. 2005 chrome and carbon: carbon-fiber weave, glossy chrome buttons, orange trim."""
    click = 'tick'
    pointer = ((200, 204, 214), (255, 140, 20))
    id, name = 'chrome', 'Chrome and Carbon'
    unlock = 'trackday'
    accent = (255, 140, 20)
    contrast = 0.7
    F = 'Teko.ttf'
    paper, ink = (232, 234, 240), (30, 32, 38)
    ORG = (255, 140, 20)

    def texture(self, w, h):
        yy, xx = np.mgrid[0:h, 0:w]
        p = (((xx // (4 * S)) + (yy // (4 * S))) % 2) * 14 + ((xx + yy) % (4 * S)) * 2
        a = np.zeros((h, w, 3), 'uint8')
        a[:] = (40 + p)[..., None]
        a[..., 2] = np.clip(a[..., 2].astype(int) + 4, 0, 255)
        return Image.fromarray(a)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        glossy(d, (0, 0, img.width, 38 * S), (70, 72, 78), (18, 18, 20), 0, (18, 18, 20))
        d.rectangle((0, 36 * S, img.width, 39 * S), fill=self.ORG)
        f = font(self.F, 38)
        d.text((10 * S, -4 * S), 'GEARHEAD', font=f, fill=(240, 240, 245))
        l, t, r, bt = d.textbbox((0, 0), 'GEARHEAD ', font=f)
        d.text((10 * S + r, -4 * S), 'GARAGE', font=f, fill=self.ORG)
        mech_label(d, 'MECHANIC', font(self.F, 15), (150, 150, 160))
        title_r(d, title, self.F, 36, (120, 122, 130))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        glossy(d, (0, 0, x1, y1), (70, 72, 78), (18, 18, 20), 0, (18, 18, 20))
        d.rectangle((0, y1, x1, y1 + 3 * S), fill=self.ORG)
        f = fit_font(d, 'GEARHEAD GARAGE', self.F, 70, x1 - CREST_W - 30 * S, 76 * S)
        l, t, r, bt = d.textbbox((0, 0), 'GEARHEAD ', font=f)
        l2, t2, r2, b2 = d.textbbox((0, 0), 'GEARHEAD GARAGE', font=f)
        x = CREST_W + (x1 - CREST_W - (r2 - l2)) / 2 - l2
        y = (y1 - (b2 - t2)) / 2 - t2
        d.text((x, y), 'GEARHEAD', font=f, fill=(240, 240, 245))
        d.text((x + r, y), 'GARAGE', font=f, fill=self.ORG)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        if pressed:
            glossy(d, b, (40, 41, 46), (80, 82, 90))
        else:
            glossy(d, b, (96, 98, 106), (30, 31, 35))
        d.rectangle((x0 + 2 * S, y0 + 4 * S, x0 + 5 * S, y1 - 4 * S), fill=self.ORG)
        if label:
            tb = (x0 + 6 * S, y0, x1, y1)
            t, f = label_fit(d, label.upper(), self.F, 17, tb, 10 * S, 2 * S, 11)
            text_c(d, tb, t, f, (240, 242, 248))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        glossy(d, b, (255, 175, 60) if selected else (90, 92, 100), (200, 90, 0) if selected else (35, 36, 40))
        f = fit_font(d, label.upper(), self.F, 22, (x1 - x0) - 8 * S, (y1 - y0) - 2 * S)
        text_c(d, b, label.upper(), f, (20, 12, 0) if selected else (210, 212, 220))

    def arrow(self, img, d, b, way, pressed):
        glossy(d, b, (40, 41, 46) if pressed else (96, 98, 106), (80, 82, 90) if pressed else (30, 31, 35), 5)
        d.polygon(arrow_poly(b, way, 5 * S), fill=self.ORG)


class Blueprint(Style):
    """5. Blueprint / shop manual: drafting-paper blue with a grid, white line work, hand lettering."""
    click = 'tick'
    pointer = ((225, 236, 255), (22, 70, 140))
    id, name = 'blueprint', 'Blueprint'
    unlock = 'fit1000'
    accent = (225, 236, 255)
    contrast = 0.55
    card_pair = ((230, 240, 255), (16, 40, 96))  # pop-up cards: edge, fill
    HAND, MONO = 'ArchitectsDaughter-Regular.ttf', 'ShareTechMono-Regular.ttf'
    paper, ink = (232, 240, 255), (22, 70, 140)
    BLUE, LINE = (22, 70, 140), (225, 236, 255)

    def texture(self, w, h):
        im = noise(w, h, 5, (30, 82, 156), blur=2)
        d = ImageDraw.Draw(im)
        for x in range(0, w, 10 * S):
            d.line([(x, 0), (x, h)], fill=(70, 120, 190) if x % (50 * S) == 0 else (46, 98, 170), width=1)
        for y in range(0, h, 10 * S):
            d.line([(0, y), (w, y)], fill=(70, 120, 190) if y % (50 * S) == 0 else (46, 98, 170), width=1)
        return im

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        img.paste(self.texture(img.width, 38 * S), (0, 0))
        d.text((10 * S, 2 * S), 'GEARHEAD GARAGE', font=font(self.HAND, 24), fill=self.LINE)
        mech_label(d, 'MECHANIC:', font(self.MONO, 10), (170, 200, 240))
        b = (474 * S, 5 * S, 634 * S, 31 * S)
        d.rectangle(b, outline=self.LINE, width=S)
        t = 'SHEET: ' + title
        text_c(d, b, t, fit_font(d, t, self.MONO, 14, 150 * S, 20 * S), self.LINE)
        d.line([(0, 38 * S), (img.width, 38 * S)], fill=self.LINE, width=S)

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        img.paste(self.texture(x1, y1), (0, 0))
        d = ImageDraw.Draw(img)
        d.rectangle((3 * S, 3 * S, x1 - 3 * S, y1 - 3 * S), outline=self.LINE, width=S)
        f = fit_font(d, 'GEARHEAD GARAGE', self.HAND, 40, x1 - CREST_W - 40 * S, 56 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE', f, self.LINE)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        if pressed:
            d.rectangle(b, fill=self.LINE)
            col = self.BLUE
        else:
            d.rectangle(b, fill=self.BLUE, outline=self.LINE, width=int(1.5 * S))
            d.line([(x0 + 3 * S, y1 - S), (x1 - S, y1 - S)], fill=(110, 150, 210), width=S)
            col = self.LINE
        if label:
            t, f = label_fit(d, label.upper(), self.MONO, 12, b, 10 * S, 6 * S)
            text_c(d, b, t, f, col)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        if selected:
            d.rectangle(b, fill=self.LINE)
        else:
            d.rectangle(b, fill=self.BLUE, outline=self.LINE, width=int(1.5 * S))
        f = fit_font(d, label.upper(), self.HAND, 17, (x1 - x0) - 8 * S, (y1 - y0) - 4 * S)
        text_c(d, b, label.upper(), f, self.BLUE if selected else self.LINE)

    def arrow(self, img, d, b, way, pressed):
        d.rectangle(b, fill=self.LINE if pressed else self.BLUE, outline=self.LINE, width=int(1.5 * S))
        d.polygon(arrow_poly(b, way, 5 * S), fill=self.BLUE if pressed else self.LINE)


def neon_text(img, xy, s, f, col, blur=5):
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).text(xy, s, font=f, fill=col + (255,))
    g = layer.filter(ImageFilter.GaussianBlur(blur * S))
    img.alpha_composite(g) if img.mode == 'RGBA' else img.paste(g, (0, 0), g)
    img.alpha_composite(g) if img.mode == 'RGBA' else img.paste(g, (0, 0), g)
    img.alpha_composite(layer) if img.mode == 'RGBA' else img.paste(layer, (0, 0), layer)


class Fifties(Style):
    """6. Fifties enamel and neon: diner teal and cherry enamel with chrome edges, neon script."""
    click = 'ding'
    pointer = ((200, 40, 50), (243, 232, 205))
    id, name = 'fifties', 'Fifties Diner'
    unlock = 'pickett'
    accent = (255, 116, 134)
    text_light = (243, 232, 205)
    contrast = 0.7
    SCRIPT, NEON, BEBAS = 'Pacifico-Regular.ttf', 'Monoton-Regular.ttf', 'BebasNeue-Regular.ttf'
    paper, ink = (243, 232, 205), (150, 30, 40)
    CREAM, TEAL, CHERRY, CHROME = (243, 232, 205), (40, 150, 150), (200, 40, 50), (210, 212, 218)

    def texture(self, w, h):
        return noise(w, h, 5, (52, 104, 106))

    def enamel(self, d, b, col, r=8):
        x0, y0, x1, y1 = b
        r = min(r, (y1 - y0) / S / 2 - 1)
        d.rounded_rectangle(b, r * S, fill=col, outline=self.CHROME, width=2 * S)
        d.line([(x0 + r * S, y0 + 3 * S), (x1 - r * S, y0 + 3 * S)], fill=tuple(min(255, c + 50) for c in col), width=S)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 37 * S), fill=(20, 26, 30))
        d.rectangle((0, 37 * S, img.width, 39 * S), fill=self.CHROME)
        neon_text(img, (12 * S, -5 * S), 'Gearhead Garage', font(self.SCRIPT, 22), (255, 90, 120))
        d = ImageDraw.Draw(img)
        mech_label(d, 'MECHANIC', font(self.BEBAS, 14), (150, 200, 200))
        title = title.replace(' ', '  ')
        f = fit_font(d, title, self.NEON, 18, 160 * S, 26 * S)
        l, t, r, bt = d.textbbox((0, 0), title, font=f)
        neon_text(img, (553 * S - (r - l) / 2 - l, 18 * S - (bt - t) / 2 - t), title, f, (90, 230, 230), 4)

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=(20, 26, 30))
        d.rectangle((0, y1, x1, y1 + 2 * S), fill=self.CHROME)
        f = fit_font(d, 'Gearhead Garage', self.SCRIPT, 34, x1 - CREST_W - 40 * S, 70 * S)
        l, t, r, bt = d.textbbox((0, 0), 'Gearhead Garage', font=f)
        neon_text(img, (CREST_W + (x1 - CREST_W - (r - l)) / 2 - l, (y1 - (bt - t)) / 2 - t), 'Gearhead Garage', f, (255, 90, 120))

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        self.enamel(d, b, (220, 208, 180) if pressed else self.CREAM, 14)
        if label:
            off = S if pressed else 0
            t, f = label_fit(d, label.upper(), self.BEBAS, 15, b, 14 * S, 6 * S)
            text_c(d, (x0 + off, y0 + off, x1 + off, y1 + off), t, f, self.CHERRY)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        self.enamel(d, b, self.CHERRY if selected else (60, 72, 76), 12)
        f = fit_font(d, label.upper(), self.BEBAS, 20, (x1 - x0) - 12 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, self.CREAM if selected else (170, 190, 192))

    def arrow(self, img, d, b, way, pressed):
        self.enamel(d, b, (220, 208, 180) if pressed else self.CREAM, 8)
        d.polygon(arrow_poly(b, way, 6 * S), fill=self.CHERRY)


def flames(img, b, seed=5):
    x0, y0, x1, y1 = [int(v) for v in b]
    w, h = x1 - x0, y1 - y0
    layer = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    dd = ImageDraw.Draw(layer)
    import random
    r = random.Random(seed)
    for col, scale in [((200, 30, 10), 1.0), ((255, 120, 0), 0.75), ((255, 210, 40), 0.45)]:
        for k in range(0, w, 26 * S):
            fh = h * scale * r.uniform(0.6, 1.0)
            fw = 30 * S
            dd.polygon([(k, h), (k + fw * 0.3, h - fh * 0.6), (k + fw * 0.9, h - fh), (k + fw * 0.6, h - fh * 0.5),
                        (k + fw * 1.2, h)], fill=col + (255,))
    img.paste(layer, (x0, y0), layer)


class HotRod(Style):
    """10. Hot rod flames and pinstripes: black lacquer, flames along the header, white pinstripes."""
    click = 'blip_rev'
    pointer = ((230, 70, 30), (255, 220, 120))
    id, name = 'hotrod', 'Hot Rod'
    unlock = 'rival'
    accent = (230, 70, 30)
    contrast = 0.8
    RYE, BEBAS, SCRIPT = 'Rye-Regular.ttf', 'BebasNeue-Regular.ttf', 'Pacifico-Regular.ttf'
    paper, ink = (244, 236, 222), (150, 24, 14)

    def texture(self, w, h):
        return noise(w, h, 5, (34, 32, 34))

    def stripe(self, d, b, col):
        x0, y0, x1, y1 = b
        r = min(8, (y1 - y0) / S / 2 - 2)
        d.rounded_rectangle((x0 + 2 * S, y0 + 2 * S, x1 - 2 * S, y1 - 2 * S), max(1, r) * S, outline=col, width=S)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 39 * S), fill=(8, 8, 10))
        flames(img, (0, 4 * S, 296 * S, 39 * S))  # left of the columns Wide Screen repeats
        d = ImageDraw.Draw(img)
        d.text((13 * S, -2 * S), 'Gearhead Garage', font=font(self.SCRIPT, 20), fill=(0, 0, 0))
        d.text((12 * S, -3 * S), 'Gearhead Garage', font=font(self.SCRIPT, 20), fill=(255, 255, 255))
        mech_label(d, 'MECHANIC', font(self.BEBAS, 14), (200, 200, 200))
        title_r(d, title, self.RYE, 22, (230, 70, 30))
        d.line([(0, 38 * S), (img.width, 38 * S)], fill=(230, 230, 230), width=S)

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=(8, 8, 10))
        flames(img, (0, 30 * S, x1, y1), 9)
        d = ImageDraw.Draw(img)
        f = fit_font(d, 'Gearhead Garage', self.SCRIPT, 34, x1 - CREST_W - 40 * S, 66 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'Gearhead Garage', f, (255, 255, 255), (0, 0, 0), off=1.5)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        r = min(12, (y1 - y0) / S / 2)
        d.rounded_rectangle(b, r * S, fill=(160, 24, 16) if pressed else (25, 25, 30))
        self.stripe(d, b, (255, 220, 120) if pressed else (230, 70, 30))
        if label:
            t, f = label_fit(d, label, self.BEBAS, 16, b, 12 * S, 6 * S)
            text_c(d, b, t, f, (255, 255, 255))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        d.rounded_rectangle(b, 10 * S, fill=(200, 30, 20) if selected else (35, 35, 40))
        self.stripe(d, b, (255, 220, 120) if selected else (150, 150, 160))
        f = fit_font(d, label.upper(), self.BEBAS, 20, (x1 - x0) - 12 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, (255, 255, 255) if selected else (190, 190, 200))

    def arrow(self, img, d, b, way, pressed):
        d.rounded_rectangle(b, 8 * S, fill=(160, 24, 16) if pressed else (25, 25, 30))
        self.stripe(d, b, (230, 70, 30))
        d.polygon(arrow_poly(b, way, 6 * S), fill=(255, 200, 60))




# ---- the workshop's pieces (640x480 rectangles x, y, w, h) that the own-layout styles move about
TAB_R = [(3, 46, 121, 30), (139, 46, 90, 30), (244, 46, 71, 30), (330, 46, 174, 30)]
BTN_Y = [103, 147, 191, 235, 279, 328, 372, 416]  # Show Condition .. Go To Auction, in the column's order
BTN_R = [(522, y, 118, 30) for y in BTN_Y]
TOOL_R = [(398, 92, 98, 70), (398, 163, 98, 70), (396, 234, 104, 44), (398, 286, 98, 70)]
VIEW_R, BIN_R = (5, 85, 380, 257), (0, 352, 388, 128)
BIN_UP_R, BIN_DN_R = (389, 370, 22, 33), (389, 442, 22, 33)
REPAIR_R, SCRAP_R = (412, 370, 93, 50), (412, 425, 93, 50)
EXIT_R = (591, 456, 49, 21)


CASH_R = (530, 50, 110, 34)  # where the game writes the cash (right-aligned at x 628, y 58)


def ws_moves(tabs, btns, tools, view, binr, bin_up, bin_dn, repair, scrap, exit_r, cash=None):
    m = [('tab', a, b) for a, b in zip(TAB_R, tabs)] + [('plate', a, b) for a, b in zip(BTN_R, btns)]
    m += [('art', a, b) for a, b in zip(TOOL_R, tools)]
    m += [('square:repair', REPAIR_R, repair), ('square:scrap', SCRAP_R, scrap), ('plate', EXIT_R, exit_r),
          ('arrow:up', BIN_UP_R, bin_up), ('arrow:down', BIN_DN_R, bin_dn), ('view', VIEW_R, view), ('bin', BIN_R, binr)]
    if cash:  # the cash readout (game text, nothing to draw): moved clear of the tools and tabs
        m.append(('text', CASH_R, cash))
    return m


def grid(xs, y0, dy, w, h, n):
    return [(xs[i % len(xs)], y0 + (i // len(xs)) * dy, w, h) for i in range(n)]


def burst(d, b, fill, outline=(0, 0, 0), spikes=12):
    import math
    x0, y0, x1, y1 = b
    cx, cy, rx, ry = (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2
    pts = []
    for k in range(spikes * 2):
        a = math.pi * k / spikes
        f = 1.0 if k % 2 == 0 else 0.72
        pts.append((cx + math.cos(a) * rx * f, cy + math.sin(a) * ry * f))
    d.polygon(pts, fill=fill, outline=outline, width=2 * S)


class Garage(Style):
    """7. The UI is the garage: wood paneling, a clipboard checklist for the jobs, pegboard tools, folder tabs."""
    click = 'snap'
    pointer = ((214, 178, 120), (60, 44, 24))
    id, name = 'garage', 'Clipboard Garage'
    unlock = 'chapters'
    accent = (236, 190, 80)
    contrast = 0.75
    grunge, kclamp = 0.3, (0.75, 1.3)  # a clean fill: the old concrete's patches stay faint
    fresh_squares = True
    text_light = (250, 238, 210)
    MARK, TYPE, SIGN = 'PermanentMarker-Regular.ttf', 'SpecialElite-Regular.ttf', 'Anton-Regular.ttf'
    paper, ink = (246, 240, 222), (60, 58, 70)
    PAPER, PENCIL, RED = (248, 244, 228), (52, 56, 70), (196, 40, 32)

    def texture(self, w, h):
        im = noise(w, h, 7, (122, 84, 50), streak=True)
        d = ImageDraw.Draw(im)
        for x in range(0, w, 34 * S):  # wall planks
            d.line([(x, 0), (x, h)], fill=(78, 52, 30), width=S)
        return im

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        img.paste(noise(img.width, 38 * S, 6, (70, 48, 30), streak=True), (0, 0))
        d.rectangle((0, 37 * S, img.width, 39 * S), fill=(40, 26, 14))
        sb = (6 * S, 4 * S, 230 * S, 34 * S)
        d.rounded_rectangle(sb, 3 * S, fill=self.RED, outline=(250, 250, 250), width=S)
        text_c(d, sb, 'GEARHEAD GARAGE', fit_font(d, 'GEARHEAD GARAGE', self.SIGN, 22, 210 * S, 26 * S), (255, 255, 255), (90, 10, 10))
        mech_label(d, 'On duty:', font(self.TYPE, 11), (236, 222, 196))
        text_c(d, (470 * S, 0, 636 * S, 38 * S), title, fit_font(d, title, self.MARK, 22, 160 * S, 30 * S), (250, 240, 220), (30, 20, 10))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        img.paste(noise(x1, y1, 6, (70, 48, 30), streak=True), (0, 0))
        d = ImageDraw.Draw(img)
        sb = (CREST_W, 16 * S, x1 - 14 * S, y1 - 16 * S)
        d.rounded_rectangle(sb, 4 * S, fill=self.RED, outline=(250, 250, 250), width=2 * S)
        text_c(d, sb, 'GEARHEAD GARAGE', fit_font(d, 'GEARHEAD GARAGE', self.SIGN, 40, x1 - CREST_W - 40 * S, 50 * S), (255, 255, 255), (90, 10, 10))

    def decorate(self, img, screen, d):
        if screen != 'workshop':
            return
        # the clipboard behind the jobs column, the pegboard behind the tools
        cb = (516 * S, 92 * S, 638 * S, 454 * S)
        d.rounded_rectangle((cb[0] - 3 * S, cb[1] - 3 * S, cb[2] + 3 * S, cb[3] + 3 * S), 5 * S, fill=(150, 104, 56), outline=(70, 46, 24), width=S)
        d.rectangle(cb, fill=self.PAPER)
        for y in range(cb[1] + 14 * S, cb[3], 11 * S):
            d.line([(cb[0], y), (cb[2], y)], fill=(196, 210, 230), width=1)
        d.rounded_rectangle((560 * S, 86 * S, 596 * S, 98 * S), 2 * S, fill=(180, 182, 188), outline=(90, 90, 96), width=S)
        pb = (394 * S, 90 * S, 502 * S, 360 * S)
        img.paste(noise(pb[2] - pb[0], pb[3] - pb[1], 6, (186, 146, 100), blur=1), pb[:2])
        for y in range(pb[1] + 6 * S, pb[3], 14 * S):
            for x in range(pb[0] + 6 * S, pb[2], 14 * S):
                d.ellipse((x - 1.5 * S, y - 1.5 * S, x + 1.5 * S, y + 1.5 * S), fill=(96, 66, 40))

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        d.rectangle(b, fill=(236, 226, 196) if pressed else self.PAPER)
        d.line([(x0, y1 - S), (x1, y1 - S)], fill=(196, 210, 230), width=S)
        h = y1 - y0
        bs = min(h - 8 * S, 12 * S)
        if label and bs > 5 * S:
            cb = (x0 + 4 * S, (y0 + y1 - bs) / 2, x0 + 4 * S + bs, (y0 + y1 + bs) / 2)
            d.rectangle(cb, outline=self.PENCIL, width=S)
            if pressed:
                d.line([(cb[0] + 2 * S, (cb[1] + cb[3]) / 2), ((cb[0] + cb[2]) / 2, cb[3] - 2 * S), (cb[2] + 3 * S, cb[1] - 3 * S)], fill=self.RED, width=2 * S)
            tb = (cb[2] + 2 * S, y0, x1, y1)
        else:
            tb = b
        if label:
            t, f = label_fit(d, label, self.MARK, 13, tb, 6 * S, 6 * S, 8)
            text_c(d, tb, t, f, self.PENCIL)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        col = (232, 200, 130) if selected else (196, 168, 112)
        d.polygon([(x0, y1), (x0 + 6 * S, y0), (x1 - 6 * S, y0), (x1, y1)], fill=col, outline=(110, 84, 46))
        f = fit_font(d, label.upper(), self.MARK, 16, (x1 - x0) - 16 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, (60, 44, 24) if selected else (110, 84, 52))

    def arrow(self, img, d, b, way, pressed):
        d.rectangle(b, fill=(236, 226, 196) if pressed else self.PAPER, outline=(110, 84, 46), width=S)
        d.polygon(arrow_poly(b, way, 5 * S), fill=self.PENCIL)


class Arcade(Style):
    """15. Arcade cabinet: midnight blue, neon outlines, pixel lettering. The car view stays sharp (no blur)."""
    click = 'square'
    pointer = ((255, 60, 200), (40, 230, 255))
    pointer_pixels = 24
    id, name = 'arcade', 'Arcade'
    unlock = 'badges30'
    accent = (255, 70, 200)
    contrast = 0.7
    card_pair = ((40, 230, 255), (12, 8, 36))  # pop-up cards: edge, fill
    grunge, kclamp = 0.3, (0.75, 1.3)  # a clean fill: the old concrete's patches stay faint
    fresh_squares = True
    text_light = (170, 240, 255)
    PIX = 'PressStart2P-Regular.ttf'
    paper, ink = (226, 232, 255), (40, 24, 110)
    CYAN, MAG, YEL = (40, 230, 255), (255, 60, 200), (255, 230, 40)

    def texture(self, w, h):
        im = noise(w, h, 5, (22, 18, 58))
        d = ImageDraw.Draw(im)
        for y in range(0, h, 3 * S):  # faint scanlines on the cabinet art only
            d.line([(0, y), (w, y)], fill=(14, 12, 40), width=1)
        return im

    def glow_box(self, img, b, col, width=2):
        x0, y0, x1, y1 = [int(v) for v in b]
        layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).rectangle((x0, y0, x1, y1), outline=col + (255,), width=width * S)
        g = layer.filter(ImageFilter.GaussianBlur(3 * S))
        if img.mode == 'RGBA':
            img.alpha_composite(g)
            img.alpha_composite(layer)
        else:
            img.paste(g, (0, 0), g)
            img.paste(layer, (0, 0), layer)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 38 * S), fill=(6, 4, 18))
        d.rectangle((0, 37 * S, img.width, 39 * S), fill=self.MAG)
        f = font(self.PIX, 14)
        d.text((9 * S, 12 * S), 'GEARHEAD GARAGE', font=f, fill=(0, 140, 170))
        d.text((8 * S, 11 * S), 'GEARHEAD GARAGE', font=f, fill=self.MAG)
        mech_label(d, '1UP', font(self.PIX, 8), self.YEL)
        t = 'STAGE: ' + title
        text_c(d, (470 * S, 0, 636 * S, 38 * S), t, fit_font(d, t, self.PIX, 10, 160 * S, 20 * S), self.CYAN)

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=(6, 4, 18))
        f = fit_font(d, 'GEARHEAD GARAGE', self.PIX, 24, x1 - CREST_W - 30 * S, 40 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE', f, self.MAG, (0, 140, 170), off=2)
        d.rectangle((0, y1, x1, y1 + 2 * S), fill=self.CYAN)

    def decorate(self, img, screen, d):
        if screen == 'workshop':
            self.glow_box(img, (3 * S, 83 * S, 387 * S, 344 * S), self.CYAN)
            self.glow_box(img, (396 * S, 90 * S, 502 * S, 360 * S), self.MAG)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        d.rectangle(b, fill=self.CYAN if pressed else (8, 6, 24), outline=self.CYAN, width=2 * S)
        if label:
            t, f = label_fit(d, label.upper(), self.PIX, 7, b, 8 * S, 6 * S, 5)
            text_c(d, b, t, f, (8, 6, 24) if pressed else (255, 255, 255))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        d.rectangle(b, fill=self.MAG if selected else (24, 16, 60), outline=self.MAG, width=2 * S)
        lab = 'RUN GEAR' if label.upper() == 'RUNNING GEAR' else label.upper()
        f = fit_font(d, lab, self.PIX, 9, (x1 - x0) - 10 * S, (y1 - y0) - 8 * S)
        text_c(d, b, lab, f, (255, 255, 255))

    def arrow(self, img, d, b, way, pressed):
        d.rectangle(b, fill=self.YEL if pressed else (8, 6, 24), outline=self.YEL, width=2 * S)
        d.polygon(arrow_poly(b, way, 5 * S), fill=(8, 6, 24) if pressed else self.YEL)


class Comic(Style):
    """12. Comic book: halftone pages, speech-bubble buttons, FIX! and KRUNCH! bursts; its own layout."""
    click = 'pop'
    pointer = ((255, 255, 255), (0, 0, 0))
    id, name = 'comic', 'Comic Book'
    unlock = 'scrap150'
    accent = (230, 30, 40)
    contrast = 0.6
    card_pair = ((255, 222, 60), (20, 20, 24))  # pop-up cards: edge, fill
    grunge, kclamp = 0.3, (0.75, 1.3)  # a clean fill: the old concrete's patches stay faint
    text_light = (24, 24, 24)
    BANG = 'Bangers-Regular.ttf'
    paper, ink = (255, 250, 230), (20, 40, 140)
    YEL, BLUE, RED = (255, 222, 60), (28, 80, 200), (230, 30, 40)

    layout = {'workshop': {
        'moves': ws_moves(grid([392, 516], 46, 30, 120, 26, 4), grid([392, 516], 110, 36, 120, 30, 8),
                          [(400, 254, 104, 58), (524, 254, 104, 58), (396, 318, 112, 40), (524, 316, 104, 58)],
                          (6, 46, 378, 300), (0, 352, 360, 128), (362, 370, 24, 36), (362, 440, 24, 36),
                          (392, 384, 120, 44), (516, 384, 120, 44), (580, 8, 56, 24), (526, 436, 110, 34)),
        'wide': ws_moves(grid([590, 722], 46, 32, 124, 28, 4), grid([590, 722], 116, 40, 124, 32, 8),
                         [(600, 280, 104, 66), (732, 280, 104, 66), (596, 350, 112, 46), (732, 348, 104, 66)],
                         (10, 48, 566, 306), (0, 358, 548, 122), (552, 370, 24, 40), (552, 432, 24, 40),
                         (590, 420, 124, 52), (722, 420, 124, 52), (792, 8, 56, 24), (500, 6, 110, 34)),
    }}

    def texture(self, w, h):
        im = Image.new('RGB', (w, h), (255, 236, 150))
        d = ImageDraw.Draw(im)
        st = 7 * S
        for y in range(0, h, st):
            off = st // 2 if (y // st) % 2 else 0
            for x in range(off, w, st):
                d.ellipse((x - 1.4 * S, y - 1.4 * S, x + 1.4 * S, y + 1.4 * S), fill=(246, 178, 70))
        return im

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        W = img.width
        d.rectangle((0, 0, W, 39 * S), fill=self.BLUE)
        d.rectangle((0, 38 * S, W, 41 * S), fill=(0, 0, 0))
        f = font(self.BANG, 30)
        for dx, dy in [(-2, 0), (2, 0), (0, -2), (0, 2), (3, 3)]:
            d.text((10 * S + dx * S, 2 * S + dy * S), 'GEARHEAD GARAGE!', font=f, fill=(0, 0, 0))
        d.text((10 * S, 2 * S), 'GEARHEAD GARAGE!', font=f, fill=self.YEL)
        mech_label(d, 'STARRING:', font(self.BANG, 13), (255, 255, 255))
        x1 = W - 70 * S if W > 2600 else 574 * S  # leave room for Exit, which this layout puts top right
        tb = (x1 - 150 * S, 4 * S, x1, 34 * S)
        text_c(d, tb, title + '!', fit_font(d, title + '!', self.BANG, 26, 146 * S, 28 * S), (255, 255, 255), (0, 0, 0), 2)

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=self.BLUE)
        d.rectangle((0, y1, x1, y1 + 3 * S), fill=(0, 0, 0))
        f = fit_font(d, 'GEARHEAD GARAGE!', self.BANG, 56, x1 - CREST_W - 30 * S, 64 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE!', f, self.YEL, (0, 0, 0), 3)

    card = (255, 252, 240)

    def card_frame(self, img, d, b):
        d.rectangle(b, outline=(0, 0, 0), width=2 * S)

    def layout_frame(self, img, d, kind, b):
        x0, y0, x1, y1 = b
        d.rectangle((x0 - 2 * S, y0 - 2 * S, x1 + 7 * S, y1 + 7 * S), fill=(0, 0, 0))  # panel border + drop shadow
        d.rectangle((x0 - 4 * S, y0 - 4 * S, x1 + 3 * S, y1 + 3 * S), outline=(0, 0, 0), width=3 * S)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        tail = min(6 * S, (y1 - y0) // 4)
        body = (x0 + S, y0 + S, x1 - S, y1 - tail)
        r = (body[3] - body[1]) / 2
        d.polygon([(x0 + 12 * S, body[3] - 2 * S), (x0 + 22 * S, body[3] - 2 * S), (x0 + 8 * S, y1)], fill=(0, 0, 0))
        d.rounded_rectangle(body, r, fill=self.YEL if pressed else (255, 255, 255), outline=(0, 0, 0), width=2 * S)
        d.polygon([(x0 + 13 * S, body[3] - 3 * S), (x0 + 20 * S, body[3] - 3 * S), (x0 + 10 * S, y1 - 2 * S)],
                  fill=self.YEL if pressed else (255, 255, 255))
        if label:
            t, f = label_fit(d, label.upper(), self.BANG, 16, body, 12 * S, 4 * S, 10)
            text_c(d, body, t, f, (0, 0, 0))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        d.rectangle(b, fill=self.YEL if selected else (255, 255, 255), outline=(0, 0, 0), width=2 * S)
        f = fit_font(d, label.upper(), self.BANG, 18, (x1 - x0) - 8 * S, (y1 - y0) - 4 * S)
        text_c(d, b, label.upper(), f, (0, 0, 0))

    def arrow(self, img, d, b, way, pressed):
        d.rectangle(b, fill=self.YEL if pressed else (255, 255, 255), outline=(0, 0, 0), width=2 * S)
        d.polygon(arrow_poly(b, way, 4 * S), fill=(0, 0, 0))

    def square(self, img, d, b, which):
        fill = (60, 200, 70) if which == 'repair' else self.RED
        burst(d, b, fill, spikes=11 if which == 'repair' else 14)
        t = 'FIX!' if which == 'repair' else 'KRUNCH!'
        x0, y0, x1, y1 = b
        f = fit_font(d, t, self.BANG, 26, (x1 - x0) * 0.62, (y1 - y0) * 0.6)
        text_c(d, b, t, f, self.YEL if which == 'scrap' else (255, 255, 255), (0, 0, 0), 1.5)


TOY_COLS = [(236, 110, 20), (20, 150, 210), (130, 80, 220), (30, 160, 80), (226, 60, 130), (220, 160, 0)]


class Toy(Style):
    """17. Toy garage: chunky plastic pills in bright colors, rounded everything, a toy-box roof over the view."""
    click = 'squeak'
    pointer = ((255, 130, 30), (255, 255, 255))
    id, name = 'toy', 'Toy Box'
    unlock = 'santa'
    accent = (255, 214, 30)
    contrast = 0.55
    card_pair = ((250, 200, 40), (28, 48, 110))  # pop-up cards: edge, fill
    grunge, kclamp = 0.3, (0.75, 1.3)  # a clean fill: the old concrete's patches stay faint
    text_light = (255, 255, 255)
    F = 'Fredoka.ttf'
    paper, ink = (255, 252, 240), (40, 90, 200)
    _n = 0

    layout = {'workshop': {
        'moves': ws_moves([(6, 46 + i * 28, 112, 25) for i in range(4)], [(6, 162 + i * 28, 112, 25) for i in range(8)],
                          [(538, 46, 98, 70), (538, 118, 98, 70), (534, 190, 104, 44), (538, 236, 98, 70)],
                          (124, 46, 382, 272), (122, 326, 384, 126), (508, 334, 22, 40), (508, 408, 22, 40),
                          (538, 316, 98, 52), (538, 374, 98, 52), (580, 8, 56, 24), (526, 436, 110, 34)),
        'wide': ws_moves([(8, 48 + i * 34, 142, 30) for i in range(4)], [(8, 190 + i * 32, 142, 28) for i in range(8)],
                         [(712, 46, 112, 80), (712, 130, 112, 80), (704, 214, 128, 50), (712, 268, 112, 80)],
                         (162, 72, 520, 296), (162, 378, 500, 98), (666, 380, 22, 44), (666, 430, 22, 44),
                         (696, 356, 150, 54), (696, 416, 150, 54), (792, 8, 56, 24), (510, 4, 110, 34)),
    }}

    def texture(self, w, h):
        return noise(w, h, 4, (96, 196, 104), blur=1)

    def color(self, label):
        return TOY_COLS[sum(map(ord, label or 'x')) % len(TOY_COLS)]

    def pill(self, d, b, col, r=None):
        x0, y0, x1, y1 = b
        r = (y1 - y0) / 2 if r is None else r
        d.rounded_rectangle((x0, y0 + 2 * S, x1, y1), r, fill=tuple(max(0, c - 60) for c in col))  # its shadow
        d.rounded_rectangle((x0, y0, x1, y1 - 2 * S), r, fill=col)
        d.rounded_rectangle((x0 + 6 * S, y0 + 2 * S, x1 - 6 * S, y0 + (y1 - y0) * 0.28), r, fill=tuple(min(255, c + 30) for c in col))

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        W = img.width
        d.rectangle((0, 0, W, 40 * S), fill=(110, 180, 250))
        self.pill(d, (6 * S, 4 * S, 210 * S, 34 * S), (230, 50, 50))
        text_c(d, (6 * S, 4 * S, 210 * S, 32 * S), 'Gearhead Garage', fit_font(d, 'Gearhead Garage', self.F, 22, 190 * S, 24 * S), (255, 255, 255))
        mech_label(d, 'Mechanic', font(self.F, 14), (30, 70, 150))
        # right of the mechanic's name (the game writes it from x 388); the Workshop keeps room for its Exit pill
        x1 = W - 70 * S if W > 2600 else (574 if title.upper() == 'WORKSHOP' else 636) * S
        tb = (x1 - (150 if W > 2600 else 94 if title.upper() == 'WORKSHOP' else 118) * S, 5 * S, x1, 33 * S)
        self.pill(d, tb, (250, 200, 40))
        text_c(d, (tb[0], tb[1], tb[2], tb[3] - 2 * S), title.title(), fit_font(d, title.title(), self.F, 20, 136 * S, 22 * S), (120, 70, 0))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, x1, y1), fill=(110, 180, 250))
        self.pill(d, (CREST_W, 14 * S, x1 - 14 * S, y1 - 12 * S), (230, 50, 50))
        f = fit_font(d, 'Gearhead Garage', self.F, 40, x1 - CREST_W - 50 * S, 50 * S)
        text_c(d, (CREST_W, 14 * S, x1 - 14 * S, y1 - 14 * S), 'Gearhead Garage', f, (255, 255, 255))

    card = (255, 255, 255)

    card_round = 10 * S

    def card_frame(self, img, d, b):
        d.rounded_rectangle(b, 10 * S, outline=(250, 200, 40), width=3 * S)

    def layout_frame(self, img, d, kind, b):
        x0, y0, x1, y1 = b
        if kind == 'view':
            d.rounded_rectangle((x0 - 6 * S, y0 - 6 * S, x1 + 6 * S, y1 + 6 * S), 10 * S, fill=(230, 50, 50))
            if y0 > 60 * S:  # room above it (the 16:9 design): a toy-box roof
                d.polygon([(x0 - 10 * S, y0 - 4 * S), ((x0 + x1) / 2, 42 * S), (x1 + 10 * S, y0 - 4 * S)], fill=(250, 200, 40))
        else:
            d.rounded_rectangle((x0 - 5 * S, y0 - 3 * S, x1 + 5 * S, y1 + 3 * S), 10 * S, fill=(250, 200, 40))

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        col = self.color(label)
        if pressed:
            col = tuple(max(0, c - 40) for c in col)
        self.pill(d, b, col)
        if label:
            t, f = label_fit(d, label.title(), self.F, 14, (x0, y0, x1, y1 - 2 * S), 10 * S, 4 * S, 11)
            text_c(d, (x0, y0, x1, y1 - 2 * S), t, f, (255, 255, 255), tuple(max(0, c - 110) for c in col))

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        self.pill(d, b, (250, 200, 40) if selected else (250, 250, 250))
        lab = label.title()
        f = fit_font(d, lab, self.F, 17, (x1 - x0) - 12 * S, (y1 - y0) - 6 * S)
        text_c(d, (x0, y0, x1, y1 - 2 * S), lab, f, (110, 70, 0) if selected else (90, 90, 110))

    def arrow(self, img, d, b, way, pressed):
        x0, y0, x1, y1 = b
        d.rounded_rectangle(b, min(x1 - x0, y1 - y0) / 2, fill=(230, 230, 230) if pressed else (255, 255, 255))
        d.polygon(arrow_poly(b, way, 5 * S), fill=(40, 120, 220))

    def square(self, img, d, b, which):
        col = (60, 200, 110) if which == 'repair' else (240, 70, 70)
        self.pill(d, b, col, 14 * S)
        t = 'Fix it!' if which == 'repair' else 'Toss it!'
        x0, y0, x1, y1 = b
        text_c(d, (x0, y0, x1, y1 - 2 * S), t, fit_font(d, t, self.F, 22, (x1 - x0) - 12 * S, (y1 - y0) - 12 * S), (255, 255, 255))



class Midnight(Steel):
    """12. Midnight Shift (shop growth U10): night-shift steel, deep blue plates and neon-blue stencil. Opens with
    three secret badges found."""
    id, name = 'midnight', 'Midnight Shift'
    unlock = 'secrets3'
    accent = (90, 200, 255)
    click = 'clank'
    pointer = ((90, 200, 255), (14, 18, 34))
    PLATE, PRESS, TAB = (44, 70, 128), (32, 52, 98), (40, 44, 60)
    INK, GLOW = (210, 236, 255), (16, 22, 44)

    def texture(self, w, h):
        im = noise(w, h, 9, (30, 34, 50), streak=True)
        d = ImageDraw.Draw(im)
        for y in range(0, h, 120 * S):
            d.line([(0, y), (w, y)], fill=(20, 24, 38), width=S)
        return im

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 38 * S), fill=(12, 14, 26))
        d.rectangle((0, 37 * S, img.width, 39 * S), fill=self.accent)
        f = font(self.STENCIL, 24)
        d.text((8 * S, 4 * S), 'GEARHEAD GARAGE', font=f, fill=(6, 10, 30))
        d.text((7 * S, 3 * S), 'GEARHEAD GARAGE', font=f, fill=self.accent)
        fm = font('Oswald.ttf', 10)
        l, t, r, bt = d.textbbox((0, 0), 'MECHANIC:', font=fm)
        d.text((388 * S - (r - l) - 4 * S, 8 * S), 'MECHANIC:', font=fm, fill=(130, 150, 180))
        text_c(d, (470 * S, 0, 636 * S, 38 * S), title, fit_font(d, title, self.STENCIL, 26, 160 * S, 34 * S), (70, 110, 170))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        self.steel(img, (0, 0, x1, y1), (34, 40, 62))
        d = ImageDraw.Draw(img)
        d.rectangle((0, y1, x1, y1 + 2 * S), fill=self.accent)
        f = fit_font(d, 'GEARHEAD GARAGE', self.STENCIL, 38, x1 - CREST_W - 30 * S, 50 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE', f, self.accent, (6, 10, 30), off=1.5)

    def plate(self, img, d, b, label, pressed):
        x0, y0, x1, y1 = b
        self.steel(img, (x0, y0, x1, y1), self.PRESS if pressed else self.PLATE)
        if label:
            off = S if pressed else 0
            t, f = label_fit(d, label.upper(), self.STENCIL, 12, b, 10 * S, 6 * S)
            text_c(d, (x0 + off, y0 + off, x1 + off, y1 + off), t, f, self.INK, self.GLOW)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        self.steel(img, b, self.PLATE if selected else self.TAB)
        f = fit_font(d, label.upper(), self.STENCIL, 17, (x1 - x0) - 8 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, self.INK if selected else (120, 140, 170), self.GLOW)

    def arrow(self, img, d, b, way, pressed):
        self.steel(img, b, self.PRESS if pressed else self.PLATE)
        d.polygon(arrow_poly(b, way, 4 * S), fill=self.INK)


class OwnersGold(Midnight):
    """13. Owner's Gold (shop growth K2/U10): green leather and gold leaf, the Owner crest colors. Opens once any
    career on this computer beats Owner mode."""
    id, name = 'owner', "Owner's Gold"
    unlock = 'owner'
    accent = (222, 182, 70)
    pointer = ((222, 182, 70), (20, 40, 28))
    PLATE, PRESS, TAB = (196, 156, 52), (160, 126, 40), (36, 66, 48)
    INK, GLOW = (34, 28, 10), (246, 224, 150)

    def texture(self, w, h):
        return noise(w, h, 7, (26, 58, 40), blur=1.2)

    def header(self, img, title):
        d = ImageDraw.Draw(img)
        d.rectangle((0, 0, img.width, 38 * S), fill=(14, 36, 24))
        d.rectangle((0, 35 * S, img.width, 39 * S), fill=self.accent)
        d.rectangle((0, 36 * S, img.width, 37 * S), fill=(120, 90, 20))
        f = font(self.STENCIL, 24)
        d.text((8 * S, 4 * S), 'GEARHEAD GARAGE', font=f, fill=(8, 20, 12))
        d.text((7 * S, 3 * S), 'GEARHEAD GARAGE', font=f, fill=self.accent)
        fm = font('Oswald.ttf', 10)
        l, t, r, bt = d.textbbox((0, 0), 'MECHANIC:', font=fm)
        d.text((388 * S - (r - l) - 4 * S, 8 * S), 'MECHANIC:', font=fm, fill=(170, 160, 120))
        text_c(d, (470 * S, 0, 636 * S, 38 * S), title, fit_font(d, title, self.STENCIL, 26, 160 * S, 34 * S), (150, 126, 60))

    def signin_header(self, img):
        x1, y1 = 400 * S, 93 * S
        self.steel(img, (0, 0, x1, y1), (30, 66, 46))
        d = ImageDraw.Draw(img)
        d.rectangle((0, y1, x1, y1 + 2 * S), fill=self.accent)
        f = fit_font(d, 'GEARHEAD GARAGE', self.STENCIL, 38, x1 - CREST_W - 30 * S, 50 * S)
        text_c(d, (CREST_W, 0, x1, y1), 'GEARHEAD GARAGE', f, self.accent, (8, 20, 12), off=1.5)

    def tab(self, img, d, b, label, selected):
        x0, y0, x1, y1 = b
        self.steel(img, b, self.PLATE if selected else self.TAB)
        f = fit_font(d, label.upper(), self.STENCIL, 17, (x1 - x0) - 8 * S, (y1 - y0) - 6 * S)
        text_c(d, b, label.upper(), f, self.INK if selected else (200, 180, 110), self.GLOW if selected else (10, 24, 16))

ALL = [Steel(), Hazard(), Pegboard(), HotRod(), Fifties(), Chrome(), Blueprint(), Garage(), Comic(), Arcade(), Toy(), Midnight(), OwnersGold()]


_crest = None


def signin_crest(img, y1=93 * S):
    """The Gearhead Garage: Overhauled crest (tools/make_intro_art.py) at the left end of the sign-in title plate."""
    global _crest
    if _crest is None:
        import importlib.util, tempfile
        spec = importlib.util.spec_from_file_location('make_intro_art', os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'make_intro_art.py'))
        mia = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mia)
        with tempfile.TemporaryDirectory() as tmp:
            mia.main(tmp, crest_only=True)
            _crest = Image.open(os.path.join(tmp, 'intro', 'crest.png')).convert('RGBA')
            _crest.load()
    h = int(y1 - 6 * S)
    w = int(_crest.width * h / _crest.height)
    if w > CREST_W - 8 * S:
        w = CREST_W - 8 * S
        h = int(_crest.height * w / _crest.width)
    c = _crest.resize((w, h), Image.LANCZOS)
    img.alpha_composite(c, (int((CREST_W - w) / 2), int((y1 - h) / 2))) if img.mode == 'RGBA' else img.paste(c, (int((CREST_W - w) / 2), int((y1 - h) / 2)), c)
