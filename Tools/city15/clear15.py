# what stands in the water, in the ariqs and on the ramps goes away: instance numbers for every component
import math,json,pickle,numpy as np,shapely,collections
from shapely.geometry import *; from shapely.strtree import STRtree
import sys; sys.path[:0]=['/mnt/user-data/outputs/v14/city','/mnt/user-data/uploads/Birkun/Tools']
import wtr15,geo
U='/mnt/user-data/uploads/Birkun/Tools/v13/'; J=json.load(open(U+'inst15.json')); B=np.fromfile(U+'inst15.bin',np.float32).reshape(-1,5); M=np.load('mask15.npz')['m']
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb')); C='/mnt/user-data/outputs/v14/city/'
W=[LineString(l).buffer(wtr15.kind(t)[1]+.35,cap_style='flat',quad_segs=2) for t,l in D['R'] if len(l)>1 and t.get('waterway') and wtr15.kind(t)]
A=[LineString(c).buffer(o+.33,cap_style='flat',quad_segs=1) for f in('far_lines15.pkl','near_lines15.pkl') for c,o in pickle.load(open(C+f,'rb'))]
R=[]
for q in pickle.load(open(C+'strips15.pkl','rb')):
    p,h,on=q['p'],q['h'],q['on']; run=[]
    for i in range(len(p)):
        if on[i]: run.append(tuple(p[i]))
        if (not on[i] or i==len(p)-1) and len(run)>1: R.append(LineString(run).buffer(q['wd']+.6,cap_style='flat',quad_segs=2))
        if not on[i]: run=[]
G=W+A+R; nA=len(A); T=STRtree(G); nW=len(W); SK=('CityFacades','PlaceKit','CityCar','MallThings','MetroT','StoreT','CityCinema','Home','CityInside','CityOpen','CitySignals')
V=['SM_RW_','SM_ST_BusStop','SM_FU_','SM_ML_','SM_HA_','Cube','SM_GD_']
out=[]; c=collections.Counter(); c2=collections.Counter()
for l,i,m,n,s,nm in J['I']:
    q=m.split('/')[-1].split('.')[0]
    if s<0 or l.startswith(SK) or q.startswith(tuple(V)): continue
    b=B[s:s+n]; x=b[:,0]/100; y=-b[:,1]/100; k=np.where((np.abs(x)<5995)&(np.abs(y)<5995)&(b[:,2]>-150)&(b[:,2]<320))[0]
    if not len(k): continue
    ix=((x[k]+6000)/2).astype(int); iy=((y[k]+6000)/2).astype(int); hit=np.zeros(len(k),bool)
    for dx in(-1,0,1):
        for dy in(-1,0,1): hit|=np.isin(M[np.clip(iy+dy,0,5999),np.clip(ix+dx,0,5999)],(4,5,7))
    k=k[hit]
    if not len(k): continue
    a,g=T.query(shapely.points(x[k],y[k]),predicate='intersects'); H={}
    for v,w in zip(k[a],g): H.setdefault(int(v),[]).append(int(w))
    r=[];mv=[]; mob=q.startswith(('SM_PK_Tree','SM_StreetLamp','SM_ST_Pole','SM_PH_TreeA','SM_PK_Chinar','SM_PK_Poplar','SM_PH_TrashCan'))
    for v,ws in H.items():
        ok=False
        if mob and all(nW<=w<nW+nA for w in ws):
            P=Point(x[v],y[v]); e=G[ws[0]].exterior; t=e.interpolate(e.project(P)); d=math.hypot(t.x-P.x,t.y-P.y) or 1; X=t.x+(t.x-P.x)/d*.22; Y=t.y+(t.y-P.y)/d*.22
            if not len(T.query(Point(X,Y),predicate='intersects')) and M[min(5999,int((Y+6000)/2)),min(5999,int((X+6000)/2))]!=1: mv.append([v,round((X-P.x)*100),round(-(Y-P.y)*100)]); ok=True
        if not ok: r.append(v)
    if r or mv: out.append([l,nm,n,sorted(r),mv]); c[(l,q)]+=len(r); c2[(l,q)]+=len(mv)
json.dump(out,open('clear15.json','w'),separators=(',',':')); print(sum(len(o[3]) for o in out)); print(c.most_common(12)); print(sum(c2.values()),c2.most_common(12))
