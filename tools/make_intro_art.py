"""Art for the Enhanced start-up intro: the Gearhead Garage: Overhauled crest (Fett's pick M3), in layers the game
animates (src/intro.cpp), plus the finished crest and a header wordmark.
Usage: python3 -I tools/make_intro_art.py <asset pack>   (writes <pack>/intro/)
Layers are drawn at S pixels per 640x480 view unit; intro/layout.json gives each piece's center (view units,
from the crest center), angle and size. Fonts: tools/skins/fonts (SIL Open Font License)."""
import json, math, os, sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = os.path.join(HERE, 'skins', 'fonts')
BOPS = os.path.join(FONTS, 'BlackOpsOne-Regular.ttf')
S = 4             # pixels per view unit
R = 170           # crest size in view units (the mockup's s)
GOLD = (233, 181, 59)
NAVY = (26, 32, 56)
RED = (190, 30, 34)
CREAM = (255, 248, 236)


def F(size):
    return ImageFont.truetype(BOPS, max(6, int(size)))


def text_mask(text, font, track=0):
    if track == 0:
        l, t, r, b = font.getbbox(text)
        m = Image.new('L', (r - l + 4, b - t + 4), 0)
        ImageDraw.Draw(m).text((2 - l, 2 - t), text, font=font, fill=255)
        return m
    _, at, _, ab = font.getbbox('HG')
    parts = []
    for c in text:
        if c == ' ':
            parts.append((None, int(font.size * .28)))
            continue
        l, t, r, b = font.getbbox(c)
        m = Image.new('L', (r - l + 4, ab - at + 4), 0)
        ImageDraw.Draw(m).text((2 - l, 2 - at), c, font=font, fill=255)
        parts.append((m, m.width))
    w = sum(p[1] for p in parts) + track * (len(parts) - 1)
    out = Image.new('L', (w, ab - at + 4), 0)
    x = 0
    for m, pw in parts:
        if m is not None:
            out.paste(m, (x, 0))
        x += pw + track
    return out


def fill(mask, col):
    img = col.resize(mask.size) if isinstance(col, Image.Image) else Image.new('RGBA', mask.size, col + (255,))
    img = img.convert('RGBA')
    img.putalpha(ImageChops.multiply(img.getchannel('A'), mask))
    return img


def grow(mask, px):
    return mask.filter(ImageFilter.MaxFilter(px * 2 + 1)) if px > 0 else mask


def vgrad(size, stops):
    w, h = size
    ys = np.linspace(0, 1, h)
    arr = np.zeros((h, w, 3))
    for c in range(3):
        arr[:, :, c] = np.interp(ys, [p for p, _ in stops], [col[c] for _, col in stops])[:, None]
    return Image.fromarray(arr.astype('uint8')).convert('RGBA')


def chrome(size):
    return vgrad(size, [(0, (250, 252, 255)), (.45, (180, 190, 205)), (.5, (40, 44, 52)), (.62, (120, 130, 145)), (1, (230, 235, 240))])


def goldfill(size):
    return vgrad(size, [(0, (255, 225, 120)), (.5, (233, 181, 59)), (.52, (200, 140, 30)), (1, (240, 190, 70))])


def styled(mask, col, shadow=None, outline=None, bevel=False, pad=24):
    """A filled shape, padded by pad so rotation and shadows never clip; centered like the mask."""
    w, h = mask.width + pad * 2, mask.height + pad * 2
    m = Image.new('L', (w, h), 0)
    m.paste(mask, (pad, pad))
    out = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    om = grow(m, outline[0]) if outline else m
    if shadow:
        dx, dy, sc, blur = shadow
        s = om.filter(ImageFilter.GaussianBlur(blur)) if blur else om
        out.alpha_composite(fill(ImageChops.offset(s, dx, dy), sc))
    if outline:
        out.alpha_composite(fill(om, outline[1]))
    out.alpha_composite(fill(m, col if not isinstance(col, Image.Image) else col.resize((w, h))))
    if bevel:
        e = m.filter(ImageFilter.GaussianBlur(3))
        hi = ImageChops.subtract(m, ImageChops.offset(e, 3, 3))
        lo = ImageChops.subtract(m, ImageChops.offset(e, -3, -3))
        out.alpha_composite(fill(hi.point(lambda v: v * .55), (255, 255, 255)))
        out.alpha_composite(fill(lo.point(lambda v: v * .5), (0, 0, 0)))
    return out


