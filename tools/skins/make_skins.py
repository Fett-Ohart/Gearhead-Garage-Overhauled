#!/usr/bin/env python3
"""UI styles (Enhanced, Settings "UI Style"): draws each style's art into an asset pack.

Usage: python3 -I tools/skins/make_skins.py <pack> [--src <pack with hd art>] [style ...]

For every style it writes <pack>/skins/<id>/<path> at 4x the original size (2560x1920 for a screen) with
alpha, in place of the original art at <path>: the game (Draw2D::set_skin) loads these before the
original. The layout stays the original's (buttons where they always were); a style restyles:
  - the panels and backgrounds (the original concrete re-textured, its shading kept),
  - the header (title, screen name, Mechanic label) in the style's lettering,
  - the plate buttons, tabs and arrows (drawn fresh with their labels),
  - the original yellow (icons, curved tool labels, dialog art) in the style's accent color.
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
# Buttons drawn fresh as plates (the rest keep their original drawing, re-colored).
PLATES = {
    'workshop': ['go_carlot', 'go_junkyard', 'go_auction', 'exit', 'show_condition', 'put_car_in_lot', 'auction_car',
                 'catalog', 'get_a_job'],
    'carlot': ['back'], 'catalog': ['back'], 'junkyard': ['back'], 'auction': ['back', 'place_bid', 'skip_car'],
}
TABS = {'workshop': ['view_complete', 'view_engine', 'view_body', 'view_running_gear']}
ARROWS = {'workshop': {'bin_up': 'up', 'bin_down': 'down'}, 'junkyard': {'bin_up': 'up', 'bin_down': 'down'},
          'carlot': {'next_car': 'right', 'prev_car': 'left'}}
ARROWS['junkyard'].update({'next_part': 'right', 'prev_part': 'left'})
# Overlays: re-colored; the dialog buttons are drawn fresh as plates with these labels.
DIALOG_BUTTONS = {'ok': 'OK', 'yes': 'Yes', 'no': 'No', 'cancel': 'Cancel', 'restart': 'Restart', 'cash': 'Cash', 'trade': 'Trade',
                  'keep': 'Keep'}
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
    """Masks of the original art: gray panels, the mustard yellow, black."""
    rgb = a[..., :3] / 255.0
    mx, mn = rgb.max(2), rgb.min(2)
    sat = (mx - mn) / (mx + 1e-6)
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    d = mx - mn + 1e-6
    hue = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    lum = 0.299 * r + 0.587 * g + 0.114 * b
    gray = (sat < 0.2) & (mx > 0.10) & (mx < 0.66)  # not the white paper (catalog pages, labels)
    # flat dark fills (the icons' round backs) are art, not concrete: the panels have grain, these don't
    L = Image.fromarray((lum * 255).astype('uint8'))
    m1 = np.array(L.filter(ImageFilter.BoxBlur(2 * S))).astype(float) / 255
    m2 = np.array(Image.fromarray((lum * lum * 255).astype('uint8')).filter(ImageFilter.BoxBlur(2 * S))).astype(float) / 255
    # (below the concrete's own darkest flat patches, mx 0.17-0.24, which are panel and take the texture)
    flat = (np.sqrt(np.clip(m2 - m1 * m1, 0, 1)) < 0.012) & (mx < 0.17)
    gray &= ~flat
    yellow = (hue > 34) & (hue < 58) & (sat > 0.35) & (mx > 0.25)
    return gray, yellow, lum


class _Flat:
    def __init__(self, st, col):
        self.st, self.col = st, col
        self.contrast, self.accent, self.text_light = 0.35, st.accent, st.text_light

    def texture(self, w, h):
        return Image.new('RGB', (w, h), self.col)


def recolour(img, st, panels=True):
    """The original art in the style: gray panels take its texture (keeping their light and shade), the mustard
    yellow becomes its accent. panels=False: only the yellow (icons and buttons keep their own grays)."""
    a = np.array(img).astype(float)
    gray, yellow, lum = classes(a)
    out = a[..., :3].copy()
    if panels:
        tex = np.array(st.texture(img.width, img.height)).astype(float)
        mean = 0.27
        # grunge < 1 calms the concrete's light and dark patches (cartoon styles want a clean fill): only that
        # share of the difference from the broad shading is kept, and k stays inside the style's kclamp
        g = getattr(st, 'grunge', 1.0)
        pl = lum
        if g < 1.0:
            broad = np.array(Image.fromarray((lum * 255).astype('uint8')).filter(
                ImageFilter.GaussianBlur(24 * S))).astype(float) / 255.0
            broad = np.clip(broad, 0.24, 0.36)
            pl = broad + g * (lum - broad)
        lo, hi = getattr(st, 'kclamp', (0, 3.2))
        k = np.clip((np.maximum(pl, 1e-3) / mean) ** st.contrast, lo, hi)[..., None]
        out = np.where(gray[..., None], np.clip(tex * k, 0, 255), out)
        # Painted lettering (the light gray hints like "Select a car ...") stands out from its panel: plain
        # light ink instead of the texture, so a busy texture (pegboard holes, grid) never breaks it up.
        li = Image.fromarray((lum * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(5 * S))
        lift = lum - np.array(li).astype(float) / 255.0
        txt = gray & (lift > 0.12) & (lum > 0.38)
        ink = np.array(st.text_light, float) * np.clip(lum / 0.6, 0.6, 1.1)[..., None]
        if g < 1.0:  # calmed panels also flatten the lettering's edge: a soft mask keeps it whole
            soft = np.clip((lift - 0.04) / 0.08, 0, 1) * np.clip((lum - 0.30) / 0.08, 0, 1) * gray
            out = out * (1 - soft[..., None]) + np.clip(ink, 0, 255) * soft[..., None]
            # ... and its dark outline / drop shadow stays dark, so light ink still reads on a light fill
            near = np.array(Image.fromarray((soft * 255).astype('uint8')).filter(ImageFilter.MaxFilter(2 * S + 1))) > 128
            sh = np.clip((-lift - 0.03) / 0.08, 0, 1) * near * gray
            out = out * (1 - 0.7 * sh[..., None])
        else:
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


POINTERS = ['glove', 'wrench', 'paint', 'camera']
RATE = 22050


def click_wav(kind, path):
    """A short button click in the style's spirit (Style Options "Click Sound: Style"), 16-bit mono."""
    import wave
    rng = np.random.default_rng(abs(hash(kind)) % 1000)
    n = int(RATE * 0.12)
    t = np.arange(n) / RATE
    env = lambda k: np.exp(-t * k)
    if kind == 'clank':      # steel: a struck plate
        y = (np.sin(2 * np.pi * 1180 * t) + 0.6 * np.sin(2 * np.pi * 2730 * t)) * env(45) + rng.normal(0, 0.3, n) * env(260)
    elif kind == 'buzz':     # safety: a short buzzer
        y = np.sign(np.sin(2 * np.pi * 330 * t)) * 0.5 * (t < 0.07) * env(10)
    elif kind == 'tock':     # pegboard: wood block
        y = np.sin(2 * np.pi * 820 * t) * env(70) + rng.normal(0, 0.2, n) * env(400)
    elif kind == 'blip_rev': # hot rod: a low throaty blip
        f = 90 + 60 * env(30)
        y = np.tanh(3 * np.sin(2 * np.pi * np.cumsum(f) / RATE)) * env(28) * 0.6
    elif kind == 'ding':     # fifties: diner bell
        y = (np.sin(2 * np.pi * 1760 * t) + 0.4 * np.sin(2 * np.pi * 4400 * t)) * env(22)
    elif kind == 'tick':     # chrome, blueprint: a soft tick
        y = rng.normal(0, 0.6, n) * env(600) + np.sin(2 * np.pi * 3200 * t) * env(120) * 0.3
    elif kind == 'snap':     # clipboard
        y = rng.normal(0, 0.8, n) * env(350) + np.sin(2 * np.pi * 600 * t) * env(90) * 0.4
    elif kind == 'pop':      # comic: a cartoon pop
        f = 300 + 900 * (1 - env(40))
        y = np.sin(2 * np.pi * np.cumsum(f) / RATE) * env(30)
    elif kind == 'square':   # arcade: a square-wave blip, two notes
        f = np.where(t < 0.04, 880, 1320)
        y = np.sign(np.sin(2 * np.pi * np.cumsum(f) / RATE)) * 0.35 * (t < 0.09)
    else:                    # toy: a rubber squeak
        f = 900 + 500 * np.sin(2 * np.pi * 14 * t)
        y = np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.sin(np.pi * np.clip(t / 0.1, 0, 1)) * 0.7
    fade = np.minimum(1, (n - np.arange(n)) / 200.0)
    y = np.clip(y * fade / max(1e-6, np.abs(y).max()) * 0.7, -1, 1)
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((y * 32767).astype('<i2').tobytes())


