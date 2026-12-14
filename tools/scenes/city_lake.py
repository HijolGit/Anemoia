# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: a lake scene as drawn (concept art, 2.4); gen_lake_scenes.py makes the firmware's from it
from common import *
PAL=[(91,74,120),(117,92,140),(147,112,160),(176,136,170),(204,159,176),(227,182,182),(242,203,187),
     (255,238,204),(255,198,152),(238,142,140),(62,46,84),(108,80,122),(18,10,20),(98,76,92),(40,24,28),(255,202,140)]
SUN,SUN2,SUN3,LAKE,LAKE2,DARK,MAUVE,DARK2,RIM=7,8,9,10,11,12,13,14,15
HOR=150; CX=120; SR=58
bg=BG()
for y in range(H):
    for x in range(W):
        if y<HOR:
            dx=x-CX; dy=y-HOR; v=y*255//HOR; d2=dx*dx//3+dy*dy
            if d2<16000: v+=(16000-d2)*50//16000
            v=max(0,min(255,v)); q=v*6; b=q>>8
            if b<6 and (q&255)>B4[(y>>1)&3][(x>>1)&3]*16+8: b+=1
            c=b
        else:
            v=(y-HOR)*255//60
            c=LAKE2 if v+B4[(y>>1)&3][(x>>1)&3]*8<160 else LAKE
            if (h32(y*9+x//13)&15)==0 and (y-HOR)%3==1: c=4
        bg.b[y,x]=c
for y in range(-SR,0):
    for x in range(-SR,SR+1):
        d2=x*x+y*y; band= y>-22 and ((-y)%9)<(22+y)//6
        if d2>SR*SR or band: continue
        bg.p(CX+x,HOR+y,SUN3 if d2>52*52 else (SUN2 if d2>38*38 or y>-12 else SUN))
# the far shore: the city, a soft mauve silhouette against the sun (far layer), a darker one nearer
x=0
while x<W:
    w=5+h32(x+7)%9; hgt=4+h32(x*3+1)%16
    if 100<x<112: hgt=34; w=6
    bg.r(x,HOR-hgt,x+w,HOR,MAUVE)
    if h32(x+99)%6==0: bg.v(x+w//2,HOR-hgt-6,HOR-hgt,MAUVE)
    x+=w+h32(x+3)%2
WIN=[]
x=0
while x<W:
    w=8+h32(x+17)%12; hgt=6+h32(x*5+3)%14
    if 150<x<175: hgt=24
    bg.r(x,HOR-hgt,x+w,HOR+1,DARK2)
    for wy in range(HOR-hgt+3,HOR-1,3):
        for wx in range(x+2,x+w-1,3):
            if h32(wx*31+wy)%3==0 and wx<W: WIN.append((wx,wy))
    x+=w+1+h32(x+5)%5
# the factory on the left of the far shore: a sawtooth hall, two stacks; a crane on the right
for x in range(14,64):
    k=(x-14)%10; bg.v(x,HOR-10-k*5//10,HOR+1,DARK2)
STACKS=[(24,HOR-46,3),(40,HOR-38,2)]
for (sx,top,r) in STACKS:
    for y in range(top,HOR): bg.h(sx-r,sx+r+1,y,DARK2)
    bg.h(sx-r,sx+r+1,top+4,MAUVE)
CR=196
bg.v(CR,HOR-56,HOR,DARK2); bg.v(CR+2,HOR-56,HOR,DARK2)
for y in range(HOR-56,HOR,3): bg.p(CR+1,y,DARK2)
bg.h(CR-40,CR+12,HOR-56,DARK2); bg.h(CR-40,CR+4,HOR-54,DARK2)
for x in range(CR-40,CR+4,3): bg.p(x,HOR-55,DARK2)
bg.r(CR+6,HOR-58,CR+12,HOR-52,DARK2)
bg.v(CR-30,HOR-54,HOR-40,DARK2)
# the near shore: a concrete embankment with a railing, a lamp, reeds
for x in range(W):
    t=212+int(2*math.sin(x*0.05))
    bg.v(x,t,H,DARK)
    bg.p(x,t,MAUVE if abs(x-CX)<70 else DARK2)
for x in range(0,W,12): bg.v(x,t-14+2,t,DARK)
bg.h(0,W,200,DARK); bg.h(0,W,206,DARK)
LMX=200; bg.v(LMX,168,212,DARK); bg.v(LMX+1,168,212,DARK); bg.h(LMX-4,LMX+6,168,DARK)
for k in range(30):
    r=h32(k*91+5); x=r%60; hh=6+(r>>8)%12
    for i in range(hh): bg.p(x+(i*((r>>16)%3-1))//6,212-i,DARK)
static=bg.b.copy()
def render(f,fps=15):
    t=f/fps; beat=t*96/60
    img=np.array(PAL,np.uint8)[static]
    def put(x,y,c):
        if 0<=x<W and 0<=y<H: img[y,x]=c
    sky=(static<=9)&(np.arange(H)[:,None]<HOR-2)
    for k,(cy,cx0,ln,th,sp) in enumerate(((40,30,170,14,1.0),(68,170,130,10,0.7),(90,20,100,7,1.3),(112,190,90,5,0.9),(20,140,120,9,0.5))):
        cx=(cx0+t*sp*1.5)%(W+200)-100
        for i in range(-ln//2,ln//2):
            prof=1-(2*i/ln)**2; x=int(cx+i)
            if not 0<=x<W or prof<=0: continue
            wob=math.sin(i*0.21+k)*1.5+math.sin(i*0.07+k*2)*2.5; tt=th*prof**0.7+wob
            bot=cy+int(math.sin(i*0.05+k)*1.5)
            for j in range(int(tt)+3):
                y=bot-j
                if not (0<=y<H and sky[y,x]): continue
                edge=(j-tt)/3+0.5; bb=B4[(y>>1)&3][(x>>1)&3]/16
                if edge>0 and bb<edge: continue
                if prof<0.25 and bb<(0.25-prof)*4: continue
                up=j/max(1,tt)
                c=7 if up<0.15 else (6 if bb<0.6 else 7) if up<0.35 else (5 if bb<0.6 else 6) if up<0.6 else (4 if bb<0.5 else 5)
                if cy>100 and up<0.35: c=8
                img[y,x]=PAL[c]
    lake=(static==LAKE)|(static==LAKE2)|(static==4)
    for k in range(40):
        r=h32(k*131+3); y=HOR+3+(r%(H-HOR-3)); x0=int((r>>8)%W+t*(3+(k%3)))%W; L=4+(r>>16)%14
        for x in range(x0,min(W,x0+L)):
            if 0<=y<H and lake[y,x]: img[y,x]=PAL[4] if (y-HOR)<30 else PAL[3]
    # the sun's road
    for y in range(HOR+1,212,2):
        w=int(SR*0.8-(y-HOR)*0.4)
        for x in range(CX-w,CX+w):
            if lake[y,x] and h32(x//3+y*57+int(t*3)*7)%4==0: img[y,x]=PAL[SUN3 if y<HOR+20 else 4]
    # the city's windows light up as the evening comes (a loop), and shine on the water
    n=int((t%8)/8*len(WIN))
    for i,(wx,wy) in enumerate(WIN):
        if h32(i*7)%len(WIN)<n:
            img[wy,wx]=PAL[RIM]
            if i%3==0:
                for k in range(3):
                    y=HOR+2+wy%5+k*3; xx=wx+int(math.sin(t*2+k+i))
                    if 0<=y<H and 0<=xx<W and lake[y,xx]: img[y,xx]=PAL[SUN3]
    # smoke, lilac, drifting off the stacks
    for si,(sx,top,r) in enumerate(STACKS):
        for p in range(16):
            age=((t*0.25+p/16+si*0.4)%1.0)
            px=sx+age*age*60+1.5*math.sin(age*7+p); py=top-2-age*34; rad=2+age*7
            for yy in range(int(py-rad),int(py+rad)+1):
                for xx in range(int(px-rad),int(px+rad)+1):
                    if 0<=xx<W and 0<=yy<H and (xx-px)**2+(yy-py)**2<=rad*rad and B4[(yy>>1)&3][(xx>>1)&3]<(1.1-age)*12:
                        img[yy,xx]=PAL[3] if age<0.5 else PAL[2]
    # red lights on the beat
    if (beat%1)<0.25:
        for (x,y) in ((24,HOR-47),(40,HOR-39),(CR+1,HOR-57),(106,HOR-41)): put(x,y,(255,70,70))
    # the near lamp, lit, and its light on the water
    g=0.8+0.2*math.sin(t*1.3); rad=int(4*g)+1
    for y in range(168-rad,169+rad):
        for x in range(LMX-rad,LMX+rad+2):
            if (x-LMX)**2+(y-168)**2<=rad*rad and B4[(y>>1)&3][(x>>1)&3]<9: put(x,y,PAL[RIM])
    put(LMX,168,PAL[SUN]); put(LMX+1,168,PAL[SUN])
    # a slow boat crossing far off
    bx=int((t*6)%(W+40))-20
    for i in range(-5,6): put(bx+i,HOR+6,PAL[DARK2])
    put(bx+2,HOR+5,PAL[RIM])
    img[1::2]=(img[1::2].astype(int)*95//100).astype(np.uint8)
    return img
save(render,'/tmp/dream/citylake_still.png','/tmp/dream/citylake_anim.gif',still=80)
print('ok')
