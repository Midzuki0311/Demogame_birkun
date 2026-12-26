# underground stations: platforms, halls, passages and stairs to the street
import sys,math,random,pickle,json,lzma
sys.path.insert(0,'/mnt/user-data/outputs/v12/mall'); from mesh import Mesh,parts,orient; from shapely.geometry import *; from shapely.ops import unary_union,linemerge; import numpy as np
R=random.Random(12); D=math.degrees
o=pickle.load(lzma.open('/mnt/user-data/uploads/Birkun/Tools/v11/osm2.pkl.xz')); N,W=o['N'],o['W']; BU=None; Z=pickle.load(open('/tmp/claude-0/s/377803463869/scratchpad/gr/zones.pkl','rb'))
SAFE=[(25,352),(-49.5,140.4),(51.66,-85.68),(-161,-121.3),(-358,-191.5)]; BU=unary_union([Z['bu'].buffer(.6)]+[Point(p).buffer(10) for p in SAFE]); RD=Z['road'].buffer(.35)
I={}; SIGN=[]; LIGHT=[]; M={}; ST=[]; DOOR=[]; CUT=[]; INFO=[]
def me(n): return M.setdefault(n,Mesh())
def put(n,x,y,z,front,sx=1,sy=1,sz=1): I.setdefault(n,[]).append((x*100,-y*100,z*100,-(D(front)+90),sx,sy,sz,R.random(),R.random()))
def light(x,y,z,i,r,c=(1,.92,.80)): LIGHT.append((round(x*100),round(-y*100),round(z*100),i,r,*c))
def sign(t,x,y,z,front,h,col=(1,.95,.88),glow=3): SIGN.append((t,round(x*100,1),round(-y*100,1),round(z*100,1),round(-D(front),2),round(h*100,1),*col,glow))
RED,BLUE,GREEN=(.80,.05,.03),(.03,.20,.80),(.04,.50,.12)
PZ=-10.5; UZ=-4.4; UC=-1.45
# name: centre, line colour, type of ceiling, lamp, column profile, materials (wall, column, floor a, floor b, accent)
S={
 'Xalqlar doʻstligi':dict(c=(-410,-288),a=54,l=RED,k='flat',lamp='cotton',col='round',w='White',cm='White',fa='Grey',fb='Red',p='Star'),
 "Oʻzbekiston":dict(c=(451,-283),a=86,l=BLUE,k='flat',lamp='cotton',col='flare',w='Sand',cm='White',fa='Dark',fb='Grey',p='Cotton'),
 'Paxtakor':dict(c=(590,352),a=-.4,l=RED,k='flat',lamp='panel',col='square',w='White',cm='Sand',fa='Grey',fb='Dark',p='Cotton2'),
 'Alisher Navoiy':dict(c=(528,489),a=84,l=BLUE,k='dome',lamp='dome',col='arch',w='White',cm='White',fa='Grey',fb='Red',p='Navoiy'),
 'Kosmonavtlar':dict(l=BLUE,k='vault',lamp='star',col='glass',w='Dark',cm='GlassBlue',fa='Dark',fb='Grey',p='Cosmos'),
 'Chorsu':dict(l=BLUE,k='dome',lamp='dome',col='oct',w='Sand',cm='Gold',fa='Red',fb='Dark',p='Star2'),
 "Gʻafur Gʻulom":dict(l=BLUE,k='flat',lamp='globe',col='round',w='White',cm='Blue',fa='Grey',fb='Dark',p='Majolica'),
 'Mustaqillik maydoni':dict(l=RED,k='flat',lamp='chand',col='round',w='White',cm='White',fa='Grey',fb='Dark',p='Star'),
 'Amir Temur xiyoboni':dict(l=RED,k='vault',lamp='chand',col='square',w='Sand',cm='Dark',fa='Dark',fb='Red',p='Girih'),
 'Yunus Rajabiy':dict(l=GREEN,k='flat',lamp='globe',col='flare',w='White',cm='White',fa='Grey',fb='Green',p='Music'),
 'Abdulla Qodiriy':dict(l=GREEN,k='flat',lamp='torch',col='oct',w='Sand',cm='Red',fa='Grey',fb='Dark',p='Girih'),
 'Minor':dict(l=GREEN,k='dome',lamp='dome',col='flare',w='White',cm='White',fa='Grey',fb='Blue',p='Navoiy'),
 'Bodomzor':dict(l=GREEN,k='flat',lamp='almond',col='flare',w='White',cm='Grey',fa='Grey',fb='Green',p='Almond'),
 'Hamid Olimjon':dict(l=RED,k='flat',lamp='torch',col='square',w='Sand',cm='Green',fa='Grey',fb='Red',p='Cotton'),
 'Pushkin':dict(l=RED,k='flat',lamp='torch',col='square',w='White',cm='White',fa='Dark',fb='Grey',p='Girih'),
 'Milliy bogʻ':dict(l=RED,k='flat',lamp='panel',col='oct',w='White',cm='Red',fa='Grey',fb='Dark',p='Almond'),
 'Novza':dict(l=RED,k='flat',lamp='ring',col='square',w='White',cm='Dark',fa='Grey',fb='Red',p='Girih'),
 'Mirzo Ulugʻbek':dict(l=RED,k='flat',lamp='star',col='round',w='White',cm='Blue',fa='Grey',fb='Blue',p='Cosmos2'),
 'Chilonzor':dict(l=RED,k='flat',lamp='chand',col='square',w='White',cm='White',fa='Grey',fb='Red',p='Majolica'),
 'Oybek':dict(l=BLUE,k='vault',lamp='ring',col='round',w='Sand',cm='Sand',fa='Dark',fb='Red',p='Star2'),
 'Mingoʻrik':dict(l=GREEN,k='flat',lamp='almond',col='round',w='White',cm='Green',fa='Grey',fb='Green',p='Almond'),
 'Toshkent':dict(l=BLUE,k='flat',lamp='panel',col='arch',w='Blue',cm='White',fa='Grey',fb='Blue',p='Navoiy'),
 'Tinchlik':dict(l=BLUE,k='flat',lamp='globe',col='square',w='White',cm='Sand',fa='Grey',fb='Dark',p='Cotton2'),
}
PROF=dict(round=[(0,.62),(.12,.62),(.16,.46),(4.1,.46),(4.4,.62),(5,.62)],square=[(0,.55),(.3,.55),(.32,.44),(4.5,.44),(4.6,.58),(5,.58)],oct=[(0,.6),(.25,.6),(.3,.46),(4.2,.46),(4.7,.72),(5,.72)],flare=[(0,.62),(.1,.62),(.14,.38),(2.9,.40),(3.7,.58),(4.4,1.05),(5,1.7)],glass=[(0,.62),(.2,.62),(.22,.5),(4.6,.5),(4.62,.62),(5,.62)],arch=[(0,.6),(.3,.6),(.34,.42),(3.0,.42),(3.2,.55),(3.35,.55)])
SEG=dict(round=28,square=4,oct=8,flare=24,glass=20,arch=16)
class F:       # frame of a station
    def __init__(s,c,a): s.c=c; s.a=math.radians(a); s.k,s.s=math.cos(s.a),math.sin(s.a)
    def __call__(s,u,v): return (s.c[0]+u*s.k-v*s.s,s.c[1]+u*s.s+v*s.k)
    def rect(s,u0,u1,v0,v1): return Polygon([s(u0,v0),s(u1,v0),s(u1,v1),s(u0,v1)])
    def box(s,m,u0,u1,v0,v1,z0,z1,mt,top=None): m.prism(s.rect(u0,u1,v0,v1),z0,z1,mt,top)
    def quad(s,m,P,mt): m.face([(*s(a,b),z) for a,b,z in P],mt)
    def both(s,m,P,mt): s.quad(m,P,mt); s.quad(m,P[::-1],mt)
