"""Shop Manual art, made from the game's own pictures and fonts (so it matches): the "Shop Manual" title over
the Catalog's, the Close The Manual plate (the Catalog's Go Back To WorkShop plate, relabelled) and the line
under the title. Also copies data/manual (manual.json, pics, clips) into the pack.

Usage: python3 -I tools/make_manual_art.py <pack dir>     (after the graphics are converted)
Writes <pack>/manual/{title,closeup,closedn,line}.png and the same at 4x in <pack>/hd/manual/.
"""
import os, shutil, sys

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALL = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789~!@#$%^&*()_+|`-=\\{}:\"<>?[];',./"


class Font:
    """The game's bitmap font (same glyph finding as src/font.cpp), drawn from its 4x hd picture."""
    def __init__(self, pack, name, space, dark=False):
        lo = np.array(Image.open(os.path.join(pack, 'gfx/Gfx24/fonts', name)).convert('RGB')).astype(int)
        hd_path = os.path.join(pack, 'hd/gfx/Gfx24/fonts', name)
        hi = Image.open(hd_path if os.path.exists(hd_path) else os.path.join(pack, 'gfx/Gfx24/fonts', name)).convert('RGB')
        ink = (np.abs(lo - lo[0, 0]).sum(2) > (120 if dark else 192)).any(0)
        runs, x = [], 0
        while x < len(ink):
            if not ink[x]:
                x += 1
                continue
            s = x
            while x < len(ink) and ink[x]:
                x += 1
            runs.append([s, x])
        while len(runs) > len(ALL):
            b = min(range(len(runs) - 1), key=lambda i: runs[i + 1][0] - runs[i][1])
            runs[b][1] = runs[b + 1][1]
            del runs[b + 1]
        self.g = {c: (max(l - 1, 0), min(r + 1, len(ink))) for c, (l, r) in zip(ALL, runs)}
        self.k = hi.width / lo.shape[1]
        self.h = lo.shape[0]
        self.space = space
        a = np.array(hi).astype(int)
        key = a[0, 0] if dark else np.array([0, 0, 0])
        alpha = np.clip((np.abs(a - key).sum(2) - (40 if dark else 20)) * (3 if dark else 4), 0, 255)
        self.img = Image.fromarray(np.dstack([a, alpha]).astype('uint8'), 'RGBA')

    def width(self, t):
        return sum(self.space if c not in self.g else self.g[c][1] - self.g[c][0] - 1 for c in t)

    def render(self, t, scale, color=None):
        """t drawn at `scale` x the original size, as an RGBA picture."""
        w = int(self.width(t) * scale) + 2
        out = Image.new('RGBA', (w, int(self.h * scale)), (0, 0, 0, 0))
        x = 0.0
        for c in t:
            if c not in self.g:
                x += self.space
                continue
            l, r = self.g[c]
            piece = self.img.crop((int(l * self.k), 0, int(r * self.k), self.img.height))
            piece = piece.resize((max(1, int((r - l) * scale)), int(self.h * scale)), Image.LANCZOS)
            out.alpha_composite(piece, (int(x * scale), 0))
            x += r - l - 1
        if color:
            solid = Image.new('RGBA', out.size, color + (255,))
            solid.putalpha(out.getchannel('A'))
            out = solid
        return out


def save(img, pack, name, base_size):
    """hd at 4x, and the original-size copy."""
    for d, k in (('hd/manual', 4), ('manual', 1)):
        os.makedirs(os.path.join(pack, d), exist_ok=True)
        img.resize((base_size[0] * k, base_size[1] * k), Image.LANCZOS).save(os.path.join(pack, d, name))


TITLE = (466, 0, 640, 40)   # the header's title end (wide enough for the UI styles' lettering)
LINE = (5, 48, 245, 70)     # the screen line under the header
CLOSE = (332, 48, 499, 81)  # the Catalog's Go Back To WorkShop plate


