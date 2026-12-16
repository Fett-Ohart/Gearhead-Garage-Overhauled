#!/usr/bin/env python3
# The Enhanced decal pack (decals/extra): new stickers drawn in the original style, white shapes on black
# (black = see-through, white takes the chosen paint color). Writes the pictures, their 4x copies for the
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
# Flags (own colors)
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
        hx, hy = hx / 17, (hy + 17) / 17  # point at 0,0, lobes toward +y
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

# ---- Bike decals (part bike-5): tank wings, tank scripts, pinstripes, flames, scallop outlines, made-up club
# patches, license plates, checkers, made-up oil and plug stickers, stars, and 4 story rewards (Chapter 3).
# All made up: no real maker's wings, names or logos. They fit cars too; they get their own "Bike" bookmark.
BIKE = []  # (image, name, price, copies, unlock)
def bk(name, title, w=96, h=96, price=10, copies=5, unlock=''):
    def wrap(fn):
        assert name not in made, name  # never reuse a picture name: it would draw over another decal
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); BIKE.append((name, title, price, copies, unlock)); return fn
    return wrap
def arc_text(p, cx, cy, r, text, path, size, a_mid=-90, spread=None, inside=False, fill=255):
    # letters standing on a circle around (cx, cy); a_mid = the middle letter's angle (-90 = top, 90 = bottom)
    f = ImageFont.truetype(path, int(size * p.k))
    widths = [p.d.textlength(ch, font=f) / p.k for ch in text]
    total = sum(widths); step = 1.0 if spread is None else spread
    ang = a_mid - math.degrees(total * step / r) / 2 * (1 if not inside else -1)
    for ch, wd in zip(text, widths):
        half = math.degrees(wd * step / 2 / r) * (1 if not inside else -1)
        a = ang + half; ang += 2 * half
        tile = Image.new('L', (int(size * p.k * 1.6), int(size * p.k * 1.6)), 0); td = ImageDraw.Draw(tile)
        bb = td.textbbox((0, 0), ch, font=f)
        td.text(((tile.width - (bb[2] - bb[0])) / 2 - bb[0], (tile.height - (bb[3] - bb[1])) / 2 - bb[1]), ch, font=f, fill=fill)
        tile = tile.rotate(-(a + 90) if not inside else -(a - 90), resample=Image.BICUBIC)
        x, y = p.p(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a)))
        p.im.paste(255 if fill else 0, (int(x - tile.width / 2), int(y - tile.height / 2)), tile)
def text_at(p, cx, cy, text, path, size, fill=255):
    f = ImageFont.truetype(path, int(size * p.k)); bb = p.d.textbbox((0, 0), text, font=f)
    x, y = p.p(cx, cy); p.d.text((x - (bb[2] + bb[0]) / 2, y - (bb[3] + bb[1]) / 2), text, font=f, fill=fill)
def feather_wing(p, cx, cy, sgn, span, rows=4, drop=7):
    for i in range(rows):
        y = cy - 8 + i * drop; x1 = cx + sgn * (span - i * span * 0.16)
        p.poly([(cx + sgn * 8, y), (x1, y - 6 + i * 1.5), (x1 - sgn * span * 0.1, y + drop * 0.9), (cx + sgn * 8, y + drop)])

# Tank wings
@bk('wing_classic', 'Tank Wings', 128, 64, 15, 4)
def _(p, W):
    for sgn in (1, -1): feather_wing(p, W / 2, 44, sgn, W / 2 - 4, 5, 9)
    p.ell(W / 2, 46, 18); p.ell(W / 2, 46, 13, fill=0); p.ell(W / 2, 46, 9)
@bk('wing_deco', 'Art Deco Wings', 128, 48, 15, 4)
def _(p, W):
    for sgn in (1, -1):
        for i in range(4):
            y = 18 + i * 18; x0 = W / 2 + sgn * 14; x1 = W / 2 + sgn * (W / 2 - 4 - i * 22)
            p.poly([(x0, y), (x1, y), (x1 - sgn * 10, y + 11), (x0, y + 11)])
    p.poly([(W / 2, 4), (W / 2 + 14, 50), (W / 2, 96), (W / 2 - 14, 50)])
@bk('wing_heart', 'Winged Heart', 128, 64, 15, 4)
def _(p, W):
    for sgn in (1, -1): feather_wing(p, W / 2, 34, sgn, W / 2 - 6, 4, 10)
    heart(p, W / 2, 46, 20)
@bk('wing_wheel_bar', 'Wheel and Wings', 128, 64, 15, 4)
def _(p, W):
    for sgn in (1, -1): feather_wing(p, W / 2, 40, sgn, W / 2 - 4, 4, 9)
    p.rect(W / 2 - 40, 70, W / 2 + 40, 80, r=4)
    p.ell(W / 2, 44, 22); p.ell(W / 2, 44, 16, fill=0); p.ell(W / 2, 44, 5)
    for a in range(0, 360, 30): p.line([(W / 2, 44), (W / 2 + 16 * math.cos(math.radians(a)), 44 + 16 * math.sin(math.radians(a)))], 1.6)
@bk('wing_piston', 'Winged Piston', 128, 64, 15, 4)
def _(p, W):
    for sgn in (1, -1): feather_wing(p, W / 2, 40, sgn, W / 2 - 4, 4, 9)
    p.rect(W / 2 - 13, 14, W / 2 + 13, 52, r=3)
    for y in (20, 26): p.rect(W / 2 - 13, y, W / 2 + 13, y + 2.5, fill=0)
    p.rect(W / 2 - 4, 52, W / 2 + 4, 84); p.ell(W / 2, 88, 9); p.ell(W / 2, 88, 4, fill=0)

# Tank scripts (made-up words)
for img, title, text in [('script_iron_horse', 'Iron Horse Script', 'Iron Horse'), ('script_free_wheeler', 'Free Wheeler Script', 'Free Wheeler'),
                         ('script_road_hog', 'Road Hog Script', 'Road Hog'), ('script_ridge_runner', 'Ridge Runner Script', 'Ridge Runner'),
                         ('script_born_to_ride', 'Born to Ride Script', 'Born to Ride')]:
    def fn(p, W, text=text):
        f = ImageFont.truetype(SERIF_BI, int(62 * p.k)); bb = p.d.textbbox((0, 0), text, font=f)
        sc = min(1.0, (W - 8) * p.k / (bb[2] - bb[0]))
        f = ImageFont.truetype(SERIF_BI, int(62 * p.k * sc)); bb = p.d.textbbox((0, 0), text, font=f)
        x = (W * p.k - (bb[2] - bb[0])) / 2 - bb[0]; y = (46 * p.k - (bb[3] - bb[1]) / 2) - bb[1]
        p.d.text((x, y), text, font=f, fill=255)
        p.curve((W * 0.1, 84), (W * 0.35, 96), (W * 0.65, 72), (W * 0.92, 82), 3.5)  # the swash underline
    bk(img, title, 128, 40, 12, 5)(fn)

# Pinstripes
@bk('pin_teardrop', 'Teardrop Pinstripe', 128, 64, 12, 5)
def _(p, W):
    pts = bezier((6, 50), (6, 8), (W * 0.6, 4), (W - 4, 40), 40) + bezier((W - 4, 40), (W * 0.6, 80), (20, 96), (6, 50), 40)
    p.line(pts, 2.4)
    p.curve((W - 4, 40), (W - 18, 50), (W - 26, 44), (W - 22, 36), 1.6)
@bk('pin_spear', 'Spear Pinstripe', 128, 32, 10, 6)
def _(p, W):
    p.line([(2, 50), (W * 0.75, 20), (W - 2, 50), (W * 0.75, 80), (2, 50)], 4)
    p.line([(W * 0.18, 50), (W * 0.7, 50)], 3)
@bk('pin_fender_tip', 'Fender Tip Pinstripe', 96, 64, 10, 6)
def _(p, W):
    for sgn in (1, -1):
        m = lambda x, y: (W / 2 + sgn * x, y)
        p.curve(m(0, 10), m(10, 40), m(40, 30), m(56, 56), 3); p.curve(m(56, 56), m(64, 70), m(50, 78), m(46, 66), 1.8)
        p.curve(m(0, 10), m(4, 60), m(20, 80), m(30, 92), 2.4)
    p.poly([(W / 2, 0), (W / 2 + 5, 10), (W / 2, 22), (W / 2 - 5, 10)])
@bk('pin_flourish', 'Flourish Pinstripe', 96, 48, 10, 6)
def _(p, W):
    for sgn in (1, -1):
        m = lambda x, y: (W / 2 + sgn * x, y)
        p.curve(m(4, 50), m(30, 10), m(70, 20), m(70, 50), 3); p.curve(m(70, 50), m(70, 70), m(50, 72), m(52, 58), 1.8)
        p.curve(m(4, 50), m(30, 90), m(80, 96), m(92, 60), 2.4)
    p.ell(W / 2, 50, 4)

# Flames
@bk('tank_flames', 'Tank Flames', 128, 64, 15, 4)
def _(p, W):
    for i, (y, ln) in enumerate(((22, 1.0), (44, 0.82), (66, 0.92), (86, 0.66))):
        x1 = W * ln; t = 9 + 3 * (i % 2)
        pts = bezier((0, y - t), (x1 * 0.4, y - t - 6), (x1 * 0.75, y - 18), (x1, y - 4), 24) + \
              bezier((x1, y - 4), (x1 * 0.8, y + 2), (x1 * 0.5, y + t), (0, y + t), 24)
        p.poly(pts)
@bk('tank_licks', 'Tank Licks', 128, 48, 15, 4)
def _(p, W):
    p.rect(0, 70, W * 0.3, 100)
    for i in range(7):
        x0 = i * W / 7.5; h = 55 + 25 * math.sin(i * 1.3) ** 2
        p.poly(bezier((x0, 100), (x0 + W * 0.02, 70), (x0 + W * 0.1, 100 - h), (x0 + W * 0.2, 100 - h - 10), 16) +
               bezier((x0 + W * 0.2, 100 - h - 10), (x0 + W * 0.14, 100 - h + 20), (x0 + W * 0.16, 80), (x0 + W * 0.13, 100), 16))
@bk('tank_panel', 'Tank Panel', 128, 64, 12, 5)
def _(p, W):
    p.blob([(8, 50), (8, 14), (W * 0.5, 6), (W * 0.9, 24), (W, 38), (W, 62), (W * 0.9, 76), (W * 0.5, 94), (8, 86), (8, 50)])
@bk('flame_spear', 'Flame Spear', 128, 32, 12, 5)
def _(p, W):
    p.poly([(0, 40), (W * 0.6, 34), (W * 0.72, 10), (W * 0.8, 36), (W, 50), (W * 0.8, 64), (W * 0.72, 90), (W * 0.6, 66), (0, 60)])

# Scallops
@bk('scallop_outline', 'Scallop Outline', 128, 64, 12, 5)
def _(p, W):
    for y, ln, t in ((30, 0.95, 14), (66, 0.7, 11)):
        p.line([(0, y - t), (W * ln, y), (0, y + t)], 2.8)
@bk('scallop_triple', 'Triple Scallops', 128, 64, 12, 5)
def _(p, W):
    for y, ln, t in ((20, 1.0, 9), (50, 0.82, 9), (80, 0.64, 9)):
        p.poly([(0, y - t), (W * ln, y), (0, y + t)])

# Club patches (made-up clubs)
def patch_round(top, bottom, center):
    def fn(p, W):
        p.ell(50, 50, 48); p.ell(50, 50, 44, fill=0); p.ell(50, 50, 30); p.ell(50, 50, 27, fill=0)
        arc_text(p, 50, 50, 37, top, DJ, 11, -90); arc_text(p, 50, 50, 37, bottom, DJ, 11, 90, inside=True)
        center(p)
    return fn
