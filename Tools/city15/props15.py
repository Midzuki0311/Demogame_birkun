# yard things of Tashkent: garages, swings, tapchans, gas pipes, fences, haystacks, reeds... slot -> triangles
import numpy as np,math,random
G={}
class P:
    def __init__(s,n): s.r={}; G[n]=s.r
    def tri(s,m,V): s.r.setdefault(m,[]).append(np.array(V,np.float32).reshape(-1,3))
    def quad(s,m,a,b,c,d,two=False):
        s.tri(m,[a,b,c,a,c,d]); 
        if two: s.tri(m,[c,b,a,d,c,a])
    def box(s,m,c,h,rz=0,ry=0,rx=0):
        X=np.array([(x,y,z) for z in(-1,1) for x,y in((-1,-1),(1,-1),(1,1),(-1,1))],float)*np.array(h)/2
        for a,(i,j) in((rx,(1,2)),(ry,(2,0)),(rz,(0,1))):
            if a: q=X.copy(); X[:,i]=q[:,i]*math.cos(a)-q[:,j]*math.sin(a); X[:,j]=q[:,i]*math.sin(a)+q[:,j]*math.cos(a)
        X+=np.array(c)
        for f in((4,5,6,7),(3,2,1,0),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)): s.quad(m,*[X[i] for i in f])
    def tube(s,m,a,b,r,n=8,r2=None,cap=True):
        a,b=np.array(a,float),np.array(b,float); d=b-a; d/=np.linalg.norm(d); u=np.cross(d,(0,0,1) if abs(d[2])<.9 else (1,0,0)); u/=np.linalg.norm(u); v=np.cross(d,u); r2=r if r2 is None else r2
        A=[a+(u*math.cos(t)+v*math.sin(t))*r for t in np.arange(n)*2*math.pi/n]; B=[b+(u*math.cos(t)+v*math.sin(t))*r2 for t in np.arange(n)*2*math.pi/n]
        for i in range(n):
            j=(i+1)%n; s.quad(m,A[i],A[j],B[j],B[i])
            if cap: s.tri(m,[b,B[i],B[j]]); s.tri(m,[a,A[j],A[i]])
R=random.Random(4)
# iron garage: corrugated walls, two-leaf gate
for k in range(3):
    p=P('YD_Garage_%d'%k); m='YD_Iron%d'%k; p.box(m,(0,0,1.15),(3.1,6,2.3)); p.box('YD_Rust',(0,0,2.36),(3.35,6.3,.09)); 
    for sx in(-1,1):
        p.box('YD_Rust' if k==1 else m,(sx*.68,-3.03,1.12),(1.3,.06,2.1)); p.box('YD_Dark',(sx*.68,-3.07,1.75),(1.2,.04,.05)); p.box('YD_Dark',(sx*.68,-3.07,.45),(1.2,.04,.05)); p.tube('YD_Dark',(sx*1.31,-3.08,.5),(sx*1.31,-3.08,.72),.035)
    p.box('YD_Dark',(.06,-3.09,1.1),(.14,.05,.1)); [p.box(m,(sx*1.57,y,1.15),(.05,.09,2.28)) for sx in(-1,1) for y in np.arange(-2.7,2.9,.6)]
p=P('YD_Swing'); 
for x in(-1.7,1.7):
    for y in(-.9,.9): p.tube('YD_Blue',(x,y,0),(x*.95,0,2.3),.035)
p.tube('YD_Red',(-1.65,0,2.3),(1.65,0,2.3),.035)
for x,t in((-.7,.0),(.7,.28)):
    for q in(-.2,.2): p.tube('YD_Dark',(x+q,0,2.28),(x+q,t,.55),.011,5)
    p.box('YD_Wood',(x,t,.53),(.5,.22,.04))
p=P('YD_Slide'); p.box('YD_Yellow',(0,0,1.6),(.75,.9,.05)); 
for x in(-.36,.36):
    for y in(-.42,.42): p.tube('YD_Blue',(x,y,0),(x,y,2.35),.03)
    p.box('YD_Red',(x*1.0,1.75,.93),(.05,2.95,.22),rx=-.50)
