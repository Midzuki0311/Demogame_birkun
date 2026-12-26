# marks on the roads and traffic lights where they really are
import json,lzma,pickle,math,collections,sys,numpy as np,shapely
from shapely.geometry import *; from shapely.ops import unary_union,substring; from shapely.strtree import STRtree
Z=pickle.load(open('zones.pkl','rb')); o=pickle.load(lzma.open('/mnt/user-data/uploads/Birkun/Tools/v11/osm2.pkl.xz')); road,area,park,bu=Z['road'],Z['area'],Z['park'],Z['bu']; rb=road.boundary; shapely.prepare(road)
MAIN={'primary','secondary','tertiary','residential','unclassified','trunk','primary_link','secondary_link','trunk_link','tertiary_link','busway'}
flat=lambda g:[q for q in getattr(g,'geoms',[g]) if q.geom_type=='LineString' and q.length>1]
RW=[(t,p) for t,p in o['W'] if t.get('highway') in MAIN and t.get('tunnel')!='yes' and LineString(p).intersects(area)]
def half(l):
    d=[rb.distance(l.interpolate(k,normalized=True)) for k in np.linspace(.08,.92,9) if road.contains(l.interpolate(k,normalized=True))]; return float(np.median(d)) if d else 0
def num(t,k):
    try: return int(str(t.get(k,'0')).split(';')[0])
    except Exception: return 0
deg=collections.Counter(); pos={}
for t,l in RW:
    for i,p in enumerate(l): k=(round(p[0],1),round(p[1],1)); pos[k]=p; deg[k]+=1 if i in(0,len(l)-1) else 2
J=[Point(pos[k]) for k,d in deg.items() if d>=3]; Jt=STRtree(J)
ways=[(q,half(q),t) for t,l in RW for q in flat(LineString(l).intersection(area))]; ways=[w for w in ways if w[1]>1.6]; wt=STRtree([w[0] for w in ways])
jd=[]
for p in J:
    h=[ways[i][1] for i in wt.query(p.buffer(1)) if ways[i][0].distance(p)<1]; jd.append((p,(max(h) if h else 4)+2.0))
jz=unary_union([p.buffer(r) for p,r in jd]); serv=unary_union([LineString(p) for t,p in o['W'] if t.get('highway') in('service','living_street') and LineString(p).intersects(area)]); sz=serv.buffer(2.9)
def off(l,x):
    try: g=l.offset_curve(x,quad_segs=4) if abs(x)>.01 else l
    except Exception: return []
    return flat(g)
def dash(l,a,b):
    s=0; r=[]
    while s<l.length-.5: r.append(substring(l,s,min(l.length,s+a))); s+=a+b
    return r
lines=[]; yellow=[]; zeb=[]; stops=[]; arrows=[]; tab=[]
def tan(l,s):
    a=np.array(l.interpolate(max(0,s-.6)).coords[0]); b=np.array(l.interpolate(min(l.length,s+.6)).coords[0]); d=b-a; n=np.linalg.norm(d); return d/n if n>1e-6 else np.array([1.,0])
def side(l,i,m,d,q,sg):        # free half of the road on this side: to its edge or half way to the next carriageway
    r=LineString([m+q*sg*.05,m+q*sg*26]); g=[x for x in flat(r.intersection(road)) if x.distance(Point(m))<.4]; a=g[0].length if g else 0.; opp=0
    for j in wt.query(r):
        if j==i: continue
        l2=ways[j][0]; x=r.intersection(l2)
        if x.is_empty: continue
        x=x if x.geom_type=='Point' else x.centroid; k=x.distance(Point(m)); d2=tan(l2,l2.project(x))
        if k>1.2 and abs(d2@d)>.93 and k/2<a: a=k/2; opp=1 if d2@d<0 and ways[j][2].get('oneway')=='yes' else 2
    return a,opp
def extent(i):
    l,h,t=ways[i]; L=[];Rr=[];o1=[];o2=[]
    for k in np.linspace(.12,.88,7):
        s=l.length*k; d=tan(l,s); q=np.array([-d[1],d[0]]); m=np.array(l.interpolate(s).coords[0])
        if not road.contains(Point(m)): continue
        a,x=side(l,i,m,d,q,1); b,y=side(l,i,m,d,q,-1); L.append(a); Rr.append(b); o1.append(x); o2.append(y)
    if not L: return 0,0,0,0
    return float(np.median(L)),float(np.median(Rr)),collections.Counter(o1).most_common(1)[0][0],collections.Counter(o2).most_common(1)[0][0]
