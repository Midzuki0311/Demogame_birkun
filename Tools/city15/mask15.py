# what is under the feet, every 2 m of 12x12 km. For the things in empty places, for the grass around the player and for the crowd
import sys,pickle,numpy as np,math,json
sys.path[:0]=['/mnt/user-data/outputs/v14/city','/mnt/user-data/uploads/Birkun/Tools']
import geo,wtr15
from PIL import Image,ImageDraw
N=6000; H=6000; S=2.0
im=Image.new('L',(N,N),0); d=ImageDraw.Draw(im); P=lambda c:[((x+H)/S,(y+H)/S) for x,y in c]
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb')); near=lambda l:any(abs(x)<H+300 and abs(y)<H+300 for x,y in l)
def poly(r,h,k):
    if not near(r) or len(r)<3: return
    if not h: d.polygon(P(r),fill=k); return
    X=np.array(P(r)); a=np.floor(X.min(0)).astype(int)-1; b=np.ceil(X.max(0)).astype(int)+2; a=np.maximum(a,0); b=np.minimum(b,N)
    if (b<=a).any(): return
    m=Image.new('L',tuple(int(v) for v in b-a),0); q=ImageDraw.Draw(m); sh=lambda c:[(x-a[0],y-a[1]) for x,y in P(c)]
    q.polygon(sh(r),fill=255); [q.polygon(sh(c),fill=0) for c in h if len(c)>2]; im.paste(k,tuple(int(v) for v in a),m)
def line(l,w,k):
    if not near(l): return
    p=P(l); w=max(1,int(round(w/S))); d.line(p,fill=k,width=w,joint='curve')
GR,ASPH,PAVE,BLD,WAT,ARQ,GRASS,RAMP,RAIL,PITCH,FARM,IND,YARD,WOOD=range(14)
LU={'residential':YARD,'industrial':IND,'commercial':IND,'retail':PAVE,'construction':IND,'garages':IND,'brownfield':IND,'railway':IND,'farmland':FARM,'vineyard':FARM,'farmyard':FARM,'greenhouse_horticulture':FARM,'orchard':WOOD,'forest':WOOD,'grass':GRASS,'cemetery':GRASS,'greenery':GRASS,'meadow':GRASS,'recreation_ground':GRASS,'village_green':GRASS,'landfill':IND,'military':IND,'religious':PAVE}
A=[]
for t,r,h in D['A']:
    k=LU.get(t.get('landuse')); l=t.get('leisure'); n=t.get('natural')
    if l in('park','garden'): k=GRASS
    if l in('pitch','stadium'): k=PITCH
    if n=='wood': k=WOOD
    if n=='scrub': k=GRASS
    if n=='water' or t.get('waterway')=='riverbank' or t.get('landuse') in('reservoir','basin'): k=WAT
    if k is not None:
        q=np.array(r); a=.5*abs(np.dot(q[:-1,0],q[1:,1])-np.dot(q[1:,0],q[:-1,1])); A.append((k==WAT,k==PITCH,-a,k,r,h))
A.sort(key=lambda z:z[:3])
for w,p,a,k,r,h in A:
    if not w: poly(r,h,k)
land=np.array(im,np.uint8).copy()
FT={'footway','path','cycleway','pedestrian','steps'}
for t,l in D['R']:
    if t.get('highway') in FT and t.get('area')!='yes': line(l,3 if t['highway']!='pedestrian' else 5,PAVE)
for t,l in D['R']:
    h=t.get('highway')
    if h in geo.W_ and t.get('tunnel')!='yes':
        w=geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[h]; line(l,min(26,max(3,w))+(5 if w>7 else 1.5),PAVE)
for t,l in D['R']:
    h=t.get('highway')
    if h in geo.W_ and t.get('tunnel')!='yes':
        w=geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[h]; line(l,min(26,max(3,w)),ASPH)
    elif t.get('railway') in('rail','tram'): line(l,5,RAIL)
Bh=[]
for t,r,h in D['B']: poly(r,h,BLD)
for w,p,a,k,r,h in A:
    if w: poly(r,h,WAT)
for t,l in D['R']:
    if t.get('waterway') and wtr15.kind(t) and t.get('tunnel') not in('yes','culvert'): line(l,2*wtr15.kind(t)[1]+1,WAT)
# roads over the canals: bridges
m=np.array(im,np.uint8)
im2=Image.fromarray(m); d=ImageDraw.Draw(im2)
for t,l in D['R']:
    h=t.get('highway')
    if h in geo.W_ and t.get('tunnel')!='yes' and near(l):
        w=geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[h]; line(l,min(26,max(3,w)),ASPH)
for t,r,h in D['B']: 
    if near(r) and not h: d.polygon(P(r),fill=BLD)
im=im2
E2=np.array(im,np.uint8); E2[(np.array(im)==BLD)&(m!=BLD)&(m!=ASPH)&(m!=PAVE)]=BLD
PL=json.load(open('/mnt/user-data/outputs/v13/places/places.json')); d=ImageDraw.Draw(im)
for c in PL['CUT']+PL['CUTB']: d.polygon(P(c),fill=BLD)
for f in('far_lines15.pkl',):
    try:
        for c,o in pickle.load(open('/mnt/user-data/outputs/v14/city/'+f,'rb')): line(c,2*o+.5,ARQ)
    except FileNotFoundError: print('no',f)
for c,o in pickle.load(open('/mnt/user-data/outputs/v14/city/near_lines15.pkl','rb')): line(c,2*o+.5,ARQ)
for q in pickle.load(open('/mnt/user-data/outputs/v14/city/strips15.pkl','rb')):
    p,on,h=q['p'],q['on'],q['h']
    for e in range(len(p)-1):
        if on[e] and on[e+1]: line([p[e],p[e+1]],2*q['wd']+1,RAMP)
# the centre was drawn by hand: its real roads, pavements and lawns
import shapely
Z=pickle.load(open('/tmp/claude-0/s/377803463869/scratchpad/gr/zones15.pkl','rb')); base=np.array(im,np.uint8).copy(); q=Image.fromarray(base); d=ImageDraw.Draw(q)
def fillz(g,k):
    t=Image.new('L',(N,N),0); e=ImageDraw.Draw(t)
    for p in getattr(g,'geoms',[g]):
        if p.geom_type!='Polygon': continue
        e.polygon(P(p.exterior.coords),fill=1); [e.polygon(P(h.coords),fill=0) for h in p.interiors]
    return np.array(t)>0
R=np.array(q); A=fillz(Z['area'],1); hold=np.isin(base,[BLD,WAT,ARQ,RAMP,PITCH])
for n,k in(('lawn',None),('pave',PAVE),('strip',GRASS),('road',ASPH)):
    f=fillz(Z[n],1)&A&~hold
    if k is None: R[f&np.isin(R,[PAVE,ASPH])]=YARD
    else: R[f]=k
im=Image.fromarray(R)
M=np.array(im,np.uint8); np.savez_compressed('mask15.npz',m=M,land=land)
print(M.shape,np.bincount(M.ravel(),minlength=14)*4/1e6)
C=np.array([(120,105,85),(60,60,62),(150,150,145),(200,120,90),(40,110,200),(0,220,255),(90,150,60),(255,0,255),(90,60,40),(150,200,120),(190,180,90),(130,120,120),(160,140,110),(30,100,40)],np.uint8)
Image.fromarray(C[M][::-1]).resize((1500,1500)).save('/tmp/m.png'); Image.fromarray(C[M[2500:3500,2500:3500]][::-1]).save('/tmp/m2.png')