def lathe(m,x,y,z,P,mt,n,rot=0.,cap=False):
    for (h0,r0),(h1,r1) in zip(P,P[1:]):
        for i in range(n):
            a,b=2*math.pi*i/n+rot,2*math.pi*(i+1)/n+rot; m.face([(x+r0*math.cos(a),y+r0*math.sin(a),z+h0),(x+r0*math.cos(b),y+r0*math.sin(b),z+h0),(x+r1*math.cos(b),y+r1*math.sin(b),z+h1),(x+r1*math.cos(a),y+r1*math.sin(a),z+h1)],mt)
def ball(m,x,y,z,r,mt,n=16,k=8,sq=1.): lathe(m,x,y,z,[(-r*sq*math.cos(math.pi*i/k),r*math.sin(math.pi*i/k)+1e-3) for i in range(k+1)],mt,n)
def steps(m,A,B,z0,z1,w,mt,side='MT_Steel',rail=True,walls=None):       # A low end, B high end
    L=math.dist(A,B); n=max(2,round((z1-z0)/.16)); a=math.atan2(B[1]-A[1],B[0]-A[0]); f=F(A,D(a)); h=(z1-z0)/n; r=L/n
    for i in range(n):
        f.quad(m,[(i*r,-w/2,z0+h*i),(i*r,w/2,z0+h*i),(i*r,w/2,z0+h*(i+1)),(i*r,-w/2,z0+h*(i+1))][::-1],'MT_StepV'); f.quad(m,[(i*r,-w/2,z0+h*(i+1)),((i+1)*r,-w/2,z0+h*(i+1)),((i+1)*r,w/2,z0+h*(i+1)),(i*r,w/2,z0+h*(i+1))],mt)
    f.quad(m,[(0,-w/2,z0-.35),(0,w/2,z0-.35),(L,w/2,z1-.35),(L,-w/2,z1-.35)],'MT_Dark')
    if rail:
        for v in ((-w/2+.07,0,w/2-.07) if w>4 else (-w/2+.07,w/2-.07)):
            for i in range(0,n+1,4): f.box(m,i*r-.02,i*r+.02,v-.02,v+.02,z0+h*i,z0+h*i+.95,side)
            P=[(0,z0+.92),(L,z1+.92)]
            for d in(-.03,.03): f.quad(m,[(0,v-.03,z0+.95+d),(L,v-.03,z1+.95+d),(L,v+.03,z1+.95+d),(0,v+.03,z0+.95+d)][::1 if d>0 else -1],side); f.quad(m,[(0,v+d,z0+.92),(L,v+d,z1+.92),(L,v+d,z1+.98),(0,v+d,z0+.98)][::-1 if d>0 else 1],side)
    return f,L
