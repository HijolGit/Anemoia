# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: a lake scene as drawn (concept art, 2.4); gen_lake_scenes.py makes the firmware's from it
import numpy as np, math
from PIL import Image
W=H=240
B4=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]
def h32(a):
    a&=0xFFFFFFFF; a^=a>>16; a=(a*0x7FEB352D)&0xFFFFFFFF; a^=a>>15; a=(a*0x846CA68B)&0xFFFFFFFF; a^=a>>16; return a
class BG:
    def __init__(s): s.b=np.zeros((H,W),np.uint8)
    def p(s,x,y,c):
        x=int(x); y=int(y)
        if 0<=x<W and 0<=y<H: s.b[y,x]=c
    def v(s,x,y0,y1,c):
        for y in range(max(0,int(y0)),min(H,int(y1))): s.p(x,y,c)
    def h(s,x0,x1,y,c):
        for x in range(max(0,int(x0)),min(W,int(x1))): s.p(x,y,c)
    def r(s,x0,y0,x1,y1,c): s.b[max(0,int(y0)):min(H,int(y1)),max(0,int(x0)):min(W,int(x1))]=c
    def poly(s,pts,c):
        ys=[p[1] for p in pts]
        for y in range(max(0,int(min(ys))),min(H,int(max(ys))+1)):
            xs=[]
            n=len(pts)
            for i in range(n):
                (x0,y0),(x1,y1)=pts[i],pts[(i+1)%n]
                if (y0<=y<y1) or (y1<=y<y0):
                    xs.append(x0+(y-y0)*(x1-x0)/(y1-y0))
            xs.sort()
            for i in range(0,len(xs)-1,2): s.h(round(xs[i]),round(xs[i+1]),y,c)
def dith(v,n,x,y):   # v 0..1 -> band index 0..n-1, Bayer between
    q=v*(n-1); b=int(q); f=q-b
    if b<n-1 and f*16>B4[(y>>1)&3][(x>>1)&3]+0.5: b+=1
    return b
def save(render,static_name,anim_name,nf=120,still=30):
    Image.fromarray(render(still)).resize((720,720),Image.NEAREST).save(static_name)
    fr=[Image.fromarray(render(f)).resize((480,480),Image.NEAREST) for f in range(nf)]
    fr[0].save(anim_name,save_all=True,append_images=fr[1:],duration=66,loop=0)
