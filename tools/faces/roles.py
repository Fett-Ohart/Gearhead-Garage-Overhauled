"""Customer roles: each turns a generated person into a version of that role (several per role, picked by seed)."""
import kit
from cast import *
from parts2 import *
def pk(c,xs): return xs[c["r"].randrange(len(xs))]
def chance(c,p): return c["r"].random()<p
def nohat(c): c["hat"]=[]
def clear_clothes(P):
    for k in ("plaid","stripes","vest","suit","coverall","patch","collar","outfit","jacketstripe","neckerchief"): P.pop(k,None)
def bald(c): c["hair"]=[]; c["back"]=[]
def gray(c): return ("#cfcac0","#8f8a80","#f0ece4")
def R(ages,sex="mf"):
    def d(fn): ROLES[fn.__name__.strip("_")]=dict(ages=ages,sex=sex,fn=fn); return fn
    return d
ROLES={}
@R(["teen","young"],"f")
def annie(P,c):
    col=pk(c,[("#d8b860","#9a7a2a","#f4e0a0"),("#a8482a","#6a2814","#d8784a")]); c["hair"]=[kit.curly_hair(*col)]; c["back"]=[]; nohat(c); P["freckles"]=True; P["eyescale"]=P.get("eyescale",1)+0.05
@R(["young","adult"],"m")
def bach(P,c):
    hc=c["hc"]; c["back"]=[long_back(hc[0],hc[1])]; c["hair"]=[short_hair(hc[0],hc[1])]; nohat(c)
    if chance(c,0.5): P["goatee"]=hc[1]; P["stache"]=hc[1]
@R(["young","adult"],"m")
def biff(P,c):
    col=pk(c,[("#e8c868","#a0802e"),("#5a3a20","#2e1a0e"),("#1a1414","#000")]); c["hair"]=[flat_top(*col)]; c["back"]=[]; nohat(c); P.update(hrx=P["hrx"]+8,jaw=-0.12,neck=72,nose=P["nose"]+3,lid=0.3,browtilt=-3)
@R(["young","adult","senior"])
def biker(P,c):
    clear_clothes(P); P["vest"]="#222024"; P["shirt"]=pk(c,["#f2f0ea","#3a3a48","#8a3a2e"]); P["earring"]=pk(c,["#d8c060","#c8c8d0"])
    c["hat"]=[pk(c,[kit.bandana,bandana_grey])] if chance(c,0.7) else []
    if not c["F"]: P["stache"]=c["hc"][1] if not c["old"] else c["hc"][0]; P["stubble"]="#3b2a22"
@R(["young","adult"])
def burgle(P,c):
    clear_clothes(P); v=c["r"].randrange(3)
    if v==0: P.update(domino="#151518",stripes="#1d1d26",shirt="#f4f2ec"); c["hat"]=[knit_hat("#2a2a32","#0c0c10","#55556a")]
    elif v==1: P.update(shades=True,shirt="#2a2a32"); c["hat"]=[ball_cap("#222228",None,front="#333340")]
    else: P.update(mask=pk(c,["#24243a","#2f3a2a","#3a2424"]),shirt="#2a2a32",lid=0.0,eyescale=1.15); c["hat"]=[]; c["hair"]=[]; c["back"]=[]
    if not c["F"] and v!=2: P["stubble"]="#3b2a22"
@R(["young","adult"])
def cap(P,c): c["hat"]=[knit_hat(*pk(c,[("#2a2a32","#0c0c10","#55556a"),("#6a3a2a","#3a1a10","#9a6a50"),("#2a4a3a","#0e2418","#4a7a5a")]))]; P["shirt"]=pk(c,["#3a3a48","#5a5e68","#2a4a7a"])
@R(["adult","senior"],"m")
def cigar_(P,c):
    if chance(c,0.6): bald(c)
    else: c["hair"]=[comb_over]
    nohat(c); P["props"]=[cigar]; P["stubble"]="#5a4a3a"; P["mouth"]="smirk"
    if chance(c,0.5): clear_clothes(P); P.update(suit=pk(c,["#5a5e68","#3a2a2a"]),shirt="#f4f2ec",tie=pk(c,["#9a2a2a","#c8a030"]))
@R(["young","adult"])
def cop(P,c):
    clear_clothes(P); P["shirt"]="#24305e"; c["hat"]=[police_cap]; P["shades"]=chance(c,0.4)
    if not c["F"] and chance(c,0.4): P["stache"]=c["hc"][1]
