"""More kinds of people for the painted kit (Enhanced), Fett's picks of 2026-12-14: car culture (hot rodder, lowrider,
drag racer, derby driver, tow driver, repo man, used car salesman, insurance adjuster, tuner kid), jobs (tradesman,
baker, florist, cab and bus drivers, soldier on leave), teens (athlete, band kid, prom date, student driver), the
Elvis-style impersonator, twins, people over 90, plus new hair styles (pompadour, buzz cut, cornrows, locs, braids,
mullet, perm, bald with a beard) and small details (brow ring, nose ring, hearing aid, moles, brow scar).

Kept out of roles.py so everyone else's pictures stay cached: make_faces.py adds this file's hash to the cache key of
only the people drawn with it (uses_more). Importing it registers the roles in roles.ROLES.
"""
import math
import kit, roles
from cast import *
from parts2 import *
from roles import R, pk, chance, nohat, clear_clothes, bald, gray

INK = kit.INK

# ---------------------------------------------------------------- hair
def _dome(col):
    """Hair color behind the head, so no background shows between a close hairline and the head."""
    def h(f, cx, cy, hrx, hry): f.ell(cx, cy - 50, hrx * 0.92, hry * 0.78, col)
    return h

def _cap_pts(cx, cy, hrx, hry, line_y=-62, mid_y=-92, grow=4):
    """A close cap of hair over the top of the head: outer edge on the head outline, inner edge at the hairline."""
    outer = []
    for k in range(15):
        t = math.pi + k * math.pi / 14  # pi..2pi: left, over the top, right
        x = cx + (hrx + grow) * math.cos(t); y = cy + (hry + grow) * math.sin(t) * 1.02
        if y <= cy + line_y + 20: outer.append((x, y))
    inner = [(cx + hrx * 0.86, cy + line_y), (cx + 40, cy + mid_y + 4), (cx, cy + mid_y), (cx - 40, cy + mid_y + 4), (cx - hrx * 0.86, cy + line_y)]
    return outer + inner

def pompadour(col, dark, light):
    # the portrait crop starts at cy-140, so the quiff rolls low over the brow
    def h(f, cx, cy, hrx, hry):
        pts = [(cx - hrx - 2, cy - 20), (cx - hrx - 6, cy - 100), (cx - 60, cy - 150), (cx + 10, cy - 166), (cx + hrx - 6, cy - 158),
               (cx + hrx + 14, cy - 118), (cx + hrx + 4, cy - 24), (cx + hrx - 14, cy - 70), (cx + 40, cy - 84), (cx - 20, cy - 82), (cx - hrx + 14, cy - 64)]
        f.shape(pts, G(f, col, dark, light), 5)
        f.shape(f.blob(cx + 6, cy - 96, 96, 34, 14, 0.03, rot=-0.06), G(f, col, dark, light), 5)  # the quiff rolled forward
        for k in range(3):
            f.line([(cx - 66 + k * 10, cy - 90 + k * 3), (cx + 2 + k * 4, cy - 120 + k * 9), (cx + 90 - k * 8, cy - 100 + k * 6)], 3, dark)
        f.line([(cx + 60, cy - 66), (cx + 76, cy - 50), (cx + 66, cy - 34)], 4, dark)  # the curl over the brow
    return h

def sideburns(col):
    def h(f, cx, cy, hrx, hry):
        for sg in (-1, 1):
            f.shape([(cx + sg * (hrx + 2), cy - 40), (cx + sg * (hrx - 20), cy - 40), (cx + sg * (hrx - 24), cy + 46), (cx + sg * (hrx - 4), cy + 52)], col, 4)
    return h

