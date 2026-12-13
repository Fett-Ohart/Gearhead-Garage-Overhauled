import math, kit
from kit import INK
def G(f,base,dark,light=None,cx=0.4,cy=0.3): return f.grad(base,dark,light or base,cx,cy)
def police_cap(f,cx,cy,hrx,hry):
    c=[(cx-hrx-6,cy-60),(cx-hrx-26,cy-128),(cx-40,cy-168),(cx+60,cy-170),(cx+hrx+30,cy-132),(cx+hrx+8,cy-60),(cx,cy-74)]
    f.shape(c,G(f,"#24305e","#0d1430","#3d4c88"),6)
    f.shape([(cx-hrx-4,cy-74),(cx+hrx+4,cy-74),(cx+hrx+2,cy-56),(cx-hrx-2,cy-56)],"#111",5)
    f.shape([(cx-hrx+6,cy-58),(cx+hrx-6,cy-58),(cx+hrx-30,cy-32),(cx,cy-26),(cx-hrx+30,cy-32)],G(f,"#1a1a1a","#000","#555",0.5,0.2),5)
    f.shape(f.blob(cx,cy-112,20,24,8,0.02),G(f,"#e6c34a","#9a7a1c","#fff2a8"),4)
    f.line([(cx-hrx,cy-80),(cx+hrx,cy-80)],3,"#c9a93a")
def cowboy_hat(col,dark,light):
    def h(f,cx,cy,hrx,hry):
        br=[(cx-190,cy-110),(cx-150,cy-60),(cx-60,cy-44),(cx+60,cy-44),(cx+150,cy-60),(cx+192,cy-112),(cx+150,cy-84),(cx+60,cy-80),(cx-60,cy-80),(cx-150,cy-84)]
        f.shape(br,G(f,col,dark,light,0.5,0.2),6)
        cr=[(cx-96,cy-74),(cx-104,cy-150),(cx-70,cy-196),(cx-20,cy-180),(cx,cy-160),(cx+20,cy-180),(cx+70,cy-196),(cx+104,cy-150),(cx+96,cy-74),(cx,cy-66)]
        f.shape(cr,G(f,col,dark,light),6)
        f.line([(cx-10,cy-170),(cx,cy-120)],3.5,dark)
        f.shape([(cx-98,cy-84),(cx+98,cy-84),(cx+100,cy-104),(cx-100,cy-104)],dark,4)
    return h
def ranger_hat(f,cx,cy,hrx,hry):
    f.shape(f.blob(cx,cy-70,190,30,18,0.02),G(f,"#b59a62","#7a6236","#d9c28c",0.5,0.2),6)
    cr=[(cx-90,cy-76),(cx-80,cy-150),(cx-30,cy-196),(cx,cy-176),(cx+30,cy-196),(cx+80,cy-150),(cx+90,cy-76),(cx,cy-70)]
    f.shape(cr,G(f,"#b59a62","#7a6236","#d9c28c"),6)
    f.shape([(cx-90,cy-80),(cx+90,cy-80),(cx+88,cy-98),(cx-88,cy-98)],"#4a3a22",4)
    f.line([(cx-30,cy-186),(cx-40,cy-140)],3,"#7a6236"); f.line([(cx+30,cy-186),(cx+40,cy-140)],3,"#7a6236")
def ball_cap(col,txt=None,txtcol="#fff",front="#e8e8ee"):
    def h(f,cx,cy,hrx,hry):
        d=[(cx-hrx-4,cy-50),(cx-hrx,cy-120),(cx-50,cy-170),(cx+40,cy-172),(cx+hrx+4,cy-120),(cx+hrx+6,cy-50),(cx,cy-64)]
        f.shape(d,G(f,col,"#5a0e0e" if col.startswith("#c") else "#222","#ff8a7a" if col.startswith("#c") else col),6)
        f.shape([(cx+10,cy-160),(cx+hrx,cy-120),(cx+hrx+6,cy-62),(cx+20,cy-70)],front,5)
        if txt: f.out.append(f'<text x="{cx+50}" y="{cy-104}" font-family="Arial Black,Arial" font-weight="900" font-size="34" fill="{txtcol}" text-anchor="middle" transform="rotate(8 {cx+50} {cy-96})">{txt}</text>' if kit.Face.mode!="line" else "")
        f.shape([(cx-hrx-10,cy-58),(cx+hrx+20,cy-62),(cx+hrx+70,cy-40),(cx+40,cy-30),(cx-hrx+10,cy-38)],G(f,col,"#3a0808" if col.startswith("#c") else "#111"),6)
    return h
