"""Textures for the INTERIOR tab parts (tools/parts/interior.py and the new cars' pieces): gauge faces, radios,
carpet, headliner, door cards and seat covers, drawn like the original car textures (small, soft shading baked in,
no fine print). Written next to a kit's parts.gltf, or into a model's picture folder. Each returns its file name."""
import math
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

rng = np.random.default_rng(11)


def _save(img, out, name):
    img.save(os.path.join(out, name))
    return name


def _noise(a, s):
    return a + rng.normal(0, s, a.shape[:2] + (1,))


def gauge(out, name='int_gauge.png', face=(18, 18, 20), mark=(225, 225, 215), needle=(240, 110, 30), ring=None):
    """One round dial: ticks round 270 degrees, a needle at about a third, a small hub. ring: a bezel colour."""
    S = 64
    img = Image.new('RGB', (S, S), face)
    d = ImageDraw.Draw(img)
    c = S / 2
    if ring:
        d.ellipse((1, 1, S - 2, S - 2), outline=ring, width=4)
    for i in range(11):
        a = math.radians(135 + 27 * i)
        r0, r1 = (19 if i % 2 == 0 else 22), 26
        d.line((c + r0 * math.cos(a), c + r0 * math.sin(a), c + r1 * math.cos(a), c + r1 * math.sin(a)), fill=mark,
               width=2 if i % 2 == 0 else 1)
    a = math.radians(135 + 27 * 3.4)
    d.line((c, c, c + 21 * math.cos(a), c + 21 * math.sin(a)), fill=needle, width=2)
    d.ellipse((c - 3, c - 3, c + 3, c + 3), fill=(60, 60, 62))
    img = img.filter(ImageFilter.GaussianBlur(0.35))
    return _save(img, out, name)


def gauge_white(out):
    return gauge(out, 'int_gauge_white.png', face=(236, 234, 226), mark=(20, 20, 22), needle=(210, 30, 20), ring=(200, 202, 208))


def cluster(out, name='int_cluster.png', face=(14, 14, 16), mark=(220, 220, 210), needle=(240, 110, 30), n=2):
    """A strip of n dials side by side on a dark panel (the stock gauge cluster's face), 128 x 64."""
    W, H = 64 * n, 64
    img = Image.new('RGB', (W, H), (34, 34, 36))
    for k in range(n):
        tmp = os.path.join(out, '_tmp_dial.png')
        gauge(out, '_tmp_dial.png', face=face, mark=mark, needle=needle)
        dial = Image.open(tmp).resize((56, 56))
        mask = Image.new('L', (56, 56), 0)
        ImageDraw.Draw(mask).ellipse((0, 0, 55, 55), fill=255)
        img.paste(dial, (k * 64 + 4, 4), mask)
        os.remove(tmp)
    return _save(img, out, name)


def radio(out):
    """The stock radio: a chrome face, a long tuning window with a red pointer, two knobs, push buttons."""
    W, H = 128, 48
    a = np.zeros((H, W, 3), np.float32)
    for y in range(H):
        a[y] = np.array([196, 198, 204]) - 50 * abs(y / H - 0.35)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    d.rectangle((28, 8, 100, 24), fill=(222, 210, 160), outline=(80, 80, 84))
    for x in range(32, 98, 6):
        d.line((x, 18, x, 23), fill=(60, 50, 40))
    d.line((58, 9, 58, 23), fill=(200, 30, 20), width=2)
    for cx in (12, 116):
        d.ellipse((cx - 9, 15, cx + 9, 33), fill=(40, 40, 42), outline=(140, 140, 146))
    for i in range(5):
        x = 34 + i * 13
        d.rectangle((x, 30, x + 9, 40), fill=(240, 240, 244), outline=(90, 90, 96))
    return _save(img.filter(ImageFilter.GaussianBlur(0.3)), out, 'int_radio.png')


def head_unit(out):
    """The custom stereo: a black head unit with a glowing blue display, a big volume knob and a disc slot."""
    W, H = 128, 48
    img = Image.new('RGB', (W, H), (22, 22, 26))
    d = ImageDraw.Draw(img)
    d.rectangle((1, 1, W - 2, H - 2), outline=(70, 70, 78))
    d.rectangle((40, 9, 110, 27), fill=(30, 110, 230))
    for i in range(10):  # equaliser bars
        h = int(4 + 9 * abs(math.sin(i * 1.7)))
        d.rectangle((44 + i * 6, 25 - h, 47 + i * 6, 25), fill=(170, 230, 255))
    d.rectangle((40, 33, 110, 36), fill=(8, 8, 10))           # disc slot
    d.ellipse((7, 10, 33, 36), fill=(46, 46, 52), outline=(150, 150, 160))
    d.ellipse((17, 14, 21, 18), fill=(120, 200, 255))
    for i in range(6):
        d.rectangle((40 + i * 12, 39, 48 + i * 12, 44), fill=(60, 60, 68))
    return _save(img.filter(ImageFilter.GaussianBlur(0.3)), out, 'int_headunit.png')


