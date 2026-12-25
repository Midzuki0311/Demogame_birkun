# Bir kun: modular facade kit. Local axes: +X along the wall, -Y outward, Z up. Units: metres.
import bpy, math, random
WALL,TRIM,FRAME,GLASS,METAL,DARK,LATT,DOOR = range(8)
NAMES=['MK_Wall','MK_Trim','MK_Frame','MK_Glass','MK_Metal','MK_Dark','MK_Panjara','MK_Door','MK_WallW','MK_Slate','MK_LED','MK_Bronze','MK_TrimW','MK_Orange']
WW,SL,LED,BR,TW,ORG=8,9,10,11,12,13
class K:
    def __init__(s): s.v=[]; s.f=[]; s.m=[]; s.uv=[]
    def quad(s,p,mat,uv=None):
        i=len(s.v); s.v+=p; s.f.append(tuple(range(i,i+len(p)))); s.m.append(mat); s.uv.append(uv)
    def box(s,x0,x1,y0,y1,z0,z1,mat,skip=''):
        i=len(s.v); s.v+=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
        F={'d':(0,3,2,1),'u':(4,5,6,7),'f':(0,1,5,4),'r':(1,2,6,5),'b':(2,3,7,6),'l':(3,0,4,7)}
        for k,q in F.items():
            if k not in skip: s.f.append(tuple(i+a for a in q)); s.m.append(mat); s.uv.append(None)
    def bar(s,a,b,w,y0,y1,mat):     # bar in the XZ plane
        dx,dz=b[0]-a[0],b[1]-a[1]; L=math.hypot(dx,dz); nx,nz=-dz/L*w/2,dx/L*w/2
        p=[(a[0]+nx,a[1]+nz),(a[0]-nx,a[1]-nz),(b[0]-nx,b[1]-nz),(b[0]+nx,b[1]+nz)]
        i=len(s.v); s.v+=[(x,y0,z) for x,z in p]+[(x,y1,z) for x,z in p]
        for q in ((0,1,2,3),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)): s.f.append(tuple(i+c for c in q)); s.m.append(mat); s.uv.append(None)
    def cyl(s,x,y,z0,z1,r,mat,n=16,r2=None):
        r2=r if r2 is None else r2; i=len(s.v)
        for z,q in((z0,r),(z1,r2)): s.v+=[(x+q*math.cos(2*math.pi*k/n),y+q*math.sin(2*math.pi*k/n),z) for k in range(n)]
        for k in range(n): s.f.append((i+k,i+(k+1)%n,i+n+(k+1)%n,i+n+k)); s.m.append(mat); s.uv.append(None)
        s.f.append(tuple(i+n+k for k in range(n))); s.m.append(mat); s.uv.append(None)
    def pane(s,x0,x1,z0,z1,y,mat=GLASS): s.quad([(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],mat,[(0,0),(1,0),(1,1),(0,1)])
    def wall_hole(s,x0,x1,z0,z1,hx0,hx1,hz0,hz1,rev,mat=WALL,rmat=None):
        rmat=mat if rmat is None else rmat
        for a in ((x0,hx0,z0,z1),(hx1,x1,z0,z1),(hx0,hx1,z0,hz0),(hx0,hx1,hz1,z1)):
            if a[1]-a[0]>1e-4 and a[3]-a[2]>1e-4: s.quad([(a[0],0,a[2]),(a[1],0,a[2]),(a[1],0,a[3]),(a[0],0,a[3])],mat)
        s.quad([(hx0,0,hz0),(hx0,0,hz1),(hx0,rev,hz1),(hx0,rev,hz0)],rmat); s.quad([(hx1,0,hz1),(hx1,0,hz0),(hx1,rev,hz0),(hx1,rev,hz1)],rmat)
        s.quad([(hx0,0,hz1),(hx1,0,hz1),(hx1,rev,hz1),(hx0,rev,hz1)],rmat); s.quad([(hx1,0,hz0),(hx0,0,hz0),(hx0,rev,hz0),(hx1,rev,hz0)],rmat)
def arch_pts(cx,w,z,h,n=9):         # pointed (timurid) arch from left spring to right spring
    L=[]
    for k in range(n+1):
        t=k/n; x=-w/2+w/2*(1-math.cos(t*math.pi/2))**1.0; zz=h*(math.sin(t*math.pi/2)**0.85)*(0.86+0.14*t**3); L.append((cx+x,z+zz))
    return L+[(2*cx-x,zz) for x,zz in reversed(L[:-1])]
def arch_wall(s,x0,x1,z0,z1,cx,w,sill,spring,h,rev,mat,rmat):
    A=arch_pts(cx,w,spring,h); hx0,hx1=cx-w/2,cx+w/2
    for a in ((x0,hx0,z0,z1),(hx1,x1,z0,z1)): s.quad([(a[0],0,a[2]),(a[1],0,a[2]),(a[1],0,a[3]),(a[0],0,a[3])],mat)
    if sill>z0: s.quad([(hx0,0,z0),(hx1,0,z0),(hx1,0,sill),(hx0,0,sill)],mat)
    for a,b in zip(A,A[1:]):
        s.quad([(a[0],0,a[1]),(b[0],0,b[1]),(b[0],0,z1),(a[0],0,z1)],mat)
        s.quad([(a[0],0,a[1]),(a[0],rev,a[1]),(b[0],rev,b[1]),(b[0],0,b[1])],rmat)
    s.quad([(hx0,0,sill),(hx0,0,spring),(hx0,rev,spring),(hx0,rev,sill)],rmat); s.quad([(hx1,0,spring),(hx1,0,sill),(hx1,rev,sill),(hx1,rev,spring)],rmat)
    s.quad([(hx1,0,sill),(hx0,0,sill),(hx0,rev,sill),(hx1,rev,sill)],rmat)
    return A
def panjara(s,x0,x1,z0,z1,cell,w,y0,y1,mat=LATT):   # girih: 8-point stars joined by crosses
    nx=max(1,round((x1-x0)/cell)); nz=max(1,round((z1-z0)/cell)); cx=(x1-x0)/nx; cz=(z1-z0)/nz
    for i in range(nx):
        for j in range(nz):
            ox=x0+(i+.5)*cx; oz=z0+(j+.5)*cz; r=.5
            P=[(ox+cx*r*(1 if k%2==0 else .54)*math.cos(k*math.pi/8), oz+cz*r*(1 if k%2==0 else .54)*math.sin(k*math.pi/8)) for k in range(16)]
            Q=[]
            for k in range(16):
                a=k*math.pi/8; q=(.5 if k%4==0 else (.5*math.sqrt(2)*.72 if k%2==0 else .33)); Q.append((ox+cx*q*math.cos(a),oz+cz*q*math.sin(a)))
            for k in range(16): s.bar(Q[k],Q[(k+1)%16],w,y0,y1,mat)
    s.box(x0-.03,x1+.03,y0-.015,y1+.015,z0-.03,z0+.03,mat); s.box(x0-.03,x1+.03,y0-.015,y1+.015,z1-.03,z1+.03,mat)
    s.box(x0-.03,x0+.03,y0-.015,y1+.015,z0,z1,mat); s.box(x1-.03,x1+.03,y0-.015,y1+.015,z0,z1,mat)
def window(s,x0,x1,z0,z1,y,nx=2,tr=None,f=.055,vent=True):
    d=.07
    s.box(x0,x1,y-d,y+.03,z0,z0+f,FRAME); s.box(x0,x1,y-d,y+.03,z1-f,z1,FRAME); s.box(x0,x0+f,y-d,y+.03,z0,z1,FRAME); s.box(x1-f,x1,y-d,y+.03,z0,z1,FRAME)
    W=(x1-x0)/nx
    for i in range(1,nx): s.box(x0+i*W-f/2,x0+i*W+f/2,y-d,y+.03,z0,z1,FRAME)
    if tr: s.box(x0,x1,y-d*.9,y+.03,z0+tr-f/2,z0+tr+f/2,FRAME)
    if vent:
        a,b=x0+f,x0+W-f/2; e=.045; zt=(z0+tr-f/2) if tr else z1-f
        for q in ((a,b,z0+f,z0+f+e),(a,b,zt-e,zt),(a,a+e,z0+f,zt),(b-e,b,z0+f,zt)): s.box(q[0],q[1],y-d-.018,y-.01,q[2],q[3],FRAME)
        s.box(b-.035,b-.012,y-d-.05,y-d-.02,(z0+zt)/2-.07,(z0+zt)/2+.07,METAL)
    s.pane(x0+.01,x1-.01,z0+.01,z1-.01,y)
def ac(s,x,z):       # outdoor AC unit on brackets
    s.box(x-.42,x+.42,-.40,-.10,z,z+.56,TRIM)
    for r in (.21,.17,.13,.09,.05):
        P=[(x-.12+r*math.cos(a*math.pi/8),z+.28+r*math.sin(a*math.pi/8)) for a in range(16)]
        for k in range(16): s.bar(P[k],P[(k+1)%16],.008,-.415,-.40,METAL)
    s.quad([(x-.35,-.402,z+.05),(x+.11,-.402,z+.05),(x+.11,-.402,z+.51),(x-.35,-.402,z+.51)],DARK)
    for i in range(7): s.box(x+.18,x+.38,-.41,-.40,z+.08+i*.06,z+.10+i*.06,METAL)
    for e in(-.3,.3): s.box(x+e-.02,x+e+.02,-.42,0,z-.05,z-.01,METAL); s.bar((x+e-.001,z-.03),(x+e+.001,z-.30),.03,-.05,-.01,METAL)
    s.box(x+.42,x+.45,-.22,-.19,z-.55,z+.18,TRIM); s.box(x+.42,x+.45,-.22,0,z-.58,z-.55,TRIM)
def railing(s,x0,x1,y,z,h,step=.11):
    s.box(x0,x1,y-.03,y+.03,z+h-.04,z+h,METAL); s.box(x0,x1,y-.015,y+.015,z+.08,z+.11,METAL)
    n=int((x1-x0)/step)
    for i in range(n+1): xx=x0+(x1-x0)*i/n; s.box(xx-.008,xx+.008,y-.008,y+.008,z+.1,z+h-.04,METAL)
KIT={}
def mod(fn): KIT[fn.__name__]=fn; return fn
# ---------- glass towers 3.0 x 3.6
def _glass(s,w,n,fin):
    H=3.6; p=w/n
    s.quad([(-w/2,.02,0),(w/2,.02,0),(w/2,.02,.62),(-w/2,.02,.62)],DARK); s.quad([(-w/2,.02,3.34),(w/2,.02,3.34),(w/2,.02,H),(-w/2,.02,H)],DARK)
    s.box(-w/2,w/2,-.10,.06,.60,.70,METAL); s.box(-w/2,w/2,-.10,.06,3.26,3.36,METAL); s.box(-w/2,w/2,-.13,.02,-.03,.05,METAL)
    for i in range(n):
        a=-w/2+i*p; s.pane(a+.03,a+p-.03,.68,3.28,.05)
        s.box(a-.03,a+.03,-.16,.06,0,H,METAL,'ud'); s.box(a-.012,a+.012,-.24 if fin else -.19,-.16,0,H,TRIM if fin else METAL,'ud')
        s.box(a+.03,a+p-.03,-.012,.03,.16,.20,METAL)
@mod
def Glass_A(s): _glass(s,3.0,2,False)
@mod
def Glass_B(s):
    _glass(s,3.0,2,True); s.box(.05,1.45,-.05,.04,.70,.76,FRAME); s.box(.05,1.45,-.05,.04,2.0,2.06,FRAME); s.box(.05,.11,-.05,.04,.7,2.06,FRAME); s.box(1.39,1.45,-.05,.04,.7,2.06,FRAME)
@mod
def Glass_H(s): _glass(s,1.5,1,False)
@mod
def Glass_G(s):                    # lobby
    H=3.6; s.box(-1.5,1.5,-.18,.06,0,.12,TRIM); s.box(-1.5,1.5,-.35,.06,3.05,H,TRIM); s.box(-1.5,1.5,-.38,-.33,3.02,3.10,METAL)
    for i in range(2):
        a=-1.5+i*1.5; s.pane(a+.03,a+1.47,.12,3.05,.05); s.box(a-.04,a+.04,-.12,.08,.1,3.05,METAL); s.box(a+.04,a+1.46,-.05,.06,2.25,2.31,METAL)
    for x in(-1,0,1): s.box(x-.06,x+.06,-.28,-.16,3.0,3.03,METAL)
@mod
def Glass_Door(s):
    H=3.6; s.box(-1.5,1.5,-1.6,.06,2.85,3.02,TRIM); s.box(-1.5,1.5,-1.63,-1.58,2.80,3.07,METAL); s.quad([(-1.5,0,3.02),(1.5,0,3.02),(1.5,0,H),(-1.5,0,H)],DARK)
    for x in(-1.46,-.96,.0,.96,1.46): s.box(x-.035,x+.035,-.07,.09,0,2.85,METAL)
    for a,b in((-1.42,-1),(-.92,-.04),(.04,.92),(1,1.42)): s.pane(a,b,.05,2.8,.05)
    for x in(-.12,.12): s.box(x-.015,x+.015,-.14,-.11,.75,1.75,FRAME); s.box(x-.015,x+.015,-.14,0,.80,.83,FRAME); s.box(x-.015,x+.015,-.14,0,1.67,1.70,FRAME)
    s.box(-1.5,1.5,-.4,.05,-.02,.03,METAL)
# ---------- apartment blocks 3.2 x 2.9
def _joints(s,W,H):
    for x in(-W/2,W/2): s.box(x-.02,x+.02,-.012,.03,0,H,TRIM,'ud')
    s.box(-W/2,W/2,-.022,.03,-.03,.03,TRIM)
def _apwin(s,cx,w,z0,z1,nx=2):
    window(s,cx-w/2,cx+w/2,z0,z1,.20,nx,1.0 if z1-z0>1.3 else None)
    s.box(cx-w/2-.06,cx+w/2+.06,-.10,.16,z0-.05,z0,TRIM); s.box(cx-w/2-.05,cx+w/2+.05,-.13,-.10,z0-.07,z0-.01,METAL)
@mod
def Apart_A(s): W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-.85,.85,.85,2.4,.23); _apwin(s,0,1.7,.85,2.4,3); _joints(s,W,H)
@mod
def Apart_AC(s):
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-1.15,.25,.85,2.4,.23); _apwin(s,-.45,1.4,.85,2.4,2); _joints(s,W,H); ac(s,.98,.95)
def _balcony(s,glazed):
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-1.2,1.2,.05,2.45,.18); window(s,-1.2,1.2,.05,2.45,.15,3,None,vent=False)
    s.box(-1.5,1.5,-1.15,.02,-.12,.04,TRIM); s.box(-1.5,-1.42,-1.12,.0,.04,1.05,WALL); s.box(1.42,1.5,-1.12,.0,.04,1.05,WALL); _joints(s,W,H)
    if glazed:
        s.box(-1.5,1.5,-1.15,-1.08,.04,1.05,WALL); s.box(-1.52,1.52,-1.18,-1.04,1.05,1.10,TRIM)
        for i in range(6): x=-1.47+i*.588; s.box(x-.025,x+.025,-1.14,-1.08,1.1,2.72,FRAME)
        s.box(-1.5,1.5,-1.15,-1.07,2.70,2.78,FRAME); s.box(-1.5,1.5,-1.14,-1.08,2.0,2.05,FRAME)
        for i in range(5): s.pane(-1.44+i*.588,-.93+i*.588,1.1,2.70,-1.10)
        s.box(-1.5,-1.46,-1.12,0,1.05,2.75,FRAME); s.box(1.46,1.5,-1.12,0,1.05,2.75,FRAME)
    else:
        railing(s,-1.5,1.5,-1.10,.04,1.05)
        s.box(-1.35,1.35,-.95,-.94,2.15,2.16,METAL); s.box(-1.35,1.35,-.75,-.74,2.15,2.16,METAL)
        s.box(-1.1,-.6,-.955,-.935,1.45,2.15,DOOR); s.box(-.4,.35,-.755,-.735,1.55,2.15,TRIM); s.box(.7,1.2,-.9,-.45,.04,.55,DARK)
