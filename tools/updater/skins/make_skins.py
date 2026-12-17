#!/usr/bin/env python3
"""Draw the updater looks (skins). Each skin = tools/updater/skins/<name>/skin.json + its art, fonts, music, sounds.

  python3 -I tools/updater/skins/make_skins.py [--only NAME]

Art is drawn at 2x the design size (600x360) so it stays sharp on high-DPI screens. Text that changes (versions,
notes, status, button labels) is drawn by the updater from skin.json, so only the fixed art lives in the PNGs.
Inputs: the crest/header logo (tools/updater/skins/art/), the 1999 launcher box art (from the original Gearhead.exe),
fonts from tools/skins/fonts and tools/updater/fonts (SIL OFL).
"""
import json, math, os, shutil, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
ART = os.path.join(HERE, "art")
FONTS = [os.path.join(ROOT, "tools", "skins", "fonts"), os.path.join(os.path.dirname(HERE), "fonts")]
UPD = os.path.dirname(HERE)
W, H, K = 600, 360, 2
RNG = np.random.default_rng(7)


def fontfile(name):
    for d in FONTS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return p
    raise SystemExit("missing font " + name)


def pil_font(name, px):
    return ImageFont.truetype(fontfile(name), int(px * K))


def canvas(color=(0, 0, 0, 255)):
    return Image.new("RGBA", (W * K, H * K), color)


def R(x, y, w, h):
    return [x * K, y * K, (x + w) * K - 1, (y + h) * K - 1]


def noise(w, h, amt, blur=0):
    n = RNG.normal(0, amt, (h * K, w * K))
    im = Image.fromarray(np.clip(128 + n, 0, 255).astype(np.uint8), "L")
    return im.filter(ImageFilter.GaussianBlur(blur)) if blur else im