@R(["young","adult","senior"])
def cowboy(P,c):
    c["hat"]=[cowboy_hat(*pk(c,[("#9a6a3c","#5a3a1c","#c99a62"),("#d2b27a","#8a6a3a","#efd9a8"),("#3a3a3a","#151515","#6a6a6a")]))]
    clear_clothes(P); P["shirt"]=pk(c,["#8a3a2e","#4a6a9a","#6a5a3a"]); P["plaid"]=pk(c,["#2a2a2a","#c63b3b",None])
    if not c["F"]: P[pk(c,["stubble","stache"])]=c["hc"][1] if not c["old"] else c["hc"][0]
@R(["young","adult"])
def damage(P,c):
    clear_clothes(P); P["outfit"]="leather"; P["shirt"]="#3a3a48"
    if chance(c,0.5): c["hat"]=[race_helmet(*pk(c,[("#c8282a","#f4f2ec"),("#2a4ac8","#f4c430"),("#222228","#c8282a")]))]
    else: P["domino"]="#a8241f"; nohat(c)
@R(["adult","senior"])
def drcranky(P,c):
    bald(c); c["hair"]=[wild_sides("#f0ece4","#a8a49c")]; nohat(c); clear_clothes(P); P["outfit"]="labcoat"; P["shirt"]="#c8d8e8"; P["glasses"]="#222"; P["old"]=True; P["browtilt"]=-4
@R(["teen","young"],"m")
def fatboy(P,c):
    P.update(fat=True,hrx=P["hrx"]+14,jaw=-0.12,nosetype="button",nose=18,eyescale=0.9,neck=72)
    c["hat"]=[ball_cap(pk(c,["#c8282a","#24305e","#2a6a3a"]),pk(c,["US","GG","42",None]),pk(c,["#24305e","#c8282a","#f4f2ec"]))]
@R(["young","adult"],"m")
def fonz(P,c):
    c["hair"]=[slick_hair("#1a1414","#000","#4a3a3a")]; nohat(c); clear_clothes(P); P["outfit"]="leather"; P["shirt"]="#f2f0ea"; P["mouth"]="smirk"; P["lid"]=0.3
@R(["young","adult"],"f")
def foxy(P,c):
    col=pk(c,[("#e8d070","#a8903a","#fff4b8"),("#a8482a","#6a2814","#d8784a"),("#1a1414","#000","#4a3a3a")])
    c["back"]=[bob_back(col[0],col[1])]; c["hair"]=[bob_front(col[0],col[1])] if chance(c,0.5) else [kit.curly_hair(*col)]; nohat(c)
    P.update(lips=pk(c,["#c8283a","#d83a6a"]),earring=pk(c,["#e0b84a","#e9e6f5"]),lid=0.35)
@R(["young","adult"],"f")
def frizz(P,c):
    col=pk(c,[("#1a1414","#000"),("#5a3420","#2e1a0e"),("#a8482a","#6a2814")]); c["back"]=[afro_back(*col)]; c["hair"]=[afro_front(*col)]; nohat(c)
@R(["senior"],"f")
def granny(P,c):
    v=c["r"].randrange(3)
    if v==0: c["hair"]=[kit.curly_hair(*pk(c,[("#cfc6dc","#8d84a3","#f1ecf7"),("#cfcac0","#8f8a80","#f0ece4")]))]; c["back"]=[]; nohat(c)
    elif v==1: c["hat"]=[knit_hat(*pk(c,[("#b7a6d6","#6e5f92","#e4dbf5"),("#d6a6b6","#925f72","#f5dbe4")]))]
    P["collar"]=True; P["glasses"]=pk(c,["#3b2b2b",None])
@R(["senior"],"f")
def granny2(P,c):
    g=gray(c); v=c["r"].randrange(3)
    if v==0: c["back"]=[bob_back(g[0],g[1])]; c["hair"]=[bob_front(g[0],g[1])]
    elif v==1: c["back"]=[braid_back]; c["hair"]=[short_hair(g[0],g[1])]
    else: c["hair"]=[side_buns(g[0],g[1])]; c["back"]=[]
    nohat(c); clear_clothes(P); P["shirt"]=pk(c,["#7a5aa6","#a85a7a","#4a6a9a","#6a8a3a"])
