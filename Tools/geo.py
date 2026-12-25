# Whole Tashkent from OpenStreetMap (ODbL) -> chunk meshes. Map metres: x east, y north, origin 41.3145 N 69.2480 E
import sys,os,json,math,pickle,time,collections,random
if os.path.isdir(r'D:\Birkun\Tools\pylib'): sys.path.insert(0,r'D:\Birkun\Tools\pylib')
import numpy as np, shapely
from shapely.geometry import Polygon,LineString,Point,box,MultiPolygon
from shapely.ops import unary_union
from shapely.strtree import STRtree
K=math.cos(math.radians(41.3145))*111320; XY=lambda lon,lat:((lon-69.2480)*K,(lat-41.3145)*110574)
LL=(69.118,41.212,69.385,41.400)
def read_pbf(path):
    import osmium
    B=[];R=[];A=[];N=[]
    class H(osmium.SimpleHandler):
        def node(s,n):
            t=n.tags
            if ('railway' in t and t['railway'] in('station','subway_entrance')) or 'place' in t or t.get('natural')=='tree' or t.get('shop')=='mall':
                l=n.location
                if LL[0]<l.lon<LL[2] and LL[1]<l.lat<LL[3]: N.append((dict(t),XY(l.lon,l.lat)))
        def way(s,w):
            t=w.tags
            if 'highway' in t or 'waterway' in t or t.get('railway') in('rail','tram') or t.get('natural')=='tree_row':
                try: p=[(n.lon,n.lat) for n in w.nodes if n.location.valid()]
                except Exception: return
                if len(p)>1 and any(LL[0]<a<LL[2] and LL[1]<b<LL[3] for a,b in p): R.append((dict(t),[XY(*q) for q in p]))
        def area(s,a):
            t=a.tags; k='building' in t
            if not k and t.get('natural') not in('water','wood','scrub') and t.get('leisure') not in('park','garden','pitch','stadium') and 'landuse' not in t and t.get('waterway')!='riverbank': return
            try:
                for o in a.outer_rings():
                    p=[(n.lon,n.lat) for n in o]
                    if len(p)<4 or not any(LL[0]<x<LL[2] and LL[1]<y<LL[3] for x,y in p): continue
                    h=[[XY(n.lon,n.lat) for n in i] for i in a.inner_rings(o)]; (B if k else A).append((dict(t),[XY(*q) for q in p],h))
            except Exception: pass
    H().apply_file(path,locations=True); return dict(B=B,R=R,A=A,N=N)
def read_json(path):
    E=json.load(open(path,encoding='utf8'))['elements']; B=[];R=[];A=[];N=[]
    for e in E:
        t=e.get('tags',{}); g=[XY(p['lon'],p['lat']) for p in e.get('geometry',[]) if p]
        if e['type']=='node' and 'lat' in e: N.append((t,XY(e['lon'],e['lat'])))
        elif 'building' in t and len(g)>3: B.append((t,g,[]))
        elif 'highway' in t or 'waterway' in t or t.get('railway') in('rail','tram'): R.append((t,g))
        elif len(g)>3: A.append((t,g,[]))
    return dict(B=B,R=R,A=A,N=N)
class M:
    def __init__(s): s.v=[];s.f=[];s.u=[];s.c=[]
    def quad(s,p,uv,c):
        i=len(s.v); s.v+=p; s.f.append((i,i+1,i+2)); s.f.append((i,i+2,i+3)); s.u+=uv; s.c+=[c]*4
    def tri(s,V,F,c,uv=None):
        i=len(s.v); s.v+=[tuple(p) for p in V]; s.f+=[(a+i,b+i,d+i) for a,b,d in F]; s.u+=uv or [(p[0],p[1]) for p in V]; s.c+=[c]*len(V)
def tris(pg):
    out=[]
    for g in getattr(pg,'geoms',[pg]):
        if g.geom_type!='Polygon' or g.area<.05: continue
        try: T=shapely.constrained_delaunay_triangles(g)
        except Exception: continue
        for t in T.geoms: c=list(t.exterior.coords)[:3]; a=(c[1][0]-c[0][0])*(c[2][1]-c[0][1])-(c[1][1]-c[0][1])*(c[2][0]-c[0][0]); out.append(c if a>0 else c[::-1])
    return out
W_={'motorway':15,'trunk':15,'primary':14,'secondary':11,'tertiary':8.5,'residential':5.5,'unclassified':6,'living_street':5,'service':3.6,'motorway_link':6.5,'trunk_link':6.5,'primary_link':6.5,'secondary_link':6,'tertiary_link':5.5}
def num(s,d=None):
    try: return float(str(s).replace(',','.').split(';')[0].split()[0])
    except Exception: return d
