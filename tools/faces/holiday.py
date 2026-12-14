"""Holiday characters for the painted kit (Enhanced): Santa, Mrs. Claus and the North Pole elves.

Kept out of kit.py / cast.py / roles.py on purpose, so adding them does not repaint the other 476 people:
make_faces.py adds this file's hash to the cache key of only the people drawn with it (HOLIDAY_IDS).
Importing this module registers the presets in cast.CH and the "elf" role in roles.ROLES.
"""
import math
import kit, cast, roles
from cast import G

def _fur(f, pts, w=5):
    f.shape(pts, f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), w)

def santa_hat(f, cx, cy, hrx, hry):
    # the red cap flopping over to the right, its white pompom by the ear, a fur band over the brow
    cap = [(cx - hrx - 6, cy - 70), (cx - hrx + 4, cy - 130), (cx - 40, cy - 178), (cx + 40, cy - 192), (cx + 120, cy - 176),
           (cx + hrx + 34, cy - 110), (cx + hrx + 36, cy - 20), (cx + hrx + 10, cy - 24), (cx + hrx + 4, cy - 80),
           (cx + 60, cy - 110), (cx + hrx - 4, cy - 70)]
    f.shape(cap, G(f, "#c8282a", "#6e1010", "#ec6058"), 6)
    f.line([(cx - 30, cy - 150), (cx + 60, cy - 166), (cx + hrx + 30, cy - 126)], 2.5, "#7c1512")
    f.shape(f.blob(cx + hrx + 22, cy - 6, 26, 25, 12, 0.14), f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), 5)
    band = [(cx - hrx - 16, cy - 44), (cx - hrx - 12, cy - 92), (cx - 40, cy - 112), (cx + 40, cy - 114), (cx + hrx + 12, cy - 94),
            (cx + hrx + 16, cy - 46), (cx + 40, cy - 62), (cx - 40, cy - 62)]
    _fur(f, band, 6)
    for x in range(int(cx - hrx), int(cx + hrx), 26): f.line([(x, cy - 98), (x + 8, cy - 86), (x + 2, cy - 74)], 2.2, "#c9c6c0")

def elf_hat(col, dark, light, trim, tip_bell="#e0b84a"):
    def h(f, cx, cy, hrx, hry):
        cone = [(cx - hrx - 8, cy - 64), (cx - hrx + 6, cy - 130), (cx - 30, cy - 160), (cx + 50, cy - 160), (cx + hrx + 10, cy - 136),
                (cx + hrx + 40, cy - 100), (cx + hrx + 46, cy - 70), (cx + hrx + 30, cy - 76), (cx + hrx + 8, cy - 64)]
        f.shape(cone, G(f, col, dark, light), 6)
        f.line([(cx - 20, cy - 140), (cx + 50, cy - 146), (cx + hrx + 22, cy - 112)], 2.5, dark)
        f.shape(f.blob(cx + hrx + 40, cy - 60, 15, 15, 10, 0.06), f.grad(tip_bell, "#8a6a1a", "#fff2b0", 0.35, 0.3), 4)
        f.ell(cx + hrx + 40, cy - 54, 3, 3, kit.INK)
        b = [(cx - hrx - 14, cy - 40), (cx - hrx - 12, cy - 84), (cx, cy - 98), (cx + hrx + 12, cy - 84), (cx + hrx + 14, cy - 40), (cx, cy - 56)]
        f.shape(b, G(f, trim, "#5a0c0c" if trim.startswith("#c") else "#0e2a14"), 6)
        for x in range(int(cx - hrx) + 10, int(cx + hrx), 34): f.ell(x, cy - 72, 6, 6, "#f4f2ec")
    return h

def elf_ears(skin):
    s = kit.SK[skin]
    def e(f, cx, cy, hrx, hry):
        for sg in (-1, 1):
            x = cx + sg * (hrx - 10)
            pts = [(x, cy - 10), (x + sg * 30, cy - 30), (x + sg * 64, cy - 78), (x + sg * 40, cy + 6), (x + sg * 22, cy + 40), (x, cy + 40)]
            f.shape(pts, f.grad(s[0], s[1]), 5)
            f.line([(x + sg * 10, cy + 2), (x + sg * 34, cy - 30), (x + sg * 24, cy + 20)], 3)
    return e

