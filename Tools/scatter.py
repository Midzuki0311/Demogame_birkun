import bpy,json,math,random,struct,collections,sys
from mathutils import Vector
from mathutils.bvhtree import BVHTree
bpy.ops.wm.open_mainfile(filepath=r'D:\Birkun\MapData\tashkent_city.blend',load_ui=False)
K='D:\\Birkun\\MapData\\kit\\'; S=json.load(open(K+'source.json')); R=json.load(open(r'D:\Birkun\MapData\route.json')); TR=json.load(open(K+'trunks.json')); rnd=random.Random(5)
V=[];F=[];M=[]
for o in bpy.data.objects:
    if o.type=='MESH' and o.name.startswith('BK_Gnd'):
        b=len(V); V+=[tuple(v.co) for v in o.data.vertices]
        for p in o.data.polygons: F.append([b+i for i in p.vertices]); M.append(o.data.materials[p.material_index].name[3:])
T=BVHTree.FromPolygons(V,F); W=[];WF=[]
for o in bpy.data.objects:
    if o.type=='MESH' and o.name.startswith(('BK_Bld','BK_Safe')): b=len(W); W+=[tuple(v.co) for v in o.data.vertices]; WF+=[[b+i for i in p.vertices] for p in o.data.polygons]
B=BVHTree.FromPolygons(W,WF)
def g(x,y):
    h=T.ray_cast(Vector((x,y,3)),Vector((0,0,-1))); return (M[h[2]],h[0].z) if h[0] else (None,0)
def free(x,y,r):
    h=B.find_nearest(Vector((x,y,.6)),r); return h[0] is None and not inside(x,y)
def inside(x,y):
    h=B.ray_cast(Vector((x,y,1)),Vector((0,0,1)),400); return h[0] is not None
path=R['path']; 
def dp(x,y): return min(math.hypot(x-a,y-b) for a,b in path)
I=collections.defaultdict(list)
def put(m,x,y,z,yaw,sx=1,sy=None,sz=None,a=0,b=0): I[m].append((x*100,-y*100,z*100,-math.degrees(yaw),sx,sx if sy is None else sy,sx if sz is None else sz,a,b))
U=rnd.uniform; near=lambda x,y,L,d:any(math.hypot(x-q[0],y-q[1])<d for q in L)
# trees
trees=[]
for t,x,y in TR:
    d=dp(x,y); z=g(x,y)[1]
    if d<2.4: continue
    trees.append((x,y)); q=rnd.random()
    if q<.68: s=U(.42,.72); put('PH_TreeA',x,y,z-.05,U(0,6.28),s,s,s*U(.9,1.1),rnd.random(),0)
    else: s=U(1.25,2.0); put('PH_TreeB',x,y,z-.05,U(0,6.28),s,s,s*U(.9,1.15),rnd.random(),0)
# grass and ground cover close to the route
cells=set()
for a,b in path:
    for i in range(-24,25):
        for j in range(-24,25):
            if i*i+j*j<=24*24: cells.add((round(a/2)+i,round(b/2)+j))
G=['GrassA_3','GrassA_4','GrassA_5','GrassA_8','GrassA_9','GrassA_10','GrassA_0','GrassA_1','GrassB_2','GrassB_3','GrassB_4']; edge=[]
for cx,cy in cells:
    x0,y0=cx*2,cy*2; d=dp(x0+1,y0+1); n=int(34 if d<14 else 20 if d<26 else 10)
    k,z=g(x0+1,y0+1)
    for _ in range(n):
        x,y=x0+U(0,2),y0+U(0,2); k,z=g(x,y)
        if k=='Grass':
            if inside(x,y): continue
            q=rnd.random()
            if q<.93: s=U(1.0,2.1); put('PH_'+rnd.choice(G),x,y,z-.01,U(0,6.28),s,s,s*U(.8,1.3),rnd.random(),0)
            elif q<.955: put('PH_Dandelion_%d'%rnd.randrange(5),x,y,z,U(0,6.28),U(.9,1.5),None,None,rnd.random(),0)
            elif q<.985: put('PH_Weed_%d'%rnd.randrange(5),x,y,z,U(0,6.28),U(1,1.9),None,None,rnd.random(),0)
            else: put('PH_ShrubC_%d'%rnd.randrange(4),x,y,z,U(0,6.28),U(1,1.8),None,None,rnd.random(),0)
        elif k in('Pave','Ground','Asphalt') and rnd.random()<.12:
            a=U(0,6.28)
            if g(x+.35*math.cos(a),y+.35*math.sin(a))[0]=='Grass': put('PH_Weed_%d'%rnd.randrange(5),x,y,z,U(0,6.28),U(.8,1.7),None,None,rnd.random(),0)
