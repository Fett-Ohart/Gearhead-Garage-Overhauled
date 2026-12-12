#!/usr/bin/env python3
# The Enhanced decal pack (decals/extra): new stickers drawn in the original style, white shapes on black
# (black = see-through, white takes the chosen paint colour). Writes the pictures, their 4x copies for the
# upscaled art (hd/), and extra.dpk.json in the converted tagged format (1100 id .. 1105 image; 1106 = unlock
# key, our own tag: the decal stays out of the catalog until a story job or special customer unlocks it).
# Usage: python3 tools/make_decals.py <out dir>   (writes <out>/decals/extra and <out>/hd/decals/extra)
import json, math, sys, os
from PIL import Image, ImageDraw, ImageFont
S = 16  # supersample: the 1x picture and the 4x hd copy both come from this
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
OBL = '/usr/share/fonts/truetype/freefont/FreeSansBoldOblique.ttf'
root = sys.argv[1]
out = os.path.join(root, 'decals', 'extra'); hd = os.path.join(root, 'hd', 'decals', 'extra')
os.makedirs(out, exist_ok=True); os.makedirs(hd, exist_ok=True)
made = []

def canvas(w, h):
    im = Image.new('L', (w * S, h * S), 0); return im, ImageDraw.Draw(im)
def done(im, w, h, name):
    im.resize((w, h), Image.LANCZOS).convert('RGB').save(f'{out}/{name}.png')
    im.resize((w * 4, h * 4), Image.LANCZOS).convert('RGB').save(f'{hd}/{name}.png')
    made.append(name)
def font(path, px): return ImageFont.truetype(path, px * S)
def centered(d, W, y, text, f, fill=255, stroke=0):
    tw = d.textlength(text, font=f); d.text(((W - tw) / 2, y), text, font=f, fill=fill, stroke_width=stroke, stroke_fill=255)

def bezier(p0, p1, p2, p3, n=60):
    return [((1-t)**3*p0[0]+3*(1-t)**2*t*p1[0]+3*(1-t)*t*t*p2[0]+t**3*p3[0],
             (1-t)**3*p0[1]+3*(1-t)**2*t*p1[1]+3*(1-t)*t*t*p2[1]+t**3*p3[1]) for t in [i/n for i in range(n+1)]]
def stroke(d, pts, w0, w1):  # tapered line
    for i in range(len(pts)-1):
        t = i/(len(pts)-1); w = (w0 + (w1-w0)*t) * S
        a, b = pts[i], pts[i+1]
        d.line([(a[0]*S, a[1]*S), (b[0]*S, b[1]*S)], fill=255, width=max(1, int(w)))
        d.ellipse([b[0]*S-w/2, b[1]*S-w/2, b[0]*S+w/2, b[1]*S+w/2], fill=255)

# 1 Pinstripe scroll (symmetric, Kustom style)
im, d = canvas(128, 64)
for sgn in (1, -1):
    m = lambda p: (64 + sgn*p[0], p[1])
    stroke(d, bezier(m((2,32)), m((20,10)), m((40,10)), m((46,26))), 3.4, 1.2)
    stroke(d, bezier(m((46,26)), m((50,36)), m((40,40)), m((36,32))), 1.0, 0.6)
    stroke(d, bezier(m((2,32)), m((22,52)), m((48,54)), m((60,40))), 3.4, 1.0)
    stroke(d, bezier(m((60,40)), m((62,34)), m((56,30)), m((54,36))), 0.8, 0.5)