bk('patch_rusty_spokes', 'Rusty Spokes Patch', 100, 100)(patch_round('RUSTY SPOKES', 'MC', lambda p: (p.ell(50, 50, 18), p.ell(50, 50, 14, fill=0), p.ell(50, 50, 4), [p.line([(50, 50), (50 + 14 * math.cos(math.radians(a)), 50 + 14 * math.sin(math.radians(a)))], 1.5) for a in range(0, 360, 36)])))
bk('patch_pine_ridge', 'Pine Ridge Riders Patch', 100, 100)(patch_round('PINE RIDGE', 'RIDERS', lambda p: (p.poly([(50, 28), (64, 54), (56, 54), (68, 70), (32, 70), (44, 54), (36, 54)]), p.rect(47, 70, 53, 76))))
bk('patch_gravel_rats', 'Gravel Rats Patch', 100, 100)(patch_round('GRAVEL RATS', 'DIRT CLUB', lambda p: (p.ell(46, 54, 14, 9), p.ell(60, 46, 7), p.ell(56, 39, 3.5), p.ell(64, 39, 3.5), p.curve((32, 56), (24, 70), (36, 74), (40, 66), 2))))
bk('patch_iron_saints', 'Iron Saints Patch', 100, 100)(patch_round('IRON SAINTS', 'MC', lambda p: (p.ell(50, 36, 12, 3.5), p.ell(50, 36, 9, 2, fill=0), p.poly(star_pts(50, 54, 16, 7)))))
@bk('patch_sunday_wrenchers', 'Sunday Wrenchers Rocker', 128, 48)
def _(p, W):
    p.blob([(2, 96), (2, 40), (W * 0.2, 4), (W / 2, 4), (W * 0.8, 4), (W - 2, 40), (W - 2, 96)]); p.rect(2, 60, W - 2, 96)
    p.blob([(8, 88), (8, 44), (W * 0.22, 12), (W / 2, 12), (W * 0.78, 12), (W - 8, 44), (W - 8, 88)], fill=0); p.rect(8, 60, W - 8, 88, fill=0)
    text_at(p, W / 2, 60, 'SUNDAY WRENCHERS', DJ, 17)

# License plates (pair them with the Numbers)
@bk('plate_oval', 'License Plate Oval', 80, 64, 10, 6)
def _(p, W): p.ell(W / 2, 50, W / 2 - 2, 48); p.ell(W / 2, 50, W / 2 - 8, 42, fill=0); p.ell(W / 2, 50, W / 2 - 11, 39)
@bk('plate_square', 'License Plate', 80, 64, 10, 6)
def _(p, W): p.rect(2, 2, W - 2, 98, r=14); p.rect(8, 8, W - 8, 92, r=10, fill=0); p.rect(11, 11, W - 11, 89, r=8)
@bk('plate_1', 'License Plate 1', 80, 64, 10, 6)
def _(p, W): p.ell(W / 2, 50, W / 2 - 2, 48); p.ell(W / 2, 50, W / 2 - 8, 42, fill=0); text_at(p, W / 2, 50, '1', OBL, 70)
@bk('plate_99', 'License Plate 99', 80, 64, 10, 6)
def _(p, W): p.rect(2, 2, W - 2, 98, r=14); p.rect(8, 8, W - 8, 92, r=10, fill=0); text_at(p, W / 2, 50, '99', OBL, 64)

# Checkers
@bk('checker_band', 'Checker Band', 128, 32, 10, 6)
def _(p, W):
    n = int(W / 25)
    for i in range(n):
        for j in range(4): (i + j) % 2 == 0 and p.rect(i * W / n, j * 25, (i + 1) * W / n, (j + 1) * 25)
@bk('checker_wedge', 'Checker Wedge', 128, 64, 12, 5)
def _(p, W):
    for i in range(12):
        for j in range(8):
            x, y = i * W / 12, j * 12.5
            if (i + j) % 2 == 0 and y + 6 > 50 - 50 * (1 - x / W) and y + 6 < 50 + 50 * (1 - x / W): p.rect(x, y, x + W / 12, y + 12.5)

# Made-up oil, plug and tire stickers
@bk('sticker_hot_spark', 'Hot Spark Plugs', 128, 48)
def _(p, W):
    p.rect(2, 2, W - 2, 98, r=10); p.rect(6, 6, W - 6, 94, r=8, fill=0)
    p.poly([(20, 14), (8, 54), (18, 54), (12, 88), (34, 42), (24, 42), (32, 14)])
    text_at(p, W * 0.58, 36, 'HOT SPARK', DJ, 28); text_at(p, W * 0.58, 72, 'SPARK PLUGS', DJ, 18)
@bk('sticker_thumper_oil', 'Thumper Oil', 128, 48)
def _(p, W):
    p.ell(26, 50, 24); p.ell(26, 50, 19, fill=0)
    p.blob([(26, 30), (36, 48), (36, 58), (26, 68), (16, 58), (16, 48), (26, 30)])
    text_at(p, W * 0.62, 38, 'THUMPER', OBL, 32); text_at(p, W * 0.62, 72, 'MOTOR OIL', DJ, 18)
@bk('sticker_gravel_grip', 'Gravel Grip Tires', 128, 48)
def _(p, W):
    p.ell(24, 50, 22); p.ell(24, 50, 12, fill=0)
    for a in range(0, 360, 30):
        x, y = 24 + 20 * math.cos(math.radians(a)), 50 + 20 * math.sin(math.radians(a)); p.ell(x, y, 3.5, fill=0)
    text_at(p, W * 0.62, 38, 'GRAVEL GRIP', DJ, 24); text_at(p, W * 0.62, 72, 'TIRES', DJ, 20)
@bk('sticker_big_bore', 'Big Bore Kit', 128, 48)
def _(p, W):
    p.poly([(2, 2), (W - 14, 2), (W - 2, 50), (W - 14, 98), (2, 98)]); p.poly([(7, 8), (W - 18, 8), (W - 8, 50), (W - 18, 92), (7, 92)], fill=0)
    text_at(p, W * 0.47, 50, 'BIG BORE', OBL, 44)

# Stars and the rest
@bk('star_ring', 'Star in a Ring', 96, 96)
def _(p, W): p.ell(50, 50, 46); p.ell(50, 50, 40, fill=0); p.poly(star_pts(50, 52, 38, 15))
@bk('star_trio', 'Three Stars', 128, 48)
def _(p, W):
    for i, (x, r) in enumerate(((W * 0.2, 28), (W * 0.5, 42), (W * 0.8, 28))): p.poly(star_pts(x, 54, r, r * 0.4))
@bk('skull_pistons', 'Skull and Pistons', 96, 96, 12, 5)
def _(p, W):
    crossed_pistons(p)
    p.ell(50, 44, 22, 20, fill=0); p.ell(50, 44, 19, 17); p.rect(40, 54, 60, 68, r=3)
    for x in (42, 50, 58): p.rect(x - 1.2, 60, x + 1.2, 68, fill=0)
    p.ell(43, 44, 5.5, 6, fill=0); p.ell(57, 44, 5.5, 6, fill=0); p.poly([(50, 50), (47, 56), (53, 56)], fill=0)
@bk('twin_bolts', 'Twin Lightning', 96, 96)
def _(p, W):
    for dx in (-18, 18): p.poly([(50 + dx + 8, 2), (50 + dx - 16, 52), (50 + dx - 2, 52), (50 + dx - 10, 98), (50 + dx + 18, 40), (50 + dx + 4, 40), (50 + dx + 16, 2)])
@bk('chopper_side', 'Chopper', 128, 64, 12, 5)
def _(p, W):
    for x in (22, W - 20):
        p.ell(x, 74, 20); p.ell(x, 74, 15, fill=0); p.ell(x, 74, 3)
    p.line([(22, 74), (52, 54), (W * 0.62, 54), (W - 20, 74)], 4); p.line([(W * 0.62, 54), (W - 34, 14), (W - 44, 4)], 4)
    p.blob([(52, 48), (60, 34), (W * 0.55, 34), (W * 0.62, 48), (52, 48)]); p.rect(54, 52, 78, 70, r=4)
    p.line([(30, 46), (56, 44)], 5); p.line([(W - 44, 4), (W - 52, 0)], 3)

# Story rewards (Chapter 3 "Two Wheels"): stay out of the catalog until earned
@bk('reward_two_wheels', 'Two Wheels', 100, 100, 10, 5, 'decal:reward_two_wheels')
def _(p, W):
    p.ell(50, 50, 48); p.ell(50, 50, 43, fill=0)
    for x in (30, 70): p.ell(x, 58, 15); p.ell(x, 58, 11, fill=0); p.ell(x, 58, 2.5)
    p.line([(30, 58), (46, 44), (62, 44), (70, 58)], 3); p.line([(62, 44), (66, 32)], 3)
    arc_text(p, 50, 50, 36, 'TWO WHEELS', DJ, 11, -90)
@bk('reward_track_day', 'Track Day Winner', 100, 100, 10, 5, 'decal:reward_track_day')
def _(p, W):
    for i in range(5):
        for j in range(3): (i + j) % 2 == 0 and p.rect(18 + i * 8, 10 + j * 8, 26 + i * 8, 18 + j * 8)
    p.rect(14, 10, 17, 64)
    p.poly([(30, 50), (70, 50), (64, 74), (36, 74)]); p.rect(44, 74, 56, 84); p.rect(34, 84, 66, 92, r=2)
    for sgn in (1, -1): p.arc(50 + sgn * 22, 58, 8, 90 if sgn > 0 else 270, 270 if sgn > 0 else 90, 3)
    text_at(p, 50, 61, '1', DJ, 18, fill=0)
@bk('reward_sidecar', 'Sidecar Sweethearts', 100, 100, 10, 5, 'decal:reward_sidecar')
def _(p, W):
    heart(p, 50, 44, 40); heart(p, 50, 44, 34, fill=0)
    for x in (32, 66): p.ell(x, 62, 9); p.ell(x, 62, 6, fill=0)
    p.line([(32, 62), (44, 50), (56, 50), (66, 62)], 2.5); p.blob([(54, 46), (60, 34), (78, 36), (80, 52), (54, 46)])
@bk('reward_legend', 'Two-Wheel Legend', 100, 100, 10, 5, 'decal:reward_legend')
def _(p, W):
    for sgn in (1, -1):
        for i in range(7):
            a = math.radians(110 + i * 22) if sgn < 0 else math.radians(70 - i * 22)
            x, y = 50 + 40 * math.cos(a), 54 + 40 * math.sin(a)
            p.ell(x, y, 5, 9)
    p.poly(star_pts(50, 46, 22, 9)); p.rect(26, 72, 74, 84, r=3); text_at(p, 50, 78, 'LEGEND', DJ, 10, fill=0)

# Bike special customers' rewards (rare 1-in-40 jobs, story/chapter3.json): out of the catalog until earned
@bk('reward_wheelie', 'Wheelie King', 100, 100, 10, 5, 'decal:reward_wheelie')
def _(p, W):
    p.poly([(14, 30), (22, 18), (30, 30), (38, 18), (46, 30), (54, 18), (62, 30), (70, 18), (78, 30), (86, 18), (86, 36), (14, 36)])
    p.ell(30, 70, 16); p.ell(30, 70, 12, fill=0); p.ell(30, 70, 3)
    p.ell(70, 56, 16); p.ell(70, 56, 12, fill=0); p.ell(70, 56, 3)
    p.line([(30, 70), (46, 58), (60, 50), (70, 56)], 3); p.line([(60, 50), (64, 40)], 3)
    text_at(p, 50, 92, 'WHEELIE KING', DJ, 9)
