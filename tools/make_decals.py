#!/usr/bin/env python3
# The Enhanced decal pack (decals/extra): new stickers drawn in the original style, white shapes on black
# (black = see-through, white takes the chosen paint colour). Writes the pictures, their 4x copies for the
# upscaled art (hd/), and extra.dpk.json in the converted tagged format (1100 id .. 1105 image; 1106 = unlock
# key, our own tag: the decal stays out of the catalog until a story job or special customer unlocks it;
# 1107 = catalog section, also ours).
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


# ---- Emblems (batch 1): 30 symbols & signs, 30 animals & characters. None repeats an original sticker
# (skulls, reaper, cobra, smiley, scorpion, spider, eagle, phoenix, flames, checkered flags, plain shapes).
DJ = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
FS = '/usr/share/fonts/truetype/freefont/FreeSerif.ttf'
class Pen:
    """A 100 x 100 drawing box (scaled to w x h) on a supersampled canvas."""
    def __init__(self, w=96, h=96):
        self.w, self.h = w, h
        self.im, self.d = canvas(w, h)
        self.k = S * min(w, h) / 100.0
        self.ox, self.oy = (w * S - 100 * self.k) / 2, (h * S - 100 * self.k) / 2
    def p(self, x, y): return (self.ox + x * self.k, self.oy + y * self.k)
    def poly(self, pts, fill=255): self.d.polygon([self.p(x, y) for x, y in pts], fill=fill)
    def ell(self, cx, cy, rx, ry=None, fill=255):
        ry = rx if ry is None else ry
        a, b = self.p(cx - rx, cy - ry), self.p(cx + rx, cy + ry); self.d.ellipse([a, b], fill=fill)
    def rect(self, x0, y0, x1, y1, fill=255, r=0):
        x0, x1 = min(x0, x1), max(x0, x1); y0, y1 = min(y0, y1), max(y0, y1)
        a, b = self.p(x0, y0), self.p(x1, y1)
        if r: self.d.rounded_rectangle([a, b], radius=r * self.k, fill=fill)
        else: self.d.rectangle([a, b], fill=fill)
    def line(self, pts, wd, fill=255):
        self.d.line([self.p(x, y) for x, y in pts], fill=fill, width=max(1, int(wd * self.k)), joint='curve')
        for x, y in (pts[0], pts[-1]): self.ell(x, y, wd / 2, fill=fill)
    def arc(self, cx, cy, r, a0, a1, wd, fill=255):
        a, b = self.p(cx - r, cy - r), self.p(cx + r, cy + r); self.d.arc([a, b], a0, a1, fill=fill, width=max(1, int(wd * self.k)))
    def curve(self, p0, p1, p2, p3, wd, fill=255): self.line(bezier(p0, p1, p2, p3, 40), wd, fill)
    def blob(self, pts, fill=255):  # a closed shape through bezier segments (p0,c1,c2,p1, c1,c2,p2, ...)
        out = []
        for i in range(0, len(pts) - 3, 3): out += bezier(pts[i], pts[i + 1], pts[i + 2], pts[i + 3], 24)
        self.poly(out, fill)
    def glyph(self, ch, path=DJ, size=86, dy=0):
        f = ImageFont.truetype(path, int(size * self.k)); bb = self.d.textbbox((0, 0), ch, font=f)
        x = (self.w * S - (bb[2] - bb[0])) / 2 - bb[0]; y = (self.h * S - (bb[3] - bb[1])) / 2 - bb[1] + dy * self.k
        self.d.text((x, y), ch, font=f, fill=255)
    def mirror(self, pts): return pts + [(100 - x, y) for x, y in reversed(pts)]
    def save(self, name): done(self.im, self.w, self.h, name)

EMBLEMS = []  # (image, name, section)
def emblem(name, section):
    def wrap(fn):
        EMBLEMS.append((fn.__name__, name, section)); pen = Pen(); fn(pen); pen.save(fn.__name__); return fn
    return wrap

SYM, ANI = 'symbols', 'animals'
for img, name, ch, path, size in [
        ('peace', 'Peace', '☮', DJ, 92), ('yin_yang', 'Yin Yang', '☯', DJ, 92),
        ('radiation', 'Radiation', '☢', DJ, 92), ('biohazard', 'Biohazard', '☣', DJ, 92),
        ('anchor', 'Anchor', '⚓', DJ, 92), ('spade', 'Spade', '♠', DJ, 92), ('club', 'Club', '♣', DJ, 92),
        ('heart', 'Heart', '♥', DJ, 92), ('diamond', 'Diamond', '♦', DJ, 92), ('crown', 'Crown', '♛', DJ, 92),
        ('gear', 'Gear', '⚙', DJ, 92), ('sun', 'Sun', '☀', DJ, 92), ('moon', 'Crescent Moon', '☾', DJ, 92),
        ('plane', 'Plane', '✈', DJ, 92), ('notes', 'Music Notes', '♫', DJ, 92), ('shamrock', 'Shamrock', '☘', DJ, 92),
        ('flower', 'Flower', '✿', DJ, 92), ('star_burst', 'Star Burst', '\u2738', DJ, 92), ('atom', 'Atom', '⚛', DJ, 92),
        ('swords', 'Crossed Swords', '⚔', DJ, 92), ('hammer_pick', 'Hammer and Pick', '⚒', DJ, 92),
        ('nautical_star', 'Nautical Star', '✪', DJ, 92),
        ('ship_wheel', 'Ship Wheel', '☸', DJ, 92), ('warning', 'Warning', '⚠', DJ, 92)]:
    pen = Pen(); pen.glyph(ch, path, size); pen.save(img); EMBLEMS.append((img, name, SYM))

@emblem('8-Ball', SYM)
def eight_ball(p):
    p.ell(50, 50, 46); p.ell(50, 44, 20, fill=0)
    f = ImageFont.truetype(DJ, int(30 * p.k)); bb = p.d.textbbox((0, 0), '8', font=f)
    x, y = p.p(50, 44); p.d.text((x - (bb[2] + bb[0]) / 2, y - (bb[3] + bb[1]) / 2), '8', font=f, fill=255)
@emblem('Bullseye', SYM)
def bullseye(p):
    for r, c in ((46, 255), (37, 0), (28, 255), (19, 0), (10, 255)): p.ell(50, 50, r, fill=c)
@emblem('Spark Plug', SYM)
def spark_plug(p):
    p.rect(44, 2, 56, 14, r=2); p.rect(38, 14, 62, 44, r=6); p.rect(34, 44, 66, 56)
    for y in (58, 64, 70, 76): p.rect(40, y, 60, y + 4)
    p.rect(47, 80, 53, 92); p.line([(53, 92), (60, 92), (60, 86)], 4)
@emblem('Crossed Pistons', SYM)
def crossed_pistons(p):
    for sgn in (1, -1):
        c, s = math.cos(math.radians(45 * sgn)), math.sin(math.radians(45 * sgn))
        R = lambda x, y: (50 + x * c - y * s, 50 + x * s + y * c)
        p.poly([R(-10, -44), R(10, -44), R(10, -18), R(-10, -18)])          # piston head
        p.poly([R(-3, -18), R(3, -18), R(3, 30), R(-3, 30)])                # rod
        cx, cy = R(0, 34); p.ell(cx, cy, 8); p.ell(cx, cy, 3.5, fill=0)
        for yy in (-39, -33, -27):
            a, b = R(-10, yy), R(10, yy); p.line([a, b], 1.6, fill=0)
@emblem('Winged Wheel', SYM)
def winged_wheel(p):
    p.ell(50, 54, 22); p.ell(50, 54, 15, fill=0); p.ell(50, 54, 5)
    for a in range(0, 360, 45):
        p.line([(50, 54), (50 + 15 * math.cos(math.radians(a)), 54 + 15 * math.sin(math.radians(a)))], 2.5)
    for sgn in (1, -1):
        for i in range(4):
            y = 36 + i * 9; x0 = 50 + sgn * 24; x1 = 50 + sgn * (48 - i * 6)
            p.poly([(x0, y), (x1, y - 3), (x1 - sgn * 4, y + 6), (x0, y + 7)])