d.ellipse([(64-3)*S, (32-3)*S, (64+3)*S, (32+3)*S], fill=255)
done(im, 128, 64, 'pinstripe_scroll')
# 2 Pinstripe line (long thin double line with tapered ends)
im, d = canvas(128, 24)
stroke(d, [(4+i, 9) for i in range(0, 121, 2)], 0.6, 2.2); stroke(d, [(124-i, 15) for i in range(0, 121, 2)], 0.6, 2.2)
done(im, 128, 24, 'pinstripe_double')
# 3 Racing stripes (twin bands)
im, d = canvas(64, 128)
d.rectangle([6*S, 0, 26*S, 128*S], fill=255); d.rectangle([38*S, 0, 58*S, 128*S], fill=255)
done(im, 64, 128, 'racing_stripes')
# 4 Lightning bolt
im, d = canvas(64, 96)
d.polygon([(p[0]*S, p[1]*S) for p in [(38,2),(10,52),(30,52),(20,94),(56,36),(35,36),(48,2)]], fill=255)
done(im, 64, 96, 'lightning')
# 5 Shark teeth (mouth with teeth, white with black teeth gaps)
im, d = canvas(128, 64)
d.pieslice([2*S, -50*S, 126*S, 62*S], 0, 180, fill=255)
for i in range(9):
    x = 10 + i * 12
    top = 10 + 0.0*i
    d.polygon([(x*S, 6*S), ((x+12)*S, 6*S), ((x+6)*S, 26*S)], fill=0)
for i in range(8):
    x = 22 + i * 11
    d.polygon([(x*S, 58*S), ((x+11)*S, 58*S), ((x+5.5)*S, 40*S)], fill=0)
done(im, 128, 64, 'shark_teeth')
# 6 Horseshoe
im, d = canvas(80, 80)
d.arc([8*S, 6*S, 72*S, 70*S], 150, 390, fill=255, width=13*S)
d.rectangle([8*S, 52*S, 22*S, 76*S], fill=255); d.rectangle([58*S, 52*S, 72*S, 76*S], fill=255)
for a in (165, 200, 240, 300, 340, 375):
    r = 26; cx, cy = 40 + r*math.cos(math.radians(a)), 38 + r*math.sin(math.radians(a))
    d.ellipse([(cx-2.2)*S, (cy-2.2)*S, (cx+2.2)*S, (cy+2.2)*S], fill=0)
im = im.transpose(Image.FLIP_TOP_BOTTOM)
done(im, 80, 80, 'horseshoe')
# 7 Hank's Bar H ranch brand
im, d = canvas(96, 80)
f = font(BOLD, 56); centered(d, 96*S, 14*S, 'H', f)
d.rectangle([10*S, 6*S, 86*S, 13*S], fill=255)
done(im, 96, 80, 'bar_h_brand')
# 8 Vinnie's Speed Shop (round badge)
im, d = canvas(100, 100)
d.ellipse([2*S, 2*S, 98*S, 98*S], fill=255); d.ellipse([9*S, 9*S, 91*S, 91*S], fill=0)
centered(d, 100*S, 22*S, "VINNIE'S", font(BOLD, 14)); centered(d, 100*S, 40*S, 'SPEED', font(OBL, 18)); centered(d, 100*S, 60*S, 'SHOP', font(BOLD, 14))
done(im, 100, 100, 'vinnies_speed_shop')
# 9 Pit Crew (crossed wrenches + text)
im, d = canvas(100, 100)
def wrench(ang):
    c, s = math.cos(ang), math.sin(ang)
    def r(x, y): return ((50 + x*c - y*s)*S, (42 + x*s + y*c)*S)
    d.polygon([r(-34,-4), r(34,-4), r(34,4), r(-34,4)], fill=255)
    for e in (-38, 38):
        cx, cy = r(e, 0); d.ellipse([cx-9*S, cy-9*S, cx+9*S, cy+9*S], fill=255)
        ox, oy = r(e + (5 if e > 0 else -5), 0); d.ellipse([ox-4.5*S, oy-4.5*S, ox+4.5*S, oy+4.5*S], fill=0)