@mod
def Apart_Balcony(s): _balcony(s,False)
@mod
def Apart_BalconyG(s): _balcony(s,True)
@mod
def Apart_Panjara(s):              # stairwell with a sun screen, typical for Tashkent blocks
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-1.2,1.2,.1,2.8,.35); s.quad([(-1.2,.34,.1),(1.2,.34,.1),(1.2,.34,2.8),(-1.2,.34,2.8)],DARK)
    panjara(s,-1.2,1.2,.1,2.8,.62,.05,-.05,.05); _joints(s,W,H)
@mod
def Apart_G(s):                    # ground floor flat with security grille
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-.85,.85,1.0,2.45,.23,TRIM); _apwin(s,0,1.7,1.0,2.45,2); s.box(-W/2,W/2,-.06,.03,0,.55,TRIM); s.box(-W/2,W/2,-.09,.03,.55,.61,TRIM)
    for i in range(12): x=-.82+i*.149; s.box(x-.007,x+.007,-.06,-.045,1.0,2.45,METAL)
    for z in(1.02,1.48,1.96,2.43): s.box(-.85,.85,-.065,-.04,z-.012,z+.012,METAL)
@mod
def Apart_Door(s):
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-.75,.75,.0,2.2,.3,TRIM); s.box(-.75,.75,.14,.22,0,2.2,DOOR); s.box(-.02,.02,.12,.14,0,2.2,DARK)
    for x in(-.38,.38): s.box(x-.25,x+.25,.125,.14,1.2,2.0,METAL); s.box(x-.25,x+.25,.125,.14,.25,1.0,METAL)
    s.box(.06,.09,.05,.08,.95,1.25,METAL); s.box(-1.2,1.2,-1.3,.02,2.42,2.54,TRIM); s.box(-1.22,1.22,-1.33,-1.28,2.38,2.58,METAL)
    s.box(-1.1,1.1,-1.2,0,-.1,.12,TRIM); s.box(-1.1,1.1,-1.5,-1.2,-.1,.0,TRIM); s.box(1.0,1.18,-.05,0,1.35,1.65,METAL); s.box(-.12,.12,-.18,-.02,2.28,2.36,FRAME)
