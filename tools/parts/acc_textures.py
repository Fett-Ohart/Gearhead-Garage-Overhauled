"""Pictures for the class accessories (tools/parts/accessories.py), drawn like the kit textures and the code-made
cars' art (tools/carmodels/art.py): soft supersampled edges, a little wear, bright cool chrome against near-black.
Each function draws one picture into `out` and returns its file name; all_textures(out) draws every one."""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

SS = 3
FONT = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "DejaVuSans-Bold.ttf"]


def _font(size):
    for f in FONT:
        try:
            return ImageFont.truetype(f, int(size))
        except OSError:
            continue
    return ImageFont.load_default()


def _rng(name):
    return np.random.default_rng(sum(ord(c) * (i + 1) for i, c in enumerate(name)))


def _save(img, out, name):
    img.save(os.path.join(out, name), optimize=True)
    return name


def _noise(a, name, amp):
    return np.clip(a + _rng(name).normal(0, amp, a.shape[:2] + (1,)), 0, 255)


def carbon(out):
    """2x2 twill carbon weave: dark tows with a soft sheen across each one."""
    n, t = 128, 16
    a = np.zeros((n, n, 3), np.float32)
    for y in range(n):
        for x in range(n):
            cell = ((x // t) + (y // t)) % 2
            u = (x % t) / t if cell else (y % t) / t
            sheen = math.sin(u * math.pi) ** 2
            base = 22 + 30 * sheen if cell else 16 + 22 * sheen
            a[y, x] = (base, base + 1, base + 4)
    return _save(Image.fromarray(_noise(a, 'carbon', 2).astype(np.uint8)), out, 'acc_carbon.png')


def liner(out):
    """Spray-on / drop-in bed liner: black rough speckle."""
    a = np.zeros((128, 128, 3), np.float32) + 30
    r = _rng('liner')
    a += r.normal(0, 9, (128, 128, 1))
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))
    a = np.asarray(img, np.float32) + r.normal(0, 5, (128, 128, 1))
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'acc_liner.png')


def tonneau(out):
    """Black leather-grain vinyl with a stitched seam band."""
    w = 128
    a = np.zeros((w, w, 3), np.float32) + 26
    a = _noise(a, 'tonneau', 5)
    img = Image.fromarray(a.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))
    d = ImageDraw.Draw(img)
    for y in (6, 122):
        for x in range(0, w, 6): d.line((x, y, x + 3, y), fill=(70, 70, 72))
    return _save(img, out, 'acc_tonneau.png')


def diamond(out):
    """Aluminium diamond plate (tread plate): raised lozenges catching the light."""
    w = 128 * SS
    img = Image.new('RGB', (w, w), (150, 154, 160))
    d = ImageDraw.Draw(img)
    s = 16 * SS
    for j in range(-1, 9):
        for i in range(-1, 9):
            cx, cy = i * s + (j % 2) * s // 2, j * s
            ang = 0.6 if (i + j) % 2 else -0.6
            dx, dy = math.cos(ang) * 6 * SS, math.sin(ang) * 6 * SS
            px, py = -math.sin(ang) * 1.6 * SS, math.cos(ang) * 1.6 * SS
            poly = [(cx - dx, cy - dy), (cx + px, cy + py), (cx + dx, cy + dy), (cx - px, cy - py)]
            d.polygon([(x + 1.2 * SS, y + 1.2 * SS) for x, y in poly], fill=(92, 95, 100))
            d.polygon(poly, fill=(214, 218, 224))
    img = img.resize((128, 128), Image.LANCZOS)
    a = _noise(np.asarray(img, np.float32), 'diamond', 3)
    return _save(Image.fromarray(a.astype(np.uint8)), out, 'acc_diamond.png')


def ribs(out):
    """Ribbed rubber step pad: dark ribs with a light top edge."""
    a = np.zeros((64, 64, 3), np.float32)
    for y in range(64):
        t = (y % 8) / 8
        v = 18 + 34 * max(0.0, math.sin(t * math.pi)) ** 3
        a[y] = (v, v, v + 1)
    return _save(Image.fromarray(_noise(a, 'ribs', 2).astype(np.uint8)), out, 'acc_ribs.png')


