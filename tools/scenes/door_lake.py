# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: a lake scene as drawn (concept art, 2.4); gen_lake_scenes.py makes the firmware's from it
from common import *
# THE DOOR: a soft green field under a pale sky, a door standing alone, open onto a night full of stars;
# a power line, an empty swing that moves on its own
PAL=[(108,92,150),(160,110,160),(214,132,150),(246,166,138),(255,206,150),   # 0-4 sky: lilac up high to gold at the horizon
     (255,214,190),  # 5 cloud, lit from below
     (196,140,170),  # 6 cloud shade
     (150,150,92),(116,120,78),(86,92,70),(60,64,62),   # 7-10 grass in the evening, warm to dark
     (236,206,214),  # 11 the door, pastel pink
     (196,160,176),  # 12 its shade / frame
     (34,30,70),     # 13 the night inside
     (42,28,54),     # 14 poles, wires, the swing frame
     (255,236,170)]  # 15 the night's stars and the doorknob
HOR=150
bg=BG()
HOR=150
for y in range(HOR):
    for x in range(W):
        dx=x-90; d2=dx*dx/3+(y-HOR)**2
        v=min(1,(HOR-y)/HOR*1.15)-max(0,(5000-d2)/5000)*0.35
        bg.b[y,x]=4-dith(max(0,v),5,x,y)
# the sun, low behind the hill
LAKEY=136                                         # CAT's lake, far off between the field and the sky
for y in range(-30,0):                            # its sun: the same striped half-disc, sitting on the water
    for x in range(-30,31):
        d2=x*x+y*y; band= y>-11 and ((-y)%5)<(11+y)//3
        if d2>30*30 or band: continue
        bg.p(90+x,LAKEY+y,15 if d2<22*22 and y<-6 else (5 if d2<27*27 else 4))