def btype(t,p,area,rnd):
    b=t.get('building','yes'); lv=num(t.get('building:levels')); h=num(t.get('height')); u=t.get('amenity',''); 
    if b in('apartments','residential','dormitory') or (lv and lv>=4 and b in('yes','house')): k='A'
    elif b in('house','detached','hut','garage','garages','shed','bungalow','semidetached_house','farm','barn') : k='H'
    elif b in('commercial','retail','office','hotel','supermarket','kiosk','mall') or 'shop' in t: k='C'
    elif b in('industrial','warehouse','hangar','factory'): k='I'
    elif b in('school','kindergarten','hospital','university','college','public','government','mosque','church','train_station','civic') or u: k='P'
    else:
        r=p.minimum_rotated_rectangle; c=list(r.exterior.coords); s=sorted((math.dist(c[0],c[1]),math.dist(c[1],c[2]))); 
        if area<330: k='H'
        elif 9.5<s[0]<19 and s[1]>28 and p.area/max(1,r.area)>.8: k='A'
        elif area>1400: k='C'
        else: k='P'
    if h is None:
        if lv: h=lv*{'A':2.9,'H':3.1,'C':3.7,'I':5,'P':3.6}[k]+.9
        else: h={'A':rnd.choice((12.5,12.5,15.4,26.9)),'H':rnd.choice((3.5,3.6,3.8,6.6)),'C':rnd.choice((8,12,8)),'I':rnd.choice((7,9)),'P':rnd.choice((7.8,11,11))}[k]
    if k=='C' and h>38: k='G'
    return k,max(2.6,min(h,170))
TY={'H':.05,'A':.25,'P':.45,'C':.65,'G':.85,'I':.95}; FH={'H':3.1,'A':2.9,'P':3.6,'C':3.7,'G':3.6,'I':5}; BW={'H':3.6,'A':3.2,'P':3.6,'C':3.4,'G':1.6,'I':6}
def building(m,rf,t,ring,holes,rnd):
    p=Polygon(ring,holes)
    if not p.is_valid: p=p.buffer(0)
    if p.geom_type=='MultiPolygon': p=max(p.geoms,key=lambda g:g.area)
    if p.is_empty or p.area<9: return None
    p=shapely.geometry.polygon.orient(p.simplify(.25)); ar=p.area; k,h=btype(t,p,ar,rnd); nf=max(1,round(h/FH[k])); col=(TY[k],rnd.random(),rnd.random(),1.)
    for ringc in [p.exterior]+list(p.interiors):
        c=list(ringc.coords); 
        for a,b in zip(c,c[1:]):
            L=math.dist(a,b)
            if L<.3: continue
            n=max(1,round(L/BW[k])) if L>1.6 else 0; u=n if n else .0
            m.quad([(a[0],a[1],-.3),(b[0],b[1],-.3),(b[0],b[1],h),(a[0],a[1],h)],[(0,-.3/h*nf),(u,-.3/h*nf),(u,nf),(0,nf)],col)
    r=p.minimum_rotated_rectangle
    if k=='H' and ar<420 and r.area>0 and ar/r.area>.86 and not p.interiors:   # hipped roof with eaves
        c=[np.array(q) for q in list(shapely.geometry.polygon.orient(r).exterior.coords)[:4]]
        if math.dist(c[0],c[1])<math.dist(c[1],c[2]): c=c[1:]+c[:1]
        ax=(c[1]-c[0])/max(.1,np.linalg.norm(c[1]-c[0])); ay=(c[3]-c[0])/max(.1,np.linalg.norm(c[3]-c[0])); w=np.linalg.norm(c[3]-c[0]); L=np.linalg.norm(c[1]-c[0]); o=.45; e=[c[0]-ax*o-ay*o,c[1]+ax*o-ay*o,c[2]+ax*o+ay*o,c[3]-ax*o+ay*o]; hz=min(2.6,w*.24); g0=c[0]+ay*w/2+ax*min(L/2,w*.5); g1=c[1]+ay*w/2-ax*min(L/2,w*.5)
        V=[(*q,h-.08) for q in e]+[(*g0,h+hz),(*g1,h+hz)]; rf.tri([V[0],V[1],V[5],V[4],V[2],V[3]],[(0,1,2),(0,2,3),(1,4,2),(4,5,3),(4,3,2),(5,0,3)],col); rf.tri(V[:4],[(0,2,1),(0,3,2)],col)
    else:
        par=.7 if k!='H' else .25
        for q in tris(p): rf.tri([(*a,h-.0) for a in q],[(0,1,2)],col)
        if ar>60 and k!='H':     # parapet
            i=p.buffer(-.28,join_style='mitre')
            if i.geom_type=='Polygon' and not i.is_empty:
                for ringc,s in((p.exterior,1),(shapely.geometry.polygon.orient(i).exterior,-1)):
                    c=list(ringc.coords)
                    for a,b in zip(c,c[1:]):
                        q=[(a[0],a[1],h),(b[0],b[1],h),(b[0],b[1],h+par),(a[0],a[1],h+par)]; rf.quad(q if s>0 else q[::-1],[(0,0)]*4,col)
                for q in tris(p.difference(i)): rf.tri([(*a,h+par) for a in q],[(0,1,2)],col)
            if ar>220:           # lift house and vents so roofs are not empty from above
                g=p.representative_point(); d=1.7
                for dx,s,hh in((0,2.0,2.3),(6,.7,1.1),(-7,.9,1.4)):
                    x,y=g.x+dx,g.y+dx*.3
                    if not p.contains(Point(x,y).buffer(s+1)): continue
                    b=[(x-s,y-s),(x+s,y-s),(x+s,y+s),(x-s,y+s)]
                    for a,c in zip(b,b[1:]+b[:1]): rf.quad([(*a,h),(*c,h),(*c,h+hh),(*a,h+hh)],[(0,0)]*4,col)
                    rf.quad([(*a,h+hh) for a in b],[(0,0)]*4,col)
    return k,h,p