def knit_hat(col,dark,light):
    def h(f,cx,cy,hrx,hry):
        d=[(cx-hrx-14,cy-36),(cx-hrx-16,cy-110),(cx-60,cy-180),(cx+30,cy-188),(cx+hrx+20,cy-120),(cx+hrx+14,cy-36),(cx,cy-56)]
        f.shape(d,G(f,col,dark,light),6)
        for i in range(9):
            x=cx-hrx+i*(2*hrx/8); f.line([(x,cy-60),(x+(x-cx)*0.1,cy-150+abs(x-cx)*0.5)],2.5,dark)
    return h
def bandana_grey(f,cx,cy,hrx,hry):
    f.shape([(cx-hrx-4,cy-34),(cx-hrx+2,cy-110),(cx-50,cy-150),(cx+20,cy-158),(cx+90,cy-128),(cx+hrx+6,cy-60),(cx+hrx+4,cy-34),(cx,cy-58)],G(f,"#7d7f88","#3c3e46","#b4b6c0"),6)
    f.shape([(cx-hrx,cy-60),(cx-hrx-46,cy-40),(cx-hrx-36,cy-4),(cx-hrx+4,cy-30)],"#5c5e66",5)
    f.line([(cx-60,cy-120),(cx+40,cy-130)],3,"#3c3e46"); f.line([(cx-80,cy-90),(cx+80,cy-100)],3,"#3c3e46")
def short_hair(col,dark):
    def h(f,cx,cy,hrx,hry):
        pts=[(cx-hrx-2,cy-20),(cx-hrx-6,cy-90),(cx-70,cy-140),(cx,cy-152),(cx+70,cy-140),(cx+hrx+6,cy-90),(cx+hrx+2,cy-20),(cx+hrx-14,cy-60),(cx+40,cy-92),(cx-10,cy-84),(cx-60,cy-92),(cx-hrx+14,cy-60)]
        f.shape(pts,G(f,col,dark),5)
        for i in range(14): x=cx-80+i*12; f.line([(x,cy-92+abs(x-cx)*0.25),(x+5,cy-120+abs(x-cx)*0.1)],2,dark)
    return h
def slick_hair(col,dark,light):
    def h(f,cx,cy,hrx,hry):
        pts=[(cx-hrx,cy-20),(cx-hrx-4,cy-100),(cx-60,cy-158),(cx+30,cy-170),(cx+hrx+10,cy-140),(cx+hrx+4,cy-30),(cx+hrx-14,cy-80),(cx+60,cy-104),(cx-20,cy-96),(cx-hrx+16,cy-70)]
        f.shape(pts,G(f,col,dark,light),5)
        for k in range(5): f.shape([(cx-60+k*34,cy-150+k*2),(cx-20+k*34,cy-196+k*6),(cx-4+k*34,cy-146)],G(f,col,dark,light),4)
        for k in (0,1,2): f.line([(cx-70+k*20,cy-110),(cx+k*20,cy-150),(cx+70+k*10,cy-140)],3,dark)
    return h
def comb_over(f,cx,cy,hrx,hry):
    for sg in (-1,1): f.shape([(cx+sg*(hrx+4),cy-50),(cx+sg*(hrx-2),cy+4),(cx+sg*(hrx-20),cy-10),(cx+sg*(hrx-26),cy-60)],G(f,"#8a8378","#5a544a"),4)
    for k in range(3): f.line([(cx-hrx+16,cy-68-k*12),(cx,cy-112-k*8),(cx+hrx-30,cy-96-k*10)],3,"#6a6458")
def ponytail_back(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx+hrx-20,cy-90),(cx+hrx+40,cy-60),(cx+hrx+50,cy+40),(cx+hrx+30,cy+110),(cx+hrx+10,cy+40),(cx+hrx-10,cy-20)],G(f,col,dark),5)
    return h
