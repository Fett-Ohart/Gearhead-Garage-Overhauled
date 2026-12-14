#!/usr/bin/env python3
# Extra dialog buttons (Enhanced): CASH, TRADE and KEEP for the trade boxes (src/trades.h), in the original
# button's look. Takes the original Cancel button, lifts its lettering off and letters the new word in the same
# orange. Writes gfx/Gfx24 and gfx/Gfx8 overlays/dialog/<id>up.png and <id>dn.png; the UI styles (tools/skins)
# draw their own plates for these ids afterwards.
# Usage: python3 tools/make_dialog_buttons.py <out dir>
import os, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
LABELS = {'cash': 'CASH', 'trade': 'TRADE', 'keep': 'KEEP'}
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
root = sys.argv[1]


def is_ink(p):
    r, g, b = p[:3]
    return r > 110 and r > b + 50 and g > 60


def blank(im):
    """The button with its lettering lifted off: lettered pixels take the dark of their row's plain pixels."""
    w, h = im.size
    px = im.load()
    mask = Image.new('L', im.size, 0)
    mp = mask.load()
    for y in range(h):
        for x in range(10, w - 10):
            if is_ink(px[x, y]): mp[x, y] = 255
    mask = mask.filter(ImageFilter.MaxFilter(3))
    mp = mask.load()
    out = im.copy()
    op = out.load()
    for y in range(h):
        plain = [px[x, y] for x in range(10, w - 10) if mp[x, y] == 0]
        if not plain: continue
        for x in range(10, w - 10):
            if mp[x, y]:
                op[x, y] = plain[(x * 7 + y * 13) % len(plain)]  # the row's own grime, not a flat fill
    return out, mask


def ink_color(im, mask):
    px, mp = im.load(), mask.load()
    cs = [px[x, y] for y in range(im.height) for x in range(im.width) if mp[x, y] and is_ink(px[x, y])]
    cs.sort(key=lambda c: sum(c[:3]))
    return cs[len(cs) * 3 // 4][:3] if cs else (220, 150, 40)


def letter(base, mask, label, dy):
    im, _ = blank(base)
    ink = ink_color(base, mask)
    bbox = mask.getbbox() or (20, 6, base.width - 20, base.height - 6)
    th = bbox[3] - bbox[1] - 2
    S = 4  # draw big, then shrink, for clean edges
    big = Image.new('L', (base.width * S, base.height * S), 0)
    d = ImageDraw.Draw(big)
    f = ImageFont.truetype(FONT, th * S)
    tw = d.textlength(label, font=f)
    sx = min(1.0, (base.width - 30) * S / max(1, tw))
    txt = Image.new('L', (int(tw) + 8 + S, th * S * 2), 0)
    ImageDraw.Draw(txt).text((4, 0), label, font=f, fill=255, stroke_width=S // 2, stroke_fill=255)  # heavy, like the stencil
    txt = txt.crop(txt.getbbox())
    txt = txt.resize((max(1, int(txt.width * sx * 0.82)), th * S), Image.LANCZOS)  # narrow, like the original stencil
    big.paste(txt, ((big.width - txt.width) // 2, (big.height - txt.height) // 2 + dy * S))
    a = big.resize(base.size, Image.LANCZOS)
    edge = a.filter(ImageFilter.MaxFilter(3))  # the dark outline round the letters
    im.paste(Image.new('RGB', base.size, (0, 0, 0)), (0, 0), edge)
    im.paste(Image.new('RGB', base.size, ink), (0, 0), a)
    return im


def main():
    n = 0
    for gfx in ('Gfx24', 'Gfx8'):
        d = os.path.join(root, 'gfx', gfx, 'overlays', 'dialog')
        for state in ('up', 'dn'):
            src = os.path.join(d, 'cancel%s.png' % state)
            if not os.path.exists(src): continue
            base = Image.open(src)
            pal = base.mode == 'P'
            rgb = base.convert('RGB')
            _, mask = blank(rgb)
            for k, label in LABELS.items():
                im = letter(rgb, mask, label, 1 if state == 'dn' else 0)
                if pal: im = im.quantize(colors=256)
                im.save(os.path.join(d, '%s%s.png' % (k, state)))
                n += 1
    print('%d dialog buttons' % n)


main()