def buzz(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.shape(_cap_pts(cx, cy, hrx, hry, -56, -84, 3), G(f, col, dark), 4)
        for k in range(26):  # stubble dots
            a = math.pi * (1.1 + 0.8 * ((k * 7) % 26) / 26); rr = 0.82 + 0.12 * ((k * 5) % 7) / 7
            f.ell(cx + hrx * rr * math.cos(a), cy - 20 + hry * rr * math.sin(a), 2, 2, dark)
    return h

def cornrows(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.shape(_cap_pts(cx, cy, hrx, hry, -60, -92, 6), G(f, col, dark), 5)
        for k in range(-3, 4):  # rows from the hairline back over the top
            x0 = cx + k * hrx * 0.22
            f.line([(x0, cy - 90 + abs(k) * 8), (x0 + k * 4, cy - 120), (x0 + k * 8, cy - hry - 2)], 3, dark)
    return h

def locs_back(col, dark):
    def h(f, cx, cy, hrx, hry):
        for sg in (-1, 1):
            for k in range(5):
                x = cx + sg * (hrx - 30 + k * 14); top = cy - 60 - (4 - k) * 8
                f.shape([(x - 8, top), (x + 8, top), (x + 10 + sg * 6, cy + 120 + k * 6), (x - 6 + sg * 6, cy + 124 + k * 6)], G(f, col, dark), 4)
        f.ell(cx, cy - 50, hrx * 0.92, hry * 0.78, col)
    return h

def locs_front(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.shape(_cap_pts(cx, cy, hrx, hry, -50, -86, 8), G(f, col, dark), 5)
        for sg in (-1, 1):
            for k in range(2):  # a few locs falling over the temples
                x = cx + sg * (hrx - 10 - k * 18)
                f.shape([(x - 7, cy - 80), (x + 7, cy - 80), (x + 8, cy + 10 + k * 20), (x - 6, cy + 12 + k * 20)], G(f, col, dark), 4)
        for k in range(-3, 4): f.line([(cx + k * 22, cy - 92), (cx + k * 26, cy - hry)], 2.5, dark)
    return h

def braids_back(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.ell(cx, cy - 50, hrx * 0.92, hry * 0.78, col)
        for sg in (-1, 1):
            for i in range(6):
                f.shape(f.blob(cx + sg * (hrx + 4), cy - 10 + i * 26, 14, 16, 8, 0.05), G(f, col, dark), 4)
    return h

def braids_front(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.shape(_cap_pts(cx, cy, hrx, hry, -56, -90, 5), G(f, col, dark), 5)
        f.line([(cx, cy - 92), (cx + 2, cy - hry - 2)], 3, dark)  # middle part
    return h

def tuner_spikes(col, dark):
    def h(f, cx, cy, hrx, hry):
        f.shape(_cap_pts(cx, cy, hrx, hry, -62, -92, 4), G(f, col, dark), 5)
        for k in range(7):
            x = cx - hrx * 0.7 + k * hrx * 0.233; y = cy - hry + abs(k - 3) * 10
            f.shape([(x - 16, y + 18), (x + 4 + (k - 3) * 3, y - 34), (x + 18, y + 18)], G(f, col, dark), 4)
    return h

def hairnet(f, cx, cy, hrx, hry):
    for k in range(-4, 5): f.line([(cx + k * 22, cy - 86), (cx + k * 24, cy - hry - 6)], 1.6, "#4a4a50")
    for y in (-100, -116, -132): f.line([(cx - hrx + 16, cy + y + 10), (cx, cy + y), (cx + hrx - 16, cy + y + 10)], 1.6, "#4a4a50")

def bow(col):
    def h(f, cx, cy, hrx, hry):
        x, y = cx + hrx - 30, cy - hry + 10
        f.shape([(x, y), (x - 30, y - 18), (x - 30, y + 18)], col, 4); f.shape([(x, y), (x + 30, y - 18), (x + 30, y + 18)], col, 4)
        f.ell(x, y, 8, 8, col); f.out.append(f'<circle cx="{x}" cy="{y}" r="8" fill="none" stroke="{INK}" stroke-width="3"/>')
    return h

def flower(col):
    def h(f, cx, cy, hrx, hry):
        x, y = cx - hrx + 16, cy - 90
        for k in range(5):
            a = k * 2 * math.pi / 5; f.shape(f.blob(x + 12 * math.cos(a), y + 12 * math.sin(a), 9, 9, 8, 0.05), col, 3)
        f.ell(x, y, 6, 6, "#f4c430")
    return h

def derby_helmet(col):
    base = race_helmet(col, col)
    def h(f, cx, cy, hrx, hry):
        base(f, cx, cy, hrx, hry)
        for (x, y) in ((cx - hrx + 4, cy - 40), (cx + 60, cy - 120), (cx + hrx + 4, cy + 10)):  # dents and scrapes
            f.line([(x - 12, y - 6), (x, y + 2), (x + 12, y - 4)], 3, INK); f.line([(x - 6, y + 10), (x + 8, y + 12)], 2, INK)
    return h

def uniform_cap(col, band):
    def h(f, cx, cy, hrx, hry):
        f.shape([(cx - hrx - 6, cy - 60), (cx - hrx - 20, cy - 124), (cx - 40, cy - 160), (cx + 60, cy - 162), (cx + hrx + 24, cy - 128),
                 (cx + hrx + 8, cy - 60), (cx, cy - 72)], G(f, col, "#0d1430"), 6)
        f.shape([(cx - hrx - 6, cy - 82), (cx + hrx + 8, cy - 82), (cx + hrx + 8, cy - 62), (cx - hrx - 6, cy - 62)], band, 4)
        f.shape([(cx - hrx + 6, cy - 64), (cx + hrx - 6, cy - 64), (cx + hrx - 20, cy - 40), (cx - hrx + 20, cy - 40)], "#151518", 5)
        f.ell(cx, cy - 104, 10, 12, "#d8c060")
    return h

def army_cap(f, cx, cy, hrx, hry):
    f.shape([(cx - hrx - 4, cy - 64), (cx - hrx + 4, cy - 132), (cx, cy - 146), (cx + hrx - 4, cy - 132), (cx + hrx + 4, cy - 64), (cx, cy - 74)],
            G(f, "#5a6a40", "#2e3a1e", "#7a8a5a"), 6)
    f.shape([(cx - hrx + 6, cy - 66), (cx + hrx - 6, cy - 66), (cx + hrx + 20, cy - 44), (cx - hrx - 20, cy - 44)], G(f, "#4a5a34", "#26301a"), 5)

# ---------------------------------------------------------------- small details (P["props"]: f, cx, cy, hrx, hry, my, mw)
def brow_ring(P):
    """A ring through the end of one eyebrow (stands in for neck tattoos: the portraits barely show the neck)."""
    def h(f, cx, cy, hrx, hry, my, mw):
        x, y = cx + P.get("eyesep", 40) + 22, cy - 38
        for k in (0, 1):
            xx = x + k * 9
            f.out.append(f'<circle cx="{xx}" cy="{y + k * 3}" r="5" fill="none" stroke="{INK}" stroke-width="4.6"/>')
            f.out.append(f'<circle cx="{xx}" cy="{y + k * 3}" r="5" fill="none" stroke="#c8c8d0" stroke-width="2.4"/>')
    return h

def nose_ring(P):
    nr = P.get("nose", 22); t = P.get("nosetype", "bulb")
    def h(f, cx, cy, hrx, hry, my, mw):
        nx, ny = cx + P.get("nosex", 4), cy + P.get("nosey", 44)
        x, y = (nx + nr * 0.42, ny + nr * 0.62 + 6) if t == "button" else (nx + nr * 0.5, ny + nr * 0.72)
        f.out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" fill="none" stroke="{INK}" stroke-width="5"/>')
        f.out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="6" fill="none" stroke="#e0c050" stroke-width="2.6"/>')
    return h

def hearing_aid(f, cx, cy, hrx, hry, my, mw):
    x = cx + hrx + 8
    f.shape([(x - 4, cy - 18), (x + 8, cy - 10), (x + 10, cy + 10), (x + 2, cy + 18), (x - 4, cy + 4)], "#e0bc98", 3.5)

def moles(f, cx, cy, hrx, hry, my, mw):
    f.ell(cx - 46, cy + 76, 4, 4, "#3a2418"); f.ell(cx + 58, cy - 46, 3, 3, "#3a2418")

def brow_scar(P):
    def h(f, cx, cy, hrx, hry, my, mw):
        sk = kit.SK[P["skin"]]; x = cx - 52
        f.line([(x - 8, cy - 52), (x + 6, cy - 12)], 6, sk[2])  # pale cut through the eyebrow
        for k in range(3):
            y = cy - 46 + k * 12; xx = x - 6 + k * 4.5
            f.line([(xx - 6, y + 2), (xx + 6, y - 2)], 2.2, INK)
    return h

def deep_wrinkles(f, cx, cy, hrx, hry, my, mw):
    for k in range(3): f.line([(cx - 50, cy - 70 - k * 12), (cx, cy - 76 - k * 12), (cx + 50, cy - 70 - k * 12)], 2.4, "#8a6a5a")
    for sg in (-1, 1):
        f.line([(cx + sg * 30, cy + 70), (cx + sg * 48, cy + 100), (cx + sg * 46, cy + 120)], 2.6, "#8a6a5a")
        f.line([(cx + sg * (hrx - 30), cy - 14), (cx + sg * (hrx - 18), cy - 8)], 2.2, "#8a6a5a")
        f.line([(cx + sg * (hrx - 30), cy - 2), (cx + sg * (hrx - 16), cy + 4)], 2.2, "#8a6a5a")

# ---------------------------------------------------------------- variety helpers
def new_hair(P, c, allow_long=True):
    """Swap in one of the new hair styles (V4), suited to the person."""
    col, dark = c["hc"][0], c["hc"][1]
    afro_ok = P["skin"] in ("dark", "deep", "brown", "olive", "tan")
    opts = ["buzz", "mullet", "perm", "pompadour"] + (["cornrows", "locs", "braids"] if afro_ok else ["braids"])
    if not c["F"] and c["age"] in ("adult", "senior"): opts.append("baldbeard")
    if not allow_long: opts = [o for o in opts if o in ("buzz", "pompadour", "cornrows", "baldbeard")]
    style = pk(c, opts); c["back"] = []
    if style == "buzz": c["hair"] = [buzz(col, dark)]; c["back"] = [_dome(col)]
    elif style == "mullet": c["hair"] = [short_hair(col, dark)]; c["back"] = [long_back(col, dark)]
    elif style == "perm": c["hair"] = [kit.curly_hair(col, dark, c["hc"][2])]
    elif style == "pompadour": c["hair"] = [pompadour(col, dark, c["hc"][2])]; c["back"] = [_dome(col)]
    elif style == "cornrows": c["hair"] = [cornrows(col, dark)]; c["back"] = [_dome(col)]
    elif style == "locs": c["hair"] = [locs_front(col, dark)]; c["back"] = [locs_back(col, dark)]
    elif style == "braids": c["hair"] = [braids_front(col, dark)]; c["back"] = [braids_back(col, dark)]
    else: bald(c); P["beard"] = col; P.pop("stache", None); P.pop("goatee", None)
    return style

def details(P, c, n=1):
    """Add n small details (V2)."""
    props = P.setdefault("props", [])
    opts = ["moles", "scar", "browring"] + (["nosering"] if c["age"] in ("teen", "young", "adult") else []) + (["hearing"] if c["old"] else [])
    for _ in range(n):
        d = pk(c, opts); opts = [o for o in opts if o != d] or opts
        if d == "moles": props.append(moles)
        elif d == "scar": props.append(brow_scar(P))
        elif d == "browring": props.append(brow_ring(P))
        elif d == "nosering": props.append(nose_ring(P))
        else: props.append(hearing_aid)

def _no_face_hair(P):
    for k in ("stache", "goatee", "beard", "stubble"): P.pop(k, None)

# ---------------------------------------------------------------- roles: car culture
@R(["young", "adult", "senior"])
def hot_rodder(P, c):
    clear_clothes(P); nohat(c); col = c["hc"] if not c["old"] else gray(c)
    c["hair"] = [pompadour(*col)]; c["back"] = [_dome(col[0])]
    P["shirt"] = "#f2f0ea"; P["outfit"] = "leather" if chance(c, 0.5) else None
    if not P["outfit"]: P.pop("outfit")
    if chance(c, 0.3): details(P, c)
@R(["young", "adult"])
def lowrider(P, c):
    clear_clothes(P); P["shirt"] = pk(c, ["#f2f0ea", "#3a58e8", "#1d1d26", "#c8282a"]); P["collar"] = True
    if chance(c, 0.5): c["hat"] = [kit.bandana]
    else: c["hair"] = [slick_hair(*c["hc"])]; c["back"] = []; c["hat"] = [hairnet] if chance(c, 0.5) else []
    if not c["F"]: _no_face_hair(P); P["stache"] = c["hc"][1]; P["goatee"] = c["hc"][1] if chance(c, 0.5) else None
    if P.get("goatee") is None: P.pop("goatee", None)
    if chance(c, 0.5): details(P, c)
@R(["young", "adult"])
def drag_racer(P, c):
    clear_clothes(P); nohat(c); P.update(coverall=True, patch=True, shirt=pk(c, ["#c8282a", "#24305e", "#e8702a", "#1d1d26"]), jacketstripe=pk(c, ["#f4c430", "#f2f0ea"]))
    if chance(c, 0.4): c["hat"] = [headband(pk(c, ["#f4c430", "#c8282a"]))]
@R(["teen", "young", "adult"])
def derby_driver(P, c):
    clear_clothes(P); P["shirt"] = pk(c, ["#5a5e68", "#8a3a2e", "#f2f0ea"]); P["mouth"] = "smirk"
    c["hat"] = [derby_helmet(pk(c, ["#c8282a", "#f4c430", "#3a58e8", "#e8702a"]))]
    if not c["F"] and chance(c, 0.5): P["stubble"] = c["hc"][1]
@R(["young", "adult", "senior"])
def tow_driver(P, c):
    clear_clothes(P); P.update(shirt=pk(c, ["#5a5e68", "#24305e"]), vest="#d8e82a", patch=True)
    c["hat"] = [ball_cap(pk(c, ["#1d1d26", "#c8282a", "#24305e"]), None, "#fff", front=pk(c, ["#d8e82a", "#b89a5a"]))] if chance(c, 0.6) else []
    if not c["F"] and chance(c, 0.6): P["stubble"] = c["hc"][1] if not c["old"] else "#8a847a"
@R(["adult", "senior"])
def repo_man(P, c):
    clear_clothes(P); nohat(c); P.update(outfit="leather", shirt="#1d1d26", shades=True, mouth="flat")
    if not c["F"]: P["stubble"] = c["hc"][1] if not c["old"] else "#8a847a"
    if chance(c, 0.4): c["hair"] = [buzz(*c["hc"][:2])]; c["back"] = [_dome(c["hc"][0])]
@R(["adult", "senior"])
def car_salesman(P, c):
    clear_clothes(P); nohat(c); P.update(suit=pk(c, ["#c8a030", "#6a3a7a", "#3a8a6a", "#c8282a"]), shirt="#f4f2ec", tie=pk(c, ["#c8282a", "#f4c430", "#2a4a8a"]))
    P.update(mouth="smirk", lid=0.06, browtilt=2)
    if not c["F"]: c["hair"] = [slick_hair(*c["hc"])]; c["back"] = []
@R(["adult", "senior"])
def adjuster(P, c):
    clear_clothes(P); nohat(c); P.update(shirt=pk(c, ["#f4f2ec", "#a8c0e0", "#e0e0e8"]), tie=pk(c, ["#2a4a8a", "#5a5e68", "#9a2a2a"]), glasses=pk(c, ["#222", "#5a5a6a"]))
    P.update(mouth="flat", lid=0.3); _no_face_hair(P)
@R(["teen", "young"])
def tuner_kid(P, c):
    clear_clothes(P); nohat(c); P["outfit"] = "hoodie"; P["shirt"] = pk(c, ["#1d1d26", "#3a58e8", "#c8282a", "#5a5e68"])
    col = pk(c, [c["hc"][:2], ("#2ab8e8", "#1a6a8a"), ("#e8402a", "#8a1a0a"), ("#f4e0a0", "#c8a860")])
    c["hair"] = [tuner_spikes(*col)]; c["back"] = [_dome(col[0])]; _no_face_hair(P)
    if chance(c, 0.5): details(P, c)

# ---------------------------------------------------------------- roles: jobs
@R(["young", "adult", "senior"])
def tradesman(P, c):
    clear_clothes(P); P.update(shirt=pk(c, ["#2a4a7a", "#5a5e68", "#8a3a2e", "#3a5a3a"]), patch=True)
    c["hat"] = [ball_cap(pk(c, ["#24305e", "#c8282a", "#e8702a", "#2a6a3a"]), None, "#fff", front=pk(c, ["#b89a5a", "#f4c430"]))] if chance(c, 0.7) else []
    if not c["F"] and chance(c, 0.5): P["stubble"] = c["hc"][1] if not c["old"] else "#8a847a"
@R(["young", "adult", "senior"])
def baker(P, c):
    clear_clothes(P); P["outfit"] = "chef"; P["shirt"] = "#f4f2ec"; P["flush"] = 0.12
    c["hat"] = [kit.bandana] if chance(c, 0.3) else []  # no chef hat: white on the white background
@R(["young", "adult", "senior"], "f")
def florist(P, c):
    clear_clothes(P); P.update(shirt=pk(c, ["#f2c8d8", "#f4f2ec", "#c8e0a8"]), vest=pk(c, ["#3a6a3a", "#2a5a4a"]))
    c["hat"] = [flower(pk(c, ["#e8405a", "#f4c430", "#c83aa8", "#f2f0ea"]))]
@R(["young", "adult", "senior"])
def cab_driver(P, c):
    clear_clothes(P); P["shirt"] = pk(c, ["#5a5e68", "#f2f0ea", "#8a3a2e"]); P["vest"] = pk(c, ["#222024", "#4a3a2a"])
    c["hat"] = [flat_cap(pk(c, ["#5a4a3a", "#3a3a40", "#f4c430"]), "#2e2e26")] if chance(c, 0.6) else []
    if not c["F"] and chance(c, 0.5): P["stache"] = c["hc"][1] if not c["old"] else c["hc"][0]
@R(["adult", "senior"])
def bus_driver(P, c):
    clear_clothes(P); P.update(shirt="#a8c0e0", tie="#24305e", patch=True); c["hat"] = [uniform_cap("#24305e", "#d8c060")]
@R(["young", "adult"])
def soldier(P, c):
    clear_clothes(P); P.update(shirt="#5a6a40", patch=True); _no_face_hair(P)
    c["hair"] = [buzz(*c["hc"][:2])] if not c["F"] else [short_hair(*c["hc"][:2])]; c["back"] = [_dome(c["hc"][0])]
    c["hat"] = [army_cap] if chance(c, 0.4) else []

# ---------------------------------------------------------------- roles: teens
@R(["teen"])
def teen_athlete(P, c):
    clear_clothes(P); nohat(c); team = pk(c, ["#c8282a", "#24305e", "#2a6a3a", "#6a3a7a", "#e8702a"])
    P.update(shirt=team, jacketstripe="#f2f0ea", patch=True, collar=False)
    if not c["F"] and chance(c, 0.5): c["hair"] = [buzz(*c["hc"][:2])]; c["back"] = [_dome(c["hc"][0])]
@R(["teen"])
def band_kid(P, c):
    clear_clothes(P); nohat(c); P.update(shirt=pk(c, ["#1d1d26", "#3a2a5a", "#5a5e68"]), patch=True, glasses=pk(c, ["#222", "#c8282a", "#3a58e8"]))
    if chance(c, 0.4): details(P, c)
@R(["teen"])
def prom_date(P, c):
    clear_clothes(P); nohat(c)
    if c["F"]: P.update(shirt=pk(c, ["#e83aa8", "#3a58e8", "#c8282a", "#7ac8c8"]), collar=False); c["hat"] = [bow(pk(c, ["#e83aa8", "#f2c8d8", "#3a58e8"]))]
    else: P.update(suit="#1d1d26", shirt="#f4f2ec", tie=pk(c, ["#1d1d26", "#c8282a", "#3a58e8"])); c["hair"] = [slick_hair(*c["hc"])]; c["back"] = []
    P["mouth"] = None; P["lid"] = 0.04
@R(["teen"])
def student_driver(P, c):
    clear_clothes(P); nohat(c); P.update(eyescale=P.get("eyescale", 1.2) + 0.08, lid=0.0, browtilt=4, mouth="flat")
    if chance(c, 0.4): P["glasses"] = pk(c, ["#222", "#3b2b2b"])

# ---------------------------------------------------------------- rare
@R(["adult", "senior"], "m")
def impersonator(P, c):
    clear_clothes(P); nohat(c); col = ("#1a1414", "#000000", "#3a3a4a")
    c["hair"] = [pompadour(*col), sideburns("#1a1414")]; c["back"] = [_dome(col[0])]
    P.update(shirt="#f4f2ec", collar=True, jacketstripe="#d8c060", shades=True, mouth="smirk", brow="#1a1414"); _no_face_hair(P)
@R(["senior"])
def nonagenarian(P, c):
    clear_clothes(P); P.update(old=True, bags=True, lid=0.42, glasses=pk(c, ["#3b2b2b", "#8a6a3a", "#5a5a6a"]))
    P["props"] = [deep_wrinkles] + ([hearing_aid] if chance(c, 0.6) else [])
    if c["F"]: c["hair"] = [kit.granny_hair]; c["back"] = []; c["hat"] = []
    else: bald(c); c["hair"] = [comb_over] if chance(c, 0.5) else []; c["hat"] = [flat_cap("#6a6a5a", "#2e2e26")] if chance(c, 0.4) else []
    P["shirt"] = pk(c, ["#7a5aa6", "#5a5e68", "#8a6a4a", "#a8c0e0"]); P["collar"] = c["F"]
@R(["teen", "young", "adult", "senior"])
def everyday(P, c):
    """A one-off with a new hair style (V4) and one or two small details (V2)."""
    if c["F"] or c["teen"] or chance(c, 0.7): new_hair(P, c)
    details(P, c, 1 if chance(c, 0.6) else 2)

MORE_ROLES = {"hot_rodder", "lowrider", "drag_racer", "derby_driver", "tow_driver", "repo_man", "car_salesman", "adjuster", "tuner_kid",
              "tradesman", "baker", "florist", "cab_driver", "bus_driver", "soldier", "teen_athlete", "band_kid", "prom_date",
              "student_driver", "impersonator", "nonagenarian", "everyday"}
roles.ORIGINAL_ROLES = [x for x in roles.ORIGINAL_ROLES if x not in MORE_ROLES]
roles.NEW_ROLES = [x for x in roles.NEW_ROLES if x not in MORE_ROLES]

def uses_more(entry):
    pt = entry.get("portrait") or {}
    return pt.get("role") in MORE_ROLES or bool(pt.get("more"))