def sparkplug_pointer(out):
    """The Two-Wheel Legend's pointer (Style Options, any style): a spark plug, tip at the hot spot (top left)."""
    for size, rel in ((128, 'hd/gfx/Gfx24/pointers/sparkplug.png'), (32, 'gfx/Gfx24/pointers/sparkplug.png')):
        k = 4
        im = Image.new('RGBA', (128 * k // 4 * 4, 128 * k // 4 * 4), (0, 0, 0, 0))
        big = Image.new('RGBA', (512, 512), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        def poly(pts, fill, w=0, outline=None):
            d.polygon(pts, fill=fill, outline=outline, width=w)
        # drawn upright then turned so the electrode points up-left
        rim = (255, 255, 255, 255)
        parts = [((236, 30, 276, 70), (90, 90, 96)),      # electrode
                 ((216, 70, 296, 150), (196, 198, 206)),   # threads
                 ((196, 150, 316, 200), (150, 152, 160)),  # hex nut
                 ((210, 200, 302, 420), (246, 244, 236)),  # white porcelain
                 ((232, 420, 280, 480), (120, 122, 128))]  # terminal
        for (x0, y0, x1, y1), col in parts:
            d.rounded_rectangle((x0 - 10, y0 - 10, x1 + 10, y1 + 10), 14, fill=rim)
        for (x0, y0, x1, y1), col in parts:
            d.rounded_rectangle((x0, y0, x1, y1), 10, fill=col + (255,), outline=(20, 20, 24, 255), width=6)
        for y in range(84, 150, 16):
            d.line([(220, y), (292, y + 6)], fill=(110, 112, 120, 255), width=5)
        big = big.rotate(35, resample=Image.BICUBIC, center=(256, 30), translate=(-222, -2))
        os.makedirs(os.path.dirname(os.path.join(out, rel)), exist_ok=True)
        big.resize((size, size), Image.LANCZOS).save(os.path.join(out, rel))


def make_pointer(st, im):
    """A pointer (black shape, white rim) in the style's colors: st.pointer = (fill, rim); pixel styles are
    made blocky (st.pointer_pixels > 0: that many pixels across)."""
    fill, rim = st.pointer
    a = np.array(im.convert('RGBA')).astype(float)
    lum = (0.299 * a[..., 0] + 0.587 * a[..., 1] + 0.114 * a[..., 2]) / 255.0
    h = a.shape[0]
    shade = (1.15 - 0.35 * np.linspace(0, 1, h))[:, None, None]  # light from above, like the art
    f = np.clip(np.array(fill, float)[None, None, :] * shade, 0, 255)
    t = np.clip((lum - 0.25) / 0.5, 0, 1)[..., None]
    out = f * (1 - t) + np.array(rim, float)[None, None, :] * t
    res = Image.fromarray(np.concatenate([out, a[..., 3:4]], 2).astype('uint8'), 'RGBA')
    if st.pointer_pixels:
        res = res.resize((st.pointer_pixels, st.pointer_pixels), Image.NEAREST).resize(im.size, Image.NEAREST)
    return res


def load_keyed(src, rel):
    """Pointer art at 4x with its see-through part: the upscaled copy has alpha already; the original (no hd copy
    in the pack) is see-through where it is pure black, like the game draws it."""
    if os.path.exists(os.path.join(src, 'hd', rel)):
        return load(src, rel)
    o = Image.open(os.path.join(src, rel)).convert('RGB')
    a = np.array(o)
    alpha = np.where((a[..., 0] == 0) & (a[..., 1] == 0) & (a[..., 2] == 0), 0, 255).astype('uint8')
    im = Image.fromarray(np.concatenate([a, alpha[..., None]], 2), 'RGBA')
    return im.resize((o.width * S, o.height * S), Image.NEAREST)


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
        elif kind == 'text':  # game text moved elsewhere (the cash): nothing to draw
            continue
        elif kind == 'art' and st.card and raw_img is not None:
            # a tool on its own tile (the original dark panel, framed by the style)
            crop = recolour(raw_img.crop(px(fr)), st, panels=False)
            crop.putalpha(255)  # the art's black is see-through in places; the tile is solid
            crop = crop.resize((t[2] - t[0], t[3] - t[1]), Image.LANCZOS)
            r = getattr(st, 'card_round', 0)
            if r:  # the tile's own rounded shape: no square corners poking out past its frame
                m = Image.new('L', crop.size, 0)
                ImageDraw.Draw(m).rounded_rectangle((0, 0, crop.width - 1, crop.height - 1), r, fill=255)
                crop.putalpha(m)
            img.alpha_composite(crop, (t[0], t[1]))
            st.card_frame(img, d, t)
        else:
            crop = src_img.crop(px(fr)).resize((t[2] - t[0], t[3] - t[1]), Image.LANCZOS)
            img.alpha_composite(crop, (t[0], t[1])) if kind != 'view' else img.paste(crop, (t[0], t[1]))
    return img


def fresh_squares(st, img, d, pressed):
    """REPAIR / SCRAP and the Parts Bin arrows drawn in the style (not the old gray boxes)."""
    for kind, rr in (('repair', styles.REPAIR_R), ('scrap', styles.SCRAP_R), ('up', styles.BIN_UP_R), ('down', styles.BIN_DN_R)):
        r = (rr[0] * S, rr[1] * S, (rr[0] + rr[2]) * S, (rr[1] + rr[3]) * S)
        img.paste(st.texture(r[2] - r[0], r[3] - r[1]).convert(img.mode), r[:2])  # clean panel under it
        if kind in ('up', 'down'):
            st.arrow(img, d, r, kind, pressed)
        else:
            st.square(img, d, r, kind)


def card_colours(st):
    """The edge and fill of the cards and plates the game draws itself (Lot List, For Sale, hover cards):
    the style's own pair, or its accent on a dark shade of its texture (the game's letters are light)."""
    if getattr(st, 'card_pair', None):
        return [int(v) for v in st.card_pair[0]] + [int(v) for v in st.card_pair[1]]
    m = np.array(st.texture(64 * S, 64 * S)).astype(float)[..., :3].reshape(-1, 3).mean(0)
    fill = np.clip(m * (60.0 / max(1.0, m.max())), 0, 60)  # dark enough for white and gold lettering
    return [int(v) for v in st.accent] + [int(v) for v in fill]


def write_index(path, have):
    json.dump([{'id': s.id, 'name': s.name, 'unlock': s.unlock, 'accent': list(s.accent), 'card': card_colours(s)}
               for s in have], open(path, 'w'), indent=1)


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
        if name == 'workshop' and getattr(st, 'fresh_squares', False) and not st.layout:
            fresh_squares(st, bg, ImageDraw.Draw(bg), False)  # the background shows them too
        for rel, pressed in ((up_rel, False), (dn_rel, True)):
            if rel == bg_rel and not pressed:
                img = bg.copy()
            else:
                img = bg.copy()
                raw = load(src, rel)
                orig = recolour(raw, st, panels=False)
                # Every button: its original drawing, re-colored, but only where it differs from the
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
            if name == 'workshop' and getattr(st, 'fresh_squares', False) and not st.layout:
                fresh_squares(st, img, d, pressed)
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
    styles.signin_crest(sg)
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
    click_wav(st.click, os.path.join(out, 'skins', st.id, 'click.wav'))
    if os.path.exists(os.path.join(out, 'skins', st.id, 'gfx/Gfx24/workshopup.png')):  # Style Options preview
        prev = Image.open(os.path.join(out, 'skins', st.id, 'gfx/Gfx24/workshopup.png')).convert('RGB')
        prev.resize((400, 300), Image.LANCZOS).save(os.path.join(out, 'skins', st.id, 'preview.png'))
    for p in POINTERS:  # the style's own pointers (same size and hot spot as the originals)
        rel = 'gfx/Gfx24/pointers/%s.png' % p
        if os.path.exists(os.path.join(src, rel)):
            save(rel, make_pointer(st, load_keyed(src, rel)))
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
    write_index(idx_path, have)
    sparkplug_pointer(a.pack)
    # The Shop Manual's art in each style (skins/<id>/manual) is drawn by the later "shop manual" step of
    # build_assets.py (tools/make_manual_art.py), not here, so a Manual change does not redo the styles' cache.
    # Running this script on its own: run tools/make_manual_art.py <pack> after it.
    import make_kind_tabs  # vehicle types' own tab words in every style (data/kinds "tabs")
    print(make_kind_tabs.make(a.pack))


if __name__ == '__main__':
    main()
