import math,random,pickle,numpy as np
from mesh import Mesh; from shapely.geometry import *
R=random.Random(7); O={}
def new(n): O[n]=Mesh(); return O[n]
def frame(m,x0,x1,z0,z1,y0,y1,mt): # box by limits
    m.prism(box(x0,y0,x1,y1),z0,z1,mt)
def tri(m,P,mt): m.face(P,mt)
# --- glass storey: slim dark frame, panes come apart
def grid(m,mt='ML_Trim'):
    for i in range(4): x=-3+i*2; frame(m,x-.05 if i else x,x+.05 if i<3 else x,0,6,-.04,.14,mt)
    for z0,z1 in((0,.15),(3.0,3.05),(5.3,5.5)): frame(m,-3,3,z0,z1,-.06,.14,mt)
m=new('ML_FG'); grid(m); frame(m,-3,3,5.5,6,-.10,.16,'ML_Trim'); frame(m,-3,3,5.62,5.70,-.13,-.10,'IN_LED')
m=new('ML_FS'); grid(m); frame(m,-3,3,5.5,6,-.1,.16,'ML_Trim')
for i in range(15): x=-2.9+i*.4; frame(m,x-.035,x+.035,.1,6.2,-.75,-.12,'ML_Bronze')
for z in(1.5,4.4): frame(m,-3,3,z,z+.08,-.5,-.42,'ML_Trim')
# --- white marble with an eight-pointed star in every plate
m=new('ML_FM')
def star(cx,cz,r,d,mt,yb):
    P=[(cx+(r if i%2==0 else r*.62)*math.sin(i*math.pi/8),cz+(r if i%2==0 else r*.62)*math.cos(i*math.pi/8)) for i in range(16)]
    for i in range(16): a,b=P[i],P[(i+1)%16]; m.face([(a[0],yb,a[1]),(cx,yb-d if i%2 else yb-d*.98,cz),(b[0],yb,b[1])],mt)
