# canals along the streets of the centre, then the ground meshes with their holes
import pickle,json,sys,random,numpy as np,shapely
sys.path.insert(0,'/mnt/user-data/outputs/v14/city'); sys.argv=['x']; import ariq15 as ariq, wtr15, geo
from ariq15 import *
Z=pickle.load(open('zones13.pkl','rb')); G=pickle.load(open('green.pkl','rb')); S=json.load(open(W+'metro/signals.json')); J=json.load(open(W+'metro/metro.json')); P=json.load(open(W+'places/places.json')); rnd=random.Random(5)
area=Z['area']; cut=unary_union([Polygon(c) for c in J['CUT']+P['CUT']+P['CUTB']])
pts=[(a[0]/100,-a[1]/100) for k,v in G.items() if k.split('_')[-2 if len(k.split('_'))>2 else -1] in('Chinar','Poplar','Tree','Thuja','Bench','Lamp','Bin') for a in v]+[(p[0],p[1]) for k in('POLE','PED') for p in S[k]]
tr=unary_union([Point(p).buffer(.62,quad_segs=2) for p in pts])
zb=unary_union([q if hasattr(q,'area') else Polygon() for q in Z['zeb']]) if False else Polygon()
road=Z['road'].buffer(0)
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb')); bg=area.buffer(80); ln_=[(LineString(l).intersection(bg),wtr15.kind(t)) for t,l in D['R'] if t.get('waterway') and len(l)>1 and wtr15.kind(t) and LineString(l).intersects(bg)]
ft=unary_union([LineString(l).buffer(1.5,cap_style='flat',quad_segs=2) for t,l in D['R'] if t.get('highway') in('footway','pedestrian','path','steps','cycleway') and t.get('tunnel')!='yes' and len(l)>1 and LineString(l).intersects(bg)]).intersection(bg)
nb=Z['bu'].buffer(.8,quad_segs=1); cl=lambda c:unary_union([l.buffer(k[1],quad_segs=3) for l,k in ln_ if k[0]==c]); keep=unary_union([nb,Z['park'].buffer(3),cut.buffer(2)])
WA=cl('A').difference(keep); WB=cl('B').difference(WA).difference(keep); WS=cl('S').difference(unary_union([WA,WB])).difference(road.buffer(.3)).difference(keep); WP=Z['wat'].difference(unary_union([WA,WB,WS])).difference(road.buffer(.3)).difference(keep).buffer(-.1).buffer(.1)
W=dict(A=WA,B=WB,S=WS,P=WP); print('water',{k:round(v.area) for k,v in W.items()},[ (k,round(l.length)) for l,k in ln_][:20])
walk=road.buffer(3.6,quad_segs=2).difference(road); water=unary_union(list(W.values())); allow=unary_union([road,walk,ft]); hw=water.difference(allow.intersection(unary_union([WA,WB]))).difference(ft)
bad=unary_union([water.buffer(1.2,quad_segs=1),road.buffer(.34,quad_segs=2),Z['bu'].buffer(.8,quad_segs=1),cut.buffer(2.2,join_style=2),Z['park'].buffer(1),Z['wat'].buffer(1),tr,Z['rl'].buffer(2.5) if not Z['rl'].is_empty else Polygon(),area.boundary.buffer(.5)]); shapely.prepare(bad)
ways=[(q,h,t if isinstance(t,str) else t.get('highway')) for l,h,t in Z['ways'] for q in flat(l) if q.length>18 and not str(t).endswith('_link')]; ways.sort(key=lambda w:-w[1])
print('bad ready',flush=True)
from shapely import clip_by_rect
A=[]; x0,y0,x1,y1=area.bounds; ST_=250
for ix in range(int(x0//ST_),int(x1//ST_)+1):
    for iy in range(int(y0//ST_),int(y1//ST_)+1):
        B_=(ix*ST_,iy*ST_,(ix+1)*ST_,(iy+1)*ST_); lb=clip_by_rect(bad,B_[0]-12,B_[1]-12,B_[2]+12,B_[3]+12).buffer(0); T=box(*B_)
        w_=[(q,h,t) for l,h,t in ways if l.intersects(T) for q in flat(l.intersection(T)) if q.length>12]; got=[]
        for g in(.95,1.7):
            ex=unary_union([lb]+[a.buffer(7,quad_segs=1) for a,_ in got]) if got else lb; got+=lines_for(w_,ex,rnd,lambda w:g)
        got=[(q,o) for l,o in got for q in flat(l.intersection(T.buffer(-.7)))]
        # nothing crosses the canals of the neighbours: they stay inside of their square
        A+=got
A=[(q,o) for l,o in A for q in flat(l.intersection(area.buffer(-1))) if q.length>9]; print('canals',len(A),'km',round(sum(l.length for l,_ in A)/1000,1),'wide',sum(o>.5 for _,o in A))
hole=unary_union([l.buffer(HOLE_(o),cap_style='flat',join_style=2) for l,o in A]); Z2=dict(Z)

for k in('pave','lawn','edge','kerb'): Z2[k]=Z[k].difference(hole).difference(hw if k!='lawn' else water)
Z2['pave']=unary_union([Z2['pave'],allow.intersection(unary_union([WA,WB])).difference(road).difference(Z2['kerb']).difference(Z2['edge'])]).intersection(area)
under=unary_union([hole,water])
pickle.dump(Z2,open('zones15.pkl','wb')); pickle.dump(under,open('hole15.pkl','wb'))
# deep water by squares
NW={}
for ix in range(-6,6):
    for iy in range(-5,5):
        T=box(ix*250,iy*250,ix*250+250,iy*250+250).intersection(area)
        if T.is_empty or not water.intersects(T): continue
        q=T.buffer(12); G_={}; cu=lambda g:g.intersection(q); wtr15.works({k:g.intersection(T.buffer(30)) for k,g in W.items()},cu(road),cu(walk),cu(ft),Polygon(),T,G_)
        if G_: NW[ix,iy]={a:np.array(v,np.float32) for a,v in G_.items()}
print('water squares',len(NW)); pickle.dump(NW,open('/mnt/user-data/outputs/v14/city/nearwater15.pkl','wb')); pickle.dump(dict(W=W,road=road),open('/mnt/user-data/outputs/v14/city/nearW15.pkl','wb'))
C={}
for l,o in A:
    c=l.interpolate(.5,normalized=True); C.setdefault((int(c.x//400),int(c.y//400)),Mesh()); channel(C[int(c.x//400),int(c.y//400)],l,rnd,None,o)
pickle.dump({k:pack(m) for k,m in C.items()},open('/mnt/user-data/outputs/v14/city/near15.pkl','wb')); pickle.dump([(np.array(l.coords)[:,:2],o) for l,o in A],open('/mnt/user-data/outputs/v14/city/near_lines15.pkl','wb')); print('meshes',len(C),sum(len(m.f) for m in C.values()))
s=open('mesh13.py').read().replace("zones13.pkl","zones15.pkl").replace(".difference(park).difference(cut)",".difference(park).difference(cut).difference(pickle.load(open('hole15.pkl','rb')))").replace("/mnt/user-data/outputs/v13/metro/ground13.npz","/mnt/user-data/outputs/v14/city/ground15.npz"); open('mesh15.py','w').write(s)
