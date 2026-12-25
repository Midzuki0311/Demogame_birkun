# People for "Bir kun": MakeHuman CC0 base mesh + own hair, clothes, shoes and vertex paint. Runs in Blender 5.3
import bpy,bmesh,numpy as np,json,gzip,os,math
from mathutils import Vector
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
D=None; B=None
def load(d):
    global D,B; D=d; V=[];T=[];F=[];FT=[];FG=[];g=None
    for l in open(d+'/3dobjs/base.obj'):
        if l.startswith('v '): V.append([float(x) for x in l.split()[1:4]])
        elif l.startswith('vt '): T.append([float(x) for x in l.split()[1:3]])
        elif l.startswith('g '): g=l[2:].strip()
        elif l.startswith('f '):
            p=[q.split('/') for q in l.split()[1:]]; F.append([int(q[0])-1 for q in p]); FT.append([int(q[1])-1 for q in p]); FG.append(g)
    r=json.load(open(d+'/rigs/standard/rig.game_engine.json')); w=json.load(open(d+'/rigs/standard/weights.game_engine.json'))['weights']; vg=json.load(open(d+'/mesh_metadata/basemesh_vertex_groups.json'))
    W={k:np.zeros(len(V)) for k in w}
    for k,a in w.items():
        for i,x in a: W[k][i]=x
    B=dict(V=np.array(V),T=T,F=F,FT=FT,FG=np.array(FG),rig=r,W=W,vg=vg)
def tgt(p,cache={}):
    if p not in cache:
        with gzip.open('%s/targets/%s.target.gz'%(D,p),'rt') as f: a=[l.split() for l in f if l.strip() and l[0]!='#']
        cache[p]=(np.array([int(q[0]) for q in a],int),np.array([[float(x) for x in q[1:4]] for q in a]).reshape(-1,3))
    return cache[p]
def shape(race={'caucasian':.72,'asian':.28},age=0.,muscle=.5,weight=.5,height=.5,ideal=.4,det={}):
    V=B['V'].copy()
    def ad(p,w):
        if abs(w)>1e-4: i,d=tgt(p); V[i]+=d*w
    tri=lambda x,n:{n[0]:max(0,1-2*x),n[1]:1-abs(2*x-1),n[2]:max(0,2*x-1)}
    A={'young':1-age,'old':age}; M=tri(muscle,('minmuscle','averagemuscle','maxmuscle')); Wt=tri(weight,('minweight','averageweight','maxweight'))
    for a,x in A.items():
        for r,y in race.items(): ad('macrodetails/%s-male-%s'%(r,a),x*y)
        for m,y in M.items():
            for w,z in Wt.items():
                q=x*y*z; 
                if q<=0: continue
                ad('macrodetails/universal-male-%s-%s-%s'%(a,m,w),q); h=(height-.5)*2
                ad('macrodetails/height/male-%s-%s-%s-%s'%(a,m,w,'maxheight' if h>0 else 'minheight'),q*abs(h))
                if ideal: ad('macrodetails/proportions/male-%s-%s-%s-idealproportions'%(a,m,w),q*ideal)
    for k,w in det.items():
        if '*' in k: ad(k.replace('*','l'),w); ad(k.replace('*','r'),w)
        elif '@' in k: ad(k.replace('@','left'),w); ad(k.replace('@','right'),w)
        else: ad(k,w)
    V=np.stack([V[:,0],-V[:,2],V[:,1]],1)*.1; g=[i for f,G in zip(B['F'],B['FG']) if G=='body' for i in f]; V[:,2]-=V[g,2].min(); return V
def joints(V):
    J={}
    for b,q in B['rig'].items():
        c=q['head'].get('cube_name'); r=B['vg'].get(c)
        if r: i=np.concatenate([np.arange(a,z+1) for a,z in r]); J[b]=V[i].mean(0)
    return J
def nrm(V,F):
    N=np.zeros_like(V)
    for f in F: n=np.cross(V[f[1]]-V[f[0]],V[f[2]]-V[f[0]]); N[f]+=n
    return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def noise(P,s,seed=0):
    from mathutils import noise as n; return np.array([n.noise(Vector(p*s)+Vector((seed*7.3,seed*3.1,seed))) for p in P])
class Part:  # verts, faces, face uvs, material, weights, colour
    def __init__(s,name,V,F,UV,mat,W,C=None): s.name,s.V,s.F,s.UV,s.mat,s.W=name,np.asarray(V,float),F,UV,mat,W; s.C=np.zeros((len(V),4)) if C is None else C
def cut(V,mask,mat,name,uvfix=None):
    fs=[k for k in range(len(B['F'])) if mask(k)]; used=sorted({i for k in fs for i in B['F'][k]}); m={u:j for j,u in enumerate(used)}
    F=[[m[i] for i in B['F'][k]] for k in fs]; UV=[[B['T'][t] for t in B['FT'][k]] for k in fs]
    return Part(name,V[used],F,UV,mat,{b:w[used] for b,w in B['W'].items() if w[used].max()>0}),used
def smooth(V,F,n,lam=.5,keep=None):
    E=set()
    for f in F:
        for a,b in zip(f,f[1:]+f[:1]): E.add((min(a,b),max(a,b)))
    E=np.array(list(E)); c=np.bincount(E.ravel(),minlength=len(V))[:,None]
    for _ in range(n):
        S=np.zeros_like(V); np.add.at(S,E[:,0],V[E[:,1]]); np.add.at(S,E[:,1],V[E[:,0]]); A=V+lam*(S/np.maximum(c,1)-V); V=A if keep is None else np.where(keep[:,None],V,A)
    return V
