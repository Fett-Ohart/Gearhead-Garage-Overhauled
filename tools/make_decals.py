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
] + [(img, name, 10, 5, '') for img, name, section in EMBLEMS]
recs = []
for k, (img, name, price, copies, unlock) in enumerate(PACK):
    assert img in made, img
    f = [{'tag': 1100, 'value': 6000 + k}, {'tag': 1101, 'value': name}, {'tag': 1102, 'value': float(price)},
         {'tag': 1104, 'value': copies}, {'tag': 1103, 'value': 1}, {'tag': 1105, 'value': {'image': img + '.png'}}]
    if unlock: f.append({'tag': 1106, 'value': unlock})
    recs.append({'tag': 101, 'value': f})
json.dump([{'tag': 2, 'value': [{'tag': 0, 'value': 1}] + recs}], open(os.path.join(out, 'extra.dpk.json'), 'w'), indent=1)
print(len(recs), 'decals')