@mod
def Apart_Shop(s):
    W,H=3.2,2.9; s.wall_hole(-W/2,W/2,0,H,-1.45,1.45,.25,2.3,.15,TRIM); window(s,-1.45,1.45,.25,2.3,.12,3,1.55,.06,False)
    s.box(-1.55,1.55,-.20,.0,2.36,2.82,DOOR); s.box(-1.57,1.57,-.22,.0,2.33,2.37,METAL); s.box(-1.57,1.57,-.22,.0,2.81,2.85,METAL)
    for x in(-1,0,1): s.box(x-.015,x+.015,-.5,-.2,2.9,2.92,METAL); s.box(x-.08,x+.08,-.62,-.48,2.86,2.94,METAL)
# ---------- public buildings 3.6 x 4.2
def _pil(s,W,H):
    s.box(-W/2-.22,-W/2+.22,-.20,.02,0,H,TRIM,'ud'); s.box(-W/2-.12,-W/2+.12,-.235,-.2,.12,H-.12,WALL); s.box(-W/2+.0,W/2,-.08,.02,-.06,.10,TRIM)
@mod
def Public_A(s):
    W,H=3.6,4.2; A=arch_wall(s,-W/2,W/2,0,H,0,2.0,.7,2.5,1.05,.38,WALL,TRIM); _pil(s,W,H)
    for a,b in zip(A,A[1:]): s.bar(a,b,.12,-.07,.02,TRIM)
    for x in(-1.0,1.0): s.box(x-.06,x+.06,-.07,.02,.7,2.5,TRIM)
    s.box(-1.12,1.12,-.16,.1,.60,.70,TRIM); window(s,-1.0,1.0,.7,2.5,.32,3,None,.05,False)
    B=arch_pts(0,2.0,2.5,1.05)
    s.quad([(x,.32,z) for x,z in B],GLASS,[((x+1)/2,(z-2.5)/1.05) for x,z in B])
    for k in range(3,len(B)-3,3): s.bar((0,2.5),B[k],.035,.27,.31,FRAME)
