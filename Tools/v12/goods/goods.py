# goods for the shops: packs, bottles, clothes on hangers, shoes, fruit, gadgets. +X width, -Y front, Z up, metres
import math,random,pickle,numpy as np
R=random.Random(9)
class M:
    def __init__(s): s.v=[]; s.f=[]; s.uv=[]; s.m=[]; s.mats=[]
    def q(s,P,mt,U=None):
        if mt not in s.mats: s.mats.append(mt)
        i=len(s.v); s.v+=[tuple(p) for p in P]; s.f.append(tuple(range(i,i+len(P)))); s.uv.append(U or [(p[0]*1.,p[2]*1.) for p in P]); s.m.append(s.mats.index(mt))
    def box(s,x0,x1,y0,y1,z0,z1,mt,uv=None,rot=0.,skip=''):
        c=[(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
        if rot: cx,cy=(x0+x1)/2,(y0+y1)/2; k,t=math.cos(rot),math.sin(rot); c=[(cx+(x-cx)*k-(y-cy)*t,cy+(x-cx)*t+(y-cy)*k) for x,y in c]
        w,d,h=x1-x0,y1-y0,z1-z0
        for i in range(4):
            a,b=c[i],c[(i+1)%4]; P=[(*a,z0),(*b,z0),(*b,z1),(*a,z1)]
            if uv is None: L=math.dist(a,b); U=[(0,0),(L,0),(L,h),(0,h)]
            else: u0,v0,u1,v1=uv; e=(u0,u1) if i in(0,2) else (u0,u0+(u1-u0)*.12); U=[(e[0],v0),(e[1],v0),(e[1],v1),(e[0],v1)]
            s.q(P,mt,U)
        for z,o in((z1,1),(z0,-1)):
            if (o<0 and 'd' in skip) or (o>0 and 't' in skip): continue
            U=[(0,0),(w,0),(w,d),(0,d)] if uv is None else [(uv[0],uv[3]-(uv[3]-uv[1])*.05),(uv[2],uv[3]-(uv[3]-uv[1])*.05),(uv[2],uv[3]),(uv[0],uv[3])]; s.q([(*p,z) for p in c][::o],mt,U[::o])
    def lathe(s,x,y,z,P,mt,uv=None,n=12,a0=0.):       # P: (height, radius) from the bottom
        H=P[-1][0]-P[0][0]
        for (h0,r0),(h1,r1) in zip(P,P[1:]):
            for i in range(n):
                a,b=a0+2*math.pi*i/n,a0+2*math.pi*(i+1)/n; Q=[(x+r0*math.cos(a),y+r0*math.sin(a),z+h0),(x+r0*math.cos(b),y+r0*math.sin(b),z+h0),(x+r1*math.cos(b),y+r1*math.sin(b),z+h1),(x+r1*math.cos(a),y+r1*math.sin(a),z+h1)]
                if uv: g=lambda i,h:(uv[0]+(uv[2]-uv[0])*i/n,uv[1]+(uv[3]-uv[1])*(h-P[0][0])/H); U=[g(i,h0),g(i+1,h0),g(i+1,h1),g(i,h1)]
                else: U=[(0,0)]*4
                if r0<1e-4: Q,U=[Q[0],Q[2],Q[3]],[U[0],U[2],U[3]]
                elif r1<1e-4: Q,U=Q[:3],U[:3]
                s.q(Q,mt,U)
        if P[-1][1]>1e-3:
            r=P[-1][1]; t=(uv[0]+.01,uv[3]-.004) if uv else (0,0); s.q([(x+r*math.cos(a0+2*math.pi*i/n),y+r*math.sin(a0+2*math.pi*i/n),z+P[-1][0]) for i in range(n)],mt,[t]*n)
    def dump(s): return dict(v=s.v,f=s.f,uv=s.uv,m=s.m,mats=s.mats)
E=3/2048
def cell(k,r): return (k/8+E,1-(r+1)/8+E,(k+1)/8-E,1-r/8-E)       # image row r from the top
def pal(i): u=((i%8)+.5)/8; v=1-((i//8)+.5)/8; return (u,v,u,v)
def cloth(): c,r=R.randrange(8),R.randrange(8); return (c/8+.004,r/8+.004,(c+1)/8-.004,(r+1)/8-.004)
def pack(s,k,r,x,y,z,sc=1.):      # one product standing at x (centre), front edge at y; gives its width
    j=R.uniform(-.004,.004); a=R.uniform(-.05,.05); u=cell(k,r); a0=R.uniform(-.5,.5)-math.pi*.75
    if k==0: w,d,h=.19*sc,.065,.29*sc; s.box(x-w/2,x+w/2,y+j,y+j+d,z,z+h,'GD_Pack',u,a*.5,'d')
    elif k==7: w,d,h=.15*sc,.075,.12*sc; s.box(x-w/2,x+w/2,y+j,y+j+d,z,z+h,'GD_Pack',u,a*.5,'d')
    elif k==3: 
        w,h=.072*sc,.20*sc; s.box(x-w/2,x+w/2,y+j,y+j+w,z,z+h*.84,'GD_Pack',(u[0],u[1],u[2],u[1]+(u[3]-u[1])*.84),a,'dt'); v=u[1]+(u[3]-u[1])*.84; q=(x-w/2,x+w/2,y+j,y+j+w,z+h*.84,z+h); m=y+j+w/2
        s.q([(q[0],q[2],q[4]),(q[1],q[2],q[4]),(q[1],m,q[5]),(q[0],m,q[5])],'GD_Pack',[(u[0],v),(u[2],v),(u[2],u[3]),(u[0],u[3])]); s.q([(q[1],q[3],q[4]),(q[0],q[3],q[4]),(q[0],m,q[5]),(q[1],m,q[5])],'GD_Pack',[(u[0],v),(u[2],v),(u[2],u[3]),(u[0],u[3])]); [s.q([(e,q[2],q[4]),(e,q[3],q[4]),(e,m,q[5])][::o],'GD_Pack',[(u[0],v)]*3) for e,o in((q[1],1),(q[0],-1))]
    elif k==4:
        w,h=.18*sc,.25*sc; n=5; G=[]
        for i in range(n+1):
            t=i/n; b=.045*math.sin(math.pi*t)**.6*sc; G.append((z+h*t,b))
        for sd in(-1,1):
            for (z0,b0),(z1,b1) in zip(G,G[1:]):
                for a_,b_ in((-1,0),(0,1)):
                    X=lambda e:x+e*w/2*sd*-1; Y=lambda b,e:y+.045+j+sd*b*(1-abs(e)); V=lambda zz:u[1]+(u[3]-u[1])*(zz-z)/h; Uu=lambda e:u[0]+(u[2]-u[0])*((e+1)/2)
                    s.q([(X(a_),Y(b0,a_),z0),(X(b_),Y(b0,b_),z0),(X(b_),Y(b1,b_),z1),(X(a_),Y(b1,a_),z1)],'GD_Pack',[(Uu(a_),V(z0)),(Uu(b_),V(z0)),(Uu(b_),V(z1)),(Uu(a_),V(z1))])
    else:
        P={1:[(0,.036),(.004,.0375),(.098,.0375),(.102,.035)],2:[(0,.036),(.01,.041),(.16,.041),(.21,.030),(.245,.015),(.25,.018),(.275,.018)],5:[(0,.036),(.005,.040),(.085,.040),(.1,.034),(.102,.038),(.12,.038)],6:[(0,.05),(.01,.055),(.17,.055),(.215,.03),(.22,.026),(.255,.026)]}[k]; P=[(h*sc,r_*sc) for h,r_ in P]; w=2*max(r_ for _,r_ in P); s.lathe(x,y+w/2+j,z,P,'GD_Pack',u,10,a0)
    return w
WD={0:.20,1:.082,2:.090,3:.080,4:.185,5:.088,6:.118,7:.158}; HG={0:.29,1:.102,2:.275,3:.20,4:.25,5:.12,6:.255,7:.12}; DP={0:.075,1:.082,2:.09,3:.08,4:.10,5:.088,6:.118,7:.085}
def row(s,x0,x1,y,z,h,kinds,depth=.3,back=False,full=.95):       # facings of the same product side by side, several deep
    x=x0; r=R.randrange(8)
    while x<x1-.08:
        k=R.choice(kinds); w=WD[k]; r=(r+R.randrange(1,4))%8; n=max(1,min(int((x1-x)/w),R.randint(2,4) if w<.12 else R.randint(1,2))); n=max(1,n)
        if x+w>x1+.02: break
        stack=max(1,min(2,int((h-.03)/HG[k]))) if k in(1,7,5) else 1; deep=max(1,int(depth/DP[k])) if not back else 1
        for i in range(n):
            for q in range(min(deep,2)):
                if R.random()>full+(.04 if q else 0): continue
                for t in range(stack if R.random()<.8 else 1): pack(s,k,r,x+w*(i+.5),y+q*DP[k],z+t*HG[k],min(1.,(h-.015)/HG[k]))
        x+=n*w+.012
def frame(s,W,D,H,Z,mat='FU_Metal',back='FU_White',tag=True):
    for x in(-W/2,W/2-.03): s.box(x,x+.03,-D/2,D/2,0,H,mat)
    if back: s.box(-W/2,W/2,D/2-.02,D/2,0,H,back)
    s.box(-W/2+.03,W/2-.03,-D/2+.03,D/2,0,.10,'FU_Dark')
    for z in Z:
        s.box(-W/2+.03,W/2-.03,-D/2,D/2-.02,z-.025,z,mat)
        if tag: s.box(-W/2+.03,W/2-.03,-D/2-.008,-D/2,z-.032,z+.006,'FU_White'); [s.box(x,x+.06,-D/2-.011,-D/2-.007,z-.028,z+.002,'GD_Pal',pal(R.choice((2,2,9,40,2)))) for x in np.arange(-W/2+.06,W/2-.1,R.uniform(.13,.17))]
def garment(s,x,y,top,kind,face=1.):       # hangs in the plane x=const, shoulders along y
    u=cloth(); t=.018 if kind!='coat' else .034; n=8; L={'shirt':.66,'coat':.86,'dress':1.02,'pants':.92}[kind]; ph=R.uniform(0,6); am=R.uniform(.006,.013); f=lambda q,v:am*math.sin(q*13+ph)*min(1,v*2.2)
    if kind=='pants': half=lambda v:.17 if v<.03 else .16; Lh=L*.5+.06
    else: Lh=L
    rows_=[(0,.055,0),(.03,.12,.012),(.055,.205,.03)]+[(v,{'shirt':.20,'coat':.225,'dress':.17 if v<.45 else .17+(v-.45)*.16}.get(kind,.16),0) for v in np.linspace(.12,1,6)] if kind!='pants' else [(0,.17,0)]+[(v,.165,0) for v in np.linspace(.1,1,5)]
    pt=lambda i,j,sd:(x+sd*t*(.35 if i==0 else 1)*(1-.5*abs(j/n*2-1)**3)+f(j/n,rows_[i][0]),y+(j/n*2-1)*rows_[i][1],top-(rows_[i][0]*Lh)-(abs(j/n*2-1)*rows_[i][2]))
    U=lambda i,j:(u[0]+(u[2]-u[0])*(j/n),u[3]-(u[3]-u[1])*rows_[i][0])
    for sd in(1,-1):
        for i in range(len(rows_)-1):
            for j in range(n):
                P=[pt(i+1,j,sd),pt(i+1,j+1,sd),pt(i,j+1,sd),pt(i,j,sd)]; Q=[U(i+1,j),U(i+1,j+1),U(i,j+1),U(i,j)]; s.q(P[::sd],'GD_Cloth',Q[::sd])
    for e in(0,n):         # side seams
        for i in range(len(rows_)-1):
            P=[pt(i+1,e,-1),pt(i+1,e,1),pt(i,e,1),pt(i,e,-1)]; o=1 if e else -1; s.q(P[::-o],'GD_Cloth',[U(i,0)]*4)
    if kind in('shirt','coat'):
        for sd in(-1,1):
            A=[(sd*.19,.055),(sd*.235,.12),(sd*.262,.33 if kind=='shirt' and R.random()<.4 else .60)]; r0,r1=.050,.036
            for (y0,z0),(y1,z1),ra,rb in((A[0],A[1],.052,.050),(A[1],A[2],.050,.036)):
                for i in range(6):
                    a,b=math.pi*2*i/6,math.pi*2*(i+1)/6; c=lambda yy,zz,rr,q:(x+math.cos(q)*rr*.5,y+yy+math.sin(q)*rr*.8,top-zz); s.q([c(y1,z1,rb,a),c(y1,z1,rb,b),c(y0,z0,ra,b),c(y0,z0,ra,a)],'GD_Cloth',[(u[0]+.02,u[1]+.02),(u[0]+.05,u[1]+.02),(u[0]+.05,u[1]+.08),(u[0]+.02,u[1]+.08)])
    s.box(x-.003,x+.003,y-.004,y+.004,top-.01,top+.075,'FU_Metal'); s.box(x-.004,x+.004,y-.19,y+.19,top-.045,top-.03,'FU_Wood') if kind=='pants' else None
def folded(s,x0,x1,y0,y1,z,n):
    for i in range(n):
        h=R.uniform(.022,.034); j=R.uniform(-.008,.008); u=cloth(); e=.006
        s.box(x0+j,x1+j,y0+j,y1+j,z+.002,z+h-e,'GD_Cloth',u,0,'dt'); P=[(x0+j,y0+j),(x1+j,y0+j),(x1+j,y1+j),(x0+j,y1+j)]; I=[(x0+j+.012,y0+j+.012),(x1+j-.012,y0+j+.012),(x1+j-.012,y1+j-.012),(x0+j+.012,y1+j-.012)]
        C=[(u[0],u[1]),(u[2],u[1]),(u[2],u[3]),(u[0],u[3])]
        for k in range(4): l=(k+1)%4; s.q([(*P[k],z+h-e),(*P[l],z+h-e),(*I[l],z+h),(*I[k],z+h)],'GD_Cloth',[C[k],C[l],C[l],C[k]])
        s.q([(*p,z+h) for p in I],'GD_Cloth',C); z+=h
    return z
def shoe(s,x,y,z,c,c2,a=0.,high=False):       # toe looks to -y
    k,t=math.cos(a),math.sin(a); T=lambda p:(x+p[0]*k-p[1]*t,y+p[0]*t+p[1]*k,z+p[2]); n=10
    S=[(-.14,.018,.030),(-.125,.036,.044),(-.08,.047,.058),(-.03,.045,.080),(.02,.038,.105 if not high else .15),(.06,.036,.108 if not high else .17),(.10,.038,.100 if not high else .17),(.13,.030,.090 if not high else .16),(.14,.018,.075)]
    for (y0,w0,h0),(y1,w1,h1) in zip(S,S[1:]):
        for i in range(n//2+1):
            f=lambda w,h,i:(-w*math.cos(math.pi*i/(n//2+1)),.02+(h-.02)*math.sin(math.pi*i/(n//2+1))**.7); A,B=f(w0,h0,i),f(w0,h0,i+1); C,D=f(w1,h1,i),f(w1,h1,i+1); u=pal(c); s.q([T((A[0],y0,A[1])),T((C[0],y1,C[1])),T((D[0],y1,D[1])),T((B[0],y0,B[1]))][::-1],'GD_Pal',[u[:2]]*4)
        W0,W1=w0+.004,w1+.004; u=pal(c2)[:2]; [s.q([T((q*W0,y0,0)),T((q*W1,y1,0)),T((q*W1,y1,.022)),T((q*W0,y0,.022))][::q],'GD_Pal',[u]*4) for q in(1,-1)]; s.q([T((-W0,y0,.022)),T((W0,y0,.022)),T((W1,y1,.022)),T((-W1,y1,.022))],'GD_Pal',[u]*4)
def ball(s,x,y,z,r,c,sq=1.,n=8): s.lathe(x,y,z,[(-r*sq*math.cos(math.pi*i/5),r*math.sin(math.pi*i/5) if 0<i<5 else 0.) for i in range(6)],'GD_Pal',pal(c),n,R.random()*3)
O={}
def mesh(fn): m=M(); fn(m); O[fn.__name__]=m; return fn
GR=[(0,),(7,0),(1,5),(1,),(4,),(2,),(5,),(6,),(3,)]
def wall_food(s,sets):
    frame(s,1.2,.42,2.2,[.12+k*.415 for k in range(5)])
    for k in range(5): row(s,-.56,.56,-.20,.12+k*.415,.385,sets[k],.34)
@mesh
def FU_WallShelf(s): wall_food(s,[(2,6),(0,),(1,5),(4,0),(7,)])
@mesh
def GD_WallFood(s): wall_food(s,[(6,),(2,),(5,1),(0,7),(4,)])
@mesh
def GD_WallTea(s): wall_food(s,[(0,),(7,),(7,5),(0,7),(1,)])
def gond(s,A,B):
    s.box(-.6,.6,-.02,.02,0,1.75,'FU_White'); s.box(-.6,.6,-.44,.44,0,.10,'FU_Dark'); s.box(-.6,.6,-.46,.46,.10,.13,'FU_Metal')
    for q,K in((-1,A),(1,B)):
        t=M()
        for k in range(4):
            z=.13+k*.415; d=.43-.045*k; t.box(-.6,.6,-d,-.02,z-.022,z,'FU_Metal') if k else None; t.box(-.6,.6,-d-.03,-d,z-.03,z+.008,'FU_White'); [t.box(x,x+.06,-d-.033,-d-.029,z-.026,z+.004,'GD_Pal',pal(R.choice((2,9,2,40)))) for x in np.arange(-.55,.5,.155)]; row(t,-.58,.58,-d+.01,z,.385,K[k],d-.05)
        for f,u,m in zip(t.f,t.uv,t.m): s.q([(p[0]*-q,p[1]*-q,p[2]) for p in (t.v[i] for i in f)],t.mats[m],u)
@mesh
def FU_Gondola(s): gond(s,[(2,6),(0,),(1,),(5,7)],[(0,),(4,),(7,),(1,5)])
@mesh
def GD_GondolaB(s): gond(s,[(2,),(2,),(1,),(1,)],[(6,),(6,),(7,),(5,)])
@mesh
def GD_GondolaC(s): gond(s,[(4,),(4,),(0,),(7,)],[(0,),(0,7),(5,),(7,)])
@mesh
def FU_Fridge(s):
    s.box(-.6,.6,-.35,.35,0,.18,'FU_Dark'); s.box(-.6,.6,.3,.35,.18,2.1,'FU_White'); s.box(-.6,.6,-.35,.35,2.0,2.2,'FU_White'); s.box(-.56,.56,-.356,-.35,2.04,2.17,'GD_Pal',pal(19)); [s.box(x,x+.03,-.35,.35,.18,2.0,'FU_White') for x in(-.6,.57)]; s.box(-.56,.56,-.33,-.30,1.96,1.99,'FU_LED'); [s.box(x,x+.012,-.33,-.31,.2,1.96,'FU_LED') for x in(-.568,.556)]
    for k,K in enumerate(((2,),(3,2),(3,),(1,2))): z=.2+k*.45; s.box(-.57,.57,-.29,.3,z-.018,z,'FU_Metal'); row(s,-.56,.56,-.27,z,.42,K,.5)
@mesh
def FU_Rack(s):
    for x in(-.7,.68): s.box(x,x+.025,-.012,.012,0,1.50,'FU_Metal'); s.box(x-.01,x+.035,-.28,.28,0,.03,'FU_Metal')
    s.box(-.7,.7,-.012,.012,1.48,1.505,'FU_Metal'); x=-.62
    while x<.62: k=R.choice(('shirt','shirt','coat','dress','pants')); garment(s,x,R.uniform(-.015,.015),1.42,k); x+=R.uniform(.052,.075)+(.03 if k=='coat' else 0)
@mesh
def FU_WallRack(s):
    s.box(-.6,.6,.17,.2,0,2.3,'FU_Wood'); s.box(-.6,.6,-.15,.2,2.0,2.04,'FU_WoodD'); s.box(-.58,.58,-.055,-.03,1.72,1.745,'FU_Metal'); s.box(-.6,.6,-.15,.2,.35,.38,'FU_WoodD'); s.box(-.6,.6,-.05,-.03,2.0,2.02,'FU_LED'); x=-.53
    while x<.55: k=R.choice(('shirt','shirt','coat','pants')); garment(s,x,-.04,1.66,k); x+=R.uniform(.055,.08)+(.03 if k=='coat' else 0)
    for i in range(4): folded(s,-.55+i*.285,-.31+i*.285,-.12,.15,2.04,R.randint(3,6)); folded(s,-.55+i*.285,-.31+i*.285,-.12,.15,.38,R.randint(3,5))
    for i in range(3): shoe(s,-.42+i*.36,.02,0,R.choice((12,13,24,25,8,20)),R.choice((8,13,28))); shoe(s,-.31+i*.36,.02,0,R.choice((12,13,24,25)),8)
def tab(s):
    s.box(-.8,.8,-.45,.45,.72,.76,'FU_Wood'); s.box(-.7,.7,-.38,.38,.22,.25,'FU_WoodD')
    for x in(-.75,.71):
        for y in(-.40,.36): s.box(x,x+.04,y,y+.04,0,.72,'FU_WoodD')
@mesh
def FU_Table(s):
    tab(s)
    for i in range(4):
        for j in range(2): x=-.72+i*.37; y=-.38+j*.40; folded(s,x,x+.29,y,y+.34,.76,R.randint(2,8))
    for i in range(3): folded(s,-.62+i*.42,-.30+i*.42,-.25,.12,.25,R.randint(3,7))
def crate(s,x,y,w,d,z,c):
    for a in((x,x+w,y,y+.012),(x,x+w,y+d-.012,y+d),(x,x+.012,y,y+d),(x+w-.012,x+w,y,y+d)):
        for q in(0,.055): s.box(*a,z+q,z+q+.045,'FU_Wood')
    s.box(x,x+w,y,y+d,z,z+.012,'FU_WoodD'); k,r,sq=c
    nx,ny=int(w/(2*r)),int(d/(2*r))
    for l in range(3):
        for i in range(nx-l%2):
            for j in range(ny-l%2):
                if l==2 and R.random()<.45: continue
                ball(s,x+(i+.5+.5*(l%2))*w/nx,y+(j+.5+.5*(l%2))*d/ny,z+.02+r*sq*(1+l*1.45)+R.uniform(0,.006),r*R.uniform(.92,1.03),R.choice(k),sq)
FR=[((0,0,5),.036,.92),((1,),.040,.95),((2,6),.036,1.15),((3,4),.036,.95),((0,40),.030,.95),((7,),.032,1.),((25,24),.038,.9),((5,49-49+5),.040,.95),((6,50-50+2),.034,1.),((4,),.030,1.6)]
@mesh
def FU_Stall(s):
    for x in(-1.0,.96):
        for y in(-.7,.66): s.box(x,x+.04,y,y+.04,0,2.3,'FU_Metal')
    s.box(-1.05,1.05,-.75,.75,2.3,2.33,'FU_Fabric'); s.q([(-1.05,-.95,2.05),(1.05,-.95,2.05),(1.05,-.75,2.3),(-1.05,-.75,2.3)],'FU_Fabric'); s.q([(-1.05,-.75,2.3),(1.05,-.75,2.3),(1.05,-.95,2.05),(-1.05,-.95,2.05)],'FU_Fabric')
    s.box(-1.,1.,-.62,.36,.70,.74,'FU_Wood'); s.box(-1.,1.,-.62,-.59,.12,.70,'FU_Wood'); s.box(-1.,1.,.3,.36,0,.9,'FU_WoodD'); f=FR[:]; R.shuffle(f)
    for i in range(5):
        for j in range(2): crate(s,-.98+i*.395,-.60+j*.47,.38,.45,.74+j*.05,f[(i*2+j)%len(f)])
@mesh
def GD_Produce(s):      # low island with fruit for the supermarket
    s.box(-1.,1.,-.5,.5,0,.66,'FU_WoodD'); s.box(-1.03,1.03,-.53,.53,.66,.70,'FU_Wood'); f=FR[:]; R.shuffle(f)
    for i in range(5):
        for j in range(2): crate(s,-.98+i*.395,-.50+j*.5,.38,.48,.70,f[(i*2+j)%len(f)])
@mesh
def GD_Shoes(s):
    Z=[.16+k*.36 for k in range(6)]; frame(s,1.2,.36,2.25,Z,'FU_Wood','FU_White',False); s.box(-.57,.57,-.16,-.14,2.22,2.24,'FU_LED')
    for k,z in enumerate(Z):
        for i in range(5):
            c=R.choice((12,13,14,24,25,8,20,21,0,23,35,39)); c2=R.choice((8,8,13,28,14)); h=R.random()<.3; x=-.45+i*.225
            if R.random()<.92: shoe(s,x-.052,-.02,z,c,c2,0,h); shoe(s,x+.052,-.02,z,c,c2,.05,h)
@mesh
def GD_Perfume(s):
    Z=[.75,1.05,1.35,1.65,1.95]; s.box(-.6,.6,-.2,.2,0,.72,'FU_White'); s.box(-.57,.57,-.205,-.2,.05,.68,'GD_Pal',pal(48)); s.box(-.6,.6,.17,.2,.72,2.3,'GD_Pal',pal(15)); s.box(-.6,.6,-.2,.2,2.25,2.3,'FU_White'); [s.box(x,x+.02,-.2,.2,.72,2.25,'FU_White') for x in(-.6,.58)]
    for z in Z:
        s.box(-.58,.58,-.18,.17,z-.02,z,'FU_White'); s.box(-.58,.58,.10,.12,z+.27,z+.28,'FU_LED'); x=-.54
        while x<.52:
            t=R.random(); c=R.choice((16,17,22,30,33,34,37,12,8,36,46)); w=R.uniform(.05,.075)
            if t<.45: s.box(x,x+w,-.12,-.12+w*.6,z,z+w*1.3,'GD_Pal',pal(c)); s.box(x+w*.35,x+w*.65,-.12+w*.15,-.12+w*.45,z+w*1.3,z+w*1.75,'GD_Pal',pal(R.choice((33,32,13))))
            elif t<.75: s.lathe(x+w/2,-.12+w/2,z,[(0,w*.42),(w*.9,w*.46),(w*1.1,w*.2)],'GD_Pal',pal(c),14); s.lathe(x+w/2,-.12+w/2,z+w*1.1,[(0,w*.24),(w*.5,w*.24)],'GD_Pal',pal(33),10)
            else: s.box(x,x+w,-.10,-.10+w*.7,z,z+w*1.9,'GD_Pal',pal(c)); s.box(x+w*.1,x+w*.9,-.1005,-.1,z+w*.8,z+w*1.2,'GD_Pal',pal(33))
            s.box(x,x+w,.02,.02+w*.7,z,z+w*1.9,'GD_Pal',pal(R.choice((16,8,12,30,48)))); x+=w+R.uniform(.015,.035)
@mesh
def GD_Toys(s):
    Z=[.12+k*.42 for k in range(5)]; frame(s,1.2,.42,2.2,Z,'GD_Pal' if False else 'FU_White','FU_White')
    for z in Z:
        x=-.5
        while x<.5:
            t=R.random(); c=R.randrange(40,47)
            if t<.35:        # bear
                b=R.choice((14,24,26,61,16)); ball(s,x+.05,-.05,z+.09,.075,b,1.1,10); ball(s,x+.05,-.07,z+.22,.058,b,.95,10); [ball(s,x+.05+q*.045,-.06,z+.27,.02,b) for q in(-1,1)]; [ball(s,x+.05+q*.075,-.09,z+.11,.028,b,1.3) for q in(-1,1)]; [ball(s,x+.05+q*.045,-.13,z+.035,.034,b) for q in(-1,1)]; ball(s,x+.05,-.12,z+.21,.022,27); [ball(s,x+.05+q*.02,-.122,z+.236,.007,13,1,6) for q in(-1,1)]; x+=.21
            elif t<.6: s.box(x,x+.26,-.15,.0,z,z+.19,'GD_Pal',pal(c)); s.box(x+.02,x+.24,-.152,-.15,z+.05,z+.15,'GD_Pal',pal(R.randrange(40,47))); x+=.29
            elif t<.8: ball(s,x+.09,-.06,z+.09,.09,c,1,14); x+=.21
            else:
                s.box(x,x+.20,-.13,-.03,z+.03,z+.075,'GD_Pal',pal(c)); s.box(x+.04,x+.15,-.12,-.04,z+.075,z+.12,'GD_Pal',pal(12))
                for a in(.04,.16):
                    for b in(-.135,-.03): 
                        for i in range(10): p,q=2*math.pi*i/10,2*math.pi*(i+1)/10; s.q([(x+a+.026*math.cos(p),b,z+.027+.026*math.sin(p)),(x+a+.026*math.cos(q),b,z+.027+.026*math.sin(q)),(x+a,b-.004,z+.027)][::1],'GD_Pal',[pal(13)[:2]]*3); s.q([(x+a+.026*math.cos(p),b+.02,z+.027+.026*math.sin(p)),(x+a+.026*math.cos(q),b+.02,z+.027+.026*math.sin(q)),(x+a+.026*math.cos(q),b,z+.027+.026*math.sin(q)),(x+a+.026*math.cos(p),b,z+.027+.026*math.sin(p))],'GD_Pal',[pal(13)[:2]]*4)
                x+=.24
def laptop(s,x,y,z,a=.0):
    c=R.choice((10,9,12)); s.box(x-.16,x+.16,y-.11,y+.11,z,z+.014,'GD_Pal',pal(c)); s.box(x-.14,x+.14,y-.03,y+.09,z+.0142,z+.0150,'GD_Pal',pal(13)); t=.32; h=.21; f=lambda q,v,o=0.:(x+q*.16,y+.11+v*h*math.sin(t)+o*math.cos(t),z+.012+v*h*math.cos(t)-o*math.sin(t))
    s.q([f(-1,0),f(1,0),f(1,1),f(-1,1)],'GD_Pal',[pal(13)[:2]]*4); s.q([f(-.95,.06,-.0015),f(.95,.06,-.0015),f(.95,.95,-.0015),f(-.95,.95,-.0015)],'FU_Screen',[(0,0),(1,0),(1,1),(0,1)]); s.q([f(1,0,.008),f(-1,0,.008),f(-1,1,.008),f(1,1,.008)],'GD_Pal',[pal(c)[:2]]*4); s.q([f(-1,1),f(1,1),f(1,1,.008),f(-1,1,.008)],'GD_Pal',[pal(c)[:2]]*4)
def phone(s,x,y,z):
    s.box(x-.04,x+.04,y-.03,y+.03,z,z+.02,'GD_Pal',pal(12)); t=.45; f=lambda q,v,o=0.:(x+q*.037,y-.01+v*.155*math.sin(t)+o*math.cos(t),z+.018+v*.155*math.cos(t)-o*math.sin(t)); c=pal(R.choice((13,9,20,33,22)))[:2]
    s.q([f(-1,0),f(1,0),f(1,1),f(-1,1)],'GD_Pal',[pal(13)[:2]]*4); s.q([f(-.92,.03,-.0008),f(.92,.03,-.0008),f(.92,.97,-.0008),f(-.92,.97,-.0008)],'FU_Screen',[(0,0),(1,0),(1,1),(0,1)]); s.q([f(1,0,.008),f(-1,0,.008),f(-1,1,.008),f(1,1,.008)],'GD_Pal',[c]*4)
    for a,b in((-1,0),(1,0)): s.q([f(a,0),f(a,1),f(a,1,.008),f(a,0,.008)][::1 if a<0 else -1],'GD_Pal',[c]*4)
    s.q([f(-1,1),f(1,1),f(1,1,.008),f(-1,1,.008)],'GD_Pal',[c]*4)
@mesh
def GD_TechTable(s):
    s.box(-.8,.8,-.45,.45,.80,.85,'FU_Wood'); s.box(-.7,.7,-.35,.35,0,.80,'FU_White'); [laptop(s,-.55+i*.55,-.18,.85) for i in range(3)]; [phone(s,-.66+i*.22,.24,.85) for i in range(7)]
@mesh
def GD_TechShelf(s):
    Z=[.12,.55,.98,1.41,1.80]; frame(s,1.2,.4,2.2,Z,'FU_Dark','FU_White'); s.box(-.56,.56,-.18,-.165,2.17,2.185,'FU_LED')
    for k,z in enumerate(Z):
        x=-.55
        while x<.45:
            w=R.uniform(.12,.3) if k<3 else R.uniform(.09,.16); h=R.uniform(.55,.9)*.36; c=R.choice((8,8,12,13,20,48,42)); d=R.uniform(.12,.25); s.box(x,x+w,-.17,-.17+d,z,z+h,'GD_Pal',pal(c)); s.box(x+w*.18,x+w*.82,-.1715,-.17,z+h*.3,z+h*.8,'GD_Pal',pal(R.choice((19,40,41,43,45,13) if c in(8,48) else (8,9,41,43)))); x+=w+.02
@mesh
def GD_Home(s):
    Z=[.12+k*.42 for k in range(5)]; frame(s,1.2,.4,2.2,Z,'FU_Wood','FU_White',False)
    for k,z in enumerate(Z):
        x=-.5
        while x<.5:
            t=R.random(); c=R.choice((8,49,50,51,28,21,18,57,3,35,48))
            if t<.3: n=R.randint(4,9); [s.lathe(x+.09,-.03,z+i*.012,[(0,.045),(.004,.05),(.016,.10)],'GD_Pal',pal(c),18) for i in range(n)]; x+=.23
            elif t<.6: s.lathe(x+.06,-.03,z,[(0,.03),(.03,.055),(.12,.06),(.19,.03),(.23,.038)],'GD_Pal',pal(c),16); x+=.15
            elif t<.85: 
                for i in range(2): s.lathe(x+.045+i*.10,-.05,z,[(0,.028),(.01,.036),(.09,.040)],'GD_Pal',pal(c),14); s.box(x+.045+i*.10+.036,x+.045+i*.10+.055,-.055,-.045,z+.025,z+.075,'GD_Pal',pal(c))
                x+=.22
            else: s.lathe(x+.10,-.03,z,[(0,.08),(.02,.10),(.13,.10)],'GD_Pal',pal(R.choice((32,10,12,0))),20); s.box(x+.19,x+.26,-.04,-.02,z+.09,z+.105,'FU_Dark'); s.lathe(x+.10,-.03,z+.13,[(0,.103),(.02,.09),(.03,.015),(.05,.018)],'GD_Pal',pal(32),20); x+=.28
@mesh
def GD_Bar(s):       # wall behind the tables of a cafe
    s.box(-.6,.6,.12,.2,0,2.4,'FU_WoodD'); s.box(-.6,.6,-.2,.2,0,.9,'FU_Wood'); s.box(-.62,.62,-.22,.2,.9,.94,'FU_Stone')
    for z in(1.35,1.72,2.08): s.box(-.6,.6,-.08,.12,z-.03,z,'FU_Wood'); s.box(-.58,.58,.10,.115,z-.045,z-.032,'FU_LED')
    s.box(-.45,-.05,-.12,.1,.94,1.30,'FU_Metal'); s.box(-.42,-.08,-.17,-.12,.96,1.0,'FU_Dark'); s.box(-.43,-.07,-.125,-.12,1.18,1.27,'FU_Dark'); [s.lathe(-.35+i*.2,-.15,1.05,[(0,.02),(.05,.03)],'FU_Metal',None,10) for i in range(2)]; [s.lathe(-.42+i*.085,.0,1.30,[(0,.025),(.06,.036)],'GD_Pal',pal(8),12) for i in range(5)]
    for i in range(4): s.lathe(.08+i*.14,.02,.94,[(0,.05),(.17,.05),(.19,.04)],'GD_Pal',pal(R.choice((28,24,27,30))),14); s.lathe(.08+i*.14,.02,1.13,[(0,.045),(.03,.045)],'GD_Pal',pal(12),14)
    for z in(1.35,1.72,2.08):
        x=-.54
        while x<.52:
            t=R.random()
            if t<.5: s.lathe(x+.035,.02,z,[(0,.03),(.01,.036),(.16,.036),(.21,.014),(.27,.013)],'GD_Pal',pal(R.choice((37,38,28,30,4,20,33))),12); x+=.085
            elif t<.8: s.lathe(x+.04,.02,z,[(0,.028),(.09,.038)],'GD_Pal',pal(8),12); x+=.095
            else: s.lathe(x+.05,.02,z,[(0,.035),(.09,.05)],'GD_Pal',pal(24),12); [ball(s,x+.05+R.uniform(-.04,.04),.02+R.uniform(-.04,.04),z+.13+R.uniform(0,.06),.035,R.choice((4,31,37)),1.) for _ in range(6)]; x+=.14
@mesh
def GD_Kitchen(s):    # open kitchen of fast food with the menu above
    s.box(-.62,.62,.10,.2,0,2.6,'FU_White'); s.box(-.62,.62,-.35,.1,.12,.88,'FU_Metal'); s.box(-.62,.62,-.38,.12,.88,.92,'FU_Metal'); s.box(-.62,.62,-.30,.1,0,.12,'FU_Dark')
    s.box(-.55,-.05,-.30,.05,.92,1.02,'FU_Dark'); [s.box(-.52+i*.055,-.50+i*.055,-.28,.03,1.02,1.03,'FU_Metal') for i in range(9)]; [s.lathe(-.42+i*.13,-.18+j*.15,1.03,[(0,.045),(.018,.045)],'GD_Pal',pal(R.choice((28,25,29))),14) for i in range(3) for j in range(2)]
    s.box(.08,.55,-.30,.05,.92,1.22,'FU_Metal'); s.box(.12,.51,-.305,-.30,.97,1.17,'FU_Dark'); s.box(.14,.49,-.308,-.305,1.13,1.15,'FU_LED')
    s.q([(-.62,-.40,1.75),(.62,-.40,1.75),(.62,.1,2.05),(-.62,.1,2.05)],'FU_Metal'); s.box(-.62,.62,-.42,-.40,1.60,1.75,'FU_Metal'); s.box(-.62,.62,-.40,.1,1.62,1.65,'FU_Dark')
    s.box(-.60,.60,.02,.10,2.08,2.56,'FU_Dark')
    for i in range(3):
        for j in range(2): u=cell(R.choice((0,4,7)),R.randrange(8)); x=-.57+i*.385; s.q([(x,.018,2.11+j*.22),(x+.36,.018,2.11+j*.22),(x+.36,.018,2.31+j*.22),(x,.018,2.31+j*.22)],'GD_Menu',[(u[0],u[1]),(u[2],u[1]),(u[2],u[3]),(u[0],u[3])])
@mesh
def GD_BookTable(s):
    tab(s)
    for i in range(5):
        for j in range(3):
            x=-.70+i*.29; y=-.38+j*.27; z=.76
            for _ in range(R.randint(1,7)): h=R.uniform(.015,.035); a=R.uniform(-.12,.12); c=pal(R.choice((0,19,20,5,37,41,43,15,29,8,12))); s.box(x,x+.17,y,y+.23,z,z+h,'GD_Pal',c,a); z+=h
            s.box(x+.02,x+.15,y+.13,y+.18,z,z+.0008,'GD_Pal',pal(33 if R.random()<.5 else 8),a)
if __name__=='__main__':
    print({k:len(m.f) for k,m in O.items()}); pickle.dump({k:m.dump() for k,m in O.items()},open('goods.pkl','wb'))