def station(nm,q):
    f=F(q['c'],q['a']); id_=''.join(ch for ch in nm if ch.isascii() and ch.isalnum()); m=me('MT_'+id_); z=PZ; H=5.4; wl,cm,fa,fb='MT_'+q['w'],'MT_'+q['cm'],'MT_F'+q['fa'],'MT_F'+q['fb']; pn='MTP_'+q['p']; L=52; q['f']=f; ends=q['ends']
    stairs=[e for e in(1,-1) if e in ends]; hol=[f.rect(*sorted((e*40.2,e*50)),-2.7,2.7) for e in stairs]; near=q['near']
    # platform with a pattern
    m.flat(f.rect(-L,L,-4.55,4.55),z,fa)
    for s in(1,-1):
        m.flat(f.rect(-L,L,*sorted((s*4.95,s*5.0))),z,'MT_White'); m.flat(f.rect(-L,L,*sorted((s*4.55,s*4.95))),z,'MT_Yellow'); f.quad(m,[(-L,s*5,z-1.15),(L,s*5,z-1.15),(L,s*5,z),(-L,s*5,z)][::1 if s<0 else -1],'MT_Conc')
        m.flat(f.rect(-L-14,L+14,*sorted((s*5,s*9.3))),z-1.15,'MT_Bed')
        for r in(6.35,7.95): f.box(m,-L-14,L+14,*sorted((s*r,s*(r+.07))),z-1.15,z-.98,'MT_Rail')
        for u in range(-65,66,1): f.box(m,u-.12,u+.12,*sorted((s*5.7,s*8.6)),z-1.15,z-1.10,'MT_Wood')
        f.box(m,-L-14,L+14,*sorted((s*9.0,s*9.1)),z-.75,z-.65,'MT_Yellow')
        # wall behind the track: plinth, picture, cornice
        O=1 if s<0 else -1; wq=lambda u0,u1,z0,z1,mt,d=0: f.quad(m,[(u0,s*(9.3-d),z0),(u1,s*(9.3-d),z0),(u1,s*(9.3-d),z1),(u0,s*(9.3-d),z1)][::-O],mt)
        wq(-L,L,z-1.15,z+.2,'MT_FDark'); wq(-L,L,z+.2,z+3.1,pn); wq(-L,L,z+3.1,z+H,wl)
        for zz in(z+.2,z+3.1): f.box(m,-L,L,*sorted((s*9.3,s*9.18)),zz-.05,zz+.05,'MT_Gold')
        for u in range(-48,49,6): f.box(m,u-.16,u+.16,*sorted((s*9.3,s*9.08)),z-.2,z+H,cm if q['cm'] not in('GlassBlue',) else 'MT_White')
        for u in(-39,-13,13,39): f.box(m,u-3.2,u+3.2,*sorted((s*9.17,s*9.05)),z+1.55,z+2.25,'MT_FDark'); sign(nm.upper(),*f(u,s*9.0),z+1.9,f.a-math.pi/2*s,.34,(1,.97,.9),2.2)
        f.box(m,-L,L,*sorted((s*9.3,s*9.15)),z+3.4,z+3.52,'MT_Line'+('R' if q['l']==RED else 'B' if q['l']==BLUE else 'G'))
        for e in(1,-1):     # tunnels
            f.both(m,[(e*(L+13.9),s*4.9,z-1.3),(e*(L+13.9),s*9.4,z-1.3),(e*(L+13.9),s*9.4,z+5),(e*(L+13.9),s*4.9,z+5)],'MT_Black'); u0,u1=sorted((e*L,e*(L+14))); f.quad(m,[(u0,s*9.3,z-1.15),(u1,s*9.3,z-1.15),(u1,s*9.3,z+3.4),(u0,s*9.3,z+3.4)][::-O],'MT_Conc'); f.quad(m,[(u0,s*5,z-1.15),(u1,s*5,z-1.15),(u1,s*5,z+3.4),(u0,s*5,z+3.4)][::O],'MT_Conc'); f.quad(m,[(u0,s*5,z+3.4),(u1,s*5,z+3.4),(u1,s*9.3,z+3.4),(u0,s*9.3,z+3.4)][::-1 if s>0 else 1],'MT_Conc'); f.quad(m,[(e*(L+14),s*5,z-1.15),(e*(L+14),s*9.3,z-1.15),(e*(L+14),s*9.3,z+3.4),(e*(L+14),s*5,z+3.4)][::1 if s*e<0 else -1],'MT_Black'); f.quad(m,[(e*L,s*5,z+3.4),(e*L,s*9.3,z+3.4),(e*L,s*9.3,z+H),(e*L,s*5,z+H)][::1 if s*e<0 else -1],wl)
    for u in range(-48,49,6): m.flat(f.rect(u-.45,u+.45,-4.5,4.5),z+.004,fb)
    for v in(-1.6,1.6): m.flat(f.rect(-L,L,v-.12,v+.12),z+.006,fb)
    for e in(1,-1):
        if e in stairs: continue
        f.box(m,*sorted((e*L,e*(L+.4))),-5,5,z,z+H,wl); f.box(m,*sorted((e*(L-.06),e*L)),-.9,.9,z,z+2.2,'MT_FDark')
    ho=unary_union(hol) if hol else Polygon(); k=q['k']
    # ceilings
    if k=='flat':
        m.flat(f.rect(-L,L,-9.3,9.3)-ho,z+H,'MT_Ceil',False)
        for u in range(-48,49,6):
            if any(abs(u-e*45)<6 for e in stairs): f.box(m,u-.25,u+.25,-9.3,-2.9,z+H-.40,z+H,'MT_Ceil'); f.box(m,u-.25,u+.25,2.9,9.3,z+H-.40,z+H,'MT_Ceil')
            else: f.box(m,u-.25,u+.25,-9.3,9.3,z+H-.40,z+H,'MT_Ceil')
        for v in(-3.4,3.4): f.box(m,-L,L,v-.3,v+.3,z+H-.45,z+H,'MT_Ceil')
    elif k=='vault':
        P=[(t,z+3.3+2.1*math.cos(t/9.3*math.pi/2)**.8) for t in np.linspace(-9.3,9.3,25)]
        for (a,za),(b,zb) in zip(P,P[1:]):
            for u in range(-52,52,4):
                if any(min(abs(e),1) and (e*u+ (4 if e<0 else 0))>=0 and 38<abs(u+2)<52 for e in stairs) and abs((a+b)/2)<2.7: continue
                f.quad(m,[(u,a,za),(u,b,zb),(u+4,b,zb),(u+4,a,za)],'MT_Ceil' if q['p']!='Cosmos' else 'MTP_Sky')
        for u in range(-48,49,6):
            for (a,za),(b,zb) in zip(P,P[1:]):
                if any(abs(u-e*45)<6 for e in stairs) and abs((a+b)/2)<2.8: continue
                f.quad(m,[(u-.2,a,za-.22),(u-.2,b,zb-.22),(u+.2,b,zb-.22),(u+.2,a,za-.22)],'MT_Gold' if q['p']=='Girih' else 'MT_White'); [f.quad(m,[(uu,a,za-.22),(uu,b,zb-.22),(uu,b,zb),(uu,a,za)][::d],'MT_White') for uu,d in((u-.2,1),(u+.2,-1))]
    else:
        circ=[f(u,0) for u in range(-45,46,6) if not any(abs(u-e*45)<7 for e in stairs)]; C=unary_union([Point(p).buffer(2.45,quad_segs=8) for p in circ]); m.flat(f.rect(-L,L,-9.3,9.3)-ho-C,z+H-.35,'MT_Ceil',False)
        for x,y in circ:
            Q=[(z+H-.35-0,2.45),(z+H-.05,2.38),(z+H+.25,2.0),(z+H+.45,1.35),(z+H+.55,.6),(z+H+.57,.02)]
            for (z0,r0),(z1,r1) in zip(Q,Q[1:]):
                for i in range(32): a,b=2*math.pi*i/32,2*math.pi*(i+1)/32; m.face([(x+r0*math.cos(b),y+r0*math.sin(b),z0),(x+r0*math.cos(a),y+r0*math.sin(a),z0),(x+r1*math.cos(a),y+r1*math.sin(a),z1),(x+r1*math.cos(b),y+r1*math.sin(b),z1)],pn if z0<z+H+.2 and z0>z+H-.2 else 'MT_White')
            lathe(m,x,y,z+H-.40,[(0,2.62),(.04,2.62),(.06,2.45)],'MT_Gold',32); lathe(m,x,y,z+H-.02,[(0,2.30),(.05,2.33)],'MT_LED',32); lathe(m,x,y,z+H-.45,[(0,.30),(.35,.42),(.9,.06)],'MT_LED',14)
    # columns
    us=[u for u in range(-48,49,6)]
    for u in us:
        for v in(-3.4,3.4):
            x,y=f(u,v); P=PROF[q['col']]; n=SEG[q['col']]; top={'flat':H-.45,'vault':3.3+2.1*math.cos(3.4/9.3*math.pi/2)**.8-.1,'dome':H-.35}[k]; sc=top/5.0 if q['col']!='arch' else 1
            lathe(m,x,y,z,[(h*sc,r*(1.35 if n==4 else 1)) for h,r in P],cm,n,f.a+(math.pi/4 if n==4 else 0)); lathe(m,x,y,z,[(0,(P[0][1]+.05)*(1.35 if n==4 else 1)),(.14,(P[0][1]+.05)*(1.35 if n==4 else 1)),(.16,P[0][1]*(1.3 if n==4 else 1))],'MT_FDark',n,f.a+(math.pi/4 if n==4 else 0))
            if q['col'] in('round','square','oct'): lathe(m,x,y,z+1.1*sc,[(0,(.465 if n!=4 else .60)),(.0,(.50 if n!=4 else .64)),(.10,(.50 if n!=4 else .64)),(.10,(.465 if n!=4 else .60))],'MT_Gold',n,f.a+(math.pi/4 if n==4 else 0))
            if q['col']=='glass': lathe(m,x,y,z,[(.25,.44),(4.4,.44)],'MT_LEDB',12)
    if q['col']=='arch':
        for v in(-3.4,3.4):
            for u0,u1 in zip(us,us[1:]):
                if any(38<abs(e*u0+0)<50 and u0*e>0 for e in stairs) and False: continue
                P=[(u0+.42+(u1-u0-.84)*t,z+3.3+1.35*math.sin(math.pi*t)**.62) for t in np.linspace(0,1,15)]; top=z+H-.35
                for (a,za),(b,zb) in zip(P,P[1:]):
                    for vv,d in((v-.3,1),(v+.3,-1)): f.quad(m,[(a,vv,za),(b,vv,zb),(b,vv,top),(a,vv,top)][::d],'MT_White' if abs(vv)<3.4 else wl)
                    f.quad(m,[(a,v-.3,za),(a,v+.3,za),(b,v+.3,zb),(b,v-.3,zb)],pn)
            for u in us: f.box(m,u-.43,u+.43,v-.3,v+.3,z+3.3,z+H-.35,'MT_White')
    # lamps
    for u in range(-45,46,6):
        if any(abs(u-e*45)<7 for e in stairs) or k=='dome': continue
        x,y=f(u,0); t=q['lamp']; top=z+(H if k=='flat' else 5.35)
        if t=='panel': f.box(m,u-1.5,u+1.5,-1.1,1.1,top-.14,top-.02,'MT_White'); f.box(m,u-1.4,u+1.4,-1,1,top-.16,top-.13,'MT_LED')
        elif t=='globe': [ (lathe(m,*f(u+a,b),top-.9,[(0,.015),(.9,.015)],'MT_Gold',6),ball(m,*f(u+a,b),top-1.05,.24,'MT_LED')) for a in(-1,1) for b in(-1.2,1.2)]
        elif t=='cotton': [ (lathe(m,*f(u+a,0),top-.55,[(0,.02),(.55,.03)],'MT_Gold',6),[ball(m,f(u+a,0)[0]+.22*math.cos(i*1.571+.4),f(u+a,0)[1]+.22*math.sin(i*1.571+.4),top-.72,.24,'MT_LED',12,6) for i in range(4)],lathe(m,*f(u+a,0),top-.58,[(0,.42),(.12,.16),(.2,.02)],'MT_Gold',5)) for a in(-1.5,1.5)]
        elif t=='chand':
            for r,h,n in((1.15,1.05,14),(.72,.80,10),(.34,.58,6)): lathe(m,x,y,top-h,[(0,r),(.06,r+.02),(.06,r-.05),(0,r-.05),(0,r)],'MT_Gold',24); [(lathe(m,x+r*math.cos(i*6.2832/n),y+r*math.sin(i*6.2832/n),top-h+.06,[(0,.035),(.17,.045),(.24,.008)],'MT_LED',8)) for i in range(n)]
            lathe(m,x,y,top-1.2,[(0,.02),(.05,.12),(.25,.05),(1.2,.03)],'MT_Gold',10)
        elif t=='star':
            for i in range(9): a=i*2.4; ball(m,*f(u+R.uniform(-2.6,2.6),R.uniform(-2.2,2.2)),top-R.uniform(.1,.35),R.uniform(.05,.14),'MT_LED',8,5)
        elif t=='ring': lathe(m,x,y,top-.6,[(0,1.5),(.10,1.5),(.10,1.32),(0,1.32),(0,1.5)],'MT_LED',36); [lathe(m,x+1.4*math.cos(i*2.09),y+1.4*math.sin(i*2.09),top-.5,[(0,.01),(.5,.01)],'MT_Steel',5) for i in range(3)]
        elif t=='almond': [(lathe(m,x+.75*math.cos(i*1.2566),y+.75*math.sin(i*1.2566),top-.85,[(0,.02),(.12,.16),(.32,.20),(.55,.10),(.70,.015)],'MT_LED',12),lathe(m,x+.75*math.cos(i*1.2566),y+.75*math.sin(i*1.2566),top-.2,[(0,.05),(.2,.03)],'MT_Gold',8)) for i in range(5)]
        elif t=='torch':
            for v in(-3.4,3.4):
                for s in(1,-1): x1,y1=f(u-3,v+s*.75); lathe(m,x1,y1,z+2.4,[(0,.03),(.25,.10),(.3,.14)],'MT_Gold',10); ball(m,x1,y1,z+2.88,.20,'MT_LED',12,6,1.25)
            f.box(m,u-1.6,u+1.6,-.35,.35,top-.10,top-.02,'MT_LED')
    lc=(.80,.90,1) if q['p'] in('Cosmos','Cosmos2') else (1,.90,.74) if q['w']=='Sand' else (1,.96,.90)
    for u in range(-45,46,10): light(*f(u,0),z+3.9,80,1500,lc)
    for u in range(-40,41,20): [light(*f(u,v),z+3.5,30,1100,lc) for v in(-7.2,7.2)]
    # benches and boards
    for u in(-33,-21,-9,9,21,33): put('MT_Bench',*f(u,.55 if (u//3)%2 else -.55),z,f.a+math.pi/2)
    for u in(-27,27): put('PH_TrashCan',*f(u,0),z,f.a)
    for u in(-15,15): f.box(m,u-.05,u+.05,-.9,.9,z+.5,z+2.1,'MT_FDark'); f.box(m,u-.07,u+.07,-.82,.82,z+.6,z+2.0,'MTP_Map'); f.box(m,u-.05,u+.05,-.95,-.88,z,z+2.15,'MT_Steel'); f.box(m,u-.05,u+.05,.88,.95,z,z+2.15,'MT_Steel')
    for i in range(5): put('MT_Car',*f(-39.0+i*19.5,7.17),z+.02,f.a-math.pi/2); put('MT_CarGlass',*f(-39.0+i*19.5,7.17),z+.02,f.a-math.pi/2)
    for i in range(5): light(*f(-39+i*19.5,7.2),z+2.1,9,650,(.95,.98,1))
    ST.append((nm,*f(2,0),z,-D(f.a),q['l']))
    # ends: stairs up, hall with turnstiles
    G=[]; op=[]
    for e in stairs:
        A,B=f(e*40.4,0),f(e*50.4,0); steps(m,A,B,z,UZ,5.2,'MT_FGrey')
        for v,d in((-2.7,1),(2.7,-1)): f.both(m,[(e*40.2,v,z+H-.5),(e*50.45,v,z+H-.5),(e*50.45,v,UC),(e*40.2,v,UC)][::d*e],wl); f.box(m,*sorted((e*40.4,e*50.4)),v-.10 if v<0 else v-.05,v+.05 if v<0 else v+.10,z,z+.02,'MT_FDark')
        for v in(-2.66,2.66):   # side of the flight
            P=[(e*40.4,z),(e*50.4,z),(e*50.4,UZ)]; [f.quad(m,[(P[0][0],v,P[0][1]),(P[1][0],v,P[1][1]),(P[2][0],v,P[2][1]),(P[2][0],v,P[2][1])][::dd],wl) for dd in(1,-1)]
        f.both(m,[(e*40.2,-2.7,z+H-.5),(e*40.2,2.7,z+H-.5),(e*40.2,2.7,UC),(e*40.2,-2.7,UC)][::e],wl); m.flat(f.rect(*sorted((e*40.2,e*50.45)),-2.7,2.7),UC,'MT_Ceil',False); f.box(m,*sorted((e*50.4,e*52.4)),-5,5,z,z+H,wl); light(*f(e*45,0),UC-.5,20,900)
        hall=f.rect(*sorted((e*50.4,e*68)),-8,8); G.append(hall); op.append(f.rect(*sorted((e*49.9,e*50.9)),-2.6,2.6))
        for i in range(9):
            v=-5.6+i*1.4; f.box(m,*sorted((e*56,e*57.5)),v-.12,v+.12,UZ,UZ+1.02,'MT_Steel'); f.box(m,*sorted((e*56.1,e*56.5)),v-.10,v+.10,UZ+1.02,UZ+1.05,'MT_LEDG' if i%2 else 'MT_LEDR')
        for v in(-7.0,7.0): f.box(m,*sorted((e*56.6,e*56.7)),*sorted((v*1.14,v-.7*np.sign(v)*1)),UZ,UZ+1.1,'MT_Steel')
        # ticket office
        f.box(m,*sorted((e*61,e*66)),5.4,8,UZ,UZ+1.0,wl); f.box(m,*sorted((e*61,e*66)),5.4,5.5,UZ+2.2,UC,wl); f.box(m,*sorted((e*61,e*66)),5.42,5.45,UZ+1.0,UZ+2.2,'IN_Glass'); sign('KASSA',*f(e*63.5,5.36),UZ+2.5,f.a-math.pi/2,.22,(1,.9,.6),4)
        put('FU_Fridge',*f(e*63,-7.4),UZ,f.a+math.pi/2); put('FU_ScreenWall',*f(e*66,-7.6),UZ,f.a+math.pi/2); put('PH_TrashCan',*f(e*59.5,7.4),UZ,0)
        for u in(53.5,59.5,65): [light(*f(e*u,v),UC-.4,20,850) for v in(-4,4)]
        [put('FU_Panel',*f(e*u,v),UC-.02,f.a) for u in range(52,68,3) for v in(-6,-3,0,3,6)]
        sign(nm.upper(),*f(e*50.35+e*.2,0),UC-.32,f.a+(0 if e>0 else math.pi),.30,(1,.97,.9),3)
    cors=[LineString(c) for c in q.get('cor',[])]
    if not near:
        for e in stairs:
            c=[f(e*67,0),f(e*82,0)]; cors.append(LineString(c)); fx,fy=f(e*81.9,0); f.box(m,*sorted((e*81.9,e*82.2)),-2.4,2.4,UZ,UC,'MT_FDark'); f.box(m,*sorted((e*81.8,e*81.95)),-1.7,1.7,UZ,UZ+2.5,'MT_Steel'); f.box(m,*sorted((e*81.78,e*81.9)),-.02,.02,UZ,UZ+2.5,'MT_Black'); sign('CHIQISH / ВЫХОД',*f(e*81.7,0),UZ+2.7,f.a+(math.pi if e>0 else 0),.20,(.3,1,.4),5); DOOR.append(('up',nm,*f(e*80.4,0),UZ,-D(f.a)+(180 if e>0 else 0)))
    ex=[]
    def free(tp,bt):      # the stairs may stand only on open ground
        d=math.atan2(bt[1]-tp[1],bt[0]-tp[0]); best=None
        for r in np.arange(0,34,1.):
            for k in range(1 if r==0 else 16):
                for da in(0,.35,-.35,.8,-.8,1.57,-1.57):
                    a=k/16*6.2832; t=(tp[0]+r*math.cos(a),tp[1]+r*math.sin(a)); e=d+da; b=(t[0]+math.cos(e)*8.4,t[1]+math.sin(e)*8.4); g=LineString([(t[0]-math.cos(e)*2.2,t[1]-math.sin(e)*2.2),b]).buffer(2.5,cap_style=2)
                    if g.intersection(BU).area<.01 and g.intersection(RD).area<.01 and not any(g.intersects(h.buffer(1)) for h in G):
                        c=r+abs(da)*3+LineString([b,bt]).length*.15
                        if best is None or c<best[0]: best=(c,t,(b[0]+math.cos(e)*1.6,b[1]+math.sin(e)*1.6))
            if best and r>best[0]: break
        return best
    fe=[]
    for tp,bt in q.get('ent',[]):
        b=free(tp,bt)
        if b and math.dist(b[1],tp)>.3: print('moved',nm,[round(v) for v in tp],'->',[round(v,1) for v in b[1]]); cors.append(LineString([b[2],bt])); fe.append((b[1],b[2]))
        else: fe.append((tp,bt)); print('no place',nm,tp) if not b else None
    for tp,bt in fe:      # stairs to the street: top point, a point of the passage below
        d=math.atan2(bt[1]-tp[1],bt[0]-tp[0]); L_=8.4; B=(tp[0]+math.cos(d)*L_,tp[1]+math.sin(d)*L_); g=F(B,D(d)+180); w=3.4
        cors.append(LineString([(B[0]+math.cos(d)*.0,B[1]+math.sin(d)*.0),(B[0]+math.cos(d)*1.5,B[1]+math.sin(d)*1.5),bt])); steps(m,B,tp,UZ,.06,w,'MT_FGrey',walls=True); op.append(g.rect(-.6,.25,-w/2,w/2)); ex.append((g,w)); CUT.append(list(g.rect(2.3,L_+.02,-w/2-.18,w/2+.18).exterior.coords)[:4]); HM=.05
        for v,dd in((-w/2,1),(w/2,-1)): g.both(m,[(0,v,UZ),(L_,v,.0),(L_,v,.2),(0,v,.2)][::dd] if False else [(-.02,v,UZ-.1),(L_,v,-.4),(L_,v,.98),(-.02,v,.98)][::dd],'MTP_Tile')
        for v in(-w/2-.18,w/2): g.box(m,2.2,L_+.1,v,v+.18,-.35,1.0,'MT_FGrey'); g.box(m,2.15,L_+.15,v-.04,v+.22,1.0,1.07,'MT_FDark')
        g.box(m,2.12,2.30,-w/2-.18,w/2+.18,-.32,1.0,'MT_FGrey'); m.flat(g.rect(-.02,2.3,-w/2,w/2),-.30,'MT_Ceil',False); g.both(m,[(-.02,-w/2,UC-.05),(-.02,w/2,UC-.05),(-.02,w/2,-.30),(-.02,-w/2,-.30)],'MT_Ceil')
        for u in(2.25,5.3,L_): [g.box(m,u-.06,u+.06,v-.06,v+.06,1.0,2.75,'MT_Steel') for v in(-w/2-.09,w/2+.09)]
        for v in(-w/2-.09,w/2+.09): g.box(m,2.2,L_+.9,v-.05,v+.05,2.72,2.84,'MT_Steel')
        g.box(m,1.8,L_+1.0,-w/2-.3,w/2+.3,2.86,2.90,'IN_Glass'); [g.box(m,u-.03,u+.03,-w/2-.3,w/2+.3,2.80,2.86,'MT_Steel') for u in np.arange(2.2,L_+1,.9)]; g.box(m,2.22,2.26,-w/2,w/2,1.05,2.72,'IN_Glass')
        g.box(m,L_+.86,L_+.98,-w/2-.1,w/2+.1,2.42,2.84,'MT_LineR' if q['l']==RED else 'MT_LineB' if q['l']==BLUE else 'MT_LineG'); sign('METRO  '+nm.upper(),*g(L_+1.0,0),2.63,g.a,.17,(1,1,1),6); X,Y=g(L_+.6,w/2+1.1); lathe(m,X,Y,0,[(0,.09),(3.4,.07)],'MT_Steel',12); g.box(m,L_+.55,L_+.65,w/2+.55,w/2+1.65,3.2,4.3,'MT_LineR' if q['l']==RED else 'MT_LineB'); sign('M',*g(L_+.68,w/2+1.1),3.75,g.a,.62,(1,1,1),9); sign('M',*g(L_+.52,w/2+1.1),3.75,g.a+math.pi,.62,(1,1,1),9)
        light(*g(2.5,0),-.9,16,800); light(*g(7,0),2.5,14,700,(.9,.95,1)); INFO.append((nm,tp))
    U=unary_union([h.buffer(.01) for h in G]+[c.buffer(2.3,cap_style=2,join_style=2) for c in cors]+[Point(p).buffer(2.3,quad_segs=3) for c in cors for p in list(c.coords)[1:-1]]); U=U-unary_union([g.rect(.0,9,-w/2,w/2) for g,w in ex]) if ex else U
    P=me('MU_'+id_); OP=unary_union(op).buffer(.03) if op else Polygon(); U=U.simplify(.02)
    P.flat(U,UZ,fa); P.flat(U,UC,'MT_Ceil',False)
    for g_ in parts(U):
        for r in [orient(g_).exterior,*orient(g_).interiors]:
            for a,b in zip(r.coords,list(r.coords)[1:]):
                s=LineString([a,b])-OP
                for t in ([s] if s.geom_type=='LineString' else s.geoms):
                    if t.is_empty or t.length<.03: continue
                    a_,b_=t.coords[0],t.coords[-1]; P.face([(*a_,UZ),(*b_,UZ),(*b_,UZ+.25),(*a_,UZ+.25)][::-1],'MT_FDark'); P.face([(*a_,UZ+.25),(*b_,UZ+.25),(*b_,UZ+2.2),(*a_,UZ+2.2)][::-1],'MTP_Tile'); P.face([(*a_,UZ+2.2),(*b_,UZ+2.2),(*b_,UC),(*a_,UC)][::-1],wl)
    for c in cors:
        n=int(c.length/3.4)
        for i in range(n+1):
            p=c.interpolate((i+.5)*c.length/(n+1)); 
            if U.buffer(-1).contains(p): put('FU_Panel',p.x,p.y,UC-.02,f.a); (light(p.x,p.y,UC-.4,17,850) if i%2==0 else None)
        if c.length>12:
            for i in range(int(c.length/9)):
                p=c.interpolate(6+i*9); p2=c.interpolate(6+i*9+.3); a=math.atan2(p2.y-p.y,p2.x-p.x); s=1 if i%2 else -1; x,y=p.x-math.sin(a)*s*2.24,p.y+math.cos(a)*s*2.24; g=F((x,y),D(a))
                if U.boundary.distance(Point(x,y))<.15 and not OP.buffer(1.5).contains(Point(x,y)): g.box(P,-1.0,1.0,-.05,.05,UZ+.75,UZ+2.15,'MT_FDark'); g.box(P,-.92,.92,*( (-.07,-.05) if s>0 else (.05,.07)),UZ+.83,UZ+2.07,'MTP_Map' if i%3==0 else 'MTP_Ad')
near={'Xalqlar doʻstligi':dict(ends=(1,-1),cor=[[(-451,-344.5),(-455.5,-352),(-459,-364)],[(-459,-364),(-467,-357),(-484,-342),(-496,-341)],[(-459,-364),(-453,-374)],[(-455.5,-354),(-432,-346),(-413,-338.5)],[(-370.6,-233.6),(-366,-224)]],ent=[((-357,-193),(-365,-221)),((-391.3,-336.3),(-402,-336.4)),((-454.1,-390.9),(-453,-376)),((-508.6,-340.7),(-495,-341)),((-404.5,-352.5),(-413,-339))]),
 "Oʻzbekiston":dict(ends=(1,-1),cor=[[(455.6,-215.5),(459,-201),(462,-168)],[(437,-177),(438,-166),(462,-168),(484,-170),(482.6,-186)],[(447,-350.5),(447,-352)],[(424.4,-368),(425,-350),(447,-351),(477,-350),(476,-364),(475.3,-372)],[(425,-350),(426.5,-318),(420,-315)],[(477,-350),(480,-323)]],ent=[((481.2,-204.5),(482.4,-188)),((435.9,-190.5),(437,-176)),((473.8,-391.7),(475.2,-374)),((423.4,-385),(424.3,-370)),((403.9,-314.7),(418,-315)),((480.7,-309),(480.2,-323))]),
 'Paxtakor':dict(ends=(1,-1),cor=[[(522.5,352.5),(513,354),(510,338),(549,333)],[(513,354),(515,392),(520.6,421)],[(657.5,351.5),(679,351.5)],[(510,338),(486,334),(476,318),(475.5,306)],[(486,334),(480,340)]],ent=[((566.5,331),(552,332.7)),((678.2,337),(679.2,351)),((474.5,290),(475.4,306)),((473.5,350),(481.5,338))]),
 'Alisher Navoiy':dict(ends=(1,-1),cor=[[(535.2,556),(538,578),(540,595)],[(509,597.5),(540,595),(556,594.2)]],ent=[((557.7,611),(557.2,595)),((508.7,613),(508.2,598))])}
def line_at(x,y):
    best=None
    for t,p in W:
        if t.get('railway')!='subway': continue
        for a,b in zip(p,p[1:]):
            L=math.dist(a,b)
            if L<5: continue
            d=LineString([a,b]).distance(Point(x,y)); 
            if best is None or d<best[0]: best=(d,D(math.atan2(b[1]-a[1],b[0]-a[0])))
    return best[1] if best else 0
OS={t['name'].replace("'","ʻ").replace('‘','ʻ'):p for t,p in N if t.get('station')=='subway' and t.get('name')}; OS.update({k:v for k,v in {'Mustaqillik maydoni':(1928,49)}.items()})
GATES={'Amir Temur xiyoboni':(2840.52,-242.36,2.98),'Bodomzor':(3081.37,2586.85,1.45),'Chorsu':(-1033.25,1198.41,-2.62),"Gʻafur Gʻulom":(-182.53,1420.22,-1.747),'Hamid Olimjon':(3919.73,341.47,2.095),'Kosmonavtlar':(1512.34,-1048.2,-2.24),'Milliy bogʻ':(-1019.3,-1171.95,-.723),'Mingoʻrik':(2103.91,-1681.39,-2.46),'Mirzo Ulugʻbek':(-2875.97,-3526.13,1.32),'Mustaqillik maydoni':(1827.79,120.72,-.33),'Novza':(-2154.68,-2533.56,-.718),'Oybek':(2043.67,-1720.28,3.065),'Toshkent':(3419.36,-2298.96,-.866),'Yunus Rajabiy':(3044.33,-125.92,-1.05),'Abdulla Qodiriy':(2899.12,721.86,1.415),'Minor':(2957,1297,-1.6),'Pushkin':None,'Chilonzor':(-3694,-4481,2.4),'Tinchlik':(-2453,1977,2.4)}
ent0={}
for t,p in N:
    if t.get('railway')=='subway_entrance': ent0.setdefault('x',[]).append(p)
for nm,q in S.items():
    q['near']=nm in near
    if nm in near: q.update(near[nm])
    else:
        c=OS.get(nm) or OS.get(nm.replace('ʻ',"'")); 
        if not c: print('no place',nm); continue
        q['c']=c; q['a']=line_at(*c); q['ends']=(1,); g=GATES.get(nm)
        if not g: e=min(ent0['x'],key=lambda p:math.dist(p,c)); g=(*e,math.atan2(e[1]-c[1],e[0]-c[0]))
        DOOR.append(('gate',nm,g[0],g[1],0.,-D(g[2]),q['l']))
    station(nm,q)
# are the stairs on free ground?
bu=Z['bu']; rd=Z['road']
for c,(nm,tp) in zip(CUT,INFO): g=Polygon(c); print(nm,[round(v) for v in tp],'road %.1f house %.1f'%(g.intersection(rd).area,g.intersection(bu).area))
print(len(ST),'stations',{k:len(v) for k,v in I.items()},'lights',len(LIGHT),'faces',sum(len(v.f) for v in M.values()))
json.dump(dict(I=I,S=SIGN,L=LIGHT,T=ST,D=DOOR,CUT=CUT),open('metro.json','w')); pickle.dump({k:v.dump() for k,v in M.items()},open('metro.pkl','wb')); print(sorted({str(m) for v in M.values() for m in v.mats}))
