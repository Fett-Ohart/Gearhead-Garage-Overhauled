import random, kit, cast, parts2
from cast import *
from parts2 import *
kit.SK.setdefault("deep",("#6a3f28","#3e2416","#86563a"))
SKINS=["pale","light","light","light","tan","tan","olive","dark","deep"]
HAIR_YOUNG=[("#1a1414","#000000","#4a3a3a"),("#4a2e1c","#24160c","#7a5a3c"),("#7a5230","#4a2e16","#a87a50"),("#d8b860","#9a7a2a","#f4e0a0"),("#a8482a","#6a2814","#d8784a"),("#2e1e14","#140c06","#5a4030")]
HAIR_OLD=[("#cfcac0","#8f8a80","#f0ece4"),("#9a948a","#6a645a","#c4beb4"),("#e8e6e0","#a8a49c","#ffffff")]
SHIRTS=["#3756a8","#8a3a2e","#4d6b3a","#7a5aa6","#c8282a","#2a7a8a","#d8a030","#5a5e68","#3a3a48","#a85a7a","#6a8a3a","#f2f0ea","#2a4a7a","#8a6a3a","#5ec4a8","#d86a3a"]
LIPS=["#b5606a","#a8485a","#c84a5a","#9a4a52","#b87070","#8a3a4a"]
HATCOL=["#c8282a","#24305e","#2a6a3a","#222228","#d8a030","#5a5f68","#6a3a7a","#e8e8ee"]
M_FIRST={"teen":["Tyler","Josh","Kevin","Ryan","Derek","Brandon","Cody","Jamal","Luis","Trevor","Dustin","Marcus"],
 "young":["Mike","Chris","Jason","Eric","Danny","Andre","Tony","Matt","Steve","Carlos","Brian","Shawn"],
 "adult":["Gary","Dave","Rick","Bill","Doug","Frank","Ray","Larry","Hector","Wayne","Curtis","Dale"],
 "senior":["Harold","Walt","Earl","Clyde","Vern","Herb","Floyd","Roy","Otis","Chester","Elmer","Gus"]}
F_FIRST={"teen":["Ashley","Brittany","Kayla","Jess","Tiffany","Megan","Keisha","Amber","Lindsay","Maria","Courtney","Erin"],
 "young":["Nicole","Amy","Rachel","Lisa","Tanya","Monica","Stacy","Heather","Gina","Dana","Rosa","Kim"],
 "adult":["Linda","Karen","Debbie","Brenda","Sharon","Donna","Pam","Carol","Denise","Gloria","Teresa","Joyce"],
 "senior":["Edna","Mabel","Dot","Hazel","Irma","Bev","Ruth","Opal","Lorraine","Agnes","Viola","Marge"]}
