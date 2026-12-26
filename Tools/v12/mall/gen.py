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
def namesign(t,m,nn,C,z,h,col,glow=6):      # the board must not dive into a curved front
    tx,ty=-math.sin(nn),math.cos(nn); h=min(h,5.6/max(4,len(t))); w=len(t)*h*.62+.2; o=.17
    while o<1.0 and not all(C.buffer(-.13).contains(Point(m[0]+math.cos(nn)*o+tx*w*s,m[1]+math.sin(nn)*o+ty*w*s)) for s in(-1,-.5,.5,1)): o+=.04
    sign(t,m[0]+math.cos(nn)*o,m[1]+math.sin(nn)*o,z,nn,h,col,glow)
def split(g,bands):      # bands: list of (poly) cells
    out=[]
    for b in bands: out+=[q for q in parts(g&b) if q.area>1]
    return out
def cells(us,vs): 
    U=[-50]+us+[800]; V=[-50]+vs+[1300]; return [pg([(a,c),(b,c),(b,d),(a,d)]) for a,b in zip(U,U[1:]) for c,d in zip(V,V[1:])]
WEST=pg([(-50,-50),(330,-50),(330,168),(300,212),(262,540),(262,868),(262,1000),(262,1300),(-50,1300)]); 
NORTH=pg([(125,-50),(800,-50),(480,130),(480,175),(130,185),(115,185)])
UN=[]     # units: floor, polygon, zone
for k in range(3):
    C=cor(k); rest=O-C; c=CUT[k]; isl=pg(IN)-C; iss=pg(IS)-C; outer=rest-pg(RO).buffer(.01) if k!=2 else rest-pg(IN)-pg(IS); outer=outer.buffer(-.02).buffer(.02)
    n=outer&NORTH; w=(outer-NORTH)&WEST; e=outer-NORTH-WEST
    U=[(q,'N') for q in split(n,cells(c['N'],[]))]+[(q,'W') for q in split(w,cells([],c['W']))]+[(q,'E') for q in split(e,cells([],c['E']))]
    U+=[(q,'I') for q in split(isl,cells(c['NI'][1],c['NI'][0]))]+[(q,'I') for q in split(iss,cells(c['SI'][1],c['SI'][0]))]
    for q,z in U:
        q=max(parts(q.buffer(-.05).buffer(.05)) or [Polygon()],key=lambda t:t.area,default=Polygon())
        if q.area>9: UN.append([k,q.simplify(.02),z])