def santa_coat(f, cx, cy, hrx, hry):
    # white fur collar round the neck and down the front of the red coat, two gold buttons
    _fur(f, [(cx - 120, 318), (cx - 60, 306), (cx, 312), (cx + 60, 306), (cx + 120, 318), (cx + 110, 346), (cx, 342), (cx - 110, 346)], 5)
    _fur(f, [(cx - 22, 340), (cx + 22, 340), (cx + 26, 404), (cx - 26, 404)], 5)
    for x in (-150, 150): f.ell(cx + x * 0.0 + (x * 0.62), 376, 7, 7, "#e0b84a")

def holly_pin(f, cx, cy, hrx, hry):
    x, y = cx + 92, 356
    for a in (-1, 1): f.shape([(x, y), (x + a * 26, y - 12), (x + a * 40, y + 4), (x + a * 20, y + 10)], G(f, "#2a7a3a", "#0e3a18", "#5ab86a"), 3)
    for dx, dy in ((-6, 2), (6, 2), (0, -6)): f.ell(x + dx, y + dy, 6, 6, "#c8282a")

def elf_collar(col):
    def c(f, cx, cy, hrx, hry):
        pts = []
        for i in range(9):
            x = cx - 112 + i * 28
            pts += [(x, 320), (x + 14, 352)]
        pts.append((cx + 140, 320))
        f.shape([(cx - 126, 318)] + pts + [(cx, 300)], G(f, col, "#5a0c0c" if col.startswith("#c") else "#0e2a14"), 4)
        f.ell(cx, 380, 9, 9, "#e0b84a")
    return c

SANTA = dict(skin="pale", shirt="#c8282a", old=True, fat=True, beard="#f8f6f0", stache="#f8f6f0", brow="#f0ece4", broww=10,
             glasses="#8a6a3a", lid=0.3, nose=30, nosetype="bulb", nosey=40, mouthy=98, hrx=122, hry=130, jaw=-0.04, blush=0.9,
             neck=58, look=-2, browtilt=-5, mouth="smirk", haircol="#f0ece4", back=[santa_coat], front=[santa_hat])
MRS_CLAUS = dict(skin="pale", shirt="#b02a2a", collar=True, old=True, glasses="#8a6a3a", lid=0.26, nose=21, mouthw=21, mouthy=88,
                 hrx=102, hry=124, jaw=0.3, brow="#c8c2cc", broww=5, earring="#e9e6f5", neck=40, blush=0.8, look=3, browtilt=-4, mouth="smirk",
                 lips="#b5606a", female=True, back=[holly_pin], front=[kit.granny_hair])
JINGLES = dict(skin="light", shirt="#2a7a3a", young=True, hrx=96, hry=110, jaw=0.32, nosetype="button", nose=17, eyescale=1.25,
               pupil=6.5, lid=0.04, mouthw=20, neck=36, broww=5, brow="#7a5230", blush=0.9, freckles=True, haircol="#a8482a",
               back=[elf_ears("light"), elf_collar("#c8282a")],
               front=[cast.short_hair("#a8482a", "#6a2814"), elf_hat("#2a8a3a", "#0e3a18", "#6ac87a", "#c8282a")])
# Weather Wally: the local TV weatherman (Groundhog Day), big hair, bright tie, a smile for the camera.
WEATHER_WALLY = dict(skin="light", shirt="#f4f2ec", suit="#2a3a6a", tie="#e8b820", hrx=108, hry=118, jaw=0.05, nose=24,
                     lid=0.12, eyescale=1.05, pupil=5.5, stache="#5a3820", brow="#5a3820", broww=8, browtilt=3, look=2,
                     front=[cast.slick_hair("#7a5230", "#3e2814", "#b0865a")])
# Count Vladimir: a retired horror-film actor who runs the town haunted house and never breaks character. Swept-back
# black hair to a sharp widow's peak, arched brows, a thin mustache, a tall stand-up cape collar (black, red lining)
# and a big gold medallion.
def count_cape(f, cx, cy, hrx, hry):
    for sg in (-1, 1):  # the stand-up collar wings behind the head: red lining inside, black outside
        f.shape([(cx + sg * 70, 330), (cx + sg * (hrx + 70), 250), (cx + sg * (hrx + 96), 120), (cx + sg * (hrx + 52), 150),
                 (cx + sg * (hrx + 10), 270), (cx + sg * 40, 316)], G(f, "#14121a", "#050408", "#3a3644"), 6)
        f.shape([(cx + sg * 74, 322), (cx + sg * (hrx + 56), 246), (cx + sg * (hrx + 78), 150), (cx + sg * (hrx + 50), 172),
                 (cx + sg * (hrx + 14), 272), (cx + sg * 46, 312)], G(f, "#a8141e", "#5a060c", "#e0404a"), 3)