def led(out):
    """LED light bar lens: a row of bright cells in chrome reflector cups behind clear plastic."""
    w, h = 256 * SS, 32 * SS
    img = Image.new('RGB', (w, h), (36, 38, 42))
    d = ImageDraw.Draw(img)
    n = 16
    cw = w / n
    for i in range(n):
        x0 = i * cw
        d.rectangle((x0 + 2 * SS, 3 * SS, x0 + cw - 2 * SS, h - 3 * SS), fill=(120, 126, 136))
        cx, cy, r = x0 + cw / 2, h / 2, h * 0.32
        d.ellipse((cx - r * 1.4, cy - r * 1.4, cx + r * 1.4, cy + r * 1.4), fill=(200, 206, 216))
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(255, 254, 246))
    img = img.resize((256, 32), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.4))
    return _save(img, out, 'acc_led.png')


def amber(out):
    """Amber beacon dome: ribbed lens with the reflector glowing behind it."""
    w = 64 * SS
    img = Image.new('RGB', (w, w), (220, 120, 10))
    d = ImageDraw.Draw(img)
    for x in range(0, w, 6 * SS): d.rectangle((x, 0, x + 2 * SS, w), fill=(250, 170, 40))
    d.rectangle((0, w * 0.45, w, w * 0.6), fill=(255, 226, 140))
    img = img.resize((64, 64), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.5))
    return _save(img, out, 'acc_amber.png')


def lamp_cover(out):
    """Clip-on off-road lamp cover: black with a white sunburst and lettering, round."""
    w = 128 * SS
    img = Image.new('RGB', (w, w), (18, 18, 20))
    d = ImageDraw.Draw(img)
    c = w / 2
    d.ellipse((6 * SS, 6 * SS, w - 6 * SS, w - 6 * SS), fill=(14, 14, 16), outline=(70, 70, 74), width=3 * SS)
    for k in range(16):
        a = k * math.pi / 8
        d.polygon([(c + math.cos(a - 0.08) * 16 * SS, c + math.sin(a - 0.08) * 16 * SS),
                   (c + math.cos(a) * 46 * SS, c + math.sin(a) * 46 * SS),
                   (c + math.cos(a + 0.08) * 16 * SS, c + math.sin(a + 0.08) * 16 * SS)], fill=(236, 230, 210))
    d.ellipse((c - 15 * SS, c - 15 * SS, c + 15 * SS, c + 15 * SS), fill=(214, 160, 30))
    f = _font(13 * SS)
    d.text((c, c + 30 * SS), "GEARHEAD", font=f, fill=(240, 240, 240), anchor="mm")
    img = img.resize((128, 128), Image.LANCZOS)
    return _save(img, out, 'acc_lampcover.png')


def canvas(out):
    """Rooftop tent cover: grey-green canvas with welted seams and a zip line."""
    w = 128
    a = np.zeros((w, w, 3), np.float32) + (92, 98, 84)
    for y in range(w):
        a[y] *= 0.92 + 0.08 * math.sin(y * 0.9)
    a = _noise(a, 'canvas', 4)
    img = Image.fromarray(a.astype(np.uint8))
    d = ImageDraw.Draw(img)
    d.rectangle((0, 58, w, 62), fill=(44, 46, 42))
    for x in range(0, w, 4): d.line((x, 59, x + 2, 61), fill=(120, 124, 110))
    d.rectangle((0, 0, w, 3), fill=(36, 38, 34))
    d.rectangle((0, w - 4, w, w), fill=(36, 38, 34))
    return _save(img, out, 'acc_canvas.png')


def sidewall(out):
    """A spare tyre seen from the side: tread band outside, raised lettering, a steel wheel with a chrome cap."""
    w = 256 * SS
    img = Image.new('RGB', (w, w), (20, 20, 22))
    d = ImageDraw.Draw(img)
    c = w / 2
    for r, col in ((0.5, (26, 26, 28)), (0.47, (34, 34, 36)), (0.33, (24, 24, 26)), (0.31, (170, 172, 176)),
                   (0.27, (120, 122, 126)), (0.12, (210, 214, 222)), (0.08, (240, 244, 250))):
        d.ellipse((c - r * w, c - r * w, c + r * w, c + r * w), fill=col)
    for k in range(5):
        a = k * 2 * math.pi / 5
        x, y = c + math.cos(a) * 0.2 * w, c + math.sin(a) * 0.2 * w
        d.ellipse((x - 0.025 * w, y - 0.025 * w, x + 0.025 * w, y + 0.025 * w), fill=(40, 40, 44))
    f = _font(15 * SS)
    for k, ch in enumerate("ALL TERRAIN  T/A"):
        a = -math.pi * 0.85 + k * 0.11
        x, y = c + math.cos(a) * 0.4 * w, c + math.sin(a) * 0.4 * w
        d.text((x, y), ch, font=f, fill=(58, 58, 62), anchor="mm")
    img = img.resize((256, 256), Image.LANCZOS)
    return _save(img, out, 'acc_sidewall.png')