@mod
def Public_B(s):
    W,H=3.6,4.2; s.wall_hole(-W/2,W/2,0,H,-1.2,1.2,.5,3.7,.36,WALL,TRIM); window(s,-1.2,1.2,1.55,3.7,.30,3,1.5,.05); panjara(s,-1.2,1.2,.5,1.55,.525,.045,.05,.14); s.quad([(-1.2,.30,.5),(1.2,.30,.5),(1.2,.30,1.55),(-1.2,.30,1.55)],DARK)
    _pil(s,W,H); s.box(-1.32,1.32,-.08,.02,3.7,3.86,TRIM); s.box(-1.32,1.32,-.12,.1,.42,.5,TRIM)
@mod
def Public_G(s):                   # arcade with a carved spandrel
    W,H=3.6,4.2; A=arch_wall(s,-W/2,W/2,0,H,0,2.5,.02,2.3,1.35,.75,WALL,TRIM); _pil(s,W,H)
    for a,b in zip(A,A[1:]): s.bar(a,b,.16,-.10,.02,TRIM)
    window(s,-1.25,1.25,.1,2.3,.70,4,None,.06,False); B=arch_pts(0,2.5,2.3,1.35); s.quad([(x,.70,z) for x,z in B],DARK); panjara(s,-.95,.95,2.36,3.0,.32,.03,.60,.68)
    s.box(-.09,-.06,.55,.60,.9,1.4,METAL); s.box(.06,.09,.55,.60,.9,1.4,METAL); s.box(-W/2,W/2,-.35,.02,-.05,.10,TRIM)
