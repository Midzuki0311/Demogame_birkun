# street canals of Tashkent (ariq) between the road and the trees: channel, water, slabs at the gates; the ground of the far tiles is made again with them
import pickle,json,math,sys,time,collections,random,os,numpy as np,shapely
from multiprocessing import Pool
sys.path.insert(0,'/mnt/user-data/uploads/Birkun/Tools'); import geo
from shapely.geometry import *; from shapely.ops import unary_union,substring; from shapely.strtree import STRtree
W='/mnt/user-data/outputs/v13/'; O='/mnt/user-data/outputs/v14/city/'
import wtr15
def XS_(o): D=.36+.25*(o-.27); return [(-o-.19,-.06),(-o-.19,.14),(-o,.14),(-o+.08,-D),(o-.08,-D),(o,.14),(o+.19,.14),(o+.19,-.06)],D
WL=-.05; HOLE_=lambda o:o+.09
flat=lambda g:[q for q in getattr(g,'geoms',[g]) if q.geom_type=='LineString' and q.length>1]
class Mesh:
    def __init__(s): s.v=[];s.f=[];s.m=[];s.u=[]
    def q(s,a,b,c,d,m,uv=None):
        i=len(s.v); s.v+=[a,b,c,d]; s.f.append((i,i+1,i+2,i+3)); s.m.append(m); s.u+=uv or [(p[0],p[1]) for p in(a,b,c,d)]
    def box(s,c,d,L,B,z0,z1,m):
        n=(-d[1],d[0]); P=[(c[0]+d[0]*x*L/2+n[0]*y*B/2,c[1]+d[1]*x*L/2+n[1]*y*B/2) for x,y in((-1,-1),(1,-1),(1,1),(-1,1))]
        s.q(*[(*p,z1) for p in P],m); 
        for a,b in zip(P,P[1:]+P[:1]): w=math.dist(a,b); s.q((*a,z0),(*b,z0),(*b,z1),(*a,z1),m,[(0,z0),(w,z0),(w,z1),(0,z1)])
def simp(l):
    l=l.simplify(.06); return l
def channel(M,l,rnd,foot=None,o=.27):
    XS,DD=XS_(o); wh=o-.08*(.14-WL)/(.14+DD)+.004; SW=2*o+.46
    c=np.array(l.coords)[:,:2]; k=np.r_[True,np.linalg.norm(np.diff(c,axis=0),axis=1)>.05]; c=c[k]
    if len(c)<2: return
    d=np.diff(c,axis=0); L=np.linalg.norm(d,axis=1); d/=L[:,None]; n=np.stack([-d[:,1],d[:,0]],1); N=np.concatenate([n[:1],(n[:-1]+n[1:]),n[-1:]]); N/=np.linalg.norm(N,axis=1)[:,None]; co=np.concatenate([[1],np.clip((N[1:-1]*n[1:]).sum(1),.6,1),[1]]); N/=co[:,None]; s=np.concatenate([[0],np.cumsum(L)]); s0=rnd.random()*50
    for i in range(len(c)-1):
        A,B=c[i],c[i+1]; Na,Nb=N[i],N[i+1]; P=lambda C,Q,o,z:(float(C[0]+Q[0]*o),float(C[1]+Q[1]*o),z); acc=0
        for (o0,z0),(o1,z1) in zip(XS,XS[1:]):
            w=math.hypot(o1-o0,z1-z0); M.q(P(A,Na,o1,z1),P(A,Na,o0,z0),P(B,Nb,o0,z0),P(B,Nb,o1,z1),0,[(s[i],acc+w),(s[i],acc),(s[i+1],acc),(s[i+1],acc+w)]); acc+=w
        M.q(P(A,Na,-wh,WL),P(B,Nb,-wh,WL),P(B,Nb,wh,WL),P(A,Na,wh,WL),1,[(s0+s[i],0),(s0+s[i+1],0),(s0+s[i+1],2*wh),(s0+s[i],2*wh)])
    for C,Q,D,e in((c[0],N[0],d[0],1),(c[-1],N[-1],-d[-1],-1)):      # the water goes into a pipe
        a=[(float(C[0]+Q[0]*o),float(C[1]+Q[1]*o)) for o in(-o,o)]; a=a if e<0 else a[::-1]; M.q((*a[0],-DD-.03),(*a[1],-DD-.03),(*a[1],.14),(*a[0],.14),2); M.box((C[0]+D[0]*.05,C[1]+D[1]*.05),D,.34,SW+.06,.08,.20,0)
    T=s[-1]; at=[]
    if foot is not None:
        for g in getattr(foot.intersection(l),'geoms',[foot.intersection(l)]):
            if not g.is_empty: at.append((l.project(g.centroid),2.4))
    x=rnd.uniform(6,30)
    while x<T-3: at.append((x,rnd.choice((1.3,1.3,2.8,3.4)))); x+=rnd.uniform(16,48)
    last=-9
    for x,w in sorted(at):
        if x-last<4 or x>T-1.5 or x<1.5: continue
        last=x; p=np.array(l.interpolate(x).coords[0]); q=np.array(l.interpolate(min(T,x+.3)).coords[0])-np.array(l.interpolate(max(0,x-.3)).coords[0]); q/=max(1e-6,np.linalg.norm(q))
        if w<2: M.box(p,q,w,SW,.13,.22,0)
        else:
            for j in range(int(w/.62)): M.box(p+q*((j+.5)*.62-w/2),q,.6,SW+.06,.13,.225,0)
