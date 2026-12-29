import pickle,numpy as np,shapely,time
from shapely.geometry import *
t0=time.time(); Z=pickle.load(open('zones15.pkl','rb')); nv=lambda g:len(shapely.get_coordinates(g)); print({k:nv(Z[k]) for k in('road','pave','lawn','kerb','edge','line')}); area=Z['area']
cells=[box(x,y,x+200,y+200) for x in range(-600,600,200) for y in range(-600,600,200)]
inn=box(-600,-600,600,600)
for x in range(-1500,1500,500):
    for y in range(-1200,1200,480):
        g=box(x,y,x+500,y+480).difference(inn)
        if g.area>100: cells.append(g)
def tri(g,z,V,F,snap=.002):
    for q in getattr(g,'geoms',[g]):
        if q.geom_type!='Polygon' or q.area<.004: continue
        try: T=shapely.constrained_delaunay_triangles(q)
        except Exception as e: print('T',e); continue
        c=shapely.get_coordinates(T).reshape(-1,4,2)[:,:3]
        a=(c[:,1,0]-c[:,0,0])*(c[:,2,1]-c[:,0,1])-(c[:,1,1]-c[:,0,1])*(c[:,2,0]-c[:,0,0]); c[a<0]=c[a<0][:,::-1]
        n=len(V[0]) if V else 0; V.append(np.concatenate([c.reshape(-1,2),np.full((len(c)*3,1),z)],1))
def walls(g,z0,z1,V):
    for q in getattr(g,'geoms',[g]):
        if q.geom_type!='Polygon' or q.area<.004: continue
        q=shapely.geometry.polygon.orient(q)
        for r in [q.exterior]+list(q.interiors):
            c=np.array(r.coords); a,b=c[:-1],c[1:]; n=len(a); A0,B0,B1,A1=[np.concatenate([p,np.full((n,1),z)],1) for p,z in((a,z0),(b,z0),(b,z1),(a,z1))]
            V.append(np.stack([A0,B0,B1,A0,B1,A1],1).reshape(-1,3))
out={}; tot=0
L={'road':('G11_Road',.05),'pave':('G11_Pave',.04),'lawn':('G11_Lawn',.02)}
for i,c in enumerate(cells):
    A={}; B={}
    for k,(m,z) in L.items():
        V=[]; tri(shapely.set_precision(Z[k].intersection(c),.01),z,V,None)
        if V: A[m]=np.concatenate(V).astype(np.float32)
    for k,m,z,w in(('kerb','G11_Kerb',.17,1),('edge','G11_Edge',.095,1),('line','G11_Line',.066,0),('yellow','G11_Yellow',.066,0)):
        V=[]; g=Z[k].intersection(c); tri(g,z,V,None)
        if w: walls(g,-.02,z,V)
        if V: B[m]=np.concatenate(V).astype(np.float32)
    if A: out['SM_G11_%02d'%i]=A
    if B: out['SM_K11_%02d'%i]=B
    tot+=sum(len(v)//3 for v in [*A.values(),*B.values()])
import json
from shapely.ops import unary_union
cut=unary_union([Polygon(c) for c in json.load(open('/mnt/user-data/outputs/v13/metro/metro.json'))['CUT']+json.load(open('/mnt/user-data/outputs/v13/places/places.json'))['CUT']+json.load(open('/mnt/user-data/outputs/v13/places/places.json'))['CUTB']]).buffer(.02,join_style=2)
w=box(-260,-40,340,500); u=shapely.unary_union([shapely.set_precision(Z[k].intersection(w),.01) for k in('road','pave','lawn','kerb')]); d=w.difference(u.buffer(.05)); p=[g for g in getattr(d,'geoms',[d]) if g.contains(Point(30,225))][0]; print('park',p.bounds,p.area)
park=Polygon(p.exterior).buffer(-1.5); under=box(-1500,-1200,1500,1200).difference(park).difference(cut).difference(pickle.load(open('hole15.pkl','rb')))
V=[]
for x in range(-1500,1500,300):
    for y in range(-1200,1200,300): tri(under.intersection(box(x,y,x+300,y+300)),0.,V,None)
out['SM_G11_Under']={'G11_Under':np.concatenate(V).astype(np.float32)}; print('under',under.area,sum(map(len,V))//3)
np.savez_compressed('/mnt/user-data/outputs/v14/city/ground15.npz',**{n+'|'+m:v for n,a in out.items() for m,v in a.items()})
print(len(out),'tris',tot,round(time.time()-t0))