# Animals & characters
@emblem('Comet', SYM)
def comet(p):
    p.ell(72, 28, 18)
    for k, (dx, w) in enumerate(((0, 10), (-12, 6), (12, 6), (-22, 3.5), (22, 3.5))):
        a = math.radians(135); ex, ey = 72 + 86 * math.cos(a) + dx * 0.5, 28 + 86 * math.sin(a) + dx * 0.5
        sx, sy = 72 + dx * 0.55, 28 + dx * 0.55
        stroke = [(sx + (ex - sx) * t, sy + (ey - sy) * t) for t in [i / 30 for i in range(31)]]
        for i in range(len(stroke) - 1):
            t = i / 30; wd = w * (1 - t) + 0.6
            p.line([stroke[i], stroke[i + 1]], wd)

@emblem('Horse Head', ANI)
def horse_head(p): p.glyph('♞', DJ, 96)
@emblem('Bat', ANI)
def bat(p):
    p.poly([(50, 30), (56, 22), (58, 34), (70, 30), (98, 34), (90, 46), (86, 62), (76, 54), (66, 64), (58, 56), (50, 70),
            (42, 56), (34, 64), (24, 54), (14, 62), (10, 46), (2, 34), (30, 30), (42, 34), (44, 22)])
@emblem('Paw Print', ANI)
def paw(p):
    p.blob([(50, 50), (70, 50), (82, 70), (74, 84), (66, 94), (56, 88), (50, 88), (44, 88), (34, 94), (26, 84), (18, 70), (30, 50), (50, 50)])
    for x, y, r in ((24, 38, 10), (40, 22, 11), (60, 22, 11), (76, 38, 10)): p.ell(x, y, r * 0.85, r)
@emblem('Shark Fin', ANI)
def shark_fin(p):
    p.blob([(6, 74), (30, 62), (40, 24), (66, 6), (58, 30), (62, 58), (94, 74)])
    p.rect(4, 72, 96, 76)
    pts = [(x, 86 + 5 * math.sin(x / 100 * 4 * math.pi)) for x in range(4, 97, 2)]
    p.line(pts, 5)

@emblem('Fish', ANI)
def fish(p):
    p.blob([(8, 50), (30, 22), (66, 22), (78, 50), (66, 78), (30, 78), (8, 50)])
    p.poly([(74, 50), (98, 28), (92, 50), (98, 72)]); p.ell(26, 44, 5, fill=0); p.arc(48, 50, 22, 120, 240, 3, fill=0)
@emblem('Butterfly', ANI)
def butterfly(p):
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.blob([m(2, 46), m(10, 10), m(46, 4), m(44, 28), m(42, 46), m(20, 50), m(2, 46)])
        p.blob([m(2, 54), m(24, 52), m(40, 70), m(30, 88), m(18, 98), m(4, 80), m(2, 54)])
        p.ell(50 + sgn * 24, 26, 6, fill=0); p.ell(50 + sgn * 18, 72, 4, fill=0)
        p.curve(m(1, 22), m(4, 10), m(10, 4), m(18, 2), 2)
    p.ell(50, 54, 4, 30)
@emblem('Bull Head', ANI)
def bull(p):
    p.blob([(28, 36), (24, 62), (38, 94), (50, 94), (62, 94), (76, 62), (72, 36)])
    p.rect(28, 30, 72, 40)
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.blob([m(20, 30), m(40, 34), m(48, 26), m(46, 6), m(40, 18), m(36, 24), m(20, 22)])
        p.poly([m(22, 36), m(40, 44), m(28, 50)])
        p.poly([m(6, 52), m(16, 48), m(14, 58)], fill=0)
        p.ell(50 + sgn * 9, 82, 4, 5, fill=0)
    p.arc(50, 90, 9, 200, 340, 3, fill=0)

@emblem('Ram Horns', ANI)
def ram(p):
    p.blob([(36, 30), (34, 60), (44, 92), (50, 92), (56, 92), (66, 60), (64, 30), (36, 30)])
    for sgn in (1, -1):
        cx = 50 + sgn * 28; p.ell(cx, 36, 20); p.ell(cx, 36, 10, fill=0); p.ell(cx + sgn * 2, 38, 4)
        p.ell(50 + sgn * 8, 56, 3.5, fill=0)
@emblem('Cat Face', ANI)
def cat(p):
    p.ell(50, 58, 40, 34)
    for sgn in (1, -1): p.poly([(50 + sgn * 14, 30), (50 + sgn * 40, 4), (50 + sgn * 38, 46)])
    for sgn in (1, -1):
        p.ell(50 + sgn * 16, 52, 7, 9, fill=0); p.ell(50 + sgn * 16, 52, 2, 7)
        for dy in (-4, 4): p.line([(50 + sgn * 26, 70 + dy), (50 + sgn * 48, 66 + dy * 2)], 1.6, fill=0)
    p.poly([(44, 64), (56, 64), (50, 71)], fill=0)
@emblem('Owl', ANI)
def owl(p):
    p.blob([(50, 10), (82, 10), (86, 60), (70, 86), (60, 98), (40, 98), (30, 86), (14, 60), (18, 10), (50, 10)])
    for sgn in (1, -1):
        p.poly([(50 + sgn * 18, 14), (50 + sgn * 36, 0), (50 + sgn * 34, 22)])
        p.ell(50 + sgn * 16, 38, 13, fill=0); p.ell(50 + sgn * 16, 38, 6); p.ell(50 + sgn * 16, 38, 3, fill=0)
    p.poly([(45, 48), (55, 48), (50, 60)], fill=0)
    for i in range(3): p.arc(50, 76 + i * 6, 14, 30, 150, 2, fill=0)
@emblem('Wolf Head', ANI)
def wolf(p):  # low-poly, tribal look
    p.poly(p.mirror([(50, 96), (38, 80), (24, 60), (12, 40), (14, 4), (30, 24), (42, 22)]))
    for sgn in (1, -1):
        p.poly([(50 + sgn * 8, 46), (50 + sgn * 22, 40), (50 + sgn * 18, 50)], fill=0)
        p.poly([(50, 62), (50 + sgn * 14, 58), (50 + sgn * 24, 68), (50, 72)], fill=0)
    p.poly([(44, 78), (56, 78), (50, 88)], fill=0)
@emblem('Fox Head', ANI)
def fox(p):
    p.poly(p.mirror([(50, 92), (30, 66), (6, 44), (10, 4), (30, 30), (40, 30)]))
    for sgn in (1, -1):
        p.poly([(50 + sgn * 8, 48), (50 + sgn * 24, 44), (50 + sgn * 16, 54)], fill=0)
        p.poly([(50 + sgn * 6, 66), (50 + sgn * 30, 54), (50 + sgn * 34, 60), (50 + sgn * 8, 76)], fill=0)
    p.ell(50, 86, 5)
@emblem('Bear Track', ANI)
def bear_track(p):
    p.blob([(50, 44), (78, 44), (86, 70), (72, 86), (60, 96), (40, 96), (28, 86), (14, 70), (22, 44), (50, 44)])
    for i, x in enumerate((14, 30, 50, 70, 86)):
        y = 30 if i in (0, 4) else 18; p.ell(x, y, 8, 10); p.poly([(x - 4, y - 8), (x + 4, y - 8), (x, y - 18)])
