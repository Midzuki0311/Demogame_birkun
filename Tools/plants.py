# Park plants and furniture for "Bir kun". Solid leaves (no alpha) so Nanite stays fast. metres, Z up.
import bpy,sys,math,os
import numpy as np
sys.path.insert(0,r'D:\Birkun\Tools'); import kit
R=np.random.default_rng(4)
class Mesh:
    def __init__(s): s.v=[];s.f=[];s.m=[];s.uv=[];s.n=0;s.mats=[]
    def mat(s,n):
        if n not in s.mats: s.mats.append(n)
        return s.mats.index(n)
    def add(s,V,F,m,UV): s.v.append(V); s.f.append(F+s.n); s.m.append(np.full(len(F),s.mat(m))); s.uv.append(UV); s.n+=len(V)
    def leaves(s,P,D,U,L,Wd,m='MV_Leaf',fold=.25,bend=.2,rnd=None):     # P base, D direction, U normal hint (n,3)
        n=len(P); D=D/np.linalg.norm(D,axis=1)[:,None]; X=np.cross(D,U); X/=np.linalg.norm(X,axis=1)[:,None]+1e-9; N=np.cross(X,D); L=np.broadcast_to(L,n)[:,None]; Wd=np.broadcast_to(Wd,n)[:,None]
        mid=P+D*L*.45; tip=P+D*L-N*L*bend; l=mid-X*Wd/2+N*Wd*fold; r=mid+X*Wd/2+N*Wd*fold
        V=np.stack([P,l,tip,r],1).reshape(-1,3); i=np.arange(n)[:,None]*4; F=np.concatenate([i+[0,3,2],i+[0,2,1]]); 
        q=(R.random(n) if rnd is None else rnd)[:,None]; UV=np.stack([np.concatenate([q,q,q,q],1),np.tile([0,.5,1,.5],(n,1))],2).reshape(-1,2); s.add(V,F,m,UV)
    def tube(s,pts,rad,m='MV_Bark',k=7):
        pts=np.array(pts,float); n=len(pts); t=np.gradient(pts,axis=0); t/=np.linalg.norm(t,axis=1)[:,None]+1e-9; a=np.array([.3,.9,.1]); x=np.cross(t,a); x/=np.linalg.norm(x,axis=1)[:,None]; y=np.cross(t,x)
        an=np.arange(k)*2*math.pi/k; V=(pts[:,None]+ (x[:,None]*np.cos(an)[None,:,None]+y[:,None]*np.sin(an)[None,:,None])*np.array(rad)[:,None,None]).reshape(-1,3); F=[]
        for i in range(n-1):
            for j in range(k): a0=i*k+j; b0=i*k+(j+1)%k; F+= [[a0,b0,b0+k],[a0,b0+k,a0+k]]
        UV=np.stack([np.tile(an/6.283,n),np.repeat(np.linspace(0,np.linalg.norm(np.diff(pts,axis=0),axis=1).sum()*1.5,n),k)],1); s.add(V,np.array(F),m,UV)
    def obj(s,name,smooth=True):
        V=np.concatenate(s.v); F=np.concatenate(s.f); M=np.concatenate(s.m); UV=np.concatenate(s.uv); me=bpy.data.meshes.new(name); me.vertices.add(len(V)); me.vertices.foreach_set('co',V.astype(np.float32).ravel()); me.loops.add(len(F)*3); me.loops.foreach_set('vertex_index',F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start',np.arange(len(F),dtype=np.int32)*3)
        me.update(calc_edges=True); u=me.uv_layers.new(name='UVMap'); u.data.foreach_set('uv',UV[F.ravel()].astype(np.float32).ravel()); 
        for n in s.mats: me.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
        me.polygons.foreach_set('material_index',M.astype(np.int32)); me.polygons.foreach_set('use_smooth',np.full(len(F),smooth)); me.validate(); me.update(); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); return o
