# shops of the map at their real places: rooms on the ground floor of the drawn houses
import sys,json,math,random,pickle,lzma,collections
sys.path.insert(0,'/mnt/user-data/outputs/city'); 
import lib; from lib import *; import nest
P_='/mnt/user-data/uploads/Birkun/MapData/'; S=json.load(open(P_+'kit/source.json')); nest.apply(S); B=S['bld']; DOOR=pickle.load(open('/mnt/user-data/outputs/city/inter.pkl','rb'))['D']; COL0=pickle.load(open('/mnt/user-data/outputs/city/col.pkl','rb')); SH=json.load(open('/mnt/user-data/outputs/kit/shell5.json'))
FH={'Blvd':3.4,'Mall':6.0,'Pav':3.6,'Glass':3.6,'Apart':2.9,'Public':4.2,'House':3.0}; MW={'Blvd':3.4,'Mall':6.0,'Pav':3.0,'Glass':3.0,'Apart':3.2,'Public':3.6,'House':3.2}
o=pickle.load(lzma.open('/mnt/user-data/uploads/Birkun/Tools/v11/osm2.pkl.xz')); N,W,A=o['N'],o['W'],o['A']; R0=random.Random(77)
rnd=random.Random(5); OUTM=pg(OUT)
def ring(b):
    w=[q for q in b['w'] if q[4]<1]
    if len(w)<3: return None
    E=collections.defaultdict(list)
    for q in w: E[(round(q[0],1),round(q[1],1))].append(q)
    q=w[0]; c=[(q[0],q[1])]; used={id(q)}
    while True:
        c.append((q[2],q[3])); n=[z for z in E[(round(q[2],1),round(q[3],1))] if id(z) not in used]
        if not n: break
        q=n[0]; used.add(id(q))
    g=Polygon(c[:-1] if len(c)>4 else c).buffer(0); return max(parts(g),key=lambda a:a.area,default=None)
KD=[]; G=[]; sidx={}; si=0
for bi,b in enumerate(B):
    rr=random.Random(bi*7+3); k=b['k']; _x=[w[0] for w in b['w']]; _y=[w[1] for w in b['w']]
    if not _x: KD.append(None); G.append(None); continue
    cx,cy=(min(_x)+max(_x))/2,(min(_y)+max(_y))/2; hh=max(w[5] for w in b['w'])
    if k[:4]=='Nest': pass
    elif abs(cx-371)<20 and abs(cy-199)<25: k='Mall'
    elif k!='Glass' and hh>9 and ((-470<cx<270 and 438<cy<720) or (-430<cx<-196 and 60<cy<520)): k='Blvd'
    W_=[w for w in b['w'] if math.hypot(w[2]-w[0],w[3]-w[1])>.05]
    if W_: sidx[bi]=si; si+=1
    KD.append(k); G.append(ring(b))
assert si==len(SH),(si,len(SH))
import pickle as pk
PARK=pk.load(open('/mnt/user-data/outputs/park/park.pkl','rb'))['park']
roads=unary_union([LineString(p) for t,p in W if t.get('highway') in('primary','secondary','tertiary','residential','unclassified','trunk','living_street','pedestrian') and any(abs(q[0])<1400 and abs(q[1])<1300 for q in p)])
MAIN=unary_union([LineString(p) for t,p in W if t.get('highway') in('primary','secondary','tertiary','trunk') and any(abs(q[0])<1400 and abs(q[1])<1300 for q in p)])
# wanted shops
T={'supermarket':'super','convenience':'mini','clothes':'fashion','bakery':'cafe','confectionery':'cafe','electronics':'tech','mobile_phone':'tech','computer':'tech','furniture':'home','cosmetics':'perfume','beauty':'perfume','department_store':'big','mall':'big','books':'book','shoes':'shoes','jewelry':'jewel','toys':'kids','sports':'sport','florist':'perfume','greengrocer':'mini'}
AM={'cafe':'cafe','restaurant':'food','fast_food':'fast','pharmacy':'perfume','bank':'bank'}
L=[]
for t,p in N+[(t,(sum(q[0] for q in p)/len(p),sum(q[1] for q in p)/len(p))) for t,p in A]:
    k=T.get(t.get('shop')) or AM.get(t.get('amenity')); 
    if not k or abs(p[0])>1180 or abs(p[1])>1060 or OUTM.buffer(6).contains(Point(p)): continue
    L.append((0 if k=='super' else 1 if k=='big' else 2,t.get('name') or '',k,p,t.get('shop') or t.get('amenity')))