def subdiv(P):
    n=len(P.V); em={}; V=list(P.V); C=list(P.C); W={k:list(w) for k,w in P.W.items()}; F=[];U=[]
    def add(ix):
        V.append(np.mean([V[i] for i in ix],0)); C.append(np.mean([C[i] for i in ix],0))
        for w in W.values(): w.append(sum(w[i] for i in ix)/len(ix))
        return len(V)-1
    for f,u in zip(P.F,P.UV):
        c=add(f); uc=np.mean(u,0); L=len(f); m=[]
        for i in range(L):
            k=(min(f[i],f[(i+1)%L]),max(f[i],f[(i+1)%L]))
            if k not in em: em[k]=add(k)
            m.append(em[k])
        for i in range(L): F.append([f[i],m[i],c,m[i-1]]); um=lambda j:(np.array(u[j])+np.array(u[(j+1)%L]))/2; U.append([u[i],um(i),uc,um(i-1)])
    P.V=np.array(V);P.C=np.array(C);P.W={k:np.array(w) for k,w in W.items()};P.F=F;P.UV=U; return P
def region(b,t=.5):
    w=sum(B['W'][k] for k in b); return lambda f: B['FG'][f]=='body' and np.mean(w[B['F'][f]])>t
SPN=['spine_01','spine_02','spine_03']; ARM=lambda n:[n+'_l',n+'_r']
FNG=[f+'_0%d_%s'%(i,s) for f in('thumb','index','middle','ring','pinky') for i in(1,2,3) for s in'lr']
def edge(P):  # distance in edges from the open border
    c={}
    for f in P.F:
        for a,b in zip(f,f[1:]+f[:1]): k=(min(a,b),max(a,b)); c[k]=c.get(k,0)+1
    bd={i for k,n in c.items() if n==1 for i in k}; return bd
def hem(P,th=.007):  # turn the open border inwards so cloth looks thick
    c={}; own={}
    for f,u in zip(P.F,P.UV):
        for j,(a,b) in enumerate(zip(f,f[1:]+f[:1])): k=(min(a,b),max(a,b)); c[k]=c.get(k,0)+1; own[k]=(a,b,u[j],u[(j+1)%len(u)])
    N=nrm(P.V,P.F); new={}; V=list(P.V);C=list(P.C);W={k:list(w) for k,w in P.W.items()}
    def cp(i):
        if i not in new:
            new[i]=len(V); V.append(P.V[i]-N[i]*th); C.append(P.C[i]); [w.append(w[i]) for w in W.values()]
        return new[i]
    for k,n in c.items():
        if n==1: a,b,ua,ub=own[k]; P.F.append([b,a,cp(a),cp(b)]); P.UV.append([ub,ua,ua,ub])
    P.V=np.array(V);P.C=np.array(C);P.W={k:np.array(w) for k,w in W.items()}; return P
def folds(P,J,amp,seed):
    # cloth folds gather at elbows, armpits, waist and knees
    N=nrm(P.V,P.F); a=np.zeros(len(P.V)); 
    for b,r,dirn in(('lowerarm',.13,(0,0,1)),('upperarm',.14,(1,0,1)),('calf',.15,(0,0,1)),('thigh',.16,(1,0,1)),('foot',.16,(0,0,1)),('hand',.09,(1,0,1))):
        for s,sg in(('_l',1),('_r',-1)):
            d=np.linalg.norm(P.V-J[b+s],axis=1); w=np.exp(-(d/r)**2); u=np.array(dirn,float); u[0]*=sg; u/=np.linalg.norm(u); ph=P.V@u; wob=noise(P.V,9,seed+3)*.02; a+=w*np.sin((ph+wob)*2*math.pi/.034)*.8
    d=np.abs(P.V[:,2]-J['spine_01'][2]); a+=np.exp(-(d/.10)**2)*np.sin((P.V[:,2]+noise(P.V,7,seed)*.03+P.V[:,0]*.25)*2*math.pi/.045)*.5
    a+=noise(P.V*np.array([1,1,.35]),14,seed+9)*.9; P.V=P.V+N*(a*amp)[:,None]; P.C[:,0]=np.clip(.5+a*.35,0,1); return P
