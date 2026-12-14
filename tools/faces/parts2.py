import math, kit
from kit import INK
def G(f,base,dark,light=None,cx=0.4,cy=0.3): return f.grad(base,dark,light or base,cx,cy)
def sailor_cap(f,cx,cy,hrx,hry):
    f.shape([(cx-hrx+6,cy-80),(cx-hrx+16,cy-150),(cx,cy-164),(cx+hrx-16,cy-150),(cx+hrx-6,cy-80),(cx,cy-90)],G(f,"#d2d6e2","#7a8096"),6)
    f.shape([(cx-hrx-6,cy-74),(cx-hrx,cy-104),(cx,cy-112),(cx+hrx,cy-104),(cx+hrx+6,cy-74),(cx,cy-82)],G(f,"#c8ccda","#767c92"),6)
    f.line([(cx-hrx+4,cy-96),(cx,cy-102),(cx+hrx-4,cy-96)],3,"#2a3a7a")
def _mix(c,t,k): return "#"+"".join(f"{int(int(c[i:i+2],16)*(1-k)+int(t[i:i+2],16)*k):02x}" for i in (1,3,5))
def hard_hat(col):
    dk,lt=("#8a6a10","#fff2a0") if col=="#f4c430" else (_mix(col,"#000000",0.5),_mix(col,"#ffffff",0.45))  # shade in the hat's own color
    def h(f,cx,cy,hrx,hry):
        f.shape(f.blob(cx,cy-74,hrx+40,22,16,0.02),G(f,col,dk,lt,0.5,0.2),6)
        f.shape([(cx-hrx,cy-80),(cx-hrx+6,cy-140),(cx-50,cy-180),(cx+50,cy-180),(cx+hrx-6,cy-140),(cx+hrx,cy-80),(cx,cy-88)],G(f,col,dk,lt),6)
        f.line([(cx,cy-180),(cx,cy-92)],5); f.line([(cx-30,cy-176),(cx-34,cy-94)],3); f.line([(cx+30,cy-176),(cx+34,cy-94)],3)
    return h
def mohawk(col,dark):
    def h(f,cx,cy,hrx,hry):
        for k in range(6):
            y=cy-150+k*16; f.shape([(cx-18,y+30),(cx-12+k,y-36),(cx+4,y-44),(cx+18,y+30)],G(f,col,dark),4)
        for sg in (-1,1): f.ell(cx+sg*(hrx-30),cy-70,30,40,f.soft(dark,0.35))
    return h
def afro_back(col,dark):
    def h(f,cx,cy,hrx,hry): f.shape(f.blob(cx,cy-70,hrx+46,hry*0.95,22,0.06),G(f,col,dark),6)
    return h
def afro_front(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-6,cy-30),(cx-hrx+4,cy-90),(cx-40,cy-108),(cx+40,cy-108),(cx+hrx-4,cy-90),(cx+hrx+6,cy-30),(cx+hrx-20,cy-60),(cx,cy-80),(cx-hrx+20,cy-60)],G(f,col,dark),5)
        for i in range(40):
            a=math.pi*(1.05+0.9*i/39); r=hrx+30; f.line([(cx+math.cos(a)*r*0.8,cy-70+math.sin(a)*r*0.85),(cx+math.cos(a)*r*0.8+3,cy-70+math.sin(a)*r*0.85+4)],2,dark)
    return h
def flat_top(col,dark):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-2,cy-30),(cx-hrx-4,cy-100),(cx-hrx+10,cy-140),(cx-hrx+26,cy-148),(cx+hrx-26,cy-148),(cx+hrx-10,cy-140),(cx+hrx+4,cy-100),(cx+hrx+2,cy-30),(cx+hrx-14,cy-74),(cx,cy-84),(cx-hrx+14,cy-74)],G(f,col,dark),5)
        for i in range(14): x=cx-hrx+30+i*(2*hrx-60)/13; f.line([(x,cy-146),(x,cy-130)],2,dark)
    return h
def side_buns(col,dark):
    def h(f,cx,cy,hrx,hry):
        for sg in (-1,1): f.shape(f.blob(cx+sg*(hrx+18),cy-40,36,38,12,0.05),G(f,col,dark),5); f.line([(cx+sg*(hrx+4),cy-50),(cx+sg*(hrx+30),cy-30)],2.5,dark)
        f.shape([(cx-hrx-2,cy-20),(cx-hrx-4,cy-100),(cx-60,cy-150),(cx+60,cy-150),(cx+hrx+4,cy-100),(cx+hrx+2,cy-20),(cx+hrx-14,cy-70),(cx,cy-96),(cx-hrx+14,cy-70)],G(f,col,dark),5)
        f.line([(cx,cy-150),(cx,cy-98)],2.5,dark)
    return h
def long_back(col,dark):
    def h(f,cx,cy,hrx,hry): f.shape([(cx-hrx-8,cy+70),(cx-hrx-18,cy+10),(cx-hrx-16,cy-80),(cx-60,cy-140),(cx+60,cy-140),(cx+hrx+16,cy-80),(cx+hrx+18,cy+10),(cx+hrx+8,cy+70),(cx+hrx-20,cy+40),(cx-hrx+20,cy+40)],G(f,col,dark),5)
    return h
def wild_sides(col,dark):
    def h(f,cx,cy,hrx,hry):
        for sg in (-1,1):
            pts=[(cx+sg*(hrx-26),cy-84),(cx+sg*(hrx+24),cy-104),(cx+sg*(hrx+12),cy-74),(cx+sg*(hrx+36),cy-56),(cx+sg*(hrx+10),cy-40),(cx+sg*(hrx+28),cy-12),(cx+sg*(hrx-14),cy-24)]
            f.shape(pts,G(f,col,dark),4)
    return h
def headband(col):
    def h(f,cx,cy,hrx,hry):
        f.shape([(cx-hrx-2,cy-74),(cx,cy-86),(cx+hrx+2,cy-74),(cx+hrx+2,cy-60),(cx,cy-72),(cx-hrx-2,cy-60)],col,4)
        for x in (-40,0,40): f.ell(cx+x,cy-74,6,5,"#f4c430")
    return h
def chef_hat(f,cx,cy,hrx,hry):
    f.shape([(cx-hrx+8,cy-80),(cx-hrx+8,cy-120),(cx+hrx-8,cy-120),(cx+hrx-8,cy-80),(cx,cy-86)],"#e2d8c4",5)
    for (x,y,r) in [(cx-50,cy-150,40),(cx,cy-168,44),(cx+50,cy-150,40)]: f.shape(f.blob(x,y,r,r*0.85,10,0.06),G(f,"#ece4d2","#a0968a"),5)
def cigar(f,cx,cy,hrx,hry,my,mw):
    x0,y0=cx+mw*0.7,my+4
    f.shape([(x0,y0-5),(x0+46,y0+8),(x0+44,y0+18),(x0-2,y0+5)],G(f,"#7a4a2a","#3a200e","#a8704a"),4)
    f.shape([(x0+46,y0+8),(x0+54,y0+11),(x0+52,y0+20),(x0+44,y0+18)],"#9a9a9a",3)
    for k in range(3): f.ell(x0+60+k*8,y0-6-k*16,7+k*2,6+k*2,f.soft("#c8c8d0",0.6))