for y in range(LAKEY,HOR+8):
    for x in range(W):
        c=1 if B4[(y>>1)&3][(x>>1)&3]*8+(y-LAKEY)*14<120 else 0
        if (h32(y*9+x//11)&7)==0 and (y-LAKEY)%2==1: c=3
        bg.b[y,x]=c
for y in range(LAKEY+1,HOR+8,2):                  # the sun's road on the water
    w=int(26-(y-LAKEY)*0.8)
    for x in range(90-w,90+w):
        if h32(x//3+y*57)%3==0: bg.p(x,y,4 if (y-LAKEY)<6 else 3)
for x in range(W): bg.p(x,LAKEY,0)                 # the far shore, a thin line
for k,(lx,hh) in enumerate(((150,9),(168,6),(40,7))):   # DOCK's lamp posts, tiny, out on the water
    bg.v(lx,LAKEY+3-hh,LAKEY+3,14); bg.p(lx-1,LAKEY+3-hh,14); bg.p(lx+1,LAKEY+3-hh,14)
# clouds: big soft cumulus, flat bottoms (drawn per frame: they drift) -- here only the static far ones
def cloud(b,cx,cy,s,c1,c2):
    for k in range(7):
        r=h32(int(cx)*31+k)
        ox=(k-3)*s*0.55+((r%7)-3); oy=-abs(k-3)*s*0.12*-1-(r>>8)%int(s*0.4+1)
        rad=s*(0.42+((r>>12)%10)/40)
        for y in range(int(cy+oy-rad),int(cy+1)):
            for x in range(int(cx+ox-rad),int(cx+ox+rad)+1):
                if (x-cx-ox)**2+(y-cy-oy)**2<=rad*rad and 0<=x<W and 0<=y<H:
                    b[y,x]= c2 if y>cy-rad*0.35 and B4[(y>>1)&3][(x>>1)&3]<10 else c1
# the field: gentle rolls, lighter near, darker far
bg.r(0,HOR,W,H,10)
for x in range(W):
    top=HOR-int(4*math.sin(x*0.02+1)+3*math.sin(x*0.05))
    for y in range(top,H):
        d=(y-top)/(H-top+1)
        bg.p(x,y,7+dith(min(1,0.05+(y-HOR)/80),4,x,y))
for x in range(W):
    top=HOR-int(4*math.sin(x*0.02+1)+3*math.sin(x*0.05))
    if abs(x-90)<70 and h32(x)%3: bg.p(x,top,4)
# grass tufts near: strokes
for k in range(260):
    r=h32(k*97+3); x=r%W; y=HOR+12+(r>>8)%(H-HOR-12)
    hgt=2+(y-HOR)//18
    for i in range(hgt): bg.p(x+((r>>20)&1)*(i//2),y-i,7 if (r>>22)&1 else 8)
# power line: poles receding to the right, wires sagging
POLES=[(26,60,150),(118,108,147),(212,128,144)]
for (px,top,base) in POLES:
    w=2 if px<100 else 1
    for dx in range(w): bg.v(px+dx,top,base+ (12 if px<100 else 3),14)
    bg.h(px-8*w,px+9*w,top+3,14); bg.h(px-6*w,px+7*w,top+8,14)
for (a,b) in zip(POLES,POLES[1:]):
    for wy,off in ((3,-7),(3,7),(8,-5)):
        x0=a[0]+off*(2 if a[0]<100 else 1); x1=b[0]+off*(2 if b[0]<100 else 1)*0+off; y0=a[1]+wy; y1=b[1]+wy
        n=x1-x0
        for i in range(n+1):
            t=i/n; bg.p(x0+i, y0+(y1-y0)*t+14*math.sin(math.pi*t),14)
# wires leaving to the left, off screen
for wy,off in ((3,-14),(3,14),(8,-10)):
    x0=26+off; 
    for i in range(0,x0+1):
        t=i/max(1,x0); bg.p(i,60+wy-10*t*(1-t)*2+8*(1-t),14)
# the door: standing alone, a little to the right, open; the night behind it
DX,DY,DW,DH=166,152,22,46
bg.r(DX-2,DY-DH-2,DX+DW+2,DY+1,12)               # frame
bg.r(DX,DY-DH,DX+DW,DY,13)                        # the opening: night
for k in range(30):                                # stars inside
    r=h32(k*71+11); bg.p(DX+1+r%(DW-2),DY-DH+1+(r>>8)%(DH-2),15 if k%3 else 3)
# the door leaf, swung open towards us on the left: a parallelogram
leaf=[(DX,DY-DH),(DX-14,DY-DH-4),(DX-14,DY+6),(DX,DY)]
bg.poly(leaf,11)
for y in range(DY-DH-4,DY+6): bg.p(DX-14,y,12)
bg.p(DX-11,DY-DH//2+1,15); bg.p(DX-11,DY-DH//2+2,12)
# its shadow on the grass
for i in range(30):
    for j in range(3): bg.p(DX+DW+2+i,DY+1+j+i//6,10)
# the swing set on the left, near
SX0,SX1,ST,SB=44,86,150,196
for (xa,xb) in ((SX0,SX0-6),(SX0,SX0+6),(SX1,SX1-6),(SX1,SX1+6)):
    for i in range(SB-ST):
        bg.p(xa+(xb-xa)*i/(SB-ST),ST+i,14)
bg.h(SX0-1,SX1+2,ST,14); bg.h(SX0-1,SX1+2,ST+1,14)
static=bg.b.copy()
yy,xx=np.indices((H,W))
def render(f,fps=15):
    t=f/fps
    b=static.copy()
    # clouds drifting slowly; one passes behind the door's frame
    for k,(x0,y0,s,sp) in enumerate(((20,40,34,1.2),(140,22,28,0.8),(220,70,24,1.0),(90,96,18,0.6))):
        cx=(x0+t*sp*2)%(W+80)-40
        tmp=b.copy(); cloud(tmp,cx,y0,s,5,6)
        m=(tmp!=b)&(static<=4)
        b[m]=tmp[m]
    img=np.array(PAL,np.uint8)[b]
    # the stars beyond the door twinkle
    for k in range(30):
        r=h32(k*71+11); x=DX+1+r%(DW-2); y=DY-DH+1+(r>>8)%(DH-2)
        if (k*3+int(t*3))%7==0: img[y,x]=PAL[13]
    for k,(lx,hh) in enumerate(((150,9),(168,6),(40,7))):
        if (int(t*2)+k)%5: img[LAKEY+3-hh,lx]=PAL[15]
        for j in range(3):
            y=LAKEY+5+j*2; x=lx+int(math.sin(t*2+j+k))
            if b[y,x] in (0,1,3,4): img[y,x]=PAL[15] if j<2 else PAL[4]
    for k in range(18):
        r=h32(k*53+1); y=LAKEY+2+(r%12); x=int((r>>8)%W+t*2*(1+k%2))%W
        for d in range(3+(r>>20)%5):
            if 0<=x+d<W and b[y,x+d] in (0,1): img[y,x+d]=PAL[2]
    # the swing moves by itself, slow
    ang=0.35*math.sin(t*1.6)
    for cxo in (58,72):
        L=30
        x2=cxo+L*math.sin(ang); y2=ST+2+L*math.cos(ang)
        for i in range(L):
            img[int(ST+2+i*math.cos(ang)),int(cxo+i*math.sin(ang))]=PAL[14]
    sx=58+30*math.sin(ang); sy=ST+2+30*math.cos(ang)
    img[int(sy):int(sy)+2,int(sx)-1:int(sx)+16]=PAL[12]
    # a few motes / pollen floating up
    for k in range(14):
        r=h32(k*19+5); px=(r%W+t*6*(1+k%3))%W; py=H-((r>>8)%H+t*8*(1+k%2))%H
        img[int(py),int(px)]=PAL[5]
    # dream haze: soften, milky top
    img=(img.astype(int)*0.9+np.array([255,200,170])*0.1).astype(np.uint8)
    img[1::2]=(img[1::2].astype(int)*95//100).astype(np.uint8)
    return img
save(render,'/tmp/dream/door_lake_still.png','/tmp/dream/door_lake_anim.gif')
print('ok')
