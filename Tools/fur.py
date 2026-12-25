# Furniture, shop fittings and Tashkent landmarks. Own models. +X width, -Y front, Z up, metres
import bpy,sys,os,math,random
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import kit
N=['FU_White','FU_Wood','FU_WoodD','FU_Fabric','FU_Metal','FU_Dark','FU_Screen','FU_Goods','FU_LED','FU_Glass','FU_Skin','FU_Stone','FU_Water','FU_Planet','LM_White','LM_Blue','LM_Conc','LM_Window','LM_Gold','LM_Red']
W,WO,WD,FA,ME,DK,SC,GO,LE,GL,SK,ST,WA,PL,LW,LB,LC,LG,LY,LR=range(20)
R=random.Random(1); F={}
def m(fn): F[fn.__name__]=fn; return fn
def g(s,x0,x1,y0,y1,z0,z1,mat=GO):      # one product: a constant uv gives it one colour in the shader
    i=len(s.f); s.box(x0,x1,y0,y1,z0,z1,mat,'d'); u=(R.random(),R.random())
    for k in range(i,len(s.f)): s.uv[k]=[u]*4
def row(s,x0,x1,y0,y1,z,h,w=(.05,.13),fill=.93):
    x=x0
    while x<x1-w[0]:
        a=min(R.uniform(*w),x1-x); 
        if R.random()<fill: hh=h*R.uniform(.62,1); g(s,x+.004,x+a-.004,y0+R.uniform(0,.03),y1,z,z+hh)
        x+=a
def shelf(s,W_,D,H,n,back=True,mat=ME):
    for x in(-W_/2,W_/2-.03): s.box(x,x+.03,-D/2,D/2,0,H,mat)
    if back: s.box(-W_/2,W_/2,D/2-.02,D/2,0,H,W)
    for k in range(n): z=.12+k*(H-.12)/n; s.box(-W_/2,W_/2,-D/2,D/2,z-.025,z,mat); row(s,-W_/2+.03,W_/2-.03,-D/2+.02,D/2-.05,z,(H-.12)/n*.80)
@m
def FU_WallShelf(s): shelf(s,1.2,.4,2.2,5)
@m
def FU_Gondola(s):
    s.box(-.6,.6,-.02,.02,0,1.7,W); s.box(-.6,.6,-.42,.42,0,.12,ME)
    for q in(-1,1):
        for k in range(4): z=.12+k*.40; d=.40-.05*k; s.box(-.6,.6,min(0,q*d),max(0,q*d),z-.02,z,ME); y=sorted((q*.05,q*(d-.03))); row(s,-.58,.58,y[0],y[1],z,.30)
    for x in(-.6,.575): s.box(x,x+.025,-.42,.42,.1,.14,ME)
@m
def FU_WallRack(s):
    s.box(-.6,.6,.17,.2,0,2.3,WO); s.box(-.6,.6,-.15,.2,2.0,2.04,WD); s.cyl(0,0,0,0,.001,ME,3); s.box(-.58,.58,-.02,.01,1.70,1.73,ME); s.box(-.6,.6,-.15,.2,.35,.38,WD)
    x=-.55
    while x<.55: w=R.uniform(.035,.07); g(s,x,x+w-.006,-.20,.14,.78+R.uniform(0,.25),1.68); x+=w
    row(s,-.55,.55,-.1,.15,2.04,.22,(.2,.3)); row(s,-.55,.55,-.12,.14,.38,.16,(.13,.2)); row(s,-.55,.55,-.12,.14,.0,.14,(.2,.3))
@m
def FU_Rack(s):
    for x in(-.7,.68): s.box(x,x+.025,-.012,.012,0,1.45,ME); s.box(x-.01,x+.035,-.28,.28,0,.03,ME)
    s.box(-.7,.7,-.012,.012,1.43,1.455,ME); x=-.66
    while x<.64: w=R.uniform(.03,.06); a=R.uniform(-.02,.02); g(s,x,x+w-.006,-.22+a,.22+a,.55+R.uniform(0,.25),1.38); x+=w
@m
def FU_Table(s):
    s.box(-.8,.8,-.45,.45,.72,.76,WO)
    for x in(-.75,.71):
        for y in(-.40,.36): s.box(x,x+.04,y,y+.04,0,.72,WD)
    s.box(-.7,.7,-.38,.38,.22,.25,WD)
    for i in range(4):
        for j in range(2): x=-.62+i*.33; y=-.34+j*.38; h=R.uniform(.05,.16); g(s,x,x+.26,y,y+.28,.76,.76+h)
    row(s,-.6,.6,-.25,.25,.25,.22,(.2,.32),.8)