p.quad('YD_Steel',(-.34,.42,1.58),(.34,.42,1.58),(.34,3.05,.18),(-.34,3.05,.18),True); p.box('YD_Red',(0,0,2.38),(.95,1.1,.05))
for i in range(6): p.tube('YD_Steel',(-.32,-.45-.1*(5-i)*.9,.25+i*.25),(.32,-.45-.1*(5-i)*.9,.25+i*.25),.018,6)
p=P('YD_Carpet'); [p.tube('YD_Blue',(x,0,0),(x,0,1.9),.03) for x in(-1.4,1.4)]; p.tube('YD_Blue',(-1.4,0,1.9),(1.4,0,1.9),.03); p.box('YD_CarpetA',(-.35,-.035,1.25),(1.5,.02,1.3)); p.box('YD_CarpetA',(-.35,.035,1.4),(1.5,.02,1.0)); p.box('YD_CarpetB',(-.35,-.049,1.25),(1.1,.012,.9))
p=P('YD_Line')
for x in(-2.6,2.6): p.tube('YD_Rust',(x,0,0),(x,0,2.05),.035); p.tube('YD_Rust',(x,-.55,2.0),(x,.55,2.0),.022,6)
for y in(-.5,0,.5): p.tube('YD_Dark',(-2.6,y,2.0),(2.6,y,1.96),.006,4)
for y,x,w,h,m in((-.5,-1.6,1.5,1.35,'YD_White'),(-.5,.3,.8,.8,'YD_Red'),(0,-.9,1.1,.9,'YD_Blue'),(0,1.2,1.7,1.45,'YD_White'),(.5,-1.9,.6,.85,'YD_Yellow'),(.5,-.6,.7,.9,'YD_White'),(.5,1.5,.9,.7,'YD_CarpetA')):
    n=6; X=np.linspace(x-w/2,x+w/2,n+1); Z=[.05*math.sin(i*1.9+x) for i in range(n+1)]
    for i in range(n): p.quad(m,(X[i],y+Z[i]*1.6,1.97-h),(X[i+1],y+Z[i+1]*1.6,1.97-h),(X[i+1],y,1.97),(X[i],y,1.97),True)
# tapchan: the wide bed everybody sits on
p=P('YD_Tapchan'); p.box('YD_Wood',(0,0,.5),(2.4,2.1,.07))
for x in(-1.12,1.12):
    for y in(-.97,.97): p.box('YD_WoodD',(x,y,.45),(.1,.1,.9))
for y in(.97,): p.box('YD_WoodD',(0,y,.9),(2.3,.06,.08)); [p.box('YD_WoodD',(x,y,.7),(.04,.04,.36)) for x in np.arange(-1,1.1,.2)]
for x in(-1.12,1.12): p.box('YD_WoodD',(x,0,.9),(.06,1.95,.08)); [p.box('YD_WoodD',(x,y,.7),(.04,.04,.36)) for y in np.arange(-.8,.9,.2)]
p.box('YD_CarpetA',(0,.1,.55),(2.1,1.7,.04)); p.box('YD_CarpetB',(0,.62,.6),(2.0,.55,.07)); p.box('YD_CarpetB',(-.8,-.1,.6),(.5,1.4,.07)); p.box('YD_Wood',(.25,-.1,.72),(.8,.8,.05)); [p.box('YD_WoodD',(.25+a*.32,-.1+b*.32,.64),(.05,.05,.15)) for a in(-1,1) for b in(-1,1)]
p.tube('YD_White',(.2,-.05,.745),(.2,-.05,.86),.07,8,.05)
# yellow gas pipe over the fences, and its gate over a passage
p=P('YD_Gas'); p.tube('YD_Yellow',(-3,0,2.25),(3,0,2.25),.045); p.tube('YD_Yellow',(0,0,0),(0,0,2.22),.03,6)
p=P('YD_GasGate'); [p.tube('YD_Yellow',(x,0,0),(x,0,3.9),.045) for x in(-2.6,2.6)]; p.tube('YD_Yellow',(-2.6,0,3.9),(2.6,0,3.9),.045)
# concrete fence panel with rhombs
p=P('YD_Fence'); p.box('YD_Conc',(0,0,1.15),(2.96,.09,2.1)); [p.box('YD_Conc',(x,0,1.18),(.16,.2,2.36)) for x in(-1.5,)]; p.box('YD_Conc',(0,0,.08),(2.96,.4,.2))
for i in range(6):
    for j in range(4):
        x,z=-1.18+i*.47,.45+j*.47; c=(x,-.10,z); e=[(x-.2,-.046,z),(x,-.046,z-.2),(x+.2,-.046,z),(x,-.046,z+.2)]
        for a,b in zip(e,e[1:]+e[:1]): p.tri('YD_Conc',[a,b,c]); f=lambda q:(q[0],-q[1],q[2]); p.tri('YD_Conc',[f(b),f(a),f(c)])
