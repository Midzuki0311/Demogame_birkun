# deep rivers and canals with banks, bridges over them with railings; brooks with grassy banks; ponds
import numpy as np, shapely, math
from shapely.geometry import *; from shapely.ops import unary_union
import sys; sys.path.insert(0,'/mnt/user-data/uploads/Birkun/Tools'); import geo
NAME={'Анхор':10,'Бозсу':10,'Салар':8,'Калькуаз':5.6,'Бурджар':6,'Каракамыш':5,'Карасу (правая)':6,'Карасу':6,'канал Джар':4.8,'Дамарык':4.2,'Кечкурук':4.2,'Актепе':4.2,'Актепа':4.2}
CLS=dict(A=(1.55,2.72,3.05,'F_Bank'),B=(1.0,1.82,2.05,'F_Bank'),S=(.42,.95,1.1,'F_Grass'),P=(.25,1.15,1.6,'F_Grass'))   # water level, bed, run of the slope, what the slope is made of
def kind(t):
    w=t.get('waterway'); n=t.get('name:ru') or t.get('name') or ''
    if w not in('river','canal','stream','ditch','drain') or t.get('tunnel') in('yes','culvert','flooded'): return None
    h=geo.num(t.get('width'),0)/2 or NAME.get(n) or {'river':10,'canal':4.0,'stream':1.9,'ditch':1.5,'drain':1.4}[w]
    if w in('ditch','drain','stream') and n not in('Анхор','Бозсу'): h=min(h,2.6)
    return ('A' if h>=7 else 'B' if h>=3.4 else 'S'),max(1.3,h)
def polys(g): return [q for q in getattr(g,'geoms',[g]) if q.geom_type=='Polygon' and q.area>.02]
def lines(g): return [q for q in getattr(g,'geoms',[g]) if q.geom_type=='LineString' and q.length>.15]
def prec(g): return shapely.set_precision(g,.005)
def bed(ext,clip,wl,zb,d):
    ext=ext.buffer(0)
    if ext.is_empty: return [],[]
    B=ext.boundary; shapely.prepare(B); inn=ext.buffer(-d,join_style=2,mitre_limit=2).simplify(.08); dd=d
    ring=prec(ext.difference(inn).intersection(clip)); low=prec(inn.intersection(clip)); S=[];L=[]
    for t in geo.tris(ring):
        c=np.array([p[:2] for p in t]); q=np.vstack([c,c.mean(0)]); r=shapely.distance(shapely.points(q),B); z=.02+(-zb-.02)*np.clip(r/dd,0,1)
        if z[3]<z[:3].min()-.05:
            for i in range(3): j=(i+1)%3; S+=[(*c[i],z[i]),(*c[j],z[j]),(*q[3],z[3])]
        else: S+=[(*c[i],z[i]) for i in range(3)]
    for t in geo.tris(low): L+=[(p[0],p[1],-zb) for p in t]
    return S,L
class Box_:
    def __init__(s): s.t=[]
    def quad(s,a,b,c,d): s.t+=[a,b,c,a,c,d]
    def bar(s,a,b,w,z0a,z1a,z0b=None,z1b=None):      # a beam from a to b, w wide
        z0b=z0a if z0b is None else z0b; z1b=z1a if z1b is None else z1b; a=np.asarray(a,float);b=np.asarray(b,float); d=b-a; L=np.hypot(*d)
        if L<1e-4: return
        n=np.array([-d[1],d[0]])/L*w/2; P=[a-n,b-n,b+n,a+n]; lo=[z0a,z0b,z0b,z0a]; hi=[z1a,z1b,z1b,z1a]; s.quad(*[(*P[i],hi[i]) for i in range(4)])
        for i in range(4): j=(i+1)%4; s.quad((*P[i],lo[i]),(*P[j],lo[j]),(*P[j],hi[j]),(*P[i],hi[i]))
        s.quad(*[(*P[i],lo[i]) for i in(3,2,1,0)])
def rail(ln,C,S,z=.06,h=1.08,low=False,zf=None):      # curb and railing along a line; zf(x,y) -> height when it is not flat
    ln=ln.simplify(.05); T=ln.length
    if T<.5: return
    n=max(1,round(T/2.)); P=np.array([ln.interpolate(T*i/n).coords[0][:2] for i in range(n+1)]); Z=np.full(n+1,z) if zf is None else np.array([zf(*p) for p in P])
    for i in range(n):
        a,b=P[i],P[i+1]
        if low: C.bar(a,b,.26,Z[i]-.5,Z[i]+.52,Z[i+1]-.5,Z[i+1]+.52); continue
        C.bar(a,b,.30,Z[i]-.5,Z[i]+.26,Z[i+1]-.5,Z[i+1]+.26)
        for q,w,k in((.42,.05,.04),(.66,.05,.04),(.90,.05,.04),(h,.09,.05)): S.bar(a,b,w,Z[i]+q,Z[i]+q+k,Z[i+1]+q,Z[i+1]+q+k)
    if not low:
        for i in range(n+1):
            j=min(n-1,i); d=P[j+1]-P[j]; d/=max(1e-6,np.hypot(*d)); C.bar(P[i]-d*.07,P[i]+d*.07,.16,Z[i]+.2,Z[i]+h)
def works(W,road,walk,ft,rl,b,G):
    # W: class -> polygon wider than the tile; the rest too
    add=lambda k,v: G.setdefault(k,[]).extend(v) if len(v) else None
    hard=unary_union([road,walk,ft,rl]); C=Box_();S=Box_(); eb=b.boundary.buffer(.05); under=[]
    for k,g in W.items():
        if g.is_empty: continue
        wl,zb,d,mt=CLS[k]; s,l=bed(g,b,wl,zb,d); add(mt,s); add('F_Bank',l); add('F_Water',[(p[0],p[1],-wl) for t in geo.tris(prec(g.intersection(b))) for p in t])
        X=hard.intersection(g).intersection(b) if k in'AB' else ft.intersection(g).intersection(b).difference(road)
        if X.is_empty: continue
        th=.62 if k=='A' else .5 if k=='B' else .22; add('BR_Conc',[(p[0],p[1],-th) for t in geo.tris(prec(X)) for p in t[::-1]]); gb=g.boundary.buffer(.03)
        for ln in lines(shapely.line_merge(X.boundary.difference(gb).difference(eb))): 
            c=np.array(ln.coords)[:,:2]
            for a,e in zip(c,c[1:]): C.quad((*a,-th),(*e,-th),(*e,.10),(*a,.10)); C.quad((*e,-th),(*a,-th),(*a,.10),(*e,.10))
    for k,g in W.items():
        if g.is_empty: continue
        if k in 'AB':
            o=hard.buffer(-.16,join_style=2); E=o.boundary.intersection(g.buffer(1.6)).intersection(b).difference(rl.buffer(.5) if not rl.is_empty else Polygon())
            for ln in lines(shapely.line_merge(E)): rail(ln,C,S)
        elif k=='S':
            m=unary_union([road,walk]); o=m.buffer(-.14,join_style=2)
            if o.is_empty: continue
            for ln in lines(shapely.line_merge(o.boundary.intersection(g.buffer(1.7)).intersection(b))):
                if ln.length>1: rail(ln,C,S,low=True)
            f=ft.difference(m).buffer(-.1,join_style=2)
            if not f.is_empty:
                for ln in lines(shapely.line_merge(f.boundary.intersection(g.buffer(.8)).intersection(b))):
                    if ln.length>1: rail(ln,C,S,h=.95)
    add('BR_Conc',C.t); add('BR_Rail',S.t)