def garment(V,J,kind,name,mat,off,seed=0,sleeve='long',loose=1.,low=0.,opening=None,amp=.0042,neck=0.):
    zc=lambda k:np.mean(V[B['F'][k]],0)
    if kind=='top':
        bones=SPN+ARM('clavicle')+ARM('upperarm')+(ARM('lowerarm') if sleeve=='long' else []); w=sum(B['W'][k] for k in bones+['pelvis']+ARM('thigh'))+(B['W']['neck_01'] if neck else 0); bot=J['pelvis'][2]-.055-low
        def m(k):
            if B['FG'][k]!='body': return False
            c=zc(k)
            if sleeve=='short':
                for s in '_l','_r':
                    a,b=J['upperarm'+s],J['lowerarm'+s]; t=np.dot(c-a,b-a)/np.dot(b-a,b-a)
                    if t>.62 and abs(c[0])>abs(a[0]): return False
            if opening and opening(c): return False
            if neck and c[2]>J['neck_01'][2]+neck+.30*(c[1]-J['neck_01'][1]): return False
            return np.mean(w[B['F'][k]])>.5 and c[2]>bot
    else:
        w=sum(B['W'][k] for k in ['pelvis','spine_01']+ARM('thigh')+ARM('calf')+(ARM('foot'))); top=J['pelvis'][2]+.075; ank=J['foot_l'][2]-.02
        m=lambda k: B['FG'][k]=='body' and np.mean(w[B['F'][k]])>.5 and ank<zc(k)[2]<top
    P,u=cut(V,m,mat,name); base=P.V.copy(); bd=edge(P); keep=np.array([i in bd for i in range(len(P.V))]); N=nrm(P.V,P.F)
    if kind=='top':
        c0=J['neck_01']; rim=[i for i in bd if np.linalg.norm(P.V[i]-c0)<.2 and P.V[i][2]>J['spine_03'][2]]
        for i in rim: a=math.atan2(P.V[i][1]-c0[1],P.V[i][0]); f_=(1-math.sin(a))/2; t=(c0[2]+.018-.058*f_) if not neck else c0[2]+neck+.30*(P.V[i][1]-c0[1]); P.V[i][2]+= (t-P.V[i][2])*.85
    P.V=smooth(P.V,P.F,16 if kind=='top' else 5,.5); o=np.full(len(P.V),off)
    if kind=='top':
        h=np.clip((J['spine_03'][2]-P.V[:,2])/.35,0,1); tr=np.abs(P.V[:,0])<abs(J['upperarm_l'][0])*1.05; o+=h*tr*.016*loose
        for s in '_l','_r': d=np.linalg.norm(P.V-J['lowerarm'+s],axis=1); o+=np.exp(-(d/.13)**2)*.006*loose
    else:
        for s in '_l','_r': d=np.abs(P.V[:,2]-J['foot'+s][2]); o+=np.exp(-(d/.22)**2)*.013*loose; 
        o+=np.exp(-(np.abs(P.V[:,2]-J['pelvis'][2])/.12)**2)*.002
    P.V=P.V+N*o[:,None]; P.V=smooth(P.V,P.F,2,.5)
    if kind=='top':   # cloth hangs straight down from the chest instead of hugging it
        zc=J['spine_03'][2]+.03; xb=np.linspace(-.24,.24,17); fr=P.V[:,1]<J['spine_03'][1]; ch=(np.abs(P.V[:,2]-zc)<.09)&fr; prof=[]
        for x in xb: q=ch&(np.abs(P.V[:,0]-x)<.03); prof.append(P.V[q,1].min() if q.any() else np.nan)
        prof=np.array(prof); ok=~np.isnan(prof)
        if ok.sum()>3:
            prof=np.interp(xb,xb[ok],prof[ok]); y=np.interp(P.V[:,0],xb,prof); k=.62*np.clip((zc-P.V[:,2])/.09,0,1)*np.clip((.21-np.abs(P.V[:,0]))/.06,0,1)*fr; d=np.minimum(0,y+.004-P.V[:,1]); P.V[:,1]+=d*k; P.V=smooth(P.V,P.F,4,.5)
    # never let the skin poke through
    BF=[B['F'][k] for k in range(len(B['F'])) if B['FG'][k]=='body']; bv=BVHTree.FromPolygons([Vector(p) for p in smooth(V,BF,8,.5)],BF)
    def push(mn):
        for i,p in enumerate(P.V):
            c,n,_,d=bv.find_nearest(Vector(p)); s=(Vector(p)-c).dot(n)
            if s<mn: P.V[i]=np.array(c+n*mn)
    push(off*.55); P=subdiv(P); P=folds(P,J,amp*loose,seed); push(.0025); return hem(P),u
def ribbon(bv,pts,widths,mat,name,W,lift=.004,thick=.0035,seg=5):
    # cloth strip laid on a surface seen from the front; pts are (x,z), widths across
    V=[];F=[];U=[]; n=len(pts)
    P=[]
    for (x,z) in pts:
        h=bv.ray_cast(Vector((x,-1.5,z)),Vector((0,1,0))); P.append(np.array(h[0]) if h[0] else np.array([x,P[-1][1] if P else -.1,z]))
    for k,(x,z) in enumerate(pts):
        a=np.array(pts[max(0,k-1)]);b=np.array(pts[min(n-1,k+1)]); t=b-a; t=t/max(1e-9,np.linalg.norm(t)); nx=np.array([-t[1],t[0]])
        for j in range(seg):
            q=np.array([x,z])+nx*widths[k]*(j/(seg-1)-.5); h=bv.ray_cast(Vector((q[0],-1.5,q[1])),Vector((0,1,0))); y=h[0][1] if h[0] else P[k][1]; bul=math.sin(math.pi*j/(seg-1)); V.append((q[0],y-lift-thick*bul,q[1]))
    for k in range(n-1):
        for j in range(seg-1): i=k*seg+j; F.append([i,i+1,i+seg+1,i+seg]); U.append([(j/seg,k/n)]*4)
    V=np.array(V); f=F[0]; nn=np.cross(V[f[1]]-V[f[0]],V[f[2]]-V[f[0]])
    if nn[1]>0: F=[q[::-1] for q in F]
    C=np.zeros((len(V),4)); C[:,0]=.5; return Part(name,V,F,U,mat,W(V),C)
def near_w(src):
    kd=KDTree(len(src.V)); [kd.insert(Vector(p),i) for i,p in enumerate(src.V)]; kd.balance()
    def W(V):
        ix=[kd.find(Vector(p))[1] for p in V]; return {b:w[ix] for b,w in src.W.items() if w[ix].max()>0}
    return W
def ring(c,rx,ry,z,h,mat,name,W,th=.0035,gap=0.,tilt=.02,n=40,flare=.004):
    # collar or cuff band around an axis; gap opens it at the front (radians)
    V=[];F=[];U=[]
    for i in range(n+1):
        a=-math.pi/2+gap/2+(2*math.pi-gap)*i/n; c_,s_=math.cos(a),math.sin(a); zz=z+tilt*s_
        for k,(r,dz) in enumerate(((0,0),(th,0),(th+flare,h),(flare,h))): V.append((c[0]+c_*(rx+r),c[1]+s_*(ry+r),zz+dz))
    for i in range(n):
        for k in range(4): a=i*4+k;b=i*4+(k+1)%4; F.append([a,a+4,b+4,b]); U.append([(i/9,k/4)]*4)
    V=np.array(V); C=np.zeros((len(V),4)); C[:,0]=.5; return Part(name,V,F,U,mat,W(V),C)