def pack(M): 
    F=np.array(M.f,np.int32); return dict(v=np.array(M.v,np.float32),f=F,m=np.array(M.m,np.int32),u=np.array(M.u,np.float32))
def lines_for(ways,bad,rnd,gap):
    # one after another, so that two canals never cross
    out=[]; used=[]; wide=bad.buffer(.30,quad_segs=1); shapely.prepare(wide)
    for l,w,h in ways:
        for sg in(1,-1):
            if h=='living_street' and rnd.random()<.45: continue
            o=.56 if w>=4 else .36
            try: g=l.offset_curve(sg*(w+gap(w)+(o-.27)),quad_segs=2)
            except Exception: continue
            for q in flat(g):
                b=[used[i] for i in range(len(used)) if used[i].intersects(q)] if len(used)<400 else [used[i] for i in STRtree(used).query(q) if used[i].intersects(q)]
                r=q.difference(unary_union([wide if o>.5 else bad]+b))
                for p in flat(r):
                    p=simp(p)
                    if p.length>9: out.append((p,o)); used.append(p.buffer(1.05+o,cap_style='flat',quad_segs=2))
    return out
KEEP_FAR=3200; MAINR={'primary','secondary','tertiary'}
def load():
    D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb')); J=json.load(open(W+'metro/metro.json')); P=json.load(open(W+'places/places.json'))
    CUT=[Polygon(c).buffer(.02,join_style=2) for c in J['CUT']+P['CUT']+P['CUTB']]; return D,CUT
def prep():
    global S,ST,FT,RT,CT,WT,GT,BT,foot,rail,can,wat,grass,BL,CUT,CUTT,seg
    D,CUT=load(); R=7600; ok=lambda p:any(abs(a[0])<R and abs(a[1])<R for a in p); seg=[];foot=[];rail=[];can=[]
    for t,l in D['R']:
        if len(l)<2 or not ok(l): continue
        L=LineString(l); h=t.get('highway')
        if h in geo.W_ and t.get('tunnel')!='yes':
            w=geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[h]; seg.append((L,min(26,max(3,w))/2,h))
        elif h in('footway','pedestrian','path','steps','cycleway') and t.get('area')!='yes': foot.append((L,1.3))
        elif t.get('railway')=='rail': rail.append((L,1.7))
        elif t.get('waterway') and wtr15.kind(t): can.append((L,)+wtr15.kind(t)[::-1])
    wat=[];grass=[];BL=[]
    for t,r,h in D['A']:
        if not ok(r): continue
        try: p=Polygon(r,h).buffer(0)
        except Exception: continue
        if t.get('natural')=='water' or t.get('waterway')=='riverbank': wat.append(p)
        elif t.get('leisure') in('park','garden','pitch','stadium') or t.get('landuse') in('grass','forest','cemetery','recreation_ground','meadow','orchard','farmland','village_green') or t.get('natural') in('wood','scrub'): grass.append(p)
    for t,r,h in D['B']:
        if ok(r):
            try: p=Polygon(r,h).buffer(0); BL.append(p) if p.area>9 else None
            except Exception: pass
    tr=lambda L:STRtree([a[0] if isinstance(a,tuple) else a for a in L]) if L else None
    ST,FT,RT,CT,WT,GT,BT,CUTT=map(tr,(seg,foot,rail,can,wat,grass,BL,CUT))