EX=[extent(i) for i in range(len(ways))]
# zebras of the map
CR=[(t,p) for t,p in o['N'] if t.get('highway')=='crossing' and t.get('crossing')!='unmarked' and area.contains(Point(p))]
for t,p in CR:
    P=Point(p); c=[(ways[i][0].distance(P),i) for i in wt.query(P.buffer(1.5)) if ways[i][0].distance(P)<1.5]
    if not c: continue
    wi=min(c)[1]; l,h,w=ways[wi]; s=l.project(P); d=tan(l,s); q=np.array([-d[1],d[0]]); m=np.array(l.interpolate(s).coords[0]); 
    if any(np.hypot(*(m-z[0]))<3.5 for z in zeb): continue
    if l.length<22 and h>8: continue
    # the real edges of the road on both sides
    e=[side(l,wi,m,d,q,-1)[0]-.05,side(l,wi,m,d,q,1)[0]-.05]
    if e[0]+e[1]<4: continue
    zeb.append((m,d,(e[0]+e[1])/2,q,e)); wdt=2.0 if e[0]+e[1]>12 else 1.6
    for k in np.arange(-e[0]+.45,e[1]-.35,1.0): x=m+q*k; lines.append(Polygon([x-d*wdt-q*.25,x+d*wdt-q*.25,x+d*wdt+q*.25,x-d*wdt+q*.25]))
Zp=[Point(z[0]) for z in zeb]; Zt=STRtree(Zp)
zbz=unary_union([Polygon([m-d*2.4-q*(e[0]+3.5),m+d*2.4-q*(e[0]+3.5),m+d*2.4+q*(e[1]+3.5),m-d*2.4+q*(e[1]+3.5)]) for m,d,h,q,e in zeb]); zin=unary_union([Polygon([m-d*2.6-q*e[0],m+d*2.6-q*e[0],m+d*2.6+q*e[1],m-d*2.6+q*e[1]]) for m,d,h,q,e in zeb])
def arrow(m,d,kind):
    q=np.array([-d[1],d[0]]); T=lambda L: Polygon([m+d*a+q*b for a,b in L]); r=[]
    if 'through' in kind or kind in('','none'): r.append(T([(-2.4,-.08),(.9,-.08),(.9,-.30),(2.4,0),(.9,.30),(.9,.08),(-2.4,.08)]))
    if 'left' in kind: r.append(T([(-2.4,-.08),(.45,-.08),(.45,.55),(.12,.55),(.55,1.25),(1.05,.55),(.65,.55),(.65,.08),(-2.4,.08)]))
    if 'right' in kind: r.append(T([(-2.4,.08),(.45,.08),(.45,-.55),(.12,-.55),(.55,-1.25),(1.05,-.55),(.65,-.55),(.65,-.08),(-2.4,-.08)]))
    return r
