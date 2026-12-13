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
    grey = (sat < 0.2) & (mx > 0.10) & (mx < 0.66)  # not the white paper (catalog pages, labels)
    # flat dark fills (the icons' round backs) are art, not concrete: the panels have grain, these don't
    L = Image.fromarray((lum * 255).astype('uint8'))
    m1 = np.array(L.filter(ImageFilter.BoxBlur(2 * S))).astype(float) / 255
    m2 = np.array(Image.fromarray((lum * lum * 255).astype('uint8')).filter(ImageFilter.BoxBlur(2 * S))).astype(float) / 255
    flat = (np.sqrt(np.clip(m2 - m1 * m1, 0, 1)) < 0.012) & (mx < 0.24)
    grey &= ~flat
    yellow = (hue > 34) & (hue < 58) & (sat > 0.35) & (mx > 0.25)
    return grey, yellow, lum


class _Flat:
    def __init__(self, st, col):
        self.st, self.col = st, col
        self.contrast, self.accent, self.text_light = 0.35, st.accent, st.text_light

    def texture(self, w, h):
        return Image.new('RGB', (w, h), self.col)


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


def compose(st, screen, title, moves, wdt, src_img, btns, pressed, raw_img=None):
    """One state (background, up or down art) of a screen in the style's own layout, wdt units across.
    moves: (kind, from, to) with rectangles as x, y, w, h. Kinds: 'plate', 'tab', 'arrow:<way>' and
    'square:repair|scrap' are drawn fresh at their new place; 'view', 'bin' and 'art' are the restyled art
    moved there (a frame from the style around view and bin)."""
    img = st.layout_bg(wdt * S, 480 * S).convert('RGBA')
    st.header(img, title)
    d = ImageDraw.Draw(img)
    def px(r):
        return (int(r[0] * S), int(r[1] * S), int((r[0] + r[2]) * S), int((r[1] + r[3]) * S))
    by_rect = {}
    for b in btns.values():
        x0, y0, x1, y1 = b['rect']
        by_rect[(x0, y0, x1 - x0, y1 - y0)] = b
    for kind, fr, to in moves:
        if kind in ('view', 'bin'):
            st.layout_frame(img, d, kind, px(to))
    for kind, fr, to in moves:
        t = px(to)
        if kind == 'plate' or kind == 'tab':
            b = by_rect.get(tuple(fr))
            label = b['label'] if b else ''
            sel = pressed
            (st.plate if kind == 'plate' else st.tab)(img, d, t, label, sel)
        elif kind.startswith('arrow:'):
            st.arrow(img, d, t, kind.split(':')[1], pressed)
        elif kind.startswith('square:'):
            st.square(img, d, t, kind.split(':')[1])
        elif kind == 'art' and st.card and raw_img is not None:
            # a tool on its own tile (the original dark panel, framed by the style)
            crop = recolour(raw_img.crop(px(fr)), st, panels=False)
            crop.putalpha(255)  # the art's black is see-through in places; the tile is solid
            crop = crop.resize((t[2] - t[0], t[3] - t[1]), Image.LANCZOS)
            img.alpha_composite(crop, (t[0], t[1]))
            st.card_frame(img, d, t)
        else:
            crop = src_img.crop(px(fr)).resize((t[2] - t[0], t[3] - t[1]), Image.LANCZOS)
            img.alpha_composite(crop, (t[0], t[1])) if kind != 'view' else img.paste(crop, (t[0], t[1]))
    return img


def make_style(st, src, out, screens):
    extra = []
    done = set()  # art already made (button images over a screen)
    layouts = {}
    def save(rel, im):
        p = os.path.join(out, 'skins', st.id, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        im.save(p, optimize=False, compress_level=6)

    for name, (bg_rel, up_rel, dn_rel, title) in SCREENS.items():
        sc = screens.get(name, {})
        bg_raw = load(src, bg_rel)
        bg = recolour(bg_raw, st)
        if title:
            st.header(bg, title)
        st.decorate(bg, name, ImageDraw.Draw(bg))
        btns = {b['id']: b for b in sc.get('buttons', []) if 'rect' in b}
        for b in sc.get('buttons', []):  # buttons with their own images, drawn over the screen at 'pos'
            for rel in b.get('images', []):
                if name == 'signin' or rel in done or not os.path.exists(os.path.join(src, rel)):
                    continue
                if 'pos' in b:
                    # only what differs from the screen under it is kept (the rest see-through), so no
                    # box of the original panel shows around the icon
                    raw = load(src, rel)
                    x, y = int(b['pos'][0] * S), int(b['pos'][1] * S)
                    under = bg_raw.crop((x, y, x + raw.width, y + raw.height))
                    diff = np.abs(np.array(raw).astype(int)[..., :3] - np.array(under).astype(int)[..., :3]).sum(2)
                    m = Image.fromarray(np.clip((diff - 40) * 6, 0, 255).astype('uint8')).filter(ImageFilter.MaxFilter(3))
                    m = m.filter(ImageFilter.GaussianBlur(S * 0.6))
                    out_im = recolour(raw, st, panels=False)
                    out_im.putalpha(Image.fromarray(np.minimum(np.array(m), np.array(raw.getchannel('A')))))
                    save(rel, out_im)
                    done.add(rel)
                elif rel not in extra:
                    extra.append(rel)
        ups, dns = {}, {}
        for rel, pressed in ((up_rel, False), (dn_rel, True)):
            if rel == bg_rel and not pressed:
                img = bg.copy()
            else:
                img = bg.copy()
                raw = load(src, rel)
                orig = recolour(raw, st, panels=False)
                # Every button: its original drawing, re-coloured, but only where it differs from the
                # background art: the panel around it keeps the style's texture (no box behind the key).
                diff = np.abs(np.array(raw).astype(int)[..., :3] - np.array(bg_raw).astype(int)[..., :3]).sum(2)
                mask = Image.fromarray(np.clip((diff - 40) * 6, 0, 255).astype('uint8')).filter(ImageFilter.MaxFilter(3))
                mask = mask.filter(ImageFilter.GaussianBlur(S * 0.6))
                for b in btns.values():
                    r = box(b['rect'])
                    img.paste(orig.crop(r), r[:2], mask.crop(r))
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
        if getattr(st, 'layout', None) and name in st.layout:
            # A style with its own layout: the screen drawn again in that layout, for 640 and the 16:9 design.
            lay = st.layout[name]
            states = {bg_rel: (ups.get(bg_rel, bg), False), up_rel: (ups.get(up_rel, bg), False), dn_rel: (dns[dn_rel], True)}
            raws = {r: load(src, r) for r in states}
            for key, wdt, prefix in (('moves', 640, ''), ('wide', 640 + 214, 'wide/')):
                if key not in lay:
                    continue
                for rel, (src_img, pressed) in states.items():
                    save(prefix + rel, compose(st, name, title, lay[key], wdt, src_img, btns, pressed, raws[rel]))
            layouts[name] = {k: [list(m[1]) + list(m[2]) for m in lay[k]] for k in ('moves', 'wide') if k in lay}
        else:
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
        if rel not in done and os.path.exists(os.path.join(src, rel)):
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
    lp = os.path.join(out, 'skins', st.id, 'layout.json')
    if layouts:
        json.dump(layouts, open(lp, 'w'), indent=1)
    elif os.path.exists(lp):
        os.remove(lp)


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
