import json,lzma,pickle,struct,math,time,collections,numpy as np,shapely,random
from shapely.geometry import *
from shapely.ops import unary_union,linemerge
from shapely.strtree import STRtree
exec(open('read.py').read().split("P=read")[0].split('import json,struct')[1].split('\n',1)[1])
t0=time.time(); say=lambda *a:print(round(time.time()-t0),*a,flush=True)
rnd=random.Random(11); GJ=json.load(open(U+'MapData/kit/ground2.json')); D=pickle.load(lzma.open(U+'Tools/near.pkl.xz'))
def layer(g,m):
    v,f=GJ[g][m]; v=np.array(v)[:,:2]; P=[Polygon(v[q]) for q in f]; P=[p if p.is_valid else p.buffer(0) for p in P]; return unary_union([p.buffer(.01) for p in P])
bx=layer('old','Ground'); park=unary_union([layer('park',m) for m in('P_Lawn','P_Path','P_Track','P_Curb')]).buffer(.6).buffer(-.6); park=unary_union([Polygon(g.exterior) for g in getattr(park,'geoms',[park]) if g.area>500])
area=Polygon(max(getattr(bx,'geoms',[bx]),key=lambda g:g.area).exterior).difference(park); x0,y0,x1,y1=area.bounds
road=layer('old','Asphalt'); pv=layer('old','Pave'); wat=layer('old','Water'); say('layers',area.area,road.area,pv.area,area.bounds)
LW={'residential':3.5,'unclassified':3.4,'tertiary':3.5}
def lanes(t):
    try: return int(t.get('lanes','0').split(';')[0])
    except Exception: return 0
wid=lambda t:(lanes(t) or (1 if 'link' in t['highway'] else 2 if t['highway'] in LW else 3))*LW.get(t['highway'],3.5)+.6
road=unary_union([road]+[LineString(l).buffer(min(24,wid(t))/2,cap_style='flat') for t,l in D['R'] if t.get('highway') in ('primary','secondary','tertiary','residential','unclassified','trunk','primary_link','secondary_link','trunk_link','tertiary_link') and t.get('tunnel')!='yes' and LineString(l).intersects(bx)])
road=road.buffer(3,quad_segs=6).buffer(-3,quad_segs=6).buffer(-1).buffer(1).intersection(area)
bu=unary_union([Polygon(b).buffer(0) for b in D['B'] if x0-50<b[0][0]<x1+50 and y0-50<b[0][1]<y1+50]); say('bld')
road=road.difference(bu.buffer(.6)); road=unary_union([g for g in getattr(road,'geoms',[road]) if g.area>60]).simplify(.06)
MAIN={'primary','secondary','tertiary','residential','unclassified','trunk','primary_link','secondary_link','trunk_link','tertiary_link','busway','road'}
main=[(LineString(l),t) for t,l in D['R'] if t.get('highway') in MAIN and t.get('tunnel')!='yes']; main=[(l.intersection(area),t) for l,t in main if l.intersects(area)]
serv=[LineString(l) for t,l in D['R'] if t.get('highway') in('service','living_street')]; serv=unary_union([l for l in serv if l.intersects(area)])
rb=road.boundary;  shapely.prepare(road)
def flat(g): return [q for q in getattr(g,'geoms',[g]) if q.geom_type=='LineString' and q.length>1]
def half(l):
    d=[]
    for k in np.linspace(.08,.92,9):
        p=l.interpolate(k,normalized=True)
        if road.contains(p): d.append(rb.distance(p))
    return float(np.median(d)) if d else 0
# junctions of the main roads
deg=collections.Counter(); pos={}
for t,l in D['R']:
    if t.get('highway') in MAIN and t.get('tunnel')!='yes':
        for i,p in enumerate(l): k=(round(p[0],1),round(p[1],1)); pos[k]=p; deg[k]+=1 if i in(0,len(l)-1) else 2
J=[(Point(pos[k])) for k,d in deg.items() if d>=3 and area.contains(Point(pos[k]))]; say('junctions',len(J))
ways=[(q,half(q),t) for l,t in main for q in flat(l)]; ways=[w for w in ways if w[1]>1.6]; wt=STRtree([w[0] for w in ways])
jd=[]
for p in J:
    h=[ways[i][1] for i in wt.query(p.buffer(1)) if ways[i][0].distance(p)<1]; r=(max(h) if h else 4)+2.2; jd.append((p,r))
jz=unary_union([p.buffer(r) for p,r in jd]) if jd else Polygon(); sz=serv.buffer(2.9)
lines=[]     # polygons of white paint
def off(l,o): 
    try: g=l.offset_curve(o,quad_segs=4) if abs(o)>.01 else l
    except Exception: return []
    return flat(g)