wrench(math.radians(40)); wrench(math.radians(-40))
centered(d, 100*S, 76*S, 'PIT CREW', font(BOLD, 15))
done(im, 100, 100, 'pit_crew')
# 10 Pine Ridge ranger badge (star in a shield)
im, d = canvas(84, 100)
d.polygon([(p[0]*S, p[1]*S) for p in [(4,6),(42,0),(80,6),(78,58),(42,98),(6,58)]], fill=255)
d.polygon([(p[0]*S, p[1]*S) for p in [(11,12),(42,7),(73,12),(71,55),(42,89),(13,55)]], fill=0)
pts = []
for k in range(10):
    r = 22 if k % 2 == 0 else 9; a = -math.pi/2 + k*math.pi/5
    pts.append(((42 + r*math.cos(a))*S, (44 + r*math.sin(a))*S))
d.polygon(pts, fill=255)
done(im, 84, 100, 'ranger_badge')
# 11 Speedway numbers (slanted, outlined) 1 7 3
for n in '0123456789':
    im, d = canvas(64, 80)
    f = font(OBL, 70); bb = d.textbbox((0, 0), n, font=f, stroke_width=5*S)
    d.text(((64*S - (bb[2]-bb[0]))/2 - bb[0], (80*S - (bb[3]-bb[1]))/2 - bb[1]), n, font=f, fill=0, stroke_width=5*S, stroke_fill=255)
    done(im, 64, 80, f'speedway_{n}')
# 12 Dice
im, d = canvas(100, 70)
for (x, y, r, pips) in ((8, 10, 0, (1,0,1,0,1,0,1)), (52, 16, 0, (1,1,1,0,1,1,1))):
    d.rounded_rectangle([x*S, y*S, (x+42)*S, (y+42)*S], radius=7*S, fill=255)
    spots = [(0.25,0.25),(0.75,0.25),(0.25,0.5),(0.5,0.5),(0.75,0.5),(0.25,0.75),(0.75,0.75)]
    for on, (u, v) in zip(pips, spots):
        if on: cx, cy = x + 42*u, y + 42*v; d.ellipse([(cx-4.5)*S, (cy-4.5)*S, (cx+4.5)*S, (cy+4.5)*S], fill=0)
done(im, 100, 70, 'dice')

# The pack: id, name, price, copies, unlock key ("" = on sale from the start).
PACK = [
    ('pinstripe_scroll', 'Pinstripe Scroll', 15, 4, ''),
    ('pinstripe_double', 'Pinstripe Line', 10, 6, ''),
    ('racing_stripes', 'Racing Stripes', 20, 4, ''),
] + [(f'speedway_{n}', f'Speedway {n}', 10, 5, '') for n in '0123456789'] + [
    ('ranger_badge', 'Ranger Badge', 10, 5, 'decal:ranger_badge'),
    ('vinnies_speed_shop', "Vinnie's Speed Shop", 10, 5, 'decal:vinnies_speed_shop'),
    ('bar_h_brand', 'Bar H Brand', 10, 5, 'decal:bar_h_brand'),
    ('pit_crew', 'Pit Crew', 10, 5, 'decal:pit_crew'),
    ('shark_teeth', 'Shark Teeth', 15, 4, 'decal:shark_teeth'),
    ('lightning', 'Lightning Bolt', 10, 5, 'decal:lightning'),
    ('dice', 'Lucky Dice', 10, 5, 'decal:dice'),
    ('horseshoe', 'Horseshoe', 10, 5, 'decal:horseshoe'),
]
recs = []
for k, (img, name, price, copies, unlock) in enumerate(PACK):
    assert img in made, img
    f = [{'tag': 1100, 'value': 6000 + k}, {'tag': 1101, 'value': name}, {'tag': 1102, 'value': float(price)},
         {'tag': 1104, 'value': copies}, {'tag': 1103, 'value': 1}, {'tag': 1105, 'value': {'image': img + '.png'}}]
    if unlock: f.append({'tag': 1106, 'value': unlock})
    recs.append({'tag': 101, 'value': f})
json.dump([{'tag': 2, 'value': [{'tag': 0, 'value': 1}] + recs}], open(os.path.join(out, 'extra.dpk.json'), 'w'), indent=1)
print(len(recs), 'decals')