@emblem('Swallow', ANI)
def swallow(p):
    p.blob([(16, 40), (34, 30), (60, 34), (74, 46), (80, 60), (66, 66), (50, 62), (34, 58), (16, 50), (16, 40)])
    p.poly([(10, 40), (20, 34), (22, 46)])
    p.poly([(36, 40), (60, 4), (98, 0), (70, 24), (58, 44)])
    p.poly([(64, 56), (98, 92), (84, 66), (98, 70), (78, 54)])
    p.ell(26, 40, 2.5, fill=0)
@emblem('Dragonfly', ANI)
def dragonfly(p):
    p.ell(50, 16, 7); p.rect(47, 20, 53, 96, r=3)
    for sgn in (1, -1):
        p.ell(50 + sgn * 26, 28, 26, 8); p.ell(50 + sgn * 22, 44, 22, 7)
@emblem('Bee', ANI)
def bee(p):
    for sgn in (1, -1): p.ell(50 + sgn * 22, 26, 20, 14)
    p.ell(50, 60, 26, 34)
    for y in (48, 62, 76): p.rect(20, y, 80, y + 6, fill=0)
    p.poly([(44, 92), (56, 92), (50, 100)]); p.ell(50, 24, 12)
    for sgn in (1, -1): p.curve((50 + sgn * 4, 14), (50 + sgn * 6, 4), (50 + sgn * 14, 2), (50 + sgn * 18, 4), 2)
@emblem('Ladybug', ANI)
def ladybug(p):
    p.ell(50, 58, 38, 40); p.ell(50, 18, 16, 12); p.line([(50, 22), (50, 98)], 3, fill=0)
    for x, y, r in ((34, 44, 7), (66, 44, 7), (30, 68, 6), (70, 68, 6), (40, 86, 5), (60, 86, 5)): p.ell(x, y, r, fill=0)
    for sgn in (1, -1): p.ell(50 + sgn * 7, 14, 3, fill=0)
@emblem('Turtle', ANI)
def turtle(p):
    p.ell(50, 54, 34, 30); p.ell(50, 14, 10, 12)
    for sgn in (1, -1):
        p.ell(50 + sgn * 34, 32, 10, 7); p.ell(50 + sgn * 34, 78, 10, 7)
    p.poly([(46, 84), (54, 84), (50, 98)])
    hexes = [(50, 54)] + [(50 + 18 * math.cos(math.radians(a)), 54 + 16 * math.sin(math.radians(a))) for a in range(30, 390, 60)]
    for hx, hy in hexes:
        p.poly([(hx + 8 * math.cos(math.radians(a)), hy + 7 * math.sin(math.radians(a))) for a in range(0, 360, 60)], fill=0)
        p.poly([(hx + 6 * math.cos(math.radians(a)), hy + 5 * math.sin(math.radians(a))) for a in range(0, 360, 60)])
@emblem('Octopus', ANI)
def octopus(p):
    p.ell(50, 30, 30, 28)
    for i in range(6):
        x = 24 + i * 10.4; sgn = -1 if i < 3 else 1
        p.curve((x, 50), (x + sgn * 4, 70), (x - sgn * 10, 80), (x + sgn * 6, 96), 7)
    for sgn in (1, -1): p.ell(50 + sgn * 12, 32, 6, 7, fill=0)
@emblem('Ghost', ANI)
def ghost(p):
    p.blob([(20, 50), (20, 4), (80, 4), (80, 50), (80, 70), (82, 90), (84, 98)])
    p.poly([(20, 40), (80, 40), (84, 98), (70, 86), (58, 98), (50, 86), (42, 98), (30, 86), (16, 98)])
    for sgn in (1, -1): p.ell(50 + sgn * 13, 36, 7, 10, fill=0)
    p.ell(50, 60, 7, 9, fill=0)
@emblem('Alien', ANI)
def alien(p):
    p.blob([(50, 4), (90, 4), (92, 44), (70, 74), (60, 96), (40, 96), (30, 74), (8, 44), (10, 4), (50, 4)])
    for sgn in (1, -1): p.poly([(50 + sgn * 8, 50), (50 + sgn * 36, 30), (50 + sgn * 34, 44), (50 + sgn * 14, 58)], fill=0)
    p.line([(44, 80), (56, 80)], 2, fill=0)
@emblem('Robot', ANI)
def robot(p):
    p.rect(18, 22, 82, 80, r=8); p.line([(50, 22), (50, 8)], 4); p.ell(50, 6, 6)
    for sgn in (1, -1): p.ell(50 + sgn * 16, 44, 9, fill=0); p.ell(50 + sgn * 16, 44, 4); p.rect(50 + sgn * 32, 40, 50 + sgn * 40, 60)
    p.rect(30, 62, 70, 72, fill=0)
    for x in (38, 46, 54, 62): p.rect(x, 62, x + 2, 72)
    p.rect(40, 80, 60, 92)
@emblem('Devil', ANI)
def devil(p):
    p.blob([(50, 20), (82, 20), (82, 56), (64, 80), (56, 96), (44, 96), (36, 80), (18, 56), (18, 20), (50, 20)])
    for sgn in (1, -1):
        p.poly([(50 + sgn * 22, 24), (50 + sgn * 44, 2), (50 + sgn * 34, 28)])
        p.poly([(50 + sgn * 6, 44), (50 + sgn * 26, 36), (50 + sgn * 22, 50)], fill=0)
    p.blob([(32, 62), (42, 72), (58, 72), (68, 62), (60, 66), (40, 66), (32, 62)], fill=0)
    p.poly([(44, 84), (56, 84), (50, 100)])
@emblem('Angel Wings', ANI)
def angel_wings(p):
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.blob([m(4, 40), m(10, 16), m(30, 6), m(48, 10), m(44, 26), m(30, 36), m(4, 46)])
        for i in range(4):
            y = 40 + i * 12; L = 44 - i * 8
            p.blob([m(4, y), m(14, y - 6), m(L, y - 4), m(L + 4, y + 2), m(L - 6, y + 8), m(14, y + 8), m(4, y + 6)])
    p.arc(50, 10, 13, 0, 360, 3)

@emblem('Crab', ANI)
def crab(p):
    p.ell(50, 60, 30, 20)
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.line([m(22, 50), m(34, 30), m(36, 20)], 5); p.ell(50 + sgn * 36, 16, 10, 8); p.poly([m(32, 8), m(42, 4), m(38, 14)], fill=0)
        for i in range(3): p.line([m(26, 62 + i * 6), m(44, 70 + i * 8), m(46, 82 + i * 6)], 3.5)
        p.line([m(8, 42), m(10, 32)], 2.5); p.ell(50 + sgn * 10, 30, 3.5)
@emblem('Rabbit', ANI)
def rabbit(p):
    p.ell(50, 66, 30, 28)
    for sgn in (1, -1): p.ell(50 + sgn * 14, 24, 9, 24); p.ell(50 + sgn * 14, 26, 4, 18, fill=0)
    for sgn in (1, -1): p.ell(50 + sgn * 12, 60, 5, 6, fill=0)
    p.poly([(46, 72), (54, 72), (50, 77)], fill=0)
@emblem('Antlers', ANI)
def antlers(p):
    p.blob([(50, 46), (62, 46), (62, 70), (56, 92), (50, 98), (44, 92), (38, 70), (38, 46), (50, 46)])
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.curve(m(10, 48), m(24, 36), m(36, 24), m(46, 4), 5)
        for (a, b) in (((22, 38), (16, 18)), ((30, 30), (38, 12)), ((36, 22), (48, 18))): p.line([m(*a), m(*b)], 4)
@emblem('Dolphin', ANI)
def dolphin(p):
    out = bezier((4, 70), (20, 18), (74, 8), (96, 52), 40) + bezier((96, 52), (80, 34), (40, 34), (16, 76), 40)
    p.poly(out)
    p.poly([(50, 22), (56, 4), (64, 26)])
    p.poly([(36, 46), (30, 62), (46, 50)])
    p.poly([(10, 64), (0, 88), (14, 78), (22, 92), (20, 70)])
    p.ell(80, 34, 2.5, fill=0)

