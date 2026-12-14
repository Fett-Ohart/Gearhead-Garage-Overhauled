"""Shop staff and other new people for the painted kit (Enhanced): crew hires, rare hires, location managers,
truck drivers, the rival, the JunkYard yard man, and new farm / off-road customer roles.

Kept out of roles.py so the other people's pictures stay cached: make_faces.py adds this file's hash to the cache
key of only the people drawn with it (uses_staff). Importing it registers the roles in roles.ROLES.
"""
import kit, roles
from cast import *
from parts2 import *
from roles import R, pk, chance, nohat, clear_clothes, bald, gray
kit.SK.setdefault("brown", ("#b98258", "#875230", "#d6a47c"))  # the mid-brown of the 3D palette (index 3)

COVERALL = ["#2a3a5a", "#3a3a40", "#7a2a2a", "#3a5f8a", "#4d6b3a"]

def _work(P, c, seasoned):
    clear_clothes(P); P.pop("tie", None)
    if chance(c, 0.7): P.update(coverall=True, patch=True, shirt=pk(c, COVERALL))
    else: P.update(patch=True, shirt=pk(c, ["#5a5e68", "#8a3a2e", "#2a4a7a"]))
    if chance(c, 0.45 if seasoned else 0.3): c["hat"] = [grease]
    else: c["hat"] = []
    if chance(c, 0.3): c["hat"] = [ball_cap(pk(c, ["#c8282a", "#24305e", "#3a3a40"]), None, "#fff", front="#e8e8ee")] + c["hat"]

@R(["teen", "young"])
def crew_rookie(P, c):
    _work(P, c, False); P.pop("stache", None); P.pop("goatee", None); P.pop("beard", None)
@R(["adult", "senior"])
def crew_seasoned(P, c):
    _work(P, c, True)
    if not c["F"] and chance(c, 0.5): P["stache"] = c["hc"][0] if c["old"] else c["hc"][1]
@R(["teen"])
def hire_stray_teen(P, c):
    clear_clothes(P); c["hat"] = [knit_hat("#3a3a40", "#151518", "#5a5a64"), grease] if chance(c, 0.6) else [grease]
    P["outfit"] = "hoodie"; P["shirt"] = pk(c, ["#5a5e68", "#6a5a3a", "#3a4a3a"]); P["freckles"] = True; P["lid"] = 0.18
@R(["senior"], "m")
def hire_old_timer(P, c):
    clear_clothes(P); P.update(coverall=True, patch=True, shirt="#5a5e68"); c["hat"] = [flat_cap("#5a4a3a", "#2e2e26"), grease]
    P.update(stubble="#a8a49c", nose=P["nose"] + 3, lid=0.36, browtilt=-5, mouth="flat")
@R(["adult"])
def hire_second_chance(P, c):
    clear_clothes(P); nohat(c); P["shirt"] = pk(c, ["#5a5e68", "#6a6a5a"]); P["bags"] = True; P["lid"] = 0.3
    if not c["F"]: P["stubble"] = c["hc"][1]
@R(["young"])
def hire_prodigy(P, c):
    clear_clothes(P); nohat(c); P.update(coverall=True, patch=True, shirt="#2a3a5a"); P.update(mouth="smirk", lid=0.12, browtilt=1)
    P.pop("stubble", None); P.pop("stache", None); P.pop("goatee", None)
@R(["adult"])
def hire_comeback(P, c):
    clear_clothes(P); c["hat"] = []; P["shirt"] = "#8a3a2e"; P["jacketstripe"] = "#d8c060"; P["patch"] = True; P["lid"] = 0.3
    hc = gray(c) if chance(c, 0.6) else c["hc"]; c["hair"] = [slick_hair(*hc)]; c["back"] = []
    if not c["F"]: P["stache"] = hc[0]
@R(["adult", "senior"])
def manager(P, c):
    clear_clothes(P); nohat(c); P.pop("stubble", None)
    if chance(c, 0.5): P.update(suit=pk(c, ["#2a3048", "#5a5e68", "#4a3a2a"]), shirt="#f4f2ec", tie=pk(c, ["#9a2a2a", "#2a4a8a", "#3a6a3a"]))
    else: P.update(shirt=pk(c, ["#2a4a7a", "#8a3a2e", "#4d6b3a"]), patch=True, collar=c["F"])
    if chance(c, 0.35): P["glasses"] = pk(c, ["#222", "#3b2b2b"])
