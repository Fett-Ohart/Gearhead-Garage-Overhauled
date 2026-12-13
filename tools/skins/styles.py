"""The UI style kits for make_skins.py. Each style draws its texture, header, plates, tabs and arrows at 4x.

A style is close to the mockup Fett picked on the style page (gearhead-rebuild-builds/ui-overhaul/skin_*.png).
"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 4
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
    if f.size >= min_size * S or ' ' not in text:
        return text, f
    words = text.split(' ')
    best = None
    for i in range(1, len(words)):
        t = ' '.join(words[:i]) + '\n' + ' '.join(words[i:])
        f2 = fit_font(d, t, name, size, (x1 - x0) - pad_x, (y1 - y0) - pad_y)
        if not best or f2.size > best[1].size:
            best = (t, f2)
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
        f = fit_font(d, 'GEARHEAD GARAGE', self.STENCIL, 38, x1 - 30 * S, 50 * S)
        text_c(d, (0, 0, x1, y1), 'GEARHEAD GARAGE', f, self.accent, (20, 16, 6), off=1.5)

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


ALL = [Steel()]