for wi,(l,h,t) in enumerate(ways):
    hl,hr,ol,or_=EX[wi]; W=hl+hr
    if W<2.6: continue
    one=t.get('oneway')=='yes' or 'link' in t.get('highway',''); n=num(t,'lanes'); n=n if n and 2.5<(W-.5)/n<5 else (max(1,round((W-.5)/3.4)) if one else max(2,2*round((W-.5)/6.8))); lw=(W-.5)/n; mid=n//2 if not one else -1
    big=[]
    for j in wt.query(l):
        if j==wi or not ways[j][0].intersects(l.buffer(1)): continue
        l2=ways[j][0]; x=l2.interpolate(l2.project(l.centroid)); a1=(l.coords[-1][0]-l.coords[0][0],l.coords[-1][1]-l.coords[0][1]); k=math.hypot(*a1) or 1; d2=tan(l2,l2.project(x))
        if abs((a1[0]*d2[0]+a1[1]*d2[1])/k)<.8 and (EX[j][0]+EX[j][1]>W+1 or l.length<26): big.append(l2.buffer(max(EX[j][0],EX[j][1])+1.5,cap_style='flat'))
    if l.length<26 and not one: continue
    cut=unary_union([jz,zin]+big); A=-hr+.25
    for i in range(1,n):
        x=A+i*lw
        for q in off(l,x):
            for g in flat(q.difference(cut)):
                if i==mid and n>=4: lines+=[b.buffer(.07,cap_style='flat') for s in(-.16,.16) for b in off(g,s)]
                elif i==mid: lines+=[b.buffer(.07,cap_style='flat') for b in dash(g,3,5)]
                else:
                    e=[k for k in(0,g.length) if any(J[j].distance(g.interpolate(k))<26 for j in Jt.query(g.interpolate(k).buffer(26)))]
                    a=min(20,g.length*.35) if 0 in e and g.length>30 else 0; b=min(20,g.length*.35) if g.length in e and g.length>30 else 0
                    if a: lines.append(substring(g,0,a).buffer(.06,cap_style='flat'))
                    if b: lines.append(substring(g,g.length-b,g.length).buffer(.06,cap_style='flat'))
                    lines+=[y.buffer(.06,cap_style='flat') for y in dash(substring(g,a,g.length-b),3,5 if W>9 else 4)]
    for x,oo in((hl,ol),(-hr,or_)):       # edges: a solid line at the kerb, a double one between directions
        if oo==0 and W<=6.5: continue
        y=x-.30*np.sign(x) if oo==0 else x-.10*np.sign(x)
        for q in off(l,y):
            for g in flat(q.difference(cut).difference(sz if oo==0 else Polygon())):
                if oo==2: lines+=[v.buffer(.06,cap_style='flat') for v in dash(g,3,5)]
                else: lines.append(g.buffer(.06,cap_style='flat'))
    tl=t.get('turn:lanes')
    if tl and one:
        K=tl.split('|')
        if len(K)==n:
            for s in(l.length-16,l.length-46,l.length-85):
                if s<12: continue
                d=tan(l,s); q=np.array([-d[1],d[0]]); m=np.array(l.interpolate(s).coords[0])
                if zin.distance(Point(m))<4 or jz.distance(Point(m))<4: continue
                for i,k in enumerate(K): x=hl-.25-(i+.5)*lw; tab+=arrow(m+q*x,d,k)
# stop lines
SG=[(t,p) for t,p in o['N'] if t.get('highway')=='traffic_signals' and area.buffer(20).contains(Point(p))]
def nearJ(p,r): 
    c=[J[j] for j in Jt.query(p.buffer(r)) if J[j].distance(p)<r]; return min(c,key=lambda q:q.distance(p)) if c else None
POLE=[]; PED=[]; done=[]; RO=road.buffer(.3); shapely.prepare(RO); shapely.prepare(bu)
def pole(m,d,h,g):      # m on the axis, d the way cars go
    q=np.array([d[1],-d[0]]); x=m+q*(h+.75)
    k=0
    while RO.contains(Point(x)) and k<30: x=x+q*.5; k+=1
    if bu.contains(Point(x)) or any(np.hypot(*(x-u))<4 for u in done): return
    done.append(x); POLE.append((float(x[0]),float(x[1]),math.atan2(-d[1],-d[0]),float(min(h+.75+k*.5,9)),g))