def rnv(n): v=R.normal(size=(n,3)); return v/np.linalg.norm(v,axis=1)[:,None]
def tree(name,H=4.2,stem=1.7,cr=1.15,nl=5200,bloom=False,seed=0):
    global R; R=np.random.default_rng(100+seed); s=Mesh(); k=9; lean=R.normal(0,.05,2); T=np.array([[lean[0]*t**1.5+.03*math.sin(t*5+seed),lean[1]*t**1.5+.03*math.cos(t*4),H*.86*t] for t in np.linspace(0,1,k)]); s.tube(T,np.linspace(.062,.012,k)*np.array([1.35]+[1]*(k-1)),k=9)
    s.tube([[.16,.10,0],[.16,.10,1.55]],[.022,.022],'MV_Stake',6); s.tube([[-.16,-.10,0],[-.16,-.10,1.55]],[.022,.022],'MV_Stake',6)
    ends=[]
    for i in range(17):
        z=stem+(H*.84-stem)*(i/16)**.9; b=np.array([np.interp(z,T[:,2],T[:,0]),np.interp(z,T[:,2],T[:,1]),z]); a=i*2.4+R.normal(0,.3); f=1-(i/16)*.62; L=cr*f*R.uniform(.8,1.1)
        d=np.array([math.cos(a),math.sin(a),R.uniform(.35,.75)]); p=[b+d*L*t+np.array([0,0,.12*L*t*t]) for t in np.linspace(0,1,5)]; s.tube(p,np.linspace(.016,.004,5),k=5)
        for j in range(7):
            t=R.uniform(.25,1); q=b+d*L*t; e=d*.5+rnv(1)[0]*.75; e[2]+=.15; M2=R.uniform(.22,.48)*f**.5; w=[q+e*M2*u for u in(0,.5,1)]; s.tube(w,[.005,.0035,.002],k=4); ends+=[(q,e,M2)]
    ends+=[(T[-1]-[0,0,.3*u],np.array([R.normal(0,.3),R.normal(0,.3),1]),.4) for u in R.random(8)]
    n=nl//len(ends); 
    for q,e,L in ends:
        t=R.random(n)[:,None]; P=q+e*L*t+R.normal(0,.055,(n,3)); D=rnv(n)*.8+e*.6; D[:,2]-=.25; s.leaves(P,D,rnv(n)+[0,0,1.4],R.uniform(.065,.105,n),R.uniform(.042,.062,n))
    if bloom:
        idx=R.integers(0,len(ends),60)
        for i in idx:
            q,e,L=ends[i]; c=q+e*L+R.normal(0,.05,3); n=26; D=rnv(n); s.leaves(c+D*.01,D,rnv(n),.055,.045,'MV_Flower')
    return s.obj('SM_PK_'+name)
def thuja(name,H=2.7,r=.42,n=4200,seed=0):
    global R; R=np.random.default_rng(200+seed); s=Mesh(); s.tube([[0,0,0],[0,0,H*.9]],[.05,.01],k=7); prof=lambda t:r*np.clip((np.sin(np.clip(t*.90+.10,0,1)*math.pi)**.62)*(1-.42*t),.03,None)
    m=34; ts=np.linspace(0,1,m); an=np.arange(20)*2*math.pi/20; V=np.array([[prof(t)*.80*math.cos(a),prof(t)*.80*math.sin(a),.10+t*(H-.16)] for t in ts for a in an]); F=[]
    for i in range(m-1):
        for j in range(20): a0=i*20+j; b0=i*20+(j+1)%20; F+=[[a0,b0,b0+20],[a0,b0+20,a0+20]]
    s.add(V,np.array(F),'MV_Core',np.zeros((len(V),2)))
    t=R.random(n)**.85; a=R.random(n)*6.283; rr=prof(t)*R.uniform(.72,1.0,n)*(1+.10*np.sin(a*3+t*9)); P=np.stack([rr*np.cos(a),rr*np.sin(a),.08+t*(H-.12)],1); O=np.stack([np.cos(a),np.sin(a),np.zeros(n)],1); q=R.random(n)
    D=O*.55+[0,0,1.0]+R.normal(0,.22,(n,3)); L=R.uniform(.10,.19,n); D/=np.linalg.norm(D,axis=1)[:,None]
    for k in range(-2,3):          # every spray is a small fan
        S=np.cross(D,O); S/=np.linalg.norm(S,axis=1)[:,None]; s.leaves(P,D+S*k*.38,O,L*(1-.13*abs(k)),L*.17,fold=.1,bend=.10,rnd=q)
    return s.obj('SM_PK_'+name)
