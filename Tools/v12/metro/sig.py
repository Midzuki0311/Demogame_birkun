import sys,math,pickle; sys.path.insert(0,'/mnt/user-data/outputs/v12/mall'); from mesh import Mesh; from shapely.geometry import *
O={}
def new(n): O[n]=Mesh(); return O[n]
def fr(m,x0,x1,z0,z1,y0,y1,mt): m.prism(box(x0,y0,x1,y1),z0,z1,mt)
def disc(m,x,y,z,r,mt,n=18): m.face([(x+r*math.cos(-i/n*6.2832),y,z+r*math.sin(-i/n*6.2832)) for i in range(n)][::-1],mt)
def visor(m,x,y,z,r):
    n=12
    for i in range(n):
        a,b=[math.pi*(-.12+1.24*k/n) for k in(i,i+1)]; P=[(x+r*math.cos(a),y,z+r*math.sin(a)),(x+r*math.cos(b),y,z+r*math.sin(b)),(x+r*math.cos(b),y-.20,z+r*math.sin(b)),(x+r*math.cos(a),y-.20,z+r*math.sin(a))]; m.face(P,'SG_Dark'); m.face(P[::-1],'SG_Dark')
def head(m,x,z,y=-.16,back=True):
    if back: fr(m,x-.30,x+.30,z-.14,z+1.14,y+.02,y+.05,'SG_White'); fr(m,x-.26,x+.26,z-.10,z+1.10,y+.0,y+.025,'SG_Dark')
    fr(m,x-.17,x+.17,z,z+1.0,y-.02,y+.18,'SG_Dark')
    for k,c in enumerate('GYR'): disc(m,x,y-.026,z+.17+k*.33,.125,'SG_'+c); visor(m,x,y-.02,z+.17+k*.33,.14)
m=new('SM_SG_Pole'); m.cyl(0,0,0,.3,.13,'SG_Grey',14); m.cyl(0,0,.3,3.7,.062,'SG_Grey',14); head(m,0,2.55); fr(m,-.14,.14,2.0,2.42,-.20,-.06,'SG_Dark'); fr(m,-.10,.10,2.05,2.37,-.21,-.20,'SG_T')
m=new('SM_SG_Arm'); m.cyl(0,0,0,.45,.22,'SG_Grey',16); m.cyl(0,0,.45,6.3,.12,'SG_Grey',16,.09); head(m,0,2.6)
fr(m,-6.2,0,5.95,6.07,-.06,.06,'SG_Grey'); m.wall((-2.2,0),(-.05,0),.05,5.4,5.46,'SG_Grey'); [head(m,x,5.35,-.24) for x in(-5.8,-2.6)]
m=new('SM_SG_Ped'); m.cyl(0,0,0,.25,.11,'SG_Grey',12); m.cyl(0,0,.25,2.95,.05,'SG_Grey',12); fr(m,-.16,.16,2.2,2.86,-.24,-.05,'SG_Dark'); disc(m,0,-.246,2.37,.12,'SG_G'); disc(m,0,-.246,2.69,.12,'SG_R'); fr(m,-.10,.10,1.0,1.28,-.10,-.04,'SG_Y0')
pickle.dump({k:v.dump() for k,v in O.items()},open('sig.pkl','wb')); print({k:len(v.f) for k,v in O.items()})
