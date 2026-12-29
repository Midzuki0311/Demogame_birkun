import sys,json,pickle,math,numpy as np,collections,struct
from scipy import ndimage as nd
from scipy.spatial import cKDTree
sys.path[:0]=['/mnt/user-data/outputs/v14/city','/mnt/user-data/uploads/Birkun/Tools']
import geo,wtr15
rg=np.random.default_rng(15); H=6000; M=np.load('mask15.npz')['m']; GR,ASPH,PAVE,BLD,WAT,ARQ,GRASS,RAMP,RAIL,PITCH,FARM,IND,YARD,WOOD=range(14)
ed=lambda c:(nd.distance_transform_edt(~np.isin(M,c))*2).astype(np.float32)
dB,dA,dW,dF=ed([BLD,RAMP]),ed([ASPH]),ed([WAT]),ed([BLD,ASPH,WAT,ARQ,RAMP,RAIL,PAVE,PITCH]); dQ=ed([ARQ]); dR=ed([RAIL])
ix=lambda v:np.clip(((v+H)/2).astype(int),0,5999); at=lambda D,x,y:D[ix(y),ix(x)]
U='/mnt/user-data/uploads/Birkun/Tools/v13/'; J=json.load(open(U+'inst15.json')); I=np.fromfile(U+'inst15.bin',np.float32).reshape(-1,5); tr=[];ob=[]
for l,i,m,n,s,nm in J['I']:
    if s<0 or l.startswith(('CityFacades','PlaceKit','MetroT','CityInside')): continue
    q=m.split('/')[-1]; b=I[s:s+n]; b=b[(b[:,2]>-120)&(b[:,2]<350)]; (tr if 'Tree' in q or 'Chinar' in q or 'Poplar' in q or 'Thuja' in q else ob).append(np.c_[b[:,0],-b[:,1]]/100)
for f in('streets15','cars15','carsfar15'): ob.append(np.array([c[1:3] for c in json.load(open('/mnt/user-data/outputs/v14/city/%s.json'%f))['cars']]))
tr=np.concatenate(tr); ob=np.concatenate(ob); Tt=cKDTree(tr); To=cKDTree(ob); print('trees',len(tr),'things',len(ob))
def noise(s,seed):
    r=np.random.default_rng(seed); n=int(12000/s)+4; return nd.zoom(r.random((n,n)),1,order=1),s
def nz(F,x,y): g,s=F; return nd.map_coordinates(g,[(y+H)/s+1,(x+H)/s+1],order=1)
N1=noise(45,1); N2=noise(140,2); N3=noise(17,3); fld=lambda x,y:.45*nz(N1,x,y)+.35*nz(N2,x,y)+.2*nz(N3,x,y)
def grid(s,lim=5960):
    a=np.arange(-lim,lim,s); x,y=np.meshgrid(a,a); x=x.ravel()+rg.uniform(-.34,.34,x.size)*s; y=y.ravel()+rg.uniform(-.34,.34,y.size)*s; return x,y
O=collections.defaultdict(list)   # mesh -> rows x y z yaw scale
def put(k,x,y,z,yaw,s): O[k].append(np.c_[x,y,np.broadcast_to(z,x.shape),np.broadcast_to(yaw,x.shape),np.broadcast_to(s,x.shape)].astype(np.float32))
used=[ob,tr]
def far_from(x,y,r,r2=None): 
    a=To.query(np.c_[x,y])[0]>r; b=Tt.query(np.c_[x,y])[0]>(r2 or r); return a&b
new=[]
# ---- trees
def trees(s,cls,prob,sc,dist=3,mix=None,extra=None):
    x,y=grid(s); c=at(M,x,y); k=np.isin(c,cls)&(at(dB,x,y)>dist)&(at(dA,x,y)>2.2)&(at(dW,x,y)>2)&(at(dQ,x,y)>1.5)&(at(dR,x,y)>5)
    if extra is not None: k&=extra(x,y)
    x,y=x[k],y[k]; f=fld(x,y); k=rg.random(len(x))<np.clip(prob*(.35+1.3*np.clip((f-.32)*3,0,1)),0,1); x,y=x[k],y[k]; k=far_from(x,y,1.6,s*.62)
    if new: k&=cKDTree(np.concatenate(new)).query(np.c_[x,y])[0]>s*.6
    x,y=x[k],y[k]; new.append(np.c_[x,y]); w=rg.random(len(x)); z=rg.uniform(*sc,len(x)); mix=mix or [('SM_PK_Tree_0',.33),('SM_PK_Tree_1',.33),('SM_PK_Tree_2',.34)]; a=0
    for n,p in mix: q=(w>=a)&(w<a+p); put(n,x[q],y[q],-.06,rg.uniform(0,360,q.sum()),z[q]*(1. if 'Tree' in n else .62)); a+=p
    print('trees',cls,len(x))