# ---------- houses 3.2 x 3.0
@mod
def House_A(s):
    W,H=3.2,3.0; s.wall_hole(-W/2,W/2,0,H,-.7,.7,.95,2.3,.2); _apwin(s,0,1.4,.95,2.3,2); s.box(-W/2,W/2,-.05,.02,0,.45,TRIM)
    for x in(-1.08,1.08):
        s.box(x-.33,x+.33,-.05,0,.93,2.32,DOOR)
        for i in range(9): s.box(x-.27,x+.27,-.068,-.05,1.02+i*.14,1.10+i*.14,DOOR)
@mod
def House_Door(s):
    W,H=3.2,3.0; s.wall_hole(-W/2,W/2,0,H,-.6,.6,0,2.2,.2); s.box(-.6,.6,.08,.16,0,2.2,DOOR); panjara(s,-.5,.5,1.2,2.1,.45,.03,.04,.08,DOOR); s.box(-W/2,-.6,-.05,.02,0,.45,TRIM); s.box(.6,W/2,-.05,.02,0,.45,TRIM); s.box(-.95,.95,-.9,.02,2.42,2.50,METAL); s.box(-.7,.7,-.5,0,-.1,.10,TRIM)
# ---------- shared
@mod
def Blank(s):                      # 1.0 x 3.0
    s.quad([(-.5,0,0),(.5,0,0),(.5,0,3),(-.5,0,3)],WALL); s.box(-.5,.5,-.022,.03,-.03,.03,TRIM)
@mod
def Corner(s): s.box(-.2,.2,-.2,.2,0,3,TRIM,'ud'); s.box(-.225,.225,-.225,.225,-.04,.04,TRIM)
@mod
def Cornice(s):                    # 3.0 long, sits on the top edge
    s.box(-1.5,1.5,-.12,.25,-.55,-.40,TRIM,'lr'); s.box(-1.5,1.5,-.28,.25,-.22,-.08,TRIM,'lr'); s.box(-1.5,1.5,-.42,.25,-.08,.10,TRIM,'lr'); s.box(-1.5,1.5,-.10,.25,.10,.75,WALL,'lr'); s.box(-1.5,1.5,-.17,.30,.75,.83,METAL,'lr')
    for i in range(12): x=-1.375+i*.25; s.box(x-.06,x+.06,-.24,-.1,-.40,-.22,TRIM)
@mod
def Parapet(s): s.box(-1.5,1.5,-.14,.22,-.12,1.05,TRIM,'lr'); s.box(-1.5,1.5,-.20,.28,1.05,1.12,METAL,'lr')
@mod
def Roof_AC(s):
    s.box(-1.1,1.1,-.7,.7,.25,1.5,TRIM); s.box(-1.15,1.15,-.75,.75,1.5,1.56,METAL)
    for x in(-.55,.55): s.cyl(x,0,1.56,1.75,.42,METAL,24); s.cyl(x,0,1.752,1.76,.36,DARK,24)
    for i in range(12): s.box(-1.05,1.05,-.72,-.70,.35+i*.09,.40+i*.09,METAL)
    for x in(-.9,.9):
        for y in(-.55,.55): s.box(x-.05,x+.05,y-.05,y+.05,0,.25,METAL)
@mod
def Roof_Tank(s):
    s.cyl(0,0,.5,2.2,.75,TRIM,28); s.cyl(0,0,2.2,2.4,.75,TRIM,28,.25)
    for z in(.8,1.3,1.8): s.cyl(0,0,z,z+.05,.77,METAL,28)
    for a in range(4): x,y=.6*math.cos(a*1.5708+.78),.6*math.sin(a*1.5708+.78); s.box(x-.04,x+.04,y-.04,y+.04,0,.5,METAL)
@mod
def Roof_Dish(s):
    s.cyl(0,0,0,1.1,.035,METAL,10); n=20; R=[(.0,.0),(.18,.02),(.34,.07),(.46,.14)]; i=len(s.v)
    for r,d in R:
        for k in range(n): a=2*math.pi*k/n; x,z=r*math.cos(a),r*math.sin(a); s.v.append((x,-.12-d*1.0+.0*z,1.25+z+d*.4))
    for j in range(len(R)-1):
        for k in range(n):
            q=(i+j*n+k,i+j*n+(k+1)%n,i+(j+1)*n+(k+1)%n,i+(j+1)*n+k); s.f.append(q); s.m.append(TRIM); s.uv.append(None); s.f.append(q[::-1]); s.m.append(TRIM); s.uv.append(None)
    s.bar((0,.9),(0.001,1.25),.02,-.55,-.53,METAL); s.box(-.03,.03,-.62,-.52,1.22,1.32,DARK)
# ---------- white boulevard houses around the park 3.4 x 3.4
def _surround(s,x0,x1,z0,z1,w=.13):
    s.box(x0-w,x0,-.06,.02,z0,z1+w,TW); s.box(x1,x1+w,-.06,.02,z0,z1+w,TW); s.box(x0-w,x1+w,-.06,.02,z1,z1+w,TW); s.box(x0-w-.05,x1+w+.05,-.16,.02,z1+w,z1+w+.08,TW)