def ponytail_front(col,dark):
    def h(f,cx,cy,hrx,hry):
        pts=[(cx-hrx-2,cy-10),(cx-hrx-6,cy-96),(cx-60,cy-150),(cx+20,cy-158),(cx+hrx+6,cy-110),(cx+hrx+2,cy-20),(cx+hrx-14,cy-76),(cx+50,cy-100),(cx-30,cy-60),(cx-60,cy-90),(cx-hrx+12,cy-50)]
        f.shape(pts,G(f,col,dark),5)
        for k in range(7): x=cx-72+k*22; f.line([(x,cy-146+abs(x-cx)*0.2),(x+6,cy-124+abs(x-cx)*0.1)],2.2,dark)
        f.shape(f.blob(cx+hrx+8,cy-74,14,12,8,0.05),"#c8364a",4)
    return h
def bob_back(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-26,cy+70),(cx-hrx-30,cy-80),(cx-60,cy-160),(cx+60,cy-160),(cx+hrx+30,cy-80),(cx+hrx+26,cy+70),(cx,cy+60)],G(f,col,dark),5)
    return h
def bob_front(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-10,cy-30),(cx-hrx,cy-110),(cx-50,cy-158),(cx+50,cy-158),(cx+hrx,cy-110),(cx+hrx+10,cy-30),(cx+hrx-20,cy-60),(cx+30,cy-52),(cx,cy-64),(cx-40,cy-50),(cx-hrx+20,cy-60)],G(f,col,dark),5)
        for x in range(-80,90,18): f.line([(cx+x,cy-146+abs(x)*0.1),(cx+x*1.05,cy-100),(cx+x*1.1,cy-60)],2.2,dark)
        for sg in (-1,1):
            for k in range(4): f.line([(cx+sg*(hrx+6+k*6),cy-60),(cx+sg*(hrx+12+k*6),cy+0),(cx+sg*(hrx+8+k*6),cy+60)],2,dark)
    return h
def braid_back(f,cx,cy,hrx,hry):
    for i in range(5): f.shape(f.blob(cx-hrx+6,cy+20+i*28,16,18,8,0.05),G(f,"#cfcac0","#8f8a80"),4)
def stubble(col):
    def h(f,cx,cy,hrx,hry): pass
    return h
def grease(f,cx,cy,hrx,hry):
    f.ell(cx-70,cy+50,18,8,f.soft("#3a3028",0.7))
def race_helmet(col,stripe):
    def h(f,cx,cy,hrx,hry):
        sh=[(cx-hrx-20,cy+60),(cx-hrx-26,cy-60),(cx-80,cy-170),(cx,cy-190),(cx+80,cy-170),(cx+hrx+26,cy-60),(cx+hrx+20,cy+60),(cx+hrx-8,cy+64),(cx+hrx-10,cy-30),(cx+60,cy-62),(cx-60,cy-62),(cx-hrx+10,cy-30),(cx-hrx+8,cy+64)]
        f.shape(sh,G(f,col,"#5a0808","#ff9a8a"),6)
        f.shape([(cx-20,cy-188),(cx+20,cy-188),(cx+16,cy-64),(cx-16,cy-64)],stripe,4)
        f.shape([(cx-hrx+6,cy-62),(cx-60,cy-104),(cx+60,cy-104),(cx+hrx-6,cy-62),(cx+60,cy-74),(cx-60,cy-74)],G(f,"#2a3a4a","#0a1016","#7a9ab0",0.3,0.2),5)
        f.line([(cx-40,cy-96),(cx-10,cy-98)],4,"#ffffff")
        for sg in (-1,1): f.line([(cx+sg*(hrx-2),cy+60),(cx+sg*60,cy+hry-6),(cx,cy+hry+6)],4)
    return h
