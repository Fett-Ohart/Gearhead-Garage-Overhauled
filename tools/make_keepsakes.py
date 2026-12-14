#!/usr/bin/env python3
# Keepsakes from the finale's send-off party (Enhanced, src/recap.h): what each regular leaves for the bay's photo
# wall, drawn as a square snapshot (the game pins it up in an instant-photo frame). Writes ui/keepsakes/<face>.png.
# Usage: python3 tools/make_keepsakes.py <out dir>
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 192
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SERIF = '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'
out = os.path.join(sys.argv[1], 'ui', 'keepsakes')
os.makedirs(out, exist_ok=True)


def font(path, size):
    return ImageFont.truetype(path, size)


def grain(im, amount=10, seed=1):
    rnd = random.Random(seed)
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b = px[x, y][:3]
            n = rnd.randint(-amount, amount)
            px[x, y] = (max(0, min(255, r + n)), max(0, min(255, g + n)), max(0, min(255, b + n)))
    return im


def center_text(d, y, text, f, fill):
    w = d.textlength(text, font=f)
    d.text(((S - w) / 2, y), text, font=f, fill=fill)


def convoy():  # Old Hank: the convoy at dusk
    im = Image.new('RGB', (S, S))
    d = ImageDraw.Draw(im)
    for y in range(S):  # dusk sky
        t = y / S
        d.line([(0, y), (S, y)], fill=(int(250 - 90 * t), int(170 - 90 * t), int(90 + 30 * t)))
    d.ellipse([120, 70, 160, 110], fill=(255, 220, 140))
    d.polygon([(0, 128), (60, 104), (110, 120), (160, 100), (192, 112), (192, 192), (0, 192)], fill=(70, 50, 60))
    d.polygon([(70, 192), (96, 130), (104, 130), (130, 192)], fill=(55, 55, 60))
    for i, (x, y, s) in enumerate([(132, 126, 0.35), (100, 142, 0.55), (24, 172, 1.0)]):  # three rigs, nearest last
        w, h = int(70 * s), int(36 * s)
        d.rectangle([x, y - h, x + int(w * 0.62), y], fill=(150, 30, 26))  # trailer box
        d.rectangle([x + int(w * 0.64), y - int(h * 0.8), x + w, y], fill=(186, 140, 40))  # cab
        d.rectangle([x + int(w * 0.70), y - int(h * 0.72), x + int(w * 0.92), y - int(h * 0.45)], fill=(250, 220, 150))
        r = max(2, int(5 * s))
        for wx in (x + int(w * 0.12), x + int(w * 0.5), x + int(w * 0.86)):
            d.ellipse([wx - r, y - r, wx + r, y + r], fill=(25, 25, 25))
        d.ellipse([x + w - 2, y - int(h * 0.3), x + w + int(6 * s), y - int(h * 0.3) + int(6 * s)], fill=(255, 250, 200))
    return grain(im.filter(ImageFilter.GaussianBlur(0.6)), 8, 2)


def recipe():  # Mrs. Pickett: Walter's pie, on a recipe card over a gingham cloth
    im = Image.new('RGB', (S, S), (200, 60, 60))
    d = ImageDraw.Draw(im)
    for i in range(0, S, 16):
        d.rectangle([i, 0, i + 7, S], fill=(236, 226, 220))
        d.rectangle([0, i, S, i + 7], fill=(236, 226, 220))
    card = Image.new('RGB', (150, 112), (250, 244, 226))
    c = ImageDraw.Draw(card)
    c.rectangle([0, 0, 149, 111], outline=(180, 160, 120))
    c.line([(0, 26), (150, 26)], fill=(200, 80, 80), width=2)
    for y in range(40, 112, 13):
        c.line([(6, y), (144, y)], fill=(150, 180, 210))
    c.text((10, 5), "Walter's Pie", font=font(SERIF, 15), fill=(60, 40, 90))
    hand = font(SERIF, 10)
    for k, line in enumerate(['3 cups apples, sliced', '3/4 cup sugar', 'butter. More butter.', 'bake 50 min at 375']):
        c.text((10, 29 + 13 * k), line, font=hand, fill=(70, 60, 110))
    card = card.rotate(-6, expand=True, fillcolor=(0, 0, 0))
    mask = card.convert('L').point(lambda v: 255 if v > 8 else 0)
    im.paste(card, (14, 34), mask)
    return grain(im, 6, 3)