def suit(V,J,cfg,seed):
    zb=J['spine_01'][2]+.055; zn=J['neck_01'][2]+.03; cy=J['spine_03'][1]
    def op(c):   # V opening down to the button, slightly open skirt below it
        if c[1]>cy: return False
        if c[2]>zb: return abs(c[0])<.012+.062*min(1,(c[2]-zb)/(zn-zb-.02))
        return c[2]<zb-.12 and abs(c[0])<.012+.34*(zb-.12-c[2])
    sh,u1=garment(V,J,'top','Shirt','MP_Shirt',.006,seed+1,'long',.5,low=.0,neck=.012); jk,u2=garment(V,J,'top','Jacket','MP_Top',cfg.get('off',.016),seed,'long',cfg.get('loose',.8),low=.10,opening=op,amp=.0026,neck=.004)
    out=[sh,jk]; bs=BVHTree.FromPolygons([Vector(p) for p in sh.V],sh.F); bj=BVHTree.FromPolygons([Vector(p) for p in np.concatenate([jk.V,sh.V])],jk.F+[[i+len(jk.V) for i in f] for f in sh.F]); ws=near_w(sh); wj=near_w(jk)
    for sg in(1,-1):   # lapels: notch, wide at the chest, thin at the button
        n=16; zt=zn-.012; L=[(sg*(.024+.060*(k/(n-1))**.9),zb+(zt-zb)*k/(n-1)) for k in range(n)]; w=[.016+.056*math.sin(math.pi*min(1,(k/(n-1))*1.12)*.62)*(1 if k<n-4 else .72) for k in range(n)]
        out.append(ribbon(bj,L,w,'MP_Top','Lapel',wj,lift=.006,thick=.004))
        out.append(ribbon(bj,[(sg*(.052+.010*k),J['spine_01'][2]-.035+.0015*k) for k in range(8)],[.034]*8,'MP_Top','Flap',wj,lift=.003,thick=.002))
    out.append(ribbon(bj,[(.078+.007*k,J['spine_03'][2]+.075+.0015*k) for k in range(8)],[.016]*8,'MP_Tie' if cfg.get('tie') else 'MP_Top','Pocket',wj,lift=.003,thick=.002))
    nk=J['neck_01']; ne=[i for i in range(13380) if abs(V[i][2]-(nk[2]+.030))<.014 and abs(V[i][0])<.1]; q=V[ne]; rx=np.ptp(q[:,0])/2+.004; ry=np.ptp(q[:,1])/2+.004; cc=np.array([0,(q[:,1].min()+q[:,1].max())/2])
    out.append(ring(cc,rx+.020,ry+.018,nk[2]-.014,.050,'MP_Shirt','Collar',ws,gap=.20 if cfg.get('tie') else .62,tilt=.034,flare=-.017))
    if cfg.get('tie'):
        zt=nk[2]-.012; n=20; z1=zb-.07; out.append(ribbon(bs,[(0,zt-.030-(zt-.030-z1)*k/(n-1)) for k in range(n)],[.026+.040*min(1,k/(n-1)*1.25) if k<n-2 else (.045 if k==n-2 else .004) for k in range(n)],'MP_Tie','Tie',ws,lift=.004,thick=.003))
        out.append(ribbon(bs,[(0,zt+.010-.050*k/4) for k in range(5)],[.034,.040,.038,.032,.026],'MP_Tie','Knot',ws,lift=.008,thick=.011))
    for z in(zb-.004,zb-.105):
        h=bj.ray_cast(Vector((.012,-1.5,z)),Vector((0,1,0)))
        if h[0]:
            p=np.array(h[0]); m=12; VV=[p+np.array([.0085*math.cos(2*math.pi*i/m),-.004-d,.0085*math.sin(2*math.pi*i/m)]) for d in(0,.003) for i in range(m)]; FF=[[i,(i+1)%m,m+(i+1)%m,m+i] for i in range(m)]+[[m+i for i in range(m)]]; C=np.zeros((len(VV),4)); C[:,0]=.3; out.append(Part('Button',VV,FF,[[(0,0)]*len(f) for f in FF],'MP_Shoe',wj(np.array(VV)),C))
    for s in('_l','_r'):   # white cuff showing under the sleeve
        a,b=J['lowerarm'+s],J['hand'+s]; d=(b-a)/np.linalg.norm(b-a); c=b-d*.012; e1=np.cross(d,[0,1,0]); e1/=np.linalg.norm(e1); e2=np.cross(d,e1); m=24; VV=[];FF=[]
        for t in(-.045,.004):
            for i in range(m): VV.append(c+d*t+(e1*math.cos(2*math.pi*i/m)*.033+e2*math.sin(2*math.pi*i/m)*.026))
        for i in range(m): FF.append([i,(i+1)%m,m+(i+1)%m,m+i])
        C=np.zeros((2*m,4)); C[:,0]=.5; out.append(Part('Cuff',VV,FF,[[(0,0)]*4]*m,'MP_Shirt',{'lowerarm'+s:np.full(2*m,1.)},C))
    return out,set(u1)|set(u2)
def loft(P,rings,m,uvs=1.):
    pass
