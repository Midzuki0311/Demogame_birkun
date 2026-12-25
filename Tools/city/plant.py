import pickle,json,struct,math,random,collections,numpy as np,shapely
from shapely.geometry import *
from shapely.strtree import STRtree
exec(open('read.py').read().split("P=read")[0].split('import json,struct')[1].split('\n',1)[1])
Z=pickle.load(open('zones.pkl','rb')); rnd=random.Random(5); R=np.random.default_rng(5)
P=read(U+'MapData/kit/props.bin'); K=read(U+'MapData/kit/park.bin'); J=json.load(open(U+'Tools/v10/street/streets.json'))
lamps=P['StreetLamp']; L=shapely.points(lamps[:,0]/100,-lamps[:,1]/100); print('lamps in road',shapely.contains(Z['road'].buffer(.2),L).sum(),'in bld',shapely.contains(Z['bu'],L).sum(),len(L))
for t,l,h in [(c,a.length,b) for a,b,c in Z['ways'] if a.distance(Point(0,440))<25][:6]: print(t,l,h)
inner=box(-630,-480,430,590); near=Z['rl'].buffer(150)
# occupied points
occ=[]; 
for k,v in list(P.items())+list(K.items()):
    if any(q in k for q in('Lawn','Rose','Lav','Mound')): continue
    r=3.2 if 'Tree' in k or 'Car' in k else 2.2 if 'Lamp' in k else 1.3
    occ+=[(a/100,-b/100,r) for a,b in v[:,:2]]