def count_front(f, cx, cy, hrx, hry):
    # the cape over the shoulders (the collar's black front), a white shirt V, the gold medallion on a red ribbon
    for sg in (-1, 1):
        f.shape([(cx + sg * 30, 330), (cx + sg * 150, 352), (cx + sg * 170, 420), (cx + sg * 40, 420)],
                G(f, "#14121a", "#050408", "#3a3644"), 5)
    f.line([(cx - 34, 334), (cx, 384), (cx + 34, 334)], 5, "#a8141e")
    f.shape(f.blob(cx, 392, 17, 17, 12, 0.05), f.grad("#e8c050", "#8a6418", "#fff0b0", 0.35, 0.3), 4)
    f.shape(f.blob(cx, 392, 7, 7, 8, 0.05), "#a8141e", 3)

def count_hair(f, cx, cy, hrx, hry):
    # combed straight back, gleaming, coming down to a sharp widow's peak in the middle of the brow
    pts = [(cx - hrx, cy - 10), (cx - hrx - 6, cy - 96), (cx - 70, cy - 160), (cx, cy - 176), (cx + 70, cy - 160),
           (cx + hrx + 6, cy - 96), (cx + hrx, cy - 10), (cx + hrx - 14, cy - 70), (cx + 46, cy - 104), (cx, cy - 72),
           (cx - 46, cy - 104), (cx - hrx + 14, cy - 70)]
    f.shape(pts, G(f, "#141218", "#050408", "#4a4656"), 5)
    for k in (-2, -1, 0, 1, 2):
        f.line([(cx + k * 22, cy - 90 - abs(k) * 6), (cx + k * 30, cy - 160 + abs(k) * 6)], 2.5, "#5a5666")

COUNT_VLADIMIR = dict(skin="pale", shirt="#f4f2ec", hrx=100, hry=126, jaw=0.22, nose=25, nosetype="long", lid=0.2,
                      eyescale=1.0, pupil=5, brow="#141218", broww=7, browtilt=-9, mouth="smirk",
                      mouthw=20, neck=38, look=-2, old=True, back=[count_cape], front=[count_hair, count_front])
# The Easter Bunny: a cheerful man inside a fluffy bunny suit, face showing through the hood, tall ears, pink nose dab.
def bunny_hood_back(f, cx, cy, hrx, hry):
    for sg, tilt in ((-1, -18), (1, 30)):  # two tall ears, the right one flopping a little
        x = cx + sg * 58
        f.shape([(x - 24, cy - 140), (x - 30 + tilt * 0.2, cy - 200), (x - 12 + tilt * 0.6, cy - 248), (x + 12 + tilt * 0.6, cy - 244),
                 (x + 28 + tilt * 0.3, cy - 196), (x + 24, cy - 140)], f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), 6)
        f.shape([(x - 11, cy - 150), (x - 15 + tilt * 0.2, cy - 198), (x - 4 + tilt * 0.55, cy - 232), (x + 8 + tilt * 0.55, cy - 228),
                 (x + 14 + tilt * 0.3, cy - 194), (x + 11, cy - 150)], G(f, "#f4b0c4", "#c87090", "#ffd8e4"), 3)
    f.shape(f.blob(cx, cy + 10, hrx + 54, hry + 60, 16, 0.08), f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), 6)

def bunny_suit_front(f, cx, cy, hrx, hry):
    # the suit's fluffy chest, a bow tie, and the face opening's furry rim (drawn as tufts round the face)
    f.shape([(cx - 170, 400), (cx - 140, 320), (cx, 300), (cx + 140, 320), (cx + 170, 400)],
            f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), 5)
    f.shape([(cx - 40, 316), (cx - 4, 330), (cx - 40, 344)], G(f, "#7ac0e8", "#2a6a9a", "#c8e8ff"), 3)
    f.shape([(cx + 40, 316), (cx + 4, 330), (cx + 40, 344)], G(f, "#7ac0e8", "#2a6a9a", "#c8e8ff"), 3)
    f.ell(cx, 330, 7, 7, "#2a6a9a")
    f.shape(f.blob(cx + 4, cy + 40, 12, 9, 10, 0.05), "#f08aa8", 3)