def _belt(s): s.box(-1.7,1.7,-.07,.03,-.07,.07,TW)
@mod
def Blvd_A(s):
    s.wall_hole(-1.7,1.7,0,3.4,-.72,.72,.12,2.62,.24,WW,TW); window(s,-.72,.72,.12,2.62,.20,2,1.95,.05); _surround(s,-.72,.72,.12,2.62); _belt(s)
    s.box(-1.0,1.0,-.52,.02,-.04,.09,TW); railing(s,-.96,.96,-.48,.09,.95,.095); 
    for x in(-.96,.96):
        s.box(x-.02,x+.02,-.48,0,1.0,1.04,METAL)
        for i in range(4): s.box(x-.008,x+.008,-.40+i*.1,-.384+i*.1,.09,1.0,METAL)
    for i in range(4): x=-.72+i*.48; s.bar((x-.10,.55),(x,.70),.014,-.488,-.472,METAL); s.bar((x+.10,.55),(x,.70),.014,-.488,-.472,METAL); s.bar((x-.10,.55),(x,.40),.014,-.488,-.472,METAL); s.bar((x+.10,.55),(x,.40),.014,-.488,-.472,METAL)
@mod
def Blvd_B(s):
    A=arch_wall(s,-1.7,1.7,0,3.4,0,1.3,.75,2.0,.62,.24,WW,TW); window(s,-.65,.65,.75,2.0,.20,2,None,.05); B=arch_pts(0,1.3,2.0,.62); s.quad([(x,.20,z) for x,z in B],GLASS,[((x+.65)/1.3,(z-2)/.62) for x,z in B])
    for a,b in zip(A,A[1:]): s.bar(a,b,.13,-.06,.02,TW)
    for x in(-.71,.71): s.box(x-.06,x+.06,-.06,.02,.75,2.0,TW)
    s.box(-.85,.85,-.14,.05,.64,.75,TW); _belt(s)
@mod
def Blvd_P(s):       # pair of windows between pilasters
    s.wall_hole(-1.7,1.7,0,3.4,-1.05,1.05,.70,2.62,.22,WW,TW); window(s,-1.05,-.10,.70,2.62,.18,2,1.35,.05); window(s,.10,1.05,.70,2.62,.18,2,1.35,.05); s.box(-.10,.10,-.02,.2,.70,2.62,TW); _surround(s,-1.05,1.05,.70,2.62); _belt(s)
    s.box(-1.7,-1.42,-.12,.02,0,3.4,TW,'ud'); s.box(1.42,1.7,-.12,.02,0,3.4,TW,'ud'); s.box(-1.2,1.2,-.12,.05,.60,.70,TW)
@mod
def Blvd_C(s):       # brown bay
    s.box(-1.35,1.35,-.95,.0,-.05,.62,BR); s.box(-1.35,1.35,-.95,.0,2.75,3.42,BR); s.quad([(-1.7,0,0),(-1.35,0,0),(-1.35,0,3.4),(-1.7,0,3.4)],WW); s.quad([(1.35,0,0),(1.7,0,0),(1.7,0,3.4),(1.35,0,3.4)],WW)
    for i in range(4): x=-1.33+i*.887; s.box(x-.05,x+.05,-.95,-.82,.62,2.75,BR)
    for i in range(3): s.pane(-1.28+i*.887,-.49+i*.887,.62,2.75,-.86)
    for sg in(-1,1): s.box(sg*1.35-.04,sg*1.35+.04,-.95,0,.62,.70,BR); s.box(sg*1.35-.03,sg*1.35+.03,-.86,-.02,.7,2.75,DARK)
    _belt(s)
@mod
def Blvd_G(s):
    s.wall_hole(-1.7,1.7,0,3.4,-1.38,1.38,.12,2.55,.30,WW,TW); window(s,-1.38,1.38,.45,2.55,.26,3,1.7,.06,False); s.box(-1.38,1.38,.16,.30,.12,.45,BR); s.box(-1.5,1.5,-.10,.02,2.62,3.05,BR); s.box(-1.7,1.7,-.12,.03,0,.40,TW)
    s.quad([(-1.45,-.02,2.62),(-1.45,-1.05,2.10),(1.45,-1.05,2.10),(1.45,-.02,2.62)],DOOR); s.quad([(-1.45,-.03,2.60),(1.45,-.03,2.60),(1.45,-1.05,2.08),(-1.45,-1.05,2.08)],DOOR); s.quad([(-1.45,-1.05,2.10),(-1.45,-1.05,1.90),(1.45,-1.05,1.90),(1.45,-1.05,2.10)],DOOR)
    s.box(-1.7,-1.45,-.16,.02,.4,3.4,TW,'ud'); s.box(1.45,1.7,-.16,.02,.4,3.4,TW,'ud')
@mod
def Blvd_GD(s):
    A=arch_wall(s,-1.7,1.7,0,3.4,0,1.9,.0,2.0,.85,.55,WW,TW); 
    for a,b in zip(A,A[1:]): s.bar(a,b,.18,-.10,.02,TW)
    s.box(-.95,.95,.45,.52,0,2.0,DOOR); s.box(-.02,.02,.42,.45,0,2.0,DARK); B=arch_pts(0,1.9,2.0,.85); s.quad([(x,.48,z) for x,z in B],GLASS,[((x+.95)/1.9,(z-2)/.85) for x,z in B])
    for x in(-.48,.48): s.box(x-.32,x+.32,.43,.45,.25,.95,METAL); s.box(x-.32,x+.32,.43,.45,1.1,1.85,METAL)
    for x in(-1.25,1.25): s.box(x-.07,x+.07,-.20,-.04,1.85,2.25,METAL); s.box(x-.05,x+.05,-.215,-.055,1.9,2.2,LED)
    s.box(-1.7,-1.1,-.12,.03,0,.40,TW); s.box(1.1,1.7,-.12,.03,0,.40,TW); s.box(-1.1,1.1,-.6,.1,-.05,.10,TW)