p=P('YD_Wire'); [p.tube('YD_Rust',(x,0,0),(x,0,1.8),.03,6) for x in(-1.5,1.5)]
for i in range(16): p.tube('YD_Steel',(-1.5,0,.1+i*.105),(1.5,0,.1+i*.105),.004,3,cap=False)
for i in range(28): p.tube('YD_Steel',(-1.5+i*.108,0,.08),(-1.5+i*.108,0,1.72),.004,3,cap=False)
def blades(p,n,r,h,w,ms,lean=.35,seg=3):
    for i in range(n):
        a=R.random()*6.283; d=r*math.sqrt(R.random()); x,y=d*math.cos(a),d*math.sin(a); H=h*R.uniform(.55,1.1); q=R.random()*6.283; l=lean*H*R.uniform(.3,1.2); dx,dy=math.cos(q),math.sin(q); W=w*R.uniform(.7,1.2); m=R.choice(ms); pr=None
        for k in range(seg+1):
            t=k/seg; c=(x+dx*l*t*t,y+dy*l*t*t,H*(t-.12*t*t)); g=W*(1-t)**.7/2; a_,b_=(c[0]-dy*g,c[1]+dx*g,c[2]),(c[0]+dy*g,c[1]-dx*g,c[2])
            if pr:
                if k<seg: p.quad(m,pr[0],pr[1],b_,a_,True)
                else: p.tri(m,[pr[0],pr[1],c]); p.tri(m,[c,pr[1],pr[0]])
            pr=(a_,b_)
for k in range(3):
    p=P('YD_Reed_%d'%k); blades(p,46,.55+.15*k,2.1+.25*k,.045,['YD_Reed','YD_Reed','YD_ReedDry'],.28)
    for i in range(9): a=R.random()*6.28; d=.5*R.random(); x,y=d*math.cos(a),d*math.sin(a); h=1.9+R.random()*.6; p.tube('YD_ReedDry',(x,y,0),(x*1.2,y*1.2,h),.008,4); p.tube('YD_Tail',(x*1.2,y*1.2,h-.02),(x*1.22,y*1.22,h+.2),.022,6)
for k in range(4):
    p=P('YD_Tuft_%d'%k); blades(p,26+6*k,.18+.06*k,.24+.10*k,.012+.002*k,['YD_Weed','YD_Weed2','YD_ReedDry'] if k!=3 else ['YD_ReedDry','YD_ReedDry','YD_Weed2'],.6)
p=P('YD_Hay'); n=14; pr=None
for k in range(7):
    t=k/6; r=1.7*math.sqrt(max(0,1-t**2.2))+.02; z=2.3*t; c=[(r*(1+.06*math.sin(i*2.3+k))*math.cos(i*2*math.pi/n),r*(1+.06*math.sin(i*2.3+k))*math.sin(i*2*math.pi/n),z) for i in range(n)]
    if pr: [p.quad('YD_Straw',pr[i],pr[(i+1)%n],c[(i+1)%n],c[i]) for i in range(n)]
    pr=c
p.tube('YD_WoodD',(0,0,2.2),(.05,0,2.75),.04,6)
p=P('YD_Green'); n=10; A=[(3*math.cos(math.pi*i/n),2.1*math.sin(math.pi*i/n)) for i in range(n+1)]
for i in range(n):
    (x0,z0),(x1,z1)=A[i],A[i+1]; p.quad('YD_Film',(x0,-3,z0),(x0,3,z0),(x1,3,z1),(x1,-3,z1),True)
for y in(-3,0,3): [p.tube('YD_Rust',(A[i][0],y,A[i][1]),(A[i+1][0],y,A[i+1][1]),.025,5,cap=False) for i in range(n)]
p=P('YD_Tower'); p.tube('YD_IronT',(0,0,0),(0,0,12),.6,14); p.tube('YD_IronT',(0,0,12),(0,0,13.3),.6,14,1.55); p.tube('YD_IronT',(0,0,13.3),(0,0,16.3),1.55,14); p.tube('YD_Rust',(0,0,16.3),(0,0,17.2),1.6,14,.1); [p.tube('YD_Rust',(x,-.72,0),(x,-.72,13),.02,4) for x in(-.2,.2)]; [p.tube('YD_Rust',(-.2,-.72,z),(.2,-.72,z),.012,4) for z in np.arange(.4,13,.4)]
p=P('YD_Bricks'); 
for z in range(7):
    for i in range(5):
        for j in range(3):
            if R.random()<.94-.06*z: p.box('YD_Brick',(-.55+i*.27+R.uniform(-.01,.01),-.3+j*.3,.05+z*.095),(.25,.27,.088),rz=R.uniform(-.04,.04))