def mound(name,r=.5,h=.55,n=2600,leaf=.05,seed=0,rose=False):
    global R; R=np.random.default_rng(300+seed); s=Mesh(); u=rnv(n); u[:,2]=np.abs(u[:,2]); b=1+.16*np.sin(u[:,0]*5+seed)+.13*np.sin(u[:,1]*6); P=u*np.array([r,r,h])*(b*R.uniform(.72,1.0,n)**.5)[:,None]; P[:,2]+=.03
    V=[];F=[]; m=10
    for i in range(6):
        for j in range(m): t=i/5*math.pi/2; V.append([r*.78*math.cos(t)*math.cos(j*6.283/m),r*.78*math.cos(t)*math.sin(j*6.283/m),h*.78*math.sin(t)])
    for i in range(5):
        for j in range(m): a0=i*m+j; b0=i*m+(j+1)%m; F+=[[a0,b0,b0+m],[a0,b0+m,a0+m]]
    s.add(np.array(V),np.array(F),'MV_Core',np.zeros((len(V),2)))
    s.leaves(P,u*.9+rnv(n)*.7+[0,0,.25],u+rnv(n)*.4,R.uniform(leaf*.7,leaf*1.25,n),leaf*.55)
    if rose:
        for i in range(34):
            q=rnv(1)[0]; q[2]=abs(q[2])*.8+.25; c=q/np.linalg.norm(q)*[r,r,h]*1.02
            for ring,k,sz in((1.1,7,.034),(.65,6,.028),(.25,4,.022)):
                a=np.arange(k)*6.283/k+R.random(); nn=q/np.linalg.norm(q); x=np.cross(nn,[.2,.3,.9]); x/=np.linalg.norm(x); y=np.cross(nn,x); D=x*np.cos(a)[:,None]*ring+y*np.sin(a)[:,None]*ring+nn*.7; s.leaves(np.tile(c,(k,1)),D,np.tile(nn,(k,1)),sz,sz*1.15,'MV_Flower',fold=-.2,bend=-.1)
    return s.obj('SM_PK_'+name)
def lavender(name,n=95,seed=0):
    global R; R=np.random.default_rng(400+seed); s=Mesh(); m=900; a=R.random(m)*6.283; rr=R.random(m)**.5*.20; P=np.stack([rr*np.cos(a),rr*np.sin(a),np.zeros(m)],1); D=np.stack([np.cos(a)*rr*2.6,np.sin(a)*rr*2.6,np.ones(m)],1)+R.normal(0,.15,(m,3)); s.leaves(P,D,rnv(m),R.uniform(.12,.30,m),.007,fold=.1,bend=.15)
    for i in range(n):
        a=R.random()*6.283; q=R.random()**.6*.16; b=np.array([q*math.cos(a),q*math.sin(a),0]); d=np.array([math.cos(a)*q*3,math.sin(a)*q*3,1])+R.normal(0,.08,3); H=R.uniform(.34,.52); s.tube([b,b+d*H],[.0022,.0016],'MV_Leaf',3)
        k=26; t=R.uniform(.72,1.02,k)[:,None]; D=rnv(k)+d*.6; s.leaves(b+d*H*t,D,rnv(k),.020,.013,'MV_Lav')
    return s.obj('SM_PK_'+name)
def lawn(name,n=2300,seed=0):
    global R; R=np.random.default_rng(500+seed); s=Mesh(); P=np.concatenate([R.uniform(-.5,.5,(n,2)),np.zeros((n,1))],1); D=R.normal(0,.34,(n,3)); D[:,2]=1; s.leaves(P,D,rnv(n),R.uniform(.035,.072,n),R.uniform(.004,.0065,n),'MV_Grass',fold=.1,bend=.22); return s.obj('SM_PK_'+name,False)
# ---- furniture through the facade kit helpers
MT,TR,GL,DK=kit.METAL,kit.TRIM,kit.GLASS,kit.DARK
def hard(name,fn,bev=.004,rep={}):
    o=kit.build(name,fn,bev); o.name=o.data.name='SM_PK_'+name
    for i,m in enumerate(o.data.materials):
        if m.name.split('.')[0] in rep: o.data.materials[i]=bpy.data.materials.get(rep[m.name.split('.')[0]]) or bpy.data.materials.new(rep[m.name.split('.')[0]])
    return o