EASTER_BUNNY = dict(skin="light", shirt="#fbfaf6", hrx=96, hry=112, jaw=0.25, nose=20, nosetype="button", lid=0.04,
                    eyescale=1.15, pupil=6, brow="#7a5230", broww=6, browtilt=4, blush=1.0, mouth="smile", mouthw=24,
                    neck=40, look=2, back=[bunny_hood_back], front=[bunny_suit_front])

# Mayor Hollis: the town's mayor for 30 years, gray walrus mustache, red-white-blue sash and rosette, a straw boater.
def mayor_sash(f, cx, cy, hrx, hry):
    f.shape([(cx - 150, 326), (cx - 120, 318), (cx + 120, 400), (cx + 80, 400)], G(f, "#f4f2ec", "#c9c6c0", "#ffffff"), 3)
    f.shape([(cx - 146, 330), (cx - 130, 326), (cx + 96, 400), (cx + 86, 400)], "#c8282a", 0)
    f.shape([(cx - 126, 322), (cx - 114, 320), (cx + 116, 400), (cx + 104, 400)], "#2a3a8a", 0)
    for r, col in ((26, "#2a3a8a"), (19, "#f4f2ec"), (12, "#c8282a")):
        f.shape(f.blob(cx - 92, 350, r, r, 12, 0.18), col, 3)

def boater(f, cx, cy, hrx, hry):
    f.shape(f.blob(cx, cy - 84, hrx + 70, 22, 16, 0.02), G(f, "#e8d08a", "#a88a40", "#fff0b8", 0.5, 0.2), 5)
    f.shape([(cx - hrx + 6, cy - 88), (cx - hrx + 10, cy - 150), (cx + hrx - 10, cy - 150), (cx + hrx - 6, cy - 88)],
            G(f, "#e8d08a", "#a88a40", "#fff0b8"), 5)
    f.shape([(cx - hrx + 8, cy - 96), (cx + hrx - 8, cy - 96), (cx + hrx - 8, cy - 116), (cx - hrx + 8, cy - 116)], "#2a3a8a", 3)
    f.line([(cx - hrx + 8, cy - 106), (cx + hrx - 8, cy - 106)], 3, "#c8282a")

MAYOR_HOLLIS = dict(skin="pale", shirt="#f4f2ec", suit="#3a3a46", tie="#c8282a", old=True, fat=True, hrx=114, hry=122,
                    jaw=-0.02, nose=28, nosetype="bulb", lid=0.22, stache="#c8c4bc", brow="#c8c4bc", broww=9, browtilt=-2,
                    blush=0.8, mouth="smile", neck=52, look=-1, haircol="#c8c4bc", back=[mayor_sash], front=[boater])

# Tammy, the marching-band kid (drum major): a tall plumed shako, braid, big grin.
def shako(f, cx, cy, hrx, hry):
    f.shape([(cx - hrx + 4, cy - 60), (cx - hrx + 14, cy - 210), (cx + hrx - 14, cy - 210), (cx + hrx - 4, cy - 60)],
            G(f, "#c8282a", "#6e1010", "#ec6058"), 6)
    f.shape([(cx - hrx + 2, cy - 74), (cx + hrx - 2, cy - 74), (cx + hrx + 4, cy - 40), (cx - hrx - 4, cy - 40)],
            G(f, "#1a1a1a", "#000", "#555", 0.5, 0.2), 5)
    f.line([(cx - hrx + 10, cy - 120), (cx, cy - 92), (cx + hrx - 10, cy - 120)], 4, "#e0b84a")
    f.shape(f.blob(cx, cy - 150, 20, 20, 10, 0.05), G(f, "#e0b84a", "#8a6a1a", "#fff2b0"), 4)
    f.shape([(cx - 8, cy - 206), (cx - 30, cy - 270), (cx - 4, cy - 320), (cx + 22, cy - 280), (cx + 10, cy - 206)],
            f.grad("#fbfaf6", "#c9c6c0", "#ffffff", 0.4, 0.3), 5)

def band_jacket(f, cx, cy, hrx, hry):
    for x in (-60, -30, 0, 30, 60):
        f.line([(cx + x - 14, 350), (cx + x + 14, 350)], 4, "#e0b84a")
    for sg in (-1, 1):
        f.shape([(cx + sg * 130, 330), (cx + sg * 170, 340), (cx + sg * 168, 356), (cx + sg * 128, 346)], "#e0b84a", 3)