for t,p in SG:
    P=Point(p); c=[i for i in wt.query(P.buffer(1.2)) if ways[i][0].distance(P)<1.2]
    if not c: continue
    ends=[(i,ways[i][0].project(P)) for i in c]; isJ=nearJ(P,.6)
    for i,s in ends:
        l,h,w=ways[i]; one=w.get('oneway')=='yes' or 'link' in w['highway']; d=tan(l,s); dirs=[]
        if isJ is not None:
            r=next((r for a,r in jd if a.distance(P)<.6),6)+1.5
            for sg in(1,-1):          # cars that come to the junction along the line (sg 1) or against it
                if sg<0 and one: continue
                s2=s-sg*r
                if 1<s2<l.length-1: dirs.append((s2,sg))
        else:
            jn=nearJ(P,45); sg=1
            if not one and jn is not None: v=np.array(jn.coords[0])-np.array(p); sg=1 if v@d>0 else -1
            dirs=[(s,sg)]
        for s2,sg in dirs:
            m=np.array(l.interpolate(s2).coords[0]); d2=tan(l,s2)*sg; g=int(((math.degrees(math.atan2(d2[1],d2[0]))+22)%180)//90); hh=EX[i][1] if sg>0 else EX[i][0]; pole(m,d2,hh,g)
            q=np.array([d2[1],-d2[0]]); m2=m; z=[Zp[j] for j in Zt.query(Point(m).buffer(7))]; 
            if z: v=np.array(min(z,key=lambda a:a.distance(Point(m))).coords[0])-m; m2=m+d2*(v@d2)-d2*3.6
            el=EX[i][0] if sg>0 else EX[i][1]; a,b=(-el+.2,hh-.3) if one else (.15,hh-.3); lines.append(Polygon([m2-d2*.2+q*a,m2+d2*.2+q*a,m2+d2*.2+q*b,m2-d2*.2+q*b]))
for t,p in CR:
    if t.get('crossing')!='traffic_signals': continue
    z=min(zeb,key=lambda z:np.hypot(*(z[0]-np.array(p))),default=None)
    if z is None or np.hypot(*(z[0]-np.array(p)))>3: continue
    m,d,h,q,e=z; g=int(((math.degrees(math.atan2(d[1],d[0]))+22)%180)//90)
    for sg,L in((-1,e[0]),(1,e[1])):
        x=m+q*sg*(L+.7)+d*2.5
        if bu.contains(Point(x)) or any(np.hypot(*(x-u))<2.2 for u in done): continue
        if road.contains(Point(m+q*sg*(L+.9))): continue
        done.append(x); PED.append((float(x[0]),float(x[1]),math.atan2(-q[1]*sg,-q[0]*sg),0,1-g))
# yellow boxes seen at the two crossings of Botir Zokirov street
def named(n): return [LineString(p) for t,p in RW if n.lower() in t.get('name','').lower()]
bz=named('Botir Zokirov')+named('Olmazor')
for other in("Zargar","Uqchi"):
    A=unary_union([l.buffer(max(3,min(half(l),14)-.6),cap_style='flat') for l in named(other) if l.distance(Point(500,200))<420]); B=unary_union([l.buffer(max(3,min(half(l),16)-.4),cap_style='flat') for l in bz]); X=A.intersection(B).buffer(1.5).buffer(-1.5).intersection(road).difference(zin)
    for g in getattr(X,'geoms',[X]):
        if g.area<60 or g.geom_type!='Polygon': continue
        g=g.simplify(.6); b=g.bounds; H=[LineString([(x,b[1]-60),(x+120,b[1]+60)]) for x in np.arange(b[0]-140,b[2]+10,2.1)]+[LineString([(x,b[3]+60),(x+120,b[3]-60)]) for x in np.arange(b[0]-140,b[2]+10,2.1)]
        yellow.append(unary_union([h_.buffer(.09,cap_style='flat') for h_ in H]+[g.exterior.buffer(.14)]).intersection(g)); print('yellow box',other,round(g.area),[round(v) for v in g.bounds])
ye=unary_union(yellow) if yellow else Polygon(); lines=[g if g.is_valid else g.buffer(0) for g in lines+tab]; wl=shapely.union_all(np.array([g for g in lines if not g.is_empty]),grid_size=.001).intersection(road.buffer(-.1)).difference(ye.buffer(.05)); 
cutg=unary_union([Polygon(c) for c in json.load(open('/mnt/user-data/outputs/v12/metro/metro.json'))['CUT']])
hard=road.buffer(.17,quad_segs=4,join_style='mitre',mitre_limit=2); kerb=hard.difference(road).difference(park.buffer(.05)).difference(zbz).intersection(area).difference(cutg)
free=area.difference(unary_union([hard.difference(zbz.difference(road)),Z['wat'],bu])); add=zbz.intersection(free); lawn=Z['lawn'].difference(add).difference(cutg); pave=unary_union([Z['pave'],add]).difference(cutg); edge=Z['edge'].difference(add).difference(cutg)
Z2=dict(Z); Z2.update(line=wl,yellow=ye,kerb=kerb,pave=pave,lawn=lawn,edge=edge,road=road.difference(cutg),zeb=zeb); pickle.dump(Z2,open('zones12.pkl','wb')); json.dump(dict(POLE=POLE,PED=PED),open('/mnt/user-data/outputs/v12/metro/signals.json','w'))
print('zebras',len(zeb),'of',len(CR),'poles',len(POLE),'ped',len(PED),'arrows',len(tab))