def dash(l,a,b):
    s=0; out=[]
    while s<l.length-.5: out.append(shapely.ops.substring(l,s,min(l.length,s+a))); s+=a+b
    return out
inner=box(-620,-560,620,620)
for l,h,t in ways:
    one=t.get('oneway')=='yes' or 'link' in t.get('highway',''); W=2*h; n=max(1,round((W-.6)/3.5)) if one else max(2,2*round((W-.6)/7)); lw=(W-.7)/n
    for i in range(1,n):
        o=-h+.35+i*lw; mid=(not one and i==n//2)
        for q in off(l,o):
            for g in flat(q.difference(jz)):
                if mid and n>=4: lines+= [x.buffer(.07,cap_style='flat') for s in(-.16,.16) for x in off(g,s)]
                else: lines+=[x.buffer(.07,cap_style='flat') for x in dash(g,3,5 if W>9 else 4)]
    if W>6.5:
        for o in(-h+.42,h-.42):
            for q in off(l,o):
                for g in flat(q.difference(jz).difference(sz)): lines.append(g.buffer(.06,cap_style='flat'))
zeb=[]
for p,r in jd:
    if not inner.contains(p): continue
    for i in wt.query(p.buffer(1)):
        l,h,t=ways[i]
        if l.distance(p)>1 or h<2.4: continue
        s=l.project(p)
        for sg in(-1,1):
            c=s+sg*(r+2.6)
            if c<3 or c>l.length-3: continue
            a=np.array(l.interpolate(c-.5).coords[0]); b=np.array(l.interpolate(c+.5).coords[0]); d=(b-a)/np.linalg.norm(b-a); q=np.array([-d[1],d[0]]); m=(a+b)/2
            if any(np.hypot(*(m-z[0]))<9 for z in zeb): continue
            zeb.append((m,d,h,q))
            for k in np.arange(-h+.5,h-.4,1.0):
                e=m+q*k; lines.append(Polygon([e-d*1.6-q*.25,e+d*1.6-q*.25,e+d*1.6+q*.25,e-d*1.6+q*.25]))
            if h>3:
                e=m+d*sg*2.9; lines.append(Polygon([e-d*.18-q*(h-.6),e+d*.18-q*(h-.6),e+d*.18+q*(h-.6),e-d*.18+q*(h-.6)]))
zbz=unary_union([Polygon([m-d*2.2-q*(h+4),m+d*2.2-q*(h+4),m+d*2.2+q*(h+4),m-d*2.2+q*(h+4)]) for m,d,h,q in zeb]) if zeb else Polygon()
say('lines',len(lines),'zebra',len(zeb))
line=unary_union(lines).intersection(road.buffer(-.1))
# keep dashes out of the zebras
kerb=road.buffer(.17,quad_segs=4,join_style='mitre',mitre_limit=2).difference(road).difference(park.buffer(.05)).difference(zbz).intersection(area)
hard=road.buffer(.17,quad_segs=4,join_style='mitre',mitre_limit=2)
mu=unary_union([l.buffer(h) for l,h,t in ways if t.get('highway') not in('trunk','trunk_link','busway')])
strip=mu.buffer(5.0).difference(mu.buffer(2.3))
R0=json.load(open(U+'MapData/route.json')); rl=LineString(R0['path']).simplify(3); rp=rl.buffer(2.6)
big=unary_union([g for g in bu.geoms if g.area>900]).buffer(6.5,join_style='mitre',mitre_limit=2); small=bu.buffer(1.6,join_style='mitre',mitre_limit=2)
pave=unary_union([pv.buffer(.55),strip,big,small,rp,zbz]).buffer(1.2,quad_segs=3).buffer(-2.0,quad_segs=3).buffer(.8,quad_segs=3).simplify(.06)
free=area.difference(unary_union([hard,wat,bu]))
pave=pave.intersection(free); lawn=free.difference(pave.buffer(.09,quad_segs=2)).buffer(-.45,quad_segs=3).buffer(.45,quad_segs=3).intersection(free).simplify(.05)
keep=[g for g in lawn.geoms if g.area>9]; lawn=unary_union(keep); pave=free.difference(lawn.buffer(.09,quad_segs=2))
edge=free.intersection(lawn.buffer(.09,quad_segs=2)).difference(lawn).difference(hard.buffer(.05)); say('zones lawn',lawn.area,'pave',pave.area,'road',road.area)
pickle.dump(dict(road=road,line=line,kerb=kerb,pave=pave,lawn=lawn,edge=edge,park=park,bu=bu,zeb=zeb,area=area,ways=[(l,h,t.get('highway')) for l,h,t in ways],wat=wat,rl=rl,strip=strip,mu=mu),open('zones.pkl','wb')); say('saved')
