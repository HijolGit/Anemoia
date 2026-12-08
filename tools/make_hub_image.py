# The Firmware Hub card picture (docs/media/hub.png): a simplified sunset in Anemoia's colours. python3 tools/make_hub_image.py
from PIL import Image
import math
W=120
# palette from Anemoia's sunset (sampled), top of sky to horizon
SKY=[(58,40,82),(78,56,104),(104,74,124),(138,96,140),(176,118,146),(214,146,148),(240,180,152),(250,212,170)]
SUN=[(255,236,196),(255,206,160),(250,170,140),(236,136,132)]   # inner to outer bands
WATER=[(44,32,66),(58,42,84),(72,52,98)]
im=Image.new('RGB',(W,W)); px=im.load()
H=78  # horizon
B4=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]
def band(cols,t,x,y):
    t=max(0,min(0.9999,t))*(len(cols)-1); i=int(t); f=t-i
    return cols[min(i+1,len(cols)-1)] if f*16>B4[y%4][x%4]+0.5 else cols[i]
cx,cy,R=60,H,34
for y in range(W):
    for x in range(W):
        if y<H:
            c=band(SKY,y/H,x,y)
            d=math.hypot(x-cx,(y-cy)*1.0)
            if d<R+7 and d>=R:   # halo, dithered
                if B4[y%4][x%4]< (R+7-d)*2: c=tuple(min(255,int(a*0.6+b*0.4)) for a,b in zip(c,SUN[2]))
            if d<R:
                # horizontal stripes cut into the lower half of the sun
                k=min(3,int(d/R*4))
                c=SUN[k]
                if y>cy-14 and (cy-y)%5<[0,1,1,2,2,3][min(5,(y-(cy-14))//3)]: c=band(SKY,y/H,x,y)
        else:
            dy=y-H
            c=band(WATER,dy/(W-H),x,y)
            # the sun's road on the water: broken bright dashes, narrower and sparser lower down
            w=max(3,int((R-dy*0.55)))
            if abs(x-cx)<w and (dy%3==0) and ((x*7+dy*13)%(5+dy//6))<3:
                c=SUN[1] if dy<10 else SUN[2] if dy<24 else SUN[3]
            if dy==0 and abs(x-cx)>R+4 and (x//3)%2: c=(96,66,110)   # the far shore line
        px[x,y]=c
# a few birds
for bx,by in [(22,24),(30,19),(92,30)]:
    for dx,dy in [(-2,-1),(-1,0),(0,0),(1,0),(2,-1)]:
        px[bx+dx,by+dy]=(44,30,60)
im=im.resize((240,240),Image.NEAREST); im.save('/home/claude/anemoia/docs/media/hub.png',optimize=True)
