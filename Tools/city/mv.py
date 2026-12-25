import json,pickle,numpy as np,shapely,collections,math
from shapely.geometry import *
from shapely.ops import nearest_points
Z=pickle.load(open('zones.pkl','rb')); J=json.load(open('/mnt/user-data/uploads/Birkun/Tools/v11/dump11.json'))
road=Z['road']; ro=road.buffer(.35); shapely.prepare(ro); area=Z['area']; rd9=road.buffer(.85,quad_segs=3); bd=rd9.boundary; bu=Z['bu']; shapely.prepare(bu)
out=[]; occ=[]; lv=[]; st=collections.Counter(); plant=[]; LG={}
def solve(x,y):
    p=Point(x,y); q=nearest_points(bd,p)[0]; return q.x,q.y
FUR=('StreetLamp','Signal','BusStop','Planter','Bench','PK_Bin','PK_Lamp','Dumpster','TrashCan')
for l,c,m,r in J['I']:
    if not r: continue
    a=np.array(r); pts=shapely.points(a[:,1]/100,-a[:,2]/100); hit=shapely.contains(ro,pts); inb=shapely.contains(bu,pts); mv=[]
    f=any(k in m for k in FUR)
    for (i,x,y,z),h,b in zip(r,hit,inb):
        X,Y=x/100,-y/100
        if h:
            if 'ShrubD' in m: continue
            if f:
                u,v=solve(X,Y)
                gk=[(int(u//12)+i1,int(v//12)+j1) for i1 in(-1,0,1) for j1 in(-1,0,1)]
                if 'StreetLamp' in m and any(math.hypot(u-a1,v-b1)<11 for g1 in gk for a1,b1 in LG.get(g1,())): mv.append([int(i),None,None]); st['dup lamp']+=1; continue
                LG.setdefault((int(u//12),int(v//12)),[]).append((u,v)); mv.append([int(i),round(u*100,1),round(-v*100,1)]); st[m]+=1; lv.append((X,Y,u-X,v-Y,m)); X,Y=u,v
                if 'Planter' in m: plant.append((x/100,-y/100,u,v))
            else: mv.append([int(i),None,None]); st['hide '+m]+=1; continue
        if f and not b: occ.append((X,Y,3.6 if 'BusStop' in m else 2 if 'Dump' in m else 1.1,m))
        elif 'Tree' in m: occ.append((X,Y,3.2,m))
    if mv: out.append([l,c,m,mv])
for l,c,m,r in J['I']:
    if 'ShrubD' in m:
        mv=[]
        for i,x,y,z in r:
            for px,py,u,v in plant:
                if math.hypot(px-x/100,py+y/100)<1.6: mv.append([int(i),round(x+(u-px)*100,1),round(y-(v-py)*100,1)]); break
        if mv: out.append([l,c,m,mv]); st[m]+=len(mv)
P={}
for l,k,x,y,z in J['P']:
    if l.startswith('PL_Lamp') or l.startswith('PL_Street'):
        X,Y=x/100,-y/100; b=min(lv,key=lambda q:math.hypot(q[0]-X,q[1]-Y)); d=math.hypot(b[0]-X,b[1]-Y)
        if d<4: P[l]=[x+b[2]*100,y-b[3]*100]
        print(l,round(X),round(Y),round(z),'d',round(d,1),b[4])
json.dump(dict(I=out,P=P),open('/mnt/user-data/outputs/v11/moves.json','w')); SL=[[x-150,y] for l,k,x,y,z in J['P'] if l.startswith('PL_Street')]; json.dump(SL,open('sl.json','w')); occ+=[(x/100,-y/100,1.2,'x') for x,y in SL]; json.dump(occ,open('occ.json','w')); print(st,len(P)); d=[math.hypot(q[2],q[3]) for q in lv]; print('shift',np.percentile(d,[50,90,99,100]))
print(collections.Counter(m for l,c,m,r in J['I'] for _ in r))