occ+=[(c[1],c[2],3.4) for c in J['cars']]+[(c[0],c[1],1.2) for c in J['body']]
occ+=[(c[0],c[1],3.5) for c in J['drive']]+[(262,190,8),(-358,-191.5,8)]
occ+=[(a,b,r) for a,b,r,m in json.load(open('occ.json'))]
G=collections.defaultdict(list); cell=4
def add(x,y,r): G[int(x//cell),int(y//cell)].append((x,y,r))
for o in occ: add(*o)
def free(x,y,r):
    a,b=int(x//cell),int(y//cell)
    for i in range(a-2,a+3):
        for j in range(b-2,b+3):
            for u,v,s in G.get((i,j),()):
                if (x-u)**2+(y-v)**2<(r+s)**2*.5 or (x-u)**2+(y-v)**2<max(r,s)**2: return False
    return True
lawn=Z['lawn'].intersection(inner); LB=lawn.buffer(-.75); LC=lawn.buffer(-1.7); rt=Z['rl'].buffer(3.4)
for g in(LB,LC,rt,lawn,near): shapely.prepare(g)
O=collections.defaultdict(list)
def put(k,x,y,z,yaw,s,sz=None): O[k].append([x*100,-y*100,z,yaw,s,s,sz or s,rnd.random(),rnd.random()])
def tree(x,y,s=1,kind=None):
    k=kind or ('C' if rnd.random()<.42 else 'P' if rnd.random()<.12 else 'Y')
    if k!='Y':
        q=rnd.uniform(.82,1.22); put('PK_Poplar_0' if k=='P' else 'PK_Chinar_%d'%rnd.randrange(2),x,y,-4,rnd.uniform(0,360),q,q*rnd.uniform(.95,1.15)); add(x,y,2.2 if k=='P' else 3.6); return
    q=s*rnd.uniform(1.55,2.35); put('PK_Tree_%d'%rnd.randrange(3),x,y,2,rnd.uniform(0,360),q,q*rnd.uniform(1.,1.15)); add(x,y,2.4)
def along(ring,step,off=0):
    s=rnd.random()*step
    while s<ring.length-.5:
        a=ring.interpolate(s); b=ring.interpolate(s+.4); d=(b.x-a.x,b.y-a.y); n=math.hypot(*d) or 1; yield a.x-d[1]/n*off,a.y+d[0]/n*off,math.degrees(math.atan2(d[1],d[0])); s+=step
rings=lambda g:[r for q in getattr(g,'geoms',[g]) if q.geom_type=='Polygon' for r in [q.exterior]+list(q.interiors)]
# street trees in the verge
vr=Z['mu'].buffer(1.32).intersection(inner)
for r in rings(vr):
    kd='P' if rnd.random()<.2 else 'C'
    for x,y,a in along(r,9.5 if kd=='C' else 5.5):
        p=Point(x,y)
        if lawn.contains(p) and free(x,y,1.6) and not rt.contains(p): tree(x,y,1.,kd)
nv=len(sum((v for v in O.values()),[]))
# groves on the lawns
ph=R.random(8)*6; nz=lambda x,y: math.sin(x/31+ph[0])*math.sin(y/27+ph[1])+.6*math.sin(x/13+y/17+ph[2])
for x in np.arange(-630,430,7.4):
    for y in np.arange(-480,590,7.4):
        a,b=x+rnd.uniform(-2.8,2.8),y+rnd.uniform(-2.8,2.8); n=nz(a,b); p=Point(a,b)
        if n<-.15 or rnd.random()>.62+n*.25 or not LC.contains(p) or rt.contains(p) or not free(a,b,2.6): continue
        if rnd.random()<.16: put('PK_Thuja_%d'%rnd.randrange(2),a,b,2,rnd.uniform(0,360),rnd.uniform(1.1,1.6)); add(a,b,1.2)
        else: tree(a,b)
print('verge',nv,'all',{k:len(v) for k,v in O.items()})
# hedges and flowers on the edge between lawn and paving, away from roads
ed=[]; rk=Z['road'].buffer(.6)
ins=lawn.buffer(-.55); shapely.prepare(rk)
for r in rings(ins):
    if r.length<14: continue
    s=rnd.uniform(0,20)
    while s<r.length-4:
        ln=rnd.uniform(9,26); q=r.interpolate(min(r.length,s+ln/2)); kind=rnd.random()
        if near.contains(q) or rnd.random()<.45:
            t=0; c=rnd.randrange(3); fl=rnd.randrange(2); hue=rnd.random()
            while t<ln and s+t<r.length:
                a=r.interpolate(s+t); 
                if a.distance(Z['road'])>1.6 and not rt.contains(a) and free(a.x,a.y,.35):
                    if kind<.62: O['PK_Mound_%d'%c].append([a.x*100,-a.y*100,1,rnd.uniform(0,360),rnd.uniform(.9,1.05),rnd.uniform(.9,1.05),rnd.uniform(.95,1.15),.08,rnd.random()]); st=.62
                    elif kind<.84: O['PK_Rose_%d'%fl].append([a.x*100,-a.y*100,1,rnd.uniform(0,360),.8,.8,.8,hue,rnd.random()]); st=.62
                    else: O['PK_Lavender_%d'%fl].append([a.x*100,-a.y*100,1,rnd.uniform(0,360),1.2,1.2,1.2,hue,rnd.random()]); st=.42
                else: st=.6
                t+=st
        s+=ln+rnd.uniform(6,30)
# lamps, benches and bins along the walks
out=lawn.buffer(.5)
nl=0
for r in rings(out):
    if r.length<30: continue
    for i,(x,y,a) in enumerate(along(r,13)):
        p=Point(x,y)
        if p.distance(Z['road'])<3.5 or not inner.contains(p) or rt.buffer(-1.6).contains(p) or p.distance(Z['bu'])<2: continue
        if i%2==0 and free(x,y,9): put('PK_Lamp',x,y,0,-a,1.); add(x,y,9 if 0 else 1); nl+=1; G[int(x//cell),int(y//cell)].append((x,y,7.5))
        elif i%4==1 and free(x,y,2.) and near.contains(p): put('PK_Bench',x,y,0,-a+90,1.); add(x,y,1.5); dx=math.cos(math.radians(a)); dy=math.sin(math.radians(a)); put('PK_Bin',x+dx*1.7,y+dy*1.7,0,-a+90,1.)
zz=Z['rl'].buffer(85); shapely.prepare(zz); LN=lawn.buffer(-.55); shapely.prepare(LN)
for x in np.arange(-630,430,1.45):
    yy=np.arange(-480,590,1.45); ps=shapely.points(np.full(len(yy),x),yy); ok=shapely.contains(LN,ps)&shapely.contains(zz,ps)
    for y in yy[ok]: O['PK_Lawn_%d'%rnd.randrange(3)].append([x*100+rnd.uniform(-9,9),-y*100+rnd.uniform(-9,9),.5,90*rnd.randrange(4)+rnd.uniform(-8,8),1.5,1.5,rnd.uniform(.8,1.3),rnd.random(),rnd.random()])
print({k:len(v) for k,v in O.items()},nl)
O['StreetLamp']=[[x,y,3,0,1,1,1,0,0] for x,y in json.load(open('sl.json'))]
with open('green.bin','wb') as f:
    f.write(struct.pack('<I',len(O)))
    for k,r in O.items(): n=k.encode(); f.write(struct.pack('<I',len(n))+n+struct.pack('<I',len(r))+np.array(r,np.float32).tobytes())
pickle.dump(dict(O),open('green.pkl','wb'))
def extra(im,px):
    import cv2
    for k,v in O.items():
        c=(20,60,20) if any(q in k for q in('Tree','Thuja','Chinar','Poplar')) else (40,200,240) if 'Lamp' in k else (30,30,160) if 'Bench' in k else (120,60,200) if 'Rose' in k or 'Lav' in k else (60,160,60) if 'Mound' in k else None
        if c:
            for q in v: cv2.circle(im,tuple(int(a) for a in px([(q[0]/100,-q[1]/100)])[0]//16),5 if 'Tree' in k or 'Chinar' in k else 2,c,-1)
import view; view.draw((-400,-300,300,60),2.1,'z3.jpg',extra)