LAST=["Miller","Pruitt","Dawson","Kowalski","Reyes","Hollis","Booker","Nguyen","Fenton","Grady","Ochoa","Tate","Whitlock","Barnes","Calloway","Dubois","Easley","Fontaine","Gibbs","Hargrove","Ingram","Jarvis","Kemp","Lund","Mayfield","Novak","Overby","Pike","Quinlan","Rourke","Stamper","Toliver","Underwood","Vance","Wilder","Yates","Zeller","Castillo","Haney","Mercer","Purdy","Sutter","Tran","Washington","Bradley","Cobb","Delgado","Esposito","Fisk","Garza"]
def pick(r,xs): return xs[r.randrange(len(xs))]
def random_person(seed, sex=None, age=None, role=None):
    import roles as RL
    r=random.Random(seed)
    spec=RL.ROLES.get(role) if role else None
    if spec:
        sex=sex or pick(r,spec.get("sex","mf")); age=age or pick(r,spec.get("ages",["young","adult","senior"]))
    sex=sex or pick(r,"mf"); age=age or pick(r,["teen","young","young","adult","adult","adult","senior","senior"])
    F=sex=="f"; old=age=="senior"; teen=age=="teen"
    skin=pick(r,SKINS); hc=pick(r,HAIR_OLD if old else HAIR_YOUNG)
    if age=="adult" and r.random()<0.3: hc=pick(r,HAIR_OLD[1:2]+HAIR_YOUNG)
    P=dict(skin=skin,shirt=pick(r,SHIRTS),female=F,old=old,
        hrx=r.randint(96,106) if F else r.randint(104,124), hry=r.randint(118,128) if F else r.randint(122,134),
        jaw=r.uniform(0.22,0.32) if F else r.uniform(-0.08,0.24), nosetype=pick(r,["bulb","bulb","long","button"] if not F else ["button","button","long","bulb"]),
        nose=r.randint(18,23) if F else r.randint(22,32), eyescale=r.uniform(0.92,1.15), lid=r.uniform(0.04,0.26), lidtilt=r.uniform(-1.5,2.5),
        look=r.choice([-6,-4,-2,2,4,6]), mouth=pick(r,[None,"flat","smirk",None]), mouthw=r.randint(19,24) if F else r.randint(24,32),
        brow=hc[1] if not old else hc[0], broww=r.randint(5,7) if F else r.randint(7,10), browtilt=r.randint(-3,2), neck=r.randint(38,46) if F else r.randint(46,66))
    if teen: P.update(young=True,hrx=P["hrx"]-10, hry=P["hry"]-12, jaw=0.32, nosetype="button", nose=r.randint(15,19), eyescale=r.uniform(1.15,1.3), pupil=6.5,
                      lid=r.uniform(0.0,0.12), lidtilt=0, mouthw=P["mouthw"]-6, neck=P["neck"]-8, broww=P["broww"]-2, browtilt=r.randint(-2,0), blush=0.55,
                      freckles=r.random()<0.35, shirt=pick(r,["#e8402a","#2ab8e8","#7ac83a","#f4c430","#c83aa8","#3a58e8","#f2f0ea","#1d1d26"]))
    if not F and r.random()<0.15 and not teen: P.update(fat=True,hrx=P["hrx"]+12,jaw=-0.1)
    if F: P["lips"]=pick(r,LIPS) if r.random()<0.75 else None
    back=[]; front=[]; hat=[]
    # hair
    if F:
        style=pick(r,["bob","ponytail","short"] + (["curls","braid","curls"] if old else ["bob","ponytail"]))
        if style=="bob": back.append(bob_back(hc[0],hc[1])); front.append(bob_front(hc[0],hc[1]))
        elif style=="ponytail": back.append(ponytail_back(hc[0],hc[1])); front.append(ponytail_front(hc[0],hc[1]))
        elif style=="short": front.append(short_hair(hc[0],hc[1]))
        elif style=="braid": back.append(braid_back); front.append(short_hair(hc[0],hc[1]))
        else: front.append(kit.granny_hair if hc in HAIR_OLD else short_hair(hc[0],hc[1]))
    else:
        style=pick(r,["short","short","slick"]+(["bald"] if not teen else ["short"])+(["combover","bald"] if age in("adult","senior") else ["slick"]))
        if style=="short": front.append(short_hair(hc[0],hc[1]))
        elif style=="slick": front.append(slick_hair(hc[0],hc[1],hc[2]))
        elif style=="combover": front.append(comb_over)
    # facial hair
    if not F and not teen:
        fh=r.random()
        if fh<0.2: P["stubble"]=hc[1] if not old else "#8a847a"
        elif fh<0.38: P["stache"]=hc[0] if old else hc[1]
        elif fh<0.5: P["stache"]=hc[1]; P["goatee"]=hc[1]
        elif fh<0.6 and old: P["beard"]=hc[0]
    # hat
    if r.random()<(0.35 if F else 0.5):
        hcol=pick(r,HATCOL)
        h=pick(r,["cap","cap","cowboy","flat","knit","straw","bandana"] if not F else ["cap","knit","straw","cowboy"])
        if h=="cap": hat.append(ball_cap(hcol,None,front=pick(r,["#e8e8ee",hcol])))
        elif h=="cowboy": hat.append(cowboy_hat(*pick(r,[("#9a6a3c","#5a3a1c","#c99a62"),("#d2b27a","#8a6a3a","#efd9a8"),("#3a3a3a","#151515","#6a6a6a")])))
        elif h=="flat": hat.append(flat_cap(pick(r,["#6a6a5a","#5a4a3a","#4a5a6a"]),"#2e2e26"))
        elif h=="knit": hat.append(knit_hat(hcol,"#151515",hcol))
        elif h=="straw": hat.append(kit.straw_hat)
        elif h=="bandana": hat.append(kit.bandana)
    # glasses / earrings / clothes
    if r.random()<(0.3 if old else 0.1): P["glasses"]=pick(r,["#222","#3b2b2b","#8a6a3a","#5a5a6a"])
    if F and r.random()<0.6: P["earring"]=pick(r,["#e0b84a","#e9e6f5","#d8c060"])
    cl=r.random()
    if cl<0.18: P["plaid"]=pick(r,["#c63b3b","#2a2a2a","#2a5a3a","#d8a030"])
    elif cl<0.28: P["stripes"]=pick(r,["#1d1d26","#f4f2ec","#c8282a"])
    elif cl<0.36 and not F and not teen: P["vest"]="#222024"; P["shirt"]="#f2f0ea"
    elif cl<0.44 and age in ("adult","senior"): P["suit"]=pick(r,["#5a5e68","#2a3048","#4a3a2a"]); P["shirt"]="#f4f2ec"; P["tie"]=pick(r,["#9a2a2a","#2a4a8a","#3a6a3a"])
    elif cl<0.50 and F and old: P["collar"]=True
    elif cl<0.56 and not teen: P["coverall"]=True; P["patch"]=True
    P["haircol"]=hc[0]
    ctx=dict(r=r,F=F,age=age,hc=hc,old=old,teen=teen,back=back,hair=front,hat=hat)
    if spec: spec["fn"](P,ctx)
    P["back"]=ctx["back"]; P["front"]=ctx["hair"]+ctx["hat"]
    first=pick(r,(F_FIRST if F else M_FIRST)[age]); last=pick(r,LAST)
    return dict(name=f"{first} {last}",sex=sex,age=age,role=role,recipe=P)