@bk('reward_courier', 'Rush Delivery', 128, 64, 10, 5, 'decal:reward_courier')
def _(p, W):
    for i in range(3): p.rect(8, 30 + i * 14, 48 - i * 10, 37 + i * 14)
    p.poly([(60, 18), (192, 18), (174, 82), (42, 82)]); p.poly([(70, 27), (180, 27), (166, 73), (56, 73)], fill=0)
    text_at(p, 117, 44, 'RUSH', DJ, 24)
    text_at(p, 117, 92, 'DELIVERY', DJ, 12)
@bk('reward_scooter_club', 'Scooter Club', 100, 100, 10, 5, 'decal:reward_scooter_club')
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 41, fill=0); p.ell(50, 50, 30); p.ell(50, 50, 20, fill=0); p.ell(50, 50, 10)
    arc_text(p, 50, 50, 35, 'SCOOTER CLUB', DJ, 9, -90)
    arc_text(p, 50, 50, 35, 'EST 1966', DJ, 8, 90, inside=True)
@bk('reward_holeshot', 'Holeshot', 100, 100, 10, 5, 'decal:reward_holeshot')
def _(p, W):
    p.rect(14, 14, 86, 72, r=8); p.rect(20, 20, 80, 66, r=6, fill=0)
    text_at(p, 50, 43, '1', DJ, 36)
    p.line([(10, 84), (30, 78), (50, 86), (70, 78), (90, 84)], 4)
    text_at(p, 50, 95, 'HOLESHOT', DJ, 8)
@bk('reward_old_number', 'Old Number 7', 100, 100, 10, 5, 'decal:reward_old_number')
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 41, fill=0)
    p.poly(star_pts(50, 50, 38, 30, n=12)); p.ell(50, 50, 27, fill=0)
    text_at(p, 50, 50, '7', DJ, 34)


# ---- Off-road decals (Mud Season): mud, tracks, the outdoors, trail slogans, kart plates, made-up badges, and 5 story
# rewards (Chapter 4). All made up: no real maker's names or logos. Their own "Off-road" bookmark.
OFFROAD = []  # (image, name, price, copies, unlock)
def orx(name, title, w=96, h=96, price=10, copies=5, unlock=''):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); OFFROAD.append((name, title, price, copies, unlock)); return fn
    return wrap
def splat(p, cx, cy, r, n=11, seed=3):
    import random
    rnd = random.Random(seed); pts = []
    for i in range(n * 2):
        a = 2 * math.pi * i / (n * 2); rr = r * (1.0 if i % 2 == 0 else 0.62) * (0.8 + 0.4 * rnd.random())
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    p.poly(pts)
    for i in range(6):
        a = rnd.random() * 2 * math.pi; d = r * (1.15 + 0.4 * rnd.random()); p.ell(cx + d * math.cos(a), cy + d * math.sin(a), r * (0.06 + 0.07 * rnd.random()))
def pine(p, x, y, h):
    for i in range(3):
        w = h * (0.42 - i * 0.1); top = y - h + i * h * 0.22
        p.poly([(x, top), (x + w, top + h * 0.42), (x - w, top + h * 0.42)])
    p.rect(x - h * 0.05, y - h * 0.18, x + h * 0.05, y)
def knobby(p, cx, cy, r):
    p.ell(cx, cy, r); p.ell(cx, cy, r * 0.58, fill=0); p.ell(cx, cy, r * 0.42)
    for i in range(16):
        a = 2 * math.pi * i / 16; c, s = math.cos(a), math.sin(a)
        w = r * 0.13
        p.poly([(cx + (r - 1) * c - w * s, cy + (r - 1) * s + w * c), (cx + (r + r * 0.14) * c - w * s, cy + (r + r * 0.14) * s + w * c),
                (cx + (r + r * 0.14) * c + w * s, cy + (r + r * 0.14) * s - w * c), (cx + (r - 1) * c + w * s, cy + (r - 1) * s - w * c)])
    for i in range(5):
        a = 2 * math.pi * i / 5; p.ell(cx + r * 0.25 * math.cos(a), cy + r * 0.25 * math.sin(a), r * 0.05, fill=0)

@orx('mud_splat', 'Mud Splat', 96, 96, 8, 6)
def _(p, W):
    splat(p, 50, 46, 34, 9, 5)
    for x, l in ((36, 26), (52, 34), (64, 20)): p.rect(x - 3, 60, x + 3, 60 + l, r=3); p.ell(x, 60 + l, 4.5)
@orx('mud_flecks', 'Mud Flecks', 128, 48, 8, 6)
def _(p, W):
    import random
    rnd = random.Random(9)
    for i in range(26):
        x = rnd.random() * (W - 10) + 5; y = 50 + (rnd.random() - 0.5) * 70 * (1 - abs(x - W / 2) / W)
        splat(p, x, y, 3 + rnd.random() * 9, 6, i)
@orx('tire_tracks', 'Tire Tracks', 128, 32, 10, 5)
def _(p, W):
    for y0 in (8, 58):
        for i in range(int(W / 12)):
            x = 4 + i * 12; p.poly([(x, y0), (x + 7, y0), (x + 10, y0 + 16), (x + 3, y0 + 16)]); p.poly([(x + 3, y0 + 18), (x + 10, y0 + 18), (x + 7, y0 + 34), (x, y0 + 34)])
@orx('knobby_tyre', 'Knobby Tire', 96, 96)
def _(p, W): knobby(p, 50, 50, 38)
@orx('mountains', 'Mountains', 128, 64)
def _(p, W):
    p.poly([(2, 96), (40, 22), (60, 50), (84, 8), (W - 2, 96)])
    p.poly([(74, 28), (84, 8), (94, 28), (88, 24), (84, 30), (80, 24)], fill=0)
    p.poly([(32, 38), (40, 22), (48, 36), (42, 33), (38, 38)], fill=0)
@orx('pine_trees', 'Pine Trees', 128, 64)
def _(p, W):
    for x, h in ((30, 70), (W / 2, 96), (W - 30, 78)): pine(p, x, 98, h)
@orx('buck', 'Buck', 96, 96)
def _(p, W):
    p.blob([(50, 92), (40, 84), (36, 60), (40, 48), (44, 40), (56, 40), (60, 48), (64, 60), (60, 84), (50, 92)])
    p.ell(50, 44, 12, 9)
    for sgn in (1, -1):
        p.poly([(50 + sgn * 10, 40), (50 + sgn * 22, 36), (50 + sgn * 26, 40), (50 + sgn * 14, 46)])  # ears
        p.line([(50 + sgn * 6, 36), (50 + sgn * 16, 22), (50 + sgn * 30, 14), (50 + sgn * 40, 4)], 3.4)
        for t, l in ((0.35, 12), (0.65, 14)):
            x, y = 50 + sgn * (16 + 14 * t), 22 - 8 * t; p.line([(x, y), (x + sgn * 2, y - l)], 2.8)
@orx('bear_head', 'Bear', 96, 96)
def _(p, W):
    p.ell(50, 54, 34, 30); p.ell(24, 28, 11); p.ell(76, 28, 11); p.ell(24, 28, 5, fill=0); p.ell(76, 28, 5, fill=0)
    p.ell(50, 66, 14, 11, fill=0); p.ell(50, 61, 6, 4); p.ell(38, 46, 4, fill=0); p.ell(62, 46, 4, fill=0)
@orx('trail_sign', 'Trail Sign', 128, 64)
def _(p, W):
    p.rect(W / 2 - 4, 40, W / 2 + 4, 98)
    p.poly([(14, 10), (W - 34, 10), (W - 8, 30), (W - 34, 50), (14, 50)]); p.poly([(20, 16), (W - 36, 16), (W - 16, 30), (W - 36, 44), (20, 44)], fill=0)
    text_at(p, W * 0.46, 30, 'TRAIL', DJ, 22)
@orx('compass', 'Compass', 96, 96)
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 40, fill=0)
    p.poly(star_pts(50, 50, 38, 9, n=4)); p.poly(star_pts(50, 50, 22, 6, n=4, rot=-45))
    text_at(p, 50, 7, 'N', DJ, 10, fill=0)
@orx('sunrise', 'Sunrise', 128, 64)
def _(p, W):
    p.ell(W / 2, 92, 30)
    for i in range(9):
        a = math.radians(180 + 20 * i + 10); p.line([(W / 2 + 38 * math.cos(a), 92 + 38 * math.sin(a)), (W / 2 + 62 * math.cos(a), 92 + 62 * math.sin(a))], 4)
    p.rect(0, 94, W, 100)
@orx('four_by_four', '4x4', 128, 64)
def _(p, W):
    p.rect(4, 8, W - 4, 92, r=12); p.rect(10, 14, W - 10, 86, r=9, fill=0)
    text_at(p, W / 2, 52, '4X4', OBL, 58)
@orx('off_road_script', 'Off Road', 128, 48)
def _(p, W):
    text_at(p, W / 2, 46, 'OFF ROAD', OBL, 44)
    p.line([(10, 86), (W - 10, 86)], 5); p.line([(30, 96), (W - 30, 96)], 3)
@orx('send_it', 'Send It', 128, 48)
def _(p, W):
    p.poly([(4, 6), (W - 4, 6), (W - 18, 94), (18, 94)]); p.poly([(12, 14), (W - 12, 14), (W - 24, 86), (24, 86)], fill=0)
    text_at(p, W / 2, 50, 'SEND IT', OBL, 50)
@orx('dirt_life', 'Dirt Life', 128, 48)
def _(p, W):
    text_at(p, W / 2, 40, 'DIRT LIFE', DJ, 48)
    splat(p, 18, 84, 10, 7, 2); splat(p, W - 22, 80, 8, 7, 4)
@orx('mud_hog', 'Mud Hog', 96, 96)
def _(p, W):
    p.ell(50, 54, 36, 30); p.ell(50, 64, 15, 11, fill=0); p.ell(50, 64, 11, 8); p.ell(44, 64, 2.4, fill=0); p.ell(56, 64, 2.4, fill=0)
    p.poly([(22, 34), (16, 8), (38, 26)]); p.poly([(78, 34), (84, 8), (62, 26)]); p.ell(38, 44, 4, fill=0); p.ell(62, 44, 4, fill=0)
    p.rect(8, 88, 92, 100, r=4); text_at(p, 50, 94, 'MUD HOG', DJ, 10, fill=0)
@orx('trail_ready', 'Trail Ready', 128, 64)
def _(p, W):
    p.ell(W / 2, 50, W / 2 - 4, 46); p.ell(W / 2, 50, W / 2 - 10, 40, fill=0)
    text_at(p, W / 2, 38, 'TRAIL', DJ, 26); text_at(p, W / 2, 66, 'READY', DJ, 22)
@orx('kart_plate', 'Kart License Plate', 96, 96, 10, 5)
def _(p, W):
    p.ell(50, 50, 46, 40); p.ell(50, 50, 40, 34, fill=0); text_at(p, 50, 52, '00', DJ, 44)
@orx('crossed_flags', 'Crossed Flags', 128, 64)
def _(p, W):
    for sgn in (1, -1):
        bx = W / 2 - sgn * 40
        p.line([(W / 2 + sgn * 12, 96), (bx, 6)], 3)
        for i in range(4):
            for j in range(3):
                if (i + j) % 2 == 0:
                    x0 = bx + sgn * (2 + i * 9); p.poly([(x0, 6 + j * 9), (x0 + sgn * 9, 6 + j * 9 + 2), (x0 + sgn * 9, 15 + j * 9 + 2), (x0, 15 + j * 9)])
@orx('hazard_stripes', 'Hazard Stripes', 128, 32)
def _(p, W):
    for i in range(-2, int(W / 20) + 2):
        x = i * 20; p.poly([(x, 100), (x + 10, 100), (x + 30, 0), (x + 20, 0)])
