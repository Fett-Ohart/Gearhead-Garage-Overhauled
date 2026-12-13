"""Holiday characters for the painted kit (Enhanced): Santa, Mrs. Claus and the North Pole elves.

Kept out of kit.py / cast.py / roles.py on purpose, so adding them does not repaint the other 476 people:
make_faces.py adds this file's hash to the cache key of only the people drawn with it (HOLIDAY_IDS).
Importing this module registers the presets in cast.CH and the "elf" role in roles.ROLES.
"""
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
cast.CH.update(santa=SANTA, mrs_claus=MRS_CLAUS, jingles=JINGLES, weather_wally=WEATHER_WALLY)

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
HOLIDAY_PRESETS = {"santa", "mrs_claus", "jingles", "weather_wally"}

def uses_holiday(entry):
    pt = entry.get("portrait") or {}
    return pt.get("preset") in HOLIDAY_PRESETS or pt.get("role") in HOLIDAY_ROLES
