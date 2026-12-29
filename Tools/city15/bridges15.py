# overpasses of Tashkent: decks, ramps, columns, railings, lamps, foot bridges with stairs. OpenStreetMap (ODbL)
import pickle,sys,math,heapq,collections,numpy as np,shapely,json
sys.path.insert(0,'/mnt/user-data/uploads/Birkun/Tools'); import geo,wtr15
from shapely.geometry import *; from shapely.ops import unary_union; from shapely.strtree import STRtree
O='/mnt/user-data/outputs/v14/city/'; R=5950
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb'))
key=lambda p:(round(p[0],2),round(p[1],2)); FOOT=('footway','pedestrian','path','steps','cycleway')
W=[]
for t,l in D['R']:
    if len(l)<2 or not all(abs(a[0])<R and abs(a[1])<R for a in l): continue
    h=t.get('highway'); k='road' if h in geo.W_ else 'rail' if t.get('railway')=='rail' else 'foot' if h in FOOT and t.get('area')!='yes' else None
    if not k or t.get('tunnel') in('yes','building_passage'): continue
    lay=int(float(t.get('layer') or 0) if str(t.get('layer') or 0).lstrip('-').isdigit() else 0); br=t.get('bridge','no')!='no'
    if lay<0: continue
    if br and lay==0: lay=1
    if not br: lay=0
    w=(geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[h])/2 if k=='road' else 1.35 if k=='foot' else 1.7
    W.append(dict(k=k,t=t,g=LineString(l),l=[tuple(p) for p in l],w=min(13,max(1.35,w)),lay=lay,h=h))
T=STRtree([w['g'] for w in W]); roadbr=[w['g'] for w in W if w['k']=='road' and w['lay']>0]; TB=STRtree(roadbr)
# where something passes under
C=[]; drop=set()
for i,w in enumerate(W):
    if w['lay']<1 or w['k']=='rail': continue
    if w['k']=='foot':
        m=w['g'].interpolate(.5,normalized=True); a=w['g']; near=[roadbr[j] for j in TB.query(m.buffer(17))]
        if any(m.distance(b)<17 and abs(np.dot(*[ (lambda q:(q[1]-q[0])/max(1e-6,np.hypot(*(q[1]-q[0]))))(np.array([z.interpolate(max(0,z.project(m)-2)).coords[0],z.interpolate(z.project(m)+2).coords[0]])) for z in(a,b)]))>.93 for b in near): drop.add(i); continue
    for j in T.query(w['g'],predicate='crosses'):
        u=W[j]
        if u['lay']>=w['lay'] or u['k']=='foot': continue
        x=w['g'].intersection(u['g'])
        for p in getattr(x,'geoms',[x]):
            if p.geom_type=='Point': C.append((w['lay'],i,w['g'].project(p),j,(p.x,p.y),7.0 if u['k']=='rail' else 5.9))
print('ways',len(W),'crossings',len(C),'bridges with them',len({c[1] for c in C}))
for i in drop: W[i]['skip']=1
# graph with a step of 4 m
N={}; P=[]; E=collections.defaultdict(list); WN=[]
def node(p,k=None):
    k=k or key(p)
    if k not in N: N[k]=len(P); P.append(p)
    return N[k]
near=unary_union([Point(c[4]).buffer(330,quad_segs=4) for c in C]); shapely.prepare(near)
G_=lambda w:(.045 if w['h'] in('motorway','trunk','primary','secondary') else .062 if str(w['h']).endswith('_link') else .075 if w['h']=='tertiary' else .11) if w['k']=='road' else .5
for i,w in enumerate(W):
    w['n']=None
    if w['k']=='rail' or w.get('skip') or not near.intersects(w['g']): continue
    ns=[]; s=[]; acc=0; l=w['l']
    for a,(p,q) in enumerate(zip(l,l[1:])):
        L=math.dist(p,q); n=max(1,math.ceil(L/(4. if w['k']=='road' else 1.2)))
        for e in range(n): ns.append(node(p) if e==0 else node((p[0]+(q[0]-p[0])*e/n,p[1]+(q[1]-p[1])*e/n),(i,a,e))); s.append(acc+L*e/n)
        acc+=L
    ns.append(node(l[-1])); s.append(acc); w['n']=ns; w['s']=np.array(s); g=G_(w)
    for a,b,d in zip(ns,ns[1:],np.diff(s)): E[a].append((b,d*g,w['k'])); E[b].append((a,d*g,w['k']))