# shrubs: drifts on lawns and hedges
for _ in range(9000):
    a,b=rnd.choice(path); x,y=a+rnd.gauss(0,20),b+rnd.gauss(0,20)
    if dp(x,y)<3 or g(x,y)[0]!='Grass' or inside(x,y): continue
    if rnd.random()>.11: continue
    for _ in range(rnd.randrange(3,8)):
        u,v=x+rnd.gauss(0,1.1),y+rnd.gauss(0,1.1); k,z=g(u,v)
        if k=='Grass' and dp(u,v)>2.4 and not inside(u,v): put('PH_ShrubB_%d'%rnd.randrange(4) if rnd.random()<.75 else 'PH_BushTree_%d'%rnd.randrange(2,7),u,v,z-.03,U(0,6.28),U(.7,1.25),None,None,rnd.random(),0)
# lamps from the old poles
arms=[((p[1]+p[2])/2,(p[3]+p[4])/2,p[6]) for p in S['prop'] if p[0]=='Lamp']; lamps=[]
for p in S['prop']:
    if p[0]=='Metal' and p[5]<.3 and p[6]>3 and p[2]-p[1]<.6:
        x,y,h=(p[1]+p[2])/2,(p[3]+p[4])/2,p[6]; a=min(arms,key=lambda q:math.hypot(q[0]-x,q[1]-y)); yaw=math.atan2(a[1]-y,a[0]-x) if .2<math.hypot(a[0]-x,a[1]-y)<4 else U(0,6.28)
        s=1 if h>6 else .8; put('StreetLamp',x,y,g(x,y)[1],yaw,s,s,h/8.3,0,0); lamps.append((x,y,yaw))
# cars and barriers: direction from the old boxes
def yawbox(me,vs):
    P=[me.vertices[v].co for v in vs]; best=(0,0)
    for i in range(len(P)):
        e=P[(i+1)%len(P)]-P[i]; L=math.hypot(e.x,e.y)
        if L>best[0]: best=(L,math.atan2(e.y,e.x))
    return best
seen=[]
for o in bpy.data.objects:
    if o.type!='MESH' or not o.name.startswith('BK_Prop'): continue
    me=o.data
    for p in me.polygons:
        n=me.materials[p.material_index].name; c=p.center
        if n in('MI_CarA','MI_CarB','MI_CarC') and p.normal.z>.9:
            L,yw=yawbox(me,p.vertices)
            if L<3 or near(c.x,c.y,seen,1.5): continue
            seen.append((c.x,c.y)); z=g(c.x,c.y)[1]
            if rnd.random()<.2: put('PH_CoveredCar',c.x,c.y,z,yw+math.pi/2,1,None,None,rnd.random(),0)
            else: put('Car',c.x,c.y,z,yw+(math.pi if rnd.random()<.5 else 0),1,None,None,rnd.random(),rnd.random())
        if n=='MI_Barrier' and p.normal.z>.9 and c.z>1:
            L,yw=yawbox(me,p.vertices)
            for e in(-1,1): put('PH_Barrier_B',c.x+e*L*.25*math.cos(yw),c.y+e*L*.25*math.sin(yw),g(c.x,c.y)[1],yw+U(-.04,.04),L/2/1.6,1,1,rnd.random(),0)