def f_lamp(s):
    s.box(-.13,.13,-.13,.13,0,.03,MT); s.box(-.055,.055,-.055,.055,.03,4.1,MT)
    for x in(-.055,.055):
        for y in(-.055,.055): s.box(x-.009,x+.009,y-.009,y+.009,3.0,4.1,MT)
    s.box(-.040,.040,-.060,.060,3.1,4.0,GL); s.box(-.060,.060,-.040,.040,3.1,4.0,GL); s.box(-.075,.075,-.075,.075,4.1,4.14,MT)
def f_bench(s):
    for x in(-.78,.78): s.box(x-.03,x+.03,-.28,.26,0,.03,MT); s.box(x-.03,x+.03,-.25,-.19,.03,.40,MT); s.box(x-.03,x+.03,.14,.20,.03,.84,MT); s.box(x-.03,x+.03,-.25,.20,.37,.41,MT); s.box(x-.025,x+.025,-.26,.16,.60,.63,MT); s.box(x-.025,x+.025,-.26,-.22,.41,.60,MT)
    for i in range(6): y=-.24+i*.073; s.box(-1.0,1.0,y,y+.058,.41,.445,DK)
    for i in range(5): z=.52+i*.072; s.box(-1.0,1.0,.115,.14,z,z+.056,DK)
def f_bin(s):
    s.cyl(0,0,0,.72,.20,MT,24); s.cyl(0,0,.72,.76,.215,MT,24); s.cyl(0,0,.76,.775,.15,DK,24)
    for i in range(20): a=i*.314; s.box(.205*math.cos(a)-.008,.205*math.cos(a)+.008,.205*math.sin(a)-.008,.205*math.sin(a)+.008,.06,.68,DK)
def f_rail(s):
    for x in(-.75,.75): s.box(x-.02,x+.02,-.03,.03,0,1.0,MT); s.box(x-.02,x+.02,.03,.12,.93,.97,MT)
    s.box(-.75,.75,-.035,.05,1.0,1.045,TR)
    for z in(.18,.38,.58,.78): s.box(-.75,.75,-.007,.007,z-.007,z+.007,MT)
def f_cube(s): s.box(-.2,.2,-.2,.2,.02,.42,GL); s.box(-.17,.17,-.17,.17,0,.02,DK)
def f_islet(s): s.cyl(0,0,0,.52,2.7,TR,48); s.cyl(0,0,.52,.60,2.8,TR,48); s.cyl(0,0,.60,.605,2.5,DK,48)
def f_dome(s):
    n=20
    for i in range(6):
        t0,t1=i/6*math.pi/2,(i+1)/6*math.pi/2; s.cyl(0,0,.20*math.sin(t0),.20*math.sin(t1),.30*math.cos(t0),GL,n,max(.004,.30*math.cos(t1)))
def f_ltree(s):
    s.cyl(0,0,0,1.6,.045,MT,14,.03); rn=np.random.default_rng(8)
    for i in range(26):
        a=i*2.4; z=1.3+i*.055; L=.55+.9*rn.random(); el=.35+.5*rn.random(); p0=(0,z); 
        for t in range(1): 
            x1,y1,z1=L*math.cos(a)*math.cos(el),L*math.sin(a)*math.cos(el),z+L*math.sin(el); q=len(s.v); w=.010
            d=np.array([x1,y1,z1-z]); d/=np.linalg.norm(d); u=np.cross(d,[0,0,1]); u/=np.linalg.norm(u); v=np.cross(d,u)
            def bar(A,B,r,m):
                i0=len(s.v)
                for P in(A,B):
                    for e,g in((1,1),(-1,1),(-1,-1),(1,-1)): s.v.append(tuple(np.array(P)+u*r*e+v*r*g))
                for F in((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)): s.f.append(tuple(i0+c for c in F)); s.m.append(m); s.uv.append(None)
            bar((0,0,z),(x1,y1,z1),.008,MT); e=np.array([x1,y1,z1]); h=np.array([-math.sin(a),math.cos(a),.35])*.16; bar(e-h,e+h,.012,GL); m2=np.array([x1,y1,z1])*.62+np.array([0,0,z])*.38; bar(m2-h*.8,m2+h*.8,.011,GL)