P=np.array(P); H=np.zeros(len(P)); HM=16.
def hat(i,s): w=W[i]; return float(np.interp(s,w['s'],H[w['n']])) if w['n'] is not None else 0.
src=[]
for lay in sorted({c[0] for c in C}):
    for _,i,s,j,p,h in [c for c in C if c[0]==lay]:
        w=W[i]; 
        if w['n'] is None: continue
        base=hat(j,W[j]['g'].project(Point(p))) if W[j]['lay']>0 else 0.
        for a in np.flatnonzero(np.abs(w['s']-s)<=W[j]['w']+5 if w['k']=='road' else np.abs(w['s']-s)<=W[j]['w']+1.2): src.append((w['n'][a],base+h))
    dist={}; q=[(HM-h,a) for a,h in src]; heapq.heapify(q); kind={}
    while q:
        d,a=heapq.heappop(q)
        if a in dist or d>=HM: continue
        dist[a]=d
        for b,c,k in E[a]:
            if b not in dist: heapq.heappush(q,(d+c,b))
    H[:]=0
    for a,d in dist.items(): H[a]=HM-d
    fix={a for a,_ in src}
    for _ in range(12):
        H2=H.copy()
        for a in dist:
            if E[a] and all(k=='road' for *_,k in E[a]): H2[a]=.5*H[a]+.5*np.mean([H[b] for b,*_ in E[a]])
        H=np.maximum(H2,0)