def tread(out):
    """Blocky all-terrain tread band (u around the tyre, v across it)."""
    w, h = 256, 64
    a = np.zeros((h, w, 3), np.float32) + 18
    for x in range(w):
        for y in range(h):
            blk = ((x // 16) + (1 if y > h / 2 else 0)) % 2
            if 4 < (x % 16) < 14 and 4 < y < h - 4 and abs(y - h / 2) > 2: a[y, x] = 40 if blk else 34
    return _save(Image.fromarray(_noise(a, 'tread', 2).astype(np.uint8)), out, 'acc_tread.png')


def gauges(out):
    """Two round gauge faces side by side (boost and oil): white marks, orange needle."""
    w, h = 128 * SS, 64 * SS
    img = Image.new('RGB', (w, h), (12, 12, 14))
    d = ImageDraw.Draw(img)
    f = _font(6 * SS)
    for i, label in enumerate(("BOOST", "OIL")):
        cx, cy, r = h / 2 + i * h, h / 2, h * 0.44
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(20, 20, 24), outline=(190, 196, 206), width=2 * SS)
        for k in range(11):
            a = math.radians(135 + k * 27)
            d.line((cx + math.cos(a) * r * 0.78, cy + math.sin(a) * r * 0.78, cx + math.cos(a) * r * 0.92,
                    cy + math.sin(a) * r * 0.92), fill=(236, 236, 236), width=2 * SS)
        a = math.radians(135 + 100 + i * 60)
        d.line((cx, cy, cx + math.cos(a) * r * 0.8, cy + math.sin(a) * r * 0.8), fill=(255, 120, 20), width=2 * SS)
        d.ellipse((cx - 3 * SS, cy - 3 * SS, cx + 3 * SS, cy + 3 * SS), fill=(90, 90, 96))
        d.text((cx, cy + r * 0.45), label, font=f, fill=(200, 200, 200), anchor="mm")
    img = img.resize((128, 64), Image.LANCZOS)
    return _save(img, out, 'acc_gauges.png')


def cb_face(out):
    """CB radio face plate: channel display, knobs and the brand."""
    w, h = 128 * SS, 40 * SS
    img = Image.new('RGB', (w, h), (30, 31, 34))
    d = ImageDraw.Draw(img)
    d.rectangle((4 * SS, 4 * SS, w - 4 * SS, h - 4 * SS), outline=(140, 144, 150), width=SS)
    d.rectangle((48 * SS, 10 * SS, 80 * SS, 26 * SS), fill=(12, 20, 12))
    d.text((64 * SS, 18 * SS), "19", font=_font(13 * SS), fill=(255, 90, 40), anchor="mm")
    for x in (16, 32, 96, 112):
        d.ellipse(((x - 6) * SS, 12 * SS, (x + 6) * SS, 24 * SS), fill=(70, 72, 76), outline=(190, 194, 200), width=SS)
    d.text((64 * SS, 33 * SS), "GEARHEAD 40CH", font=_font(6 * SS), fill=(200, 200, 204), anchor="mm")
    img = img.resize((128, 40), Image.LANCZOS)
    return _save(img, out, 'acc_cbface.png')


def wood(out):
    """Wood steering wheel rim: warm laminated grain."""
    w = 128
    r = _rng('wood')
    a = np.zeros((w, w, 3), np.float32)
    for y in range(w):
        g = 0.5 + 0.5 * math.sin(y * 0.35 + math.sin(y * 0.07) * 3)
        a[y] = np.array((118, 62, 26)) * (0.8 + 0.25 * g)
    a += r.normal(0, 4, (w, w, 1))
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))
    return _save(img, out, 'acc_wood.png')