near=lambda x,y:~((np.abs(x)<700)&(np.abs(y)<700))
trees(7,[GRASS,WOOD,GR,YARD,IND],.85,(1.5,2.3),2.5,extra=lambda x,y:(at(dW,x,y)<6.5))
trees(9.6,[WOOD],.95,(1.3,2.3)); trees(12.5,[GRASS],.75,(1.2,2.2),extra=near,mix=[('SM_PK_Tree_0',.28),('SM_PK_Tree_1',.28),('SM_PK_Tree_2',.26),('SM_PK_Thuja_0',.05),('SM_PK_Thuja_1',.05),('SM_PK_Chinar_0',.04),('SM_PK_Chinar_1',.04)])
trees(15,[YARD,GR],.62,(.95,1.9),2.2); trees(19,[IND],.55,(1.1,2.1),4,mix=[('SM_PK_Tree_0',.3),('SM_PK_Tree_1',.3),('SM_PK_Tree_2',.3),('SM_PK_Poplar_0',.1)]); trees(26,[FARM],.5,(1,1.6))
Tn=cKDTree(np.concatenate(new)); print('new trees',Tn.n)
# ---- yard sets: a centre and things around it
busy=[]
def free(x,y,r): 
    k=(at(dF,x,y)>r)&far_from(x,y,r*.75,r*.55)&(Tn.query(np.c_[x,y])[0]>min(r*.55,3.2))
    if busy: k&=cKDTree(np.concatenate(busy)).query(np.c_[x,y])[0]>r*1.6
    return k
def sites(s,cls,r,p,ex=None):
    x,y=grid(s); k=np.isin(at(M,x,y),cls)&(rg.random(len(x))<p)&free(x,y,r)
    if ex is not None: k&=ex(x,y)
    x,y=x[k],y[k]; busy.append(np.c_[x,y]); return x,y,rg.uniform(0,360,len(x))
def sets(X,items):
    x,y,a=X; c,s=np.cos(np.radians(a)),np.sin(np.radians(a))
    for n,u,v,r,sc,p,z in items: k=rg.random(len(x))<p; put(n,(x+u*c-v*s)[k],(y+u*s+v*c)[k],z,(a+r)[k],sc)
big=np.zeros_like(M,bool); lab,nl=nd.label(M==BLD); ar=np.bincount(lab.ravel()); 
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb')); from PIL import Image,ImageDraw
im=Image.new('1',(6000,6000)); d=ImageDraw.Draw(im)
for t,r,h in D['B']:
    q=np.array(r); a=.5*abs(np.dot(q[:-1,0],q[1:,1])-np.dot(q[1:,0],q[:-1,1]))
    if a>420 and (np.abs(q)<H).all(): d.polygon([((u+H)/2,(v+H)/2) for u,v in r],fill=1)
dBig=(nd.distance_transform_edt(~np.array(im))*2).astype(np.float32); apt=lambda x,y:at(dBig,x,y)<38; pri=lambda x,y:at(dBig,x,y)>45
X=sites(32,[YARD,GRASS,GR],8.5,.8,apt); print('playgrounds',len(X[0])); sets(X,[('SM_YD_Swing',0,0,0,1,.9,0),('SM_YD_Slide',5,1,90,1,.9,0),('SM_YD_Carpet',-5,2,30,1,.7,0),('SM_YD_Line',0,6,0,1,.75,0),('SM_YD_Bench',2.5,-4.5,180,1,.95,0),('SM_YD_Bench',-2.5,-4.5,180,1,.8,0),('SM_PH_TrashCan',4.5,-4.6,0,1,.7,0),('SM_YD_Hoop',-6.5,-3,60,1,.35,0),('SM_YD_Tapchan',6,-3,20,1,.35,0),('SM_PH_ShrubD_0',7,5,0,1.2,.6,0),('SM_PH_ShrubD_2',-7,5,0,1.1,.6,0)])
X=sites(27,[YARD,GRASS,GR],3.4,.8,apt); print('small yard',len(X[0])); w=rg.random(len(X[0]))
for a,b,it in((0,.3,[('SM_YD_Line',0,0,0,1,1,0)]),(.3,.52,[('SM_YD_Bench',0,1,180,1,1,0),('SM_YD_Bench',0,-1,0,1,.6,0),('SM_PH_TrashCan',1.4,1,0,1,.6,0)]),(.52,.7,[('SM_YD_Tapchan',0,0,0,1,1,0)]),(.7,.85,[('SM_YD_Carpet',0,0,0,1,1,0)]),(.85,1,[('SM_YD_Bricks',0,0,0,1,1,0)])): k=(w>=a)&(w<b); sets(tuple(v[k] for v in X),it)
X=sites(26,[YARD,GR],2.7,.7,pri); print('private',len(X[0])); w=rg.random(len(X[0]))
for a,b,it in((0,.30,[('SM_YD_Tapchan',0,0,0,1,1,0)]),(.30,.55,[('SM_YD_Line',0,0,0,.9,1,0)]),(.55,.75,[('SM_YD_Tandir',0,0,0,1,1,0)]),(.75,.9,[('SM_YD_Bricks',0,0,0,1,1,0)]),(.9,1,[('SM_YD_Hay',0,0,0,.75,1,0)])): k=(w>=a)&(w<b); sets(tuple(v[k] for v in X),it)
# garages in rows: along the free direction
x,y=grid(48); k=np.isin(at(M,x,y),[YARD,IND,GR])&(rg.random(len(x))<.55)&free(x,y,5.2); x,y=x[k],y[k]; a=rg.uniform(0,180,len(x)); best=np.zeros(len(x)); A=np.zeros(len(x))
for t in np.arange(0,180,15):
    c,s=math.cos(math.radians(t)),math.sin(math.radians(t)); f=np.min([at(dF,x+c*u,y+s*u) for u in(-10,-6,6,10)],0); q=f>best; best[q]=f[q]; A[q]=t
