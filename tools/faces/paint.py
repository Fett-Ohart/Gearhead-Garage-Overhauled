import sys, numpy as np, cairosvg, io
from PIL import Image, ImageFilter
from scipy.ndimage import gaussian_filter, map_coordinates
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import kit, cast
def render(ch,h,mode,W=800,layer=None):
    kit.Face.mode=mode; kit.Face.layer=layer
    png=cairosvg.svg2png(bytestring=kit.build(ch,h).encode(),output_width=W,output_height=W)
    kit.Face.mode="all"; kit.Face.layer=None
    return Image.open(io.BytesIO(png)).convert("RGBA")
def warp(a,amp,sigma,seed):
    r=np.random.default_rng(seed); H,W=a.shape[:2]
    dx=gaussian_filter(r.standard_normal((H,W)),sigma); dy=gaussian_filter(r.standard_normal((H,W)),sigma)
    dx*=amp/dx.std(); dy*=amp/dy.std()
    yy,xx=np.mgrid[0:H,0:W]
    return np.stack([map_coordinates(a[...,c],[yy+dy,xx+dx],order=1,mode='nearest') for c in range(a.shape[2])],-1)
CROP=(112,120,688,696)
def crop(im): return im.crop(CROP).resize((400,400),Image.LANCZOS)
def ink(ch,h,seed):
    a=np.asarray(render(ch,h,"all")).astype(float)
    a=warp(a,2.2,9,seed)
    return crop(Image.fromarray(a.clip(0,255).astype('uint8')).convert("RGB"))
def painted(ch,h,seed):
    r=np.random.default_rng(seed)
    col=np.asarray(render(ch,h,"fill",layer="noeyes").convert("RGB")).astype(float)
    eyes=np.asarray(render(ch,h,"all",layer="eyesonly")).astype(float)
    allr=np.asarray(render(ch,h,"all",layer="noeyes").convert("RGB")).astype(float)
    d=np.sqrt(((allr-np.array([21,16,16.]))**2).sum(-1)); inka=np.clip(1-d/140,0,1)*255
    lin=np.zeros(allr.shape[:2]+(4,)); lin[...,3]=inka
    from scipy.ndimage import label
    wh=(allr.min(-1)>=250); lab,_=label(wh); edge=set(np.unique(np.concatenate([lab[0],lab[-1],lab[:,0],lab[:,-1]])))-{0}
    bg=gaussian_filter(np.isin(lab,list(edge)).astype(float),2)
    col=warp(col,4,14,seed+1)
    # soften + brush streaks
    col=gaussian_filter(col,(1.6,1.6,0))
    n=r.standard_normal(col.shape[:2]); streak=gaussian_filter(n,(1.2,7))+0.6*gaussian_filter(n,(6,1.5))
    streak/=streak.std(); col*=1+0.045*streak[...,None]
    blot=gaussian_filter(r.standard_normal(col.shape[:2]),25); blot/=blot.std(); col*=1+0.035*blot[...,None]
    # paper grain
    g=gaussian_filter(r.standard_normal(col.shape[:2]),0.8); g/=g.std(); col*=1+0.03*g[...,None]
    col=col*np.array([1.0,0.985,0.95])+np.array([0,2,6])
    # lines: brown-black ink, thinner, wobbly, slightly broken
    al=warp(lin[...,3:4],2.6,8,seed+2)[...,0]/255
    brk=gaussian_filter(r.standard_normal(al.shape),5); brk=(brk-brk.min())/(brk.max()-brk.min())
    al=al*(0.72+0.28*brk); al=np.clip((al-0.15)*1.25,0,1)
    col=col*(1-bg[...,None])+255*bg[...,None]
    inkc=np.array([46,30,24.])
    out=col*(1-al[...,None])+inkc*al[...,None]
    ea=eyes[...,3:4]/255; ergb=eyes[...,:3]
    dark=np.clip(1-ergb.max(-1,keepdims=True)/90,0,1); ergb=ergb*(1-dark)+inkc*dark
    ergb=ergb*(1+0.02*g[...,None])
    out=out*(1-ea)+ergb*ea
    return crop(Image.fromarray(out.clip(0,255).astype('uint8')))
if __name__=="__main__":
    o=sys.argv[1]
    names=sys.argv[2].split(',') if len(sys.argv)>2 else list(cast.CH)
    for n in names:
        c=cast.CH[n]
        for h in (0,1):
            t='h' if h else 's'
            painted(c,h,11).save(f"{o}/{n}-{t}.png")