def leather(out):
    """Black perforated leather with a red stitch line (steering wheels, the pod's pillar cover)."""
    w = 64
    a = _noise(np.zeros((w, w, 3), np.float32) + 28, 'leather', 4)
    img = Image.fromarray(a.astype(np.uint8))
    d = ImageDraw.Draw(img)
    for y in range(2, w, 6):
        for x in range(2 + (y // 6 % 2) * 3, w, 6): d.point((x, y), fill=(10, 10, 10))
    for y in range(0, w, 4): d.line((31, y, 32, y + 2), fill=(190, 30, 30))
    return _save(img, out, 'acc_leather.png')


def eight_ball(out):
    """The 8-ball shift knob: black with the white 8 roundel on top (sphere u around, v from the top)."""
    w = 128 * SS
    img = Image.new('RGB', (w, w // 2), (10, 10, 12))
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w, 10 * SS), fill=(238, 236, 230))
    d.text((w / 4, 4.6 * SS), "8", font=_font(9 * SS), fill=(10, 10, 12), anchor="mm")
    d.text((3 * w / 4, 4.6 * SS), "8", font=_font(9 * SS), fill=(10, 10, 12), anchor="mm")
    img = img.resize((128, 64), Image.LANCZOS)
    return _save(img, out, 'acc_8ball.png')


def webbing(out):
    """Racing harness webbing: red with black edges and a stitch box."""
    a = np.zeros((32, 32, 3), np.float32) + (176, 22, 22)
    a[:, :3] = (20, 20, 20)
    a[:, -3:] = (20, 20, 20)
    return _save(Image.fromarray(_noise(a, 'webbing', 4).astype(np.uint8)), out, 'acc_webbing.png')


def suede(out):
    """Racing seat cloth: dark suede centre with a grey logo band."""
    w = 64
    a = _noise(np.zeros((w, w, 3), np.float32) + (38, 38, 42), 'suede', 3)
    a[28:36] = (96, 98, 104)
    return _save(Image.fromarray(a.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.5)), out, 'acc_suede.png')


def mudflap(out):
    """Mud flap: black rubber, chrome bar across the top, white GEARHEAD script low down."""
    w, h = 64 * SS, 96 * SS
    img = Image.new('RGB', (w, h), (22, 22, 24))
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w, 12 * SS), fill=(216, 222, 230))
    d.rectangle((0, 10 * SS, w, 12 * SS), fill=(110, 114, 122))
    d.text((w / 2, h * 0.7), "GEARHEAD", font=_font(9 * SS), fill=(232, 232, 232), anchor="mm")
    img = img.resize((64, 96), Image.LANCZOS)
    return _save(img, out, 'acc_mudflap.png')


def bra(out):
    """Hood bra: black textured vinyl with a stitched hem line near the edges."""
    w = 128
    a = _noise(np.zeros((w, w, 3), np.float32) + 20, 'bra', 4)
    img = Image.fromarray(a.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))
    d = ImageDraw.Draw(img)
    for y in range(0, w, 5): d.line((6, y, 6, y + 2), fill=(64, 64, 66))
    return _save(img, out, 'acc_bra.png')


def kayak(out):
    """Kayak deck: bright orange with a darker seam line and bungee crosses (u along, v across)."""
    w, h = 256, 64
    a = np.zeros((h, w, 3), np.float32) + (236, 110, 24)
    a[30:34] = (170, 70, 16)
    img = Image.fromarray(_noise(a, 'kayak', 3).astype(np.uint8))
    d = ImageDraw.Draw(img)
    for x0 in (40, 200):
        d.line((x0 - 14, 12, x0 + 14, 52), fill=(20, 20, 20), width=2)
        d.line((x0 - 14, 52, x0 + 14, 12), fill=(20, 20, 20), width=2)
    return _save(img, out, 'acc_kayak.png')


ALL = (carbon, liner, tonneau, diamond, ribs, led, amber, lamp_cover, canvas, sidewall, tread, gauges, cb_face, wood,
       leather, eight_ball, webbing, suede, mudflap, bra, kayak)


def all_textures(out):
    os.makedirs(out, exist_ok=True)
    return {f.__name__: f(out) for f in ALL}