def shoe(V,J,s,mat_u,mat_s):
    i=np.where((B['W']['foot'+s]+B['W']['ball'+s]>.5)&(np.arange(len(V))<13380))[0]; Q=V[i]; a=J['foot'+s]; Q=Q[Q[:,2]<a[2]+.03]; y0,y1=Q[:,1].min()-.012,Q[:,1].max()+.010; n=30; m=28; R=[]; out=[]
    for part in('u','s'):
        VV=[];FF=[];UU=[]; prev=None; rr=[]
        for k in range(n+1):
            t=k/n; y=y0+(y1-y0)*t; q=Q[np.abs(Q[:,1]-np.clip(y,Q[:,1].min()+.02,Q[:,1].max()-.02))<.018]; cx=(q[:,0].min()+q[:,0].max())/2; hw=(q[:,0].max()-q[:,0].min())/2+.007; top=min(q[:,2].max()+.008,a[2]+.035)
            e=min(1,math.sqrt(max(0,1-(1-min(t,1-t)/.13)**2)) if min(t,1-t)<.13 else 1); hw*=max(.12,e)
            if t<.45: top=max(.048+.02*e,min(top,.052+max(0,t-.12)*.17))
            rr.append((y,cx,hw,top*(.72+.28*e) if t<.13 else top,t))
        hs=np.array([r[1:4] for r in rr]); 
        for _ in range(2): hs[1:-1]=(hs[:-2]+2*hs[1:-1]+hs[2:])/4
        for (y,_,_,_,t),(cx,hw,top) in zip(rr,hs):
            zb=.012+.010*max(0,(.12-t)/.12)
            for j in range(m):
                th=2*math.pi*j/m; c,sn=math.cos(th),math.sin(th)
                if part=='u': p=.62; x=cx+hw*np.sign(c)*abs(c)**p; z=zb+(top-zb)*(.5+.5*np.sign(sn)*abs(sn)**(.75))
                else: p=.35; x=cx+(hw+.005)*np.sign(c)*abs(c)**p; hh=.030+.008*(t>.6); z=zb-.012+hh*(.5+.5*np.sign(sn)*abs(sn)**.3)
                VV.append((x,y,z))
        for k in range(n):
            for j in range(m): FF.append([k*m+j,k*m+(j+1)%m,(k+1)*m+(j+1)%m,(k+1)*m+j][::-1]); UU.append([(j/m*3,k/n*3)]*4 if 0 else [((j+1)/m*3,k/n*3),(j/m*3,k/n*3),(j/m*3,(k+1)/n*3),((j+1)/m*3,(k+1)/n*3)][::-1])
        FF.append(list(range(m))); FF.append([n*m+j for j in range(m-1,-1,-1)]); UU+=[[(0,0)]*m]*2
        VV=np.array(VV); b=np.clip((J['ball'+s][1]-VV[:,1])/.03+.5,0,1); C=np.zeros((len(VV),4)); C[:,0]=.5
        out.append(Part('Shoe'+part+s,VV,FF,UU,mat_u if part=='u' else mat_s,{'foot'+s:1-b,'ball'+s:b},C))
    # laces
    L=[];LF=[];u=out[0]
    bv=BVHTree.FromPolygons([Vector(p) for p in u.V],u.F); cx=a[0]
    for k in range(6):
        y=y0+(y1-y0)*(.30+k*.045); pts=[]
        for q in range(9):
            x=cx+(q/8-.5)*.044+(J['ball'+s][0]-cx)*(1-(k+4)/10); h=bv.ray_cast(Vector((x,y+(q%2)*0+(k%2*2-1)*(q/8-.5)*.010,1)),Vector((0,0,-1)))
            if h[0]: pts.append(np.array(h[0])+np.array([0,0,.0018]))
        for p,q in zip(pts,pts[1:]): i=len(L); d=np.array([0,.0035,0]); L+=[p-d,p+d,q+d,q-d]; LF.append([i,i+3,i+2,i+1])
    if L: C=np.zeros((len(L),4)); C[:,0]=.5; out.append(Part('Lace'+s,L,LF,[[(0,0)]*4]*len(LF),mat_s,{'foot'+s:np.ones(len(L))},C))
    return out
def blades(roots,dirs,norms,length,width,segs,mat,name,rng,curl=.35,grav=.5,fol=None,lay=.02):
    V=[];F=[];U=[];C=[]
    for p,d,n,L in zip(roots,dirs,norms,length):
        sd=np.cross(d,n); sd/=max(1e-9,np.linalg.norm(sd)); a=rng.uniform(-.5,.5); sd=sd*math.cos(a)+n*math.sin(a); q=p.copy(); v=d.copy(); i=len(V); r=rng.random()
        for k in range(segs+1):
            w=width*(1-.8*(k/segs)**2)*(.7+.6*r); V+=[q-sd*w,q+sd*w]; C+=[(k/segs,r,0,0)]*2
            q=q+v*L/segs; v=v+np.array([0,0,-grav/segs])+rng.normal(0,curl/segs,3)*.5
            if fol:
                c,nn,_,_=fol.find_nearest(Vector(q)); s=(Vector(q)-c).dot(nn); nn=np.array(nn); hmax=.0025+lay*(.35+.65*r)*((k+1)/segs)**.6
                if s<.0018: q=np.array(c)+nn*.0018
                if s>hmax: q=np.array(c)+nn*hmax
                v=v-nn*max(0,v.dot(nn))*(.75 if s>hmax*.7 else 0)
            v/=np.linalg.norm(v)
        for k in range(segs): F.append([i+2*k,i+2*k+1,i+2*k+3,i+2*k+2]); U.append([(r,k/segs),(r,k/segs),(r,(k+1)/segs),(r,(k+1)/segs)])
    return Part(name,V,F,U,mat,{'head':np.ones(len(V))},np.array(C,float))
