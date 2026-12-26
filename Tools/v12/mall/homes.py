# more houses one can walk into: corridors, stairs, furnished flats
import sys,json,math,random,pickle,collections,struct
import numpy as np
src=open('/mnt/user-data/outputs/city/inter.py').read(); src=src[:src.index("random.seed(4); mall(793)")]; exec(src)
from shapely.geometry import *; stores=json.load(open('stores_list.json')); SP=unary_union([Polygon(r[0]).buffer(.5) for r in stores]); OLD=pickle.load(open('/mnt/user-data/outputs/city/inter.pkl','rb'))['D']; route=LineString(json.load(open(P+'route.json'))['path']+[]); C=[]; CUTS=unary_union([Polygon(c) for c in json.load(open('../metro/metro.json'))['CUT']])
used={tuple(np.round(Polygon(r[0]).centroid.coords[0],0)) for r in stores}
for i,b in enumerate(B):
    if b['k']!='Apart' or i in OLD or not b['w']: continue
    try: g,H=poly(i)
    except Exception: continue
    m=g.minimum_rotated_rectangle; c=list(m.exterior.coords); L,D_=sorted((math.dist(c[0],c[1]),math.dist(c[1],c[2])),reverse=True)
    cx,cy=g.centroid.coords[0]; hh=max(w[5] for w in b['w'])
    if hh>9 and ((-470<cx<270 and 438<cy<720) or (-430<cx<-196 and 60<cy<520)): continue        # drawn as boulevard houses
    if g.area/m.area<.975 or not 26<L<90 or not 10.5<D_<17.5 or not 8.5<H<32 or g.intersects(SP) or g.distance(Point(0,0))>950 or any(w[4]>1 for w in b['w']): continue
    if any(g.buffer(1).contains(Point(q)) for q in used): continue
    C.append((round(g.distance(route)),i,round(L),round(D_),round(H),(round(cx),round(cy))))
C.sort(); print(len(C),C[:24])
pick=[]
for c in C:
    if len(pick)>=9: break
    if all(math.dist(c[5],q[5])>70 for q in pick): pick.append(c)
print('homes',pick)
# every house gets its own name, so that a mesh is not spread over the whole city
fs=src[src.index("def flats(i):"):src.index("def bazaar(i):")]
for n,c in enumerate(pick):
    exec(fs.replace("z,0 if s<0 else math.pi)","z,math.pi if s<0 else 0)").replace("r.put('HM_TV',x,far+s*.45,z,math.pi if s<0 else 0)","r.put('HM_TV',x,far+s*.45,z,0 if s<0 else math.pi)").replace("r.put('HM_Bed',x,far+s*1.7,z,math.pi if s<0 else 0)","r.put('HM_Bed',x,far+s*1.7,z,0 if s<0 else math.pi)").replace("R('Uy',","R('Uy%d',"%n).replace("rnd=random.Random(3)","rnd=random.Random(%d)"%(50+n)).replace("ed=[r.w(su,0)]","ed=[min((r.w(su,0),),key=lambda q:0)]")); flats(c[1])