# the supermarket is one hall
sup=[u for u in UN if u[0]==0 and u[2]=='E' and u[1].centroid.y<Pm(0,690)[1]]; UN=[u for u in UN if u not in sup]; SUP=max(parts(unary_union([u[1].buffer(.2) for u in sup]).buffer(-.2)),key=lambda q:q.area); UN.append([0,SUP,'SUPER'])
_m=[u for u in UN if u[0]==0 and u[2]=='I' and 303<(338-u[1].centroid.y)/PX+20<384 and (u[1].centroid.x-302)/PX+145<384]
if len(_m)>1: UN=[u for u in UN if u not in _m]+[[0,max(parts(unary_union([u[1].buffer(.2) for u in _m]).buffer(-.2)),key=lambda q:q.area),'I']]
print('car hall',len(_m),[round(u[1].area) for u in _m])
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
def bay_front(k,q,L,C,style,label,z,door=True):
    f=me('Front%d'%k); n=max(1,round(L.length/2.9)); pts=[L.interpolate(i*L.length/n) for i in range(n+1)]; doors={n//2} if n<6 else ({n//3,2*n//3} if n>8 else {n//2}); hd,pil,col=style; dp=[]
    for i in range(n):
        a,b=(pts[i].x,pts[i].y),(pts[i+1].x,pts[i+1].y); w=math.dist(a,b); m=((a[0]+b[0])/2,(a[1]+b[1])/2); t=ang(a,b); nn=t-math.pi/2
        if not C.buffer(.01).contains(Point(m[0]+.35*math.cos(nn),m[1]+.35*math.sin(nn))): nn+=math.pi
        f.box(a,(.2,.24),z,z+3.95,pil,t); f.wall(a,b,.26,z+3.9,z+5.2,hd); f.wall(a,b,.30,z+3.86,z+3.92,'IN_LED')
        if door and i in doors:
            dp.append((m,nn)); f.box((a[0]+.22*math.cos(t),a[1]+.22*math.sin(t)),(.1,.4),z,z+3.9,pil,t); f.box((b[0]-.22*math.cos(t),b[1]-.22*math.sin(t)),(.1,.4),z,z+3.9,pil,t)
        else:
            f.wall(a,b,.14,z,z+.12,pil); put('Pane',m[0],m[1],z+.12,nn,w-.1,1,3.78)
        if (i==n//2) and label: namesign(label,m,nn,C,z+4.55,min(.62,max(.34,L.length*.9/max(4,len(label))*1.35)),col)
    f.box((pts[-1].x,pts[-1].y),(.2,.24),z,z+3.95,pil,ang(a,b)); return dp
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
def glass_side(k,m,nr):      # what the outside wall is made of here. m: point, nr: outward direction
    x,y=m; v=(338-y)/PX+20; west=math.cos(nr)<-.8; east=math.cos(nr)>.8; north=math.sin(nr)>.7
    if west: return 'G' if k==0 else ('G' if 455<v<590 else 'S' if k==3 else ('M' if v<455 else ('B' if v<770 else 'T')))
    if east: return 'G' if 480<v<590 or (k==0 and v<480) else 'S' if k==3 else ('P' if v<470 else 'T' if v<760 else 'B')
    if north: return 'G' if k==0 or (k==1 and 300<(x-286)/PX<430) else 'S' if k==3 else 'M'
    return 'S' if k==3 else 'B'
# ---------------- shell
FAC=[]; ring=orient(O.simplify(.05)).exterior; glassline={k:[] for k in range(4)}
for a,b in seglist(ring):
    L=math.dist(a,b); n=max(1,round(L/6)); t=ang(a,b); nr=t-math.pi/2
    for i in range(n):
        p=[(a[0]+(b[0]-a[0])*s,a[1]+(b[1]-a[1])*s) for s in(i/n,(i+1)/n)]; m=((p[0][0]+p[1][0])/2,(p[0][1]+p[1][1])/2); w=L/n
        for k in range(4):
            ty=glass_side(k,m,nr); ent=k==0 and cor(0).buffer(.3).contains(Point(m)); FAC.append((k,ty,ent)); put('ML_F'+ty,m[0],m[1],k*6,nr,w/6,1,1,.5,R.random())
            if ty in'GS':
                glassline[k].append(LineString(p)); np_=2 if w<4 else 4 if w>6.5 else 3
                for j in range(np_):
                    for h,(z0,z1) in enumerate(((.15,3.0),(3.05,5.3))):
                        if ent and h==0: continue
                        s=(j+.5)/np_; put('Pane',p[0][0]+(p[1][0]-p[0][0])*s-.08*math.cos(nr),p[0][1]+(p[1][1]-p[0][1])*s-.08*math.sin(nr),k*6+z0,nr,w/np_-.06,1,z1-z0)
            else: me('Shell').prism(LineString(p).buffer(.13,cap_style=2)&O.buffer(.01),k*6,k*6+6,'IN_White')
GL={k:unary_union(v).buffer(.5,cap_style=2) if v else Polygon() for k,v in glassline.items()}
for k in range(4):
    C=cor(k); z=k*FL; V=voids(k) if k else Polygon(); Vup=voids(k+1) if k<3 else unary_union([OVAL,HEX,RND]); s=me('Floor%d'%k)
    s.flat(C-V,z+.012,'ML_Floor')
    s.flat(O-Vup,z+5.2 if k<3 else z+5.4,'IN_Ceil',False)
    if k<3: s.sides(Vup,z+5.2,z+6.0,'IN_White',inward=True)
    # cove of light round every opening
    if k<3: s.prism(Vup.buffer(.42)-Vup.buffer(.30),z+5.17,z+5.21,'IN_LED')
    if k: s.flat(O-V,z-.02,'IN_Dark')
# ---------------- shops
order={}
def kind(k,q,zn,i):
    t=kind0(k,q,zn,i)
    return ['fashion','home','sport','fashion'][i%4] if q.area>380 and t not in('super','food','cars') else t
def kind0(k,q,zn,i):
    if zn=='SUPER': return 'super'
    c=q.centroid; v=(338-c.y)/PX+20; u=(c.x-302)/PX+145
    if k==0:
        if zn=='N': return 'food' if u<330 else 'cafe'
        if zn=='W': return 'food' if (240<v<350 or v>549 and v<580 or 735<v<830) else ('cafe' if 455<v<500 else ['fashion','shoes','perfume','home','tech'][i%5])
        if zn=='I' and 303<v<384 and u<384: return 'cars'
        if zn=='I': return ['fashion','jewel','perfume','fashion','shoes','cafe','tech'][i%7]
        return ['perfume','fashion','jewel','tech','fashion','kids'][i%6]
    if k==1: return 'food' if zn=='E' and (440<v<500 or 578<v<650) else ['fashion','fashion','shoes','fashion','perfume','home','jewel','fashion'][i%8]
    if k==2:
        if zn=='W' and v>600: return 'fast'
        if zn=='W' and 355<v<603: return 'food'
        return ['sport','fashion','kids','sport','tech','shoes','book','sport','home'][i%9]
    return 'food'
nun=0
for i,(k,q,zn) in enumerate(UN):
    C=cor(k); F=fronts(q,C); z=k*FL; s=me('Shop%d%s'%(k,zn[0]))
    if not F: continue
    F.sort(key=lambda l:-l.length); t=kind(k,q,zn,i); st=R.choice(STY); wl=R.choice(WALLS)
    lab='BARAKA MARKET' if t=='super' else 'MEGAVATT AUTO' if t=='cars' else name(t); dp=[]
    for j,L in enumerate(F): dp+=bay_front(k,q,L,C,st,lab if j==0 or L.length>8 else None,z)
    s.flat(q,z+.012,R.choice(FLOOR[t])); FF=unary_union(F).buffer(.3,cap_style=2); s.prism((q-q.buffer(-.1))-FF-GL[k],z,z+5.2,wl)
    furnish(k,q,z,t,F,dp); panels(q,z+5.17,3.0 if q.area<200 else 3.6); nun+=1
    n=max(1,round(q.area/130)); rp=[]
    for _ in range(n*30):
        b=q.bounds; p=Point(R.uniform(b[0],b[2]),R.uniform(b[1],b[3]))
        if q.buffer(-1.5 if q.area>40 else -.8).contains(p) and all(p.distance(o)>7.5 for o in rp): rp.append(p); light(p.x,p.y,z+4.3,95,1500)
        if len(rp)>=n: break
    if t=='cars': CARS+=[(q.centroid.x+dx_,q.centroid.y+dy_,z,a_,'S') for dx_,dy_,a_ in((-8.5,1,.6),(-1.5,0,2.2),(5.5,1,.9),(11.5,-1,2.0))]
print('units',len(UN),'open',nun)
# ---------------- top floor: cinema, sky park, fitness
z=18.
def hall(q,label,style=STY[4],kindz='sky'):
    F=fronts(q,cor(3)); s=me('Top'); 
    if not F: print('no front',label); return []
    F.sort(key=lambda l:-l.length); FF=unary_union(F).buffer(.3,cap_style=2); dp=[]
    for j,L in enumerate(F): dp+=bay_front(3,q,L,cor(3),style,label if j<2 else None,z)
    s.prism((q-q.buffer(-.12))-FF-GL[3],z,z+5.4,'IN_Dark' if kindz=='cine' else 'IN_WallA'); return dp
sky=pg(IN)-cor(3); dp=hall(sky,'SKY PARK'); me('Top').flat(sky,z+.012,'ML_Play')
for i in range(5):
    for j in range(4):
        x,y=Pm(300+i*38,300+j*44)
        if sky.buffer(-3).contains(Point(x,y)): put('ML_Tramp',x,y,z,0)
panels(sky,z+5.37,3.6); [light(*Pm(300+80*(i%3),290+70*(i//3)),z+4.4,120,1700,(.75,.88,1)) for i in range(9)]
cine=[q for q in parts(pg(IS)-cor(3))]; big=max(cine,key=lambda q:q.area); small=min(cine,key=lambda q:q.area)
fo=big&pg([(200,560),(520,560),(520,628),(200,628)]); hal=big-fo.buffer(.01)
dp=hall(fo,'CINEMATEKA',STY[7],'cine') or hall(big,'CINEMATEKA',STY[7],'cine'); me('Top').flat(fo,z+.012,'IN_Carpet'); panels(fo,z+5.37,3.2)
for x_ in range(4): x,y=Pm(300+x_*45,612); put('FU_Counter',x,y,z,math.pi/2)
[light(*Pm(300+60*i,605),z+4.2,90,1400,(1,.7,.45)) for i in range(3)]
for i,(a,b) in enumerate(((250,330),(330,405),(405,490))):
    h=hal&pg([(a,628),(b,628),(b,745),(a,745)])
    if h.area<60: continue
    h=max(parts(h),key=lambda q:q.area); T=me('Top'); c=h.centroid; up=math.radians(84.6); x0,y0=Pm((a+b)/2,632)
    door=LineString([Pm((a+b)/2-6,628),Pm((a+b)/2+6,628)]).buffer(.5,cap_style=2); T.prism((h-h.buffer(-.15))-door,z,z+5.4,'IN_Dark'); T.flat(h,z+.012,'IN_Carpet')
    sx,sy=Pm((a+b)/2,741); me('Top').box((sx,sy),(min(14,(b-a)*PX-4),.12),z+.9,z+4.9,'FU_Screen',math.radians(-5.4)); sign('%d-ZAL'%(i+1),*Pm((a+b)/2,627),z+4.4,up,.4,(1,.7,.3))
    for r in range(11):
        zz=z+max(0,(6-r))*.16
        for c_ in range(-9,10):
            x,y=Pm((a+b)/2+c_*2.35,648+r*5.6)
            if h.buffer(-1.6).contains(Point(x,y)) and abs(c_)!=4: put('FU_Seat',x,y,z,up+math.pi,c0=.034)
    light(*Pm((a+b)/2,725),z+3.6,60,1500,(.55,.7,1)); light(*Pm((a+b)/2,665),z+4.4,14,1100,(1,.6,.35))
q=small; hall(q,'BOWLING',STY[1]); me('Top').flat(q,z+.012,'IN_Wood'); panels(q,z+5.37)
nor=[q for q in parts((O-cor(3)-pg(IN)-pg(IS)).buffer(-.3).buffer(.3)) if q.area>120]
for i,q in enumerate(sorted(nor,key=lambda q:-q.area)):
    F=fronts(q,cor(3)); lab=['BEFIT SKY','EVO-EVA','VIP KINO','PADEL CLUB','LOUNGE','OILA'][i%6]
    if not F: continue
    F.sort(key=lambda l:-l.length); dp=[]
    for j,L in enumerate(F): dp+=bay_front(3,q,L,cor(3),STY[(i*3)%8],lab if j==0 else None,z)
    s=me('Top'); s.flat(q,z+.012,'IN_Wood'); s.prism((q-q.buffer(-.1))-unary_union(F).buffer(.3,cap_style=2)-GL[3],z,z+5.4,WALLS[i%5]); furnish(3,q,z,['sport','home','food','food'][i%4],F,dp); panels(q,z+5.37,3.6)
    b=q.bounds; rp=[]
    for _ in range(200):
        p=Point(R.uniform(b[0],b[2]),R.uniform(b[1],b[3]))
        if q.buffer(-2).contains(p) and all(p.distance(o)>10 for o in rp): rp.append(p); light(p.x,p.y,z+4.3,95,1600)
# ---------------- balustrades, escalators, columns
def edge_open(k,a,b):
    m=((a[0]+b[0])/2,(a[1]+b[1])/2)
    for c in(cw,ce):
        for j,(va,vb) in enumerate(SL):
            lv=(0,2) if j%2==0 else (1,)
            if any(l+1==k for l in lv) and math.dist(m,Pm(c(va),va))<.7: return True
            if any(l==k for l in lv) and math.dist(m,Pm(c(vb),vb))<.7: return True
    for k_,cu,w_ in((1,(276,537),0),(1,(460,537),0)):
        if k==1 and math.dist(m,Pm(*cu))<1.9: return True
    return False
for k in(1,2,3):
    for q in parts(voids(k)):
        q=orient(q); r=q.exterior; 
        for a,b in seglist(r.simplify(.05)):
            if edge_open(k,a,b): continue
            L=math.dist(a,b); n=max(1,round(L)); t=ang(a,b)
            for i in range(n):
                s=(i+.5)/n; put('ML_Balus',a[0]+(b[0]-a[0])*s,a[1]+(b[1]-a[1])*s,k*6,t+math.pi/2,L/n,1,1)
            me('Rail').wall(a,b,.10,k*6,k*6+1.15,'COL')
def esc(k,A,B,w=2):      # A bottom, B top
    L=math.dist(A,B); t=ang(A,B)
    for o in((-.86,.86) if w==2 else (0,)):
        x,y=A[0]-math.sin(t)*o,A[1]+math.cos(t)*o; put('ML_Escal',x,y,k*6,t-math.pi,1,L/10.5,1)
        for s_o in(-.78,.78): p=(x-math.sin(t)*s_o,y+math.cos(t)*s_o); e=(p[0]+math.cos(t)*L,p[1]+math.sin(t)*L); f=me('Rail'); i=math.sin(t)*.06,-math.cos(t)*.06; f.face([(*p,k*6),(*e,k*6+6),(*e,k*6+7.05),(*p,k*6+1.05)],'COL'); f.face([(*p,k*6+1.05),(*e,k*6+7.05),(*e,k*6+6),(*p,k*6)],'COL')
    W=1.72 if w==2 else .86; n=(-math.sin(t)*W,math.cos(t)*W); me('Ramp').face([(A[0]-n[0],A[1]-n[1],k*6+.02),(B[0]-n[0],B[1]-n[1],k*6+6.01),(B[0]+n[0],B[1]+n[1],k*6+6.01),(A[0]+n[0],A[1]+n[1],k*6+.02)][::-1],'COL')
for c in(cw,ce):
    for j,(va,vb) in enumerate(SL):
        for l in((0,2) if j%2==0 else (1,)): esc(l,Pm(c(vb),vb),Pm(c(va),va))
esc(0,Pm(313,537),Pm(275,537)); esc(0,Pm(423,537),Pm(461,537))
for i in range(12):
    t=i/12*2*math.pi+.26; x,y=Pm(368+math.cos(t)*103,537+math.sin(t)*54)
    if cor(0).buffer(-.6).contains(Point(x,y)): put('ML_Column',x,y,0,0,1,1,4)
# ---------------- roof
T=me('Roof'); hol=unary_union([OVAL,HEX,RND]); T.flat(O-hol,24.55,'F_Roof'); T.sides(O,23.4,25.6,'ML_Trim'); T.flat((O-O.buffer(-.4)),25.6,'ML_Trim'); T.sides(O.buffer(-.4),24.5,25.6,'ML_Trim',inward=True)
c0=np.array(Pm(368,537)); ex=list(orient(OVAL).exterior.coords)[:-1]; N=len(ex)
def rg(s,z): return [(c0[0]+(x-c0[0])*s,c0[1]+(y-c0[1])*s,z) for x,y in ex]
lv=[(1.0,23.4),(.97,24.3),(.90,25.4),(.80,26.6)]
for (s0,z0),(s1,z1) in zip(lv,lv[1:]):
    A,B=rg(s0,z0),rg(s1,z1)
    for i in range(N): j=(i+1)%N; T.face([A[j],A[i],B[i],B[j]],'ML_Glow'); T.face([A[i],A[j],B[j],B[i]],'ML_Trim')
for i in range(0,N,2):
    for (s0,z0),(s1,z1) in zip(lv,lv[1:]): a=rg(s0-.015,z0)[i]; b=rg(s1-.015,z1)[i]; d=np.array(b)-np.array(a); s=np.array([-(ex[i][1]-c0[1]),ex[i][0]-c0[0],0]); s=s/np.linalg.norm(s)*.09; T.face([tuple(np.array(a)-s),tuple(np.array(b)-s),tuple(np.array(b)+s),tuple(np.array(a)+s)][::-1],'IN_White')
dome=[(.80,26.6),(.70,28.2),(.54,29.6),(.36,30.6),(.18,31.2),(.0,31.4)]
def bar(a,b,r,m):
    a,b=np.array(a),np.array(b); d=b-a; L=np.linalg.norm(d); 
    if L<.05: return
    d/=L; u=np.cross(d,[0,0,1.]); u=u/max(np.linalg.norm(u),1e-6)*r; w=np.cross(d,u/r)*r; P=[a+u,a+w,a-u,a-w]; Q=[p+d*L for p in P]
    for i in range(4): j=(i+1)%4; T.face([P[i],P[j],Q[j],Q[i]],m)
for h,((s0,z0),(s1,z1)) in enumerate(zip(dome,dome[1:])):
    A,B=rg(s0,z0),rg(s1,z1); st=4
    for i in range(0,N,st):
        j=(i+st)%N; o=(i+st//2)%N; a,b=A[i],A[j]; m_=B[o]; T.face([a,b,m_],'IN_Glass'); T.face([b,B[(j+st//2)%N],m_],'IN_Glass'); bar(a,b,.07,'IN_White'); bar(a,m_,.07,'IN_White'); bar(b,m_,.07,'IN_White')
for q,mt in((HEX,'IN_White'),(RND,'ML_Bronze')):
    b=q.bounds; T.flat(q,25.0,'IN_Glass',False); T.sides(q,23.4,25.2,mt,inward=True); stp=2.6; g=q
    for i in range(-14,15):
        for a_ in(0,math.pi/3,2*math.pi/3):
            c=q.centroid; ox,oy=c.x-math.sin(a_)*i*stp,c.y+math.cos(a_)*i*stp; l=LineString([(ox-60*math.cos(a_),oy-60*math.sin(a_)),(ox+60*math.cos(a_),oy+60*math.sin(a_))])&q
            for s in ([l] if l.geom_type=='LineString' else getattr(l,'geoms',[])):
                if not s.is_empty and s.length>.3: c_=list(s.coords); bar((*c_[0],24.85),(*c_[-1],24.85),.10,mt)
# ---------------- halls: light, things, cars
for k in range(4):
    C=cor(k)-(voids(k) if k else Polygon()); b=C.bounds; pts=[]
    for _ in range(6000):
        p=Point(R.uniform(b[0],b[2]),R.uniform(b[1],b[3]))
        if C.buffer(-1.2).contains(p) and all(p.distance(o)>10.5 for o in pts): pts.append(p); light(p.x,p.y,k*6+4.6,110,1900,(1,.94,.84))
    panels(C-(voids(k+1) if k<3 else hol).buffer(.6),k*6+(5.17 if k<3 else 5.37),3.4,.9)
for i in range(6): t=i/6*6.283; x,y=Pm(368+math.cos(t)*52,537+math.sin(t)*22); light(x,y,13+4*(i%2),330,3200,(.95,.97,1))
light(*Pm(402,212),14,260,2600,(.95,.97,1)); light(*Pm(262,868),14,200,2400,(1,.85,.65))
F0=me('Things'); put('ML_XTree',*Pm(368,537),0,0); put('ML_Camel',*Pm(395,185),0,-math.pi/2); put('ML_Piano',*Pm(262,868),0,.6)
def show(u,v,a,kindc,plinth=True):
    x,y=Pm(u,v); CARS.append((x,y,.14 if plinth else .02,a,kindc))
    if plinth:
        F0.cyl(x,y,0,.12,3.3,'IN_Dark',40); F0.cyl(x,y,.12,.14,3.25,'IN_Marble2',40); F0.cyl(x,y,.05,.09,3.34,'IN_LED',40)
        for i in range(12):
            t=i/12*6.283+.13; put('RopePost',x+3.75*math.cos(t),y+3.75*math.sin(t),0,t+math.pi/2+math.pi/12)
show(330,515,.5,'A'); show(406,560,2.6,'B'); show(400,232,1.2,'C'); show(140,521,.2,'D'); show(262,848 if False else 893,2.1,'E') if False else None
show(508,690-20,1.45,'F'); show(505,300,1.75,'G'); show(516,430,1.6,'H'); show(228,600,1.62,'I'); show(236,440,1.5,'J'); show(440,880,.1,'K')
for u,v,a in((40,505,.4),(40,540,-.4),(385,58,1.3)): show(u,v,a,'O')
for k in range(4):     # benches, plants, bins
    C=(cor(k)-(voids(k) if k else Polygon())).buffer(-1.6); b=C.bounds; pts=[Point(c[0],c[1]) for c in CARS]
    for _ in range(900):
        p=Point(R.uniform(b[0],b[2]),R.uniform(b[1],b[3]))
        if C.contains(p) and all(p.distance(o)>8 for o in pts): pts.append(p); it=R.choice(['ML_Planter','FU_Bench','FU_Bench','PH_TrashCan','ML_Planter','PH_PottedPlant']); put(it,p.x,p.y,k*6,R.random()*6.28)
# food court
din=pg([(156,606),(208,606),(222,780),(212,890),(156,900)])&cor(2)
b=din.bounds; g=din.buffer(-.8)
x=b[0]
while x<b[2]:
    y=b[1]
    while y<b[3]:
        if g.contains(Point(x,y)):
            put('PH_CafeTable',x,y,12,0); a0=R.random()*6.28
            for i in range(4): a=a0+i*math.pi/2; put('PH_CafeChair',x+.72*math.cos(a),y+.72*math.sin(a),12,a+math.pi/2+R.uniform(-.3,.3))
        y+=2.5
    x+=2.45
sign('FOOD COURT',*Pm(210,760),12+4.5,0,.6,(1,.6,.25))
# top floor: open cafe, games, padel
for poly,what in((pg([(118,232),(250,232),(238,300),(224,420),(215,505),(105,505)]),'cafe'),(pg([(95,575),(196,575),(204,700),(220,800),(200,880),(80,880)]),'play')):
    g=(poly&cor(3)).buffer(-1.2); b=g.bounds; x=b[0]
    while x<b[2]:
        y=b[1]
        while y<b[3]:
            if g.contains(Point(x,y)):
                if what=='cafe':
                    if R.random()<.2: put('HM_Sofa',x,y,18,R.choice([0,1.57,3.14]))
                    elif R.random()<.12: put('ML_Planter',x,y,18,0)
                    else:
                        put('PH_CafeTable',x,y,18,0); a0=R.random()*6.28
                        for i in range(4): a=a0+i*math.pi/2; put('PH_CafeChair',x+.72*math.cos(a),y+.72*math.sin(a),18,a+math.pi/2+R.uniform(-.3,.3))
                elif R.random()<.8: put('ML_Arcade',x,y,18,math.pi/2 if int(y)%2 else -math.pi/2)
            y+=2.7 if what=='cafe' else 3.4
        x+=2.7 if what=='cafe' else 1.5
sign('PAPAXA',*Pm(112,470),18+4.4,math.pi-.09,.7,(1,.7,.35)); 
for v in(235,345): put('ML_Padel',*Pm(600,v),18,math.radians(84.6))
sign('PADEL',*Pm(535,290),18+4.5,math.pi,.7,(.6,1,.7))
# ---------------- outside: west canopy, names, east stairs
W=me('Out'); 
def canopy(vc,half,side,z0):
    n=6; dirx=-1 if side=='W' else 1; e=lerpx([(u,v) for u,v in OUT if (u<200)==(side=='W')],vc)
    P=lambda i,j,zz:(*Pm(e+dirx*j*18,vc-half+i*2*half/n),zz)
    for i in range(n):
        for j in range(2):
            h=lambda a,b_:z0+[0,1.7][(a+b_)%2]+b_*.5; a,b_,c,d=P(i,j,h(i,j)),P(i+1,j,h(i+1,j)),P(i+1,j+1,h(i+1,j+1)),P(i,j+1,h(i,j+1))
            for t in((a,b_,c),(a,c,d)) if (i+j)%2 else ((a,b_,d),(b_,c,d)): W.face(t,'ML_Canopy'); W.face([(p[0],p[1],p[2]-.25) for p in t][::-1],'ML_Canopy')
    for i in(0,2,4,6):
        x,y=Pm(e+dirx*30,vc-half+i*2*half/n); W.cyl(x,y,0,z0+1.2,.22,'IN_White',18)
        W.cyl(*Pm(e+dirx*30,vc-half+i*2*half/n),0,.5,.45,'IN_Dark',18,.3)
canopy(521,46,'W',6.4); canopy(537,42,'E',6.4)
w_=math.pi-math.radians(5.4); e_=-math.radians(5.4)
sign('TASHKENT CITY MALL',*Pm(lerpx([(u,v) for u,v in OUT if u<200],400)-4,400),13.5,w_,2.3,(1,.98,.92),10); sign('TASHKENT CITY MALL',*Pm(lerpx([(u,v) for u,v in OUT if u>500],400)+4,400),13.5,e_,2.3,(1,.98,.92),10); sign('CITY MALL',*Pm(262,50),13.2,math.radians(76),1.9,(1,.98,.92),12)
sign('TASHKENT CITY MALL',*Pm(lerpx([(u,v) for u,v in OUT if u<200],521)-37,521),7.6,w_,1.0,(1,.98,.92),12)
rf=(O-hol).buffer(-5); b=rf.bounds
for x in np.arange(b[0],b[2],9):
    for y in np.arange(b[1],b[3],8):
        if rf.contains(Point(x,y)) and R.random()<.42: put(R.choice(['Roof_AC','Roof_AC','Roof_AC','Roof_Tank']),x+R.uniform(-2,2),y+R.uniform(-2,2),24.55,R.choice([0,1.57])-.094,1.6,1.4,1.2)
print({k:len(v) for k,v in I.items()}); print('lights',len(LIGHT),'signs',len(SIGN),'cars',len(CARS),{k:len(v.f) for k,v in M.items()})
pickle.dump(dict(I=I,S=SIGN,L=LIGHT,C=CARS,O=list(O.exterior.coords),M={k:v.dump() for k,v in M.items()}),open('mall.pkl','wb'))