def brand(n,k,am):
    q=n.lower()
    for a,b,c in(('korzinka','SAVATCHA',(1,.10,.06)),('корзинк','SAVATCHA',(1,.10,.06)),('makro','MAKON',(.10,.85,.22)),('макро','MAKON',(.10,.85,.22)),('havas','HAVO',(1,.45,.05)),('smart','AQLLI',(.15,.5,1)),('magnum','MAGNIT market',(1,.1,.3)),('baraka','BARAKA MARKET',(.1,.8,.3)),('барака','BARAKA MARKET',(.1,.8,.3)),('turkiston','TURKISTON savdo markazi',(1,.9,.7)),('туркистон','TURKISTON savdo markazi',(1,.9,.7))):
        if a in q: return b,c
    if am=='pharmacy': return 'DORIXONA',(.15,1,.35)
    if k=='super': return ('SUPERMARKET 24',(.2,.8,1))
    if k=='mini': return rnd.choice(['OZIQ-OVQAT','MINI MARKET','DO‘KON 24/7','NON va SUT']),(1,.85,.3)
    if k=='big': return 'SAVDO MARKAZI',(1,.92,.75)
    return name(k).upper(),rnd.choice([(1,.95,.88),(1,.55,.2),(.5,.85,1),(1,.8,.45),(.7,1,.6)])