def carpet(out, name='int_carpet.png', base=(52, 46, 42), s=14, size=64):
    a = np.zeros((size, size, 3), np.float32) + base
    a = _noise(a, s)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.5))
    return _save(img, out, name)


def plush(out, name='int_plush.png', size=64):
    """Deep red shag: coarse tufts with dark gaps."""
    a = np.zeros((size, size, 3), np.float32) + (150, 24, 30)
    a = _noise(a, 26)
    a[rng.random((size, size)) < 0.12] *= 0.45
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))
    return _save(img, out, name)


def carpet_wide(out):
    """Carpet for a whole floor in one picture (Model Creator pieces): finer grain."""
    return carpet(out, 'int_carpet_wide.png', size=256)


def plush_wide(out):
    return plush(out, 'int_plush_wide.png', size=256)


def headliner(out, base=(186, 182, 170)):
    """Perforated cloth headliner with soft bows (the ribs that hold it up)."""
    a = np.zeros((64, 64, 3), np.float32) + base
    for x in range(0, 64, 16):
        a[:, x:x + 2] *= 0.86
    for y in range(2, 64, 4):
        for x in range(2 + (y // 4 % 2) * 2, 64, 4):
            a[y, x] *= 0.75
    a = _noise(a, 3)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_headliner.png')


def suede(out):
    """Black suede with a diamond stitch: the custom headliner."""
    a = np.zeros((64, 64, 3), np.float32) + (36, 34, 36)
    a = _noise(a, 4)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    for k in range(-64, 128, 16):
        d.line((k, 0, k + 64, 64), fill=(120, 30, 34))
        d.line((k, 64, k + 64, 0), fill=(120, 30, 34))
    return _save(img, out, 'int_suede.png')


def door_card(out, base=(48, 46, 46)):
    """Stock door card: a smooth upper band, pleated lower half, a chrome strip between."""
    a = np.zeros((64, 64, 3), np.float32) + base
    for y in range(34, 64):
        t = (y - 34) % 10 / 10.0
        a[y] *= 0.85 + 0.25 * max(0, 1 - abs(t - 0.4) * 3)
    a[30:33] = (190, 192, 198)
    a = _noise(a, 2)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_doorcard.png')


def tuck_roll(out, name='int_tuckroll.png', base=(132, 18, 22), shine=(205, 64, 62), line=(52, 6, 8), rolls=4):
    """Tuck and roll: fat rolls with a bright highlight and deep seams (custom door panels, seat covers). rolls:
    how many across the picture (pieces that wear one picture over the whole face need more)."""
    W = 16 * rolls
    a = np.zeros((64, W, 3), np.float32)
    for x in range(W):
        t = (x % 16) / 16.0
        c = np.array(base) + (np.array(shine) - np.array(base)) * max(0, 1 - abs(t - 0.45) * 2.6)
        if x % 16 in (0, 15): c = np.array(line)
        a[:, x] = c
    a = _noise(a, 2)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, name)


def tuck_roll_panel(out):
    """Tuck and roll for a whole door panel in one picture (Model Creator pieces): 14 rolls, a chrome band on top."""
    name = tuck_roll(out, 'int_tuckroll_panel.png', rolls=14)
    img = Image.open(os.path.join(out, name))
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, img.width, 6), fill=(196, 198, 204))
    d.line((0, 7, img.width, 7), fill=(60, 60, 64))
    return _save(img, out, name)


def tuck_roll_seat(out):
    return tuck_roll(out, 'int_tuckroll_seat.png', rolls=7)


def sheepskin(out):
    """Cream sheepskin: soft lumpy wool."""
    n = rng.normal(0, 1, (16, 16))
    big = np.array(Image.fromarray(((n - n.min()) / (n.max() - n.min()) * 255).astype(np.uint8)).resize((64, 64), Image.BICUBIC), np.float32) / 255
    a = np.zeros((64, 64, 3), np.float32) + (228, 214, 186)
    a *= (0.82 + 0.22 * big)[..., None]
    a = _noise(a, 6)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))
    return _save(img, out, 'int_sheepskin.png')


def saddle_blanket(out):
    """A woven saddle blanket: bold stripes and a stepped diamond band (red, cream, black, turquoise)."""
    W = 64
    a = np.zeros((W, W, 3), np.float32)
    bands = [(170, 40, 30)] * 5 + [(236, 222, 190)] * 2 + [(30, 30, 34)] * 2 + [(40, 150, 150)] * 3 + [(236, 222, 190)] * 2 + \
            [(30, 30, 34)] * 2
    for y in range(W):
        a[y] = bands[(y // 2) % len(bands)]
    for y in range(22, 42):
        for x in range(W):
            if abs((x % 16) - 8) + abs(y - 32) < 7:
                a[y, x] = (236, 222, 190) if (abs((x % 16) - 8) + abs(y - 32)) % 3 else (30, 30, 34)
    a = _noise(a, 5)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_saddle.png')


def dash_vinyl(out, base=(40, 38, 38)):
    """Dash pad: grained vinyl."""
    a = np.zeros((64, 64, 3), np.float32) + base
    a = _noise(a, 5)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))
    return _save(img, out, 'int_dash.png')