DO={k:v for k,v in DOORS.items()}
# facades with glass one can look through
FH,MW=2.9,3.2; I=collections.defaultdict(list); COLO=[]; PORT=[]; REMP=[]
def putk(m,x,y,z,th,sx=1,sy=1,sz=1,t=0,s=0): I['Open_'+m].append((x*100,-y*100,z*100,-math.degrees(th),sx,sy,sz,t,s))
for c in pick:
    bi=c[1]; b=B[bi]; rnd=random.Random(bi*7+3); W=[w for w in b['w'] if math.hypot(w[2]-w[0],w[3]-w[1])>.05]; tint=rnd.random(); REMP.append(list(poly(bi)[0].buffer(1.5).exterior.coords)); hits=collections.defaultdict(set)
    for p in DO[bi]['at']:
        best=None
        for wi,w in enumerate(W):
            L=math.hypot(w[2]-w[0],w[3]-w[1]); n=max(1,round(L/MW))
            if L<MW*.8: continue
            for k in range(n):
                e=(k+.5)/n; d=math.hypot(w[0]+(w[2]-w[0])*e-p[0],w[1]+(w[3]-w[1])*e-p[1])
                if best is None or d<best[0]: best=(d,wi,k)
        hits[best[1]].add(best[2])
    ends={(round(w[0],1),round(w[1],1)):w for w in W}
    for wi,w in enumerate(W):
        x0,y0,x1,y1,z0,z1=w; z0=max(0,z0); L=math.hypot(x1-x0,y1-y0); H=z1-z0; dx,dy=(x1-x0)/L,(y1-y0)/L; th=math.atan2(dy,dx); nf=max(1,round(H/FH)); sz=H/(nf*FH); n=max(1,round(L/MW)); g=[]
        for k in sorted(hits[wi]): m_=(k+.5)*L/n; dw=min(DO[bi]['w'],L/n-.1); g.append((m_-dw/2,m_+dw/2)); PORT.append((bi,'Apart',x0,y0,th,k*L/n,(k+1)*L/n,m_-dw/2,m_+dw/2,DO[bi]['h'],FH*sz))
        COLO.append((x0,y0,th,L,z0,z1,g,DO[bi]['h']))
        if L<1.7:
            for f in range(nf): putk('Blank',(x0+x1)/2,(y0+y1)/2,z0+f*FH*sz,th,L,1,sz*FH/3,tint,rnd.random())
        else:
            sx=L/(n*MW); cols=[]
            for k in range(n):
                q=rnd.random(); cols.append('Blank' if n<=3 and q<.45 else 'Apart_A' if n<=3 else 'Apart_Panjara' if k%6==3 and nf>1 else ('Apart_A' if q<.42 else 'Apart_AC' if q<.56 else 'Bal'))
            for f in range(nf):
                for k in range(n):
                    if f==0 and k in hits[wi]: continue
                    m=cols[k]; e=(k+.5)/n; x,y=x0+dx*L*e,y0+dy*L*e; z=z0+f*FH*sz
                    if f==0: m='Blank' if m=='Blank' else 'Apart_G'
                    elif m=='Bal': m='Apart_BalconyG' if rnd.random()<.6 else 'Apart_Balcony'
                    putk(m,x,y,z,th,MW*sx if m=='Blank' else sx,1,sz*FH/3 if m=='Blank' else sz,tint,rnd.random())
        n=max(1,round(L/3))
        for k in range(n): e=(k+.5)/n; putk('Cornice',x0+dx*L*e,y0+dy*L*e,z1,th,L/n/3*1.002,1,1,tint,rnd.random())
        nx=ends.get((round(x1,1),round(y1,1)))
        if nx:
            L2=math.hypot(nx[2]-nx[0],nx[3]-nx[1]); 
            if dx*(nx[3]-nx[1])/L2-dy*(nx[2]-nx[0])/L2>.42:
                for f in range(nf): putk('Corner',x1,y1,z0+f*FH*sz,th,1,1,sz*FH/3,tint,rnd.random())
# portals of the doors
import importlib
M2=collections.defaultdict(lambda:[[],[]])
def pb(m,o,u0,u1,a,b,z0,z1):
    x0,y0,th=o; c,s=math.cos(th),math.sin(th); V,F=M2['Uy_P',m]; i=len(V); V+=[(x0+u*c-v*s,y0+u*s+v*c,z) for z in(z0,z1) for u,v in((u0,a),(u1,a),(u1,b),(u0,b))]
    for f in((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)): F+=[(i+f[0],i+f[1],i+f[2]),(i+f[0],i+f[2],i+f[3])]
for bi,k,x0,y0,th,m0,m1,d0,d1,h,fh in PORT:
    o=(x0,y0,th); [pb('IN_WallH',o,*q) for q in((m0,d0,-.02,.24,0,fh),(d1,m1,-.02,.24,0,fh),(d0,d1,-.02,.24,h,fh))]; [pb('IN_Steel',o,u-.05,u+.05,-.10,.30,0,h+.06) for u in(d0,d1)]; pb('IN_Steel',o,d0-.05,d1+.05,-.10,.30,h,h+.10); pb('IN_LED',o,d0,d1,-.09,-.05,h+.10,h+.14); pb('IN_Dark',o,d0-.7,d1+.7,-1.3,-.02,h+.35,h+.47); pb('IN_Stone',o,d0-.4,d1+.4,-1.1,.24,-.05,.045)
MESH.update(M2); ids={c[1] for c in pick}
json.dump(dict(I=dict(INST),K=dict(I),L=[l[1:] for l in LIGHT],REM=REMP),open('homes.json','w')); pickle.dump({n+'|'+m:([tuple(map(float,q)) for q in v],f) for (n,m),(v,f) in MESH.items()},open('homes_m.pkl','wb')); pickle.dump(dict(ids=sorted(ids),colo=COLO),open('homes_c.pkl','wb'))
print({k:len(v) for k,v in INST.items()},'lights',len(LIGHT),'facade',sum(map(len,I.values())),'faces',sum(len(f) for v,f in MESH.values()))