# furniture and leftovers of the evacuation
def clear(x,y,r=.5): return free(x,y,r) and dp(x,y)>1.7 and not near(x,y,seen,3) and not near(x,y,trees,.8)
for i,(x,y,yw) in enumerate([l for l in lamps if dp(l[0],l[1])<45]):
    side=yw+math.pi/2; bx,by=x+1.9*math.cos(side),y+1.9*math.sin(side); z=g(bx,by)[1]
    if clear(bx,by,.9):
        th=side
        put('PH_Seat_13',bx,by,z+.45,th); put('PH_Seat_9',bx+.62*math.cos(th),by+.62*math.sin(th),z,th); put('PH_Seat_9',bx-.62*math.cos(th),by-.62*math.sin(th),z,th)
    cx,cy=x-1.0*math.cos(side),y-1.0*math.sin(side)
    if clear(cx,cy): put('PH_TrashCan',cx,cy,g(cx,cy)[1],U(0,6.28),.9)
    for _ in range(rnd.randrange(0,4)):
        a=U(0,6.28); u,v=cx+U(.5,1.1)*math.cos(a),cy+U(.5,1.1)*math.sin(a)
        if clear(u,v,.3): put('PH_TrashBag',u,v,g(u,v)[1],U(0,6.28),U(.8,1.2))
bare=[]
for _ in range(1500):
    a,b=rnd.choice(path); r=U(2.5,20); t=U(0,6.28); x,y=a+r*math.cos(t),b+r*math.sin(t); k,z=g(x,y)
    if k in('Pave','Ground','Asphalt') and clear(x,y,.8) and not near(x,y,bare,5): bare.append((x,y,k,z))
for x,y,k,z in bare:
    q=rnd.random(); yw=U(0,6.28)
    if q<.18: put('PH_Barrier_A',x,y,z,yw); put('PH_Barrier_A',x+1.75*math.cos(yw),y+1.75*math.sin(yw),z,yw+U(-.25,.25))
    elif q<.36: [put('PH_TrashBag',x+U(-.8,.8),y+U(-.8,.8),z,U(0,6.28),U(.8,1.25)) for _ in range(rnd.randrange(2,6))]
    elif q<.48: put('PH_CafeTable',x,y,z,yw); [put('PH_CafeChair',x+.8*math.cos(yw+e),y+.8*math.sin(yw+e),z,yw+e+math.pi/2+U(-.5,.5)) for e in(0,2.1,4.2)]
    elif q<.58: put('PH_Tyre',x,y,z,yw); put('PH_Rim',x+.9,y+.3,z,yw)
    elif q<.70: put('PH_Planter_B',x,y,z,yw,1.3); [put('PH_ShrubD_%d'%rnd.randrange(4),x+e*math.cos(yw),y+e*math.sin(yw),z+.48,U(0,6.28),1.9) for e in(-.5,-.25,0,.25,.5)]
    elif q<.80: put('PH_Chair',x,y,z,yw); put('PH_Chair',x+.9,y-.4,z,yw+1.2)
    elif k=='Asphalt': put('PH_Manhole',x,y,z-.045,yw,1.15)
    else: put('PH_Branches_%d'%rnd.randrange(3),x,y,z,yw,U(.8,1.3))
for x,y in trees:
    if dp(x,y)<40 and rnd.random()<.6: u,v=x+U(-1.6,1.6),y+U(-1.6,1.6); put('PH_Branches_%d'%rnd.randrange(3),u,v,g(u,v)[1],U(0,6.28),U(.6,1.2))
with open(K+'props.bin','wb') as f:
    f.write(struct.pack('<I',len(I)))
    for k,v in I.items(): n=k.encode(); q=[c for r in v for c in r]; f.write(struct.pack('<I',len(n))+n+struct.pack('<I',len(v))+struct.pack('<%df'%len(q),*q))
print('SCATTER',sum(map(len,I.values())),{k:len(v) for k,v in I.items()},'bare',len(bare),'lamps',len(lamps),'cars',len(seen))
im=bpy.data.images.load(r'D:\Birkun\Assets\PolyHaven\textures\concrete_wall_008\Diffuse.jpg')
import numpy as np
a=np.empty(im.size[0]*im.size[1]*4,np.float32); im.pixels.foreach_get(a); a=a.reshape(im.size[1],im.size[0],4)[:,:,:3].mean(2); print('MACRO',a.mean(),a.std(),np.percentile(a,[5,25,50,75,95]))
for t in('leafy_grass','sparse_grass','granite_tile','asphalt_02'):
    im=bpy.data.images.load(r'D:\Birkun\Assets\PolyHaven\textures\%s\Diffuse.jpg'%t); a=np.empty(im.size[0]*im.size[1]*4,np.float32); im.pixels.foreach_get(a); print(t,a.reshape(-1,4)[:,:3].mean(0))