@emblem('Frog', ANI)
def frog(p):
    p.ell(50, 64, 42, 30)
    for sgn in (1, -1): p.ell(50 + sgn * 24, 30, 16); p.ell(50 + sgn * 24, 30, 9, fill=0); p.ell(50 + sgn * 22, 28, 3)
    p.arc(50, 58, 28, 30, 150, 3, fill=0)
@emblem('Snail', ANI)
def snail(p):
    p.blob([(4, 86), (10, 74), (50, 74), (96, 76), (96, 86), (60, 92), (4, 92), (4, 86)])
    p.ell(52, 48, 34); r = 30.0
    pts = [(52 + (r * (1 - t / 1080)) * math.cos(math.radians(t)), 48 + (r * (1 - t / 1080)) * math.sin(math.radians(t))) for t in range(0, 900, 10)]
    p.line(pts, 3.5, fill=0)
    for sgn in (0, 8): p.line([(10 + sgn, 76), (6 + sgn * 1.5, 56)], 3); p.ell(6 + sgn * 1.5, 54, 3.5)


# ---- Batch 2: letters, a stencil number set, stripes, flames, flags, shapes and December stickers.
SERIF_BI = '/usr/share/fonts/truetype/freefont/FreeSerifBoldItalic.ttf'
EXTRA2 = []  # (image, name, section, recolour)
def letter_set(style, path, size):
    for ch in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ':
        pen = Pen(64, 80); pen.glyph(ch, path, size); name = f'{style.lower()}_{ch.lower()}'; pen.save(name)
        EXTRA2.append((name, f'{style} {ch}', 'letters', 1))
letter_set('Block', DJ, 96)
letter_set('Classic', SERIF_BI, 100)
for n in '0123456789':  # stencil: bold digits with the bridges cut out
    pen = Pen(64, 80); pen.glyph(n, DJ, 96)
    pen.rect(0, 46, 100, 54, fill=0) if n not in '17' else pen.rect(0, 40, 100, 46, fill=0)
    if n in '0689': pen.rect(46, 0, 54, 14, fill=0)
    pen.save(f'stencil_{n}'); EXTRA2.append((f'stencil_{n}', f'Stencil {n}', 'numbers', 1))

def wide(name, title, section, w, h, fn, recolour=1):
    pen = Pen(w, h); pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
    fn(pen, w * 100.0 / h); pen.save(name); EXTRA2.append((name, title, section, recolour))