@m
def FU_Counter(s): s.box(-.8,.8,-.3,.3,.08,1.0,WD); s.box(-.84,.84,-.36,.34,1.0,1.05,ST); s.box(-.78,.78,-.26,.26,0,.08,DK); s.box(-.8,.8,-.306,-.30,.12,.14,LE); s.box(-.35,-.0,-.02,.03,1.12,1.36,DK); s.box(-.34,-.01,.03,.034,1.13,1.35,SC); s.box(-.2,-.15,-.0,.05,1.05,1.14,DK); g(s,.3,.55,-.15,.1,1.05,1.12); g(s,.6,.72,-.1,.05,1.05,1.25)
@m
def FU_Bookcase(s): shelf(s,1.2,.34,2.3,6,mat=WO)
@m
def FU_ScreenWall(s): s.box(-1.15,1.15,.05,.2,0,2.5,DK); [ (s.box(x-.5,x+.5,.0,.05,z,z+.6,DK),s.pane(x-.48,x+.48,z+.02,z+.58,-.002,SC)) for x in(-.55,.55) for z in(.85,1.6)]; s.box(-1.15,1.15,-.3,.05,0,.5,W)
@m
def FU_Fridge(s): s.box(-.6,.6,-.35,.35,0,.18,DK); s.box(-.6,.6,.3,.35,.18,2.1,W); s.box(-.6,.6,-.35,.35,2.0,2.15,W); [s.box(x,x+.03,-.35,.35,.18,2.0,W) for x in(-.6,.57)]; [(s.box(-.57,.57,-.28,.3,.18+k*.45,.2+k*.45,ME),row(s,-.56,.56,-.24,.2,.2+k*.45,.33,(.07,.1))) for k in range(4)]; s.box(-.56,.56,-.33,-.31,1.96,1.99,LE)
@m
def FU_Stall(s):
    for x in(-1.0,.96):
        for y in(-.7,.66): s.box(x,x+.04,y,y+.04,0,2.3,ME)
    s.box(-1.05,1.05,-.75,.75,2.3,2.33,FA); s.quad([(-1.05,-.75,2.3),(1.05,-.75,2.3),(1.05,-.95,2.05),(-1.05,-.95,2.05)],FA); s.quad([(-1.05,-.95,2.05),(1.05,-.95,2.05),(1.05,-.75,2.3),(-1.05,-.75,2.3)],FA)
    s.box(-1.,1.,-.6,.3,.72,.76,WO); s.box(-1.,1.,-.6,-.57,.3,.72,WO)
    for i in range(6):
        x=-.96+i*.325; s.box(x,x+.30,-.56,.24,.76,.86,WO); c=(R.random(),R.random())
        for _ in range(26):
            a,b=R.uniform(x+.04,x+.26),R.uniform(-.5,.18); r=R.uniform(.03,.042); z=.86+R.uniform(0,.06); k=len(s.f); s.cyl(a,b,z-r,z,r*.8,GO,6,r); s.cyl(a,b,z,z+r,r,GO,6,r*.45)
            for q in range(k,len(s.f)): s.uv[q]=[c]*len(s.f[q])
@m
def FU_Mannequin(s): s.cyl(0,0,0,.02,.18,ME); [(s.cyl(x,0,.06,.50,.045,DK,10,.06),s.cyl(x,0,.50,.92,.065,DK,10,.085)) for x in(-.09,.09)]; s.cyl(0,0,.88,1.12,.155,FA,14,.13); s.cyl(0,0,1.12,1.42,.13,FA,14,.18); s.cyl(0,0,1.42,1.50,.18,FA,14,.06); s.cyl(0,0,1.50,1.56,.045,W,10); s.cyl(0,0,1.56,1.66,.065,W,12,.095); s.cyl(0,0,1.66,1.80,.095,W,12,.05); [s.cyl(x,0,.86,1.44,.036,FA,8,.052) for x in(-.215,.215)]
@m
def FU_Panel(s): s.box(-.6,.6,-.3,.3,-.02,.03,ME); s.box(-.56,.56,-.26,.26,-.026,-.02,LE)
@m
def FU_Bench(s): s.box(-.9,.9,-.25,.25,.40,.47,WO); [s.box(x,x+.08,-.22,.22,0,.4,DK) for x in(-.7,.62)]
@m
def FU_Fountain(s): s.cyl(0,0,0,.45,3.4,ST,48); s.cyl(0,0,.45,.47,3.1,WA,48); s.cyl(0,0,.4,1.1,.35,ST,24,.25); s.cyl(0,0,1.1,1.2,1.2,ST,36); s.cyl(0,0,1.2,1.21,1.1,WA,36); s.cyl(0,0,1.2,1.7,.12,ST,16); s.cyl(0,0,1.7,1.78,.55,ST,24); s.cyl(0,0,1.78,1.79,.5,WA,24)
@m
def FU_Carpet(s): s.box(-1.25,1.25,-.85,.85,0,.012,FA)
@m
def FU_Kitchen(s):
    s.box(-1.2,1.2,-.3,.3,.1,.86,W); s.box(-1.22,1.22,-.33,.3,.86,.9,ST); s.box(-1.2,1.2,-.05,.3,1.5,2.15,W); s.box(-1.2,1.2,-.26,.28,0,.1,DK); s.box(-1.9,-1.24,-.32,.3,0,1.85,ME); s.box(-1.89,-1.25,-.335,-.32,.72,.73,DK)
    for x in(-.6,0,.6): s.box(x-.004,x+.004,-.304,-.29,.12,.84,DK); s.box(x-.004,x+.004,-.054,-.04,1.52,2.13,DK)
    s.box(-1.1,-.55,-.25,.2,.9,.91,DK); s.box(.3,.8,-.22,.15,.895,.905,ME); s.cyl(.55,.2,.9,1.2,.015,ME,8); s.box(.54,.56,.0,.2,1.18,1.2,ME); row(s,-.4,.2,-.0,.2,.9,.25,(.08,.12),.7)
