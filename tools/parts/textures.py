"""Small textures for the parts kit, drawn in the style of the original car textures (low detail, soft shading
baked in). Written next to the kit's parts.gltf. Each returns its file name."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

rng = np.random.default_rng(7)


def _save(img, out, name):
    img.save(os.path.join(out, name))
    return name


def radiator_core(out):
    a = np.zeros((64, 64, 3), np.float32)
    a[:] = (52, 54, 52)
    a[:, ::2] = (30, 31, 30)                   # fins
    for y in range(0, 64, 8): a[y:y + 2] = (88, 90, 86)   # tubes
    a += rng.normal(0, 4, a.shape)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'kit_radcore.png')


def alu_core(out):
    a = np.zeros((64, 64, 3), np.float32)
    a[:] = (150, 154, 158)
    a[:, ::2] = (105, 108, 112)
    for y in range(0, 64, 8): a[y:y + 2] = (196, 200, 204)
    a += rng.normal(0, 4, a.shape)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'kit_alucore.png')


def chrome(out):
    """Vertical sky / horizon / ground gradient: on box UVs it reads as a chrome reflection."""
    h = 64
    a = np.zeros((h, 4, 3), np.float32)
    for y in range(h):
        t = y / (h - 1)
        if t < 0.45: c = np.array([235, 240, 248]) * (1 - t * 0.5) + np.array([150, 170, 200]) * t * 0.5
        elif t < 0.55: c = np.array([70, 72, 78])
        else: c = np.array([120, 108, 92]) + (t - 0.55) * np.array([110, 110, 110])
        a[y] = c
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).resize((16, 64), Image.BILINEAR)
    return _save(img, out, 'kit_chrome.png')


def cast_iron(out, name='kit_iron.png', base=(92, 92, 90)):
    a = np.zeros((64, 64, 3), np.float32) + base
    a += rng.normal(0, 9, (64, 64, 1))
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))
    return _save(img, out, name)


def vinyl(out, name='kit_vinyl.png', base=(34, 32, 32), line=(14, 13, 13), shine=(58, 55, 54)):
    """Pleated vinyl upholstery: rolls with a soft highlight and a dark seam between them."""
    a = np.zeros((64, 64, 3), np.float32)
    for y in range(64):
        t = (y % 16) / 16.0
        c = np.array(base) + (np.array(shine) - np.array(base)) * max(0, 1 - abs(t - 0.4) * 3)
        if y % 16 in (0, 15): c = np.array(line)
        a[y] = c
    a += rng.normal(0, 2, a.shape)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, name)


def houndstooth(out):
    a = np.zeros((64, 64, 3), np.uint8)
    for y in range(64):
        for x in range(64):
            u, v = x % 8, y % 8
            on = (u < 4) == (v < 4) or (u + v) % 8 == 0
            a[y, x] = (200, 30, 26) if on else (26, 22, 22)
    return _save(Image.fromarray(a).filter(ImageFilter.GaussianBlur(0.4)), out, 'kit_racecloth.png')


def headlight_lens(out):
    img = Image.new('RGB', (64, 64), (200, 206, 210))
    d = ImageDraw.Draw(img)
    for r, c in ((30, (214, 220, 224)), (24, (232, 236, 240)), (17, (244, 246, 250)), (10, (255, 255, 250)), (5, (255, 252, 230))):
        d.ellipse((32 - r, 32 - r, 32 + r, 32 + r), fill=c)
    for x in range(4, 64, 6): d.line((x, 6, x, 58), fill=(196, 202, 208))
    for y in range(4, 64, 6): d.line((6, y, 58, y), fill=(206, 212, 218))
    return _save(img.filter(ImageFilter.GaussianBlur(0.7)), out, 'kit_headlens.png')


def tail_lens(out):
    a = np.zeros((32, 32, 3), np.float32)
    for y in range(32):
        a[y] = (165, 18, 16) if (y // 3) % 2 else (205, 34, 28)
    a[:, :3] = (110, 10, 10); a[:, -3:] = (110, 10, 10)
    return _save(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)), out, 'kit_taillens.png')


def dice(out):
    """One die face per quarter... simpler: a white face with three pips, used on every face."""
    img = Image.new('RGB', (64, 64), (236, 232, 226))
    a = np.array(img, np.float32) + rng.normal(0, 10, (64, 64, 1))    # fuzz
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    for cx, cy in ((16, 16), (32, 32), (48, 48)):
        d.ellipse((cx - 6, cy - 6, cx + 6, cy + 6), fill=(20, 20, 24))
    return _save(img.filter(ImageFilter.GaussianBlur(0.8)), out, 'kit_dice.png')


def battery_label(out):
    img = Image.new('RGB', (64, 32), (24, 24, 26))
    d = ImageDraw.Draw(img)
    d.rectangle((4, 8, 60, 24), fill=(214, 168, 36))
    d.rectangle((8, 12, 56, 20), fill=(30, 30, 32))
    for x in range(12, 54, 6): d.rectangle((x, 14, x + 3, 18), fill=(214, 168, 36))
    return _save(img, out, 'kit_battery.png')


def perforated(out):
    a = np.zeros((32, 32, 3), np.uint8) + np.array([196, 198, 204], np.uint8)
    for y in range(2, 32, 4):
        for x in range(2 + (y // 4 % 2) * 2, 32, 4): a[y - 1:y + 1, x - 1:x + 1] = (24, 24, 26)
    return _save(Image.fromarray(a), out, 'kit_perf.png')


def all_textures(out):
    return {f.__name__: f(out) for f in (radiator_core, alu_core, chrome, cast_iron, vinyl, houndstooth, headlight_lens,
                                         tail_lens, dice, battery_label, perforated)}
