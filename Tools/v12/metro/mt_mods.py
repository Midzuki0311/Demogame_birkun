import sys,math,pickle; sys.path.insert(0,'/mnt/user-data/outputs/v12/mall'); from mesh import Mesh; from shapely.geometry import *
O={}
def new(n): O[n]=Mesh(); return O[n]
def fr(m,x0,x1,z0,z1,y0,y1,mt): m.prism(box(x0,y0,x1,y1),z0,z1,mt)
m=new('MT_Bench'); fr(m,-1.1,1.1,.42,.48,-.24,.24,'MT_Wood'); [fr(m,x-.05,x+.05,0,.42,-.2,.2,'MT_Steel') for x in(-.8,.8)]; fr(m,-1.1,1.1,.62,.86,.20,.24,'MT_Wood'); [fr(m,x-.02,x+.02,.45,.8,.18,.22,'MT_Steel') for x in(-.8,.8)]
# car: x along, doors look to -y. floor 0 is the platform level
L,W,H=9.5,1.36,2.55; m=new('MT_Car'); g=new('MT_CarGlass'); doors=[-7.0,-2.35,2.35,7.0]; dw=.66
def q(m,P,mt,two=False): m.face(P,mt); (m.face(P[::-1],mt) if two else None)
fr(m,-L,L,-.12,0,-W,W,'MT_FDark'); fr(m,-L+.3,L-.3,-.75,-.12,-W+.15,W-.15,'MT_Black')
for bx in(-6.3,6.3):
    for ax in(-1.05,1.05):
        for sy in(-.8,.8):
            c=[(bx+ax+.39*math.cos(t),-.72+.39*math.sin(t)) for t in [i/16*6.283 for i in range(16)]]
            for (a,b),(e,f) in zip(c,c[1:]+c[:1]): q(m,[(a,sy-.07,b),(e,sy-.07,f),(e,sy+.07,f),(a,sy+.07,b)],'MT_Steel')
            m.face([(a,sy-.07,b) for a,b in c][::-1],'MT_Steel'); m.face([(a,sy+.07,b) for a,b in c],'MT_Steel')
def side(s):      # outer and inner skin with windows and doors
    y0,y1=(-W,-W+.09) if s<0 else (W-.09,W); segs=[]; x=-L
    for d in doors: segs.append((x,d-dw,0)); segs.append((d-dw,d+dw,1)); x=d+dw
    segs.append((x,L,0))
    for a,b,k in segs:
        if k==0:
            fr(m,a,b,-.12,.30,y0,y1,'MT_CarBlue'); fr(m,a,b,.30,.95,y0,y1,'MT_CarWhite'); fr(m,a,b,.95,1.02,y0,y1,'MT_CarBlue'); fr(m,a,b,1.86,H,y0,y1,'MT_CarWhite'); n=max(1,round((b-a)/1.6)); w=(b-a)/n
            for i in range(n):
                u0,u1=a+i*w,a+(i+1)*w; fr(m,u0,u0+.10,1.02,1.86,y0,y1,'MT_CarWhite'); fr(m,u1-.10,u1,1.02,1.86,y0,y1,'MT_CarWhite'); q(g,[(u0+.1,(y0+y1)/2,1.02),(u1-.1,(y0+y1)/2,1.02),(u1-.1,(y0+y1)/2,1.86),(u0+.1,(y0+y1)/2,1.86)],'IN_Glass')
        else:
            fr(m,a,b,1.98,H,y0,y1,'MT_CarWhite'); fr(m,a,a+.04,0,1.98,y0,y1,'MT_Steel'); fr(m,b-.04,b,0,1.98,y0,y1,'MT_Steel')
            op=s<0      # the platform side is open
            for u0,u1 in (((a-.58,a+.02),(b-.02,b+.58)) if op else ((a,(a+b)/2-.01),((a+b)/2+.01,b))):
                yy=(y0-.05,y0-.01) if op else (y0+.02,y0+.06); fr(m,u0,u1,.02,.95,*yy,'MT_CarBlue'); fr(m,u0,u0+.09,.95,1.95,*yy,'MT_CarBlue'); fr(m,u1-.09,u1,.95,1.95,*yy,'MT_CarBlue'); fr(m,u0,u1,1.80,1.95,*yy,'MT_CarBlue'); q(g,[(u0+.09,sum(yy)/2,.95),(u1-.09,sum(yy)/2,.95),(u1-.09,sum(yy)/2,1.80),(u0+.09,sum(yy)/2,1.80)],'IN_Glass')
side(-1); side(1)
P=[(W*math.cos(t),H+.42*math.sin(t)) for t in [math.pi*i/12 for i in range(13)]]
for (a,b),(c,d) in zip(P,P[1:]): q(m,[(-L,a,b),(L,a,b),(L,c,d),(-L,c,d)],'MT_Steel'); q(m,[(-L,c*.94,d-.10),(L,c*.94,d-.10),(L,a*.94,b-.10),(-L,a*.94,b-.10)],'MT_CarIn')
for x,s in((-L,1),(L,-1)):
    fr(m,x if s>0 else x-.08,x+.08 if s>0 else x,-.12,H,-W,-.42,'MT_CarWhite'); fr(m,x if s>0 else x-.08,x+.08 if s>0 else x,-.12,H,.42,W,'MT_CarWhite'); fr(m,x if s>0 else x-.08,x+.08 if s>0 else x,2.0,H,-.42,.42,'MT_CarWhite'); fr(m,x if s>0 else x-.04,x+.04 if s>0 else x,0,2.0,-.42,.42,'MT_CarBlue'); m.face([(x,a,b) for a,b in P][::-1 if s>0 else 1],'MT_CarWhite')
fr(m,-L,L,H+.17,H+.20,-.5,-.3,'MT_LED'); fr(m,-L,L,H+.17,H+.20,.3,.5,'MT_LED')
for a,b in((-L+.15,-7.75),(-6.2,-3.1),(-1.6,1.6),(3.1,6.2),(7.75,L-.15)):
    for s in(-1,1): y0,y1=sorted((s*(W-.12),s*(W-.62))); fr(m,a,b,.40,.50,y0,y1,'MT_Seat'); y2,y3=sorted((s*(W-.10),s*(W-.18))); fr(m,a,b,.50,.95,y2,y3,'MT_Seat'); fr(m,a,b,0,.40,*sorted((s*(W-.12),s*(W-.5))),'MT_CarIn'); [fr(m,x-.02,x+.02,0,H+.12,s*(W-.62)-.02,s*(W-.62)+.02,'MT_Steel') for x in(a,b)]
    for s in(-.72,.72): fr(m,a,b,1.98,2.02,s-.02,s+.02,'MT_Steel')
pickle.dump({k:v.dump() for k,v in O.items()},open('mt_mods.pkl','wb')); print({k:len(v.f) for k,v in O.items()})