def f_nozzle(s): s.cyl(0,0,0,.36,.05,MT,12); s.cyl(0,0,.24,.27,.17,MT,16); s.cyl(0,0,.36,.46,.02,MT,8)
def f_string(s):
    for x in(-4.5,): s.cyl(x,0,0,3.6,.035,MT,10)
    P=[(-4.5+i*.45,3.5-.55*(1-((i-10)/10)**2)) for i in range(21)]
    for a,b in zip(P,P[1:]): s.bar(a,b,.012,-.006,.006,DK)
    for x,z in P[1:-1:1]: s.cyl(x,0,z-.10,z-.02,.030,GL,8,.02)
def sail(name='Sail'):
    s=Mesh(); n=18; A=[(-4,-4,2.4),(4,-4,4.6),(4,4,2.4),(-4,4,4.6)]; V=[];F=[]
    for i in range(n+1):
        for j in range(n+1):
            u,v=i/n,j/n; e=.55; du=e*math.sin(math.pi*v)*(1-2*u)*(abs(1-2*u)); dv=e*math.sin(math.pi*u)*(1-2*v)*abs(1-2*v); z=(1-u)*(1-v)*2.4+u*(1-v)*4.6+u*v*2.4+(1-u)*v*4.6; V.append([-4+8*u+du*1.6,-4+8*v+dv*1.6,z])
    for i in range(n):
        for j in range(n): a=i*(n+1)+j; F+=[[a,a+n+1,a+n+2],[a,a+n+2,a+1]]
    V=np.array(V); F=np.array(F); UV=V[:,:2]/2; s.add(V,F,'MV_Sail',UV); s.add(V-[0,0,.012],F[:,::-1],'MV_Sail',UV)
    for x,y,z in A: s.tube([[x*1.06,y*1.06,0],[x*1.02,y*1.02,z+.1]],[.055,.045],'MV_Pole',12); s.tube([[x*1.02,y*1.02,z+.08],[x*1.42,y*1.42,0]],[.008,.008],'MV_Pole',5)
    return s.obj('SM_PK_'+name)
def build():
    O=[tree('Tree_0',seed=1),tree('Tree_1',H=3.7,stem=1.5,cr=1.3,seed=2),tree('Tree_2',H=4.7,stem=1.9,cr=1.05,seed=3),thuja('Thuja_0',seed=1),thuja('Thuja_1',H=3.3,r=.36,n=4600,seed=2),tree('Bloom_0',H=2.5,stem=.9,cr=.75,nl=3400,bloom=True,seed=5),tree('Bloom_1',H=2.8,stem=1.1,cr=.7,nl=3400,bloom=True,seed=6),
       mound('Mound_0',seed=1),mound('Mound_1',r=.42,h=.42,seed=2),mound('Mound_2',r=.55,h=.40,leaf=.042,n=3000,seed=3),mound('Rose_0',r=.40,h=.50,n=1700,seed=4,rose=True),mound('Rose_1',r=.36,h=.42,n=1500,seed=5,rose=True),lavender('Lavender_0',seed=1),lavender('Lavender_1',n=70,seed=2),lawn('Lawn_0',seed=1),lawn('Lawn_1',seed=2),lawn('Lawn_2',seed=3),sail(),
       hard('Lamp',f_lamp,.003,{'MK_Glass':'MV_WarmLED','MK_Metal':'MV_Black'}),hard('Bench',f_bench,.004,{'MK_Metal':'MV_Black','MK_Dark':'MV_Black'}),hard('Bin',f_bin,.003,{'MK_Metal':'MV_Black','MK_Dark':'MV_Black'}),hard('Rail',f_rail,.003,{'MK_Metal':'MV_Steel','MK_Trim':'MV_WoodRail'}),hard('Cube',f_cube,.02,{'MK_Glass':'MV_Cube'}),hard('Islet',f_islet,.01,{'MK_Trim':'P_Rim','MK_Dark':'P_Bed'}),hard('Dome',f_dome,0,{'MK_Glass':'MV_Cube'}),hard('LightTree',f_ltree,0,{'MK_Glass':'MV_CoolLED','MK_Metal':'MV_Steel'}),hard('Nozzle',f_nozzle,.003,{'MK_Metal':'MV_Steel'}),hard('String',f_string,0,{'MK_Glass':'MV_WarmLED','MK_Metal':'MV_Black'})]
    return O