@R(["adult", "senior"])
def driver(P, c):
    clear_clothes(P); c["hat"] = [ball_cap(pk(c, ["#24305e", "#2a6a3a", "#c8282a", "#e8e8ee"]), None, "#fff", front="#e8e8ee")]
    P["plaid"] = pk(c, ["#c63b3b", "#2a5a3a", "#2a2a2a", None]); P["shirt"] = pk(c, ["#8a3a2e", "#4a6a9a", "#5a5e68"])
    if not c["F"]: P["stubble"] = c["hc"][1] if not c["old"] else "#8a847a"
@R(["young", "adult"])
def dispatcher(P, c):
    clear_clothes(P); P.update(shirt=pk(c, ["#2a4a7a", "#f2f0ea", "#5a5e68"]), collar=c["F"]); c["hat"] = [headset]
    if chance(c, 0.4): P["glasses"] = pk(c, ["#222", "#3b2b2b"])
@R(["adult"])
def inspector(P, c):
    clear_clothes(P); c["hat"] = [ball_cap("#24305e", None, "#fff", front="#24305e")]; P["shirt"] = "#c8a870"; P["patch"] = True
    P["vest"] = "#d8e82a"; P.update(mouth="flat", lid=0.28)

def headset(f, cx, cy, hrx, hry):
    # a phone headset: band over the hair, ear cup on the left, little mic arm to the mouth
    f.line([(cx - hrx - 4, cy - 10), (cx - hrx + 10, cy - 110), (cx, cy - 136), (cx + hrx - 10, cy - 110), (cx + hrx + 4, cy - 10)], 7, "#2a2a30")
    f.shape(f.blob(cx - hrx - 6, cy - 6, 16, 24, 10, 0.04), f.grad("#3a3a42", "#151518", "#6a6a74"), 5)
    f.line([(cx - hrx - 2, cy + 12), (cx - hrx + 30, cy + 70), (cx - 34, cy + 84)], 4, "#2a2a30")
    f.ell(cx - 30, cy + 84, 7, 6, "#151518")
@R(["adult"], "m")
def rival(P, c):
    clear_clothes(P); nohat(c); c["hair"] = [slick_hair(*c["hc"])]; c["back"] = []; P.update(suit="#1d1d26", shirt="#f4f2ec", tie="#c8282a")
    P.update(mouth="smirk", lid=0.32, browtilt=-3); P.pop("stache", None); P.pop("beard", None)
@R(["senior"], "m")
def yardman(P, c):
    clear_clothes(P); P.update(coverall=True, patch=True, shirt="#6a5a3a"); c["hat"] = [ball_cap("#5a4a2a", None, "#fff", front="#5a4a2a"), grease]
    P.update(stubble="#a8a49c", nose=P["nose"] + 4, lid=0.35, browtilt=-2)
@R(["adult", "senior"])
def farmer(P, c):
    clear_clothes(P); c["hat"] = [pk(c, [kit.straw_hat, ball_cap("#2a6a3a", None, "#fff", front="#e8e8ee"), ball_cap("#e8d02a", None, "#fff", front="#2a6a3a")])]
    P["plaid"] = pk(c, ["#c63b3b", "#2a5a3a", None]); P["shirt"] = pk(c, ["#3a5a8a", "#8a3a2e"]); P["flush"] = 0.2
@R(["young", "adult"])
def hunter(P, c):
    clear_clothes(P); c["hat"] = [knit_hat("#e8702a", "#9a4010", "#f4a060") if chance(c, 0.5) else ball_cap("#e8702a", None, "#fff", front="#e8702a")]
    P["vest"] = "#4a5a3a"; P["shirt"] = "#6a5a3a"
    if not c["F"]: P["stubble"] = c["hc"][1]
@R(["teen", "young", "adult"])
def offroader(P, c):
    clear_clothes(P); c["hat"] = [ball_cap(pk(c, ["#3a3a40", "#c8282a", "#2ab8e8"]), None, "#fff", front="#3a3a40")] if chance(c, 0.6) else []
    P["shirt"] = pk(c, ["#e8702a", "#3a3a40", "#7ac83a", "#2ab8e8"]); P["stripes"] = pk(c, [None, "#1d1d26"])

STAFF_ROLES = {"crew_rookie", "crew_seasoned", "hire_stray_teen", "hire_old_timer", "hire_second_chance", "hire_prodigy", "hire_comeback", "manager",
               "driver", "dispatcher", "inspector", "rival", "yardman", "farmer", "hunter", "offroader"}
for _r in STAFF_ROLES: roles.ORIGINAL_ROLES = [x for x in roles.ORIGINAL_ROLES if x != _r]
roles.NEW_ROLES = [x for x in roles.NEW_ROLES if x not in STAFF_ROLES]

def uses_staff(entry):
    return (entry.get("portrait") or {}).get("role") in STAFF_ROLES
