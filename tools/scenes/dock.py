# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: a lake scene as drawn (concept art, 2.4); gen_lake_scenes.py makes the firmware's from it
from common import *
PAL=[(91,74,120),(117,92,140),(147,112,160),(176,136,170),(204,159,176),(227,182,182),(242,203,187),
     (255,238,204),(255,198,152),(238,142,140),(62,46,84),(108,80,122),(18,10,20),(98,76,92),(40,24,28),(255,202,140)]
SUN,SUN2,SUN3,LAKE,LAKE2,DARK,WOOD,DARK2,RIM=7,8,9,10,11,12,13,14,15
HOR=128; CX=120; SR=62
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
            v=(y-HOR)*255//70
            c=LAKE2 if v+B4[(y>>1)&3][(x>>1)&3]*8<160 else LAKE
            if (h32(y*9+x//13)&15)==0 and (y-HOR)%3==1: c=4
        bg.b[y,x]=c
for y in range(-SR,0):
    for x in range(-SR,SR+1):
        d2=x*x+y*y; band= y>-22 and ((-y)%9)<(22+y)//6
        if d2>SR*SR or band: continue
        bg.p(CX+x,HOR+y,SUN3 if d2>56*56 else (SUN2 if d2>40*40 or y>-12 else SUN))
for x in range(W): bg.v(x,HOR-1-int(1+math.sin(x*0.09)),HOR+1,LAKE)
for y in range(HOR+1,H,2):
    w=int(SR*0.9-(y-HOR)*0.25)
    for x in range(CX-w,CX+w):
        if h32(x//3+y*57)%4==0: bg.p(x,y,SUN3 if y<HOR+30 else 4)
# the dock: a boardwalk winding away to the sun. Eye E above the water, a plank floor
E,F,WD,DH=1.0,60.0,0.55,0.12          # (DH: the deck's height over the water)
def xc(z): return 0.85*z*math.sin(z*0.95-0.6)*min(1,z/1.3)
def sy(z,hgt=DH): return HOR+(E-hgt)*F/z
def sx(z,u): return CX+u*F/z
# pilings: posts under the deck at its edges, every so often, into the water
for zz in np.arange(0.7,24,0.9):
    c=xc(zz); ytop=sy(zz); ywat=HOR+E*F/zz
    for u in (c-WD,c+WD):
        x=sx(zz,u); w=max(1,int(0.05*F/zz))
        for dx in range(w): bg.v(int(x)+dx,int(ytop)+1,int(ywat)+1,DARK)
# scanlines from far to near; the pilings below the deck's edges, and its side where it turns
zs=[]
for y in range(HOR+2,H+40):
    z=(E-DH)*F/(y-HOR); zs.append((y,z))
for (y,z) in zs:
    if y>=H: continue
    c=xc(z); l=sx(z,c-WD); r=sx(z,c+WD)
    zn=(E-DH)*F/(y+1-HOR)
    seam=int(z*5)!=int(zn*5)
    for x in range(int(l),int(r)+1):
        if seam and z<9: col=DARK2
        else: col=WOOD
        bg.p(x,y,col)
    if z<4.5 and not seam:                        # board ends, staggered row by row; nail heads near
        row=int(z*5)
        for j in range(3):
            uu=((h32(row*7+j)%1000)/1000)*2-1
            xj=int(sx(z,c+uu*WD))
            if l<xj<r: bg.p(xj,y,DARK2)
        if z<1.6 and (int(zn*5)!=int(((E-DH)*F/(y+2-HOR))*5)):
            for uu in (-0.8,-0.3,0.2,0.7): bg.p(int(sx(z,c+uu*WD)),y,DARK2)
    # the edges: lit where they face the sun's side of the turn
    slope=xc(z*1.02)-xc(z)
    bg.p(int(l),y,RIM if slope<0 else DARK2); bg.p(int(r),y,RIM if slope>0 else DARK2)
    # the deck's thickness, below the edges
    th=max(1,int(DH*F/z*0.5))
    for k in range(th): bg.p(int(l),y+1+k,DARK2); bg.p(int(r),y+1+k,DARK2)
# a low railing: posts along both edges, a rope between them sagging a little
RAIL=0.28
prev={-1:None,1:None}
for zz in np.arange(0.62,3.3,0.42):
    c=xc(zz)
    for side in (-1,1):
        u=c+side*WD; x=sx(zz,u); yb=sy(zz); yt=HOR+(E-DH-RAIL)*F/zz
        w=max(1,int(0.035*F/zz))
        for dx in range(w): bg.v(int(x)+dx-(w-1)*(side>0),int(yt),int(yb),DARK2)
        bg.p(int(x),int(yt),RIM if side*(xc(zz*1.02)-c)>0 or zz<3 else DARK2)
        if prev[side] is not None:
            (x0,y0)=prev[side]; n=int(abs(x-x0))+int(abs(yt-y0))+1
            for i in range(n+1):
                t=i/n; bg.p(x0+(x-x0)*t, y0+(yt-y0)*t+ (2.2/zz)*math.sin(math.pi*t), DARK2 if zz>2.5 else DARK)
        prev[side]=(x,yt)
# a rowboat tied at the right, near
BZ,BU=1.55,0.0
BOAT=None
# lamp posts along the dock, alternating sides, and more out on the lake, spread wide (tall, a lantern each)
LAMPS=[]
for i,zz in enumerate((1.6,2.5,3.6,5.2,7.5)):
    side=1 if i%2 else -1; u=xc(zz)+side*(WD+0.02)
    LAMPS.append((zz,u,DH,1.5))
for (zz,x) in ((1.9,52),(2.6,96),(3.0,216),(3.6,28),(4.4,192),(5.5,138),(7.0,40),(9.0,212),(11.0,112)):
    LAMPS.append((zz,(x-CX)*zz/F,0.0,2.0))
LAMPS.sort(key=lambda a:-a[0])
LSCR=[]
for (zz,u,base,hh) in LAMPS:
    x=int(sx(zz,u)); yb=int(HOR+(E-base)*F/zz); yt=int(HOR+(E-base-hh)*F/zz)
    w=max(1,int(0.09*F/zz))
    for dx in range(w): bg.v(x+dx,yt,yb,DARK)
    arm=max(4,int(0.30*F/zz)); bg.h(x-arm//2,x+arm//2+w,yt,DARK)
    lb=max(2,int(0.12*F/zz))
    bg.r(x-lb//2,yt-lb,x+lb//2+w,yt,DARK)       # its lantern
    LSCR.append((x,yt-lb//2,yb,zz,base))
# the near end: you stand on it (the bottom rows are deck)
static=bg.b.copy()
CLOUD_SHAPE=[]
for k in range(5):
    parts=[]
    for i in range(7):
        r=h32(k*131+i*17)
        ox=(i-3)*0.32+((r%100)/100-0.5)*0.15
        rr=0.30+((r>>8)%100)/100*0.22-abs(i-3)*0.035
        parts.append((ox,-rr*0.55,rr))
    CLOUD_SHAPE.append(parts)
def render(f,fps=15):
    t=f/fps
    img=np.array(PAL,np.uint8)[static]
    def put(x,y,c):
        if 0<=x<W and 0<=y<H: img[y,x]=c
    lake=(static==LAKE)|(static==LAKE2)|(static==4)|(static==SUN3)
    # clouds: long low streaks, lit from below, drifting slowly (over the sun too)
    sky=(static<=9)&(np.arange(H)[:,None]<HOR-2)
    # clouds: long sunset streaks, bigger now, their edges frayed by the dither (no outline); lit from below
    for k,(cy,cx0,ln,th,sp) in enumerate(((44,30,170,14,1.0),(70,170,130,10,0.7),(92,20,100,7,1.3),(108,190,90,5,0.9),(22,140,120,9,0.5),(116,80,60,4,1.1))):
        cx=(cx0+t*sp*1.5)%(W+200)-100
        for i in range(-ln//2,ln//2):
            prof=1-(2*i/ln)**2
            x=int(cx+i)
            if not 0<=x<W or prof<=0: continue
            wob=math.sin(i*0.21+k)*1.5+math.sin(i*0.07+k*2)*2.5
            tt=th*prof**0.7+wob
            bot=cy+int(math.sin(i*0.05+k)*1.5)
            for j in range(int(tt)+3):
                y=bot-j
                if not (0<=y<H and sky[y,x]): continue
                edge=(j-tt)/3+0.5                          # >0: the frayed rim, fading out
                bb=B4[(y>>1)&3][(x>>1)&3]/16
                if edge>0 and bb<edge: continue
                if prof<0.25 and bb<(0.25-prof)*4: continue  # (the ends fray too)
                up=j/max(1,tt)
                if up<0.15: c=7
                elif up<0.35: c=6 if bb<0.6 else 7
                elif up<0.6: c=5 if bb<0.6 else 6
                else: c=4 if bb<0.5 else 5
                if cy>100 and up<0.35: c=8
                img[y,x]=PAL[c]
    for k in range(45):
        r=h32(k*131+3); y=HOR+3+(r%(H-HOR-3)); x0=int((r>>8)%W+t*(3+(k%3)))%W; L=4+(r>>16)%14
        for x in range(x0,min(W,x0+L)):
            if lake[y,x]: img[y,x]=PAL[4] if (y-HOR)<40 else PAL[3]
    for i,(x,yt,yb,zz,base) in enumerate(LSCR):
        g=0.75+0.25*math.sin(t*1.2+i*1.7)
        rad=max(1,int(0.16*F/zz*g)+1)
        for y in range(yt-rad,yt+rad+1):
            for xx in range(x-rad,x+rad+2):
                if (xx-x)**2+(y-yt)**2<=rad*rad and B4[(y>>1)&3][(xx>>1)&3]<9: put(xx,y,PAL[RIM])
        put(x,yt,PAL[SUN]); put(x+1,yt,PAL[SUN])
        ywat=int(HOR+E*F/zz)+1
        n=int(14*min(1,2/zz))+3
        for k in range(n):
            y=ywat+k*2+int(math.sin(t*2+k+i))
            xx=x+int(1.5*math.sin(t*1.7+k*1.3+i))
            if 0<=y<H:
                for d in range(max(1,int(0.06*F/zz))+1):
                    if 0<=xx+d<W and lake[y,xx+d]: img[y,xx+d]=PAL[RIM] if k<n*0.6 else PAL[SUN3]
    # the rowboat, tied at the right of the near dock, bobbing
    bob=math.sin(t*1.4)*1.2
    bx=int(sx(1.7,xc(1.7)+WD+0.42)); by=int(HOR+E*F/1.7+bob)
    for i in range(-16,17):
        d=int(5*(1-(i/16)**2))
        for j in range(d): 
            if 0<=bx+i<W and 0<=by-j+2<H: img[by-j+2,bx+i]=PAL[DARK] if j<d-1 else PAL[WOOD]
        if 0<=bx+i<W and 0<=by-d+2<H: img[by-d+2,bx+i]=PAL[RIM] if i<0 else PAL[WOOD]
    for i in range(-14,15,2):
        y=by+4+int(math.sin(t*2+i*0.3)); 
        if 0<=bx+i<W and 0<=y<H and lake[y,bx+i]: img[y,bx+i]=PAL[4]
    rx0=int(sx(1.62,xc(1.62)+WD)); ry0=int(HOR+(E-DH-RAIL)*F/1.62)
    for i in range(21):                               # its rope to a post
        tt=i/20; img[min(H-1,int(ry0+(by-2-ry0)*tt+3*math.sin(math.pi*tt))),min(W-1,int(rx0+(bx-10-rx0)*tt))]=PAL[DARK2]
    for k in range(12):
        r=h32(k*29+1); px=(r%W+6*math.sin(t*0.4+k))%W; py=HOR+40-((r>>8)%90+t*5)%110
        if 0<=py<H: put(int(px),int(py),PAL[SUN])
    img[1::2]=(img[1::2].astype(int)*95//100).astype(np.uint8)
    return img
save(render,'/tmp/dream/dock_still.png','/tmp/dream/dock_anim.gif')
print('ok')