@m
def HM_Sofa(s): s.box(-1.05,1.05,-.45,.45,.12,.42,FA); s.box(-1.05,1.05,.22,.45,.42,.86,FA); [s.box(x,x+.2,-.45,.45,.12,.62,FA) for x in(-1.05,.85)]; [s.box(x+.01,x+.83,-.46,.22,.42,.52,FA) for x in(-.85,-.0)]; [s.box(x,x+.4,.08,.24,.52,.86,GO) for x in(-.78,.38)]; [s.box(x,x+.05,y,y+.05,0,.12,WD) for x in(-1,.95) for y in(-.4,.35)]
@m
def HM_CoffeeTable(s): s.box(-.5,.5,-.28,.28,.38,.42,WD); [s.box(x,x+.04,y,y+.04,0,.38,WD) for x in(-.47,.43) for y in(-.25,.21)]; g(s,-.3,-.1,-.1,.1,.42,.45); s.cyl(.2,0,.42,.52,.035,W,12,.05)
@m
def HM_TV(s): s.box(-.8,.8,-.2,.2,0,.45,WO); s.box(-.62,.62,.0,.05,.52,1.24,DK); s.pane(-.60,.60,.54,1.22,-.003,SC); s.box(-.2,.2,-.08,.1,.45,.52,DK)
@m
def HM_Shelf(s): shelf(s,.9,.3,1.9,5,mat=WO)
@m
def HM_Bed(s): s.box(-.85,.85,-1.0,1.0,.12,.30,WD); s.box(-.82,.82,-.98,.96,.30,.50,W); s.box(-.84,.84,-1.0,.40,.36,.55,FA); [s.box(x,x+.62,.52,.92,.50,.62,W) for x in(-.7,.08)]; s.box(-.88,.88,.96,1.04,0,1.05,WD); [(s.box(x,x+.42,.6,1.0,0,.45,WO),s.cyl(x+.21,.8,.45,.62,.03,ME,8),s.cyl(x+.21,.8,.6,.8,.12,LE,14,.08)) for x in(-1.36,.94)]
@m
def HM_Cabinet(s): s.box(-.75,.75,-.29,.29,0,2.1,WO); [s.box(x-.004,x+.004,-.294,-.28,.04,2.06,DK) for x in(-.25,.25)]; [s.box(x-.01,x+.01,-.32,-.29,.95,1.15,ME) for x in(-.3,.2,.3)]
@m
def HM_Table(s): s.box(-.5,.5,-.4,.4,.72,.76,WO); [s.box(x,x+.05,y,y+.05,0,.72,WD) for x in(-.47,.42) for y in(-.37,.32)]; s.cyl(0,0,.76,.80,.10,W,16,.14); s.cyl(.25,.15,.76,.85,.03,W,10,.04)
@m
def HM_Chair(s): s.box(-.21,.21,-.21,.21,.43,.47,FA); [s.box(x,x+.035,y,y+.035,0,.43,WD) for x in(-.2,.165) for y in(-.2,.165)]; [s.box(x,x+.035,.17,.205,.43,.92,WD) for x in(-.2,.165)]; s.box(-.2,.2,.175,.2,.70,.90,WD)
def ball(s,r,mat,n=24,k=14):
    i=len(s.v)
    for a in range(k+1): t=math.pi*a/k; s.v+=[(r*math.sin(t)*math.cos(2*math.pi*b/n),r*math.sin(t)*math.sin(2*math.pi*b/n),r*math.cos(t)) for b in range(n)]
    for a in range(k):
        for b in range(n): s.f.append((i+a*n+b,i+(a+1)*n+b,i+(a+1)*n+(b+1)%n,i+a*n+(b+1)%n)); s.m.append(mat); s.uv.append([(b/n,1-a/k),(b/n,1-(a+1)/k),((b+1)/n,1-(a+1)/k),((b+1)/n,1-a/k)])
