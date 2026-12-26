# small mesh builder: quads and triangles by material, in metres of the map (y north)
import numpy as np, math
from shapely.geometry import Polygon,MultiPolygon,LineString
from shapely import constrained_delaunay_triangles as cdt
class Mesh:
    def __init__(s): s.v=[]; s.f=[]; s.m=[]; s.mats=[]
    def mi(s,m):
        if m not in s.mats: s.mats.append(m)
        return s.mats.index(m)
    def face(s,P,m):
        i=len(s.v); s.v+= [tuple(map(float,p)) for p in P]; s.f.append(tuple(range(i,i+len(P)))); s.m.append(s.mi(m))
    def flat(s,g,z,m,up=True):
        for q in parts(g):
            if q.area<1e-3: continue
            for t in cdt(q).geoms:
                c=list(t.exterior.coords)[:3]; a=(c[1][0]-c[0][0])*(c[2][1]-c[0][1])-(c[1][1]-c[0][1])*(c[2][0]-c[0][0])
                if (a>0)!=up: c=c[::-1]
                s.face([(x,y,z) for x,y in c],m)
    def sides(s,g,z0,z1,m,inward=False,rings='all'):
        for q in parts(g):
            q=orient(q); R=[q.exterior,*q.interiors]
            if rings=='holes': R=R[1:]
            if rings=='outer': R=R[:1]
            for r in R:
                c=list(r.coords)
                for a,b in zip(c,c[1:]):
                    if math.dist(a,b)<1e-4: continue
                    P=[(*a,z0),(*b,z0),(*b,z1),(*a,z1)]; s.face(P[::-1] if inward else P,m)
    def prism(s,g,z0,z1,m,top=None,bot=None): s.sides(g,z0,z1,m); s.flat(g,z1,top or m); s.flat(g,z0,bot or m,False)
    def box(s,c,d,z0,z1,m,yaw=0.,top=None):
        x,y=c; w,h=d[0]/2,d[1]/2; q=math.cos(yaw),math.sin(yaw); s.prism(Polygon([(x+a*q[0]-b*q[1],y+a*q[1]+b*q[0]) for a,b in((-w,-h),(w,-h),(w,h),(-w,h))]),z0,z1,m,top)
    def wall(s,a,b,t,z0,z1,m): s.prism(LineString([a,b]).buffer(t/2,cap_style=2),z0,z1,m)
    def cyl(s,x,y,z0,z1,r,m,n=20,r1=None):
        r1=r if r1 is None else r1; A=[(x+r*math.cos(t),y+r*math.sin(t),z0) for t in np.linspace(0,2*math.pi,n,endpoint=False)]; B=[(x+r1*math.cos(t),y+r1*math.sin(t),z1) for t in np.linspace(0,2*math.pi,n,endpoint=False)]
        for i in range(n): j=(i+1)%n; s.face([A[i],A[j],B[j],B[i]],m)
        s.face(B,m); s.face(A[::-1],m)
    def dump(s): 
        n=max([len(f) for f in s.f] or [0]); F=np.full((len(s.f),max(n,1)),-1,np.int32)
        for i,f in enumerate(s.f): F[i,:len(f)]=f
        return dict(v=np.array(s.v,np.float32).reshape(-1,3),f=F,m=np.array(s.m,np.int16),mats=np.array(s.mats))
def parts(g):
    if g.is_empty: return []
    if g.geom_type=='Polygon': return [g]
    return [q for q in getattr(g,'geoms',[]) if q.geom_type=='Polygon']
def orient(q):
    from shapely.geometry.polygon import orient as o; return o(q,1.)