@R(["adult"],"m")
def jack(P,c): bald(c); nohat(c); P["goatee"]=c["hc"][1]; P["stache"]=c["hc"][1]
@R(["adult","senior"],"m")
def joe(P,c):
    c["hair"]=[comb_over] if chance(c,0.5) else []; nohat(c); P["stache"]=c["hc"][1] if not c["old"] else c["hc"][0]
    clear_clothes(P); P.update(suit=pk(c,["#5a5e68","#2a3048","#4a3a2a"]),shirt="#f4f2ec",tie=pk(c,["#9a2a2a","#2a4a8a"]))
@R(["teen","young"],"f")
def julie(P,c):
    hc=c["hc"]; c["back"]=[ponytail_back(hc[0],hc[1])]; c["hair"]=[ponytail_front(hc[0],hc[1])]; nohat(c); P["lips"]=pk(c,["#c8283a","#b5606a"])
@R(["teen","young"],"f")
def leia(P,c):
    hc=c["hc"]; c["hair"]=[side_buns(hc[0],hc[1])]; c["back"]=[]; nohat(c)
@R(["young","adult"],"m")
def meat(P,c):
    c["hair"]=[flat_top(c["hc"][0],c["hc"][1])]; c["back"]=[]; nohat(c); P.update(fat=True,hrx=P["hrx"]+14,jaw=-0.15,neck=76,lid=0.35)
@R(["adult","senior"],"m")
def mort(P,c): bald(c); nohat(c); P.update(fat=True,hrx=P["hrx"]+12,jaw=-0.12,neck=70)
@R(["teen","young","adult"])
def pat(P,c):
    col=pk(c,[("#a8482a","#6a2814","#d8784a"),("#d88a3a","#9a5a1a","#f4b878")]); P["glasses"]=pk(c,["#222","#3b2b2b"]); P["freckles"]=chance(c,0.5)
    if c["F"]: c["back"]=[bob_back(col[0],col[1])]; c["hair"]=[bob_front(col[0],col[1])]
    else: c["hair"]=[short_hair(col[0],col[1])]
    nohat(c)
@R(["teen","young"])
def raul(P,c):
    col=pk(c,[("#3ac83a","#1a7a1a"),("#e83aa8","#9a1a6a"),("#3a8ae8","#1a4a9a")]); c["hair"]=[mohawk(*col)]; c["back"]=[]; nohat(c); clear_clothes(P); P["outfit"]="leather"; P["shirt"]="#3a3a48"; P["earring"]="#c8c8d0"
@R(["young","adult"])
def sailor(P,c):
    c["hat"]=[sailor_cap]; clear_clothes(P); P["shirt"]="#f4f4f8"; P["neckerchief"]="#2a3a7a"
@R(["adult"])
def shaft(P,c):
    col=("#1a1414","#000"); c["back"]=[afro_back(*col)]; c["hair"]=[afro_front(*col)]; nohat(c); clear_clothes(P); P["outfit"]="leather"; P["shirt"]="#c86a2a"
    if not c["F"]: P["stache"]="#151010"
@R(["senior"],"m")
def sneed(P,c): c["hat"]=[flat_cap(pk(c,["#6a6a5a","#5a4a3a"]),"#2e2e26")]; P.update(nosetype="long",nose=32,stubble="#8a847a",lid=0.35)
@R(["young","adult"])
def worker(P,c):
    c["hat"]=[hard_hat(pk(c,["#f4c430","#e8702a","#f4f4f0"]))]; clear_clothes(P)
    if chance(c,0.5): P.update(coverall=True,patch=True,shirt=pk(c,["#3a5f8a","#4d6b3a"]))
    else: P.update(plaid=pk(c,["#c63b3b","#2a2a2a"]),shirt=pk(c,["#8a3a2e","#4a6a9a"]))
ORIGINAL_ROLES=list(ROLES)

# ---- new roles (Enhanced only): story/job customers, bike riders, lot buyers ----
def longhair(c,col=None):
    col=col or c["hc"]; c["back"]=[long_back(col[0],col[1])]; c["hair"]=[short_hair(col[0],col[1])]
def tidy(P): clear_clothes(P); P.pop("tie",None)
@R(["adult"],"f")
def soccer_mom(P,c):
    hc=c["hc"]; c["back"]=[ponytail_back(hc[0],hc[1])]; c["hair"]=[ponytail_front(hc[0],hc[1])]; nohat(c); tidy(P); P["shirt"]=pk(c,["#a8c8e8","#e8a8c8","#b8e0b0","#e8d0a0"]); P["outfit"]="hoodie"