F['FU_Sun']=lambda s:ball(s,1,LE)
for q in range(1,9): F['FU_P%d'%q]=(lambda q:lambda s:(ball(s,1,PL),[s.cyl(0,0,-.01,.01,2.0,ST,40,2.0)] if q==6 else None))(q)
# ------------- landmarks (built from public knowledge of their shapes)
def ringwall(s,r0,z0,r1,z1,mat,n=32,x=0,y=0):
    i=len(s.v)
    for r,z in((r0,z0),(r1,z1)): s.v+=[(x+r*math.cos(2*math.pi*k/n),y+r*math.sin(2*math.pi*k/n),z) for k in range(n)]
    for k in range(n): s.f.append((i+k,i+(k+1)%n,i+n+(k+1)%n,i+n+k)); s.m.append(mat); s.uv.append([(k,z0/3.3),(k+1,z0/3.3),(k+1,z1/3.3),(k,z1/3.3)])
def dome(s,r,z,h,mat,x=0,y=0,n=40,k=10,ribs=None,point=1.0):
    P=[(r*math.cos(t*math.pi/2/k)**point,z+h*math.sin(t*math.pi/2/k)) for t in range(k+1)]
    for (a,b),(c,d) in zip(P,P[1:]): ringwall(s,a,b,max(c,.02),d,mat,n,x,y)
@m
def LM_TVTower(s):     # three slanted legs, shaft, restaurant, antenna; 375 m
    for q in range(3):
        a=2*math.pi*q/3+.3; n=10
        for k in range(n):
            t0,t1=k/n,(k+1)/n; f=lambda t:(46*(1-t)**1.15+4.5*t,t*93); (r0,z0),(r1,z1)=f(t0),f(t1); w0,w1=3.4-1.6*t0,3.4-1.6*t1; c,d=math.cos(a),math.sin(a); i=len(s.v)
            for r,z,w in((r0,z0,w0),(r1,z1,w1)): s.v+=[(c*(r+u*w)-d*v*w,d*(r+u*w)+c*v*w,z) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))]
            for j in range(4): s.f.append((i+j,i+(j+1)%4,i+4+(j+1)%4,i+4+j)); s.m.append(LW); s.uv.append(None)
    P=[(7.5,0),(5.5,40),(4.6,93),(4.4,97),(8.5,100),(8.8,112),(6,115),(4.0,117),(3.8,150),(3.6,216),(5.2,218),(5.2,224),(3,226),(2.6,250),(1.8,252),(1.7,300),(1.0,302),(.9,340),(.45,342),(.35,375)]
    for (a,b),(c,d) in zip(P,P[1:]): ringwall(s,a,b,c,d,LG if b in(100,218) else (LR if b>=252 and int(b)%4==0 else LW),24)
    s.cyl(0,0,0,9,30,LC,40); ringwall(s,29,1.5,29,7.5,LG,40)
@m
def LM_Chorsu(s):      # big turquoise bazaar dome on a round hall
    ringwall(s,46,0,46,7,LW,64); [s.box(46*math.cos(a)-.6,46*math.cos(a)+.6,46*math.sin(a)-.6,46*math.sin(a)+.6,0,8,LY) for a in [2*math.pi*k/32 for k in range(32)]]; ringwall(s,46.5,7,43,9.5,LB,64); dome(s,43,9.5,19,LB,n=64,k=12); ringwall(s,5,28.2,5,31,LW,24); dome(s,5.2,31,4,LB,n=24,k=6)
    for k in range(32): a=2*math.pi*k/32; [s.box((43*math.cos(t))*math.cos(a)-.25,(43*math.cos(t))*math.cos(a)+.25,(43*math.cos(t))*math.sin(a)-.25,(43*math.cos(t))*math.sin(a)+.25,9.5+19*math.sin(t)-.6,9.5+19*math.sin(t)+.35,LW) for t in [j*math.pi/2/11 for j in range(10)]]