k=best>3.6; x,y,A=x[k],y[k],A[k]; busy.append(np.c_[x,y]); n=0
for i in range(len(x)):
    c,s=math.cos(math.radians(A[i])),math.sin(math.radians(A[i])); fl=rg.random()<.5
    for j in range(-3,4):
        if rg.random()<.12: continue
        put('SM_YD_Garage_%d'%rg.integers(3),np.array([x[i]+c*j*3.3]),np.array([y[i]+s*j*3.3]),0,A[i]+(180 if fl else 0),1); n+=1
print('garages',n)
X=sites(34,[IND],4.2,.75); print('yard of works',len(X[0])); w=rg.random(len(X[0]))
for a,b,it in((0,.25,[('SM_YD_Slabs',0,0,0,1,1,0)]),(.25,.45,[('SM_YD_Ring',0,0,0,1,1,0)]),(.45,.62,[('SM_YD_Bricks',0,0,0,1.2,1,0),('SM_YD_Bricks',2.6,.4,30,1.1,.6,0)]),(.62,.72,[('SM_YD_Tower',0,0,0,1,1,0)]),(.72,1,[('SM_DB_Rubble_0',0,0,0,1,1,0),('SM_PH_Tyre',2,1,0,1,.8,0),('SM_PH_Tyre',2.2,.4,40,1,.6,0)])): k=(w>=a)&(w<b); sets(tuple(v[k] for v in X),it)
X=sites(22,[FARM],6,.8); print('farm',len(X[0])); w=rg.random(len(X[0])); k=w<.55; sets(tuple(v[k] for v in X),[('SM_YD_Hay',0,0,0,1.1,1,0),('SM_YD_Hay',4,1,0,.9,.4,0)]); k=~k; X=tuple(v[k] for v in X); sets((X[0],X[1],np.round(X[2]/90)*90),[('SM_YD_Green',0,0,0,1,1,0)])
# goals on the pitches
for t,r,h in D['A']:
    if t.get('leisure')=='pitch' and len(r)>3:
        q=geo.Polygon(r); 
        if not q.is_valid or q.area<250 or abs(q.centroid.x)>5900 or abs(q.centroid.y)>5900: continue
        c=np.array(q.minimum_rotated_rectangle.exterior.coords)[:4]; e0,e1=c[1]-c[0],c[2]-c[1]; L=e0 if np.hypot(*e0)>np.hypot(*e1) else e1; l=np.hypot(*L); u=L/l; o=np.array([q.centroid.x,q.centroid.y]); b='basketball' in t.get('sport','') or q.area<500
        for g in(1,-1): p=o+u*g*(l/2-1.2); put('SM_YD_Hoop' if b else 'SM_YD_Goal',np.array([p[0]]),np.array([p[1]]),0,math.degrees(math.atan2(u[1]*g,u[0]*g))-90,1 if b else min(2.1,max(1,q.area/2200)))