for i in range(14): p.box('YD_Brick',(R.uniform(-1.4,1.4),R.uniform(.6,1.3)*R.choice((-1,1)),.05),(.25,.12,.09),rz=R.random()*3,rx=R.choice((0,0,.4)))
p=P('YD_Slabs'); [p.box('YD_Conc',(R.uniform(-.06,.06),R.uniform(-.06,.06),.14+i*.27),(5.6,1.18,.2),rz=R.uniform(-.02,.02)) for i in range(4)]; [p.box('YD_Wood',(x,0,.02+i*.27),(.08,1.1,.06)) for x in(-2,2) for i in range(4)]
p=P('YD_Ring'); 
for i in range(3):
    x=i*1.25; 
    for k in range(14):
        a,b=k*2*math.pi/14,(k+1)*2*math.pi/14; f=lambda t,r,z:(x+r*math.cos(t),r*math.sin(t),z); p.quad('YD_Conc',f(a,.58,0),f(b,.58,0),f(b,.58,.9),f(a,.58,.9)); p.quad('YD_Conc',f(b,.5,0),f(a,.5,0),f(a,.5,.9),f(b,.5,.9)); p.quad('YD_Conc',f(a,.58,.9),f(b,.58,.9),f(b,.5,.9),f(a,.5,.9))
p=P('YD_Tandir'); p.box('YD_Clay',(0,0,.35),(1.3,1.2,.7)); p.tube('YD_Clay',(0,0,.7),(0,0,1.15),.52,16,.34); p.tube('YD_Dark',(0,0,1.15),(0,0,1.155),.24,14); p.box('YD_WoodD',(1.1,0,.2),(.7,.9,.35)); [p.tube('YD_Wood',(1.1+R.uniform(-.25,.25),-.4,.42+R.random()*.12),(1.1+R.uniform(-.25,.25),.4,.42+R.random()*.12),.04,6) for _ in range(7)]
p=P('YD_Board'); p.tube('YD_Steel',(0,0,0),(0,0,4.6),.16,10); p.box('YD_Dark',(0,0,6.1),(6.2,.3,3.2)); p.box('YD_BoardA',(0,-.17,6.1),(6,.05,3)); p.box('YD_BoardB',(0,.17,6.1),(6,.05,3)); p.box('YD_White',(-1.4,-.2,6.7),(2.4,.03,.35)); p.box('YD_White',(-1.0,-.2,6.1),(3.2,.03,.16)); p.box('YD_White',(-1.3,-.2,5.8),(2.6,.03,.16)); p.tube('YD_Yellow',(1.7,-.19,6.1),(1.7,-.22,6.1),.85,18)
p=P('YD_Bench'); [p.box('YD_Wood',(0,y,.45),(1.7,.09,.035)) for y in(-.15,-.03,.09)]; [p.box('YD_Wood',(0,.2+z*.12,.62+z*.16),(1.7,.03,.1),rx=-.2) for z in(0,1)]; [p.box('YD_Dark',(x,0,.22),(.05,.4,.44)) for x in(-.7,.7)]; [p.box('YD_Dark',(x,.24,.65),(.05,.05,.5),rx=-.2) for x in(-.7,.7)]
p=P('YD_Hoop'); p.tube('YD_Blue',(0,0,0),(0,0,3.3),.06); p.box('YD_White',(0,-.5,3.3),(1.5,.05,1.0)); p.tube('YD_Blue',(0,0,3.2),(0,-.48,3.2),.04); [p.tube('YD_Red',(.23*math.cos(a),-.78+.23*math.sin(a),3.0),(.23*math.cos(a+.53),-.78+.23*math.sin(a+.53),3.0),.012,4) for a in np.arange(0,6.28,.524)]
p=P('YD_Goal'); [p.tube('YD_White',(x,0,0),(x,0,2.1),.045) for x in(-1.6,1.6)]; p.tube('YD_White',(-1.6,0,2.1),(1.6,0,2.1),.045); [p.tube('YD_White',(x,0,2.1),(x,1.0,0),.03,6) for x in(-1.6,1.6)]
if __name__=='__main__':
    out={}
    for n,r in G.items():
        for m,l in r.items():
            v=np.concatenate(l); a=v.reshape(-1,3,3); nn=np.abs(np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0])); ax=nn.argmax(1); uv=np.where((ax==0)[:,None,None],a[:,:,[1,2]],np.where((ax==1)[:,None,None],a[:,:,[0,2]],a[:,:,[0,1]])).reshape(-1,2); out['SM_%s|%s'%(n,m)]=v; out['uv:SM_%s|%s'%(n,m)]=uv.astype(np.float32)
    np.savez_compressed('props15.npz',**out); print(len(G),sum(len(v)//3 for k,v in out.items() if k[:2]!='uv')); print(sorted({k.split('|')[1] for k in out}))