@R(["adult","senior"],"m")
def pastor(P,c): tidy(P); P["shirt"]="#1c1c22"; P["outfit"]="clerical"; nohat(c); P["mouth"]=None
@R(["adult","senior"],"m")
def trucker(P,c):
    tidy(P); c["hat"]=[ball_cap(pk(c,["#c8282a","#24305e","#2a6a3a","#e8e8ee"]),pk(c,[None,"US"]),"#fff",front="#e8e8ee")]; P["plaid"]=pk(c,["#c63b3b","#2a5a3a","#2a2a2a"]); P["shirt"]=pk(c,["#8a3a2e","#4a6a9a"])
    P["stache"]=c["hc"][0] if c["old"] else c["hc"][1]; P.pop("goatee",None); P.pop("beard",None)
@R(["young","adult"])
def nurse(P,c):
    tidy(P); nohat(c); P["shirt"]=pk(c,["#3aa8a0","#5a7ac8","#a8c8e8","#c86a9a"]); P["outfit"]="scrubs"
    if c["F"]: hc=c["hc"]; c["back"]=[]; c["hair"]=[pk(c,[kit.curly_hair(hc[0],hc[1],hc[2]),bob_front(hc[0],hc[1])])]
@R(["adult","senior"])
def sheriff(P,c):
    tidy(P); c["hat"]=[ranger_hat]; P["shirt"]="#c8a870"; P["patch"]=True
    if not c["F"]: P["stache"]=c["hc"][0] if c["old"] else c["hc"][1]; P.pop("goatee",None)
@R(["young","adult"])
def deputy(P,c):
    tidy(P); P["shirt"]="#c8a870"; P["patch"]=True; c["hat"]=[police_cap] if chance(c,0.4) else []
    if c["F"]: hc=c["hc"]; c["back"]=[]; c["hair"]=[short_hair(hc[0],hc[1])]
@R(["young"])
def college_kid(P,c):
    tidy(P); nohat(c); P["outfit"]="hoodie"; P["shirt"]=pk(c,["#8a2a2a","#2a3a6a","#5a5e68","#2a6a3a"]); P.pop("stache",None); P.pop("goatee",None)
@R(["adult","senior"])
def hippie(P,c):
    longhair(c, gray(c) if c["old"] else c["hc"]); c["hat"]=[headband(pk(c,["#c83a3a","#7a5aa6","#3a8a5a"]))]; P["glasses"]="#8a6a3a"; tidy(P); P["shirt"]=pk(c,["#d88a3a","#7a5aa6","#5ec4a8"])
@R(["senior"],"m")
def colonel(P,c):
    g=gray(c); c["hair"]=[flat_top(g[0],g[1])]; c["back"]=[]; nohat(c); tidy(P); P["shirt"]="#5a6a3a"; P["patch"]=True; P.update(lid=0.3,browtilt=-4,mouth="flat"); P["stache"]=g[0]
@R(["adult"],"f")
def realtor(P,c):
    tidy(P); nohat(c); hc=c["hc"]; c["back"]=[bob_back(hc[0],hc[1])]; c["hair"]=[bob_front(hc[0],hc[1])]; P["suit"]=pk(c,["#c8282a","#2a3048","#7a2a5a"]); P["shirt"]="#f4f2ec"; P["tie"]=P["suit"]; P["earring"]="#f4f2ec"; P["lips"]="#c83a4a"; P["mouth"]="smirk"
@R(["adult"])
def chef(P,c):
    tidy(P); c["hat"]=[chef_hat]; P["outfit"]="chef"
    if not c["F"]: P["stache"]="#1a1414"; P.update(hrx=P["hrx"]+8,jaw=-0.1)
@R(["young","adult"],"f")
def waitress(P,c):
    tidy(P); nohat(c); P["shirt"]=pk(c,["#e8a8c0","#a8d8e8","#f4e0a0"]); P["collar"]=True; hc=pk(c,[("#a8482a","#6a2814","#d8784a"),c["hc"]]); c["back"]=[]; c["hair"]=[side_buns(hc[0],hc[1])] if chance(c,0.3) else [kit.curly_hair(hc[0],hc[1],hc[-1])]
@R(["young","adult","senior"])
def rancher(P,c):
    tidy(P); c["hat"]=[cowboy_hat(*pk(c,[("#d2b27a","#8a6a3a","#efd9a8"),("#9a6a3c","#5a3a1c","#c99a62")]))]; P["shirt"]=pk(c,["#4a6a9a","#3a5a8a"]); P["flush"]=0.3