def sample(V,N,F,w,n,rng):
    T=[];A=[]
    for f in F:
        for a,b,c in((f[0],f[1],f[2]),(f[0],f[2],f[3])) if len(f)==4 else ((f[0],f[1],f[2]),):
            q=np.linalg.norm(np.cross(V[b]-V[a],V[c]-V[a]))*(w[a]+w[b]+w[c]); 
            if q>0: T.append((a,b,c)); A.append(q)
    T=np.array(T);A=np.array(A); i=rng.choice(len(T),n,p=A/A.sum()); r=rng.random((n,2)); m=r.sum(1)>1; r[m]=1-r[m]; a,b,c=T[i].T; u,v=r[:,:1],r[:,1:]
    return V[a]*(1-u-v)+V[b]*u+V[c]*v,N[a]*(1-u-v)+N[b]*u+N[c]*v
def face_marks(V,J):
    e=[V[np.concatenate([np.arange(a,z+1) for a,z in B['vg']['helper-%s-eye'%s]])] for s in'lr']; L,R=e[0].mean(0),e[1].mean(0); r=np.ptp(e[0][:,2])/2
    mo=V[np.concatenate([np.arange(a,z+1) for a,z in B['vg']['helper-upper-teeth']])]; m=mo.mean(0); i=np.arange(13380); top=V[i,2].max(); return dict(L=L,R=R,r=r,mouth=np.array([0,mo[:,1].min(),mo[:,2].min()]),top=top,eyez=(L[2]+R[2])/2)
def hair(V,J,M,style,rng):
    F=[f for f,g in zip(B['F'],B['FG']) if g=='body']; N=nrm(V,F); n=13380; P=V[:n]; hd=B['W']['head'][:n]>.6; ez=M['eyez']; H=M['top']-ez; ear=J['head'][1]
    c=np.array([0,(P[hd&(P[:,2]>ez),1].min()+P[hd&(P[:,2]>ez),1].max())/2,ez]); q=P-c; dep=np.ptp(P[hd&(P[:,2]>ez),1])/2; f=-q[:,1]/dep   # 1 front, -1 back
    line=np.interp(f,[-1.05,-.6,-.12,.1,.32,.55,.80,1.05],[-.62,-.55,-.28,.02,.16,.50,.62,.70])*H+style.get('line',0)*H
    ax=np.abs(q[:,0]); fr=np.clip((f-.5)/.3,0,1); line+=fr*np.clip((ax-.035)/.04,0,1)*(-.10)*H; ins=P[:,2]-ez-line; w=np.where(hd,np.clip(ins/(.05*H)+.5,0,1),0)
    earm=(np.abs(f)<.32)&(q[:,2]<.18*H)&(ax>np.quantile(ax[hd&(P[:,2]>ez)],.97)); w[earm]=0; er=np.unique(np.concatenate([tgt('ears/%s-ear-wing-incr'%k)[0][np.linalg.norm(tgt('ears/%s-ear-wing-incr'%k)[1],axis=1)>.02] for k in'lr'])); w[er[er<n]]=0
    if style.get('patch'): w*=(noise(P,28,style.get('seed',1))>style['patch']-.25)
    bv=BVHTree.FromPolygons([Vector(p) for p in V],F); r,rn=sample(V,N,F,np.concatenate([w,np.zeros(len(V)-n)]),style['n'],rng); rn/=np.linalg.norm(rn,axis=1,keepdims=True)
    hz=np.clip((r[:,2]-ez)/H,-.6,1); ff=-(r-c)[:,1]/dep; tp=np.clip((hz-.45)/.3,0,1); L=(style['side']*(1-tp)+style['top']*tp)*rng.uniform(.75,1.15,len(r)); L*=1-.35*np.clip((ff-.8)/.2,0,1)
    side=np.tanh((r[:,0]-style.get('part',.03))/.03); comb=np.stack([side*style.get('sw',.35)*tp+np.sign(r[:,0])*.02,(-style.get('fwd',.6))*tp+.30*(1-tp),-1.0*(1-tp)],1)
    comb-=rn*(comb*rn).sum(1,keepdims=True); comb/=np.maximum(np.linalg.norm(comb,axis=1,keepdims=True),1e-6); cl=noise(r,55,3)[:,None]*np.array([[.5,.2,.1]]); lift=style.get('lift',.3)*(.35+.65*tp)+style.get('quiff',0)*np.clip((ff-.35)/.5,0,1)*tp
    d=comb+cl*tp[:,None]+rn*lift[:,None]+rng.normal(0,style.get('mess',.12),(len(r),3)); d/=np.linalg.norm(d,axis=1,keepdims=True)
    return blades(r-rn*.002,d,rn,L,style.get('w',.0011),style.get('segs',3),'MP_Hair','Hair',rng,style.get('curl',.3),style.get('grav',.55),bv if style.get('lay',1) else None,style.get('lay',.02)),np.concatenate([w,np.zeros(len(V)-n)])