def flat_cap(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-8,cy-66),(cx-hrx,cy-120),(cx-30,cy-150),(cx+70,cy-140),(cx+hrx+14,cy-100),(cx+hrx+8,cy-66),(cx,cy-74)],G(f,col,dark),6)
        f.shape([(cx-hrx+10,cy-70),(cx+hrx-10,cy-70),(cx+hrx-30,cy-50),(cx-hrx+30,cy-50)],dark,5)
        for i in range(6): f.line([(cx-80+i*30,cy-80),(cx-70+i*30,cy-130)],2,dark)
    return h
def grease(f,cx,cy,hrx,hry):
    for (x,y,w,a) in [(cx+58,cy+40,30,-0.3),(cx-52,cy-48,20,0.2)]:
        pts=[(x-w,y-3),(x-w*0.3,y-7),(x+w*0.5,y-5),(x+w,y-1),(x+w*0.4,y+5),(x-w*0.5,y+6)]
        ca,sa=math.cos(a),math.sin(a); pts=[(x+(px-x)*ca-(py-y)*sa,y+(px-x)*sa+(py-y)*ca) for px,py in pts]
        f.shape(pts,"#3b342e",0,extra='opacity="0.72"')
CH=dict(kit.CH)
CH.update({
 "cop":dict(nosetype="long",nose=30,mouth="flat",skin="light",shirt="#24305e",shades=True,stubble="#3b2a22",jaw=0.12,hry=128,mouthy=94,front=[police_cap],earring=None),
 "granny":dict(eyescale=1.1,mouth="flat",skin="dark",shirt="#6e5a8c",collar=True,old=True,female=True,lips="#7a3a4a",lid=0.4,nose=24,hrx=104,hry=126,jaw=0.1,brow="#2a1a12",broww=5,earring="#e0b84a",front=[knit_hat("#b7a6d6","#6e5f92","#e4dbf5")],look=-3),
 "cowboy":dict(nosetype="long",mouth="smirk",skin="light",shirt="#8a3a2e",plaid="#2a2a2a",stubble="#5a4030",lid=0.5,browtilt=-8,broww=9,nose=28,jaw=0.1,front=[cowboy_hat("#9a6a3c","#5a3a1c","#c99a62")],look=7),
 "biker2":dict(skin="light",shirt="#f2f0ea",vest="#222024",stache="#151010",stubble="#3b2a22",lid=0.55,nose=30,hrx=114,jaw=0.1,neck=60,brow="#151010",broww=10,front=[bandana_grey],earring="#d8c060",look=-5),
 "fatboy":dict(nosetype="button",eyescale=0.85,pupil=4.5,mouth="o",skin="pale",shirt="#7f9cc7",fat=True,hrx=130,hry=124,jaw=-0.12,lid=0.15,nose=20,mouthw=18,eyesep=36,neck=70,front=[ball_cap("#c8282a","US","#24305e")],look=2),
 "burglar":dict(eyescale=1.25,eyetall=1.1,pupil=5,mouth="teeth",skin="light",shirt="#1d1d26",mask="#24243a",lid=0.0,nose=24,look=-9,front=[]),
 "mechanic":dict(nosetype="button",mouth="smirk",eyescale=1.1,skin="olive",shirt="#3a5f8a",patch=True,female=True,lips="#b5606a",lid=0.3,nose=20,mouthw=22,hrx=100,hry=126,jaw=0.28,neck=42,brow="#3a2418",broww=6,back=[ponytail_back("#5a3420","#2e1a0e")],front=[ponytail_front("#5a3420","#2e1a0e")]),
 "racer":dict(nosetype="long",mouth="smirk",skin="light",shirt="#c8282a",jacketstripe="#f4f2ec",lid=0.3,nose=22,jaw=0.25,brow="#b08a3a",broww=7,browtilt=-4,front=[slick_hair("#e8c868","#a0802e","#fff0b0")],look=5),
 "businessman":dict(eyescale=0.85,pupil=4.5,mouth="flat",skin="pale",shirt="#f4f2ec",suit="#5a5e68",tie="#9a2a2a",glasses="#222",fat=True,hrx=120,jaw=-0.05,lid=0.3,nose=26,front=[comb_over]),
 "scooter":dict(nosetype="button",eyescale=1.15,pupil=6,skin="dark",shirt="#5ec4a8",female=True,lips="#a8485a",lid=0.25,nose=20,mouthw=20,hrx=98,hry=122,jaw=0.3,neck=40,brow="#151010",broww=6,earring="#e8c84a",back=[bob_back("#1a1414","#000")],front=[bob_front("#1a1414","#000")],look=-4),
 "rancher":dict(nosetype="long",mouth="flat",skin="light",shirt="#4a6a9a",old=True,female=True,lips="#a0505a",lid=0.35,nose=22,mouthw=20,hrx=102,jaw=0.22,neck=42,brow="#9a948a",broww=5,back=[braid_back],front=[cowboy_hat("#d2b27a","#8a6a3a","#efd9a8")]),
 "ranger":dict(eyescale=0.95,mouth="flat",skin="dark",shirt="#8a8a5a",stache="#151010",lid=0.3,nose=26,jaw=0.15,brow="#151010",broww=8,front=[ranger_hat]),
})
# round 2 expression tweaks
for k,v in {"cop":dict(lidtilt=-3),"cowboy":dict(lidtilt=-5),"biker2":dict(lidtilt=-3),"granny":dict(lidtilt=3),"rancher":dict(lidtilt=2),"businessman":dict(lidtilt=3),"scooter":dict(lid=0.18),"racer":dict(lidtilt=-4,lid=0.25),"mechanic":dict(lid=0.22),"fatboy":dict(lid=0.12),"ranger":dict(lid=0.25),"farmer":dict(lidtilt=2),"grandma":dict(lid=0.2),"biker":dict(lidtilt=-4)}.items():
    CH[k]=dict(CH[k],**v)