def steel(w, h, base=(92, 94, 98), streak=18, scratches=60, dark=0):
    a = np.zeros((h * K, w * K, 3))
    a[:] = base
    # brushed: per-row noise stretched horizontally
    rows = RNG.normal(0, streak * 0.35, (h * K, 1))
    fine = np.array(Image.fromarray(np.clip(128 + RNG.normal(0, 40, (h * K, w * K // 24 + 1)), 0, 255).astype(np.uint8))
                    .resize((w * K, h * K), Image.BILINEAR)).astype(float) - 128
    a += (rows + fine * streak / 60)[:, :, None]
    grad = np.linspace(14, -14 - dark, h * K)[:, None, None]
    a += grad
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(im, "RGBA")
    for _ in range(scratches):
        x, y = RNG.uniform(0, w * K), RNG.uniform(0, h * K)
        ang = RNG.uniform(-0.5, 0.5) + (math.pi if RNG.random() < .5 else 0)
        ln = RNG.uniform(20, 90) * K
        c = (255, 255, 255, int(RNG.uniform(18, 45))) if RNG.random() < .6 else (0, 0, 0, int(RNG.uniform(20, 50)))
        d.line([x, y, x + math.cos(ang) * ln, y + math.sin(ang) * ln], fill=c, width=1)
    return im


def bevel(d, box, light, dark, t=2):
    x0, y0, x1, y1 = box
    for i in range(t):
        d.line([x0 + i, y0 + i, x1 - i, y0 + i], fill=light)
        d.line([x0 + i, y0 + i, x0 + i, y1 - i], fill=light)
        d.line([x0 + i, y1 - i, x1 - i, y1 - i], fill=dark)
        d.line([x1 - i, y0 + i, x1 - i, y1 - i], fill=dark)


def screw(d, cx, cy, r=4):
    r *= K
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(170, 172, 176, 255), outline=(40, 40, 40, 255))
    d.line([cx - r * .6, cy - r * .3, cx + r * .6, cy + r * .3], fill=(60, 60, 60, 255), width=K)


def plate(w, h, top, bottom, screws=True, edge=(30, 30, 30, 255), shine=True):
    im = Image.new("RGBA", (w * K, h * K))
    a = np.zeros((h * K, w * K, 4))
    t = np.linspace(0, 1, h * K)[:, None]
    for c in range(3):
        a[:, :, c] = top[c] * (1 - t) + bottom[c] * t
    a[:, :, 3] = 255
    a[:, :, :3] += RNG.normal(0, 3, (h * K, w * K, 1))
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGBA")
    d = ImageDraw.Draw(im, "RGBA")
    bevel(d, [0, 0, w * K - 1, h * K - 1], (255, 255, 255, 110), (0, 0, 0, 120), 2)
    d.rectangle([0, 0, w * K - 1, h * K - 1], outline=edge, width=K)
    if screws and h >= 18:
        for cx, cy in ((7, 6), (w - 7, 6), (7, h - 6), (w - 7, h - 6)):
            if w > 40:
                screw(d, cx * K, cy * K, 2.2)
    return im


def round_plate(w, h, top, bottom, rad=6):
    im = plate(w, h, top, bottom, screws=False)
    m = Image.new("L", im.size, 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, im.width - 1, im.height - 1], rad * K, fill=255)
    im.putalpha(m)
    return im


def paper(w, h, base=(240, 233, 214), rule=None, rule_gap=16, margin=None):
    a = np.zeros((h * K, w * K, 3))
    a[:] = base
    a += (np.array(noise(w, h, 7, 0.6)).astype(float)[:, :, None] - 128)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(im, "RGBA")
    if rule:
        for y in range(rule_gap * 2, h * K, rule_gap * K):
            d.line([0, y, w * K, y], fill=rule, width=1)
    if margin:
        d.line([margin * K, 0, margin * K, h * K], fill=(210, 90, 90, 140), width=K)
    return im


def shadow(base, im, x, y, off=3, blur=4, alpha=120):
    sh = Image.new("RGBA", (im.width + blur * 6, im.height + blur * 6), (0, 0, 0, 0))
    m = im.split()[3].point(lambda v: v * alpha // 255)
    sh.paste((0, 0, 0, 255), (blur * 3, blur * 3), m)
    sh = sh.filter(ImageFilter.GaussianBlur(blur))
    base.alpha_composite(sh, (int(x + off * K - blur * 3), int(y + off * K - blur * 3)))
    base.alpha_composite(im, (int(x), int(y)))


def paste(base, im, x, y, shadow_on=False):
    if shadow_on:
        shadow(base, im, x * K, y * K)
    else:
        base.alpha_composite(im, (int(x * K), int(y * K)))


def logo(name, w):
    im = Image.open(os.path.join(ART, name)).convert("RGBA")
    h = round(im.height * w / im.width)
    return im.resize((int(w * K), int(h * K)), Image.LANCZOS)


def hazard(w, h, c1=(232, 178, 40), c2=(25, 25, 25), step=12):
    im = Image.new("RGBA", (w * K, h * K), c1 + (255,))
    d = ImageDraw.Draw(im)
    for x in range(-h * K, w * K, step * K):
        d.polygon([(x, h * K), (x + step * K / 2, h * K), (x + step * K / 2 + h * K, 0), (x + h * K, 0)], fill=c2 + (255,))
    return im


def save_skin(name, bg, skin, extra=None, fonts=(), music=None, sfx=("gamego.wav", "victory2.wav")):
    d = os.path.join(HERE, name)
    if os.path.isdir(d):
        shutil.rmtree(d)
    os.makedirs(d)
    bg.save(os.path.join(d, "bg.png"), optimize=True)
    for fn, im in (extra or {}).items():
        im.save(os.path.join(d, fn), optimize=True)
    # fonts, music and sounds are not copied: make_patch.py finds them in tools/skins/fonts, tools/updater/fonts,
    # tools/updater/music and tools/updater/sfx
    for f in fonts:
        fontfile(f)
    if music:
        skin["music"] = {"file": music, "volume": 0.25}  # Fett: quieter (was 0.55)
    skin["sfx"] = {"start": sfx[0], "done": sfx[1], "volume": 0.5}
    icon = logo("crest.png", 128 / K)
    sq = Image.new("RGBA", (icon.width, icon.width), (0, 0, 0, 0))
    sq.alpha_composite(icon, (0, (icon.width - icon.height) // 2))
    sq.resize((128, 128), Image.LANCZOS).save(os.path.join(d, "icon.png"))
    skin.setdefault("size", [W, H])
    skin.setdefault("play_linux", "Play.sh")
    skin.setdefault("play_windows", "gearhead.exe")
    skin.setdefault("min_seconds", 2.5)
    images = skin.setdefault("images", [])
    images.insert(0, {"file": "bg.png", "rect": [0, 0, W, H]})
    json.dump(skin, open(os.path.join(d, "skin.json"), "w"), indent=1)
    print("skin", name)


# ------------------------------------------------------------------------------------------------ A: 1999 launcher
def win98_button(label=None):
    return {"fill": "#c0c0c0", "bevel": True, "light": "#ffffff", "dark": "#808080", "light2": "#dfdfdf", "dark2": "#404040",
            "border": "#000000", "color": "#000000", "color_disabled": "#808080", "font": "button"}


def skin_classic(name, left_art, music, title_color="#000000"):
    bg = canvas((192, 192, 192, 255))
    d = ImageDraw.Draw(bg, "RGBA")
    # left picture in a sunken frame
    bevel(d, R(10, 10, 251, 300), (128, 128, 128, 255), (255, 255, 255, 255), K)
    paste(bg, left_art.resize((247 * K, 296 * K), Image.LANCZOS), 12, 12)
    # etched divider above the buttons
    d.line([10 * K, 320 * K, 590 * K, 320 * K], fill=(128, 128, 128, 255), width=K)
    d.line([10 * K, 321 * K, 590 * K, 321 * K], fill=(255, 255, 255, 255), width=K)
    b = win98_button()
    skin = {
        "bg_color": "#c0c0c0",
        "fonts": {"title": {"file": "LiberationSans-Bold.ttf", "px": 17}, "body": {"file": "LiberationSans-Regular.ttf", "px": 12},
                  "head": {"file": "LiberationSans-Bold.ttf", "px": 12}, "button": {"file": "LiberationSans-Regular.ttf", "px": 12},
                  "small": {"file": "LiberationSans-Regular.ttf", "px": 11}},
        "texts": [{"text": "{game}", "font": "title", "color": title_color, "rect": [272, 12, 318, 22]},
                  {"text": "Update {to}  ({date})", "font": "body", "color": "#000000", "rect": [272, 34, 318, 16]},
                  {"text": "What's new:", "font": "head", "color": "#000000", "rect": [272, 56, 318, 16]}],
        "notes": {"rect": [272, 74, 318, 168], "bg": "#ffffff", "bevel": True, "light": "#ffffff", "dark": "#808080",
                  "border": "#404040", "color": "#000000", "head_color": "#000080", "font": "body", "head_font": "head",
                  "track": "#dfdfdf", "thumb": "#c0c0c0", "scrollbar": 12, "pad": 6},
        "progress": {"rect": [272, 252, 318, 20], "style": "blocks", "fill": "#000080", "back": "#c0c0c0", "bevel": True,
                     "light": "#ffffff", "dark": "#808080", "block": 8, "gap": 2, "pad": 3},
        "status": {"rect": [272, 276, 318, 36], "font": "small", "color": "#000000", "align": "left"},
        "buttons": {"main": dict(b, rect=[318, 330, 86, 23]), "music": dict(b, rect=[410, 330, 86, 23]),
                    "quit": dict(b, rect=[502, 330, 86, 23])},
    }
    save_skin(name, bg, skin, fonts=["LiberationSans-Bold.ttf", "LiberationSans-Regular.ttf"], music=music)


def classic_overhauled_art():
    im = steel(247, 296, base=(70, 72, 78), dark=20)
    paste(im, logo("crest.png", 230), 8, 58, shadow_on=True)
    d = ImageDraw.Draw(im)
    f = pil_font("RussoOne-Regular.ttf", 22)
    for i, t in enumerate(("GEARHEAD", "GARAGE")):
        tw = d.textlength(t, font=f)
        d.text(((247 * K - tw) / 2 + 2 * K, (14 + i * 22) * K + 2 * K), t, font=f, fill=(0, 0, 0))
        d.text(((247 * K - tw) / 2, (14 + i * 22) * K), t, font=f, fill=(236, 186, 48))
    f2 = pil_font("BlackOpsOne-Regular.ttf", 15)
    t = "UPDATE"
    tw = d.textlength(t, font=f2)
    d.text(((247 * K - tw) / 2, 230 * K), t, font=f2, fill=(230, 230, 230))
    return im


# ------------------------------------------------------------------------------------------------ C: sign-in paper
def skin_paper():
    bg = canvas()
    bg.alpha_composite(paper(W, H, base=(236, 232, 220)))
    d = ImageDraw.Draw(bg, "RGBA")
    paste(bg, logo("header.png", 360), 0, 0)  # steel banner, like the sign-in screen
    d.rectangle(R(0, 30, 362, 2), fill=(226, 172, 40, 255))
    # form frame with a header strip like COMMANDS / MECHANIC
    box = R(10, 66, 400, 240)
    d.rectangle(box, outline=(120, 120, 120, 255), width=K)
    d.rectangle(R(10, 66, 400, 18), fill=(208, 206, 198, 255), outline=(120, 120, 120, 255), width=K)
    d.rectangle(R(420, 66, 170, 240), outline=(120, 120, 120, 255), width=K)
    d.rectangle(R(420, 66, 170, 18), fill=(208, 206, 198, 255), outline=(120, 120, 120, 255), width=K)
    plate_btn = {"fill": "#f4f2ea", "fill_hover": "#ffffff", "border": "#5a5a5a", "border_w": 1.5, "color": "#6a6a6a",
                 "color_hover": "#202020", "font": "button"}
    skin = {
        "bg_color": "#ece8dc",
        "fonts": {"title": {"file": "LiberationSans-Bold.ttf", "px": 18}, "body": {"file": "LiberationSans-Regular.ttf", "px": 13},
                  "head": {"file": "LiberationSans-Bold.ttf", "px": 13}, "button": {"file": "VT323-Regular.ttf", "px": 21},
                  "small": {"file": "LiberationSans-Regular.ttf", "px": 11}, "label": {"file": "LiberationSans-Bold.ttf", "px": 10.5}},
        "texts": [{"text": "UPDATE:", "font": "title", "color": "#5a5a5a", "rect": [12, 40, 90, 22]},
                  {"text": "{from}  \u2192  {to}   Choose UPDATE to bring your shop up to date.", "font": "body", "color": "#5a5a5a", "rect": [100, 41, 490, 22]},
                  {"text": "WHAT'S NEW", "font": "label", "color": "#555555", "rect": [10, 66, 400, 18], "align": "center"},
                  {"text": "COMMANDS", "font": "label", "color": "#555555", "rect": [420, 66, 170, 18], "align": "center"},
                  {"text": "\u00a9 1999 Ratloop, Inc. Update by the Overhauled crew.", "font": "small", "color": "#777777", "rect": [10, 338, 400, 16]}],
        "notes": {"rect": [11, 85, 398, 220], "color": "#333333", "head_color": "#8a2a1a", "font": "body", "head_font": "head",
                  "track": "#e2ded2", "thumb": "#a8a49a", "scrollbar": 8, "pad": 8},
        "progress": {"rect": [430, 236, 150, 22], "style": "blocks", "fill": "#6a6a6a", "back": "#f4f2ea", "border": "#5a5a5a",
                     "block": 8, "gap": 3, "pad": 4},
        "status": {"rect": [430, 262, 150, 40], "font": "small", "color": "#555555", "align": "left"},
        "buttons": {"main": dict(plate_btn, rect=[440, 96, 130, 30]), "music": dict(plate_btn, rect=[440, 136, 130, 30]),
                    "quit": dict(plate_btn, rect=[440, 176, 130, 30])},
    }
    skin["status"]["ready"] = "Your shop: {have}. Ready."
    skin["status"]["working"] = "Working... "
    save_skin("paper", bg, skin, fonts=["LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf", "VT323-Regular.ttf"], music="o1_signin_loop.ogg")


# ------------------------------------------------------------------------------------------------ D: Workbench (New Design)
def skin_workbench():
    bg = steel(W, H, base=(58, 60, 64), scratches=140, dark=10)
    d = ImageDraw.Draw(bg, "RGBA")
    # top plate with the logo
    top = plate(580, 54, (110, 112, 118), (78, 80, 86))
    paste(bg, top, 10, 8, shadow_on=True)
    paste(bg, logo("header.png", 420), 90, 22)
    # left: work order card (paper) on a clip
    card = paper(330, 270, base=(243, 236, 216))
    cd = ImageDraw.Draw(card)
    cd.rectangle([0, 0, card.width, 24 * K], fill=(178, 38, 34, 255))
    cd.rectangle([0, 0, card.width - 1, card.height - 1], outline=(120, 100, 70, 255), width=K)
    paste(bg, card, 14, 76, shadow_on=True)
    clip = round_plate(70, 12, (190, 192, 196), (120, 122, 126), rad=3)
    paste(bg, clip, 144, 70, shadow_on=True)
    # right: red panel like the sign-in clock panel
    red = plate(234, 270, (190, 40, 36), (150, 26, 24), edge=(60, 10, 10, 255))
    paste(bg, red, 356, 76, shadow_on=True)
    dd = ImageDraw.Draw(bg, "RGBA")
    dd.rectangle(R(370, 126, 206, 52), fill=(18, 18, 18, 255))           # version slot
    dd.rectangle(R(370, 196, 206, 26), fill=(12, 12, 12, 255))           # progress slot
    prim = round_plate(206, 34, (246, 200, 70), (214, 156, 30), rad=3)
    prim_h = round_plate(206, 34, (255, 214, 96), (230, 172, 44), rad=3)
    prim_d = round_plate(206, 34, (214, 156, 30), (190, 136, 24), rad=3)
    sec = round_plate(100, 26, (176, 178, 182), (130, 132, 138), rad=3)
    sec_h = round_plate(100, 26, (198, 200, 204), (150, 152, 158), rad=3)
    sec_d = round_plate(100, 26, (130, 132, 138), (110, 112, 118), rad=3)
    extra = {"main.png": prim, "main_h.png": prim_h, "main_d.png": prim_d, "sec.png": sec, "sec_h.png": sec_h, "sec_d.png": sec_d,
             "stripes.png": hazard(204, 22)}
    btn = lambda img, r, color, font: {"rect": r, "image": img + ".png", "image_hover": img + "_h.png", "image_down": img + "_d.png",
                                       "color": color, "font": font, "color_disabled": "#6a5a30"}
    skin = {
        "bg_color": "#3a3c40",
        "fonts": {"title": {"file": "RussoOne-Regular.ttf", "px": 13}, "big": {"file": "BlackOpsOne-Regular.ttf", "px": 30},
                  "body": {"file": "SpecialElite-Regular.ttf", "px": 12.5}, "head": {"file": "RussoOne-Regular.ttf", "px": 13},
                  "button": {"file": "RussoOne-Regular.ttf", "px": 14}, "small": {"file": "Oswald.ttf", "px": 12}},
        "texts": [{"text": "WORK ORDER  \u2022  WHAT'S NEW IN {to}", "font": "title", "color": "#ffffff", "rect": [24, 78, 310, 22]},
                  {"text": "YOUR SHOP", "font": "small", "color": "#f3c94a", "rect": [372, 104, 100, 18]},
                  {"text": "{have}  \u2192  {to}", "font": "big", "color": "#f3c94a", "rect": [370, 126, 206, 52], "align": "center", "shadow": "#000000"}],
        "notes": {"rect": [16, 102, 326, 242], "color": "#2a2a2a", "head_color": "#a8241f", "font": "body", "head_font": "head",
                  "track": "#00000018", "thumb": "#a8241fa0", "scrollbar": 7, "pad": 9, "bullet": "\u2022"},
        "progress": {"rect": [370, 196, 206, 26], "style": "bar", "back": "#0c0c0c", "image": "stripes.png", "pad": 2,
                     "label": {"text": "{pct}%", "font": "small", "color": "#ffffff", "shadow": "#000000", "align": "center", "rect": [370, 196, 206, 26]}},
        "status": {"rect": [370, 224, 206, 34], "font": "small", "color": "#ffe9c0", "align": "left"},
        "buttons": {"main": btn("main", [370, 262, 206, 34], "#2a1d00", "button"),
                    "music": btn("sec", [370, 304, 100, 26], "#202020", "small"),
                    "quit": btn("sec", [476, 304, 100, 26], "#202020", "small")},
    }
    skin["status"]["ready"] = "Ready to install {to}. Takes a few seconds."
    skin["status"]["working"] = "Working on "
    save_skin("workbench", bg, skin, extra, fonts=["RussoOne-Regular.ttf", "BlackOpsOne-Regular.ttf", "SpecialElite-Regular.ttf", "Oswald.ttf"],
              music="t1_tracker_garage.ogg")


# ------------------------------------------------------------------------------------------------ E: Tach / dashboard
def gauge_art(size=200):
    s = size * K
    im = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for i in range(12):  # chrome ring
        v = int(230 - i * 12)
        d.ellipse([i * K * .6, i * K * .6, s - i * K * .6, s - i * K * .6], fill=(v, v, v + 4, 255))
    d.ellipse([10 * K, 10 * K, s - 10 * K, s - 10 * K], fill=(16, 16, 18, 255))
    # redline arc (last 20% of 270 deg)
    d.arc([22 * K, 22 * K, s - 22 * K, s - 22 * K], start=-45 - 54, end=-45 + 0, fill=(200, 30, 30, 255), width=6 * K)
    f = pil_font("Orbitron.ttf", 11)
    cx = cy = s / 2
    for k in range(0, 11, 2):
        a = math.radians(225 - 27 * k)
        r = s * 0.28
        t = str(k * 10)
        tw = d.textlength(t, font=f)
        d.text((cx + math.cos(a) * r - tw / 2, cy - math.sin(a) * r - 7 * K), t, font=f, fill=(220, 220, 220))
    f2 = pil_font("Orbitron.ttf", 8)
    t = "% INSTALLED"
    d.text((cx - d.textlength(t, font=f2) / 2, cy + 48 * K), t, font=f2, fill=(160, 160, 160))
    return im


def skin_tach():
    a = np.zeros((H * K, W * K, 3))
    a[:] = (22, 22, 24)
    # carbon weave
    yy, xx = np.mgrid[0:H * K, 0:W * K]
    weave = ((xx // (4 * K) + yy // (4 * K)) % 2) * 10 + ((xx + yy) % (4 * K) < K) * 4
    a += weave[:, :, None]
    bg = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(bg, "RGBA")
    paste(bg, logo("header.png", 330), 14, 12)
    ticket = paper(300, 280, base=(246, 244, 236))
    td = ImageDraw.Draw(ticket)
    for x in range(0, ticket.width, 10 * K):  # torn top edge
        td.polygon([(x, 0), (x + 5 * K, 4 * K), (x + 10 * K, 0)], fill=(22, 22, 24, 255))
    paste(bg, ticket, 14, 64, shadow_on=True)
    paste(bg, gauge_art(200), 352, 22, shadow_on=True)
    # round START button
    def start_btn(c1, c2):
        s = 74 * K
        im = Image.new("RGBA", (s, s), (0, 0, 0, 0))
        dd = ImageDraw.Draw(im)
        dd.ellipse([0, 0, s - 1, s - 1], fill=(200, 200, 204, 255))
        dd.ellipse([4 * K, 4 * K, s - 4 * K, s - 4 * K], fill=(30, 30, 30, 255))
        dd.ellipse([8 * K, 8 * K, s - 8 * K, s - 8 * K], fill=c1)
        dd.ellipse([12 * K, 10 * K, s - 14 * K, s / 2], fill=c2)
        return im
    extra = {"start.png": start_btn((190, 24, 24, 255), (226, 70, 60, 255)), "start_h.png": start_btn((220, 36, 30, 255), (250, 100, 90, 255)),
             "start_d.png": start_btn((150, 18, 18, 255), (180, 40, 36, 255)),
             "pill.png": round_plate(84, 24, (70, 72, 78), (40, 42, 46), rad=12), "pill_h.png": round_plate(84, 24, (96, 98, 104), (60, 62, 68), rad=12)}
    pill = lambda r: {"rect": r, "image": "pill.png", "image_hover": "pill_h.png", "color": "#d8d8d8", "font": "small"}
    skin = {
        "bg_color": "#161618",
        "fonts": {"title": {"file": "Orbitron.ttf", "px": 12}, "body": {"file": "LiberationSans-Regular.ttf", "px": 13}, "head": {"file": "Oswald.ttf", "px": 15},
                  "button": {"file": "Orbitron.ttf", "px": 10.5}, "small": {"file": "Oswald.ttf", "px": 12}, "gauge": {"file": "Orbitron.ttf", "px": 16}},
        "texts": [{"text": "SERVICE TICKET  \u2022  {have} \u2192 {to}", "font": "title", "color": "#303030", "rect": [24, 76, 280, 20]}],
        "notes": {"rect": [16, 98, 296, 244], "color": "#2a2a2a", "head_color": "#b01e1e", "font": "body", "head_font": "head",
                  "track": "#00000010", "thumb": "#00000060", "scrollbar": 6, "pad": 8},
        "progress": {"rect": [352, 22, 200, 200], "style": "gauge", "cy": 0.5, "radius": 0.40, "tick": "#ffffff", "needle": "#ff3a2a",
                     "hub": "#c8c8c8", "label": {"text": "{pct}", "font": "gauge", "color": "#ffffff", "align": "center", "rect": [412, 160, 80, 22]}},
        "status": {"rect": [330, 228, 250, 34], "font": "small", "color": "#e0e0e0", "align": "center"},
        "buttons": {"main": {"rect": [415, 268, 74, 74], "image": "start.png", "image_hover": "start_h.png", "image_down": "start_d.png",
                             "color": "#ffffff", "font": "button", "color_disabled": "#ffb0b0", "label_update": "START", "label_working": "...",
                             "label_play": "DRIVE", "label_done": "DONE", "label_find": "FIND", "label_undo": "UNDO", "label_undo_sure": "SURE?", "label_retry": "RETRY"},
                    "music": dict(pill([330, 300, 78, 24]), label_on="RADIO ON", label_off="RADIO OFF"), "quit": pill([500, 300, 78, 24])},
    }
    skin["status"]["ready"] = "Turn the key: {have} \u2192 {to}"
    skin["status"]["working"] = "Revving up... "
    save_skin("tach", bg, skin, extra, fonts=["Orbitron.ttf", "LiberationSans-Regular.ttf", "Oswald.ttf"], music="t4_surf_twang.ogg")


# ------------------------------------------------------------------------------------------------ F: Garage door
def skin_door():
    a = np.zeros((H * K, W * K, 3))
    a[:] = (122, 58, 44)  # brick
    im = Image.fromarray(a.astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(im, "RGBA")
    bh, bw = 9 * K, 22 * K
    for row, y in enumerate(range(0, H * K, bh)):
        off = (row % 2) * bw // 2
        for x in range(-bw, W * K, bw):
            v = int(RNG.normal(0, 12))
            d.rectangle([x + off + K, y + K, x + off + bw - K, y + bh - K], fill=(132 + v, 62 + v // 2, 46 + v // 3, 255))
    d.rectangle(R(0, 330, W, 30), fill=(80, 80, 82, 255))  # sidewalk
    d.rectangle(R(0, 328, W, 3), fill=(150, 150, 150, 255))
    # sign board above the door
    sign = plate(300, 38, (20, 34, 70), (14, 24, 52), edge=(230, 180, 40, 255))
    paste(im, sign, 270, 10, shadow_on=True)
    # door opening frame
    d.rectangle(R(262, 56, 316, 272), fill=(40, 40, 42, 255))
    d.rectangle(R(266, 60, 308, 268), fill=(14, 14, 16, 255))
    # behind the door: the lit workshop with the crest
    behind = Image.new("RGBA", (304 * K, 264 * K), (36, 32, 28, 255))
    bd = ImageDraw.Draw(behind, "RGBA")
    for i in range(40):
        bd.ellipse([152 * K - i * 9 * K, -40 * K - i * 4 * K, 152 * K + i * 9 * K, 100 * K + i * 6 * K], outline=None, fill=(255, 220, 150, 5))
    bd.rectangle([0, 200 * K, 304 * K, 264 * K], fill=(70, 66, 60, 255))
    paste(behind, logo("crest.png", 250), 27, 40)
    door = Image.new("RGBA", (304 * K, 264 * K), (190, 192, 196, 255))
    dd = ImageDraw.Draw(door)
    for y in range(0, 264 * K, 16 * K):
        dd.rectangle([0, y, 304 * K, y + 14 * K], fill=(206, 208, 212, 255))
        dd.line([0, y + 14 * K, 304 * K, y + 14 * K], fill=(120, 122, 126, 255), width=K)
        dd.line([0, y + 15 * K, 304 * K, y + 15 * K], fill=(150, 152, 156, 255), width=K)
    dd.rectangle([140 * K, 246 * K, 164 * K, 252 * K], fill=(80, 80, 80, 255))  # handle
    # clipboard on the wall
    board = round_plate(236, 300, (150, 110, 60), (120, 86, 44), rad=8)
    sheet = paper(214, 262, base=(246, 242, 226))
    board.alpha_composite(sheet, (11 * K, 30 * K))
    bdd = ImageDraw.Draw(board)
    bdd.rounded_rectangle([78 * K, 4 * K, 158 * K, 34 * K], 5 * K, fill=(176, 178, 182, 255), outline=(60, 60, 60, 255), width=K)
    paste(im, board, 12, 16, shadow_on=True)
    # neon OPEN sign + lamp
    d2 = ImageDraw.Draw(im, "RGBA")
    extra = {"door.png": door, "behind.png": behind,
             "btn.png": plate(96, 26, (40, 40, 42), (24, 24, 26), screws=False, edge=(230, 180, 40, 255)),
             "btn_h.png": plate(96, 26, (70, 70, 72), (40, 40, 42), screws=False, edge=(255, 210, 80, 255))}
    b = lambda r: {"rect": r, "image": "btn.png", "image_hover": "btn_h.png", "color": "#f3c94a", "font": "button"}
    skin = {
        "bg_color": "#7a3a2c",
        "fonts": {"sign": {"file": "BlackOpsOne-Regular.ttf", "px": 18}, "body": {"file": "ArchitectsDaughter-Regular.ttf", "px": 12.5},
                  "head": {"file": "PermanentMarker-Regular.ttf", "px": 14}, "button": {"file": "RussoOne-Regular.ttf", "px": 12},
                  "small": {"file": "Oswald.ttf", "px": 11.5}},
        "texts": [{"text": "NOW INSTALLING: {to}", "font": "sign", "color": "#f3c94a", "rect": [270, 10, 300, 38], "align": "center", "shadow": "#000000"},
                  {"text": "Fixed & added in {to}", "font": "head", "color": "#a8241f", "rect": [30, 48, 200, 18]}],
        "notes": {"rect": [24, 68, 210, 232], "color": "#26304a", "head_color": "#a8241f", "font": "body", "head_font": "head",
                  "track": "#00000010", "thumb": "#26304a80", "scrollbar": 6, "pad": 6},
        "progress": {"rect": [266, 60, 308, 268], "style": "door", "door": "door.png", "behind": "behind.png", "pad": 2,
                     "back": "#0e0e10"},
        "status": {"rect": [12, 331, 250, 26], "font": "small", "color": "#ffffff", "align": "left"},
        "buttons": {"main": b([270, 332, 96, 24]), "music": b([372, 332, 96, 24]), "quit": b([474, 332, 96, 24])},
    }
    skin["status"]["ready"] = "Shop's on {have}. Open the door for {to}?"
    skin["status"]["working"] = "Rolling up... "
    skin["buttons"]["main"]["label_update"] = "OPEN UP"
    save_skin("door", im, skin, extra, fonts=["BlackOpsOne-Regular.ttf", "ArchitectsDaughter-Regular.ttf", "PermanentMarker-Regular.ttf",
                                              "RussoOne-Regular.ttf", "Oswald.ttf"], music="t5_blues_shuffle.ogg")


# ------------------------------------------------------------------------------------------------ G: Shop PC terminal
def skin_terminal():
    bg = canvas((14, 12, 10, 255))
    d = ImageDraw.Draw(bg, "RGBA")
    # beige monitor bezel
    bez = round_plate(600, 360, (214, 204, 180), (176, 166, 140), rad=18)
    bg.alpha_composite(bez)
    scr = Image.new("RGBA", (560 * K, 316 * K), (8, 22, 10, 255))
    sd = ImageDraw.Draw(scr, "RGBA")
    for y in range(0, scr.height, 3 * K // 2):  # scanlines
        sd.line([0, y, scr.width, y], fill=(0, 0, 0, 60))
    glow = Image.new("L", scr.size, 0)
    ImageDraw.Draw(glow).ellipse([-80 * K, -60 * K, 640 * K, 380 * K], fill=40)
    glow = glow.filter(ImageFilter.GaussianBlur(60 * K))
    scr = Image.composite(Image.new("RGBA", scr.size, (40, 120, 50, 255)), scr, glow)
    m = Image.new("L", scr.size, 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, scr.width - 1, scr.height - 1], 14 * K, fill=255)
    scr.putalpha(m)
    bg.alpha_composite(scr, (20 * K, 14 * K))
    f = pil_font("RussoOne-Regular.ttf", 7)
    d.text((24 * K, 340 * K), "MEKADA  SHOP-PC 486", font=f, fill=(110, 100, 80))
    d.ellipse(R(570, 341, 8, 8), fill=(60, 220, 80, 255))
    g = "#7dff8a"
    term = {"color": g, "color_hover": "#e8ffe8", "font": "button", "color_disabled": "#2f7a3a"}
    skin = {
        "bg_color": "#0e0c0a",
        "fonts": {"title": {"file": "VT323-Regular.ttf", "px": 22}, "body": {"file": "VT323-Regular.ttf", "px": 17},
                  "head": {"file": "VT323-Regular.ttf", "px": 19}, "button": {"file": "VT323-Regular.ttf", "px": 20},
                  "small": {"file": "VT323-Regular.ttf", "px": 17}},
        "texts": [{"text": "C:\\GHG> UPDATE.EXE /TO {to}", "font": "title", "color": g, "rect": [34, 22, 520, 22]},
                  {"text": "{game}  -  installed: {have}", "font": "small", "color": "#4fcf5f", "rect": [34, 44, 520, 18]}],
        "notes": {"rect": [30, 66, 540, 186], "color": g, "head_color": "#d8ffd8", "font": "body", "head_font": "head", "bullet": ">",
                  "track": "#103010", "thumb": "#3a9a48", "scrollbar": 6, "pad": 6, "border": "#2f7a3a"},
        "progress": {"rect": [30, 258, 540, 18], "style": "blocks", "fill": g, "back": "#061206", "border": "#2f7a3a", "block": 7, "gap": 2,
                     "pad": 3},
        "status": {"rect": [34, 278, 536, 20], "font": "small", "color": "#4fcf5f", "align": "left"},
        "buttons": {"main": dict(term, rect=[34, 302, 150, 22]), "music": dict(term, rect=[220, 302, 150, 22]),
                    "quit": dict(term, rect=[406, 302, 150, 22])},
    }
    for k, v in (("label_update", "[ UPDATE ]"), ("label_working", "[ WAIT... ]"), ("label_play", "[ RUN GAME ]"), ("label_done", "[ DONE ]"),
                 ("label_find", "[ FIND GAME ]"), ("label_undo", "[ UNDO ]"), ("label_undo_sure", "[ SURE? Y ]"), ("label_retry", "[ RETRY ]")):
        skin["buttons"]["main"][k] = v
    skin["buttons"]["music"].update(label_on="[ MUSIC: ON ]", label_off="[ MUSIC: OFF ]")
    skin["buttons"]["quit"].update(label="[ QUIT ]", label_close="[ EXIT ]")
    skin["status"]["ready"] = "READY. PRESS ENTER OR CLICK [ UPDATE ]_"
    skin["status"]["working"] = "COPYING "
    save_skin("terminal", bg, skin, fonts=["VT323-Regular.ttf", "RussoOne-Regular.ttf"], music="t2_chip_jingle.ogg")


ALL = {
    "classic": lambda: skin_classic("classic", Image.open(os.path.join(ART, "boxart_1999.png")).convert("RGBA"), "o1_signin_loop.ogg"),
    "classic_crest": lambda: skin_classic("classic_crest", classic_overhauled_art(), "t2_chip_jingle.ogg"),
    "paper": skin_paper,
    "workbench": skin_workbench,
    "tach": skin_tach,
    "door": skin_door,
    "terminal": skin_terminal,
}

if __name__ == "__main__":
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    for k, fn in ALL.items():
        if only is None or k == only:
            fn()