def digital(out):
    """A race car's digital dash: dark screen, a shift-light bar and big numbers made of blocks."""
    W, H = 128, 48
    img = Image.new('RGB', (W, H), (10, 12, 14))
    d = ImageDraw.Draw(img)
    for i in range(12):
        col = (40, 220, 60) if i < 6 else (240, 200, 20) if i < 9 else (240, 40, 30)
        d.rectangle((8 + i * 9, 4, 14 + i * 9, 9), fill=col)
    for k, x in enumerate((46, 64)):  # a big gear number
        d.rectangle((x, 16, x + 12, 18), fill=(250, 250, 250))
        d.rectangle((x + 10, 16, x + 12, 40), fill=(250, 250, 250))
        if k == 0:
            d.rectangle((x, 27, x + 12, 29), fill=(250, 250, 250))
    d.rectangle((90, 22, 120, 34), outline=(120, 200, 255))
    d.rectangle((8, 22, 38, 34), outline=(120, 200, 255))
    return _save(img, out, 'int_digital.png')


def rubber_mat(out):
    """A black rubber floor mat: raised ribs across it and a plain border (open vehicles, side-by-sides and buggies)."""
    W = 64
    a = np.zeros((W, W, 3), np.float32) + (30, 30, 32)
    for y in range(6, W - 6):
        if (y // 3) % 2 == 0:
            a[y, 6:W - 6] = (46, 46, 49)
    a[:3, :], a[-3:, :], a[:, :3], a[:, -3:] = 20, 20, 20, 20
    a = _noise(a, 4)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_rubber_mat.png')


def camo(out):
    """Woodland camo cloth (side-by-side seat covers): soft blobs of olive, brown, tan and black."""
    W = 64
    a = np.zeros((W, W, 3), np.float32) + (96, 104, 60)
    for col, n, r in (((112, 84, 52), 9, 7), ((176, 160, 112), 7, 5), ((34, 34, 28), 8, 4)):
        for _ in range(n):
            cx, cy = rng.integers(0, W, 2)
            for y in range(W):
                for x in range(W):
                    dx, dy = min(abs(x - cx), W - abs(x - cx)), min(abs(y - cy), W - abs(y - cy))
                    if (dx / 1.6) ** 2 + dy ** 2 < r * r:
                        a[y, x] = col
    a = _noise(a, 6)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))
    return _save(img, out, 'int_camo.png')


def checker_mat(out):
    """Custom floor mat: black and white checks inside a black rubber border."""
    W = 64
    a = np.zeros((W, W, 3), np.float32) + (22, 22, 24)
    for y in range(5, W - 5):
        for x in range(5, W - 5):
            a[y, x] = (232, 232, 226) if ((x - 5) // 9 + (y - 5) // 9) % 2 else (24, 24, 26)
    a = _noise(a, 4)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_checker_mat.png')


def woodgrain(out):
    """Dash trim: warm walnut with long wavy grain lines (runs along u)."""
    W, H = 128, 32
    y = np.arange(H)[:, None].astype(np.float32)
    x = np.arange(W)[None, :].astype(np.float32)
    g = np.sin(y * 0.9 + 2.2 * np.sin(x * 0.045) + 0.6 * np.sin(x * 0.17 + y * 0.3))
    a = np.zeros((H, W, 3), np.float32) + (104, 58, 30)
    a *= (0.78 + 0.22 * g)[..., None]
    a = _noise(a, 4)
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.5))
    return _save(img, out, 'int_woodgrain.png')


def brushed_alu(out):
    """Dash trim for the 2000s cars: brushed aluminum, fine streaks along u."""
    W, H = 128, 32
    a = np.zeros((H, W, 3), np.float32) + (176, 178, 182)
    streak = rng.normal(0, 9, (H, 1))
    a += streak[..., None] if streak.ndim == 1 else streak[:, :, None]
    a = _noise(a, 3)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'int_brushed_alu.png')


ALL = (gauge, gauge_white, cluster, radio, head_unit, carpet, plush, carpet_wide, plush_wide, headliner, suede, door_card, tuck_roll, tuck_roll_panel,
       tuck_roll_seat, sheepskin,
       saddle_blanket, dash_vinyl, digital, rubber_mat, camo, checker_mat, woodgrain, brushed_alu)


def all_textures(out):
    os.makedirs(out, exist_ok=True)
    return {f.__name__: f(out) for f in ALL}


if __name__ == '__main__':
    import sys
    print(all_textures(sys.argv[1]))