@m
def LM_Minor(s):       # white mosque with a blue dome and two slim minarets
    s.box(-32,32,-24,24,0,1.2,LW); s.box(-24,24,-18,18,1.2,13,LW); s.box(-7,7,-21,-17,1.2,19,LW); s.box(-4.2,4.2,-21.15,-20.9,1.2,15,LB); ringwall(s,11.5,13,11.5,18.5,LG,32); ringwall(s,12,18.5,12,19.4,LB,32); dome(s,12,19.4,14,LB,n=40,k=12,point=.8); s.cyl(0,0,33,36,.12,LY,8)
    for x in range(-22,23,4): s.box(x-.35,x+.35,-23.4,-22.7,1.2,9.4,LW)
    s.box(-24,24,-24,-18,9.4,10.2,LW)
    for x in(-29,29):
        for a,b,c,d in((1.9,0,1.5,30),(2.3,30,2.3,31),(1.4,31,1.3,39),(1.8,39,1.8,39.6)): ringwall(s,a,b,c,d,LW,18,x,-21)
        dome(s,1.5,39.6,3.4,LB,x,-21,18,6)
@m
def LM_HotelUz(s):     # 17 storeys, concave open-book plan with a lattice front
    n=40
    for side in(-1,1):
        for f in range(17):
            z=6+f*3.3
            for k in range(n//2):
                a,b=side*k*2.6,side*(k+1)*2.6; ya,yb=7*(abs(a)/52)**1.6,7*(abs(b)/52)**1.6; p,q=((a,ya),(b,yb)) if a<b else ((b,yb),(a,ya))
                s.quad([(*p,z),(*q,z),(*q,z+3.3),(*p,z+3.3)],LG,[(0,0),(1,0),(1,1),(0,1)]); m_=((p[0]+q[0])/2,(p[1]+q[1])/2)
                i=len(s.v); s.v+=[(p[0],p[1]-.9,z),(p[0]+.35,p[1]-.9,z),(m_[0]+.2,m_[1]-.9,z+1.65),(m_[0]-.2,m_[1]-.9,z+1.65),(p[0]+.35,p[1]-.9,z+3.3),(p[0],p[1]-.9,z+3.3),(q[0]-.35,q[1]-.9,z),(q[0],q[1]-.9,z),(q[0]-.35,q[1]-.9,z+3.3),(q[0],q[1]-.9,z+3.3)]
                for fc in((0,1,2,3),(3,2,4,5),(6,7,2,3),(3,2,9,8)): s.f.append(tuple(i+j for j in fc)); s.m.append(LW); s.uv.append(None)
    B=[(-52,7),(-26,2.3),(0,0),(26,2.3),(52,7),(52,22),(-52,22)]
    for a,b in zip(B[4:],B[5:]+B[:1]): s.quad([(*a,0),(*b,0),(*b,62.1),(*a,62.1)],LC)
    s.quad([(*p,62.1) for p in B],LC); s.box(-58,58,-12,26,0,5.2,LC); s.box(-50,50,-12.3,-12,.4,4.6,LG)
@m
def LM_Arch(s):        # colonnade of the central square
    for k in range(17): x=(k-8)*7.2; s.box(x-.8,x+.8,-.8,.8,0,14,LW); s.box(x-1.1,x+1.1,-1.1,1.1,14,14.8,LW)
    s.box(-59.5,59.5,-2,2,14.8,17.2,LW); s.box(-8,8,-2.4,2.4,17.2,19,LW); s.cyl(0,0,19,22,.9,LY,16,.5)
@m
def FU_Seat(s):       # cinema seat
    s.box(-.26,.26,-.28,.22,.38,.52,FA); s.box(-.26,.26,.16,.30,.45,1.12,FA); s.box(-.20,.20,.14,.30,1.05,1.22,FA)
    for x in(-.31,.25): s.box(x,x+.06,-.26,.26,.56,.62,DK); s.box(x+.01,x+.05,-.05,.20,0,.56,DK)
def make(only=None):
    kit.NAMES[:]=N; O=[]
    for k,fn in F.items():
        if only and k not in only: continue
        o=kit.build(k,fn,0 if k.startswith('LM_') or k in('FU_Stall','FU_Gondola','FU_WallShelf','FU_Rack','FU_WallRack','FU_Bookcase','FU_Fridge','HM_Shelf') else (.02 if k in('HM_Sofa','HM_Bed') else .006)); O.append(o)
        if k in('HM_Sofa','HM_Bed'): o.modifiers['B'].segments=3
        if k.startswith(('LM_TV','LM_Ch','LM_Mi','FU_P','FU_Sun','FU_Man')):
            for p in o.data.polygons: p.use_smooth=True
    return O