@R(["adult"])
def teacher(P,c):
    tidy(P); nohat(c); P["glasses"]=pk(c,["#3b2b2b","#8a6a3a"]); P["vest"]=pk(c,["#7a5a3a","#5a6a7a","#8a3a4a"]); P["shirt"]="#f2f0ea"; P.pop("stubble",None)
@R(["senior"])
def professor(P,c):
    bald(c); c["hair"]=[wild_sides("#f0ece4","#a8a49c")]; nohat(c); tidy(P); P["suit"]="#7a6a4a"; P["shirt"]="#f4f2ec"; P["tie"]="#9a2a2a"; P["glasses"]="#3b2b2b"
@R(["adult"])
def mailman(P,c): tidy(P); c["hat"]=[ball_cap("#24305e",None,"#fff",front="#24305e")]; P["shirt"]="#6a8ac8"; P["patch"]=True
@R(["teen","young"],"m")
def pizza_guy(P,c): tidy(P); c["hat"]=[ball_cap("#c8282a",None,"#fff",front="#c8282a")]; P["shirt"]="#c8282a"; P["freckles"]=True
@R(["teen"])
def skater(P,c):
    tidy(P); col=pk(c,[("#f4e0a0","#c8a860"),("#e83aa8","#9a1a6a"),c["hc"][:2]]); c["back"]=[]; c["hair"]=[short_hair(*col)]; c["hat"]=[knit_hat("#2a2a32","#0c0c10","#55556a")] if chance(c,0.4) else []; P["stripes"]=pk(c,["#1d1d26","#c8282a"])
@R(["teen","young"],"f")
def goth(P,c):
    tidy(P); nohat(c); col=("#1a1414","#000000"); c["back"]=[bob_back(*col)]; c["hair"]=[bob_front(*col)]; P["shirt"]="#1d1d26"; P["lips"]="#4a2a4a"; P["skin"]="pale"; P["lid"]=0.3; P["brow"]="#000"
@R(["senior"],"m")
def fisher(P,c): tidy(P); c["hat"]=[kit.straw_hat]; P["stubble"]="#d8d4cc"; P["vest"]="#6a7a4a"; P["shirt"]="#c8c0a8"
@R(["adult","senior"])
def lawyer(P,c):
    tidy(P); nohat(c); P["suit"]=pk(c,["#1d1d26","#2a3048"]); P["shirt"]="#f4f2ec"; P["tie"]=pk(c,["#2a3048","#9a2a2a"]); P["mouth"]="flat"; P["lid"]=0.28
    if c["F"]: g=c["hc"]; c["back"]=[bob_back(g[0],g[1])]; c["hair"]=[bob_front(g[0],g[1])]
@R(["adult"])
def dentist(P,c): tidy(P); nohat(c); P["outfit"]="labcoat"; P["shirt"]="#a8c8e8"; P.pop("stubble",None); P["mouth"]=None
@R(["adult"],"m")
def contractor(P,c): tidy(P); c["hat"]=[hard_hat(pk(c,["#f4f4f0","#f4c430"]))]; P["vest"]="#e8d02a"; P["shirt"]="#5a5e68"; P["stache"]=c["hc"][1]
@R(["young","adult"],"m")
def musician(P,c):
    tidy(P); c["hat"]=[cowboy_hat("#3a3a3a","#151515","#6a6a6a")] if chance(c,0.5) else []; c["hair"]=[slick_hair(*c["hc"])] if not c["hat"] else c["hair"]; P["shirt"]=pk(c,["#8a3a2e","#3a5a8a"]); P["jacketstripe"]="#f2f0ea"
@R(["young","adult"],"m")
def rocker(P,c):
    longhair(c,("#1a1414","#000000")); nohat(c); tidy(P); P["outfit"]="leather"; P["shirt"]="#1d1d26"; P["goatee"]="#1a1414"; P.pop("stache",None); P["earring"]="#c8c8d0"
@R(["young","adult"],"f")
def reporter(P,c):
    tidy(P); nohat(c); col=pk(c,[("#d8b860","#9a7a2a"),c["hc"][:2]]); c["back"]=[bob_back(*col)]; c["hair"]=[bob_front(*col)]; P["suit"]=pk(c,["#2a4a8a","#c8282a"]); P["shirt"]="#f4f2ec"; P["tie"]=P["suit"]; P["lips"]="#c84a5a"