L.sort(key=lambda q:(q[0],math.hypot(*q[3]))); used={}; ST=[]; cuts=collections.defaultdict(list); KILL=[]; path=json.load(open(P_+'route.json'))['path']
near=lambda p:min(math.dist(p,q) for q in path)
LIM={'super':24,'big':5,'mini':14,'fashion':8,'cafe':12,'food':10,'fast':8,'tech':6,'home':3,'perfume':12,'book':2,'shoes':2,'jewel':2,'kids':2,'sport':2,'bank':5}; have=collections.Counter()
for pr,nm,k,p,am in L:
    if have[k]>=LIM.get(k,3): continue
    best=None
    for bi,g in enumerate(G):
        if g is None or bi in DOOR or KD[bi] not in('Apart','Public','Blvd','Glass','House') or PARK.contains(g.centroid): continue
        d=g.distance(Point(p))
        if d>(45 if pr<2 else 22): continue
        for wi,w in enumerate(B[bi]['w']):
            if w[4]>=1: continue
            Lw=math.hypot(w[2]-w[0],w[3]-w[1]); mw=MW[KD[bi]]
            if Lw<mw*1.8 or (bi,wi) in used: continue
            m=((w[0]+w[2])/2,(w[1]+w[3])/2); s=d*1.5+LineString([w[:2],w[2:4]]).distance(Point(p))*.7+min(60,roads.distance(Point(m)))*.6-min(Lw,30)*.35+(3 if MAIN.distance(Point(m))>40 else 0)
            if best is None or s<best[0]: best=(s,bi,wi,Lw)
    if not best: continue
    _,bi,wi,Lw=best; w=B[bi]['w'][wi]; kk=KD[bi]; mw=MW[kk]; n=max(1,round(Lw/mw)); st=Lw/n; H=w[5]-max(0,w[4]); nf=max(1,round(H/FH[kk])); fh=H/nf; dx,dy=(w[2]-w[0])/Lw,(w[3]-w[1])/Lw; nx,ny=dy,-dx
    want={'super':30,'big':34}.get(k,11); m=min(n,max(2,round(want/st))); sp=((p[0]-w[0])*dx+(p[1]-w[1])*dy)/st; c0=int(min(max(0,round(sp-m/2)),n-m))
    a=c0*st+(.25 if c0==0 else 0); b_=(c0+m)*st-(.25 if c0+m==n else 0); dep={'super':26,'big':30}.get(k,11); q=lambda u,v:(w[0]+dx*u-nx*v,w[1]+dy*u-ny*v)
    room=max(parts(Polygon([q(a,-.02),q(b_,-.02),q(b_,dep),q(a,dep)])&G[bi].buffer(-.0).union(Polygon([q(a,-.05),q(b_,-.05),q(b_,.4),q(a,.4)]))),key=lambda t:t.area,default=None)
    if room is None or room.area<32 or any(room.intersects(r[0]) for r in ST if r[1]==bi): continue
    room=room.simplify(.05); used[bi,wi]=1; have[k]+=1; cuts[bi,wi].append((c0*st,(c0+m)*st,fh)); ST.append((room,bi,k,nm))
    KILL+=[(w[0]+dx*(c+.5)*st,w[1]+dy*(c+.5)*st) for c in range(c0,c0+m)]
    lab,col=brand(nm,k,am); z=.05; f=me('Store_%d'%(len(ST)//12)); C=Polygon([q(a-1,-.03),q(b_+1,-.03),q(b_+1,-6),q(a-1,-6)]); line=LineString([q(a,0),q(b_,0)]); gh=min(3.4,fh-.62); sty=rnd.choice([('IN_Dark','IN_Dark',col),('IN_White','IN_Dark',col),('ML_Oak','IN_Dark',col)]) if k not in('super','big') else (('ML_Trim','IN_Steel',col))
    dp=bay_front(0,room,line,C,sty,None,z,True,gh,fh-z,f)
    nn=math.atan2(ny,nx); hgt=min(.56 if k in('super','big') else .36,(fh-gh)*.52); sx,sy=q((a+b_)/2,-.58); sw=min(b_-a-.6,max(2.5,len(lab)*hgt*1.15+.8)); f.box((sx+nx*-.2,sy+ny*-.2),(sw,.36),z+gh+.02,z+fh-.08,'IN_Dark',math.atan2(dy,dx)); sign(lab,sx-nx*.02+nx*.0,sy+ny*.0,z+(gh+fh)/2-.05,nn,hgt,col,9)
    typ={'mini':'super' if room.area>90 else 'book','big':'fashion'}.get(k,k); FF=line.buffer(.3,cap_style=2); f.flat(room,z,rnd.choice(FLOOR.get(typ,['IN_Tile']))); f.flat(room,fh-.12,'IN_Ceil',False); f.prism((room-room.buffer(-.12))-FF,z-.05,fh-.1,rnd.choice(WALLS))
    if k=='mini': 
        FN=lib.furnish; FN(0,room,z,'kids',[line],dp,'mini')
    else: furnish(0,room,z,typ,[line],dp)
    panels(room,fh-.15,2.6); ar=room.area; nl=max(1,round(ar/110)); rp=[]
    for _ in range(nl*40):
        b__=room.bounds; pt=Point(R.uniform(b__[0],b__[2]),R.uniform(b__[1],b__[3]))
        if room.buffer(-1.2).contains(pt) and all(pt.distance(o_)>6.5 for o_ in rp): rp.append(pt); light(pt.x,pt.y,fh-.7,70,1300)
        if len(rp)>=nl: break
print('stores',len(ST),have); print([(nm,KD[bi],round(r.centroid.x),round(r.centroid.y),round(r.area)) for r,bi,k,nm in ST])
# ---- walls again: collision and backing with openings, without the old mall
def pieces(bi,wi,L_,z0,z1):
    q=sorted(cuts.get((bi,wi),[])); out=[]; p=0
    for a,b,h in q: out+=[(p,a,z0,z1),(a,b,z0+h-.05,z1)]; p=b
    return out+[(p,L_,z0,z1)] if q else [(0,L_,z0,z1)]
CUTS=[Polygon(c) for c in json.load(open('/mnt/user-data/outputs/v12/metro/metro.json'))['CUT']]; REM=[bi for bi,g in enumerate(G) if g is not None and any(g.intersects(c) for c in CUTS)]; print('houses over the stairs',[(bi,KD[bi],round(G[bi].area)) for bi in REM]); MALL=[bi for bi in range(len(B)) if KD[bi]=='Mall']+REM; print('mall ids',MALL)
import os
HC=pickle.load(open('homes_c.pkl','rb')) if os.path.exists('homes_c.pkl') else dict(ids=[],colo=[]); HI=set(HC['ids']); assert not any(r[1] in HI for r in ST),'a shop in an open house'
V=[];F=[]
CH=collections.defaultdict(lambda:([],[]))
def quad(V,F,p): i=len(V); V.extend(p); F.extend([(i,i+1,i+2),(i,i+2,i+3)])
for bi,b in enumerate(B):
    if not b['w']: continue
    c=(int(b['w'][0][0]//250),int(b['w'][0][1]//250)); V,F=CH[c]
    if bi in MALL: continue
    if bi not in DOOR and bi not in HI:
        for wi,(x0,y0,x1,y1,z0,z1) in enumerate(b['w']):
            L_=math.hypot(x1-x0,y1-y0)
            for a,e,h0,h1 in pieces(bi,wi,L_,z0,z1):
                if e-a<.02 or h1-h0<.02: continue
                p=lambda u,z:(x0+(x1-x0)*u/max(L_,1e-6),y0+(y1-y0)*u/max(L_,1e-6),z); quad(V,F,[p(a,h0),p(e,h0),p(e,h1),p(a,h1)])
    for r in b['r']: i=len(V); V.extend(r); F.extend([(i,i+k,i+k+1) for k in range(1,len(r)-1)])
v,f=COL0['C']['open_']; mg=G[793].buffer(1.); keep=[t for t in f if not mg.contains(Point(sum(v[i][0] for i in t)/3,sum(v[i][1] for i in t)/3))]; v=[tuple(q) for q in v]; F2=[tuple(t) for t in keep]
def cq(p): i=len(v); v.extend(p); F2.extend([(i,i+1,i+2),(i,i+2,i+3)])
for x0,y0,th,L,z0,z1,g,h in HC['colo']:
    C_,S_=math.cos(th),math.sin(th); q=lambda u,w,z:(x0+u*C_-w*S_,y0+u*S_+w*C_,z); p=0
    def bx(u0,u1,a,b):
        if u1-u0<.02 or b-a<.02: return
        cq([q(u0,0,a),q(u1,0,a),q(u1,0,b),q(u0,0,b)]); cq([q(u1,.22,a),q(u0,.22,a),q(u0,.22,b),q(u1,.22,b)]); cq([q(u0,.22,a),q(u0,0,a),q(u0,0,b),q(u0,.22,b)]); cq([q(u1,0,a),q(u1,.22,a),q(u1,.22,b),q(u1,0,b)]); cq([q(u0,0,a),q(u0,.22,a),q(u1,.22,a),q(u1,0,a)])
    for a,b in g: bx(p,a,z0,z1); bx(a,b,z0+h,z1); p=b
    bx(p,L,z0,z1)
keep=F2; CH['open','']=(v,keep); print('open col',len(f),'->',len(keep))
SHN=[]
for bi,b in enumerate(B):
    if bi not in sidx: continue
    s=SH[sidx[bi]]
    if bi in MALL: SHN.append(dict(w=[],r=[],k=s['k'])); continue
    if bi in HI: SHN.append(dict(w=[],r=s['r'],k=s['k'])); continue
    if any((bi,wi) in cuts for wi in range(len(b['w']))) and s['w']:
        W2=[]; j=0; Wv=[(wi,w) for wi,w in enumerate(b['w']) if math.hypot(w[2]-w[0],w[3]-w[1])>.05 and w[5]-max(0,w[4])>=.4]; assert len(Wv)==len(s['w'])
        for (wi,w),qd in zip(Wv,s['w']):
            L_=math.hypot(w[2]-w[0],w[3]-w[1]); A_,B_=qd[0],qd[1]
            for a,e,h0,h1 in pieces(bi,wi,L_,qd[0][2],qd[2][2]):
                if e-a<.02 or h1-h0<.02: continue
                p=lambda u,z:[A_[0]+(B_[0]-A_[0])*u/L_,A_[1]+(B_[1]-A_[1])*u/L_,z]; W2.append([p(a,h0),p(e,h0),p(e,h1),p(a,h1)])
        SHN.append(dict(w=W2,r=s['r'],k=s['k']))
    else: SHN.append(s)
json.dump(SHN,open('shell6.json','w')); pickle.dump({'%s_%s'%k:([tuple(map(float,q)) for q in v],[tuple(map(int,t)) for t in f]) for k,(v,f) in CH.items()},open('col6.pkl','wb'),protocol=4)
near_b=unary_union([g.buffer(.9) for bi,g in enumerate(G) if g is not None and bi not in MALL and g.distance(OUTM)<6]); clean=max(parts(unary_union([OUTM,G[793]]).buffer(1.6)-near_b),key=lambda q:q.area); print('clean',clean.area)
json.dump(dict(I=lib.I,S=lib.SIGN,L=lib.LIGHT,C=[],KILL=[(round(x*100,1),round(-y*100,1)) for x,y in KILL],REM=[list(G[bi].buffer(1.3).exterior.coords) for bi in REM]),open('stores.json','w')); pickle.dump(dict(M={k:v.dump() for k,v in lib.M.items()}),open('stores.pkl','wb'))
d=pickle.load(open('mall.pkl','rb')); json.dump(dict(I=d['I'],S=d['S'],L=d['L'],C=d['C'],O=list(clean.exterior.coords)),open('mall.json','w')); print({k:len(v) for k,v in lib.I.items()},'lights',len(lib.LIGHT))
json.dump([(list(r.exterior.coords),k,nm) for r,bi,k,nm in ST],open('stores_list.json','w'))