def tile(k):
    cx,cy=k; t0=time.time(); rnd=random.Random(cx*1000+cy); b=box(cx*1000,cy*1000,cx*1000+1000,cy*1000+1000); bb=b.buffer(40); hole=box(-1500,-1200,1500,1200)
    un=lambda T,L,e=0.: unary_union([L[i][0].intersection(bb).buffer(L[i][1]+e,quad_segs=3,cap_style='round') for i in T.query(bb)]) if T is not None else Polygon()
    road=un(ST,seg); walk=unary_union([seg[i][0].intersection(bb).buffer(seg[i][1]+2.4,quad_segs=3) for i in ST.query(bb) if seg[i][1]>=4]); gr=unary_union([grass[i].intersection(bb) for i in GT.query(bb)]); rl=un(RT,rail); bu=unary_union([BL[i] for i in BT.query(bb)]) if len(BT.query(bb)) else Polygon(); cut=unary_union([CUT[i] for i in CUTT.query(bb)]) if len(CUTT.query(bb)) else Polygon(); ft=un(FT,foot)
    big=b.buffer(75); cl=lambda c:unary_union([can[i][0].intersection(big).buffer(can[i][1],quad_segs=3) for i in CT.query(big) if can[i][2]==c]); nb=bu.buffer(.8,quad_segs=1)
    WA=cl('A').difference(nb); WB=cl('B').difference(WA.buffer(.01)).difference(nb); WS=cl('S').difference(unary_union([WA,WB])).difference(road.buffer(.3)).difference(rl).difference(nb); WP=unary_union([wat[i].intersection(big) for i in WT.query(big)]).difference(unary_union([WA,WB,WS])).difference(road.buffer(.3)).buffer(-.05).buffer(.05)
    W=dict(A=WA,B=WB,S=WS,P=WP); water=unary_union([w for w in W.values()]).intersection(bb); deep=unary_union([WS,WP]).intersection(bb).difference(ft)
    bad=unary_union([road.buffer(.30,quad_segs=2),bu.buffer(.75,quad_segs=1),cut.buffer(2.2,join_style=2),rl.buffer(2.5,quad_segs=1),water.buffer(1.2,quad_segs=1)]); shapely.prepare(bad)
    near=math.hypot(max(abs(cx*1000+500)-500,0),max(abs(cy*1000+500)-500,0))<KEEP_FAR
    ways=[(q,seg[i][1],seg[i][2]) for i in ST.query(b) for q in flat(seg[i][0].intersection(b)) if (seg[i][2] in MAINR or near and seg[i][2] in('residential','living_street','unclassified')) and q.length>25]; ways.sort(key=lambda w:-w[1])
    AL=lines_for(ways,bad,rnd,lambda w:.80 if w>=4 else .72); AL=[(q,o) for l,o in AL for q in flat(l.intersection(b.difference(hole).buffer(-.9))) if q.length>8]
    aq=unary_union([l.buffer(HOLE_(o),cap_style='flat',join_style=2) for l,o in AL]) if AL else Polygon()
    hard=unary_union([road,walk]); no=unary_union([aq,cut,hole]); G={}
    for n,g,z in [('Asphalt',road,.06),('Pave',unary_union([walk,ft]).difference(unary_union([road,deep])),.10),('Grass',gr.difference(unary_union([hard,water,bu])),.03),('Rail',rl.difference(road),.12),('Ground',b.difference(unary_union([hard,water,gr])),.0)]:
        V=[(*a,z) for q in geo.tris(shapely.set_precision(g.intersection(b).difference(no),.005)) for a in q]
        if V: G['F_'+n]=V
    # white lines of the main roads
    Ln=[]
    for i in ST.query(b):
        l,w,h=seg[i]
        if h in('motorway','trunk','primary','secondary','tertiary'):
            for g in flat(l.intersection(b).difference(hole)):
                s=0
                while s<g.length-4 and g.length>=8:
                    a,d=np.array(g.interpolate(s).coords[0]),np.array(g.interpolate(s+3).coords[0]); v=(d-a)/max(.1,np.linalg.norm(d-a)); nn=np.array([-v[1],v[0]])*.08; p=[(*(a-nn),.075),(*(d-nn),.075),(*(d+nn),.075),(*(a+nn),.075)]; Ln+=[p[0],p[1],p[2],p[0],p[2],p[3]]; s+=9
    if Ln: G['F_Line']=np.array(Ln,np.float32)
    wtr15.works({k_:g_.difference(unary_union([cut,hole])) for k_,g_ in W.items()},road,walk,ft,rl,b.difference(hole),G); G={q:np.array(v,np.float32) for q,v in G.items()}
    M=Mesh(); fu=unary_union([foot[i][0].intersection(bb) for i in FT.query(bb)]) if len(FT.query(bb)) else None
    for l,o in AL: channel(M,l,rnd,fu,o)
    return k,G,pack(M) if M.f else None,[(np.array(l.coords)[:,:2],o) for l,o in AL],round(time.time()-t0,1)
if __name__=='__main__':
    t0=time.time(); prep(); print('prep',round(time.time()-t0),len(seg),len(BL),flush=True); T=[(x,y) for x in range(-6,6) for y in range(-6,6) if not(-1500<=x*1000 and x*1000+1000<=1500 and -1200<=y*1000 and y*1000+1000<=1200)]
    if len(sys.argv)>1: T=[tuple(map(int,a.split(','))) for a in sys.argv[1:]]
    R={}; tot=0
    with Pool(4) as p:
        for k,G,M,L,t in p.imap_unordered(tile,T): R[k]=(G,M,L); tot+=sum(len(c[0]) and float(np.linalg.norm(np.diff(c[0],axis=0),axis=1).sum()) for c in L); print(k,t,'s ground',sum(len(v)//3 for v in G.values()),'canal',len(M['f']) if M else 0,flush=True)
    pickle.dump(R,open(O+'far15.pkl','wb')); print('km',round(tot/1000),'tiles',len(R),round(time.time()-t0))