@orx('topo_lines', 'Topo Lines', 96, 96)
def _(p, W):
    for i, r in enumerate((44, 36, 28, 20, 12, 5)):
        pts = [(50 + r * (1 + 0.12 * math.sin(3 * a + i)) * math.cos(a), 50 + r * 0.82 * (1 + 0.1 * math.cos(2 * a + i)) * math.sin(a)) for a in [k * math.pi / 30 for k in range(61)]]
        p.line(pts, 2.2)
@orx('camo_patch', 'Camo Patch', 96, 96)
def _(p, W):
    import random
    rnd = random.Random(21)
    for i in range(9):
        cx, cy, r = 20 + rnd.random() * 58, 20 + rnd.random() * 58, 9 + rnd.random() * 8
        p.blob([(cx - r, cy), (cx - r, cy - r * 0.9), (cx + r * 0.2, cy - r * 1.1), (cx + r, cy - r * 0.2), (cx + r * 1.2, cy + r * 0.6), (cx, cy + r),
                (cx - r * 0.6, cy + r * 0.7), (cx - r, cy)])
@orx('dunes', 'Dunes', 128, 64)
def _(p, W):
    p.ell(W - 30, 26, 14)
    p.blob([(0, 100), (0, 70), (30, 40), (60, 66), (80, 80), (100, 52), (W, 62), (W, 100), (W, 100), (0, 100), (0, 100), (0, 100)])
@orx('cactus', 'Cactus', 64, 96)
def _(p, W):
    p.rect(W / 2 - 9, 10, W / 2 + 9, 98, r=9)
    p.rect(W / 2 - 30, 36, W / 2 - 18, 66, r=6); p.rect(W / 2 - 30, 58, W / 2, 68, r=4)
    p.rect(W / 2 + 18, 24, W / 2 + 30, 52, r=6); p.rect(W / 2, 46, W / 2 + 30, 56, r=4)
@orx('tow_hook', 'Tow Hook', 64, 96)
def _(p, W):
    p.rect(W / 2 - 6, 2, W / 2 + 6, 46); p.ell(W / 2, 8, 9); p.ell(W / 2, 8, 4, fill=0)
    p.arc(W / 2 + 4, 66, 22, 0, 200, 10); p.poly([(W / 2 + 26, 66), (W / 2 + 34, 52), (W / 2 + 18, 56)])
@orx('gas_can', 'Gas Can', 96, 96)
def _(p, W):
    p.rect(20, 26, 80, 94, r=8); p.rect(28, 34, 72, 86, r=4, fill=0)
    p.line([(30, 36), (70, 84)], 5); p.line([(70, 36), (30, 84)], 5)
    p.rect(30, 12, 54, 22, r=3); p.poly([(64, 26), (72, 6), (80, 8), (74, 28)])
@orx('pull_start', 'Pull Start', 96, 96)
def _(p, W):
    p.ell(40, 56, 30); p.ell(40, 56, 22, fill=0); p.ell(40, 56, 8)
    p.line([(40, 56), (64, 32), (82, 14)], 3); p.rect(76, 4, 96, 14, r=4)
@orx('winch_drum', 'Winch', 128, 64)
def _(p, W):
    p.rect(30, 20, 98, 80, r=6); p.rect(36, 26, 92, 74, r=4, fill=0)
    for i in range(6): p.rect(40 + i * 9, 28, 46 + i * 9, 72, r=2)
    p.line([(98, 50), (W - 18, 50)], 4); p.arc(W - 12, 58, 8, 200, 90, 4)
@orx('grass_blades', 'Grass', 128, 32)
def _(p, W):
    import random
    rnd = random.Random(4)
    for i in range(34):
        x = 2 + i * (W - 4) / 34; h = 50 + rnd.random() * 46; lean = (rnd.random() - 0.5) * 18
        p.poly([(x - 2.4, 100), (x + 2.4, 100), (x + lean, 100 - h)])

@orx('paw_prints', 'Paw Prints', 128, 48)
def _(p, W):
    n = 5
    for i in range(n):
        x, y, s = 26 + i * (W - 52) / (n - 1), (66 if i % 2 == 0 else 38), 1.7
        p.ell(x, y + 8 * s, 9 * s, 8 * s)
        for dx, dy in ((-10, -6), (-4, -13), (4, -13), (10, -6)): p.ell(x + dx * s, y + dy * s, 3.6 * s)
@orx('howling_moon', 'Howling Moon', 96, 96)
def _(p, W):
    p.ell(56, 40, 34); p.ell(56, 40, 30, fill=0)
    p.poly([(14, 98), (20, 70), (28, 52), (30, 36), (36, 26), (40, 32), (44, 38), (46, 56), (54, 72), (60, 98)])
    p.poly([(30, 36), (24, 22), (34, 30)])
@orx('flying_ducks', 'Flying Ducks', 128, 64)
def _(p, W):
    for x, y, s in ((40, 74, 1.6), (W / 2, 44, 1.9), (W - 40, 26, 1.5)):
        p.poly([(x - 22 * s, y - 10 * s), (x, y + 6 * s), (x + 22 * s, y - 10 * s), (x + 8 * s, y - 2 * s), (x, y - 4 * s), (x - 8 * s, y - 2 * s)])
        p.ell(x + 4 * s, y - 2 * s, 4 * s)
@orx('jumping_fish', 'Jumping Fish', 128, 64)
def _(p, W):
    p.blob([(20, 60), (40, 22), (80, 18), (100, 46), (80, 74), (40, 80), (20, 60), (20, 60), (20, 60), (20, 60)])
    p.poly([(98, 46), (W - 4, 20), (W - 12, 48), (W - 4, 78)]); p.ell(36, 46, 4, fill=0)
    p.line([(10, 96), (40, 88), (70, 96), (100, 88), (W - 4, 96)], 3)
@orx('campfire', 'Campfire', 96, 96)
def _(p, W):
    p.blob([(50, 6), (64, 30), (72, 50), (66, 72), (50, 78), (34, 72), (28, 50), (36, 30), (50, 6), (50, 6)])
    p.blob([(50, 36), (58, 50), (60, 64), (50, 72), (40, 64), (42, 50), (50, 36), (50, 36), (50, 36), (50, 36)], fill=0)
    p.line([(12, 94), (88, 80)], 9); p.line([(12, 80), (88, 94)], 9)
@orx('tent', 'Tent', 128, 64)
def _(p, W):
    p.poly([(14, 94), (W / 2, 8), (W - 14, 94)]); p.poly([(W / 2 - 14, 94), (W / 2, 46), (W / 2 + 14, 94)], fill=0)
    p.line([(W / 2, 8), (W / 2, 2)], 3); p.rect(0, 94, W, 100)
@orx('log_cabin', 'Log Cabin', 128, 64)
def _(p, W):
    p.poly([(16, 46), (W / 2, 8), (W - 30, 46)]); p.rect(24, 46, W - 38, 96)
    for i in range(4): p.line([(24, 54 + i * 11), (W - 38, 54 + i * 11)], 2, fill=0)
    p.rect(W / 2 - 8, 66, W / 2 + 8, 96, fill=0); pine(p, W - 16, 98, 60)
@orx('river_waves', 'River Waves', 128, 32)
def _(p, W):
    for y in (24, 56, 88):
        p.line([(x, y + 8 * math.sin(x / 9.0 + y)) for x in range(0, int(W) + 1, 3)], 6)
@orx('sun_burst', 'Sun Burst', 96, 96)
def _(p, W):
    p.poly(star_pts(50, 50, 46, 30, n=16)); p.ell(50, 50, 24, fill=0); p.ell(50, 50, 18)
@orx('mud_drips', 'Mud Drips', 128, 32)
def _(p, W):
    import random
    rnd = random.Random(12)
    p.rect(0, 0, W, 20)
    for i in range(14):
        x = 4 + i * (W - 8) / 13; l = 20 + rnd.random() * 60
        p.rect(x - 3, 10, x + 3, 10 + l, r=3); p.ell(x, 10 + l, 5)
@orx('trail_checker_band', 'Checker Strip', 128, 32)
def _(p, W):
    for i in range(int(W / 12.5) + 1):
        for j in range(4):
            if (i + j) % 2 == 0: p.rect(i * 12.5, j * 25, i * 12.5 + 12.5, j * 25 + 25)
@orx('race_number_23', 'Race Number 23', 96, 96)
def _(p, W):
    p.rect(6, 10, 94, 90, r=10); p.rect(12, 16, 88, 84, r=7, fill=0); text_at(p, 50, 52, '23', DJ, 52)
@orx('tread_strip', 'Tread Strip', 128, 32)
def _(p, W):
    for i in range(int(W / 14) + 1):
        x = i * 14; p.poly([(x, 6), (x + 8, 6), (x + 14, 50), (x + 6, 50)]); p.poly([(x + 6, 50), (x + 14, 50), (x + 8, 94), (x, 94)])
@orx('trail_spark_plug', 'Spark Plug Art', 64, 96)
def _(p, W):
    c = W / 2
    p.rect(c - 5, 2, c + 5, 14, r=2); p.rect(c - 9, 14, c + 9, 44, r=6)
    for y in (18, 26, 34): p.rect(c - 10, y, c + 10, y + 3, fill=0)
    p.poly([(c - 13, 46), (c + 13, 46), (c + 13, 60), (c - 13, 60)]); p.rect(c - 8, 60, c + 8, 84)
    for y in (64, 70, 76): p.line([(c - 8, y), (c + 8, y + 3)], 1.6, fill=0)
    p.rect(c - 2, 84, c + 2, 92); p.rect(c - 2, 92, c + 8, 96)
@orx('piston', 'Piston', 96, 96)
def _(p, W):
    p.rect(22, 8, 78, 50, r=6)
    for y in (14, 22, 30): p.rect(22, y, 78, y + 3, fill=0)
    p.ell(50, 40, 7, fill=0); p.poly([(44, 46), (56, 46), (60, 84), (40, 84)]); p.ell(50, 88, 12); p.ell(50, 88, 5, fill=0)
@orx('crossed_wrenches', 'Crossed Wrenches', 96, 96)
def _(p, W):
    for sgn in (1, -1):
        a, b = (50 - sgn * 34, 84), (50 + sgn * 30, 16)
        p.line([a, b], 9)
        p.ell(b[0], b[1], 13); p.poly([(b[0] - 5, b[1] - 16), (b[0] + 5, b[1] - 16), (b[0] + 4, b[1]), (b[0] - 4, b[1])], fill=0)
        p.ell(a[0], a[1], 9); p.ell(a[0], a[1], 4, fill=0)
@orx('goggle_skull', 'Goggle Skull', 96, 96)
def _(p, W):
    p.ell(50, 44, 34, 32); p.rect(32, 60, 68, 88, r=6)
    p.rect(14, 34, 86, 52, r=9, fill=0); p.ell(36, 43, 11, 7); p.ell(64, 43, 11, 7)
    p.poly([(46, 60), (54, 60), (50, 68)], fill=0)
    for x in (40, 50, 60): p.rect(x - 2, 76, x + 2, 88, fill=0)
@orx('dust_devil', 'Dust Devil', 96, 96)
def _(p, W):
    for i in range(7):
        y = 10 + i * 12; w = 40 - i * 5; dx = 6 * math.sin(i)
        p.ell(50 + dx, y, w, 5)
        p.ell(50 + dx, y, max(w - 5, 2), 2.4, fill=0)
@orx('mud_bog_text', 'Mud Bog', 128, 48)
def _(p, W):
    text_at(p, W / 2, 44, 'MUD BOG', OBL, 50); splat(p, 12, 86, 8, 7, 7); splat(p, W - 14, 88, 9, 7, 8)
@orx('quad_squad', 'Quad Squad', 128, 48)
def _(p, W):
    p.rect(4, 6, W - 4, 94, r=14); p.rect(10, 12, W - 10, 88, r=10, fill=0); text_at(p, W / 2, 52, 'QUAD SQUAD', DJ, 34)