def sticker():  # Ranger Rita: the Pine Ridge Park bumper sticker, with the bear
    im = Image.new('RGB', (S, S), (120, 92, 64))
    d = ImageDraw.Draw(im)
    for y in range(0, S, 12):  # truck bed planks
        d.line([(0, y), (S, y)], fill=(96, 72, 50), width=2)
    d.rounded_rectangle([14, 50, 178, 142], radius=22, fill=(240, 236, 214), outline=(40, 80, 50), width=4)
    d.rounded_rectangle([24, 60, 168, 132], radius=16, fill=(46, 104, 64))
    # the bear: head, ears, snout
    d.ellipse([66, 66, 126, 116], fill=(70, 46, 30))
    d.ellipse([64, 62, 82, 80], fill=(70, 46, 30)); d.ellipse([110, 62, 128, 80], fill=(70, 46, 30))
    d.ellipse([84, 88, 108, 108], fill=(176, 140, 100)); d.ellipse([91, 90, 101, 97], fill=(20, 15, 10))
    d.ellipse([80, 80, 87, 87], fill=(20, 15, 10)); d.ellipse([105, 80, 112, 87], fill=(20, 15, 10))
    center_text(d, 112, 'PINE RIDGE PARK', font(BOLD, 13), (250, 240, 200))
    center_text(d, 150, 'I BRAKE FOR BEARS', font(BOLD, 11), (240, 230, 200))
    return grain(im, 7, 4)


def wrench():  # Mort: the lucky wrench on a pegboard
    im = Image.new('RGB', (S, S), (190, 160, 110))
    d = ImageDraw.Draw(im)
    for y in range(8, S, 16):
        for x in range(8, S, 16):
            d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=(110, 86, 56))
    w = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    g = ImageDraw.Draw(w)
    g.rounded_rectangle([40, 88, 152, 104], radius=7, fill=(176, 180, 186), outline=(90, 94, 100), width=2)
    for cx in (38, 154):  # open ends
        g.ellipse([cx - 20, 76, cx + 20, 116], fill=(176, 180, 186), outline=(90, 94, 100), width=2)
        jaw = [(cx - 8 if cx < 96 else cx + 8, 84), (cx - 26 if cx < 96 else cx + 26, 88), (cx - 26 if cx < 96 else cx + 26, 104), (cx - 8 if cx < 96 else cx + 8, 108)]
        g.polygon(jaw, fill=(190, 160, 110))
    g.line([(56, 92), (136, 92)], fill=(236, 238, 240), width=2)  # the shine
    g.text((70, 92), 'No. 7', font=font(BOLD, 10), fill=(70, 70, 76))
    w = w.rotate(28, center=(96, 96))
    sh = Image.new('RGBA', (S, S), (0, 0, 0, 0)); sh.paste((40, 30, 20, 120), (4, 6), w)
    im.paste(sh, (0, 0), sh.filter(ImageFilter.GaussianBlur(3)))
    im.paste(w, (0, 0), w)
    d.rectangle([84, 20, 108, 34], fill=(250, 244, 220), outline=(120, 100, 70))
    d.text((88, 22), 'LUCKY', font=font(BOLD, 7), fill=(150, 30, 26))
    return grain(im, 6, 5)


def flag():  # Max Throttle: the checkered flag
    im = Image.new('RGB', (S, S))
    d = ImageDraw.Draw(im)
    for y in range(S):
        d.line([(0, y), (S, y)], fill=(120 + y // 4, 170 + y // 8, 230))
    d.rectangle([22, 20, 30, 190], fill=(90, 90, 96))
    n, cell = 7, 20
    for j in range(n):
        for i in range(n):
            x0 = 30 + i * cell
            wave = lambda x: 10 * math.sin((x - 30) / 28.0)
            y0 = 24 + j * 14 + wave(x0); y1 = y0 + 14
            x1 = x0 + cell
            col = (20, 20, 20) if (i + j) % 2 else (245, 245, 245)
            d.polygon([(x0, y0), (x1, 24 + j * 14 + wave(x1)), (x1, 38 + j * 14 + wave(x1)), (x0, y1)], fill=col)
    center_text(d, 152, 'FIRST PLACE', font(BOLD, 14), (150, 30, 26))
    return grain(im, 6, 6)


def paycheck():  # Kyle: his first paycheck stub, framed
    im = Image.new('RGB', (S, S), (120, 80, 46))
    d = ImageDraw.Draw(im)
    d.rectangle([10, 10, 182, 182], fill=(84, 54, 30))
    d.rectangle([20, 20, 172, 172], fill=(232, 226, 210))
    d.rectangle([30, 52, 162, 140], fill=(214, 236, 214), outline=(90, 130, 90), width=2)
    for y in range(58, 140, 6):
        d.line([(32, y), (160, y)], fill=(200, 226, 200))
    d.text((38, 58), 'PAY TO THE ORDER OF', font=font(BOLD, 8), fill=(60, 90, 60))
    d.text((38, 72), 'Kyle', font=font(SERIF, 16), fill=(30, 40, 90))
    d.text((38, 100), '$212.40', font=font(BOLD, 18), fill=(30, 60, 30))
    d.text((38, 124), 'MY FIRST ONE', font=font(BOLD, 8), fill=(150, 30, 26))
    center_text(d, 30, 'PAID IN FULL', font(BOLD, 10), (120, 100, 70))
    return grain(im, 5, 7)


for face, make in [('hank', convoy), ('pickett', recipe), ('foxy', sticker), ('mort', wrench), ('cigar', flag), ('teen', paycheck)]:
    make().save(os.path.join(out, face + '.png'))
print('keepsakes: 6')