print('raised nodes',int((H>.05).sum()),'max',H.max())
low=[(round(hat(i,s)-(hat(j,W[j]['g'].project(Point(p)))),1),W[j]['k'],[round(v) for v in p],W[i]['t'].get('name:ru')) for _,i,s,j,p,h in C if W[i]['n'] is not None and hat(i,s)-hat(j,W[j]['g'].project(Point(p)))<4.7]; print('low',len(low),low[:12])
# strips
class Acc(wtr15.Box_): pass
OUT=collections.defaultdict(lambda:collections.defaultdict(Acc)); ST=[]
def cell(p): return int(p[0]//500),int(p[1]//500)
for i,w in enumerate(W):
    if w['n'] is None: continue
    h=H[w['n']]
    if h.max()<.12: continue
    p=P[w['n']]; k=np.r_[True,np.linalg.norm(np.diff(p,axis=0),axis=1)>.05]; p,h,s=p[k],h[k],w['s'][k]
    if len(p)<2: continue
    d=np.diff(p,axis=0); L=np.linalg.norm(d,axis=1); d/=L[:,None]; n=np.stack([-d[:,1],d[:,0]],1); M=np.concatenate([n[:1],n[:-1]+n[1:],n[-1:]]); M/=np.linalg.norm(M,axis=1)[:,None]; co=np.concatenate([[1],np.clip((M[1:-1]*n[1:]).sum(1),.72,1),[1]]); M/=co[:,None]
    wd=w['w']+(.9 if w['k']=='road' and w['w']>=4 else .15); on=h>.03; on[:-1]|=h[1:]>.03; on[1:]|=h[:-1]>.03
    A,B=p+M*wd,p-M*wd; ST.append(dict(i=i,k=w['k'],p=p,h=h,s=s,A=A,B=B,M=M,d=d,wd=wd,on=on,w=w))
polyg=[]; pi=[]
for a,q in enumerate(ST):
    for e in range(len(q['p'])-1):
        if q['on'][e] and q['on'][e+1]: polyg.append(Polygon([q['A'][e],q['A'][e+1],q['B'][e+1],q['B'][e]])); pi.append((a,(q['h'][e]+q['h'][e+1])/2))
TP=STRtree(polyg); flat=[w['g'].buffer(w['w']+(1.2 if w['k']=='road' else 1.6),cap_style='flat',quad_segs=2) for w in W if w['k']!='foot' and near.intersects(w['g']) and (w['n'] is None or H[w['n']].max()<.3)]; TF=STRtree(flat)
def inside(pt,a,h):
    q=Point(pt)
    return any(pi[j][0]!=a and abs(pi[j][1]-h)<1.3 for j in TP.query(q,predicate='intersects'))
km=0; piers=0; stairs=0; lamps=0
for a,q in enumerate(ST):
    A,B,h,p,s,d,M=q['A'],q['B'],q['h'],q['p'],q['s'],q['d'],q['M']; road=q['k']=='road'; eps=.022+(a%7)*.002; nextp=0; lastl=-99; side=1; prev=None
    for e in range(len(p)-1):
        if not(q['on'][e] and q['on'][e+1]): prev=None; continue
        O_=OUT[cell(p[e])]; z0,z1=.06+eps+h[e],.06+eps+h[e+1]; ln=s[e+1]-s[e]; hm=(h[e]+h[e+1])/2; km+=ln; a0,a1,b0,b1=A[e],A[e+1],B[e],B[e+1]
        steep=not road and abs(h[e+1]-h[e])/max(ln,.01)>.2; over=len(TF.query(Polygon([a0,a1,b1,b0]),predicate='intersects'))>0
        solid=road and hm<3.1 and not(over and hm>2.0); th=1.05 if road and q['wd']>4 else .55
        if steep:
            stairs+=1; m=max(1,round(ln/.31))
            for j in range(m):
                u,v=j/m,(j+1)/m; f=lambda X,Y,t:X+(Y-X)*t; zt=.08+max(h[e]+(h[e+1]-h[e])*u,h[e]+(h[e+1]-h[e])*v); O_['BR_Conc'].bar((f(a0,a1,u)+f(b0,b1,u))/2,(f(a0,a1,v)+f(b0,b1,v))/2,2*q['wd'],max(0,zt-.42),zt)
        else:
            O_['BR_Asph' if road else 'BR_Pave'].quad((*b0,z0),(*b1,z1),(*a1,z1),(*a0,z0))
            if solid:
                O_['BR_Wall'].quad((*a1,-.1),(*a0,-.1),(*a0,z0),(*a1,z1)); O_['BR_Wall'].quad((*b0,-.1),(*b1,-.1),(*b1,z1),(*b0,z0))
            else:
                O_['BR_Conc'].quad((*a1,z1-th),(*a0,z0-th),(*a0,z0),(*a1,z1)); O_['BR_Conc'].quad((*b0,z0-th),(*b1,z1-th),(*b1,z1),(*b0,z0)); O_['BR_Conc'].quad((*a0,z0-th),(*a1,z1-th),(*b1,z1-th),(*b0,z0-th))
            if prev is not None and prev!=solid: O_['BR_Wall'].quad((*a0,-.1),(*b0,-.1),(*b0,z0),(*a0,z0)); O_['BR_Wall'].quad((*b0,-.1),(*a0,-.1),(*a0,z0),(*b0,z0))
            prev=solid
        if hm>.38:
            for E0,E1,sg in((a0,a1,1),(b0,b1,-1)):
                mid=(E0+E1)/2+(M[e]*sg*.5)
                if inside(mid,a,hm): continue
                i0,i1=E0-M[e]*sg*.17,E1-M[e+1]*sg*.17; C_,S_=O_['BR_Conc'],O_['BR_Rail']; low_=road
                if road: C_.bar(i0,i1,.34,z0-.02,z0+.34,z1-.02,z1+.34)
                for zq,ww,kk in(((.55,.06,.05),(.80,.06,.05),(1.05,.11,.06)) if road else ((.25,.04,.04),(.5,.04,.04),(.75,.04,.04),(1.05,.08,.05))): S_.bar(i0,i1,ww,z0+zq,z0+zq+kk,z1+zq,z1+zq+kk)
                m=max(1,round(ln/2.))
                for j in range(m): c=i0+(i1-i0)*j/m; zc=z0+(z1-z0)*j/m; S_.bar(c-d[e]*.05,c+d[e]*.05,.09,zc,zc+1.08)
        if road and w is not None:
            LN=O_['BR_Line']; wz=q['w']['w']
            if hm>.05 and wz>=3:
                for sg in(1,-1): c0,c1=p[e]+M[e]*sg*(wz-.35),p[e+1]+M[e+1]*sg*(wz-.35); t0,t1=M[e]*.07,M[e+1]*.07; LN.quad((*(c0-t0),z0+.012),(*(c1-t1),z1+.012),(*(c1+t1),z1+.012),(*(c0+t0),z0+.012))
                nl=max(1,round(2*wz/3.5))
                if int(s[e]//4)%3==0:
                    for j in range(1,nl): o=-wz+2*wz*j/nl; c0,c1=p[e]+M[e]*o,p[e+1]+M[e+1]*o; t0,t1=M[e]*.06,M[e+1]*.06; LN.quad((*(c0-t0),z0+.012),(*(c1-t1),z1+.012),(*(c1+t1),z1+.012),(*(c0+t0),z0+.012))
        if s[e]>=nextp and hm>3.0:
            z=min(z0,z1)-th; hw=q['wd']; spots=[p[e]] if hw<4.5 else [p[e]+M[e]*hw*.52,p[e]-M[e]*hw*.52]
            if not any(len(TF.query(Point(c).buffer(.9),predicate='intersects')) for c in spots) and not any(pi[j][0]!=a and pi[j][1]<hm-2 for c in spots for j in TP.query(Point(c),predicate='intersects')):
                r=.62 if hw>=4 else .42 if road else .22; K=O_['BR_Conc']; piers+=1; nextp=s[e]+(24 if road else 11)
                for c in spots:
                    v=[(c[0]+r*math.cos(t*math.pi/5),c[1]+r*math.sin(t*math.pi/5)) for t in range(11)]
                    for x,y in zip(v,v[1:]): K.quad((*x,-.1),(*y,-.1),(*y,z-.7),(*x,z-.7))
                K.bar(p[e]-M[e]*hw*.86,p[e]+M[e]*hw*.86,1.5 if road else .5,z-.85 if road else z-.3,z+.02)
        if road and q['wd']>4 and hm>.6 and s[e]-lastl>=30:
            sg=side; side=-side; c=p[e]+M[e]*sg*(q['wd']-.2)
            if not inside(c+M[e]*sg*.6,a,hm):
                lastl=s[e]; lamps+=1; S_=O_['BR_Steel']; S_.bar(c-d[e]*.08,c+d[e]*.08,.16,z0,z0+8.2); S_.bar(c,c-M[e]*sg*2.4,.10,z0+8.0,z0+8.15,z0+8.35,z0+8.5); x=c-M[e]*sg*2.3; S_.bar(x-M[e]*.45,x+M[e]*.45,.26,z0+8.3,z0+8.46); O_['BR_Lamp'].bar(x-M[e]*.4,x+M[e]*.4,.2,z0+8.26,z0+8.3)
print('strips',len(ST),'km',round(km/1000,1),'columns',piers,'stairs',stairs,'lamps',lamps,'cells',len(OUT))
r={}
for k,m in OUT.items():
    for a,b in m.items():
        if b.t: r['SM_BR_%d_%d|%s'%(k[0]+20,k[1]+20,a)]=np.array(b.t,np.float32)
np.savez_compressed(O+'bridges15.npz',**r); print('tris',sum(len(v)//3 for v in r.values()))
pickle.dump([dict(k=q['k'],p=q['p'],h=q['h'],wd=q['wd'],on=q['on']) for q in ST],open(O+'strips15.pkl','wb'))