@orx('king_of_the_dunes', 'King of the Dunes', 128, 64)
def _(p, W):
    p.poly([(W / 2 - 22, 30), (W / 2 - 22, 8), (W / 2 - 11, 20), (W / 2, 4), (W / 2 + 11, 20), (W / 2 + 22, 8), (W / 2 + 22, 30)])
    text_at(p, W / 2, 50, 'KING OF THE', DJ, 16); text_at(p, W / 2, 78, 'DUNES', DJ, 34)
@orx('braaap', 'Braaap', 128, 48)
def _(p, W):
    text_at(p, W / 2 + 6, 50, 'BRAAAP', OBL, 54)
    for y in (30, 50, 70): p.line([(2, y), (16, y)], 5)
@orx('backwoods', 'Backwoods', 128, 48)
def _(p, W):
    pine(p, 12, 96, 60); pine(p, W - 12, 96, 60); text_at(p, W / 2, 56, 'BACKWOODS', DJ, 30)
@orx('get_muddy', 'Get Muddy', 128, 48)
def _(p, W):
    text_at(p, W / 2, 46, 'GET MUDDY', DJ, 50); splat(p, 16, 88, 9, 7, 11); splat(p, W / 2, 92, 6, 7, 12); splat(p, W - 18, 86, 10, 7, 13)
@orx('no_road', 'No Road No Problem', 128, 64)
def _(p, W):
    p.rect(4, 4, W - 4, 96, r=8); p.rect(10, 10, W - 10, 90, r=5, fill=0)
    text_at(p, W / 2, 34, 'NO ROAD', DJ, 26); text_at(p, W / 2, 68, 'NO PROBLEM', DJ, 20)
@orx('mountain_badge', 'Mountain Badge', 96, 96)
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 40, fill=0)
    p.poly([(16, 70), (38, 34), (50, 52), (64, 26), (84, 70)]); p.rect(16, 70, 84, 76)
    text_at(p, 50, 85, 'EST 04', DJ, 9)
@orx('chevrons', 'Chevrons', 128, 32)
def _(p, W):
    for i in range(5):
        x = 8 + i * 24; p.poly([(x, 4), (x + 12, 4), (x + 28, 50), (x + 12, 96), (x, 96), (x + 16, 50)])
@orx('dune_rat', 'Dune Rat', 128, 48)
def _(p, W):
    p.blob([(0, 100), (0, 86), (30, 70), (60, 86), (90, 74), (W, 84), (W, 100), (W, 100), (0, 100), (0, 100)])
    text_at(p, W / 2, 38, 'DUNE RAT', OBL, 44)
@orx('star_band', 'Star Band', 128, 32)
def _(p, W):
    p.rect(0, 0, W, 12); p.rect(0, 88, W, 100)
    for i in range(5): p.poly(star_pts(14 + i * (W - 28) / 4, 50, 26, 11))

# Story rewards (Chapter 4 "Mud Season"): stay out of the catalog until earned
@orx('reward_mud_season', 'Mud Season', 100, 100, 10, 5, 'decal:reward_mud_season')
def _(p, W):
    p.ell(50, 50, 48); p.ell(50, 50, 43, fill=0); knobby(p, 50, 52, 20)
    arc_text(p, 50, 50, 36, 'MUD SEASON', DJ, 11, -90); arc_text(p, 50, 50, 36, 'CHAPTER 4', DJ, 8, 90, inside=True)
@orx('reward_winch_hero', 'Winch Hero', 128, 64, 10, 5, 'decal:reward_winch_hero')
def _(p, W):
    p.poly([(6, 10), (W - 6, 10), (W - 16, 50), (W - 6, 90), (6, 90), (16, 50)]); p.poly([(14, 18), (W - 14, 18), (W - 23, 50), (W - 14, 82), (14, 82), (23, 50)], fill=0)
    text_at(p, W / 2, 50, 'WINCH HERO', DJ, 20)
@orx('reward_beach_ready', 'Beach Ready', 100, 100, 10, 5, 'decal:reward_beach_ready')
def _(p, W):
    p.ell(50, 40, 22)
    for i in range(12):
        a = 2 * math.pi * i / 12; p.line([(50 + 28 * math.cos(a), 40 + 28 * math.sin(a)), (50 + 36 * math.cos(a), 40 + 36 * math.sin(a))], 3)
    for k in range(2): p.line([(4 + x, 80 + k * 10 + 4 * math.sin(x / 8)) for x in range(0, 93, 3)], 3)
    text_at(p, 50, 40, 'BEACH', DJ, 11, fill=0)
@orx('reward_kart_kid', 'Kart Kid', 100, 100, 10, 5, 'decal:reward_kart_kid')
def _(p, W):
    p.rect(6, 6, 94, 94, r=12); p.rect(12, 12, 88, 88, r=8, fill=0)
    for x in (26, 74): p.ell(x, 62, 10); p.ell(x, 62, 4, fill=0)
    p.line([(16, 56), (84, 56)], 4); p.rect(42, 40, 56, 56, r=3); p.ell(48, 34, 6)
    text_at(p, 50, 82, 'KART KID', DJ, 11)
@orx('reward_pull_starter', 'Pull Starter', 128, 64, 10, 5, 'decal:reward_pull_starter')
def _(p, W):
    p.rect(4, 8, W - 4, 92, r=46); p.rect(10, 14, W - 10, 86, r=40, fill=0)
    p.ell(28, 50, 18); p.ell(28, 50, 11, fill=0); p.ell(28, 50, 4)
    text_at(p, W * 0.6, 50, 'PULL STARTER', DJ, 17)
# ---- The Naughty Sleigh secret (src/naughty.h): eight stickers, for every mechanic once Santa has said sorry.
NAUGHTY = 'decal:naughty_sleigh'
@bk('naughty_krampus', 'Krampus', 96, 96, 15, 4, NAUGHTY)
def _(p, W):
    p.poly([(30, 30), (10, 4), (22, 34)]); p.poly([(70, 30), (90, 4), (78, 34)])
    p.ell(50, 58, 28, 34)
    for sg in (-1, 1): p.poly([(50 + sg * 6, 48), (50 + sg * 22, 42), (50 + sg * 18, 54)], fill=0)
    p.poly([(30, 66), (70, 66), (64, 80), (36, 80)], fill=0)
    for x in (38, 46, 54, 62): p.poly([(x - 3, 66), (x + 3, 66), (x, 74)])
    p.poly([(46, 80), (54, 80), (50, 99)])
