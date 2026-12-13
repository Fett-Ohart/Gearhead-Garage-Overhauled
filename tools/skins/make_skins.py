#!/usr/bin/env python3
"""UI styles (Enhanced, Settings "UI Style"): draws each style's art into an asset pack.

Usage: python3 -I tools/skins/make_skins.py <pack> [--src <pack with hd art>] [style ...]

For every style it writes <pack>/skins/<id>/<path> at 4x the original size (2560x1920 for a screen) with
alpha, in place of the original art at <path>: the game (Draw2D::set_skin) loads these before the
original. The layout stays the original's (buttons where they always were); a style restyles:
  - the panels and backgrounds (the original concrete re-textured, its shading kept),
  - the header (title, screen name, Mechanic label) in the style's lettering,
  - the plate buttons, tabs and arrows (drawn fresh with their labels),
  - the original yellow (icons, curved tool labels, dialog art) in the style's accent colour.
<pack>/skins/index.json lists the styles (id, name) for the Settings row. Needs numpy + Pillow.
"""
import argparse, json, os, sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import styles  # noqa: E402  (the style kits)

S = 4  # output scale: 640x480 art comes out 2560x1920

# Screens: background, up and down art, header title (None: no header band to redraw).
SCREENS = {
    'workshop': ('gfx/Gfx24/workshop.png', 'gfx/Gfx24/workshopup.png', 'gfx/Gfx24/workshopdn.png', 'WORKSHOP'),
    'carlot': ('gfx/Gfx24/carlot.png', 'gfx/Gfx24/carlot.png', 'gfx/Gfx24/carlotdn.png', 'CAR LOT'),
    'catalog': ('gfx/Gfx24/catalog.png', 'gfx/Gfx24/catalogup.png', 'gfx/Gfx24/catalogdn.png', 'CATALOG'),
    'junkyard': ('gfx/Gfx24/junkyardup.png', 'gfx/Gfx24/junkyardup.png', 'gfx/Gfx24/junkyarddn.png', 'JUNKYARD'),
    'auction': ('gfx/Gfx24/auction.png', 'gfx/Gfx24/auctionup.png', 'gfx/Gfx24/auctiondn.png', 'AUCTION'),
}
# Buttons drawn fresh as plates (the rest keep their original drawing, re-coloured).
PLATES = {
    'workshop': ['go_carlot', 'go_junkyard', 'go_auction', 'exit', 'show_condition', 'put_car_in_lot', 'auction_car',
                 'catalog', 'get_a_job'],
    'carlot': ['back'], 'catalog': ['back'], 'junkyard': ['back'], 'auction': ['back', 'place_bid', 'skip_car'],
}
TABS = {'workshop': ['view_complete', 'view_engine', 'view_body', 'view_running_gear']}
ARROWS = {'workshop': {'bin_up': 'up', 'bin_down': 'down'}, 'junkyard': {'bin_up': 'up', 'bin_down': 'down'},
          'carlot': {'next_car': 'right', 'prev_car': 'left'}}
ARROWS['junkyard'].update({'next_part': 'right', 'prev_part': 'left'})
# Overlays: re-coloured; the dialog buttons are drawn fresh as plates with these labels.
DIALOG_BUTTONS = {'ok': 'OK', 'yes': 'Yes', 'no': 'No', 'cancel': 'Cancel', 'restart': 'Restart'}
OVERLAYS = ['overlays/dialog/frame.png', 'overlays/job/jobframe.png', 'overlays/job/jobtab.png', 'overlays/partsbin.png',
            'overlays/cameraup.png', 'overlays/cameradn.png', 'overlays/decalsup.png', 'overlays/decalsdn.png',
            'overlays/usekeys.png', 'overlays/timer.png', 'overlays/assemg.png', 'overlays/assemr.png', 'overlays/assemy.png']


def load(src, rel):
    """The art at 4x: the upscaled copy when the pack has one, else the original made bigger."""
    hd = os.path.join(src, 'hd', rel)
    if os.path.exists(hd):
        im = Image.open(hd).convert('RGBA')
    else:
        im = Image.open(os.path.join(src, rel)).convert('RGBA')
        im = im.resize((im.width * S, im.height * S), Image.LANCZOS)
    o = Image.open(os.path.join(src, rel))
    if im.size != (o.width * S, o.height * S):
        im = im.resize((o.width * S, o.height * S), Image.LANCZOS)
    return im