def brows(V,M,rng,n=420,th=1.,L=.0072):
    F=[f for f,g in zip(B['F'],B['FG']) if g=='body']; N=nrm(V,F); bv=BVHTree.FromPolygons([Vector(p) for p in V],F); R=[];Dn=[];Nn=[];Ln=[]
    for s,e in((1,M['L']),(-1,M['R'])):
        for t in rng.random(n):
            x=e[0]+s*(-.021+.050*t); z=e[2]+M['r']*1.42+.0055*math.sin(min(1,t*1.35)*math.pi*.75)-.006*max(0,t-.7)/.3+rng.normal(0,.0019*th*(1-.65*t)); h=bv.ray_cast(Vector((x,-1,z)),Vector((0,1,0)))
            if h[0]: d=np.array([s*(.75+.25*t),.25*t,.55*(1-t)-.25*t]); n_=np.array(h[1]); d=d-n_*d.dot(n_)*.9+n_*.16+rng.normal(0,.09,3); R.append(np.array(h[0]));Nn.append(n_);Dn.append(d/np.linalg.norm(d));Ln.append(L*rng.uniform(.7,1.1))
    return blades(R,Dn,Nn,Ln,.00042,2,'MP_Hair','Brows',rng,.1,.05)
def lashes(V,M):
    out=[]
    for s in'lr':
        for k in'12': P,_=cut(V,lambda f:B['FG'][f]=='helper-%s-eyelashes-%s'%(s,k),'MP_Lash','Lash'); out.append(P)
    return out
def eyes(V,M,kind='human'):
    out=[]
    for s,k in(('l','L'),('r','R')):
        P,_=cut(V,lambda f:B['FG'][f]=='helper-%s-eye'%s,'MP_Eye','Eye_'+s); c=(P.V.min(0)+P.V.max(0))/2; r=np.ptp(P.V[:,2])/2*.985; n,m=22,28; VV=[];FF=[];UU=[];C=[]
        for i in range(n+1):
            a=math.pi*i/n
            for j in range(m+1):
                b=2*math.pi*j/m; d=np.array([math.sin(a)*math.cos(b),-math.cos(a),math.sin(a)*math.sin(b)]); q=r*(1+.055*math.exp(-(a/.42)**4)); VV.append(c+d*q); C.append((a/math.pi,0,0,0))
        for i in range(n):
            for j in range(m): FF.append([i*(m+1)+j,i*(m+1)+j+1,(i+1)*(m+1)+j+1,(i+1)*(m+1)+j]); UU.append([(.5+.5*x/n*math.cos(2*math.pi*y/m),.5+.5*x/n*math.sin(2*math.pi*y/m)) for x,y in((i,j),(i,j+1),(i+1,j+1),(i+1,j))])
        out.append(Part('Eye_'+s,VV,FF,UU,'MP_Eye',{'head':np.ones(len(VV))},np.array(C)))
    return out
def skin_paint(V,J,M,hairw,bruise,seed,stubble):
    # R lips, G dark hollows (eyes, cheeks), B blood, A stubble and scalp shadow
    n=len(V); C=np.zeros((n,4)); mz=M['mouth']; d=V-mz; N1=noise(V[:13380],40,seed); N1=np.concatenate([N1,np.zeros(n-13380)]); N2=np.concatenate([noise(V[:13380],16,seed+5),np.zeros(n-13380)])
    hd=B['W']['head']>.4
    for e in(M['L'],M['R']): q=np.linalg.norm((V-e-np.array([0,-.01,-.003]))*np.array([.85,.5,1.05]),axis=1); C[:,1]=np.maximum(C[:,1],np.clip(1.9-q/(M['r']*1.05),0,1)*hd)
    q=np.linalg.norm(d*np.array([.8,.35,1]),axis=1)
    lips=B.get('lips'); C[lips,0]=1
    if bruise: b=np.clip(1.5-q/.034+N1*.9,0,1)*(d[:,2]<.022)*hd; dr=np.clip(1-np.abs(d[:,0]+N2*.02)/.030,0,1)*np.clip(-d[:,2]/.02,0,1)*np.clip(1+(d[:,2]+.16)/.05,0,1)*(V[:,1]<J['neck_01'][1]-.0)*np.clip(.55+N1*1.6,0,1); C[:,2]=np.clip(np.maximum(b,dr)*bruise,0,1); C[:,2]=np.maximum(C[:,2],np.clip((N2-.18)*3,0,1)*bruise*.75); hnd=sum(B['W'][k] for k in FNG+ARM('hand')); C[:,2]=np.maximum(C[:,2],np.clip(hnd*(.75+N1*1.2),0,1)*bruise)
    jaw=hd*np.clip((mz[2]+.034+N1*.012+np.clip((np.abs(V[:,0])-.030)/.03,0,1)*.035-V[:,2])/.022,0,1)*np.clip((V[:,2]-(mz[2]-.075))/.03,0,1)*np.clip((J['head'][1]+.0-V[:,1])/.03,0,1); C[:,3]=np.clip(np.maximum(jaw*stubble*(1-C[:,0]),hairw*.9),0,1); return C
def lip_verts():
    # uv shells of the lips come from the CC0 uv layer metadata; fall back to the mouth targets
    a=set(tgt('mouth/mouth-lowerlip-volume-incr')[0])|set(tgt('mouth/mouth-upperlip-volume-incr')[0]); i,d=tgt('mouth/mouth-lowerlip-volume-incr'); j,e=tgt('mouth/mouth-upperlip-volume-incr'); k=[x for x,y in zip(i,d) if np.linalg.norm(y)>.018]+[x for x,y in zip(j,e) if np.linalg.norm(y)>.018]; return np.array(sorted(set(k)))