# rubbish heaps by the road
x,y=grid(34); k=np.isin(at(M,x,y),[YARD,GR,IND,GRASS])&(at(dA,x,y)<16)&(at(dA,x,y)>2.6)&(at(dB,x,y)>1.4)&(at(dW,x,y)>2)&(at(dQ,x,y)>1.7)&(rg.random(len(x))<.62)&far_from(x,y,2.4,1.2)&(Tn.query(np.c_[x,y])[0]>1.4); x,y=x[k],y[k]; print('heaps',len(x))
for n,p,r,s in(('SM_PH_TrashBag',.9,.9,(.8,1.15)),('SM_PH_TrashBag',.8,1.2,(.8,1.1)),('SM_PH_TrashBag',.55,1.5,(.7,1.1)),('SM_PH_Tyre',.35,1.8,(.9,1.05)),('SM_ST_Box',.6,1.6,(.8,1.2)),('SM_PH_Suitcase',.12,1.7,(1,1)),('SM_DB_Litter_0',.4,1.0,(.9,1.4)),('SM_DB_Litter_2',.4,1.6,(.9,1.4)),('SM_DB_Rock_1',.4,1.9,(.6,1.3)),('SM_DB_Rock_3',.4,2.1,(.5,1.3)),('SM_PH_Jerrycan',.15,1.4,(1,1)),('SM_PH_Branches_1',.25,1.3,(.8,1.2))):
    q=rg.random(len(x))<p; m=q.sum(); t=rg.uniform(0,6.283,m); e=rg.uniform(.3,1,m)*r; put(n,x[q]+np.cos(t)*e,y[q]+np.sin(t)*e,0,rg.uniform(0,360,m),rg.uniform(*s,m))
# bushes: in clumps, along walls and water
x,y=grid(9.5); f=.5*nz(N3,x,y)+.5*nz(N1,x,y); c=at(M,x,y); k=np.isin(c,[YARD,GR,IND,GRASS,WOOD,FARM])&(f>.5)&(at(dB,x,y)>1)&(at(dA,x,y)>1.8)&(at(dW,x,y)>.9)&(at(dQ,x,y)>1.3)&(at(dR,x,y)>3)&(rg.random(len(x))<np.where(np.isin(c,[GRASS,WOOD]),.42,.27)); x,y=x[k],y[k]; k=far_from(x,y,1.2,.8); x,y=x[k],y[k]; print('bushes',len(x)); w=rg.integers(0,8,len(x))
for i,n in enumerate(('SM_PH_ShrubD_0','SM_PH_ShrubD_1','SM_PH_ShrubD_2','SM_PH_ShrubD_3','SM_PH_ShrubB_0','SM_PH_ShrubB_2','SM_PH_Nettle_0','SM_PH_Nettle_3')): q=w==i; put(n,x[q],y[q],-.03,rg.uniform(0,360,q.sum()),rg.uniform(.9,1.7,q.sum()))
# reeds: brooks and ponds
RX=[]
for t,l in D['R']:
    if t.get('waterway') and wtr15.kind(t) and len(l)>1:
        kd=wtr15.kind(t); g=geo.LineString(l); 
        if kd[0] not in('S','P'): continue
        for sg in(1,-1):
            for u in np.arange(1,g.length,1.9):
                p=g.interpolate(u); q=g.interpolate(min(g.length,u+.5)); v=np.array([q.x-p.x,q.y-p.y]); v/=max(1e-6,np.hypot(*v)); RX.append((p.x-v[1]*sg*(kd[1]*.80),p.y+v[0]*sg*(kd[1]*.80)))
for t,r,h in D['A']:
    if t.get('natural')=='water' or t.get('landuse') in('reservoir','basin'):
        g=geo.LineString(r)
        for u in np.arange(0,g.length,2.4): p=g.interpolate(u); RX.append((p.x,p.y))
