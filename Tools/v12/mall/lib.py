import sys,random,json,pickle,zlib
from plan import *; from mesh import Mesh,parts,orient
from shapely.ops import linemerge
R=random.Random(2024); D=math.degrees
I={}; SIGN=[]; LIGHT=[]; M={}; CARS=[]
def me(n): return M.setdefault(n,Mesh())
TYP=None; RS=random.Random(77)
SUB=dict(super=dict(FU_WallShelf=['FU_WallShelf','GD_WallFood','GD_WallTea'],FU_Gondola=['FU_Gondola','GD_GondolaB','GD_GondolaC'],FU_Stall=['GD_Produce'],FU_Table=['GD_Produce']),fashion=dict(FU_WallShelf=['FU_WallRack']),sport=dict(FU_WallShelf=['GD_Shoes'],FU_Gondola=['FU_Table']),shoes=dict(FU_WallShelf=['GD_Shoes']),perfume=dict(FU_WallShelf=['GD_Perfume']),jewel=dict(FU_WallShelf=['GD_Perfume']),tech=dict(FU_WallShelf=['GD_TechShelf'],FU_Table=['GD_TechTable']),home=dict(FU_WallShelf=['GD_Home'],FU_Bookcase=['GD_Home'],FU_Gondola=['HM_Table']),kids=dict(FU_WallShelf=['GD_Toys'],FU_Gondola=['FU_Table']),book=dict(FU_Table=['GD_BookTable'],FU_Gondola=['GD_BookTable']),cafe=dict(FU_Bookcase=['GD_Bar']),food=dict(FU_Bookcase=['GD_Bar']),fast=dict(FU_WallShelf=['GD_Kitchen']),mini=dict(FU_WallShelf=['FU_WallShelf','GD_WallFood','GD_WallTea'],FU_Gondola=['FU_Gondola','GD_GondolaB','GD_GondolaC'],FU_Table=['GD_Produce']))
def goods(n): n_=SUB.get(TYP,{}).get(n); return RS.choice(n_) if n_ else n
def put(n,x,y,z,front,sx=1,sy=1,sz=1,c0=None,c1=None):      # front: map angle the front looks at
    n=goods(n); phi=D(front)+90; I.setdefault(n,[]).append((x*100,-y*100,z*100,-phi,sx,sy,sz,R.random() if c0 is None else c0,R.random() if c1 is None else c1))
def light(x,y,z,i,r,c=(1,.90,.76)): LIGHT.append((round(x*100),round(-y*100),round(z*100),i,r,*c))
def sign(t,x,y,z,front,h,col=(1,.95,.88),glow=6): SIGN.append((t,round(x*100,1),round(-y*100,1),round(z*100,1),round(-(D(front)+90)+90,2),round(h*100,1),*col,glow))
def seglist(r): c=list(r.coords); return [(a,b) for a,b in zip(c,c[1:]) if math.dist(a,b)>.02]
def namesign(t,m,nn,C,z,h,col,glow=6):
    tx,ty=-math.sin(nn),math.cos(nn); h=min(h,5.6/max(4,len(t))); w=len(t)*h*.62+.2; o=.17
    while o<1.0 and not all(C.buffer(-.13).contains(Point(m[0]+math.cos(nn)*o+tx*w*s,m[1]+math.sin(nn)*o+ty*w*s)) for s in(-1,-.5,.5,1)): o+=.04
    sign(t,m[0]+math.cos(nn)*o,m[1]+math.sin(nn)*o,z,nn,h,col,glow)
def fronts(q,C):
    if q.geom_type!='Polygon': q=max(parts(q),key=lambda t:t.area)
    S=[]
    for r in [orient(q).exterior]:
        for a,b in seglist(r):
            m=((a[0]+b[0])/2,(a[1]+b[1])/2)
            if C.distance(Point(m))<.12 and math.dist(a,b)>.25 and C.distance(Point(a))<.25 and C.distance(Point(b))<.25: S.append((a,b))
    if not S: return []
    L=linemerge([LineString(s) for s in S]) if len(S)>1 else LineString(S[0]); L=list(L.geoms) if L.geom_type=='MultiLineString' else [L]; return [l for l in L if l.length>1.6]