@bk('naughty_list', 'Naughty List', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    p.rect(18, 10, 82, 90)
    for y in (10, 90): p.ell(50, y, 40, 7)
    text_at(p, 50, 24, 'NAUGHTY', DJ, 12, fill=0)
    for y in (42, 54, 66, 78):
        p.line([(26, y), (62, y)], 3, fill=0); text_at(p, 72, y, 'X', DJ, 11, fill=0)
@bk('naughty_horns', 'Goat Horns', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    for sg in (-1, 1):
        pts = []
        for i in range(30):
            t = i / 29; a = t * 1.4 * math.pi
            pts.append((50 + sg * (10 + 30 * math.sin(a * 0.7)), 80 - 58 * t + 8 * math.sin(a)))
        for i in range(len(pts) - 1): p.line([pts[i], pts[i + 1]], 12 - 9 * i / 29)
@bk('naughty_chain', 'Chain', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    for i in range(7):
        x = 6 + i * 13
        if i % 2: p.rect(x - 2, 46, x + 10, 54)
        else: p.ell(x + 4, 50, 9, 14); p.ell(x + 4, 50, 4.5, 8, fill=0)
@bk('naughty_coal', 'Lump of Coal', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    for x, y, r in ((50, 68, 22), (32, 74, 14), (68, 74, 14)): p.ell(x, y, r)
    for x, h in ((36, 40), (50, 56), (64, 40)): p.poly([(x - 8, 50), (x, 50 - h), (x + 8, 50)])
@bk('naughty_cane', 'Cracked Candy Cane', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    p.line([(60, 96), (60, 34)] + [(42 + 18 * math.cos(math.radians(a)), 34 - 18 * math.sin(math.radians(a))) for a in range(0, 181, 6)] + [(24, 42)], 14)
    p.poly([(50, 64), (72, 58), (54, 70), (74, 76), (48, 74)], fill=0)
@bk('naughty_tab', 'Put It On My Tab', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    p.rect(4, 22, 96, 78, r=6)
    text_at(p, 50, 38, 'PUT IT ON', DJ, 15, fill=0); text_at(p, 50, 62, 'MY TAB', DJ, 15, fill=0)
@bk('naughty_eyes', 'Red Eyes', 96, 96, 10, 5, NAUGHTY)
def _(p, W):
    for sg in (-1, 1): p.poly([(50 + sg * 6, 54), (50 + sg * 40, 36), (50 + sg * 36, 58), (50 + sg * 12, 64)])

# ---- Semi, camper and RV decals (rigs part 7c): door lettering, placards, CB talk, made-up freight lines and
# camping badges. All made up: no real carrier, maker or park names. They fit every vehicle type ("Rigs" bookmark).
RIG = []
def fit_at(p, cx, cy, text, path, size, maxw=None, fill=255):
    # text_at, shrunk until it is no wider than maxw (drawing units; default: what fits around cx)
    if maxw is None:
        wt = p.w * 100.0 / p.h if p.w != p.h else 100.0
        maxw = 2 * min(cx - 4, wt - 4 - cx)
    while size > 4 and ImageFont.truetype(path, int(size * p.k)).getlength(text) / p.k > maxw: size -= 1
    text_at(p, cx, cy, text, path, size, fill)
def rg(name, title, w=96, h=96, price=10, copies=5, unlock=''):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); RIG.append((name, title, price, copies, unlock)); return fn
    return wrap
@rg('rig_prairie_line', 'Prairie Line Freight', 192, 64, 15, 4)
def _(p, W):
    p.poly([(4, 70), (W * 0.18, 18), (W * 0.30, 52), (W * 0.40, 30), (W * 0.52, 70)])
    p.rect(4, 74, W - 4, 80)
    fit_at(p, W * 0.70, 36, 'PRAIRIE LINE', DJ, 30, W * 0.44); fit_at(p, W * 0.70, 64, 'FREIGHT', DJ, 22, W * 0.4)
@rg('rig_long_haul', 'Long Haul', 192, 64, 10, 5)
def _(p, W):
    fit_at(p, W * 0.5, 46, 'Long Haul', SERIF_BI, 62)
    p.line([(W * 0.12, 86), (W * 0.88, 86)], 4)
@rg('rig_coast_to_coast', 'Coast to Coast', 96, 96, 10, 5)
def _(p, W):
    p.blob([(50, 4), (66, 4), (86, 10), (92, 14), (94, 44), (84, 74), (50, 98), (16, 74), (6, 44), (8, 14), (14, 10), (34, 4), (50, 4)])
    p.blob([(50, 11), (64, 11), (80, 16), (85, 19), (87, 44), (78, 69), (50, 89), (22, 69), (13, 44), (15, 19), (20, 16), (36, 11), (50, 11)], fill=0)
    fit_at(p, 50, 34, 'COAST', DJ, 17, 60); fit_at(p, 50, 50, 'TO', DJ, 11); fit_at(p, 50, 66, 'COAST', DJ, 17, 50)
@rg('rig_owner_operator', 'Owner Operator', 192, 48, 10, 5)
def _(p, W):
    fit_at(p, W * 0.5, 50, 'OWNER OPERATOR', DJ, 50)
# Owner mode reward (shop growth K2): a vanity plate, every career on the computer once Owner mode is beaten
@rg('owner_plate', 'Owner Plate', 128, 64, 10, 5, 'decal:owner_plate')
def _(p, W):
    p.rect(2, 4, W - 2, 96, r=10); p.rect(8, 10, W - 8, 90, fill=0, r=7)
    for x in (16, W - 16): p.ell(x, 20, 4)
    fit_at(p, W * 0.5, 24, 'PROPRIETOR', DJ, 14, W * 0.7)
    p.poly(star_pts(W * 0.2, 60, 16, 7)); p.poly(star_pts(W * 0.8, 60, 16, 7))
    fit_at(p, W * 0.5, 60, 'OWNER', DJ, 42, W * 0.5)
@rg('rig_gross_weight', 'Door Lettering', 160, 80, 10, 5)
def _(p, W):
    fit_at(p, W * 0.5, 16, 'GVW 80,000 LBS', DJ, 15)
    fit_at(p, W * 0.5, 38, 'TARE 18,400', DJ, 15)
    fit_at(p, W * 0.5, 60, 'USDOT 0001953', DJ, 15)
    fit_at(p, W * 0.5, 82, 'ICC MC 4417', DJ, 15)
@rg('rig_breaker', 'Breaker One-Nine', 192, 64, 10, 5)
def _(p, W):
    p.rect(W * 0.04, 30, W * 0.10, 70); p.line([(W * 0.07, 30), (W * 0.07, 2)], 3)
    for r in (10, 18): p.arc(W * 0.07, 6, r, 300, 360, 3); p.arc(W * 0.07, 6, r, 180, 240, 3)
    fit_at(p, W * 0.57, 50, 'BREAKER 1-9', DJ, 44, W * 0.8)
@rg('rig_ten_four', 'Ten-Four', 96, 96, 10, 5)
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 40, fill=0)
    fit_at(p, 50, 46, '10-4', DJ, 34, 66); fit_at(p, 50, 72, 'GOOD BUDDY', DJ, 9, 56)
@rg('rig_diesel_power', 'Diesel Power', 96, 96, 10, 5)
def _(p, W):
    p.rect(34, 18, 66, 50, r=3); p.rect(30, 12, 70, 20, r=2); p.rect(46, 50, 54, 74)
    p.ell(50, 78, 9); p.ell(50, 78, 4, fill=0)
    fit_at(p, 50, 92, 'DIESEL POWER', DJ, 11)
    for x in (38, 50, 62): p.line([(x, 8), (x - 4, -2)], 2)
@rg('rig_wide_load', 'Wide Load Banner', 192, 48, 10, 4)
def _(p, W):
    p.rect(0, 0, W, 100); p.rect(4, 8, W - 4, 92, fill=0)
    fit_at(p, W * 0.5, 52, 'WIDE LOAD', DJ, 66, W - 20)
@rg('rig_oversize', 'Oversize Load Banner', 192, 48, 10, 4)
def _(p, W):
    p.rect(0, 0, W, 100); p.rect(4, 8, W - 4, 92, fill=0)
    fit_at(p, W * 0.5, 52, 'OVERSIZE LOAD', DJ, 56, W - 20)
@rg('rig_wide_turns', 'Makes Wide Turns', 96, 96, 10, 5)
def _(p, W):
    p.rect(6, 14, 94, 86, r=6); p.rect(10, 18, 90, 82, fill=0, r=4)
    fit_at(p, 50, 30, 'CAUTION', DJ, 14, 72)
    fit_at(p, 50, 50, 'THIS VEHICLE', DJ, 10, 72); fit_at(p, 50, 64, 'MAKES WIDE', DJ, 10, 72); fit_at(p, 50, 76, 'TURNS', DJ, 10, 72)
@rg('rig_air_brakes', 'Air Brakes', 96, 48, 10, 6)
def _(p, W):
    p.rect(2, 4, W - 2, 96, r=8); p.rect(8, 14, W - 8, 86, fill=0, r=5)
    fit_at(p, W * 0.5, 52, 'AIR BRAKES', DJ, 40, W - 24)
@rg('rig_chrome_stack', 'Twin Stacks', 96, 96, 10, 5)
def _(p, W):
    for x in (30, 70):
        p.rect(x - 7, 26, x + 7, 96); p.poly([(x - 7, 26), (x + 7, 26), (x + 7, 10)])
        for y in (40, 60, 80): p.rect(x - 9, y, x + 9, y + 4)
    for k, (x, y, r) in enumerate(((36, 6, 5), (46, 2, 7), (76, 4, 5), (86, 1, 7))): p.ell(x, y + 4, r)
@rg('rig_gone_camping', 'Gone Camping', 192, 64, 10, 5)
def _(p, W):
    p.poly([(6, 90), (30, 30), (54, 90)]); p.poly([(26, 90), (30, 60), (34, 90)], fill=0)
    p.line([(30, 30), (30, 18)], 2.5)
    fit_at(p, W * 0.6, 50, 'Gone Camping', SERIF_BI, 54, W * 0.74)
@rg('rig_happy_camper', 'Happy Camper', 96, 96, 10, 5)
def _(p, W):
    p.blob([(16, 66), (16, 36), (30, 30), (56, 30), (80, 30), (88, 44), (88, 66), (60, 66), (40, 66), (16, 66)])
    p.rect(26, 38, 44, 50, fill=0, r=3); p.rect(54, 38, 66, 62, fill=0, r=2)
    p.ell(40, 70, 8); p.ell(40, 70, 3, fill=0); p.line([(88, 62), (98, 66)], 3)
    fit_at(p, 50, 90, 'HAPPY CAMPER', DJ, 11)
    for x in (28, 50, 72): p.line([(x, 20), (x, 12)], 2)
@rg('rig_pine_ridge', 'Pine Ridge Park', 96, 96, 10, 5)
def _(p, W):
    p.ell(50, 50, 46); p.ell(50, 50, 41, fill=0)
    for x, h in ((36, 30), (50, 40), (64, 30)): p.poly([(x - 10, 66), (x, 66 - h), (x + 10, 66)])
    p.rect(20, 66, 80, 70)
    arc_text(p, 50, 50, 33, 'PINE RIDGE', DJ, 10, a_mid=-90)
    arc_text(p, 50, 50, 33, 'STATE PARK', DJ, 9, a_mid=90, inside=True)
@rg('rig_mountain_sunset', 'Mountain Sunset', 192, 64, 15, 4)
def _(p, W):
    p.ell(W * 0.5, 56, 26)
    for k in range(9):
        a = math.radians(180 + 22.5 * k)
        p.line([(W * 0.5 + 32 * math.cos(a), 56 + 32 * math.sin(a)), (W * 0.5 + 44 * math.cos(a), 56 + 44 * math.sin(a))], 4)
    p.poly([(0, 100), (W * 0.20, 46), (W * 0.34, 76), (W * 0.50, 52), (W * 0.66, 78), (W * 0.82, 44), (W, 100)], fill=0)
    p.poly([(0, 100), (W * 0.20, 54), (W * 0.34, 84), (W * 0.50, 60), (W * 0.66, 86), (W * 0.82, 52), (W, 100)])
@rg('rig_retro_swoosh', 'Retro Swoosh', 192, 48, 15, 4)
def _(p, W):
    for k, y in enumerate((20, 46, 72)):
        p.poly([(0, y + 10), (W * 0.65, y - 4), (W, y - 16), (W, y - 8), (W * 0.65, y + 6), (0, y + 22)])
@rg('rig_home_on_wheels', 'Home Sweet Road', 192, 64, 10, 5)
def _(p, W):
    p.poly([(6, 56), (26, 34), (46, 56)]); p.rect(12, 56, 40, 86); p.rect(22, 66, 30, 86, fill=0)
    fit_at(p, W * 0.6, 50, 'Home Sweet Road', SERIF_BI, 46, W * 0.74)
@rg('rig_snowbird', 'Snowbird', 96, 96, 10, 5)
def _(p, W):
    p.blob([(20, 56), (34, 40), (56, 40), (70, 46), (86, 34), (96, 30), (84, 50), (72, 66), (40, 70), (20, 56)])
    p.poly([(44, 46), (62, 18), (60, 46)]); p.ell(28, 50, 2.5, fill=0); p.poly([(16, 54), (6, 56), (18, 58)])
    fit_at(p, 50, 88, 'SNOWBIRD', DJ, 15)
@rg('rig_compass_rose', 'Compass Rose', 96, 96, 10, 5)
def _(p, W):
    p.ell(50, 50, 40); p.ell(50, 50, 36, fill=0)
    p.poly(star_pts(50, 50, 46, 9, n=4, rot=-90)); p.poly(star_pts(50, 50, 28, 6, n=4, rot=-45))
    fit_at(p, 50, 6, 'N', DJ, 10)

# ---- Holiday picks K3: six more holiday stickers, on sale from the start. Appended at the very end of PACK so the
# decal ids (6000 + k) of everything before them stay the same.
HOLIDAY2 = []  # (image, name, price, copies, unlock)
def hol(name, title, price=10, copies=5):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(); fn(pen); pen.save(name); HOLIDAY2.append((name, title, price, copies, '')); return fn
    return wrap
@hol('jack_o_lantern', "Jack-o'-Lantern")
def _(p):  # a tall, lit-up jack-o'-lantern with a crooked toothy grin and glow lines
    for dx, rx in ((-20, 18), (20, 18), (0, 22)): p.ell(50 + dx, 60, rx, 30)
    p.blob([(46, 32), (44, 22), (46, 14), (52, 10), (56, 14), (54, 22), (54, 32), (46, 32)])
    p.curve((54, 14), (62, 6), (72, 8), (76, 16), 2.5)
    for sgn in (1, -1): p.poly([(50 + sgn * 6, 54), (50 + sgn * 24, 46), (50 + sgn * 22, 58)], fill=0)
    p.poly([(46, 62), (54, 62), (50, 56)], fill=0)
    p.blob([(26, 68), (40, 82), (60, 82), (74, 68), (60, 74), (40, 74), (26, 68)], fill=0)
    for x in (38, 50, 62): p.poly([(x - 4, 70), (x + 4, 70), (x, 78)])
    for a in (200, 240, 300, 340): p.line([(50 + 44 * math.cos(math.radians(a)), 58 + 40 * math.sin(math.radians(a))),
                                          (50 + 52 * math.cos(math.radians(a)), 58 + 48 * math.sin(math.radians(a)))], 3)
@hol('just_married', 'Just Married', 15, 4)
def _(p):  # wedding script with two linked hearts
    heart(p, 40, 30, 16); heart(p, 60, 30, 16); heart(p, 40, 30, 11, fill=0); heart(p, 60, 30, 11, fill=0)
    fit_at(p, 50, 64, 'JUST', DJ, 22, 90); fit_at(p, 50, 86, 'MARRIED', DJ, 22, 96)
@hol('baby_new_year', 'Baby New Year')
def _(p):  # a baby in a top hat with the year's sash
    p.rect(34, 2, 66, 26, r=2); p.rect(24, 24, 76, 30, r=2); p.rect(34, 18, 66, 22, fill=0)
    p.ell(50, 52, 24, 22); p.ell(26, 52, 5); p.ell(74, 52, 5)
    for sgn in (1, -1): p.ell(50 + sgn * 9, 48, 3, fill=0)
    p.arc(50, 56, 8, 20, 160, 2.5, fill=0); p.ell(50, 34, 4, 3, fill=0)
    p.blob([(30, 74), (40, 72), (60, 72), (70, 74), (76, 98), (24, 98), (30, 74)])
    p.line([(30, 78), (72, 96)], 4, fill=0)
@hol('groundhog', 'Groundhog')
def _(p):  # popping out of its hole, checking for its shadow
    p.ell(50, 92, 46, 9)
    p.blob([(28, 92), (24, 64), (30, 40), (50, 36), (70, 40), (76, 64), (72, 92), (28, 92)])
    p.ell(50, 34, 20, 17); p.ell(34, 22, 5); p.ell(66, 22, 5)
    for sgn in (1, -1): p.ell(50 + sgn * 8, 30, 3, fill=0)
    p.ell(50, 38, 5, 3.5, fill=0); p.rect(46, 43, 54, 50, fill=0); p.line([(50, 43), (50, 50)], 1.5)
    p.ell(50, 66, 12, 16, fill=0); p.ell(50, 66, 9, 13)
    p.ell(50, 92, 40, 5, fill=0)
@hol('best_mom', 'Best Mom')
def _(p):  # a big heart that says MOM, with a BEST ribbon across the top
    heart(p, 50, 56, 38); fit_at(p, 50, 58, 'MOM', DJ, 24, 56, fill=0)
    p.rect(8, 6, 92, 28, fill=0); p.poly([(4, 8), (96, 8), (90, 17), (96, 26), (4, 26), (10, 17)])
    fit_at(p, 50, 17, 'BEST', DJ, 13, 60, fill=0)
@hol('no1_dad', '#1 Dad')
def _(p):  # a necktie under #1 DAD
    fit_at(p, 50, 14, '#1 DAD', DJ, 22, 96)
    p.poly([(42, 30), (58, 30), (55, 40), (45, 40)]); p.poly([(45, 42), (55, 42), (64, 84), (50, 98), (36, 84)])
    for y in (54, 66, 78): p.line([(40, y + 4), (60, y - 4)], 2.5, fill=0)


# ---- Car shows (gap check N2): stickers the Expo Hall's monthly show opens (unlock keys "decal:show_*", carshow.cpp
# record()). Appended at the very end of PACK so the decal ids (6000 + k) of everything before them stay the same.
SHOW = []  # (image, name, price, copies, unlock)
def shw(name, title, w=96, h=96, price=10, copies=5):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); SHOW.append((name, title, price, copies, 'decal:' + name)); return fn
    return wrap
def rosette(p, cx, cy, r):
    for k in range(16):  # pleated edge
        a = math.radians(k * 22.5)
        p.ell(cx + r * 0.78 * math.cos(a), cy + r * 0.78 * math.sin(a), r * 0.26)
    p.ell(cx, cy, r * 0.8)
@shw('show_car', 'Show Car', 192, 64)
def _(p, W):  # a dash plaque: rounded frame, SHOW CAR, the hall's star
    p.rect(2, 4, W - 2, 96, r=18); p.rect(9, 11, W - 9, 89, fill=0, r=13)
    p.poly(star_pts(24, 50, 16, 7)); p.poly(star_pts(W - 24, 50, 16, 7))
    fit_at(p, W * 0.5, 50, 'SHOW CAR', DJ, 40, W - 96)
@shw('show_first_place', 'First Place')
def _(p, W):  # a ribbon rosette with two tails
    p.poly([(36, 56), (48, 60), (40, 98), (32, 88), (22, 94)]); p.poly([(64, 56), (52, 60), (60, 98), (68, 88), (78, 94)])
    rosette(p, 50, 40, 38); p.ell(50, 40, 22, fill=0); p.ell(50, 40, 18)
    fit_at(p, 50, 40, '1st', DJ, 20, 30, fill=0)
@shw('best_in_show', 'Best in Show', 96, 96, 15, 4)
def _(p, W):  # a trophy cup over BEST IN SHOW
    p.poly([(26, 6), (74, 6), (74, 12), (26, 12)])
    p.poly([(28, 8), (72, 8), (70, 30), (60, 46), (50, 50), (40, 46), (30, 30)])
    for sgn in (1, -1): p.arc(50 + sgn * 26, 20, 9, 0, 360, 3.5)
    p.rect(46, 48, 54, 60); p.rect(36, 60, 64, 66, r=2)
    p.poly(star_pts(50, 26, 9, 4), fill=0)
    p.rect(4, 70, 96, 98, r=4); fit_at(p, 50, 84, 'BEST IN SHOW', DJ, 15, 86, fill=0)
@shw('show_survivor', 'Survivor', 192, 64)
def _(p, W):  # an old-style oval: ALL ORIGINAL SURVIVOR
    p.ell(W / 2, 50, W / 2 - 3, 46); p.ell(W / 2, 50, W / 2 - 10, 39, fill=0)
    fit_at(p, W / 2, 34, 'ALL ORIGINAL', DJ, 14, W * 0.5); fit_at(p, W / 2, 62, 'SURVIVOR', SERIF_BI, 34, W * 0.7)
@shw('show_street', 'Street Machine', 192, 64)
def _(p, W):  # slanted script with speed lines
    for y, x0 in ((30, 14), (50, 6), (70, 18)): p.line([(x0, y), (x0 + 22, y)], 4)
    fit_at(p, W * 0.58, 50, 'Street Machine', SERIF_BI, 50, W * 0.78)
@shw('show_dyno_day', 'Dyno Day')
def _(p, W):  # a gauge with the needle pinned, DYNO DAY under it
    p.arc(50, 52, 42, 180, 360, 8)
    for k in range(7):
        a = math.radians(180 + k * 30)
        p.line([(50 + 30 * math.cos(a), 52 + 30 * math.sin(a)), (50 + 38 * math.cos(a), 52 + 38 * math.sin(a))], 3)
    p.line([(50, 52), (82, 28)], 5); p.ell(50, 52, 7)
    fit_at(p, 50, 80, 'DYNO DAY', DJ, 18, 92)
@shw('show_holiday_lights', 'Holiday Lights')
def _(p, W):  # a star over a swag of bulbs
    p.poly(star_pts(50, 22, 20, 8))
    p.curve((4, 46), (30, 64), (70, 64), (96, 46), 2.5)
    for k in range(6):
        t = (k + 0.5) / 6; x = 4 + 92 * t; y = 46 + 18 * 4 * t * (1 - t) * 0.75
        p.rect(x - 2.5, y, x + 2.5, y + 4); p.ell(x, y + 9, 4.5, 6)
    fit_at(p, 50, 88, 'HOLIDAY LIGHTS', DJ, 11, 96)
@shw('show_creep_show', 'Creep Show')
def _(p, W):  # a bat over dripping CREEP SHOW letters
    p.blob([(50, 20), (40, 6), (24, 4), (4, 14), (14, 18), (18, 28), (28, 26), (36, 34), (42, 30), (50, 36),
            (58, 30), (64, 34), (72, 26), (82, 28), (86, 18), (96, 14), (76, 4), (60, 6), (50, 20)])
    p.ell(50, 26, 9, 11); p.poly([(42, 20), (44, 8), (48, 17)]); p.poly([(58, 20), (56, 8), (52, 17)])
    p.ell(46, 24, 2, fill=0); p.ell(54, 24, 2, fill=0)
    fit_at(p, 50, 62, 'CREEP SHOW', DJ, 18, 96)
    for x, l in ((16, 10), (34, 16), (52, 8), (70, 14), (86, 9)): p.line([(x, 70), (x, 70 + l)], 3); p.ell(x, 72 + l, 3)

# The pack: id, name, price, copies, unlock key ("" = on sale from the start).
# ---- Semi trailer decals (rigs, H2 trailers): placards, banners, safety tape and hauler badges. All made up: no real
# carrier names. They fit every vehicle type ("Rigs" bookmark); this list goes after every other one (ids = place).
TRAILER = []
def trx(name, title, w=96, h=96, price=10, copies=5, unlock=''):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); TRAILER.append((name, title, price, copies, unlock)); return fn
    return wrap
@trx('trl_flammable', 'Flammable Placard', 96, 96, 10, 5)
def _(p, W):
    p.poly([(50, 2), (98, 50), (50, 98), (2, 50)]); p.poly([(50, 9), (91, 50), (50, 91), (9, 50)], fill=0)
    p.blob([(50, 18), (60, 30), (66, 40), (62, 52), (58, 46), (56, 44), (54, 50), (50, 58), (42, 54), (40, 46),
            (42, 40), (40, 44), (36, 48), (36, 40), (42, 28), (50, 18)])
    fit_at(p, 50, 66, 'FLAMMABLE', DJ, 10, 54); fit_at(p, 50, 80, '3', DJ, 12)
@trx('trl_oversize_load', 'Oversize Load', 192, 48, 10, 5)
def _(p, W):
    p.rect(2, 4, W - 2, 96, r=6); p.rect(8, 12, W - 8, 88, fill=0, r=4); fit_at(p, W / 2, 50, 'OVERSIZE LOAD', DJ, 54, W - 30)
@trx('trl_wide_load', 'Wide Load', 192, 48, 10, 5)
def _(p, W):
    p.rect(2, 4, W - 2, 96); fit_at(p, W / 2, 50, 'WIDE LOAD', DJ, 62, W - 30, fill=0)
@trx('trl_stay_back', 'Stay Back', 192, 64, 10, 5)
def _(p, W):
    fit_at(p, W / 2, 32, 'STAY BACK', DJ, 40, W - 20); fit_at(p, W / 2, 74, '300 FEET', DJ, 30, W - 60)
@trx('trl_reefer', 'Reefer Unit', 96, 96, 10, 5)
def _(p, W):
    for a in range(6):
        import math
        t = math.pi * a / 3; dx, dy = math.cos(t), math.sin(t)
        p.line([(50 - 30 * dx, 40 - 30 * dy), (50 + 30 * dx, 40 + 30 * dy)], 5)
        for sg in (-1, 1):
            q = (50 + 20 * dx, 40 + 20 * dy); r = (q[0] + 9 * math.cos(t + sg * 0.8), q[1] + 9 * math.sin(t + sg * 0.8))
            p.line([q, r], 4); q2 = (50 - 20 * dx, 40 - 20 * dy)
            p.line([q2, (q2[0] - 9 * math.cos(t - sg * 0.8), q2[1] - 9 * math.sin(t - sg * 0.8))], 4)
    fit_at(p, 50, 86, 'REEFER', DJ, 20, 90)
@trx('trl_grain', 'Grain Hauler', 96, 96, 10, 5)
def _(p, W):
    p.line([(50, 70), (50, 8)], 4)
    for k in range(5):
        y = 14 + k * 10
        for sg in (-1, 1): p.blob([(50, y + 8), (50 + sg * 4, y), (50 + sg * 12, y - 4), (50 + sg * 12, y + 2),
                                   (50 + sg * 12, y + 8), (50 + sg * 6, y + 10), (50, y + 8)])
    fit_at(p, 50, 86, 'GRAIN', DJ, 22, 90)
@trx('trl_livestock', 'Livestock', 96, 96, 10, 5)
def _(p, W):
    p.ell(50, 42, 18, 22)
    for sg in (-1, 1):
        p.curve((50 + sg * 14, 26), (50 + sg * 30, 26), (50 + sg * 40, 18), (50 + sg * 42, 6), 5)
        p.ell(50 + sg * 21, 34, 7, 4)
    p.ell(43, 52, 3, fill=0); p.ell(57, 52, 3, fill=0)
    fit_at(p, 50, 84, 'LIVESTOCK', DJ, 16, 92)
@trx('trl_conspicuity', 'Safety Tape', 192, 32, 5, 10)
def _(p, W):
    n = 8
    for k in range(n):
        x0 = 2 + k * (W - 4) / n
        p.rect(x0, 10, x0 + (W - 4) / n - 2, 90, fill=255 if k % 2 == 0 else 0)
        if k % 2: p.rect(x0, 10, x0 + (W - 4) / n - 2, 90, fill=110)
@trx('trl_53_foot', '53 Foot', 96, 64, 10, 5)
def _(p, W):
    fit_at(p, W / 2, 42, "53'", DJ, 70, W - 10); p.rect(10, 86, W - 10, 92)
@trx('trl_max_gross', 'Max Gross', 192, 48, 10, 5)
def _(p, W):
    fit_at(p, W / 2, 30, 'MAX GROSS', DJ, 34, W - 20); fit_at(p, W / 2, 74, '80,000 LBS', DJ, 34, W - 20)
@trx('trl_hows_my_driving', 'How Is My Driving', 192, 64, 10, 5)
def _(p, W):
    fit_at(p, W / 2, 28, "HOW'S MY DRIVING?", DJ, 26, W - 16); fit_at(p, W / 2, 70, 'CALL 1-800-555-0199', DJ, 22, W - 16)

# Diagnose jobs (gap check N5): the "Shop Doctor" pack, a rare reward for a hard diagnosis (unlock decal:shop_doctor).
DIAG = []
def dg(name, title, w=96, h=96, price=10, copies=5, unlock='decal:shop_doctor'):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); DIAG.append((name, title, price, copies, unlock)); return fn
    return wrap
@dg('diag_shop_doctor', 'Shop Doctor')
def _(p, W):
    p.arc(50, 50, 46, 0, 360, 6)
    p.curve((30, 16), (26, 50), (40, 64), (50, 64), 5)    # stethoscope tubes
    p.curve((70, 16), (74, 50), (60, 64), (50, 64), 5)
    p.line([(50, 64), (50, 74)], 5)
    p.ell(50, 80, 8); p.ell(50, 80, 4, fill=0)           # the chest piece
    p.ell(30, 16, 4); p.ell(70, 16, 4)
    p.line([(36, 38), (64, 38)], 7); p.line([(50, 24), (50, 52)], 7)  # a cross
@dg('diag_heartbeat', 'Heartbeat', 192, 48)
def _(p, W):
    pts = [(4, 50), (W * 0.30, 50), (W * 0.36, 30), (W * 0.42, 74), (W * 0.48, 8), (W * 0.54, 92), (W * 0.60, 50), (W - 4, 50)]
    p.line(pts, 7)
@dg('diag_check_engine', 'Check Engine', 96, 96)
def _(p, W):
    p.rect(22, 34, 74, 70, r=4)
    p.rect(30, 26, 54, 34); p.rect(74, 44, 86, 60); p.rect(10, 44, 22, 60)
    p.rect(34, 42, 62, 62, fill=0)
    text_at(p, 48, 52, '!', DJ, 26)
    fit_at(p, 50, 86, 'CHECK', DJ, 14, 70)
@dg('diag_good_ear', 'Good Ear', 192, 64)
def _(p, W):
    fit_at(p, W * 0.5, 50, 'I FIX WHAT I HEAR', DJ, 40)

# Farm decals (tractor thread, Dec 14 2026, pick P1): barn, rooster, wheat, corn, horseshoe, sunflower, a tractor
# silhouette, fair ribbon, made-up makes' and seed companies' logos, pulling sponsors. Shared with every vehicle type.
FARM = []  # (image, name, price, copies, unlock)
def frm(name, title, w=96, h=96, price=10, copies=5, unlock=''):
    def wrap(fn):
        assert name not in made, name
        pen = Pen(w, h)
        if w != h: pen.k = S * h / 100.0; pen.ox, pen.oy = 0, 0
        fn(pen, w * 100.0 / h); pen.save(name); FARM.append((name, title, price, copies, unlock)); return fn
    return wrap
def wordlogo(p, W, text, path=DJ, size=60, box=False):
    if box: p.rect(2, 8, W - 2, 92, r=10); p.rect(7, 13, W - 7, 87, fill=0, r=7)
    f = ImageFont.truetype(path, int(size * p.k))
    bb = p.d.textbbox((0, 0), text, font=f)
    while bb[2] - bb[0] > (W - 16) * p.k and size > 12:
        size -= 2; f = ImageFont.truetype(path, int(size * p.k)); bb = p.d.textbbox((0, 0), text, font=f)
    x = p.ox + (W * p.k - (bb[2] - bb[0])) / 2 - bb[0]; y = p.oy + (100 * p.k - (bb[3] - bb[1])) / 2 - bb[1]
    p.d.text((x, y), text, font=f, fill=255)
@frm('red_barn', 'Barn', 96, 96)
def _(p, W):
    p.poly([(14, 44), (50, 14), (86, 44), (86, 92), (14, 92)])
    p.poly([(36, 92), (36, 58), (64, 58), (64, 92)], fill=0)
    p.line([(36, 58), (64, 92)], 4, fill=255); p.line([(64, 58), (36, 92)], 4, fill=255)
    p.rect(42, 30, 58, 44, fill=0)
@frm('rooster', 'Rooster', 96, 96)
def _(p, W):
    p.ell(48, 58, 22, 18); p.ell(34, 34, 10); p.poly([(24, 32), (16, 36), (24, 38)])
    p.poly([(30, 22), (34, 14), (38, 22), (42, 16), (42, 26)])
    p.poly([(64, 50), (90, 22), (84, 46), (96, 40), (80, 64)]); p.rect(42, 74, 46, 92); p.rect(54, 74, 58, 92)
@frm('wheat_sheaf', 'Wheat Sheaf', 96, 96)
def _(p, W):
    for a in (-24, -12, 0, 12, 24):
        r = math.radians(a); x0, y0 = 50, 92; x1, y1 = 50 + 70 * math.sin(r), 92 - 70 * math.cos(r)
        p.line([(x0, y0), (x1, y1)], 3)
        for i in range(5):
            t = 0.55 + i * 0.09; cx, cy = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            p.ell(cx - 4, cy, 3.4, 5); p.ell(cx + 4, cy, 3.4, 5)
    p.rect(36, 66, 64, 72, r=3)
@frm('corn_ear', 'Corn', 96, 96)
def _(p, W):
    p.ell(50, 46, 16, 34)
    for r in range(7):
        for c in (-1, 0, 1): p.ell(50 + c * 9, 20 + r * 8, 3.6, 3.2, fill=0)
    p.poly([(34, 60), (14, 92), (46, 78)]); p.poly([(66, 60), (86, 92), (54, 78)])
@frm('farm_horseshoe', 'Lucky Horseshoe', 96, 96)
def _(p, W):
    p.arc(50, 48, 30, 150, 390, 14)
    for a in (160, 200, 240, 300, 340, 20):
        r = math.radians(a); p.ell(50 + 30 * math.cos(r), 48 + 30 * math.sin(r), 2.4, fill=0)
@frm('sunflower', 'Sunflower', 96, 96)
def _(p, W):
    for i in range(16):
        a = 2 * math.pi * i / 16; p.ell(50 + 26 * math.cos(a), 50 + 26 * math.sin(a), 9, 9)
    p.ell(50, 50, 20, fill=0); p.ell(50, 50, 16)
@frm('tractor_silhouette', 'Tractor', 128, 80)
def _(p, W):
    p.ell(38, 62, 30); p.ell(38, 62, 14, fill=0); p.ell(108, 78, 14); p.ell(108, 78, 6, fill=0)
    p.rect(30, 28, 120, 52, r=4); p.rect(52, 6, 58, 30); p.rect(18, 20, 44, 34, r=3)
@frm('blue_ribbon', 'Blue Ribbon', 80, 96)
def _(p, W):
    p.poly([(28, 52), (14, 96), (30, 86), (40, 98), (40, 56)]); p.poly([(52, 52), (66, 96), (50, 86), (40, 98), (40, 56)])
    for i in range(14):
        a = 2 * math.pi * i / 14; p.ell(40 + 22 * math.cos(a), 34 + 22 * math.sin(a), 7)
    p.ell(40, 34, 18, fill=0); fit_at(p, 40, 34, '1st', DJ, 20, 30)
@frm('full_pull', 'Full Pull', 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, 'FULL PULL', OBL, 64, box=True)
@frm('county_fair', 'County Fair', 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, 'COUNTY FAIR', DJ, 52, box=True)
@frm('golden_kernel_seed', 'Golden Kernel Seed', 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, 'GOLDEN KERNEL', FS, 56, box=True)
@frm('earls_feed_seed', "Earl's Feed and Seed", 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, "EARL'S FEED & SEED", DJ, 40)
@frm('farm_fresh', 'Farm Fresh', 128, 48, 10, 5)
def _(p, W): wordlogo(p, W, 'Farm Fresh', SERIF_BI, 64)
@frm('diesel_power', 'Diesel Power', 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, 'DIESEL POWER', OBL, 56)
@frm('pto_power', 'PTO Power', 128, 48, 12, 5)
def _(p, W): wordlogo(p, W, 'PTO POWER', DJ, 56, box=True)
for _mk, _txt, _fnt in (('ironwood', 'IRONWOOD', FS), ('prairie', 'PRAIRIE', DJ), ('hayfield', 'Hayfield', SERIF_BI), ('granger', 'GRANGER', DJ),
                        ('sunrise', 'SUNRISE', DJ), ('cornbelt', 'CORNBELT', DJ), ('homestead', 'Homestead', SERIF_BI), ('big_valley', 'BIG VALLEY', DJ)):
    frm('make_' + _mk, _txt.title() + ' Logo', 128, 48, 12, 5)(lambda p, W, t=_txt, f=_fnt: wordlogo(p, W, t, f, 64))
# Locked farm rewards (story/farm.json special customers): the county fair, the antique show, the parade.
@frm('reward_full_pull_champ', 'Full Pull Champion', 96, 96, 15, 4, 'decal:reward_full_pull_champ')
def _(p, W):
    p.ell(50, 50, 47); p.ell(50, 50, 40, fill=0); p.ell(50, 50, 36)
    fit_at(p, 50, 36, 'FULL PULL', DJ, 16, 60, fill=0); fit_at(p, 50, 58, 'CHAMP', DJ, 20, 60, fill=0)
    p.poly([(30, 70), (50, 78), (70, 70), (66, 80), (50, 86), (34, 80)], fill=0)
@frm('reward_best_in_show', 'Best in Show', 80, 96, 15, 4, 'decal:reward_best_in_show')
def _(p, W):
    p.poly([(28, 52), (14, 96), (30, 86), (40, 98), (40, 56)]); p.poly([(52, 52), (66, 96), (50, 86), (40, 98), (40, 56)])
    for i in range(16):
        a = 2 * math.pi * i / 16; p.ell(40 + 23 * math.cos(a), 34 + 23 * math.sin(a), 7)
    p.ell(40, 34, 19, fill=0); fit_at(p, 40, 29, 'BEST', DJ, 13, 30); fit_at(p, 40, 41, 'IN SHOW', DJ, 9, 32)
@frm('reward_parade_star', 'Parade Star', 96, 96, 15, 4, 'decal:reward_parade_star')
def _(p, W):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + math.pi * i / 5; r = 46 if i % 2 == 0 else 19
        pts.append((50 + r * math.cos(a), 52 + r * math.sin(a)))
    p.poly(pts); fit_at(p, 50, 56, 'PARADE', DJ, 11, 34, fill=0)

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
    (img, name, 15 if sec == 'flags' else 10, 10 if sec == 'flags' else 5, '') for img, name, sec, rc in EXTRA2] + BIKE + RIG + HOLIDAY2 + OFFROAD + TRAILER + SHOW + DIAG + FARM  # new lists go last: ids are 6000 + place
RECOLOUR = {img: rc for img, name, sec, rc in EXTRA2}
SECTION = {img: ('flags' if sec == 'shapes' else sec) for img, name, sec, rc in EXTRA2}
SECTION.update({img: sec for img, name, sec in EMBLEMS})
SECTION.update({img: 'bikes' for img, *_ in BIKE})
SECTION.update({img: 'offroad' for img, *_ in OFFROAD})
SECTION.update({img: 'farm' for img, *_ in FARM})
SECTION.update({img: 'rigs' for img, *_ in RIG})
SECTION.update({img: 'rigs' for img, *_ in TRAILER})
SECTION.update({img: 'holiday' for img, *_ in HOLIDAY2})
SECTION.update({img: 'unlocked' for img, *_ in DIAG})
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