def gear_mask(r_out, r_in, teeth, hole=.45):
    s = int(r_out * 2 + 8)
    m = Image.new('L', (s * 4, s * 4), 0)
    d = ImageDraw.Draw(m)
    c = s * 2
    pts = []
    for i in range(teeth * 4):
        a = 2 * math.pi * i / (teeth * 4) - math.pi / 2
        r = r_out if (i % 4) in (1, 2) else r_in
        pts.append((c + 4 * r * math.cos(a), c + 4 * r * math.sin(a)))
    d.polygon(pts, fill=255)
    hr = 4 * r_in * hole
    d.ellipse((c - hr, c - hr, c + hr, c + hr), fill=0)
    return m.resize((s, s), Image.LANCZOS)


def wrench_mask(length, thick):
    k = 4
    L, T = length * k, thick * k
    m = Image.new('L', (L + 2 * T, 3 * T), 0)
    d = ImageDraw.Draw(m)
    cy = 1.5 * T
    d.rounded_rectangle((T, cy - T * .32, L + T, cy + T * .32), int(T * .3), fill=255)
    for cx, open_end in ((T * 1.1, True), (L + T * .9, False)):
        d.ellipse((cx - T, cy - T, cx + T, cy + T), fill=255)
        if open_end:
            d.polygon([(cx - T * 1.2, cy - T * .35), (cx - T * .1, cy - T * .35), (cx - T * .1, cy + T * .35), (cx - T * 1.2, cy + T * .35)], fill=0)
        else:
            d.regular_polygon((cx, cy, T * .45), 6, fill=0)
    return m.resize((m.width // k, m.height // k), Image.LANCZOS)


def ribbon(w, h):
    img = Image.new('RGBA', (int(w + 2 * h), int(h + 14)), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    fold = (120, 20, 20)
    d.polygon([(0, 14), (h * .9, 14), (h * .9, h + 14), (0, h + 14), (h * .35, 14 + h / 2)], fill=fold)
    d.polygon([(w + 2 * h, 14), (w + 1.1 * h, 14), (w + 1.1 * h, h + 14), (w + 2 * h, h + 14), (w + 1.65 * h, 14 + h / 2)], fill=fold)
    d.rectangle((h * .6, 0, w + 1.4 * h, h), fill=RED)
    d.rectangle((h * .6, 4, w + 1.4 * h, 6), fill=tuple(min(255, c + 60) for c in RED))
    d.rectangle((h * .6, h - 6, w + 1.4 * h, h - 4), fill=tuple(max(0, c - 50) for c in RED))
    return img


def background(w, h):
    """Dark garage backdrop: steel-blue spotlight in the middle, brushed grain, vignette."""
    ys, xs = np.mgrid[0:h, 0:w]
    dx, dy = (xs - w / 2) / (w / 2), (ys - h * .46) / (h / 2)
    r = np.sqrt(dx * dx * .7 + dy * dy)
    t = np.clip(1 - r, 0, 1) ** 1.6
    base = np.array([14, 16, 22], float)
    lit = np.array([58, 66, 84], float)
    arr = base[None, None, :] + (lit - base)[None, None, :] * t[:, :, None]
    rng = np.random.default_rng(7)
    # Fett (Dec 16): the old per-row brushed grain and plank lines read as stripes. Now only a fine, even
    # grain (also dithers the spotlight so it never bands) and a soft darker floor.
    arr += rng.normal(0, 1.1, (h, w))[:, :, None]
    fy = h * .80
    floor = np.clip((ys - fy) / (h * .06), 0, 1)
    arr *= (1 - .16 * floor)[:, :, None]
    return Image.fromarray(np.clip(arr, 0, 255).astype('uint8')).convert('RGB')



def credit_logos(pack, out):
    """The 1999 loading screen's logos (Mekada, Snap-on presents, Head Games Publishing), cut out of
    Splash/Loading1 for the intro's credit row. Returns their names, left to right."""
    import numpy as np
    src = os.path.join(pack, 'gfx', 'Gfx24', 'splash', 'loading1.png')
    if not os.path.exists(src):
        return []
    im = Image.open(src).convert('RGBA')
    names = []
    for name, box in (('credit_mekada', (5, 4, 80, 124)), ('credit_snapon', (160, 8, 470, 98)),
                      ('credit_headgames', (545, 4, 637, 98))):
        c = im.crop(box)
        if name == 'credit_snapon':  # only the red name and the gray "presents" (no wall behind)
            a = np.asarray(c).astype(int)
            r, g, b = a[..., 0], a[..., 1], a[..., 2]
            red = (r > 120) & (r - np.maximum(g, b) > 50)
            gray = (np.arange(a.shape[0])[:, None] > 62) & (np.abs(r - g) < 14) & (np.abs(g - b) < 14) & (r > 95)
            m = Image.fromarray(((red | gray) * 255).astype('uint8')).filter(ImageFilter.MaxFilter(3))
            m = m.filter(ImageFilter.GaussianBlur(0.6))
            c.putalpha(m)
            bb = m.getbbox()
            if bb:
                c = c.crop(bb)
        c = c.resize((c.width * 2, c.height * 2), Image.LANCZOS)
        c.save(os.path.join(out, name + '.png'), optimize=True)
        names.append({'name': name, 'w': c.width / 2, 'h': c.height / 2})
    return names

def main(pack, crest_only=False):
    out = os.path.join(pack, 'intro')
    os.makedirs(out, exist_ok=True)
    s = R * S                       # crest size in pixels
    lay = {'scale': S, 'size': R, 'pieces': []}

    def save(name, img, x, y, angle=0.0):
        img.save(os.path.join(out, name + '.png'), optimize=True)
        lay['pieces'].append({'name': name, 'x': round(x / S, 3), 'y': round(y / S, 3), 'angle': angle,
                              'w': round(img.width / S, 3), 'h': round(img.height / S, 3)})

    # Positions are from the crest center (the gear's middle)
    rr = s * .62
    disc = Image.new('RGBA', (int(rr * 2 + 16), int(rr * 2 + 16)), (0, 0, 0, 0))
    dd = ImageDraw.Draw(disc)
    c = disc.width / 2
    sh = Image.new('L', disc.size, 0)
    ImageDraw.Draw(sh).ellipse((c - rr + 4, c - rr + 8, c + rr + 4, c + rr + 8), fill=150)
    disc.alpha_composite(fill(sh.filter(ImageFilter.GaussianBlur(6)), (0, 0, 0)))
    dd.ellipse((c - rr, c - rr, c + rr, c + rr), fill=NAVY, outline=GOLD, width=max(2, int(s * .02)))
    dd.ellipse((c - rr * .9, c - rr * .9, c + rr * .9, c + rr * .9), outline=(48, 58, 96), width=max(1, int(s * .006)))
    save('disc', disc, 0, 0)

    wm = wrench_mask(int(s * 1.7), int(s * .1))
    wr = styled(wm, chrome(wm.size), shadow=(4, 6, (0, 0, 0), 4), outline=(2, (20, 20, 24)))
    save('wrench', wr, 0, 0, 28.0)     # drawn twice: +28 and -28 degrees (the second one mirrored)

    gm = gear_mask(s * .3, s * .24, 14)
    save('gear', styled(gm, goldfill(gm.size), shadow=(4, 6, (0, 0, 0), 4), outline=(3, (40, 30, 10)), bevel=True), 0, 0)

    f = F(s * .13)
    r_txt = s * .5
    txt = 'GEARHEAD GARAGE'
    span = math.radians(200)
    for i, ch in enumerate(txt):
        if ch == ' ':
            continue
        a = -math.pi / 2 - span / 2 + span * i / (len(txt) - 1)
        lm = styled(text_mask(ch, f), (245, 240, 230), shadow=(2, 3, (0, 0, 0), 1), pad=8)
        save('l%02d' % i, lm, r_txt * math.cos(a), r_txt * math.sin(a), round(math.degrees(a + math.pi / 2), 3))

    tm = text_mask('OVERHAULED', F(s * .17), int(s * .03))
    rb = ribbon(tm.width + int(s * .2), int(s * .26))
    save('ribbon', rb, 0, s * .5)
    save('ribbon_text', styled(tm, CREAM, shadow=(2, 3, (90, 10, 10), 0), pad=8), 0, s * .49)

    # glint: a soft white band the game sweeps across the ribbon
    g = Image.new('L', (int(s * .16), int(s * .5)), 0)
    gd = ImageDraw.Draw(g)
    gd.polygon([(g.width * .45, 0), (g.width, 0), (g.width * .55, g.height), (0, g.height)], fill=255)
    g = g.filter(ImageFilter.GaussianBlur(s * .012))
    gi = Image.new('RGBA', g.size, (255, 255, 255, 0))
    gi.putalpha(g.point(lambda v: int(v * .7)))
    save('glint', gi, 0, s * .49)

    # the finished crest (for loading screens, menus and the README), drawn from the same layers
    W, H = int(s * 2.7), int(s * 1.35)
    cx, cy = W / 2, s * .64
    crest = Image.new('RGBA', (W, H), (0, 0, 0, 0))

    def put(img, x, y, ang=0.0, mirror=False):
        if mirror:
            img = img.transpose(Image.FLIP_LEFT_RIGHT)
        if ang:
            img = img.rotate(-ang, expand=True, resample=Image.BICUBIC)
        crest.alpha_composite(img, (int(cx + x - img.width / 2), int(cy + y - img.height / 2)))
    piece = {p['name']: p for p in lay['pieces']}
    put(disc, 0, 0)
    put(wr, 0, 0, 28)
    put(wr, 0, 0, -28, mirror=True)
    put(Image.open(os.path.join(out, 'gear.png')), 0, 0)
    for p in lay['pieces']:
        if p['name'].startswith('l'):
            put(Image.open(os.path.join(out, p['name'] + '.png')), p['x'] * S, p['y'] * S, p['angle'])
    put(rb, 0, s * .5)
    put(Image.open(os.path.join(out, 'ribbon_text.png')), 0, s * .49)
    crest = crest.crop(crest.getbbox())
    crest.save(os.path.join(out, 'crest.png'), optimize=not crest_only)
    if crest_only:
        return
    lay['crest'] = {'w': round(crest.width / S, 3), 'h': round(crest.height / S, 3)}

    # header wordmark (New Design top bar, README): small crest, the name in gold, OVERHAULED on a red tab; 96 px tall
    hh = 96
    cw = int(crest.width * hh / crest.height)
    small = crest.resize((cw, hh), Image.LANCZOS)
    name = styled(text_mask('GEARHEAD GARAGE', F(58)), GOLD, shadow=(3, 3, (0, 0, 0), 0), pad=6)
    tab_t = text_mask('OVERHAULED', F(30), 4)
    tab = Image.new('RGBA', (tab_t.width + 28, tab_t.height + 14), (0, 0, 0, 0))
    ImageDraw.Draw(tab).rounded_rectangle((0, 0, tab.width - 1, tab.height - 1), 6, fill=RED)
    tab.alpha_composite(fill(tab_t, CREAM), (14, 7))
    head = Image.new('RGBA', (cw + 14 + name.width + 12 + tab.width, hh), (0, 0, 0, 0))
    head.alpha_composite(small, (0, 0))
    head.alpha_composite(name, (cw + 14, (hh - name.height) // 2))
    head.alpha_composite(tab, (cw + 14 + name.width + 12, (hh - tab.height) // 2 + 2))
    head.save(os.path.join(out, 'header.png'), optimize=True)

    background(1920, 1080).save(os.path.join(out, 'bg.jpg'), quality=90)
    lay['credits'] = credit_logos(pack, out)
    with open(os.path.join(out, 'layout.json'), 'w') as fh:
        json.dump(lay, fh, indent=1)
    print('intro art: %d pieces, crest %dx%d px' % (len(lay['pieces']), crest.width, crest.height))


if __name__ == '__main__':
    main(sys.argv[1])