def classes(a):
    """Masks of the original art: grey panels, the mustard yellow, black."""
    rgb = a[..., :3] / 255.0
    mx, mn = rgb.max(2), rgb.min(2)
    sat = (mx - mn) / (mx + 1e-6)
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    d = mx - mn + 1e-6
    hue = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    lum = 0.299 * r + 0.587 * g + 0.114 * b
    grey = (sat < 0.2) & (mx > 0.05) & (mx < 0.66)  # not the white paper (catalog pages, labels)
    yellow = (hue > 34) & (hue < 58) & (sat > 0.35) & (mx > 0.25)
    return grey, yellow, lum


def recolour(img, st, panels=True):
    """The original art in the style: grey panels take its texture (keeping their light and shade), the mustard
    yellow becomes its accent. panels=False: only the yellow (icons and buttons keep their own greys)."""
    a = np.array(img).astype(float)
    grey, yellow, lum = classes(a)
    out = a[..., :3].copy()
    if panels:
        tex = np.array(st.texture(img.width, img.height)).astype(float)
        mean = 0.27
        k = np.clip((lum / mean) ** st.contrast, 0, 3.2)[..., None]
        out = np.where(grey[..., None], np.clip(tex * k, 0, 255), out)
        # Painted lettering (the light grey hints like "Select a car ...") stands out from its panel: plain
        # light ink instead of the texture, so a busy texture (pegboard holes, grid) never breaks it up.
        li = Image.fromarray((lum * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(5 * S))
        lift = lum - np.array(li).astype(float) / 255.0
        txt = grey & (lift > 0.12) & (lum > 0.38)
        ink = np.array(st.text_light, float) * np.clip(lum / 0.6, 0.6, 1.1)[..., None]
        out = np.where(txt[..., None], np.clip(ink, 0, 255), out)
    acc = np.array(st.accent, float)
    ky = np.clip(lum / 0.62, 0, 1.6)[..., None]
    out = np.where(yellow[..., None], np.clip(acc * ky, 0, 255), out)
    res = np.concatenate([out, a[..., 3:4]], 2).astype('uint8')
    return Image.fromarray(res, 'RGBA')


def recolour_light(img, st):
    """The sign-in screen's blue-on-white paper in the style: white -> its paper, blue ink -> its ink."""
    a = np.array(img).astype(float)
    rgb = a[..., :3] / 255.0
    mx, mn = rgb.max(2), rgb.min(2)
    sat = (mx - mn) / (mx + 1e-6)
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    d = mx - mn + 1e-6
    hue = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    lum = 0.299 * r + 0.587 * g + 0.114 * b
    blue = ((hue > 195) & (hue < 265) & (sat > 0.04)) | (sat < 0.06)
    t = np.clip((lum - 0.22) / 0.72, 0, 1)[..., None]
    ink, paper = np.array(st.ink, float), np.array(st.paper, float)
    out = np.where(blue[..., None], ink * (1 - t) + paper * t, a[..., :3])
    return Image.fromarray(np.concatenate([out, a[..., 3:4]], 2).astype('uint8'), 'RGBA')


def box(r):  # screens.json rect [x0, y0, x1, y1] -> 4x pixels
    return (r[0] * S, r[1] * S, r[2] * S, r[3] * S)


def make_style(st, src, out, screens):
    extra = []
    def save(rel, im):
        p = os.path.join(out, 'skins', st.id, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        im.save(p, optimize=False, compress_level=6)

    for name, (bg_rel, up_rel, dn_rel, title) in SCREENS.items():
        sc = screens.get(name, {})
        bg = recolour(load(src, bg_rel), st)
        if title:
            st.header(bg, title)
        btns = {b['id']: b for b in sc.get('buttons', []) if 'rect' in b}
        for b in sc.get('buttons', []):  # buttons with their own images: re-coloured like the overlays
            for rel in b.get('images', []):
                if rel not in extra and name != 'signin':
                    extra.append(rel)
        ups, dns = {}, {}
        for rel, pressed in ((up_rel, False), (dn_rel, True)):
            if rel == bg_rel and not pressed:
                img = bg.copy()
            else:
                img = bg.copy()
                orig = recolour(load(src, rel), st, panels=False)
                for b in btns.values():  # every button: the original drawing, re-coloured
                    img.paste(orig.crop(box(b['rect'])), box(b['rect'])[:2])
            d = ImageDraw.Draw(img)
            for bid in PLATES.get(name, []):
                if bid in btns:
                    r = box(btns[bid]['rect'])
                    img.paste(bg.crop(r), r[:2])
                    st.plate(img, d, r, btns[bid]['label'], pressed)
            for bid in TABS.get(name, []):
                if bid in btns:
                    r = box(btns[bid]['rect'])
                    img.paste(bg.crop(r), r[:2])
                    st.tab(img, d, r, btns[bid]['label'], pressed)
            for bid, way in ARROWS.get(name, {}).items():
                if bid in btns:
                    r = box(btns[bid]['rect'])
                    img.paste(bg.crop(r), r[:2])
                    st.arrow(img, d, r, way, pressed)
            (dns if pressed else ups)[rel] = img
        save(bg_rel, ups.get(bg_rel, bg))  # up art that is the background too (Car Lot, JunkYard) keeps its plates
        for rel, im in ups.items():
            if rel != bg_rel:
                save(rel, im)
        for rel, im in dns.items():
            save(rel, im)

    # The sign-in screen and credits: light paper in the style, with the style's title plate.
    sg = recolour_light(load(src, 'gfx/Gfx24/signin.png'), st)
    st.signin_header(sg)
    save('gfx/Gfx24/signin.png', sg)
    for rel in ['gfx/Gfx24/creditsup.png', 'gfx/Gfx24/creditsdn.png']:
        if os.path.exists(os.path.join(src, rel)):
            save(rel, recolour_light(load(src, rel), st))
    sdir = os.path.join(src, 'gfx/Gfx24/overlays/signin')
    for f in sorted(os.listdir(sdir)) if os.path.isdir(sdir) else []:
        save('gfx/Gfx24/overlays/signin/' + f, recolour_light(load(src, 'gfx/Gfx24/overlays/signin/' + f), st))
    for rel in ['gfx/Gfx24/' + o for o in OVERLAYS] + extra:
        if os.path.exists(os.path.join(src, rel)):
            save(rel, recolour(load(src, rel), st))
    for k, label in DIALOG_BUTTONS.items():
        for state, pressed in (('up', False), ('dn', True)):
            rel = 'gfx/Gfx24/overlays/dialog/%s%s.png' % (k, state)
            if not os.path.exists(os.path.join(src, rel)):
                continue
            o = Image.open(os.path.join(src, rel))
            im = Image.new('RGBA', (o.width * S, o.height * S), (0, 0, 0, 0))
            st.plate(im, ImageDraw.Draw(im), (0, 0, im.width - 1, im.height - 1), label, pressed)
            save(rel, im)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pack')
    ap.add_argument('--src', default='', help='pack to read the original (and upscaled) art from; default: the pack')
    ap.add_argument('styles', nargs='*')
    a = ap.parse_args()
    src = a.src or a.pack
    screens = json.load(open(os.path.join(src, 'ui', 'screens.json')))['screens']
    todo = [s for s in styles.ALL if not a.styles or s.id in a.styles]
    for st in todo:
        make_style(st, src, a.pack, screens)
        print('style', st.id, 'done')
    idx_path = os.path.join(a.pack, 'skins', 'index.json')
    os.makedirs(os.path.dirname(idx_path), exist_ok=True)
    have = [s for s in styles.ALL if os.path.isdir(os.path.join(a.pack, 'skins', s.id))]
    json.dump([{'id': s.id, 'name': s.name, 'unlock': s.unlock} for s in have], open(idx_path, 'w'), indent=1)


if __name__ == '__main__':
    main()