def build(name,cfg,seed=1):
    rng=np.random.default_rng(seed); B['lips']=lip_verts(); V=shape(**cfg['shape']); J=joints(V); M=face_marks(V,J); P=[]
    if cfg.get('suit'): tops,ut=suit(V,J,cfg,seed)
    else: top,ut=garment(V,J,'top','Top','MP_Top',cfg.get('off',.010),seed,cfg.get('sleeve','long'),cfg.get('loose',1.),neck=.006 if cfg.get('crew') else 0.); tops=[top]
    pan,up=garment(V,J,'pants','Pants','MP_Pants',cfg.get('poff',.008),seed+4,loose=cfg.get('ploose',1.))
    H,hw=hair(V,J,M,cfg['hair'],rng) if cfg.get('hair') else (None,np.zeros(len(V)))
    foot=B['W']['foot_l']+B['W']['ball_l']+B['W']['foot_r']+B['W']['ball_r']; hid=set(ut)|set(up); bdt=set()
    # keep skin near the openings, drop what cloth and shoes cover
    zt=J['pelvis'][2]; near=lambda i:any(np.linalg.norm(V[i]-J[b+s])<r for b,r in(('hand',.075),) for s in('_l','_r')) or np.linalg.norm(V[i]-J['neck_01'])<.13
    sleeve_end=lambda i: cfg.get('sleeve')=='short' and any(B['W'][b+s][i]>.02 and np.dot(V[i]-J['upperarm'+s],J['lowerarm'+s]-J['upperarm'+s])/np.dot(J['lowerarm'+s]-J['upperarm'+s],J['lowerarm'+s]-J['upperarm'+s])>.36 for b in('upperarm','lowerarm') for s in('_l','_r'))
    drop=lambda f: (all(i in hid and not near(i) and not sleeve_end(i) for i in B['F'][f])) or np.mean(foot[B['F'][f]])>.6
    S,us=cut(V,lambda f:B['FG'][f]=='body' and not drop(f),'MP_Skin','Skin'); S.C=skin_paint(V,J,M,hw,cfg.get('bruise',0),seed,cfg.get('stubble',.4))[us]; P.append(S)
    for g,m in(('helper-upper-teeth','MP_Teeth'),('helper-lower-teeth','MP_Teeth'),('helper-tongue','MP_Tongue')): P.append(cut(V,lambda f:B['FG'][f]==g,m,g[7:])[0])
    P+=eyes(V,M)+tops+[pan]+shoe(V,J,'_l','MP_Shoe','MP_Sole')+shoe(V,J,'_r','MP_Shoe','MP_Sole'); P.append(brows(V,M,rng,cfg.get('bn',420),cfg.get('bth',1.)))
    if H is not None: P.append(H)
    if cfg.get('crew'):   # ribbed neck of a sweatshirt
        nk=J['neck_01']; q=np.array([p for p in top.V if abs(p[2]-(nk[2]+.30*(p[1]-nk[1])))<.010 and abs(p[0])<.13]); w_=near_w(top); q=V[[i for i in range(13380) if abs(V[i][2]-(nk[2]+.030))<.014 and abs(V[i][0])<.1]]; rx_=np.ptp(q[:,0])/2+.024; ry_=np.ptp(q[:,1])/2+.022; P.append(ring(np.array([0,q[:,1].min()/2+q[:,1].max()/2]),rx_,ry_,nk[2]-.022,.030,'MP_Top','Crew',w_,th=.007,tilt=.036,flare=-.013))
    if cfg.get('hood'):
        c=J['neck_01']+np.array([0,.03,-.005]); VV=[];FF=[];UU=[]; n,m=36,14
        for i in range(n):
            a=2*math.pi*i/n; bk=(1+math.sin(a))/2; R=np.array([math.cos(a)*.098,math.sin(a)*(.092+.03*bk),.012+bk*.018-(1-bk)*.045]); rr=.018+.022*bk**2
            for j in range(m): b=2*math.pi*j/m; dr=np.array([math.cos(a),math.sin(a),0]); VV.append(c+R+dr*rr*math.cos(b)+np.array([0,0,1.25*rr*math.sin(b)-bk**3*.045*(math.cos(b)>0)]))
        for i in range(n):
            for j in range(m): FF.append([i*m+j,((i+1)%n)*m+j,((i+1)%n)*m+(j+1)%m,i*m+(j+1)%m]); UU.append([(i/9,j/9),((i+1)/9,j/9),((i+1)/9,(j+1)/9),(i/9,(j+1)/9)])
        VV=np.array(VV); VV+=noise(VV,22,seed)[:,None]*.006; C=np.zeros((len(VV),4)); C[:,0]=.5; P.append(Part('Hood',VV,FF,UU,'MP_Top',{'spine_03':np.full(len(VV),.75),'neck_01':np.full(len(VV),.25)},C))
    return P,V,J,M
def to_object(name,P,col=None):
    V=np.concatenate([p.V for p in P]); F=[];U=[];MI=[];o=0; names=[]
    for p in P:
        if p.mat not in names: names.append(p.mat)
        F+=[[i+o for i in f] for f in p.F]; U+=[c for u in p.UV for c in u]; MI+=[names.index(p.mat)]*len(p.F); o+=len(p.V)
    me=bpy.data.meshes.new(name); me.from_pydata(V.tolist(),[],F); [me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m)) for m in names]
    me.polygons.foreach_set('material_index',MI); me.polygons.foreach_set('use_smooth',[True]*len(F)); uv=me.uv_layers.new(name='UVMap'); uv.data.foreach_set('uv',np.array(U,float).ravel())
    c=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); C=np.concatenate([p.C for p in P]); c.data.foreach_set('color',C.ravel()); ob=bpy.data.objects.new(name,me); (col or bpy.context.scene.collection).objects.link(ob)
    bones=sorted({b for p in P for b in p.W}); G={b:ob.vertex_groups.new(name=b) for b in bones}; o=0
    for p in P:
        for b,w in p.W.items():
            for i in np.nonzero(w>.003)[0]: G[b].add([int(i)+o],float(w[i]),'REPLACE')
        o+=len(p.V)
    me.validate(); return ob