@R(["adult"],"m")
def fireman(P,c): tidy(P); nohat(c); P["shirt"]="#2a3048"; P["stache"]=pk(c,["#a8482a",c["hc"][1]]); P["patch"]=True
@R(["young","adult"])
def paramedic(P,c): tidy(P); nohat(c); P["shirt"]="#2a3048"; P["patch"]=True; P["jacketstripe"]="#e8d02a"
@R(["senior"],"m")
def mayor(P,c): bald(c); nohat(c); tidy(P); P.update(fat=True,hrx=P["hrx"]+14,jaw=-0.14,neck=74); P["suit"]="#5a5e68"; P["shirt"]="#f4f2ec"; P["tie"]="#2a4a8a"; P["mouth"]="smirk"
@R(["senior"],"f")
def librarian(P,c): tidy(P); nohat(c); g=gray(c); c["back"]=[]; c["hair"]=[kit.curly_hair(*g)]; P["glasses"]="#3b2b2b"; P["vest"]=pk(c,["#7a5aa6","#4d6b3a"]); P["shirt"]="#f2f0ea"
@R(["adult","senior"],"m")
def bowler(P,c): tidy(P); c["hair"]=[comb_over]; c["back"]=[]; nohat(c); P["shirt"]=pk(c,["#5ec4a8","#d8a030","#c8282a"]); P["jacketstripe"]="#1d1d26"
@R(["young"],"m")
def gamer(P,c): tidy(P); nohat(c); P["glasses"]="#222"; P["skin"]="pale"; P["shirt"]="#5a5e68"; P["stubble"]=c["hc"][1]; P["lid"]=0.3
@R(["young"])
def surfer(P,c): longhair(c,("#e8d08a","#a8904a")); nohat(c); tidy(P); P["shirt"]=pk(c,["#5ec4a8","#f4c430","#2ab8e8"]); P["skin"]=pk(c,["tan","olive","tan"])
@R(["senior"],"m")
def collector(P,c): tidy(P); nohat(c); g=gray(c); c["hair"]=[slick_hair(g[0],g[1],g[2])]; c["back"]=[]; P["suit"]="#4a3a2a"; P["shirt"]="#f4f2ec"; P["neckerchief"]="#9a2a5a"; P["mouth"]="smirk"; P["lid"]=0.3
@R(["young","adult"])
def mechanic(P,c):
    tidy(P); P.update(coverall=True,patch=True,shirt=pk(c,["#3a5f8a","#4d6b3a","#5a5e68"])); 
    c["hat"]=([ball_cap(pk(c,["#c8282a","#24305e"]),None,"#fff",front="#e8e8ee")] if chance(c,0.4) else [])+[grease]
@R(["young","adult"])
def racer(P,c): tidy(P); nohat(c); P["shirt"]=pk(c,["#c8282a","#24305e","#f2f0ea"]); P["jacketstripe"]=pk(c,["#f2f0ea","#f4c430"]); P["patch"]=True
@R(["adult","senior"])
def businessman(P,c): tidy(P); nohat(c); P["suit"]=pk(c,["#2a3048","#5a5e68"]); P["shirt"]="#f4f2ec"; P["tie"]=pk(c,["#9a2a2a","#2a4a8a"]); P["glasses"]=pk(c,[None,"#222"])
@R(["teen","young"])
def sport_rider(P,c): tidy(P); nohat(c); P["outfit"]="leather"; P["shirt"]=pk(c,["#c8282a","#2ab8e8","#f4c430"]); P["jacketstripe"]=P["shirt"]
@R(["young"])
def courier(P,c): tidy(P); c["hat"]=[knit_hat(*pk(c,[("#c8282a","#7a1a1a","#e86a6a"),("#2a2a32","#0c0c10","#55556a")]))]; P["outfit"]="hoodie"; P["shirt"]=pk(c,["#f4c430","#7ac83a"])
@R(["adult","senior"],"m")
def lowballer(P,c): tidy(P); P["plaid"]=pk(c,["#d8a030","#2a5a3a"]); P["shirt"]="#8a6a3a"; P["mouth"]="smirk"; P["lid"]=0.32
@R(["young"])
def newlywed(P,c): tidy(P); nohat(c); P["shirt"]=pk(c,["#f2f0ea","#a8c8e8","#e8a8c8"]); P["collar"]=c["F"]
NEW_ROLES=[r for r in ROLES if r not in ORIGINAL_ROLES]