@mod
def Blvd_Cornice(s):
    s.box(-1.7,1.7,-.14,.2,-.42,-.28,TW,'lr'); s.box(-1.7,1.7,-.30,.2,-.14,0,TW,'lr'); s.box(-1.7,1.7,-.48,.2,0,.16,TW,'lr'); s.box(-1.7,1.7,-.52,.2,.16,.22,SL,'lr')
    for i in range(12): x=-1.56+i*.2836; s.box(x-.06,x+.06,-.26,-.1,-.28,-.14,TW)
@mod
def Blvd_Roof(s):
    s.quad([(-1.7,-.30,.2),(1.7,-.30,.2),(1.7,.75,2.5),(-1.7,.75,2.5)],SL); s.quad([(-1.7,.75,2.5),(1.7,.75,2.5),(1.7,3.2,2.75),(-1.7,3.2,2.75)],SL); s.box(-1.7,1.7,.66,.84,2.44,2.60,METAL,'lr')
    for i in range(9): z=.2+i*.255; y=-.30+(z-.2)*1.05/2.3; s.box(-1.7,1.7,y-.018,y+.05,z-.012,z+.02,SL,'lr')
    s.box(-.78,-.62,-.32,.75,.35,2.0,TW); s.box(.62,.78,-.32,.75,.35,2.0,TW); s.box(-.78,.78,-.32,.75,.30,.45,TW); s.box(-.92,.92,-.42,.8,2.0,2.12,TW); window(s,-.62,.62,.45,2.0,-.18,2,None,.05)
    s.quad([(-.95,-.44,2.12),(.95,-.44,2.12),(0,-.44,2.55)],TW); s.quad([(-.98,-.46,2.12),(0,-.46,2.58),(0,.9,2.58),(-.98,.9,2.12)],SL); s.quad([(0,-.46,2.58),(.98,-.46,2.12),(.98,.9,2.12),(0,.9,2.58)],SL)
@mod
def Blvd_Blank(s): s.quad([(-.5,0,0),(.5,0,0),(.5,0,3.4),(-.5,0,3.4)],WW); s.box(-.5,.5,-.07,.03,-.07,.07,TW)
@mod
def Blvd_Corner(s):
    for i in range(6): s.box(-.24,.24,-.24,.24,.02+i*.567,.55+i*.567,TW)
# ---------- mall 6 x 6
@mod
def Mall_A(s):
    for i in range(7): s.box(-3,3,-.18+.02*(i%2),.05,.02+i*.30,.27+i*.30,BR)
    s.quad([(-3,.04,0),(3,.04,0),(3,.04,6),(-3,.04,6)],DARK); s.box(-3,3,-.40,.05,2.12,2.30,METAL); s.box(-3,3,-.40,.05,4.45,4.62,METAL)
    for i in range(4): s.pane(-2.97+i*1.5,-1.53+i*1.5,2.3,4.45,-.02); s.box(-3.03+i*1.5,-2.97+i*1.5,-.26,.04,2.3,4.45,METAL)
    for i in range(5): s.box(-3,3,-.18+.02*(i%2),.05,4.64+i*.27,4.87+i*.27,BR)
    s.box(-3,3,-.42,-.38,4.40,4.44,LED)
@mod
def Mall_G(s):
    s.quad([(-3,.30,0),(3,.30,0),(3,.30,6),(-3,.30,6)],DARK); s.box(-3,3,-.1,.3,0,.15,TRIM)
    for i in range(4): s.pane(-2.96+i*1.5,-1.54+i*1.5,.15,3.9,.22); s.box(-3.04+i*1.5,-2.96+i*1.5,.05,.28,.15,3.9,METAL); s.box(-2.96+i*1.5,-1.54+i*1.5,.14,.24,2.6,2.68,METAL)
    s.box(-3,3,-1.6,.3,3.9,4.3,BR); s.box(-3,3,-1.63,-1.58,3.85,4.35,METAL); s.box(-3,3,-.4,.3,4.3,6,BR)
    for x in(-2,0,2): s.box(x-.10,x+.10,-.9,-.7,3.87,3.90,LED)
@mod
def Glass_L(s):
    _glass(s,3.0,2,True)
    for a in(-1.5,0): s.box(a-.022,a+.022,-.30,-.24,0,3.6,LED,'ud')
@mod
def Pav_Roof(s): s.box(-1.5,1.5,-1.1,.3,-.05,.22,TW,'lr'); s.box(-1.5,1.5,-1.14,-1.08,-.09,.27,METAL,'lr'); s.box(-1.5,1.5,-1.0,-.94,-.075,-.05,LED,'lr')
@mod
def Dome(s):
    n=36;m=10
    for i in range(m):
        t0,t1=i/m*math.pi/2,(i+1)/m*math.pi/2; s.cyl(0,0,math.sin(t0)*.8,math.sin(t1)*.8,math.cos(t0),TW,n,max(.003,math.cos(t1)))
        s.cyl(0,0,math.sin(t0)*.8-.004,math.sin(t0)*.8+.004,math.cos(t0)*1.006,METAL,n)