def skins(pack, std):
    """The same pictures for each UI style (tools/skins) whose Catalog art is in the pack: the style's header with
    SHOP MANUAL, its plate relabelled and the line on its own background. Written at 4x into skins/<id>/manual/."""
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'skins'))
    try:
        import styles
    except ImportError as e:
        return 'no UI styles (%s)' % e
    from PIL import ImageDraw
    made = []
    for st in styles.ALL:
        base = os.path.join(pack, 'skins', st.id, 'gfx/Gfx24')
        if not os.path.exists(os.path.join(base, 'catalog.png')):
            continue
        out = os.path.join(pack, 'skins', st.id, 'manual')
        os.makedirs(out, exist_ok=True)
        bg = Image.open(os.path.join(base, 'catalog.png')).convert('RGBA').resize((640 * 4, 480 * 4), Image.LANCZOS)
        head = bg.copy()
        st.header(head, 'SHOP MANUAL')
        head.crop([v * 4 for v in TITLE]).save(os.path.join(out, 'title.png'))
        x0, y0, x1, y1 = [v * 4 for v in LINE]
        line = bg.crop((x0, y0, x1, y1))
        strip = bg.crop((260 * 4, y0, 260 * 4 + 40, y1))
        for x in range(0, line.width, 40):
            line.paste(strip, (x, 0))
        t = std.render('Pick a page to read it.', 4, (200, 200, 200))
        line.alpha_composite(t, (0, (line.height - t.height) // 2))
        line.save(os.path.join(out, 'line.png'))
        for name, pressed in (('closeup.png', False), ('closedn.png', True)):
            plate = bg.crop([v * 4 for v in CLOSE])
            st.plate(plate, ImageDraw.Draw(plate), (0, 0, plate.width - 1, plate.height - 1), 'Close The Manual', pressed)
            plate.save(os.path.join(out, name))
        made.append(st.id)
    return 'styles: ' + (', '.join(made) or 'none in the pack')


def main():
    pack = sys.argv[1]
    std = Font(pack, 'standard.png', 8)
    dark = Font(pack, 'dialogfont.png', 6, True)
    # The Catalog's header and screen line, with its painted words wiped (clean strips of the same
    # background tiled over them), then our words on top. Opaque, so they cover the Catalog's own.
    hd = os.path.join(pack, 'hd/gfx/Gfx24/catalog.png')
    cat = Image.open(hd if os.path.exists(hd) else os.path.join(pack, 'gfx/Gfx24/catalog.png')).convert('RGBA')
    cat = cat.resize((640 * 4, 480 * 4), Image.LANCZOS)

    def patch(box, clean_x, words, scale, color, right=False):
        x0, y0, x1, y1 = [v * 4 for v in box]
        out = cat.crop((x0, y0, x1, y1))
        strip = cat.crop((clean_x * 4, y0, clean_x * 4 + 40, y1))
        for x in range(0, out.width, 40):
            out.paste(strip, (x, 0))
        t = std.render(words, scale, color)
        if t.width > out.width - 8:
            t = t.resize((out.width - 8, int(t.height * (out.width - 8) / t.width)), Image.LANCZOS)
        out.alpha_composite(t, (out.width - t.width - 8 if right else 0, (out.height - t.height) // 2))
        return out.convert('RGB')

    save(patch(TITLE, 440, 'Shop Manual', 2 * 4, (150, 150, 150), right=True), pack, 'title.png', (TITLE[2] - TITLE[0], 40))
    save(patch(LINE, 260, 'Pick a page to read it.', 4, (200, 200, 200)), pack, 'line.png', (240, 22))
    # Close plate: the Catalog's plate (332,48 .. 499,81), the words painted over with its own plate color.
    for state, src in (('closeup.png', 'catalogup.png'), ('closedn.png', 'catalogdn.png')):
        hd = os.path.join(pack, 'hd/gfx/Gfx24', src)
        im = Image.open(hd if os.path.exists(hd) else os.path.join(pack, 'gfx/Gfx24', src)).convert('RGBA')
        k = im.width / 640
        plate = im.crop((int(332 * k), int(48 * k), int(499 * k), int(81 * k))).resize((167 * 4, 33 * 4), Image.LANCZOS)
        a = np.array(plate).astype(int)
        # Fill the text band with the plate color, row by row (median of the band's edges keeps the grain).
        y0, y1, x0, x1 = 16, 116, 20, 620
        for y in range(y0, y1):
            row = np.concatenate([a[y, 8:x0], a[y, x1:x1 + 12]])
            a[y, x0:x1] = np.median(row, axis=0)
        plate = Image.fromarray(a.astype('uint8'), 'RGBA')
        words = dark.render('Close The Manual', 4 * 1.2)
        plate.alpha_composite(words, ((plate.width - words.width) // 2 - 10, (plate.height - words.height) // 2 + 2))
        save(plate.convert('RGB'), pack, state, (167, 33))
    # The pages, pictures and clips.
    src = os.path.join(ROOT, 'data', 'manual')
    n = 0
    for r, _, fs in os.walk(src):
        for f in fs:
            if f in ('shots.json', 'reviewed.json'):  # recording script for tools/manual_shots.py, not needed in game
                continue
            dst = os.path.join(pack, 'manual', os.path.relpath(os.path.join(r, f), src))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copy(os.path.join(r, f), dst)
            n += 1
    print(f'manual: 4 pictures made, {n} files copied, ' + skins(pack, std))
    # The Overhauled crest intro art (intro/), made here in build_assets' "shop manual" step so that adding it did
    # not change build_assets.py, which every shared-pack vehicles entry depends on.
    import importlib.util
    spec = importlib.util.spec_from_file_location('make_intro_art', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'make_intro_art.py'))
    mia = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mia)
    mia.main(pack)


if __name__ == '__main__':
    main()