CH["racer"]=dict(CH["racer"],front=[race_helmet("#c8282a","#f4f2ec")])
CH.update({
 "burglar_a":dict(skin="light",shirt="#f4f2ec",stripes="#1d1d26",domino="#151518",stubble="#3b2a22",lid=0.3,eyescale=1.15,nose=30,nosetype="long",mouth="smirk",look=-8,front=[knit_hat("#2a2a32","#0c0c10","#55556a")]),
 "burglar_b":dict(skin="tan",shirt="#2a2a32",shades=True,stubble="#3b2a22",nose=28,mouth="teeth",jaw=0.15,front=[ball_cap("#222228",None,front="#333340")]),
 "burglar_c":dict(skin="olive",shirt="#3a3a48",mask="#2f3a2a",eyescale=1.2,pupil=5,lid=0.0,mouth="o",look=9,lookv=-2,nose=24,front=[]),
 "mechanic_a":dict(skin="light",shirt="#3a5f8a",patch=True,stubble="#4a3626",lid=0.3,nose=28,mouth="smirk",front=[grease,ball_cap("#5a5f68","GG","#f4c430",front="#d8d8de")]),
 "mechanic_b":dict(skin="tan",shirt="#4d6b3a",patch=True,female=True,lips="#9a4a52",neckerchief="#c8364a",lid=0.22,nose=20,nosetype="button",mouthw=22,hrx=100,hry=124,jaw=0.28,neck=42,brow="#2a1a12",broww=6,eyescale=1.1,front=[grease,short_hair("#2a1a12","#0e0806")]),
 "mechanic_c":dict(skin="pale",shirt="#7a4a2a",patch=True,old=True,stache="#d8d4cc",brow="#cfcac0",broww=8,lid=0.35,nose=30,front=[flat_cap("#6a6a5a","#3a3a2e")]),
})

# round 3 fixes
CH["burglar_b"]=dict(CH["burglar_b"],mouth="flat")
CH["burglar_a"]=dict(CH["burglar_a"],eyescale=1.0,lid=0.25,look=-6)
CH["racer"]=dict(CH["racer"],lidtilt=0,lid=0.2,look=3)
for k in ("mechanic_a","mechanic_b","mechanic_c"): CH[k]=dict(CH[k],coverall=True)
CH["mechanic_a"]["front"]=[grease]+[x for x in CH["mechanic_a"]["front"] if x is not grease]
CH["mechanic_c"]["front"]=[grease]+CH["mechanic_c"]["front"]

CH["racer"]=dict(CH["racer"],lid=0.08,lidtilt=0,browtilt=2,look=2,brow="#b08a3a",broww=6)