# ---------- the tallest tower: light ribs, dark glass, 3.2 x 4.4
@mod
def Nest_A(s):
    W,H=3.2,4.4
    for x in(-1.6,1.6): a,b=(x,x+.24) if x<0 else (x-.24,x); s.box(a,b,-.46,.12,0,H,TW,'ud')
    s.box(-1.36,1.36,-.10,.10,0,.95,SL,'lr'); s.box(-1.36,1.36,-.16,.06,.90,.98,METAL,'lr'); s.box(-1.36,1.36,-.12,.10,3.95,H,SL,'lr'); s.box(-1.36,1.36,-.16,.06,3.88,3.96,METAL,'lr')
    for i in range(2): a=-1.34+i*1.34; s.pane(a+.03,a+1.31,.98,3.88,.06); s.box(a-.03,a+.03,-.06,.10,.98,3.88,METAL,'ud')
    s.box(1.31,1.37,-.06,.10,.98,3.88,METAL,'ud'); s.box(-1.31,1.31,-.03,.08,2.98,3.04,METAL,'lr')
@mod
def Nest_B(s):         # thin middle rib and an open sash
    Nest_A(s); s.box(-.07,.07,-.40,.10,0,4.4,TW,'ud'); s.box(.10,1.28,-.12,-.05,.98,1.04,FRAME); s.box(.10,1.28,-.12,-.05,2.90,2.96,FRAME); s.box(.10,.16,-.12,-.05,1.0,2.95,FRAME); s.box(1.22,1.28,-.12,-.05,1.0,2.95,FRAME)
@mod
def Nest_T(s):         # technical floor: louvres between two orange belts
    for x in(-1.6,1.6): a,b=(x,x+.24) if x<0 else (x-.24,x); s.box(a,b,-.46,.12,0,4.4,TW,'ud')
    s.quad([(-1.6,.10,0),(1.6,.10,0),(1.6,.10,4.4),(-1.6,.10,4.4)],DARK); s.box(-1.6,1.6,-.52,.05,0,.55,ORG,'lr'); s.box(-1.6,1.6,-.52,.05,3.85,4.4,ORG,'lr')
    for i in range(14): z=.68+i*.225; s.box(-1.36,1.36,-.12,.02,z,z+.07,METAL,'lr')
@mod
def Nest_W(s):         # flats with white balconies
    s.box(-1.6,1.6,-1.35,.05,-.10,.14,TW,'lr'); s.box(-1.6,1.6,-1.38,-1.30,.14,.34,TW,'lr'); s.quad([(-1.58,-1.34,.34),(1.58,-1.34,.34),(1.58,-1.34,1.20),(-1.58,-1.34,1.20)],GLASS,[(0,0),(1,0),(1,.4),(0,.4)]); s.box(-1.6,1.6,-1.37,-1.31,1.20,1.26,METAL,'lr'); s.box(-1.6,-1.44,-1.35,.05,.14,4.3,TW)
    s.quad([(-1.6,.05,0),(1.6,.05,0),(1.6,.05,4.4),(-1.6,.05,4.4)],SL); window(s,-1.1,1.1,.16,3.1,.03,3,None,.05,False); s.box(-1.6,1.6,-.06,.06,3.5,4.4,TW,'lr')
@mod
def Nest_P(s):         # podium of dark stone
    W,H=3.2,4.4; s.wall_hole(-W/2,W/2,0,H,-1.25,1.25,.70,3.7,.35,SL,SL); window(s,-1.25,1.25,.70,3.7,.30,2,2.2,.055,False); s.box(-W/2,W/2,-.16,.02,3.98,4.16,METAL,'lr'); s.box(-1.6,-1.46,-.22,.02,0,H,SL,'ud')
@mod
def Nest_G(s):         # tall glass of the hall
    W,H=3.2,4.4; s.pane(-1.57,-.03,.10,H-.08,.05); s.pane(.03,1.57,.10,H-.08,.05); s.box(-1.6,1.6,-.10,.10,0,.10,METAL,'lr'); s.box(-1.6,1.6,-.12,.10,H-.08,H,METAL,'lr'); s.box(-1.6,-1.5,-.34,.12,0,H,TW,'ud')
    for x in(-.03,1.54): s.box(x,x+.06,-.06,.10,.1,H-.08,METAL,'ud')
@mod
def Nest_Top(s): s.box(-1.6,1.6,-.40,.30,-.15,1.9,TW,'lr'); s.box(-1.6,1.6,-.46,.34,1.9,2.02,METAL,'lr'); s.box(-1.6,1.6,-.43,-.40,.2,.26,LED,'lr')
def build(name,fn,bevel=.008):
    s=K(); fn(s); me=bpy.data.meshes.new('SM_'+name); me.from_pydata(s.v,[],s.f)
    for n in NAMES: me.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
    uv=me.uv_layers.new(name='UVMap')
    for p,m,u in zip(me.polygons,s.m,s.uv):
        p.material_index=m; n=p.normal
        for k,li in enumerate(p.loop_indices):
            if u: uv.data[li].uv=u[k]; continue
            c=me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv=(c.x,c.z) if abs(n.y)>=max(abs(n.x),abs(n.z)) else ((c.y,c.z) if abs(n.x)>abs(n.z) else (c.x,c.y))
    ob=bpy.data.objects.new('SM_'+name,me); bpy.context.scene.collection.objects.link(ob)
    if bevel:
        b=ob.modifiers.new('B','BEVEL'); b.width=bevel; b.segments=1; b.limit_method='ANGLE'; b.angle_limit=math.radians(50); b.harden_normals=True; b.use_clamp_overlap=True
        for p in me.polygons: p.use_smooth=True
    return ob