def run(D,out,inner,skip,cell=1000,lim=None,bin_=None):
    t0=time.time(); rnd=random.Random(7); hole=box(*inner); C=collections.defaultdict(lambda:collections.defaultdict(M)); st=collections.Counter(); keep=[]
    key=lambda x,y:(int(math.floor(x/cell)),int(math.floor(y/cell))); BL=[]
    for t,r,h in D['B']:
        x,y=np.mean(r[:-1],0)
        if (bin_ or inner)[0]<x<(bin_ or inner)[2] and (bin_ or inner)[1]<y<(bin_ or inner)[3]: st['inner']+=1; continue
        if any((x-a)**2+(y-b)**2<q*q for a,b,q in skip): st['landmark']+=1; continue
        c=C[key(x,y)]; 
        try: g=building(c['Wall'],c['Roof'],t,r,h,rnd)
        except Exception as e: st['err']+=1; continue
        if g: st[g[0]]+=1; BL.append(g[2])
    print('buildings',dict(st),round(time.time()-t0)); T=STRtree(BL)
    # roads
    seg=collections.defaultdict(list); foot=collections.defaultdict(list); rail=[]; can=[]; mark=collections.defaultdict(list); trees=[]
    for t,l in D['R']:
        L=LineString(l); h=t.get('highway'); 
        if h in W_ and t.get('tunnel')!='yes':
            w=num(t.get('width'),0) or (num(t.get('lanes'),0)*3.4+.8) or W_[h]; w=min(26,max(3,w)); seg['m'].append((L,w/2,h))
        elif h in('footway','pedestrian','path','steps','cycleway') and t.get('area')!='yes': foot['f'].append((L,1.3))
        elif t.get('railway')=='rail': rail.append((L,1.7))
        elif t.get('waterway') in('river','canal','stream') and t.get('tunnel')!='yes': can.append((L,{'river':11,'canal':5,'stream':1.6}[t['waterway']]))
        if t.get('natural')=='tree_row': trees+= [p.coords[0] for p in [L.interpolate(k*7) for k in range(int(L.length/7))]]
    wat=[]; grass=[]
    for t,r,h in D['A']:
        try: p=Polygon(r,h).buffer(0)
        except Exception: continue
        if t.get('natural')=='water' or t.get('waterway')=='riverbank': wat.append(p)
        elif t.get('leisure') in('park','garden','pitch','stadium') or t.get('landuse') in('grass','forest','cemetery','recreation_ground','meadow','orchard','farmland','village_green') or t.get('natural') in('wood','scrub'): grass.append((p,t))
    def tree_of(L): return STRtree([a[0] for a in L]) if L else None
    ST,FT,RT,CT,WT,GT=[tree_of(x) for x in(seg['m'],foot['f'],rail,can,[(w,) for w in wat],grass)]
    x0,y0,x1,y1=[int(math.floor(v/cell)) for v in(*XY(LL[0],LL[1]),*XY(LL[2],LL[3]))]; edge=box(*XY(LL[0],LL[1]),*XY(LL[2],LL[3])); tr=[]
    for cx in range(x0,x1+1):
        for cy in range(y0,y1+1):
            b=box(cx*cell,cy*cell,(cx+1)*cell,(cy+1)*cell)
            if hole.contains(b): continue
            bb=b.buffer(40); c=C[cx,cy]; clip=lambda g: g.intersection(b).difference(hole)
            un=lambda Tr,L,f=1.,e=0.: unary_union([L[i][0].intersection(bb).buffer(L[i][1]*f+e,quad_segs=3,cap_style='round') for i in Tr.query(bb)]) if Tr is not None else Polygon()
            road=un(ST,seg['m']); walk=unary_union([seg['m'][i][0].intersection(bb).buffer(seg['m'][i][1]+2.4,quad_segs=3) for i in (ST.query(bb) if ST is not None else []) if seg['m'][i][1]>=4]); water=unary_union([un(CT,can)]+[wat[i].intersection(bb) for i in (WT.query(bb) if WT is not None else [])]); brd=road.intersection(water.buffer(1)); water_=water.difference(road.buffer(.3))
            gr=unary_union([grass[i][0].intersection(bb) for i in (GT.query(bb) if GT is not None else [])]); rl=un(RT,rail); near=[BL[i] for i in T.query(b)]; bu=unary_union(near) if near else Polygon()
            hard=unary_union([road,walk]); layers=[('Asphalt',road,.06),('Pave',unary_union([walk,un(FT,foot['f'])]).difference(unary_union([road,water])),.10),('Water',water_,-.25),('Grass',gr.difference(unary_union([hard,water,bu])),.03),('Rail',rl.difference(unary_union([road])),.12),('Ground',b.difference(unary_union([hard,water_,gr])),.0)]
            for n,g,z in layers:
                for q in tris(clip(g)): c[n].tri([(*a,z) for a in q],[(0,1,2)],(0,0,0,1))
            # curbs of the water, white lines
            for i in (ST.query(b) if ST is not None else []):
                L,w,h=seg['m'][i]
                if h in('motorway','trunk','primary','secondary','tertiary'):
                    G=clip(L)
                    for g in getattr(G,'geoms',[G]):
                        if g.geom_type!='LineString' or g.length<8: continue
                        s=0
                        while s<g.length-4:
                            a,d=np.array(g.interpolate(s).coords[0]),np.array(g.interpolate(s+3).coords[0]); v=(d-a)/max(.1,np.linalg.norm(d-a)); nn=np.array([-v[1],v[0]])*.08; c['Line'].quad([(*(a-nn),.075),(*(d-nn),.075),(*(d+nn),.075),(*(a+nn),.075)],[(0,0)]*4,(0,0,0,1)); s+=9
                # trees on both sides
                if h!='service' and w>=2.5:
                    G=clip(L); stp=9 if w>3 else 15
                    for g in getattr(G,'geoms',[G]):
                        if g.geom_type!='LineString': continue
                        s=rnd.random()*stp
                        while s<g.length:
                            a,d=np.array(g.interpolate(s).coords[0]),np.array(g.interpolate(min(g.length,s+1)).coords[0]); v=d-a; q=np.linalg.norm(v)
                            if q>0:
                                nn=np.array([-v[1],v[0]])/q*(w+(1.4 if w>=4 else .9))*(1 if rnd.random()<.5 else -1); tr.append((*(a+nn),rnd.random(),0 if w>3 else 1))
                            s+=stp*rnd.uniform(.7,1.4)
            for i in (GT.query(b) if GT is not None else []):
                p,t=grass[i]
                if t.get('leisure') in('park','garden') or t.get('natural')=='wood' or t.get('landuse') in('forest','orchard','cemetery'):
                    G=p.intersection(b).difference(hole)
                    if G.is_empty: continue
                    bx=G.bounds; n=int(min(1500,G.area/130)); shapely.prepare(G)
                    for _ in range(n):
                        q=(rnd.uniform(bx[0],bx[2]),rnd.uniform(bx[1],bx[3]))
                        if G.contains(Point(q)): tr.append((*q,rnd.random(),2))
            if tr:                # drop trees in walls, water and on roads
                P=shapely.points(np.array([q[:2] for q in tr if len(q)==4])); no=unary_union([bu.buffer(1.0),water,road.buffer(.3)]); shapely.prepare(no); ok=~shapely.contains(no,P); trees+= [q for q,o in zip(tr,ok) if o]; tr=[]
    n=0; S={}
    for (cx,cy),c in C.items():
        for k,m in c.items():
            if m.f: S['%s_%d_%d'%(k,cx+50,cy+50)]=dict(v=np.array(m.v,np.float32),f=np.array(m.f,np.int32),u=np.array(m.u,np.float32),c=np.array(m.c,np.float32)); n+=len(m.f)
    keep=[(t,x,y) for t,(x,y) in D['N'] if t.get('railway') in('station','subway_entrance') or 'place' in t]
    pickle.dump(dict(S=S,trees=[q for q in trees if len(q)==4],nodes=keep),open(out,'wb'),protocol=4); print('meshes',len(S),'tris',n,'trees',len(trees),'time',round(time.time()-t0)); return S,trees