# Stripes (x runs 0..W where W = 100 * w / h)
wide('rally_stripe', 'Rally Stripe', 'stripes', 64, 128, lambda p, W: (p.rect(W * 0.08, 0, W * 0.92, 100), p.rect(W * 0.2, 0, W * 0.8, 100, fill=0), p.rect(W * 0.26, 0, W * 0.74, 100)))
wide('hood_spear', 'Hood Spear', 'stripes', 64, 128, lambda p, W: p.poly([(W * 0.5, 0), (W * 0.9, 30), (W * 0.62, 100), (W * 0.38, 100), (W * 0.1, 30)]))
wide('side_spear', 'Side Spear', 'stripes', 128, 32, lambda p, W: p.poly([(0, 30), (W * 0.7, 20), (W, 50), (W * 0.7, 80), (0, 70)]))
wide('chevron_stripes', 'Chevron Stripes', 'stripes', 128, 48, lambda p, W: [p.poly([(x, 0), (x + 16, 0), (x + 46, 50), (x + 16, 100), (x, 100), (x + 30, 50)]) for x in range(0, int(W) - 40, 34)])
wide('hockey_stick', 'Hockey Stick', 'stripes', 128, 48, lambda p, W: (p.rect(0, 30, W * 0.78, 52), p.blob([(W * 0.78, 30), (W * 0.9, 30), (W * 0.96, 10), (W, 0), (W, 20), (W * 0.96, 52), (W * 0.78, 52)])))
wide('speed_lines', 'Speed Lines', 'stripes', 128, 48, lambda p, W: [p.rect(i * 16, 8 + i * 0, W - i * 22, 8 + 14 - i * 1.6) if False else p.rect(i * 14, 10 + i * 17, W - i * 18, 10 + i * 17 + 11 - i * 2) for i in range(5)])
wide('tri_stripe', 'Tri Stripe', 'stripes', 128, 40, lambda p, W: [p.rect(0, y, W, y + h) for y, h in ((6, 26), (40, 18), (66, 10))])
wide('zigzag_stripe', 'Zigzag Stripe', 'stripes', 128, 32, lambda p, W: p.line([(x, 30 if (x // 20) % 2 == 0 else 70) for x in range(0, int(W) + 1, 20)], 16))
wide('corner_scroll', 'Corner Scroll', 'stripes', 80, 80, lambda p, W: (p.curve((6, 94), (6, 30), (30, 6), (94, 6), 4), p.curve((18, 94), (18, 46), (46, 18), (94, 18), 2.5), p.curve((6, 94), (30, 70), (48, 70), (46, 56), 2), p.ell(46, 54, 3.5)))
# Flames: white, recolourable, in looks the original packs don't have
def flame_tongues(p, W, n, tall, outline=False, tribal=False):
    for i in range(n):
        x0 = 4 + i * (W - 8) / n; w = (W - 8) / n; h = tall * (0.7 + 0.3 * math.sin(i * 1.7) ** 2)
        pts = bezier((x0, 100), (x0 - w * 0.2, 100 - h * 0.5), (x0 + w * 0.9, 100 - h * 0.7), (x0 + w * 0.5, 100 - h), 20) + \
              bezier((x0 + w * 0.5, 100 - h), (x0 + w * 1.2, 100 - h * 0.6), (x0 + w * 1.1, 100 - h * 0.2), (x0 + w, 100), 20)
        if outline: p.line(pts, 3.2)
        else: p.poly(pts + [(x0, 100)])
        if tribal: p.poly([(x0 + w * 0.35, 96), (x0 + w * 0.5, 100 - h * 0.55), (x0 + w * 0.65, 96)], fill=0)
wide('ghost_flames', 'Ghost Flames', 'flames', 128, 64, lambda p, W: flame_tongues(p, W, 5, 92, outline=True))
wide('tribal_flames', 'Tribal Flames', 'flames', 128, 64, lambda p, W: flame_tongues(p, W, 4, 96, tribal=True))
wide('flame_row', 'Flame Row', 'flames', 128, 40, lambda p, W: flame_tongues(p, W, 8, 90))
def lick(p, W):
    for i, y in enumerate((20, 50, 80)):
        p.blob([(0, y - 8), (W * 0.4, y - 10), (W * 0.75, y - 4 - i * 2), (W, y - 14 + i * 6), (W * 0.8, y + 2), (W * 0.4, y + 8), (0, y + 8)])
wide('flame_licks', 'Flame Licks', 'flames', 128, 48, lick)
def teardrop(p, W):
    for i in range(4):
        cx = 14 + i * (W - 28) / 3; h = 60 + 30 * (i % 2)
        p.blob([(cx, 98), (cx - 14, 98), (cx - 12, 98 - h * 0.6), (cx, 98 - h), (cx + 12, 98 - h * 0.6), (cx + 14, 98), (cx, 98)])
        p.ell(cx, 86, 5, 7, fill=0)
wide('teardrop_flames', 'Teardrop Flames', 'flames', 128, 64, teardrop)
def swirl(p, W):
    pts = [(50 + (40 * (1 - t / 760)) * math.cos(math.radians(t)), 52 + (40 * (1 - t / 760)) * math.sin(math.radians(t))) for t in range(0, 700, 6)]
    for i in range(len(pts) - 1): p.line([pts[i], pts[i + 1]], 12 * (1 - i / len(pts)) + 1.5)
    flame_tongues(p, 100, 3, 40)
wide('flame_swirl', 'Flame Swirl', 'flames', 80, 80, swirl)
def flame_wave(p, W):
    for i in range(6):
        x0 = 2 + i * (W - 30) / 6; w = (W - 30) / 6; h = 70 + 20 * (i % 2)
        pts = bezier((x0, 98), (x0 + w * 0.2, 98 - h * 0.5), (x0 + w * 1.6, 98 - h * 0.6), (x0 + w * 2.6, 98 - h), 20) + \
              bezier((x0 + w * 2.6, 98 - h), (x0 + w * 1.8, 98 - h * 0.45), (x0 + w * 1.6, 98 - h * 0.2), (x0 + w * 1.2, 98), 20)
        p.poly(pts + [(x0, 98)])
wide('flame_wave', 'Flame Wave', 'flames', 128, 48, flame_wave)
def flame_arrow(p, W):
    p.poly([(W - 4, 50), (W - 30, 22), (W - 30, 38), (40, 38), (40, 62), (W - 30, 62), (W - 30, 78)])
    for i, y in enumerate((38, 50, 62)): p.blob([(44, y - 6), (24, y - 10), (10, y - 4 - 6 * (i % 2)), (0, y), (10, y + 6), (24, y + 8), (44, y + 6)])
wide('flame_arrow', 'Flame Arrow', 'flames', 128, 48, flame_arrow)
# Flags (own colours)
def flag(name, title, draw):
    im = Image.new('RGB', (75 * S, 50 * S), 'black'); d = ImageDraw.Draw(im); draw(d, 75 * S, 50 * S)
    im.resize((75, 50), Image.LANCZOS).save(f'{out}/{name}.png'); im.resize((300, 200), Image.LANCZOS).save(f'{hd}/{name}.png')
    made.append(name); EXTRA2.append((name, title, 'flags', 0))
def bands(cols, vertical=True):
    def f(d, W, H):
        n = len(cols)
        for i, c in enumerate(cols):
            if vertical: d.rectangle([W * i / n, 0, W * (i + 1) / n, H], fill=c)
            else: d.rectangle([0, H * i / n, W, H * (i + 1) / n], fill=c)
    return f
flag('flag_germany', 'Germany', bands(['#2a2a2a', '#dd0000', '#ffce00'], False))
flag('flag_italy', 'Italy', bands(['#009246', '#f1f2f1', '#ce2b37']))
flag('flag_france', 'France', bands(['#0055a4', '#f1f2f1', '#ef4135']))
flag('flag_ireland', 'Ireland', bands(['#169b62', '#f1f2f1', '#ff883e']))
def japan(d, W, H): d.rectangle([0, 0, W, H], fill='#f1f2f1'); r = H * 0.3; d.ellipse([W / 2 - r, H / 2 - r, W / 2 + r, H / 2 + r], fill='#bc002d')
flag('flag_japan', 'Japan', japan)
def canada(d, W, H):
    d.rectangle([0, 0, W, H], fill='#f1f2f1'); d.rectangle([0, 0, W / 4, H], fill='#d52b1e'); d.rectangle([W * 3 / 4, 0, W, H], fill='#d52b1e')
    cx, cy, k = W / 2, H / 2, H / 100
    leaf = [(0, -40), (6, -28), (14, -32), (12, -10), (26, -22), (30, -14), (40, -16), (34, 0), (40, 4), (20, 18), (22, 26), (4, 22), (3, 40), (-3, 40), (-4, 22), (-22, 26), (-20, 18), (-40, 4), (-34, 0), (-40, -16), (-30, -14), (-26, -22), (-12, -10), (-14, -32), (-6, -28)]
    d.polygon([(cx + x * k, cy + y * k) for x, y in leaf], fill='#d52b1e')
flag('flag_canada', 'Canada', canada)
def mexico(d, W, H): bands(['#006847', '#f1f2f1', '#ce1126'])(d, W, H); r = H * 0.16; d.ellipse([W / 2 - r, H / 2 - r, W / 2 + r, H / 2 + r], fill='#8c5a2b')
flag('flag_mexico', 'Mexico', mexico)
def sweden(d, W, H): d.rectangle([0, 0, W, H], fill='#006aa7'); d.rectangle([W * 0.3, 0, W * 0.42, H], fill='#fecc00'); d.rectangle([0, H * 0.4, W, H * 0.6], fill='#fecc00')
flag('flag_sweden', 'Sweden', sweden)
def uk(d, W, H):
    d.rectangle([0, 0, W, H], fill='#012169')
    for wd, c in ((H * 0.2, '#f1f2f1'), (H * 0.08, '#c8102e')): d.line([(0, 0), (W, H)], fill=c, width=int(wd)); d.line([(0, H), (W, 0)], fill=c, width=int(wd))
    for wd, c in ((H * 0.34, '#f1f2f1'), (H * 0.2, '#c8102e')): d.rectangle([W / 2 - wd / 2, 0, W / 2 + wd / 2, H], fill=c); d.rectangle([0, H / 2 - wd / 2, W, H / 2 + wd / 2], fill=c)
flag('flag_uk', 'United Kingdom', uk)
def brazil(d, W, H):
    d.rectangle([0, 0, W, H], fill='#009c3b'); d.polygon([(W * 0.08, H / 2), (W / 2, H * 0.1), (W * 0.92, H / 2), (W / 2, H * 0.9)], fill='#ffdf00')
    r = H * 0.22; d.ellipse([W / 2 - r, H / 2 - r, W / 2 + r, H / 2 + r], fill='#002776')
flag('flag_brazil', 'Brazil', brazil)
# Shapes
for img, title, fn in [
        ('hexagon', 'Hexagon', lambda p: p.poly([(50 + 46 * math.cos(math.radians(a)), 50 + 46 * math.sin(math.radians(a))) for a in range(0, 360, 60)])),
        ('octagon', 'Octagon', lambda p: p.poly([(50 + 46 * math.cos(math.radians(a + 22.5)), 50 + 46 * math.sin(math.radians(a + 22.5))) for a in range(0, 360, 45)])),
        ('ring', 'Ring', lambda p: (p.ell(50, 50, 46), p.ell(50, 50, 32, fill=0))),
        ('arrow', 'Arrow', lambda p: p.poly([(98, 50), (60, 14), (60, 36), (2, 36), (2, 64), (60, 64), (60, 86)])),
        ('chevron', 'Chevron', lambda p: p.poly([(4, 20), (50, 60), (96, 20), (96, 50), (50, 90), (4, 50)])),
        ('plus', 'Plus', lambda p: (p.rect(36, 4, 64, 96), p.rect(4, 36, 96, 64)))]:
    pen = Pen(); fn(pen); pen.save(img); EXTRA2.append((img, title, 'shapes', 1))
# December
def tree(p): p.poly([(50, 2), (78, 36), (64, 36), (88, 66), (70, 66), (94, 90), (6, 90), (30, 66), (12, 66), (36, 36), (22, 36)]); p.rect(42, 90, 58, 100)
def cane(p): p.line([(62, 98), (62, 30)], 14); p.arc(44, 30, 18, 180, 360, 14); [p.line([(55, y), (69, y - 8)], 4, fill=0) for y in range(44, 96, 14)]
def gift(p): p.rect(10, 36, 90, 96); p.rect(6, 24, 94, 40); p.rect(44, 24, 56, 96, fill=0); p.rect(47, 24, 53, 96); [p.ell(50 + s * 14, 16, 14, 9) for s in (1, -1)]; [p.ell(50 + s * 14, 16, 6, 4, fill=0) for s in (1, -1)]
def holly(p):
    for sgn in (1, -1):
        m = lambda x, y: (50 + sgn * x, y)
        p.poly([m(2, 50), m(12, 36), m(20, 42), m(28, 30), m(36, 38), m(46, 28), m(50, 38), m(46, 46), m(50, 58), m(40, 56), m(34, 66), m(26, 58), m(18, 66), m(12, 56)])
        p.line([m(4, 50), m(44, 38)], 1.8, fill=0)
    for x, y in ((42, 62), (58, 62), (50, 74)): p.ell(x, y, 9)
def snowman(p): p.ell(50, 74, 26); p.ell(50, 36, 18); p.rect(32, 10, 68, 14); p.rect(38, 0, 62, 12); [p.ell(50 + s * 7, 32, 2.5, fill=0) for s in (1, -1)]; [p.ell(50, y, 3, fill=0) for y in (62, 74, 86)]
def bell(p): p.blob([(50, 8), (74, 8), (76, 50), (90, 80), (50, 80), (10, 80), (24, 50), (26, 8), (50, 8)]); p.rect(6, 76, 94, 84, r=3); p.ell(50, 90, 8); p.ell(50, 6, 6)
def ornament(p): p.ell(50, 58, 38); p.rect(40, 8, 60, 22); p.arc(50, 6, 6, 180, 360, 3); [p.line([(14, y), (86, y)], 4, fill=0) for y in (48, 68)]; [p.ell(28 + i * 15, 58, 3.5, fill=0) for i in range(4)]
for img, title, fn in [('snowflake', 'Snowflake', lambda p: p.glyph('❄', DJ, 96)), ('xmas_tree', 'Christmas Tree', tree), ('candy_cane', 'Candy Cane', cane),
                       ('gift', 'Gift Box', gift), ('holly', 'Holly', holly), ('snowman', 'Snowman', snowman), ('bell', 'Bell', bell), ('ornament', 'Ornament', ornament)]:
    pen = Pen(); fn(pen); pen.save(img); EXTRA2.append((img, title, 'holiday', 1))


# ---- More holidays (Halloween, Valentine's, St. Patrick's, Fourth of July, Easter, Thanksgiving, New Year).
def H(img, title, fn):
    pen = Pen(); fn(pen); pen.save(img); EXTRA2.append((img, title, 'holiday', 1))
def star_pts(cx, cy, r1, r2, n=5, rot=-90):
    return [(cx + (r1 if k % 2 == 0 else r2) * math.cos(math.radians(rot + k * 180 / n)), cy + (r1 if k % 2 == 0 else r2) * math.sin(math.radians(rot + k * 180 / n))) for k in range(2 * n)]
def heart(p, cx, cy, r, fill=255):
    p.ell(cx - r * 0.5, cy - r * 0.2, r * 0.55, fill=fill); p.ell(cx + r * 0.5, cy - r * 0.2, r * 0.55, fill=fill)
    p.poly([(cx - r * 1.03, cy - r * 0.05), (cx + r * 1.03, cy - r * 0.05), (cx, cy + r * 1.05)], fill=fill)
def heart_leaf(p, cx, cy, size, ang, fill=255):
    # a heart whose point sits at (cx,cy) and whose lobes face angle ang (degrees): one clover leaf
    pts = []
    for i in range(80):
        t = 2 * math.pi * i / 80
        hx = 16 * math.sin(t) ** 3; hy = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        hx, hy = hx / 17, (hy + 17) / 17  # point at 0,0, lobes towards +y
        a = math.radians(ang - 90); c, s_ = math.cos(a), math.sin(a)
        pts.append((cx + size * (hx * c - hy * s_), cy + size * (hx * s_ + hy * c)))
    p.poly(pts, fill=fill)
def shamrock(p, cx, cy, size, leaves=3, stem=True, fill=255):
    angs = (-90, 30, 150) if leaves == 3 else (-45, 45, 135, 225)
    for a in angs: heart_leaf(p, cx, cy, size, a, fill=fill)
    if stem: p.curve((cx, cy), (cx + size * 0.2, cy + size * 0.8), (cx + size * 0.5, cy + size * 1.2), (cx + size * 0.8, cy + size * 1.6), max(2, size * 0.18), fill=fill)
# Halloween
def pumpkin(p):
    for dx, rx in ((-22, 22), (22, 22), (0, 24)): p.ell(50 + dx, 58, rx, 34)
    p.rect(45, 14, 55, 28, r=2); p.line([(55, 18), (66, 10)], 4)
    for sgn in (1, -1): p.poly([(50 + sgn * 8, 50), (50 + sgn * 24, 50), (50 + sgn * 16, 38)], fill=0)
    p.poly([(28, 66), (36, 72), (42, 66), (50, 74), (58, 66), (64, 72), (72, 66), (66, 80), (34, 80)], fill=0)
H('pumpkin', 'Pumpkin', pumpkin)
def witch_hat(p):
    p.ell(50, 80, 46, 10); p.poly([(28, 78), (44, 8), (58, 2), (52, 16), (72, 78)]); p.rect(28, 64, 72, 72, fill=0); p.rect(44, 63, 56, 73); p.rect(47, 66, 53, 70, fill=0)
H('witch_hat', 'Witch Hat', witch_hat)
def web(p):
    for a in range(0, 360, 45): p.line([(50, 50), (50 + 48 * math.cos(math.radians(a)), 50 + 48 * math.sin(math.radians(a)))], 2.2)
    for r in (12, 22, 32, 42):
        pts = [(50 + r * math.cos(math.radians(a)), 50 + r * math.sin(math.radians(a))) for a in range(0, 361, 45)]
        for i in range(len(pts) - 1):
            mx, my = (pts[i][0] + pts[i + 1][0]) / 2, (pts[i][1] + pts[i + 1][1]) / 2
            mx, my = 50 + (mx - 50) * 0.86, 50 + (my - 50) * 0.86
            p.line(bezier(pts[i], (mx, my), (mx, my), pts[i + 1], 12), 1.8)
H('spider_web', 'Spider Web', web)
def tombstone(p):
    p.blob([(16, 92), (16, 30), (30, 8), (50, 8), (70, 8), (84, 30), (84, 92)]); p.rect(16, 50, 84, 92); p.rect(6, 88, 94, 98)
    f = ImageFont.truetype(DJ, int(20 * p.k)); x, y = p.p(50, 44); bb = p.d.textbbox((0, 0), 'RIP', font=f); p.d.text((x - (bb[2] + bb[0]) / 2, y - (bb[3] + bb[1]) / 2), 'RIP', font=f, fill=0)
H('tombstone', 'Tombstone', tombstone)
def candy_corn(p):
    p.blob([(50, 4), (66, 4), (84, 70), (82, 90), (50, 96), (18, 90), (16, 70), (34, 4), (50, 4)])
    p.rect(10, 34, 90, 40, fill=0); p.rect(10, 64, 90, 70, fill=0)
H('candy_corn', 'Candy Corn', candy_corn)
# Valentine's
def heart_arrow(p):
    heart(p, 50, 50, 34); p.line([(6, 86), (94, 14)], 4); p.line([(6, 86), (94, 14)], 1.5, fill=0) if False else None
    p.poly([(94, 14), (80, 16), (90, 26)]); p.poly([(6, 86), (4, 74), (12, 80)]); p.poly([(6, 86), (18, 88), (12, 80)])
H('heart_arrow', 'Heart and Arrow', heart_arrow)
def lips(p):
    p.blob([(4, 50), (20, 26), (38, 24), (50, 34), (62, 24), (80, 26), (96, 50)]); p.blob([(4, 50), (24, 84), (76, 84), (96, 50)])
    p.rect(4, 48, 96, 52, fill=0) if False else p.line([(10, 51), (50, 56), (90, 51)], 3, fill=0)
H('lips', 'Lips', lips)
def love_letter(p):
    p.rect(6, 22, 94, 82, r=3); p.line([(8, 24), (50, 58), (92, 24)], 4, fill=0); heart(p, 50, 60, 12, fill=0); heart(p, 50, 60, 8)
H('love_letter', 'Love Letter', love_letter)
def two_hearts(p): heart(p, 38, 46, 30); heart(p, 64, 58, 26, fill=0); heart(p, 64, 58, 21)
H('two_hearts', 'Two Hearts', two_hearts)
def cupid_bow(p):
    p.arc(70, 50, 44, 120, 240, 6); p.line([(48, 12), (48, 88)], 1.8); p.line([(6, 50), (92, 50)], 3); p.poly([(98, 50), (84, 42), (84, 58)])
    heart(p, 92, 50, 7)
    for dy in (-6, 6): p.line([(6, 50), (0, 50 + dy)], 2)
H('cupid_bow', "Cupid's Bow", cupid_bow)
# St. Patrick's
def pot_of_gold(p):
    p.blob([(16, 44), (8, 70), (24, 96), (50, 96), (76, 96), (92, 70), (84, 44)]); p.rect(10, 38, 90, 48, r=4)
    for x, y in ((28, 30), (42, 26), (56, 28), (70, 32), (36, 18), (52, 16), (64, 22)): p.ell(x, y, 8, 5); p.ell(x, y, 5, 2.5, fill=0)
H('pot_of_gold', 'Pot of Gold', pot_of_gold)
def rainbow(p):
    for i, r in enumerate((46, 38, 30, 22)): p.arc(50, 76, r, 180, 360, 6)
    for x in (8, 92): p.ell(x, 80, 12, 8); p.ell(x - 8, 84, 8, 6); p.ell(x + 8, 84, 8, 6)
H('rainbow', 'Rainbow', rainbow)
def lep_hat(p):
    p.ell(50, 84, 46, 10); p.poly([(26, 82), (30, 14), (70, 14), (74, 82)]); p.rect(28, 58, 72, 70, fill=0); p.rect(42, 57, 58, 71); p.rect(46, 60, 54, 68, fill=0)
    shamrock(p, 50, 38, 7, stem=False, fill=0)
H('leprechaun_hat', 'Leprechaun Hat', lep_hat)
def shoe_clover(p): shamrock(p, 50, 42, 22, leaves=4, stem=False); p.curve((50, 42), (50, 70), (56, 84), (64, 96), 4)
H('lucky_clover', 'Lucky Clover', shoe_clover)
# Fourth of July
def firework(p):
    for a in range(0, 360, 20):
        r0, r1 = 12, 44 if (a // 20) % 2 == 0 else 34
        p.line([(50 + r0 * math.cos(math.radians(a)), 50 + r0 * math.sin(math.radians(a))), (50 + r1 * math.cos(math.radians(a)), 50 + r1 * math.sin(math.radians(a)))], 3)
        p.ell(50 + (r1 + 4) * math.cos(math.radians(a)), 50 + (r1 + 4) * math.sin(math.radians(a)), 2.5)
    p.ell(50, 50, 6)
H('firework', 'Firework', firework)
def uncle_hat(p):
    p.ell(50, 86, 46, 10); p.poly([(30, 84), (24, 6), (76, 6), (70, 84)]); p.rect(28, 64, 72, 74, fill=0)
    for x in (34, 50, 66): p.poly(star_pts(x, 69, 5, 2), fill=255)
    for x in (34, 46, 58): p.rect(x, 10, x + 6, 60, fill=0)
H('uncle_sam_hat', 'Uncle Sam Hat', uncle_hat)
def ribbon(p):
    p.poly([(4, 30), (96, 30), (88, 50), (96, 70), (4, 70), (12, 50)])
    for i in range(3): p.rect(14, 36 + i * 12, 86, 40 + i * 12, fill=0)
    p.rect(30, 30, 52, 52); [p.poly(star_pts(x, y, 3.5, 1.4), fill=0) for x in (35, 41, 47) for y in (36, 46)]
H('stars_stripes', 'Stars and Stripes', ribbon)
def rocket(p):
    p.blob([(50, 2), (66, 18), (64, 60), (60, 72), (40, 72), (36, 60), (34, 18), (50, 2)]); p.ell(50, 34, 7, fill=0)
    for sgn in (1, -1): p.poly([(50 + sgn * 14, 50), (50 + sgn * 28, 78), (50 + sgn * 12, 72)])
    p.poly([(42, 74), (58, 74), (54, 90), (50, 98), (46, 90)])
H('rocket', 'Rocket', rocket)
def torch(p):
    p.poly([(36, 40), (64, 40), (56, 60), (44, 60)]); p.rect(44, 60, 56, 98); p.rect(32, 36, 68, 42)
    p.blob([(50, 34), (34, 30), (36, 14), (46, 2), (44, 14), (56, 10), (58, 0), (68, 16), (66, 30), (50, 34)])
H('liberty_torch', 'Liberty Torch', torch)
# Easter
def egg(p):
    p.blob([(50, 4), (74, 4), (88, 50), (84, 74), (50, 98), (16, 74), (12, 50), (26, 4), (50, 4)])
    p.line([(14, 50), (26, 42), (38, 50), (50, 42), (62, 50), (74, 42), (86, 50)], 4, fill=0)
    for x in (30, 50, 70): p.ell(x, 72, 4, fill=0)
    p.rect(20, 30, 80, 34, fill=0)
H('painted_egg', 'Painted Egg', egg)
def basket(p):
    p.arc(50, 52, 36, 180, 360, 6)
    for x, rx in ((30, 10), (70, 10), (50, 11)): p.ell(x, 46, rx + 2, 15, fill=0); p.ell(x, 46, rx, 13)
    p.blob([(8, 54), (14, 92), (50, 96), (86, 92), (92, 54)]); p.rect(6, 52, 94, 60, r=3)
    for y in (68, 80): p.line([(12, y), (88, y)], 2.5, fill=0)
    for x in (30, 50, 70): p.line([(x, 62), (x, 92)], 2.5, fill=0)
H('egg_basket', 'Egg Basket', basket)
def chick(p):
    p.ell(50, 64, 30, 28); p.ell(50, 30, 18); p.poly([(64, 28), (80, 32), (64, 36)]); p.ell(54, 26, 3, fill=0)
    p.poly([(26, 70), (12, 60), (24, 54)]); p.line([(42, 92), (40, 99)], 3); p.line([(58, 92), (60, 99)], 3)
    p.poly([(28, 50), (36, 40), (44, 48), (52, 40), (60, 48), (68, 40), (74, 50)], fill=0)
H('chick', 'Chick', chick)
def tulip(p):
    p.line([(50, 98), (50, 50)], 4); p.blob([(28, 50), (24, 20), (36, 10), (42, 26), (50, 8), (58, 26), (64, 10), (76, 20), (72, 50), (50, 58), (28, 50)])
    p.blob([(50, 90), (30, 84), (22, 66), (24, 60), (36, 66), (46, 76), (50, 90)]); p.blob([(50, 82), (66, 70), (78, 58), (76, 64), (72, 80), (60, 86), (50, 82)])
H('tulip', 'Tulip', tulip)
def bunny_ears(p):
    p.rect(14, 76, 86, 86, r=5)
    for sgn in (1, -1): p.ell(50 + sgn * 16, 42, 11, 34); p.ell(50 + sgn * 16, 44, 5, 26, fill=0)
H('bunny_ears', 'Bunny Ears', bunny_ears)
# Thanksgiving
def turkey(p):
    for i, a in enumerate(range(200, 341, 20)):
        r = 46; p.ell(50 + r * 0.8 * math.cos(math.radians(a)), 56 + r * 0.8 * math.sin(math.radians(a)), 10, 14)
    p.ell(50, 64, 22, 26); p.ell(50, 36, 11); p.ell(54, 34, 2.5, fill=0); p.poly([(58, 38), (66, 40), (58, 42)]); p.ell(60, 46, 3, 5)
    p.line([(42, 88), (40, 99)], 3); p.line([(58, 88), (60, 99)], 3)
H('turkey', 'Turkey', turkey)
def pie(p):
    p.poly([(4, 60), (96, 60), (84, 86), (16, 86)]); p.blob([(4, 60), (14, 34), (86, 34), (96, 60)])
    for x in range(16, 90, 14): p.line([(x, 40), (x + 6, 56)], 2.5, fill=0)
    for x in range(10, 96, 10): p.ell(x, 60, 5)
H('pie', 'Pie', pie)
def leaf(p):
    p.poly([(50, 4), (58, 22), (72, 14), (70, 32), (92, 28), (82, 46), (96, 54), (74, 62), (80, 76), (58, 70), (54, 86), (46, 86), (42, 70), (20, 76), (26, 62), (4, 54), (18, 46), (8, 28), (30, 32), (28, 14), (42, 22)])
    p.line([(50, 84), (50, 99)], 3); p.line([(50, 84), (50, 18)], 2, fill=0); p.line([(50, 60), (76, 40)], 1.6, fill=0); p.line([(50, 60), (24, 40)], 1.6, fill=0)
H('autumn_leaf', 'Autumn Leaf', leaf)
def cornucopia(p):
    # a curled horn opening to the right, fruit spilling out
    top = bezier((94, 30), (60, 18), (30, 24), (18, 44), 30) + bezier((18, 44), (12, 54), (4, 58), (2, 52), 10)
    bot = bezier((4, 58), (14, 66), (24, 64), (32, 60), 10) + bezier((32, 60), (48, 76), (70, 82), (94, 78), 30)
    p.poly(top + bot)
    p.ell(94, 54, 10, 26, fill=0); p.ell(92, 54, 7, 22)
    for k in range(3): p.curve((40 + k * 16, 26 - k * 0 + 2), (36 + k * 16, 40), (40 + k * 16, 60), (46 + k * 16, 72), 2, fill=0)
    p.ell(84, 82, 9); p.ell(70, 90, 8); p.ell(94, 88, 6); p.line([(84, 73), (87, 66)], 2.5)
H('cornucopia', 'Cornucopia', cornucopia)
def acorn(p):
    p.blob([(50, 96), (26, 80), (22, 50), (26, 44), (50, 44), (74, 44), (78, 50), (74, 80), (50, 96)])
    p.blob([(14, 46), (16, 24), (50, 16), (84, 24), (86, 46)]); p.rect(14, 40, 86, 48); p.line([(50, 18), (56, 4)], 4)
    for x in range(22, 82, 10): p.line([(x, 24), (x + 4, 44)], 1.5, fill=0)
H('acorn', 'Acorn', acorn)
# New Year
def party_hat(p):
    p.poly([(50, 8), (82, 92), (18, 92)]); p.ell(50, 8, 7)
    for t in (0.4, 0.65): p.line([(50 - 32 * t, 8 + 84 * t + 2), (50 + 32 * t, 8 + 84 * t - 6)], 3, fill=0)
    p.rect(14, 88, 86, 96, r=3)
H('party_hat', 'Party Hat', party_hat)
def glasses(p):
    for sgn, ang in ((1, 14), (-1, -14)):
        c, s_ = math.cos(math.radians(ang)), math.sin(math.radians(ang)); cx = 50 + sgn * 18
        R = lambda x, y: (cx + x * c - y * s_, 50 + x * s_ + y * c)
        p.poly([R(-12, -40), R(12, -40), R(8, -6), R(-8, -6)]); p.poly([R(-1.5, -6), R(1.5, -6), R(1.5, 30), R(-1.5, 30)]); p.poly([R(-12, 30), R(12, 30), R(12, 34), R(-12, 34)])
    for x, y in ((50, 8), (44, 2), (57, 3)): p.ell(x, y, 2.4)
H('champagne', 'Champagne', glasses)
def clock(p):
    p.ell(50, 50, 46); p.ell(50, 50, 39, fill=0)
    for a in range(0, 360, 30): r0 = 32 if a % 90 else 28; p.line([(50 + r0 * math.cos(math.radians(a)), 50 + r0 * math.sin(math.radians(a))), (50 + 36 * math.cos(math.radians(a)), 50 + 36 * math.sin(math.radians(a)))], 3 if a % 90 == 0 else 2)
    p.line([(50, 50), (50, 16)], 4); p.line([(50, 50), (50, 24)], 6); p.ell(50, 50, 5)
H('midnight_clock', 'Midnight Clock', clock)
def confetti(p):
    import random
    rnd = random.Random(3)
    for i in range(34):
        a = rnd.uniform(0, 2 * math.pi); r = rnd.uniform(6, 46); x, y = 50 + r * math.cos(a), 50 + r * math.sin(a)
        k = i % 3
        if k == 0: p.ell(x, y, 3)
        elif k == 1: p.poly([(x - 4, y - 2), (x + 4, y - 4), (x + 4, y + 2), (x - 4, y + 4)])
        else: p.poly(star_pts(x, y, 5, 2))
H('confetti', 'Confetti', confetti)
def bubbly(p):
    # champagne bottle with the cork popping
    c, s_ = math.cos(math.radians(30)), math.sin(math.radians(30))
    R = lambda x, y: (40 + x * c - y * s_, 62 + x * s_ + y * c)
    p.poly([R(-13, 36), R(13, 36), R(13, -4), R(5, -18), R(5, -36), R(-5, -36), R(-5, -18), R(-13, -4)])
    p.poly([R(-13, 6), R(13, 6), R(13, 20), R(-13, 20)], fill=0); p.poly([R(-10, 9), R(10, 9), R(10, 17), R(-10, 17)])
    p.ell(*R(0, -52), 6, 5)
    for a in (-60, -30, 0, 30): x, y = R(0, -44); p.line([(x + 12 * math.cos(math.radians(a - 90 + 30)), y + 12 * math.sin(math.radians(a - 90 + 30))), (x + 22 * math.cos(math.radians(a - 90 + 30)), y + 22 * math.sin(math.radians(a - 90 + 30)))], 2.5)
    for x, y in ((80, 12), (88, 24), (72, 6)): p.ell(x, y, 2.5)
H('champagne_bottle', 'Champagne Bottle', bubbly)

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
] + [(img, name, 10, 5, '') for img, name, section in EMBLEMS] + [
    (img, name, 15 if sec == 'flags' else 10, 10 if sec == 'flags' else 5, '') for img, name, sec, rc in EXTRA2]
RECOLOUR = {img: rc for img, name, sec, rc in EXTRA2}
SECTION = {img: ('flags' if sec == 'shapes' else sec) for img, name, sec, rc in EXTRA2}
SECTION.update({img: sec for img, name, sec in EMBLEMS})
def section_of(img, unlock):
    if unlock: return 'unlocked'
    if img.startswith('speedway_'): return 'numbers'
    if img in ('pinstripe_scroll', 'pinstripe_double', 'racing_stripes'): return 'stripes'
    return SECTION[img]
recs = []
for k, (img, name, price, copies, unlock) in enumerate(PACK):
    assert img in made, img
    f = [{'tag': 1100, 'value': 6000 + k}, {'tag': 1101, 'value': name}, {'tag': 1102, 'value': float(price)},
         {'tag': 1104, 'value': copies}, {'tag': 1103, 'value': RECOLOUR.get(img, 1)}, {'tag': 1105, 'value': {'image': img + '.png'}}]
    if unlock: f.append({'tag': 1106, 'value': unlock})
    f.append({'tag': 1107, 'value': section_of(img, unlock)})
    recs.append({'tag': 101, 'value': f})
json.dump([{'tag': 2, 'value': [{'tag': 0, 'value': 1}] + recs}], open(os.path.join(out, 'extra.dpk.json'), 'w'), indent=1)
print(len(recs), 'decals')
