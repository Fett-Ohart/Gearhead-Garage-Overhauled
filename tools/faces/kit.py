import math, random, cairosvg, sys
INK="#151010"
def cr(pts, closed=True):
    n=len(pts); d=f"M{pts[0][0]:.1f},{pts[0][1]:.1f}"
    rng = range(n) if closed else range(n-1)
    for i in rng:
        p0=pts[(i-1)%n] if closed or i>0 else pts[0]; p1=pts[i]; p2=pts[(i+1)%n]
        p3=pts[(i+2)%n] if closed or i+2<n else pts[-1]
        c1=(p1[0]+(p2[0]-p0[0])/6,p1[1]+(p2[1]-p0[1])/6); c2=(p2[0]-(p3[0]-p1[0])/6,p2[1]-(p3[1]-p1[1])/6)
        d+=f" C{c1[0]:.1f},{c1[1]:.1f} {c2[0]:.1f},{c2[1]:.1f} {p2[0]:.1f},{p2[1]:.1f}"
    return d+(" Z" if closed else "")
class Face:
    def __init__(s, seed): s.r=random.Random(seed); s.defs=[]; s.out=[]; s.gid=0
    def j(s,a=3): return s.r.uniform(-a,a)
    def blob(s,cx,cy,rx,ry,n=14,wob=0.04,rot=0,jaw=0.0,top=0.0):
        pts=[]
        for i in range(n):
            t=2*math.pi*i/n; k=1+s.r.uniform(-wob,wob)
            sx=1-(jaw*max(0,math.sin(t))**1.5)-(top*max(0,-math.sin(t))**2)
            x=rx*math.cos(t)*k*sx; y=ry*math.sin(t)*k
            c,sn=math.cos(rot),math.sin(rot)
            pts.append((cx+x*c-y*sn, cy+x*sn+y*c))
        return pts
    def grad(s,base,dark,light=None,cx=0.42,cy=0.35,r=0.75):
        s.gid+=1; g=f"g{s.gid}"; light=light or base
        s.defs.append(f'<radialGradient id="{g}" cx="{cx}" cy="{cy}" r="{r}"><stop offset="0" stop-color="{light}"/><stop offset="0.55" stop-color="{base}"/><stop offset="1" stop-color="{dark}"/></radialGradient>')
        return f"url(#{g})"
    def soft(s,color,op=0.6):
        s.gid+=1; g=f"g{s.gid}"
        s.defs.append(f'<radialGradient id="{g}"><stop offset="0" stop-color="{color}" stop-opacity="{op}"/><stop offset="1" stop-color="{color}" stop-opacity="0"/></radialGradient>')
        return f"url(#{g})"
    mode="all"; layer=None; crisp=False
    def skip(s): return (Face.layer=="noeyes" and s.crisp) or (Face.layer=="eyesonly" and not s.crisp)
    def path(s,d,fill="none",w=6,stroke=INK,extra=""):
        if s.skip(): return
        if Face.mode=="fill": stroke="none"
        if Face.mode=="line": fill="none"
        s.out.append(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round" {extra}/>')
    def shape(s,pts,fill,w=6,closed=True,extra=""): s.path(cr(pts,closed),fill if closed else "none",w,extra=extra)
    def line(s,pts,w=5,stroke=INK): s.path(cr(pts,False),"none",w,stroke)
    def ell(s,cx,cy,rx,ry,fill,op=1):
        if s.skip(): return
        if Face.mode=="line" and fill!=INK: return
        if Face.mode=="fill" and fill==INK: return
        s.out.append(f'<ellipse cx="{cx}" cy="{cy}" rx="{rx}" ry="{ry}" fill="{fill}" opacity="{op}"/>')
    def clip(s,pts):
        s.gid+=1; c=f"c{s.gid}"; s.defs.append(f'<clipPath id="{c}"><path d="{cr(pts)}"/></clipPath>'); return c
    def group(s,clipid): s.out.append(f'<g clip-path="url(#{clipid})">')
    def end(s): s.out.append('</g>')
    def svg(s,W=400): return f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{W}" viewBox="0 0 400 400"><defs>{"".join(s.defs)}</defs>{'<rect width="400" height="400" fill="white"/>' if Face.mode!='line' and Face.layer!='eyesonly' else ''}{"".join(s.out)}</svg>'

SK={"dark":("#8f5b3b","#5a3420","#b07a52"),"olive":("#d6a87e","#a07450","#e9c49c"),"light":("#f2c9a0","#c98f63","#fbe2c6"),"pale":("#f4d6c2","#c99b86","#fff0e4"),"tan":("#d9a274","#a26a42","#ecbf94")}
MOODS={
 "angry":dict(lid=0.3,lidtilt=-7,browmode="v",mood_mouth="clench",flush=0.55,steam=True,look=0),
 "worried":dict(lid=0.05,lidtilt=4,eyescale=1.08,pupil=4.5,browmode="upstrong",mood_mouth="grimace",sweat=True,look=-5),
 "embarrassed":dict(lid=0.3,browmode="up",mood_mouth="sheepish",blush=1.0,flushpink=0.4,look=-10,lookv=5,sweat1=True),
 "excited":dict(lid=0.0,eyescale=1.15,pupil=6.5,browmode="high",mood_mouth="bigopen"),
 "sad":dict(lid=0.4,lidtilt=6,browmode="up",mood_mouth="frownarc",look=0,lookv=4),
 "smug":dict(lid=0.5,lidtilt=0,browmode="relaxed",mood_mouth="pleased",look=0),
 "panicked":dict(lid=0.0,eyescale=1.2,pupil=3.0,browmode="up",mood_mouth="eek",sweat=True,sweat3=True,shake=True,look=0),
 "shocked":dict(lid=0.0,eyescale=1.2,pupil=4,browmode="high",mood_mouth="tallo",look=0),
 "shifty":dict(lid=0.45,lidtilt=-2,browmode="oneup",mood_mouth="smirk2",look=-11),
 "tears":dict(lid=0.3,browmode="up",tears=True,mood_mouth="bigopen"),
 "exhausted":dict(lid=0.48,lidtilt=4,browmode="up",mood_mouth="flat2",bags=True,look=0,lookv=7),
 "unimpressed":dict(lid=0.42,browmode="oneup",mood_mouth="flat2",look=-6,lookv=5),
 "crying":dict(browmode="upstrong",eyesclosed=True,tears=True,bigtears=True,mood_mouth="wail",flushpink=0.15,blush=0.8),
 "starstruck":dict(lid=0.0,eyescale=1.15,stars=True,browmode="high",mood_mouth="bigopen"),
}
def build(ch, happy, seed=7):
    mood=happy if isinstance(happy,str) else ("happy" if happy else "neutral")
    P=dict(ch); P.update(MOODS.get(mood,{}))
    if P.get("mask") and mood not in ("happy","neutral"): P["mood_mouth"]=P.get("mood_mouth"); P.pop("flush",None)
    happy = mood in ("happy","tears")
    f=Face(seed); sk=SK[P["skin"]]; cx,cy=200,200; f.hair=P.get("haircol","#e9e6df")
    hrx,hry=P.get("hrx",108),P.get("hry",132)
    # body
    body=[(-10,400),(30,345),(110,322),(cx,318),(290,322),(370,345),(410,400)]
    f.shape(body+[(410,420),(-10,420)],P["shirt"])
    if P.get("plaid") and Face.mode!="line":
        cl=f.clip(body+[(410,420),(-10,420)]); f.group(cl)
        for x in range(-20,420,34): f.out.append(f'<rect x="{x}" y="300" width="12" height="120" fill="{P["plaid"]}" opacity="0.55"/>')
        for y in range(318,420,30): f.out.append(f'<rect x="-20" y="{y}" width="440" height="10" fill="{P["plaid"]}" opacity="0.45"/>')
        for x in range(-20,420,34): f.out.append(f'<rect x="{x+20}" y="300" width="3" height="120" fill="#fff" opacity="0.5"/>')
        f.end(); f.shape(body+[(410,420),(-10,420)],"none")
    if P.get("vest"):
        f.shape([(-10,400),(30,345),(118,322),(150,335),(165,400)],P["vest"]); f.shape([(410,400),(370,345),(282,322),(250,335),(235,400)],P["vest"])
        f.line([(120,330),(140,372),(150,400)],3,"#555"); f.line([(280,330),(260,372),(250,400)],3,"#555")
    top=P.get("outfit")
    if top=="labcoat":
        f.shape([(-10,400),(30,345),(140,320),(176,400)],"#f4f4f0"); f.shape([(410,400),(370,345),(260,320),(224,400)],"#f4f4f0")
        f.line([(140,322),(166,360),(160,400)],4); f.line([(260,322),(234,360),(240,400)],4)
    elif top=="leather":
        f.shape([(-10,400),(30,345),(130,320),(172,400)],"#1c1a1e"); f.shape([(410,400),(370,345),(270,320),(228,400)],"#1c1a1e")
        f.shape([(130,320),(158,352),(148,372),(120,334)],"#2a282e",4); f.shape([(270,320),(242,352),(252,372),(280,334)],"#2a282e",4)
        f.line([(60,350),(80,345)],3,"#6a6a72"); f.line([(340,350),(320,345)],3,"#6a6a72")
    elif top=="hoodie":
        f.shape([(110,324),(cx,312),(290,324),(300,342),(cx,334),(100,342)],P["shirt"],5)
        f.line([(cx-22,336),(cx-26,380)],3.5,"#f2f0ea"); f.line([(cx+22,336),(cx+26,380)],3.5,"#f2f0ea")
    elif top=="clerical":
        f.shape([(cx-14,326),(cx+14,326),(cx+12,342),(cx-12,342)],"#ffffff",4)
    elif top=="scrubs":
        f.shape([(cx-46,322),(cx,372),(cx+46,322),(cx,338)],"#00000033",0); f.line([(cx-46,322),(cx,372),(cx+46,322)],4)
    elif top=="chef":
        f.shape([(-10,400),(30,345),(110,322),(cx,318),(290,322),(370,345),(410,400)],"#f8f8f4")
        for y in (350,380): f.ell(cx+40,y,5,5,INK); f.ell(cx-40,y,5,5,INK)
        f.shape([(cx-60,320),(cx+60,320),(cx+56,336),(cx-56,336)],"#f8f8f4",4)
    if P.get("suit"):
        f.shape([(150,318),(cx,400),(250,318),(cx,306)],"#f4f2ec",4)
        f.shape([(cx-12,330),(cx+12,330),(cx+18,400),(cx-18,400)],P.get("tie","#b0302a"),4)
        f.shape([(cx-14,318),(cx+14,318),(cx+10,334),(cx-10,334)],P.get("tie","#b0302a"),4)
        f.shape([(-10,400),(30,345),(140,320),(178,400)],P["suit"]); f.shape([(410,400),(370,345),(260,320),(222,400)],P["suit"])
        f.line([(140,322),(160,350),(150,372)],4); f.line([(260,322),(240,350),(250,372)],4)
    if P.get("stripes") and Face.mode!="line":
        bodyp=[(-10,400),(30,345),(110,322),(cx,318),(290,322),(370,345),(410,400),(410,420),(-10,420)]
        cl=f.clip(bodyp); f.group(cl)
        for y in range(322,420,22): f.out.append(f'<rect x="-20" y="{y}" width="440" height="11" fill="{P["stripes"]}"/>')
        f.end(); f.shape(bodyp,"none")
    if P.get("neckerchief"):
        f.shape([(cx-62,326),(cx+62,326),(cx+8,382),(cx-8,382)],P["neckerchief"],4)
        f.line([(cx-30,340),(cx,350),(cx+30,340)],2.5,"#00000055")
    if P.get("coverall"):
        f.shape([(cx-74,316),(cx-12,346),(cx-30,334),(cx-60,312)],P["shirt"],4); f.shape([(cx+74,316),(cx+12,346),(cx+30,334),(cx+60,312)],P["shirt"],4)
        f.ell(cx-130,336,14,7,f.soft("#1a1612",0.8)); f.ell(cx+118,332,10,6,f.soft("#1a1612",0.8))
        f.line([(cx,350),(cx,400)],3.5); 
        for y in range(356,400,9): f.line([(cx-4,y),(cx+4,y)],2,"#c8c8c8")
        f.shape([(cx-120,356),(cx-62,356),(cx-62,398),(cx-120,398)],"none",3.5)
        f.line([(cx-104,350),(cx-104,366)],4,"#c8282a"); f.line([(cx-94,348),(cx-94,366)],4,"#2a4ac8")
        for (x,y,r) in [(cx-150,384,12),(cx+130,372,9),(cx+40,394,8)]: f.ell(x,y,r*1.4,r,f.soft("#1a1612",0.7))
    if P.get("patch"):
        f.shape([(255,350),(320,348),(322,378),(257,380)],"#f4f2ec",4); f.line([(266,364),(310,363)],3,"#b0302a")
    if P.get("jacketstripe"):
        f.shape([(40,350),(70,336),(118,400),(86,400)],P["jacketstripe"],4); f.shape([(360,350),(330,336),(282,400),(314,400)],P["jacketstripe"],4)
    if not (P.get("suit") or P.get("vest") or P.get("collar")):
        f.line([(cx-58,326),(cx,346),(cx+58,326)],4)
        f.line([(cx-52,334),(cx,352),(cx+52,334)],2.5,"#00000055")
    for sg in (-1,1):
        f.line([(cx+sg*150,348),(cx+sg*128,378),(cx+sg*126,400)],3,"#00000044")
        f.line([(cx+sg*95,340),(cx+sg*84,366)],2.5,"#00000033")
    f.ell(cx,330,120,30,f.soft("#000000",0.25))
    if P.get("collar"):
        pts=[]
        for i in range(13):
            x=135+i*11; pts.append((x,328+ (8 if i%2 else 0)))
        f.shape([(130,320)]+pts+[(272,320),(cx,300)],"#fbf6ee",4)
    # neck
    nw=P.get("neck",48)
    f.shape([(cx-nw,250),(cx-nw-4,330),(cx,342),(cx+nw+4,330),(cx+nw,250)],f.grad(sk[0],sk[1],cx=0.5,cy=0.2),5)
    f.line([(cx-nw+8,322),(cx,334),(cx+nw-8,322)],3,sk[1])
    # ears
    for sgn in (-1,1):
        ex=cx+sgn*(hrx-6); e=f.blob(ex,cy+12,20,30,10,0.05)
        f.shape(e,f.grad(sk[0],sk[1]),5); f.line([(ex+sgn*-2,cy-2),(ex+sgn*6,cy+12),(ex,cy+26)],3)
    if P.get("earring"): f.ell(cx+hrx-4,cy+44,6,6,P["earring"]); f.out.append(f'<circle cx="{cx+hrx-4}" cy="{cy+44}" r="6" fill="none" stroke="{INK}" stroke-width="3"/>');f.ell(cx-hrx+4,cy+44,6,6,P["earring"]); f.out.append(f'<circle cx="{cx-hrx+4}" cy="{cy+44}" r="6" fill="none" stroke="{INK}" stroke-width="3"/>')
    for item in P.get("back",[]): item(f,cx,cy,hrx,hry)
    # back hair
    if P.get("backhair"): 
        for (x,y,r) in P["backhair"]: f.shape(f.blob(x,y,r,r,9,0.12),P["hair"],5)
    # head
    head=f.blob(cx,cy,hrx,hry,18,0.025,jaw=P.get("jaw",0.22),top=P.get("top",0.05))
    if any(getattr(i,"__qualname__","").split(".")[0] in ("short_hair","slick_hair") for i in P.get("front",[])):
        f.ell(cx,cy-60,hrx-2,hry*0.7,f.hair)  # hair behind the temples, so no background shows between hairline and head
    f.shape(head,sk[0],0); cl=f.clip(head); f.group(cl)
    f.ell(cx-25,cy-30,hrx*1.1,hry*1.05,f.grad(sk[0],sk[1],sk[2],0.45,0.38,0.62))
    sd=0.6 if P["skin"] in ("dark","deep","brown") else 0.8  # softer shade on darker skin: strong shade read as smudges
    f.ell(cx+hrx*0.85,cy+30,hrx*0.45,hry*0.9,f.soft(sk[1],0.55*sd))
    f.ell(cx,cy+hry*0.95,hrx*0.8,hry*0.28,f.soft(sk[1],0.5*sd))
    f.ell(cx+48,cy+28,24,34,f.soft(sk[1],0.35*sd)); f.ell(cx-48,cy+24,22,30,f.soft(sk[1],0.18*sd))
    f.ell(cx-30,cy-64,36,20,f.soft(sk[2],0.4))  # forehead shine in the skin's own light tone (white read as a pale patch)
    f.ell(cx-40,cy-8,30,26,f.soft(sk[1],0.25*sd)); f.ell(cx+40,cy-8,30,26,f.soft(sk[1],0.3*sd))
    f.ell(cx+4,cy+P.get("mouthy",92)+30,22,9,f.soft(sk[1],0.4*sd))
    f.ell(cx-62,cy+48,30,22,f.soft("#e0707a",P.get("blush",0.45))); f.ell(cx+62,cy+48,30,22,f.soft("#e0707a",P.get("blush",0.45)))
    if P.get("freckles"):
        for sg in (-1,1):
            for k in range(9): f.ell(cx+sg*(40+(k%3)*12+(k//3)*4),cy+28+(k//3)*9,2.2,2.2,"#a0603a",0.8)
    if P.get("flush"): f.ell(cx,cy+10,hrx*1.15,hry*1.1,f.soft("#e0303a",P["flush"]))
    if P.get("flushpink"):
        for sg in (-1,1): f.ell(cx+sg*55,cy+40,48,30,f.soft("#e8405a",P["flushpink"]+0.4)); f.ell(cx,cy+30,hrx,50,f.soft("#e86070",P["flushpink"]))
        for sg in (-1,1):
            for k in range(3): f.line([(cx+sg*(40+k*12),cy+30),(cx+sg*(34+k*12),cy+46)],2.5,"#c8304a")
    if happy: f.ell(cx-62,cy+40,30,22,f.soft("#e0707a",0.3)); f.ell(cx+62,cy+40,30,22,f.soft("#e0707a",0.3))
    if P.get("stubble"):
        lum=lambda h:(lambda h:sum(int(h[i:i+2],16)*w for i,w in ((0,0.3),(2,0.59),(4,0.11))))(h[1:] if len(h)==7 else "".join(ch*2 for ch in h[1:4]))
        shade=P["stubble"] if lum(P["stubble"])<lum(sk[1]) else sk[1]  # light stubble on darker skin: shade in skin tone (else a gray/olive smudge)
        f.ell(cx,cy+95,hrx*0.95,70,f.soft(shade,0.3))
        for i in range(140):
            a=f.r.uniform(0,math.pi); rr=f.r.uniform(0.2,1)
            x=cx+math.cos(a)*hrx*0.85*rr; y=cy+60+math.sin(a)*75*rr
            f.ell(x,y,1.3,1.3,P["stubble"],0.8)
    if P.get("mask"):
        f.ell(cx,cy,hrx*1.2,hry*1.2,f.grad(P["mask"],"#0c0c18","#4a4a70",0.4,0.3))
        f.ell(cx-P.get("eyesep",40),cy-8,32,27,sk[0]); f.ell(cx+P.get("eyesep",40),cy-8,32,27,sk[0])
    f.end(); f.shape(head,"none",6)
    if P.get("mask"):
        for sg in (-1,1): f.path(f"M{cx+sg*P.get('eyesep',40)-32},{cy-8} a32,27 0 1,0 64,0 a32,27 0 1,0 -64,0","none",5)
    if P.get("fat"):
        f.line([(cx-60,cy+hry-22),(cx,cy+hry-8),(cx+60,cy+hry-22)],4,sk[1])
    # wrinkles
    if P.get("old"):
        for k in (-1,1):
            f.line([(cx+k*30,cy+40),(cx+k*46,cy+70),(cx+k*44,cy+92)],3.5)
            f.line([(cx+k*72,cy-8),(cx+k*80,cy+2)],3); f.line([(cx+k*70,cy+2),(cx+k*79,cy+12)],3)
        f.line([(cx-40,cy-62),(cx,cy-66),(cx+40,cy-62)],3); f.line([(cx-30,cy-50),(cx+30,cy-52)],3)
    # beard / mustache
    if P.get("beard"):
        b=[(cx-hrx+14,cy+30),(cx-hrx+20,cy+90),(cx-50,cy+128),(cx,cy+140),(cx+50,cy+128),(cx+hrx-20,cy+90),(cx+hrx-14,cy+30),(cx+60,cy+70),(cx,cy+64),(cx-60,cy+70)]
        f.shape(b,f.grad(P["beard"],"#a9a49a"),5)
        for i in range(30):
            x=f.r.uniform(cx-80,cx+80); y=f.r.uniform(cy+78,cy+125); f.line([(x,y),(x+f.j(3),y+8)],2,"#8d887e")
    # eyes
    f.crisp=True
    if P.get("domino"):
        ey0=cy-8; ex0=P.get("eyesep",40); D=P["domino"]
        f.path(f"M{cx-hrx+2},{ey0-10} C{cx-ex0-30},{ey0-30} {cx-14},{ey0-28} {cx},{ey0-16} C{cx+14},{ey0-28} {cx+ex0+30},{ey0-30} {cx+hrx-2},{ey0-10} C{cx+ex0+34},{ey0+22} {cx+16},{ey0+22} {cx},{ey0+8} C{cx-16},{ey0+22} {cx-ex0-34},{ey0+22} {cx-hrx+2},{ey0-10} Z",D,4)
        f.line([(cx-ex0-6,ey0-22),(cx-ex0+14,ey0-24)],3,"#5a5a66"); f.line([(cx+ex0-14,ey0-24),(cx+ex0+6,ey0-22)],3,"#5a5a66")
    ey=cy-8; ex=P.get("eyesep",40)
    if P.get("eyesclosed") and not P.get("shades"):
        for sgn in (-1,1):
            x=cx+sgn*ex
            f.line([(x-17,ey+2),(x-8,ey-6),(x+8,ey-6),(x+17,ey+2)],4)
            f.line([(x-14,ey+6),(x,ey+9),(x+14,ey+6)],2.5,sk[1])
    for sgn in ((-1,1) if not P.get("shades") and not P.get("eyesclosed") else ()):
        x=cx+sgn*ex; es=P.get('eyescale',1.0); erx,ery=17*es,19*es*P.get('eyetall',1.0)
        f.path(f"M{x-erx},{ey} a{erx},{ery} 0 1,0 {2*erx},0 a{erx},{ery} 0 1,0 {-2*erx},0","white",3.6)
        px=x+P.get("look",4); pr=P.get('pupil',6.0); f.ell(px,ey+3+P.get('lookv',0),pr,pr,INK)
        if pr>3.5: f.ell(px-pr*0.35,ey+3+P.get('lookv',0)-pr*0.4,pr*0.32,pr*0.32,"#ffffff")
        lid=P.get("lid",0.35)*(0.75 if happy else 1); lt=P.get("lidtilt",0)*sgn*(0.4 if happy else 1)
        if lid>0:
            ly=ey-ery+2*ery*lid
            f.shape([(x-erx-3,ey-ery-4),(x+erx+3,ey-ery-4),(x+erx+2,ly-2+lt),(x,ly+3),(x-erx-2,ly-2-lt)],P.get("domino") or sk[0],0)
            f.line([(x-erx-1,ly-lt),(x,ly+4),(x+erx+1,ly+lt)],3.6)
        if happy and not P.get("mask") and not P.get("domino"):
            by=ey+ery*0.72
            f.shape([(x-erx-3,ey+ery+5),(x+erx+3,ey+ery+5),(x+erx+1,by+2),(x,by-5),(x-erx-1,by+2)],P.get("domino") or sk[0],0)
            f.line([(x-erx+3,by+4),(x,by-3),(x+erx-3,by+4)],3)
            f.line([(x-erx+2,ey-ery+3),(x,ey-ery-1),(x+erx-2,ey-ery+3)],3,sk[1])
        if not P.get("domino") and not P.get("young"):
            f.line([(x-erx+4,ey+ery+4),(x,ey+ery+7),(x+erx-6,ey+ery+3)],2.5,sk[1])
            f.line([(x-erx+1,ey-ery-3),(x,ey-ery-8),(x+erx-1,ey-ery-3)],2.5,sk[1])
        if P.get("female"):
            ly=ey-ery+2*ery*P.get("lid",0.35)
            for k in (0.55,0.8,1.0): f.line([(x+sgn*erx*k,ly+1),(x+sgn*(erx*k+8),ly-7)],3)
    f.crisp=False
    # brows
    bc=P.get("brow",INK); bw=P.get("broww",7)
    for sgn in (-1,1):
        x=cx+sgn*ex; t=P.get("browtilt",4)
        up=(-5 if happy else 0)-(16 if P.get("domino") else 0)
        bm=P.get("browmode"); iy=0; oy=0
        if bm=="v": iy,oy=14,-8
        elif bm=="up": iy,oy=-12,4
        elif bm=="upstrong": iy,oy=-18,6
        elif bm=="relaxed": up-=6
        elif bm=="high": up-=14
        elif bm=="oneup" and sgn==1: up-=12; oy=-4
        a=(x-sgn*22,ey-34+up+iy); m=(x,ey-41+up+(iy+oy)/2); b=(x+sgn*24,ey-34+t+up+oy)
        f.shape([a,(m[0],m[1]-bw*0.55),(b[0],b[1]-bw*0.25),b,(m[0],m[1]+bw*0.55),(a[0],a[1]+bw*0.3)],bc,2.5)
    f.crisp=True
    if P.get("shades"):
        for sgn in (-1,1):
            x=cx+sgn*ex; f.shape([(x-30,ey-16),(x+30,ey-16),(x+28,ey+8),(x+10,ey+20),(x-14,ey+20),(x-30,ey+6)],"#15151c",5)
            f.line([(x-18,ey-8),(x-6,ey-10)],4,"#ffffff")
        f.line([(cx-12,ey-12),(cx+12,ey-12)],5); f.line([(cx-ex-30,ey-12),(cx-hrx+4,ey-14)],5); f.line([(cx+ex+30,ey-12),(cx+hrx-4,ey-14)],5)
    # glasses
    if P.get("glasses"):
        for sgn in (-1,1):
            f.path(f"M{cx+sgn*ex-30},{ey} a30,30 0 1,0 60,0 a30,30 0 1,0 -60,0","none",4.5,P["glasses"])
        f.line([(cx-12,ey-4),(cx,ey-9),(cx+12,ey-4)],4.5,P["glasses"]); f.line([(cx-ex-30,ey-4),(cx-hrx+4,ey-8)],4,P["glasses"]); f.line([(cx+ex+30,ey-4),(cx+hrx-4,ey-8)],4,P["glasses"])
    f.crisp=False
    # nose
    nx,ny=cx+P.get("nosex",4),cy+P.get("nosey",44); nr=P.get("nose",26)
    nt=P.get("nosetype","bulb")
    if nt=="long":
        pts=[(nx-6,ny-nr*1.35),(nx+nr*0.9,ny+nr*0.2),(nx+nr*0.6,ny+nr*0.9),(nx-nr*0.2,ny+nr*0.8),(nx-nr*0.6,ny+nr*0.4)]
        f.shape(pts,f.grad(sk[0],sk[1],sk[2],0.3,0.3),0)
        f.line([(nx-6,ny-nr*1.35),(nx+nr*0.6,ny-nr*0.2),(nx+nr*0.95,ny+nr*0.45),(nx+nr*0.5,ny+nr*0.85),(nx-nr*0.1,ny+nr*0.75)],5)
        f.line([(nx-nr*0.6,ny+nr*0.35),(nx-nr*0.35,ny+nr*0.7)],4)
        f.ell(nx+nr*0.15,ny+nr*0.55,4,3,INK,0.8)
    elif nt=="button":
        nb=f.blob(nx,ny+6,nr*0.7,nr*0.55,10,0.03)
        f.shape(nb,f.grad(sk[0],sk[1],sk[2],0.4,0.3),0)
        f.line([(nx-nr*0.7,ny+6),(nx-nr*0.5,ny+nr*0.5+6),(nx,ny+nr*0.62+6),(nx+nr*0.5,ny+nr*0.5+6),(nx+nr*0.7,ny+6)],4.5)
        f.ell(nx-nr*0.25,ny+nr*0.3+6,3.5,2.5,INK,0.8); f.ell(nx+nr*0.25,ny+nr*0.3+6,3.5,2.5,INK,0.8)
    else:
        nb=f.blob(nx,ny,nr,nr*0.82,12,0.04)
        f.shape(nb,f.grad(sk[0],sk[1],sk[2],0.4,0.3),0)
        f.line([(nx-nr*0.9,ny-4),(nx-nr*0.9,ny+nr*0.55),(nx-nr*0.3,ny+nr*0.82),(nx+nr*0.4,ny+nr*0.8),(nx+nr*0.95,ny+nr*0.4),(nx+nr*0.8,ny-nr*0.4)],5)
        f.line([(nx-6,ny-nr*0.8),(nx-10,ny-nr*1.9),(nx-8,ny-nr*2.6)],3.5,sk[1])
        f.ell(nx-nr*0.3,ny+nr*0.45,4,3,INK,0.8); f.ell(nx+nr*0.35,ny+nr*0.45,4,3,INK,0.8)
        f.ell(nx-6,ny-8,7,5,"#fff",0.5)
    # mouth
    my=cy+P.get("mouthy",92); mw=P.get("mouthw",30)
    if P.get("stache"):
        pass
    mm=P.get("mood_mouth")
    if mm=="clench":
        f.shape([(cx-mw-6,my-2),(cx,my-8),(cx+mw+6,my-2),(cx+mw+2,my+12),(cx,my+16),(cx-mw-2,my+12)],"white",5)
        f.line([(cx-mw-2,my+5),(cx+mw+2,my+5)],3)
        for k in (-0.6,-0.2,0.2,0.6): f.line([(cx+mw*k,my-5),(cx+mw*k,my+14)],2.5)
    elif mm=="wavy":
        f.line([(cx-mw*0.8,my+4),(cx-mw*0.4,my),(cx,my+5),(cx+mw*0.4,my),(cx+mw*0.8,my+4)],4.5)
    elif mm=="grin":
        f.line([(cx-mw,my-2),(cx-mw*0.5,my+6),(cx,my+4),(cx+mw*0.5,my+7),(cx+mw+2,my-3)],5)
        f.line([(cx+mw-2,my-8),(cx+mw+6,my+2)],3)
    elif mm=="bigopen":
        f.shape([(cx-mw-10,my-7),(cx,my-5),(cx+mw+10,my-7),(cx+mw*0.6,my+16),(cx,my+24),(cx-mw*0.6,my+16)],"#6a2020",5)
        f.shape([(cx-mw-3,my-5),(cx,my-3),(cx+mw+3,my-5),(cx+mw*0.75,my+3),(cx,my+4),(cx-mw*0.75,my+3)],"white",2.5)
        f.line([(cx-mw-15,my-12),(cx-mw-10,my-7),(cx-mw-7,my-1)],3.5); f.line([(cx+mw+15,my-12),(cx+mw+10,my-7),(cx+mw+7,my-1)],3.5)
    elif mm=="sheepish":
        f.line([(cx-mw*0.6,my+4),(cx-mw*0.2,my+1),(cx+mw*0.2,my+4),(cx+mw*0.6,my+1)],4.5)
    elif mm=="pleased":
        f.line([(cx-mw*0.9,my-2),(cx-mw*0.4,my+5),(cx+mw*0.3,my+5),(cx+mw+2,my-6)],5)
    elif mm=="eek":
        f.shape([(cx-mw-6,my-6),(cx+mw+6,my-6),(cx+mw+8,my+16),(cx-mw-8,my+16)],"#5a1818",5)
        f.shape([(cx-mw-2,my-3),(cx+mw+2,my-3),(cx+mw+2,my+3),(cx-mw-2,my+3)],"white",0); f.shape([(cx-mw-4,my+9),(cx+mw+4,my+9),(cx+mw+4,my+14),(cx-mw-4,my+14)],"white",0)
    elif mm=="grimace":
        f.shape([(cx-mw*0.8,my+4),(cx-mw*0.4,my-2),(cx,my+3),(cx+mw*0.4,my-2),(cx+mw*0.8,my+4),(cx+mw*0.4,my+10),(cx-mw*0.4,my+10)],"white",4)
        f.line([(cx-mw*0.7,my+4),(cx,my+5),(cx+mw*0.7,my+4)],2.5)
    elif mm=="wail":
        f.shape([(cx-mw*0.7,my+2),(cx-mw*0.3,my-6),(cx+mw*0.3,my-6),(cx+mw*0.7,my+2),(cx+mw*0.9,my+18),(cx,my+14),(cx-mw*0.9,my+18)],"#5a1818",5)
        f.shape([(cx-mw*0.35,my-4),(cx+mw*0.35,my-4),(cx+mw*0.3,my+1),(cx-mw*0.3,my+1)],"white",0)
    elif mm=="flat2":
        f.line([(cx-mw*0.8,my+3),(cx+mw*0.8,my+3)],5)
    elif mm=="frownarc":
        f.line([(cx-mw,my+12),(cx-mw*0.5,my+2),(cx,my),(cx+mw*0.5,my+2),(cx+mw,my+12)],5)
    elif mm=="smirk2":
        f.line([(cx-mw*0.7,my+5),(cx,my+5),(cx+mw*0.6,my+1),(cx+mw+6,my-8)],5); f.line([(cx+mw+4,my-12),(cx+mw+8,my-4)],3)
    elif mm=="oval":
        f.shape(f.blob(cx,my+8,mw*0.55,mw*0.75,12,0.04),"#5a1818",5); f.shape([(cx-mw*0.4,my-6),(cx+mw*0.4,my-6),(cx+mw*0.3,my),(cx-mw*0.3,my)],"white",0)
    elif mm=="tallo":
        f.shape(f.blob(cx,my+5,mw*0.42,min(mw*0.62,15),12,0.03),"#5a1818",5)
    elif happy and P.get("lips"):
        f.shape([(cx-mw-6,my-4),(cx-mw*0.5,my+14),(cx,my+19),(cx+mw*0.5,my+14),(cx+mw+6,my-4),(cx,my+3)],P["lips"],4.5)
        f.shape([(cx-mw+2,my-1),(cx,my+4),(cx+mw-2,my-1),(cx,my+9)],"white",0)
        f.line([(cx-mw+2,my),(cx,my+5),(cx+mw-2,my)],2.5)
    elif happy:
        f.shape([(cx-mw-6,my-4),(cx-mw*0.5,my+14),(cx,my+19),(cx+mw*0.5,my+14),(cx+mw+6,my-4),(cx,my+3)],"#6a2a2a",4.5)
        f.shape([(cx-mw+2,my-1),(cx,my+4),(cx+mw-2,my-1),(cx,my+8)],"white",0)
        f.line([(cx-mw-10,my-8),(cx-mw-6,my-4),(cx-mw-3,my+2)],3.5);f.line([(cx+mw+10,my-8),(cx+mw+6,my-4),(cx+mw+3,my+2)],3.5)
    elif P.get("lips"):
        f.shape([(cx-mw,my+3),(cx-mw*0.4,my-5),(cx,my-2),(cx+mw*0.4,my-5),(cx+mw,my+3),(cx+mw*0.4,my+11),(cx-mw*0.4,my+11)],P["lips"],4)
        f.line([(cx-mw+4,my+3),(cx,my+4),(cx+mw-4,my+3)],3)
    elif P.get("mouth")=="smirk":
        f.line([(cx-mw,my+6),(cx-mw*0.3,my+3),(cx+mw*0.4,my),(cx+mw+4,my-6)],5)
    elif P.get("mouth")=="o":
        f.shape(f.blob(cx,my+4,mw*0.45,mw*0.55,10,0.05),"#5a2020",5)
    elif P.get("mouth")=="teeth":
        f.shape([(cx-mw,my+2),(cx,my-2),(cx+mw,my+2),(cx+mw-4,my+12),(cx,my+14),(cx-mw+4,my+12)],"white",4.5)
        for k in (-0.5,0,0.5): f.line([(cx+mw*k,my-1),(cx+mw*k,my+13)],2.5)
    elif P.get("mouth")=="flat":
        f.line([(cx-mw,my+2),(cx,my+3),(cx+mw,my+2)],5)
    else:
        f.line([(cx-mw,my+4),(cx-mw*0.4,my),(cx+mw*0.3,my+1),(cx+mw,my+5)],5)
    f.line([(cx-12,my+28),(cx,my+30),(cx+12,my+28)],3,sk[1])
    if P.get("stache"):
        s=[(cx-4,my-16),(cx-30,my-18),(cx-52,my-6),(cx-60,my+14),(cx-46,my+4),(cx-26,my-4),(cx,my-6),(cx+26,my-4),(cx+46,my+4),(cx+60,my+14),(cx+52,my-6),(cx+30,my-18),(cx+4,my-16)]
        f.shape(s,P["stache"],5)
    if P.get("goatee"):
        f.shape([(cx-18,my+22),(cx-14,my+46),(cx,my+52),(cx+14,my+46),(cx+18,my+22),(cx,my+26)],P["goatee"],4)
    ey=cy-8; ex=P.get("eyesep",40)
    if P.get("bags"):
        for sg in (-1,1):
            x=cx+sg*ex; f.line([(x-16,ey+26),(x,ey+32),(x+16,ey+26)],3,sk[1]); f.ell(x,ey+28,20,8,f.soft("#5a3a5a",0.6))
    if P.get("shake"):
        for sg in (-1,1):
            x=cx+sg*(hrx+18)
            for k in (-1,0,1): f.line([(x,cy-30+k*22),(x+sg*12,cy-34+k*22)],3.5)
    if P.get("sweat1") and not P.get("sweat"):
        x,y,r=cx+hrx-28,cy-52,8
        f.path(f"M{x},{y-r*2.2} C{x+r*0.2},{y-r} {x+r},{y-r*0.3} {x+r},{y+r*0.3} A{r},{r} 0 1,1 {x-r},{y+r*0.3} C{x-r},{y-r*0.3} {x-r*0.2},{y-r} {x},{y-r*2.2} Z","#9fd6f2",3.5)
    if P.get("sweat"):
        for (x,y,r) in [(cx+hrx-26,cy-56,9),(cx-hrx+30,cy-40,7)]+([(cx+hrx-8,cy-6,7)] if P.get("sweat3") else []):
            f.path(f"M{x},{y-r*2.2} C{x+r*0.2},{y-r} {x+r},{y-r*0.3} {x+r},{y+r*0.3} A{r},{r} 0 1,1 {x-r},{y+r*0.3} C{x-r},{y-r*0.3} {x-r*0.2},{y-r} {x},{y-r*2.2} Z","#9fd6f2",3.5)
    if P.get("tears"):
        for sg in (-1,1):
            x=cx+sg*(ex+4)
            if P.get("bigtears"):
                f.shape([(x-9,ey+6),(x+9,ey+6),(x+12*sg+8,ey+44),(x+6*sg+10,ey+96),(x+6*sg-10,ey+96),(x+12*sg-9,ey+44)],"#a8dcf4",3)
                f.shape(f.blob(x+sg*22,ey+8,7,9,8,0.05),"#a8dcf4",3)
            else:
                f.shape([(x-5,ey+20),(x+5,ey+20),(x+7*sg+4,ey+50),(x+3*sg+6,ey+78),(x+3*sg-6,ey+78),(x+7*sg-5,ey+50)],"#a8dcf4",3)
    if P.get("stars"):
        for sg in (-1,1):
            x=cx+sg*ex; pts=[]
            for i in range(10):
                a=-math.pi/2+i*math.pi/5; r=13 if i%2==0 else 5.5; pts.append(f"{x+r*math.cos(a):.1f},{ey+2+r*math.sin(a):.1f}")
            f.path("M"+" L".join(pts)+" Z","#f4c430",2.5)
    if P.get("steam"):
        for sg in (-1,1):
            x=cx+sg*(hrx+30); y=cy-20
            for (dx,dy,r) in [(0,0,14),(sg*14,-18,11),(sg*4,-34,9)]: f.shape(f.blob(x+dx,y+dy,r,r*0.85,8,0.12),"#f4f4f8",3.5)
    # front hair / hats
    for item in P.get("props",[]): item(f,cx,cy,hrx,hry,my,mw)
    for item in P.get("front",[]): item(f,cx,cy,hrx,hry)
    return f.svg()

def straw_hat(f,cx,cy,hrx,hry):
    tuft=[(cx-hrx-8,cy-40),(cx-hrx+4,cy-6),(cx-hrx+22,cy-30),(cx-hrx+30,cy-60)]
    hc=getattr(f,"hair","#e9e6df")
    f.shape(tuft,hc,4); f.shape([(cx+hrx+8,cy-40),(cx+hrx-4,cy-6),(cx+hrx-22,cy-30),(cx+hrx-30,cy-60)],hc,4)
    brim=f.blob(cx,cy-70,175,36,18,0.04,rot=-0.05)
    crown=[(cx-92,cy-82),(cx-96,cy-140),(cx-60,cy-182),(cx,cy-192),(cx+60,cy-182),(cx+94,cy-140),(cx+90,cy-84)]
    f.shape(brim,f.grad("#e2be6b","#a77f34","#f4dc98",0.45,0.3),6)
    f.shape(crown,f.grad("#e2be6b","#a77f34","#f4dc98",0.4,0.25),6)
    f.shape([(cx-93,cy-90),(cx-94,cy-112),(cx,cy-118),(cx+92,cy-112),(cx+91,cy-92),(cx,cy-96)],"#8e3b2a",4)
    for i in range(10):
        x=cx-80+i*17; f.line([(x,cy-128),(x+f.j(4),cy-170+abs(x-cx)*0.25)],2.5,"#b28a3e")
    for i in range(16):
        a=math.pi*(0.05+0.9*i/15); f.line([(cx+math.cos(a)*100,cy-62+math.sin(a)*14),(cx+math.cos(a)*165,cy-60+math.sin(a)*30)],2.2,"#b28a3e")
def curly_hair(col,dark,light):
    def h(f,cx,cy,hrx,hry):
        blobs=[(cx-hrx+4,cy-50,34),(cx-hrx+30,cy-96,38),(cx-40,cy-126,40),(cx+10,cy-134,42),(cx+58,cy-120,38),(cx+hrx-24,cy-90,36),(cx+hrx,cy-44,32)]
        for (x,y,r) in blobs: f.shape(f.blob(x,y,r,r*0.9,10,0.1),f.grad(col,dark,light,0.4,0.3),5)
        for (x,y,r) in blobs: f.line([(x-r*0.4,y),(x,y-r*0.35),(x+r*0.3,y+r*0.1)],2.5,dark)
    return h
def granny_hair(f,cx,cy,hrx,hry):
    blobs=[(cx-hrx+4,cy-50,34),(cx-hrx+30,cy-96,38),(cx-40,cy-126,40),(cx+10,cy-134,42),(cx+58,cy-120,38),(cx+hrx-24,cy-90,36),(cx+hrx,cy-44,32),(cx,cy-176,34)]
    for (x,y,r) in blobs: f.shape(f.blob(x,y,r,r*0.9,10,0.1),f.grad("#cfc6dc","#8d84a3","#f1ecf7",0.4,0.3),5)
    for (x,y,r) in blobs:
        f.line([(x-r*0.4,y),(x,y-r*0.35),(x+r*0.3,y+r*0.1)],2.5,"#8d84a3")
def bandana(f,cx,cy,hrx,hry):
    f.shape([(cx-hrx-4,cy-34),(cx-hrx+2,cy-110),(cx-50,cy-150),(cx+20,cy-158),(cx+90,cy-128),(cx+hrx+6,cy-60),(cx+hrx+4,cy-34),(cx,cy-58)],f.grad("#c8312b","#7c1512","#e8665c",0.4,0.3),6)
    f.shape([(cx+hrx,cy-60),(cx+hrx+50,cy-74),(cx+hrx+66,cy-40),(cx+hrx+30,cy-32)],"#a8241f",5)
    f.shape([(cx+hrx+4,cy-48),(cx+hrx+46,cy-14),(cx+hrx+30,cy+8),(cx+hrx,cy-26)],"#a8241f",5)
    for (x,y) in [(cx-60,cy-100),(cx-10,cy-120),(cx+46,cy-104),(cx-30,cy-76),(cx+20,cy-80),(cx+76,cy-74)]:
        if Face.mode!="line": f.out.append(f'<circle cx="{x}" cy="{y}" r="7" fill="none" stroke="white" stroke-width="3" opacity="0.85"/>')
    f.shape([(cx-hrx+6,cy-36),(cx-hrx+2,cy+20),(cx-hrx+18,cy+30),(cx-hrx+24,cy-30)],"#3b2a22",4)
    f.shape([(cx+hrx-6,cy-36),(cx+hrx-2,cy+20),(cx+hrx-18,cy+30),(cx+hrx-24,cy-30)],"#3b2a22",4)

CH={
 "farmer":dict(skin="light",shirt="#3756a8",plaid="#c63b3b",old=True,beard="#eeeae2",brow="#cfcac0",broww=9,lid=0.38,nose=30,nosey=40,mouthy=96,front=[straw_hat],hry=128),
 "grandma":dict(skin="pale",shirt="#7a5aa6",collar=True,old=True,glasses="#3b2b2b",lid=0.28,nose=21,mouthw=20,mouthy=88,hrx=100,hry=124,jaw=0.3,brow="#9a90a8",broww=5,earring="#e9e6f5",neck=40,front=[granny_hair],look=-3),
 "biker":dict(skin="tan",shirt="#f2f0ea",vest="#222024",stubble="#3b2a22",stache="#2b1d17",goatee="#2b1d17",lid=0.45,nose=28,hrx=116,hry=130,jaw=0.12,neck=60,brow="#2b1d17",broww=10,browtilt=10,front=[bandana],earring="#d8c060",look=6),
}
if __name__=="__main__":
    out=sys.argv[1]
    for n,c in CH.items():
        for h in (0,1):
            cairosvg.svg2png(bytestring=build(c,h).encode(),write_to=f"{out}/{n}-{'h' if h else 's'}.png",output_width=400,output_height=400)