for i in range(3):
    for j in range(3):
        x0,x1,z0,z1=-3+i*2+.012,-1+i*2-.012,j*2+.012,j*2+2-.012; y=-.10; m.face([(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],'ML_Marble'); 
        for a,b in(((x0,z0),(x1,z0)),((x1,z0),(x1,z1)),((x1,z1),(x0,z1)),((x0,z1),(x0,z0))): m.face([(a[0],y,a[1]),(a[0],0,a[1]),(b[0],0,b[1]),(b[0],y,b[1])],'ML_Marble')
        cx,cz=(x0+x1)/2,(z0+z1)/2; star(cx,cz,.80,.09,'ML_Marble',y-.002); star(cx,cz,.36,.07,'ML_Gold' if (i+j)%2 else 'ML_Marble',y-.075)
frame(m,-3,3,0,6,-.02,0,'ML_Trim')
# --- brown vertical boards
m=new('ML_FB'); frame(m,-3,3,0,6,-.03,0,'ML_Trim'); x=-3
while x<2.99: w=R.choice([.3,.45,.6]); w=min(w,3-x); d=R.choice([.06,.14,.22]); frame(m,x+.012,x+w-.012,0,6,-d,-.03,R.choice(['ML_Brown','ML_Brown','ML_Beige'])); x+=w
# --- triangles in greens and greys
m=new('ML_FT'); n=4; s=1.5
for i in range(n):
    for j in range(n):
        x0,z0=-3+i*s,j*s; A,B,C,D_=(x0,z0),(x0+s,z0),(x0+s,z0+s),(x0,z0+s); T=[(A,B,C),(A,C,D_)] if (i+j)%2 else [(A,B,D_),(B,C,D_)]
        for t in T: c=(sum(p[0] for p in t)/3,sum(p[1] for p in t)/3); d=R.choice([.03,.12,.20]); q=[(c[0]+(p[0]-c[0])*.97,-d-.02,c[1]+(p[1]-c[1])*.97) for p in t]; mt=R.choice(['ML_GreenA','ML_GreenB','ML_GreenC','ML_Trim']); m.face(q,mt); [m.face([q[a],(q[a][0],0,q[a][2]),(q[b][0],0,q[b][2]),q[b]],mt) for a,b in((0,1),(1,2),(2,0))]
frame(m,-3,3,0,6,-.02,0,'ML_Trim')
# --- gold pyramids
m=new('ML_FP'); frame(m,-3,3,0,6,-.02,0,'ML_Trim')
for i in range(5):
    for j in range(5):
        s=1.2; x,z=-3+i*s+s/2,j*s+s/2; h=s/2-.012; P=[(x-h,-.03,z-h),(x+h,-.03,z-h),(x+h,-.03,z+h),(x-h,-.03,z+h)]; ap=(x+R.uniform(-.12,.12),-.34,z+R.uniform(-.12,.12)); [m.face([P[a],P[(a+1)%4],ap],'ML_Gold') for a in range(4)]
# --- balustrade, one metre: white band below, oak slats, glass, steel rail
m=new('ML_Balus'); frame(m,-.5,.5,-.85,.06,-.10,.06,'IN_White'); frame(m,-.5,.5,-.80,-.77,-.115,-.10,'IN_LED')
for i in range(8): x=-.5+(i+.5)/8; frame(m,x-.024,x+.024,.06,.84,-.075,-.015,'ML_Oak')
frame(m,-.5,.5,.84,.88,-.08,-.01,'ML_Oak'); m.face([(-.5,-.045,.88),(.5,-.045,.88),(.5,-.045,1.10),(-.5,-.045,1.10)],'IN_Glass'); frame(m,-.5,.5,1.10,1.15,-.08,-.01,'IN_Steel')
# --- escalator: 6 up, 10.5 along +y
m=new('ML_Escal'); L,H=10.5,6.; n=30; w=.5
f=lambda y:min(H,max(0,(y-.55)/(L-1.1)*H))
for i in range(n):
    y0,y1=.55+(L-1.1)*i/n,.55+(L-1.1)*(i+1)/n; z=H*(i+1)/n-.02; m.face([(-w,y0,z-H/n),(w,y0,z-H/n),(w,y0,z),(-w,y0,z)],'ML_Step'); m.face([(-w,y0,z),(w,y0,z),(w,y1,z),(-w,y1,z)],'ML_Step'); m.face([(-w,y0,z+.002),(w,y0,z+.002),(w,y0+.03,z+.002),(-w,y0+.03,z+.002)],'ML_Yellow')
for y0,y1,z in((-.5,.55,.03),(L-.55,L+.5,H+.03)): frame(m,-w-.12,w+.12,z-.05,z,y0,y1,'IN_Steel')
def prof(o0,o1,ys): return [(y,f(y)+o0) for y in ys],[(y,f(y)+o1) for y in ys]
ys=[-.45,.0,.55,L-.55,L,L+.45]
for sx in(-1,1):
    for (o0,o1,mt,x0,x1) in((.0,.16,'IN_Steel',w,w+.13),(.16,.92,'IN_Glass',w+.05,w+.062),(.92,1.0,'IN_Dark',w+.0,w+.11)):
        for a,b in zip(ys,ys[1:]):
            X0,X1=sorted((sx*x0,sx*x1)); p=[(X0,a,f(a)+o0),(X1,a,f(a)+o0),(X1,b,f(b)+o0),(X0,b,f(b)+o0)]; q=[(X0,a,f(a)+o1),(X1,a,f(a)+o1),(X1,b,f(b)+o1),(X0,b,f(b)+o1)]
            if mt=='IN_Glass': m.face([p[0],p[3],q[3],q[0]],mt); continue
            m.face(q,mt); m.face(p[::-1],mt); m.face([p[0],p[1],q[1],q[0]],mt); m.face([p[1],p[2],q[2],q[1]],mt); m.face([p[2],p[3],q[3],q[2]],mt); m.face([p[3],p[0],q[0],q[3]],mt)
    X=sx*(w+.14); P=[(X,-.45,.16),(X,.55,.16),(X,L-.55,H+.16),(X,L+.45,H+.16),(X,L+.45,H-.75),(X,L-.3,H-.75),(X,.9,-.0),(X,-.45,0)]; m.face(P if sx>0 else P[::-1],'IN_Steel')
P=[(.9,0.),(L-.3,H-.75),(L+.45,H-.75)]
for a,b in zip(P,P[1:]): m.face([(-w-.14,a[0],a[1]),(-w-.14,b[0],b[1]),(w+.14,b[0],b[1]),(w+.14,a[0],a[1])],'ML_Trim')
# --- column, one storey high
m=new('ML_Column'); m.cyl(0,0,0,6,.42,'IN_White',32); m.cyl(0,0,0,.05,.55,'IN_Steel',32)
# --- things
m=new('RopePost'); m.cyl(0,0,0,.03,.17,'ML_Gold',20); m.cyl(0,0,.03,.95,.025,'ML_Gold',12); m.cyl(0,0,.95,1.02,.045,'ML_Gold',12,.02)
N=14; pr=None
for i in range(N+1):
    t=i/N; p=(t*1.95,0,.88-.26*4*t*(1-t)); 
    if pr:
        for a in range(6): c0,s0,c1,s1=[g*.018 for g in(math.cos(a*math.pi/3),math.sin(a*math.pi/3),math.cos((a+1)*math.pi/3),math.sin((a+1)*math.pi/3))]; m.face([(pr[0],c0,pr[2]+s0),(p[0],c0,p[2]+s0),(p[0],c1,p[2]+s1),(pr[0],c1,pr[2]+s1)],'ML_Rope')
    pr=p
m=new('ML_Planter'); m.cyl(0,0,0,.55,.52,'IN_White',28,.62); m.cyl(0,0,.55,.56,.56,'IN_Dark',28)
for i in range(46):
    a=R.random()*6.28; r=R.uniform(0,.42); h=R.uniform(.5,1.35); l=R.uniform(.25,.6); x,y=r*math.cos(a),r*math.sin(a); d=(math.cos(a)*l,math.sin(a)*l); w_=.05; s=(-math.sin(a)*w_,math.cos(a)*w_); z=.55
    m.face([(x-s[0],y-s[1],z),(x+s[0],y+s[1],z),(x+d[0]*.5+s[0]*1.4,y+d[1]*.5+s[1]*1.4,z+h*.7),(x+d[0]*.5-s[0]*1.4,y+d[1]*.5-s[1]*1.4,z+h*.7)],'ML_Leaf'); m.face([(x+d[0]*.5-s[0]*1.4,y+d[1]*.5-s[1]*1.4,z+h*.7),(x+d[0]*.5+s[0]*1.4,y+d[1]*.5+s[1]*1.4,z+h*.7),(x+d[0],y+d[1],z+h*.8)],'ML_Leaf')
m=new('ML_XTree'); m.cyl(0,0,0,.5,1.9,'ML_Rope',40,1.8); m.cyl(0,0,.5,1.2,.25,'ML_Brown',16); H_=11.5
for k in range(60):
    z=1.0+k/60*(H_-1.2); r=2.9*(1-k/60)**.9+.12; n_=max(9,int(r*16)); of=R.random()
    for i in range(n_):
        a=(i+of)/n_*6.283; l=r*R.uniform(.88,1.06); w_=.13+.05*r/3; s=(-math.sin(a)*w_,math.cos(a)*w_); c=(math.cos(a),math.sin(a)); m.face([(c[0]*l*.35-s[0],c[1]*l*.35-s[1],z+.22),(c[0]*l*.35+s[0],c[1]*l*.35+s[1],z+.22),(c[0]*l,c[1]*l,z-.16)],'ML_Pine')
        if R.random()<.10:
            p=(c[0]*l*.97,c[1]*l*.97,z-.2); q=.075; V=[(p[0]+q,p[1],p[2]),(p[0],p[1]+q,p[2]),(p[0]-q,p[1],p[2]),(p[0],p[1]-q,p[2]),(p[0],p[1],p[2]+q),(p[0],p[1],p[2]-q)]; mt=R.choice(['ML_Gold','ML_Rope','IN_Steel','IN_LED']); [m.face([V[a_],V[(a_+1)%4],V[4]],mt) for a_ in range(4)]; [m.face([V[(a_+1)%4],V[a_],V[5]],mt) for a_ in range(4)]
for i in range(8): a=i/8*6.283; m.face([(0,.05,H_-.1),(math.cos(a)*.45,0,H_+.3+math.sin(a)*.45),(math.cos(a+.39)*.18,0,H_+.3+math.sin(a+.39)*.18)],'IN_LED'); m.face([(math.cos(a-.39)*.18,0,H_+.3+math.sin(a-.39)*.18),(math.cos(a)*.45,0,H_+.3+math.sin(a)*.45),(0,-.05,H_-.1)],'IN_LED')
m=new('ML_Piano'); B=Polygon([(-.75,-.75),(.75,-.75),(.75,.2),(.45,.9),(.1,1.15),(-.35,1.2),(-.7,.95),(-.75,.6)]); m.prism(B,.68,1.0,'ML_Black'); frame(m,-.72,.72,.66,.72,-.98,-.72,'ML_Black'); [frame(m,-.66+i*.0254,-.642+i*.0254,.72,.735,-.95,-.76,'IN_White') for i in range(52)]; [m.cyl(x,y,0,.68,.05,'ML_Black',12) for x,y in((-.6,-.6),(.6,-.6),(-.2,.95))]; frame(m,-.4,.4,.42,.5,-1.6,-1.25,'ML_Black'); [frame(m,x-.03,x+.03,0,.42,y-.03,y+.03,'ML_Black') for x in(-.35,.35) for y in(-1.55,-1.3)]
lid=[(p[0],p[1]) for p in list(B.exterior.coords)[:-1] if p[1]>-.4]+[(-.75,-.4),(.75,-.4)]; c=lambda p:(-.75+(p[0]+.75)*math.cos(.75),p[1],1.0+(p[0]+.75)*math.sin(.75)); q=Polygon(sorted(lid,key=lambda p:math.atan2(p[1]-.3,p[0]))); from shapely import constrained_delaunay_triangles as cdt
for t in cdt(q).geoms: p=[c(v) for v in list(t.exterior.coords)[:3]]; m.face(p,'ML_Black'); m.face([(a,b,z-.02) for a,b,z in p[::-1]],'ML_Black')
m=new('ML_Tramp'); m.cyl(0,0,0,.05,4,'ML_Play',4); frame(m,-3,3,.0,.55,-3,-2.6,'ML_Play'); frame(m,-3,3,0,.55,2.6,3,'ML_Play'); frame(m,-3,-2.6,0,.55,-2.6,2.6,'ML_Play'); frame(m,2.6,3,0,.55,-2.6,2.6,'ML_Play'); frame(m,-2.6,2.6,.40,.44,-2.6,2.6,'IN_Dark'); [m.cyl(x,y,0,3.2,.09,'ML_Yellow',10) for x in(-2.95,2.95) for y in(-2.95,2.95)]
m=new('ML_Arcade'); P=[(-.38,0),(.38,0),(.38,1.0),(.20,1.15),(.30,1.85),(.38,2.0),(-.38,2.0)]; P=[(-.4,0),(.35,0),(.35,.85),(.55,.95),(.55,1.05),(.12,1.2),(.02,1.75),(.3,1.85),(.3,2.05),(-.4,2.05)]
S=Polygon(P)
for sx in(-.36,.36):
    for t in cdt(S).geoms: v=[(sx,-a,b) for a,b in list(t.exterior.coords)[:3]]; m.face(v,'ML_Play'); m.face(v[::-1],'ML_Play')
for (a,b),mt in zip(zip(P,P[1:]+P[:1]),['IN_Dark','IN_Dark','IN_Dark','IN_Dark','ML_Yellow','FU_Screen','IN_Dark','IN_LED','ML_Play','ML_Play']): v=[(-.34,-a[0],a[1]),(.34,-a[0],a[1]),(.34,-b[0],b[1]),(-.34,-b[0],b[1])]; m.face(v,mt); m.face(v[::-1],mt)
m=new('ML_Padel'); frame(m,-5,5,.0,.02,-10,10,'ML_GreenB'); [frame(m,x-.03,x+.03,.02,.025,-9.9,9.9,'IN_White') for x in(-4.9,0,4.9)]; [frame(m,-4.9,4.9,.02,.025,y-.03,y+.03,'IN_White') for y in(-9.9,-6.9,6.9,9.9)]; frame(m,-5,5,.05,.9,-.02,.02,'ML_Trim')
for y in(-10,10): [frame(m,x-.05,x+.05,0,4,y-.05,y+.05,'ML_Trim') for x in(-5,-2.5,0,2.5,5)]; frame(m,-5,5,3,3.06,y-.03,y+.03,'ML_Trim'); m.face([(-5,y,.02),(5,y,.02),(5,y,3),(-5,y,3)],'IN_Glass')
for x in(-5,5): [frame(m,x-.05,x+.05,0,3.2,y-.05,y+.05,'ML_Trim') for y in range(-10,11,2)]; frame(m,x-.03,x+.03,3,3.06,-10,10,'ML_Trim'); [m.face([(x,a,.02),(x,b,.02),(x,b,3),(x,a,3)],'IN_Glass') for a,b in((-10,-6),(6,10))]
pickle.dump({k:v.dump() for k,v in O.items()},open('mods.pkl','wb')); print({k:len(v.f) for k,v in O.items()})