NAMES=dict(fashion='ZAMIN|Anor|ORZU wear|MODA 24|LIBOS|Nafis|Atlas & Adras|SILUET|Zebo|KIYIM|Marvarid|UZUM style|LOLA|Bahor|ELEGANT|Navro’z|SHAHRISTON|Denim Room|Oq Paxta|Sevinch|DILBAR|Ipak yo‘li|Klassika|Kamalak|YULDUZ|NUR|Hilola|TREND|Farovon|Chinor'.split('|'),sport='SPORT OLAMI|Marafon|Chempion|ALP sport|Yugur|GOL!|Kurash'.split('|'),shoes='Qadam|EKKA shoes|Poyabzal|STEP|Charm|Etik|Yo‘l'.split('|'),perfume='Atir|Parfum galereyasi|GUL|Beauty Bar|Rayhon'.split('|'),jewel='OLTIN|Gavhar|Zumrad|SVISS VAQT|Marvarid gold|Yoqut'.split('|'),tech='TEXNO OLAM|iZone|Megabit|GAJET|Robo|SMART'.split('|'),cafe='Choyxona No1|Qahva|Bon Sabo|Somsa Bar|SHIRIN|Matcha|Kruassan|Safiya|Qand'.split('|'),food='TURON|Mada|Kaspiy|Kukina|BIG CHIEF|Nika|TANURKI|Pol|Papaxa|Lag‘mon|Osh markazi|Oilaviy'.split('|'),fast='Lavash|Burger 77|PITSA|KFS|Xot-dog|Doner|Wok|Pide|Shashlik|Sushi Go|Tovuq|Muzqaymoq|Noodle|Limonad|Kartoshka|Fresh'.split('|'),home='UY-JOY|Ko‘rpa|Gilam|Chinni|Dekor|Idish'.split('|'),kids='BOLAJON|Ayiqcha|O‘yinchoq|KIDS CITY|Lochin'.split('|'),book='KITOB OLAMI|Sharq'.split('|'),bank='IPAK BANK|Valyuta'.split('|'))
cnt={}
def name(t): L=NAMES[t]; i=cnt.get(t,0); cnt[t]=i+1; return L[i%len(L)]+('' if i<len(L) else '')
STY=[('IN_Dark','IN_Dark',(1,.95,.88)),('IN_White','IN_Dark',(1,.55,.18)),('ML_Oak','IN_Dark',(1,.96,.9)),('ML_Gold','IN_Dark',(1,.95,.85)),('IN_Dark','IN_Dark',(.5,.85,1)),('IN_White','IN_Steel',(.95,.98,1)),('IN_WallA','IN_Dark',(1,.95,.88)),('IN_Dark','ML_Gold',(1,.8,.45))]
FLOOR=dict(fashion='IN_Wood IN_Marble IN_Tile IN_Stone'.split(),sport=['IN_Stone'],shoes=['IN_Marble','IN_Wood'],perfume=['IN_Marble'],jewel=['IN_Marble2'],tech=['IN_Tile'],cafe=['IN_Wood'],food=['IN_Wood','IN_Marble2'],fast=['IN_Tile'],home=['IN_Wood'],kids=['IN_Wood'],book=['IN_Wood'],bank=['IN_Marble2'],cars=['IN_Marble2'],super=['IN_Tile'])
WALLS='IN_White IN_Wall IN_WallA IN_WallB IN_WallC IN_White'.split()
def ang(a,b): return math.atan2(b[1]-a[1],b[0]-a[0])
def bay_front(k,q,L,C,style,label,z,door=True,gh=3.9,th=5.2,f=None,big=None):
    f=f or me('Front%d'%k); n=max(1,round(L.length/2.9)); pts=[L.interpolate(i*L.length/n) for i in range(n+1)]; doors={n//2} if n<6 else ({n//3,2*n//3} if n>8 else {n//2}); hd,pil,col=style; dp=[]
    for i in range(n):
        a,b=(pts[i].x,pts[i].y),(pts[i+1].x,pts[i+1].y); w=math.dist(a,b); m=((a[0]+b[0])/2,(a[1]+b[1])/2); t=ang(a,b); nn=t-math.pi/2
        if not C.buffer(.01).contains(Point(m[0]+.35*math.cos(nn),m[1]+.35*math.sin(nn))): nn+=math.pi
        f.box(a,(.2,.24),z,z+gh+.05,pil,t); f.wall(a,b,.26,z+gh,z+th,hd); f.wall(a,b,.30,z+gh-.04,z+gh+.02,'IN_LED')
        if door and i in doors:
            dp.append((m,nn)); f.box((a[0]+.22*math.cos(t),a[1]+.22*math.sin(t)),(.1,.4),z,z+gh,pil,t); f.box((b[0]-.22*math.cos(t),b[1]-.22*math.sin(t)),(.1,.4),z,z+gh,pil,t)
        else:
            f.wall(a,b,.14,z,z+.12,pil); put('Pane',m[0],m[1],z+.12,nn,w-.1,1,gh-.12)
        if (i==n//2) and label: namesign(label,m,nn,C,z+(gh+th)/2,big or min(.62,max(.34,L.length*.9/max(4,len(label))*1.35)),col)
    f.box((pts[-1].x,pts[-1].y),(.2,.24),z,z+gh+.05,pil,ang(a,b)); return dp
def furnish(k,q,z,typ,F,dp,as_=None):
    global TYP
    TYP=as_ or typ
    try: furnish_(k,q,z,typ,F,dp)
    finally: TYP=None
def furnish_(k,q,z,typ,F,dp):
    if not dp: return
    (dx,dy),nn=dp[len(dp)//2]; inn=(-math.cos(nn),-math.sin(nn)); tn=(-inn[1],inn[0]); front=unary_union(F); body=q.buffer(-.45)
    if body.is_empty: return
    lane=unary_union([LineString([m,(m[0]-math.cos(a)*7,m[1]-math.sin(a)*7)]).buffer(1.0) for m,a in dp]); occupied=[lane]
    loc=lambda s,t:(dx+tn[0]*s+inn[0]*t,dy+tn[1]*s+inn[1]*t)
    def ok(x,y,r=.55,e=.0): p=Point(x,y); return body.contains(p) and body.exterior.distance(p)>r+e and all(o.distance(p)>r*.7 for o in occupied)
    def walls(items,step,depth,prob=.93,off=.12):
        for a,b in seglist(orient(q).exterior):
            L=math.dist(a,b); m=((a[0]+b[0])/2,(a[1]+b[1])/2)
            if front.distance(Point(m))<.4 or L<step*.9: continue
            t=ang(a,b); inw=t+math.pi/2; n=int((L-.3)/step)
            for i in range(n):
                s=(L-n*step)/2+(i+.5)*step; x=a[0]+math.cos(t)*s+math.cos(inw)*(off+depth/2); y=a[1]+math.sin(t)*s+math.sin(inw)*(off+depth/2)
                if R.random()<prob and front.distance(Point(x,y))>1.4 and lane.distance(Point(x,y))>.4: put(R.choice(items),x,y,z,inw)
    def grid(items,ds,dt,r,t0=2.2,prob=.9,face=None,extra=None):
        T=[(q_[0]-dx)*inn[0]+(q_[1]-dy)*inn[1] for q_ in q.exterior.coords]; S=[(q_[0]-dx)*tn[0]+(q_[1]-dy)*tn[1] for q_ in q.exterior.coords]; t=t0
        while t<max(T)-1.2:
            s=math.floor(min(S)/ds)*ds
            while s<max(S):
                x,y=loc(s,t)
                if ok(x,y,r) and R.random()<prob:
                    it=R.choice(items); put(it,x,y,z,nn if face is None else nn+face()); 
                    if extra: extra(x,y)
                s+=ds
            t+=dt
    def back(it,n=1,w=1.7):
        t=1.
        while body.contains(Point(*loc(0,t+.3))) and t<60: t+=.3
        for i in range(n):
            x,y=loc((i-(n-1)/2)*w,t-1.5)
            if body.contains(Point(x,y)): put(it,x,y,z,nn); occupied.append(Point(x,y).buffer(1.2))
    def chairs(x,y):
        a0=R.random()*6.28
        for i in range(4):
            if R.random()<.88: a=a0+i*math.pi/2+R.uniform(-.25,.25); put('PH_CafeChair',x+.72*math.cos(a),y+.72*math.sin(a),z,a+math.pi/2+R.uniform(-.3,.3))
    def mann(p=.55):
        for L in F:
            n=max(1,round(L.length/2.9))
            for i in range(n):
                for o in(.3,.7):
                    P_=L.interpolate((i+o)*L.length/n); x,y=P_.x+inn[0]*.85,P_.y+inn[1]*.85
                    if R.random()<p and lane.distance(Point(x,y))>.35 and body.contains(Point(x,y)): put('FU_Mannequin',x,y,z,nn+R.uniform(-.35,.35))
    if typ=='fashion': back('FU_Counter',1 if q.area<250 else 3); mann(); walls(['FU_WallRack','FU_WallRack','FU_WallShelf'],1.25,.45); grid(['FU_Rack','FU_Rack','FU_Table'],2.3,2.1,.6)
    elif typ=='sport': back('FU_Counter',1); mann(.4); walls(['FU_WallShelf','FU_WallRack'],1.25,.42); grid(['FU_Rack','FU_Table','FU_Gondola'],2.4,2.2,.65)
    elif typ=='shoes': back('FU_Counter'); walls(['FU_WallShelf'],1.22,.4); grid(['FU_Bench','FU_Table'],2.6,2.2,.8)
    elif typ in('perfume','jewel'): walls(['FU_WallShelf'],1.22,.4); grid(['FU_Counter'],2.2,2.4,.7,1.8); back('FU_ScreenWall')
    elif typ=='tech': walls(['FU_ScreenWall','FU_WallShelf'],2.4,.4); grid(['FU_Table'],2.4,2.2,.7); back('FU_Counter',2)
    elif typ=='home': walls(['FU_WallShelf','FU_Bookcase'],1.25,.4); grid(['HM_Sofa','HM_Table','FU_Gondola'],3.0,2.8,1.0)
    elif typ=='kids': walls(['FU_WallShelf'],1.22,.4); grid(['FU_Gondola','FU_Table'],2.3,2.2,.65); back('FU_Counter')
    elif typ=='book': walls(['FU_Bookcase'],1.22,.36); grid(['FU_Table','FU_Gondola'],2.4,2.2,.65); back('FU_Counter')
    elif typ=='bank': walls(['PH_PottedPlant'],3,.5); grid(['FU_Counter'],2.0,4.5,.7,3.); 
    elif typ in('cafe','food'):
        back('FU_Counter',3 if q.area>80 else 2,1.62); walls(['FU_Kitchen' if False else 'FU_Bookcase','PH_PottedPlant','FU_Bookcase'],2.6,.4,.5); grid(['PH_CafeTable'],2.35,2.3,.75,1.9,.92,None,chairs)
    elif typ=='fast': back('FU_Counter',3,1.62); walls(['FU_WallShelf','FU_Fridge'],1.3,.5,.8)
    elif typ=='cars': walls(['FU_ScreenWall','PH_PottedPlant'],4,.4,.6); back('FU_Counter',2)
    elif typ=='super':
        walls(['FU_Fridge','FU_Fridge','FU_WallShelf'],1.26,.7); u0,v0=Pm(0,0)
        # long rows from north to south, tills by the entrance
        ax=math.radians(-95.4); rows=[]
        c=q.centroid
        for i in range(-14,15):
            for j in range(-60,60):
                x=c.x+math.cos(ax)*j*1.22+math.cos(ax+math.pi/2)*i*2.7; y=c.y+math.sin(ax)*j*1.22+math.sin(ax+math.pi/2)*i*2.7; p=Point(x,y)
                if (j%14) in(0,1): continue
                if q.buffer(-2.4).contains(p) and front.distance(p)>9: put('FU_Gondola' if i%5 else 'FU_Stall' if j%2 else 'FU_Table',x,y,z,ax+math.pi/2)
        for L in F:
            for i in range(int(L.length/2.4)):
                P_=L.interpolate((i+.5)*2.4)
                for s in(1,-1):
                    x,y=P_.x+math.cos(nn+math.pi)*4.5,P_.y+math.sin(nn+math.pi)*4.5
                if q.buffer(-1).contains(Point(x,y)): put('FU_Counter',x,y,z,nn+math.pi/2)
def panels(g,z,step=3.2,pr=1.):
    b=g.bounds; t=math.radians(-5.4); c,s=math.cos(t),math.sin(t); cx,cy=(b[0]+b[2])/2,(b[1]+b[3])/2; n=int(max(b[2]-b[0],b[3]-b[1])/step)+2; g=g.buffer(-.5)
    for i in range(-n,n+1):
        for j in range(-n,n+1):
            x=cx+c*i*step-s*j*step; y=cy+s*i*step+c*j*step
            if g.contains(Point(x,y)) and R.random()<=pr: put('FU_Panel',x,y,z,t)