BAND_KID = dict(skin="dark", shirt="#c8282a", young=True, female=True, hrx=94, hry=108, jaw=0.34, nose=18, nosetype="button",
                lid=0.04, eyescale=1.2, pupil=6, brow="#2a1a10", broww=5, mouth="smile", mouthw=24, blush=0.7,
                neck=34, look=3, lips="#a8505a", back=[band_jacket], front=[shako])

# Seamus O'Riley: a small, spry old fellow with a red beard, a green hat with a gold buckle, a clay pipe.
def leprechaun_hat(f, cx, cy, hrx, hry):
    f.shape(f.blob(cx, cy - 76, hrx + 46, 18, 14, 0.02), G(f, "#1f7a3a", "#0a3a18", "#4ac06a", 0.5, 0.2), 5)
    f.shape([(cx - hrx + 10, cy - 80), (cx - hrx + 26, cy - 200), (cx + hrx - 26, cy - 200), (cx + hrx - 10, cy - 80)],
            G(f, "#1f7a3a", "#0a3a18", "#4ac06a"), 6)
    f.shape([(cx - hrx + 14, cy - 92), (cx + hrx - 14, cy - 92), (cx + hrx - 16, cy - 118), (cx - hrx + 16, cy - 118)], "#1a1a1a", 3)
    f.shape([(cx - 18, cy - 90), (cx + 18, cy - 90), (cx + 18, cy - 120), (cx - 18, cy - 120)], "#e0b84a", 3)
    f.shape([(cx - 9, cy - 98), (cx + 9, cy - 98), (cx + 9, cy - 112), (cx - 9, cy - 112)], "#1a1a1a", 0)
    f.shape([(cx + hrx - 40, cy - 118), (cx + hrx - 10, cy - 150), (cx + hrx - 30, cy - 160)], "#2a9a4a", 3)  # a shamrock leaf

def clay_pipe(f, cx, cy, hrx, hry):
    f.line([(cx + 30, cy + 92), (cx + 110, cy + 108)], 6, "#e8e0d0")
    f.shape([(cx + 100, cy + 70), (cx + 124, cy + 70), (cx + 122, cy + 112), (cx + 102, cy + 112)], G(f, "#e8e0d0", "#a89a80", "#fff"), 3)

SEAMUS = dict(skin="pale", shirt="#1f7a3a", vest="#2a9a4a", old=True, hrx=98, hry=112, jaw=0.1, nose=24, nosetype="bulb", lid=0.2,
              eyescale=1.1, pupil=5.5, beard="#c85a28", stache="#c85a28", brow="#c85a28", broww=8, browtilt=-4, blush=1.0,
              mouth="smirk", neck=40, look=-3, haircol="#c85a28", front=[leprechaun_hat])

cast.CH.update(santa=SANTA, mrs_claus=MRS_CLAUS, jingles=JINGLES, weather_wally=WEATHER_WALLY,
               count_vladimir=COUNT_VLADIMIR, easter_bunny=EASTER_BUNNY, mayor_hollis=MAYOR_HOLLIS, band_kid=BAND_KID,
               seamus=SEAMUS)

# Other elves: role "elf", several looks picked by seed (people.json elf_2, elf_3...).
@roles.R(["teen", "young", "adult"])
def elf(P, c):
    roles.clear_clothes(P)
    hat = [("#2a8a3a", "#0e3a18", "#6ac87a", "#c8282a"), ("#c8282a", "#6e1010", "#ec6058", "#2a8a3a"),
           ("#1f6b4a", "#0a2a1c", "#5ab88a", "#e0b84a")][c["r"].randrange(3) if c["age"] == "teen" else int(P["neck"]) % 3]
    P["shirt"] = "#b02a2a" if hat[0] == "#c8282a" else "#2a7a3a"
    c["hat"] = [elf_hat(*hat)]
    c["back"] = [b for b in c["back"]] + [elf_ears(P["skin"]), elf_collar(hat[3])]
    P.update(blush=0.85, eyescale=P.get("eyescale", 1) + 0.08)
    for k in ("stubble", "stache", "goatee", "beard"): P.pop(k, None)

HOLIDAY_ROLES = {"elf"}
HOLIDAY_PRESETS = {"santa", "mrs_claus", "jingles", "weather_wally", "count_vladimir", "easter_bunny", "mayor_hollis",
                   "band_kid", "seamus"}

def uses_holiday(entry):
    pt = entry.get("portrait") or {}
    return pt.get("preset") in HOLIDAY_PRESETS or pt.get("role") in HOLIDAY_ROLES