RX=np.array(RX); k=(np.abs(RX).max(1)<5950)&(nz(N3,RX[:,0],RX[:,1])>.46)&(at(dA,RX[:,0],RX[:,1])>2.5)&(at(dB,RX[:,0],RX[:,1])>1)&(np.abs(RX).max(1)>330); RX=RX[k]; RX+=rg.uniform(-.35,.35,RX.shape); w=rg.integers(0,3,len(RX)); print('reeds',len(RX))
for i in range(3): q=w==i; put('SM_YD_Reed_%d'%i,RX[q,0],RX[q,1],-.45,rg.uniform(0,360,q.sum()),rg.uniform(.75,1.15,q.sum()))
# along the streets: yellow gas pipes, boards
rw=lambda t:min(26,max(3,geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[t['highway']]))/2; GP=[];BD=[]
for t,l in D['R']:
    h=t.get('highway')
    if h not in geo.W_ or len(l)<2 or t.get('tunnel')=='yes': continue
    g=geo.LineString(l); w=rw(t)
    if h in('residential','living_street','unclassified') and g.length>40 and rg.random()<.34:
        sg=rg.choice((1,-1))
        for u in np.arange(3,g.length-3,6): p=g.interpolate(u-.5); q=g.interpolate(u+.5); GP.append((p.x*.5+q.x*.5-(q.y-p.y)*sg*(w+2.9),p.y*.5+q.y*.5+(q.x-p.x)*sg*(w+2.9),math.degrees(math.atan2(q.y-p.y,q.x-p.x))))
    if h in('primary','secondary','trunk') and g.length>30:
        for u in np.arange(rg.uniform(0,260),g.length,260): p=g.interpolate(max(0,u-.5)); q=g.interpolate(u+.5); L=max(1e-6,math.hypot(q.x-p.x,q.y-p.y)); sg=rg.choice((1,-1)); BD.append((p.x-(q.y-p.y)/L*sg*(w+5.6),p.y+(q.x-p.x)/L*sg*(w+5.6),math.degrees(math.atan2(q.y-p.y,q.x-p.x))+90))
GP=np.array(GP); x,y=GP[:,0],GP[:,1]; c,s=np.cos(np.radians(GP[:,2])),np.sin(np.radians(GP[:,2])); k=np.abs(GP[:,:2]).max(1)<5900
for u in(-3,-1.5,0,1.5,3): k&=~np.isin(at(M,x+c*u,y+s*u),[ASPH,BLD,WAT,ARQ,RAMP,RAIL])
GP=GP[k]; print('gas',len(GP)); put('SM_YD_Gas',GP[:,0],GP[:,1],0,GP[:,2],1)
BD=np.array(BD); k=(np.abs(BD[:,:2]).max(1)<5900); BD=BD[k]; k=(at(dB,BD[:,0],BD[:,1])>4)&(at(dA,BD[:,0],BD[:,1])>2)&(at(dW,BD[:,0],BD[:,1])>2)&(at(dQ,BD[:,0],BD[:,1])>1.4)&far_from(BD[:,0],BD[:,1],2,1.5); BD=BD[k]; print('boards',len(BD)); put('SM_YD_Board',BD[:,0],BD[:,1],0,BD[:,2],1)
# concrete fences round the works
FN=[]
for t,r,h in D['A']:
    if t.get('landuse') in('industrial','military','railway','construction','garages') or t.get('power')=='substation':
        q=np.array(r); a=.5*abs(np.dot(q[:-1,0],q[1:,1])-np.dot(q[1:,0],q[:-1,1]))
        if a<5000 or np.abs(q).max()>5900: continue
        for p0,p1 in zip(q,q[1:]):
            L=np.hypot(*(p1-p0)); v=(p1-p0)/max(L,1e-6)
            for u in np.arange(1.5,L-.5,2.96): FN.append((*(p0+v*u),math.degrees(math.atan2(v[1],v[0]))))
FN=np.array(FN); x,y=FN[:,0],FN[:,1]; k=(at(dB,x,y)>1.9)&~np.isin(at(M,x,y),[ASPH,PAVE,WAT,ARQ,RAMP,RAIL,BLD])&(at(dA,x,y)>2.4); FN=FN[k]; print('fence',len(FN)); put('SM_YD_Fence',FN[:,0],FN[:,1],0,FN[:,2],1)
O={k:np.concatenate(v) for k,v in O.items()}
for k in list(O):      # nothing of it stands on a road or in the water
    v=O[k]; b=~np.isin(at(M,v[:,0],v[:,1]),[ASPH,RAMP,RAIL]+([] if 'Reed' in k else [WAT,ARQ])); b&=~((np.abs(v[:,0])<(700 if 'YD_' in k else 520))&(np.abs(v[:,1])<(620 if 'YD_' in k else 430))); O[k]=v[b]
print({k:len(v) for k,v in O.items()},sum(map(len,O.values())))
with open('fill15.bin','wb') as f:
    f.write(struct.pack('<I',len(O)))
    for k,v in O.items(): f.write(struct.pack('<I',len(k))+k.encode()+struct.pack('<I',len(v))+v.astype('<f4').tobytes())
# where are the empty places now
al=np.concatenate([v[:,:2] for v in O.values()]+[tr,ob]); g=np.ones((6000,6000),bool); g[ix(al[:,1]),ix(al[:,0])]=0; g&=~np.isin(M,[BLD,ASPH,WAT,RAMP]); g0=np.isin(M,[BLD,ASPH,WAT,RAMP]); e=nd.distance_transform_edt(~(g0|(~g)))*2; print('empty >15 m, share',(e>15).mean(),(e>25).mean())
