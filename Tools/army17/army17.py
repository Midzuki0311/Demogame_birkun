# the army, the phone and things of the tasks. blender -b --python army17.py -- out.fbx [preview.png]
import bpy,bmesh,sys,math,random
from mathutils import Vector as V, Matrix as M
A=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_homefile(use_empty=True); R=random.Random(5)
COL={'AR_Camo':(.16,.18,.10),'AR_Green':(.10,.13,.07),'AR_Black':(.02,.02,.022),'AR_Metal':(.32,.33,.34),'AR_Glass':(.05,.08,.09),'AR_Clear':(.4,.5,.55),'AR_Rubber':(.025,.025,.025),'AR_Tan':(.22,.18,.11),'AR_Red':(.5,.02,.02),'AR_White':(.8,.8,.78),'AR_Lamp':(1,.9,.7),'AR_Screen':(.1,.4,.9),'AR_Canvas':(.13,.15,.09),'AR_Sand':(.33,.27,.17),'AR_Yellow':(.75,.5,.02)}
def mat(n):
    m=bpy.data.materials.get(n)
    if not m:
        m=bpy.data.materials.new(n); m.diffuse_color=(*COL[n],1)
    return m
class B:
    """one model made of many pieces"""
    def __init__(s,name): s.name=name; s.P=[]
    def add(s,bm,m,bevel=0,seg=2,sub=0,smooth=.7,uv=None,t=None):
        me=bpy.data.meshes.new('p'); bm.to_mesh(me); bm.free(); o=bpy.data.objects.new('p',me); bpy.context.scene.collection.objects.link(o)
        if bevel: d=o.modifiers.new('b','BEVEL'); d.width=bevel; d.segments=seg; d.limit_method='ANGLE'; d.angle_limit=.6; d.harden_normals=False
        if sub: d=o.modifiers.new('s','SUBSURF'); d.levels=sub
        if bevel or sub:
            e=bpy.context.evaluated_depsgraph_get(); n=bpy.data.meshes.new_from_object(o.evaluated_get(e)); o.modifiers.clear(); o.data=n; me=n
        me.materials.clear(); me.materials.append(mat(m))
        if t: me.transform(t)
        l=me.uv_layers.active or me.uv_layers.new(name='UVMap')
        if uv!='keep':
            for p in me.polygons:
                a=max(range(3),key=lambda i:abs(p.normal[i])); i,j=((1,2),(0,2),(0,1))[a]
                for k in p.loop_indices: c=me.vertices[me.loops[k].vertex_index].co; l.data[k].uv=(c[i],c[j])
        me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); me.set_sharp_from_angle(angle=smooth)
        s.P.append(o); return o
    def box(s,c,d,m,bevel=.01,r=None,seg=2,taper=None):
        bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1)
        for v in bm.verts:
            if taper and v.co.z>0: v.co.x*=taper[0]; v.co.y*=taper[1]
            v.co=V((v.co.x*d[0],v.co.y*d[1],v.co.z*d[2]))
        T=M.Translation(c)@(r if r else M())
        return s.add(bm,m,min(bevel,min(d)*.49),seg,t=T)
    def cyl(s,a,b,r,m,r2=None,n=20,bevel=0,cap=True):
        a,b=V(a),V(b); bm=bmesh.new(); bmesh.ops.create_cone(bm,cap_ends=cap,segments=n,radius1=r,radius2=r if r2 is None else r2,depth=(b-a).length)
        return s.add(bm,m,bevel,2,t=M.Translation((a+b)/2)@(b-a).to_track_quat('Z','Y').to_matrix().to_4x4())
    def ball(s,c,d,m,n=20,r=None,cut=None):
        bm=bmesh.new(); bmesh.ops.create_uvsphere(bm,u_segments=n,v_segments=n//2+2,radius=.5)
        for v in bm.verts: v.co=V((v.co.x*d[0],v.co.y*d[1],v.co.z*d[2]))
        if cut is not None: bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,cut),plane_no=(0,0,-1),clear_outer=True)
        return s.add(bm,m,t=M.Translation(c)@(r or M()))
    def loft(s,rings,m,closed=True,cap=True,solid=0,smooth=.7,sub=0):
        bm=bmesh.new(); L=[[bm.verts.new(p) for p in r] for r in rings]; n=len(rings[0])
        for a,b in zip(L,L[1:]):
            for i in range(n if closed else n-1): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
        if cap and closed: bm.faces.new(L[0][::-1]); bm.faces.new(L[-1])
        bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
        if solid: 
            g=bmesh.ops.solidify(bm,geom=bm.faces[:],thickness=solid)
            bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
        return s.add(bm,m,sub=sub,smooth=smooth)
    def tube(s,pts,r,m,n=10):
        pts=[V(p) for p in pts]; rings=[]
        for i,p in enumerate(pts):
            d=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized(); q=d.to_track_quat('Z','Y')
            rings.append([p+q@V((math.cos(k*math.tau/n)*r,math.sin(k*math.tau/n)*r,0)) for k in range(n)])
        return s.loft(rings,m)
    def text(s,t,c,size,m,rot,ext=.002):
        cu=bpy.data.curves.new('t','FONT'); cu.body=t; cu.size=size; cu.extrude=ext; cu.align_x='CENTER'; cu.align_y='CENTER'; cu.resolution_u=2
        o=bpy.data.objects.new('t',cu); bpy.context.scene.collection.objects.link(o); me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o)
        bm=bmesh.new(); bm.from_mesh(me); return s.add(bm,m,t=M.Translation(c)@rot)
    def end(s):
        bpy.ops.object.select_all(action='DESELECT')
        for o in s.P: o.select_set(True)
        bpy.context.view_layer.objects.active=s.P[0]; bpy.ops.object.join(); o=bpy.context.view_layer.objects.active; o.name='SM_AR_'+s.name; o.data.name=o.name; return o
RX=lambda a:M.Rotation(math.radians(a),4,'X'); RY=lambda a:M.Rotation(math.radians(a),4,'Y'); RZ=lambda a:M.Rotation(math.radians(a),4,'Z')

# ------------------------------------------------ what hangs on a man. Front is -Y, metres, in the pose of the model
HEAD=(0,-.018,1.745)      # the middle of the skull
def helmet(name,kind):
    b=B(name); cx,cy,cz=HEAD; main='AR_White' if kind=='med' else 'AR_Camo'
    rings=[]; N=40
    for k in range(13):
        t=k/12*math.pi/2; r=[]
        for i in range(N):
            a=i/N*math.tau; fx,fy=math.cos(a),math.sin(a)
            low=-.005 if fy<-.5 else (-.048 if abs(fx)>.6 else -.055)     # higher over the eyes, lower at the ears and the neck
            f=(fy+.5)/1.0; f=max(0,min(1,f)); low=-.004*(1-f)-.056*f
            z=low+( .134-low)*math.sin(t)**1.0; c=math.cos(t)**.82 if k<12 else .02
            r.append((cx+fx*.099*c*(1+.02*math.cos(t)),cy+.008+fy*(.122 if fy<0 else .126)*c,cz+z))
        rings.append(r)
    b.loft(rings,main,cap=False,solid=-.008,smooth=1.1)
    # the rim
    b.tube([V(p) for p in rings[0]]+[V(rings[0][0])],.0045,'AR_Black',8)
    # side rails and the plate for the lamp
    for s in(-1,1):
        b.box((cx+s*.1035,cy+.012,cz+.018),(.010,.095,.020),'AR_Black',.003,RY(-s*12)); b.box((cx+s*.1075,cy-.045,cz+.018),(.018,.034,.024),'AR_Black',.004)
        b.tube([(cx+s*.088,cy-.03,cz-.02),(cx+s*.081,cy-.040,cz-.100),(cx+s*.052,cy-.072,cz-.168),(0,cy-.088,cz-.188)],.0045,'AR_Tan',6)
        b.tube([(cx+s*.085,cy+.06,cz-.045),(cx+s*.084,cy+.0,cz-.090),(cx+s*.080,cy-.040,cz-.102)],.0045,'AR_Tan',6)
        b.ball((cx+s*.092,cy+.012,cz-.045),(.030,.062,.072),'AR_Black',14)
    b.box((cx,cy-.119,cz+.055),(.036,.012,.034),'AR_Black',.003,RX(-22))
    if kind=='med':
        for d in((.05,.016),(.016,.05)): b.box((cx,cy-.100,cz+.088),(d[0],.008,d[1]),'AR_Red',.001,RX(-40))
        for s in(-1,1):
            for d in((.05,.016),(.016,.05)): b.box((cx+s*.094,cy+.02,cz+.062),(.008,d[0],d[1]),'AR_Red',.001,RY(-s*28))
    if kind=='visor':
        for s in(-1,1): b.cyl((cx+s*.104,cy-.03,cz+.045),(cx+s*.118,cy-.03,cz+.045),.017,'AR_Black',bevel=.003)
        rr=[]
        for k in range(9):
            z=cz+.052-.165*k/8; e=.145+.012*math.sin(k/8*math.pi); rr.append([(cx+math.sin(a)*(.114),cy-.005-math.cos(a)*e,z) for a in [math.radians(-82+164*i/24) for i in range(25)]])
        b.loft(rr,'AR_Clear',closed=False,cap=False,solid=.003)
        b.tube(rr[0],.005,'AR_Black',6); b.tube(rr[-1],.004,'AR_Black',6)
    return b.end()
helmet('Helmet',''); helmet('HelmetVisor','visor'); helmet('HelmetMed','med')
b=B('Cap'); cx,cy,cz=HEAD; rings=[]
for k in range(9):
    t=k/8; w=.097+.010*math.sin(t*2.2); z=cz+.012+.085*t+ (0 if k<7 else .012*(k-6)); c=1 if k<7 else (.86 if k==7 else .05); rings.append([(cx+math.cos(a)*w*c,cy+.006+math.sin(a)*(w+.022)*c,z+.010*math.sin(a)*t) for a in [i/32*math.tau for i in range(32)]])
b.loft(rings,'AR_Camo',cap=True,smooth=1.0)
rr=[[(cx+math.sin(a)*(.095+.0*k),cy-.010-math.cos(a)*(.108+.016*k),cz+.016-.006*k-.010*abs(math.sin(a))) for a in [math.radians(-58+116*i/16) for i in range(17)]] for k in range(5)]
b.loft(rr,'AR_Camo',closed=False,cap=False,solid=.004); b.box((cx,cy-.112,cz+.056),(.03,.006,.03),'AR_Yellow',.004,RX(-8)); b.end()

# the body: half width and the front and the back at every height, from the sweater
T=[(1.00,.180,-.163,.110),(1.06,.173,-.163,.104),(1.10,.172,-.160,.115),(1.14,.164,-.158,.136),(1.18,.156,-.150,.143),(1.22,.168,-.148,.144),(1.26,.180,-.149,.144),(1.30,.186,-.143,.143),(1.34,.190,-.138,.139),(1.38,.190,-.130,.134),(1.42,.185,-.114,.126),(1.46,.175,-.092,.117),(1.50,.15,-.07,.105)]
def body(z):
    for a,c in zip(T,T[1:]):
        if z<=c[0]: t=max(0,(z-a[0])/(c[0]-a[0])); return [a[i]+(c[i]-a[i])*t for i in(1,2,3)]
    return list(T[-1][1:])
def skin(x,z,front,off):
    w,f,k=body(z); u=min(1,abs(x)/(w+.02)); d=(1-u**2.7)**(1/2.7); m=(f+k)/2; return m+((f-off)-m)*d if front else m+((k+off)-m)*d
def vest(name,med):
    b=B(name); c='AR_White' if med else 'AR_Camo'
    def panel(front,x1,z0,z1,off,th,m,nx=16,nz=14,top=None):
        rr=[]
        for k in range(nz+1):
            z=z0+(z1-z0)*k/nz; w=x1 if z<z1-.09 else x1-(.06*((z-(z1-.09))/.09)**1.5)
            rr.append([(-w+2*w*i/nx,skin(-w+2*w*i/nx,z,front,off),z) for i in range(nx+1)])
        b.loft(rr,m,closed=False,cap=False,solid=th*(1 if front else -1))
        return rr
    panel(True,.145,1.085,1.455,.030,.022,c); panel(False,.150,1.085,1.475,.030,.022,c)
    panel(True,.118,1.15,1.41,.040,.012,'AR_Canvas'); 
    # round the sides
    rr=[]
    for k in range(6):
        z=1.09+.13*k/5; w,f,kk=body(z); r=[]
        for i in range(48):
            a=i/48*math.tau; u=2/2.7; co,si=math.cos(a),math.sin(a); mx=w+.022; my=(kk-f)/2+.022; r.append((math.copysign(abs(co)**u,co)*mx,(f+kk)/2+math.copysign(abs(si)**u,si)*my,z))
        rr.append(r)
    b.loft(rr,'AR_Canvas',cap=False,solid=.008)
    for s in(-1,1):   # straps over the shoulders
        P=[(s*.088,skin(.088,1.43,True,.035),1.43),(s*.092,-.075,1.485),(s*.096,-.03,1.515),(s*.098,.02,1.522),(s*.096,.07,1.508),(s*.090,skin(.09,1.45,False,.035),1.45)]
        rr=[]
        for i,p in enumerate(P): rr.append([(p[0]+d*.030,p[1],p[2]-abs(d)*.004) for d in(-1,-.5,0,.5,1)])
        b.loft(rr,c,closed=False,cap=False,solid=.014,smooth=1.2)
    for z in(1.235,1.265,1.295,1.325,1.355,1.385):    # webbing
        for fr in(True,False):
            rr=[[(x,skin(x,z+d,fr,.044 if fr else .034),z+d) for x in [-.115+.23*i/10 for i in range(11)]] for d in(-.008,.008)]; b.loft(rr,'AR_Tan',closed=False,cap=False,solid=.004)
    if med:
        for d in((.09,.03),(.03,.09)): b.box((0,skin(0,1.32,True,.050),1.325),(d[0],.008,d[1]),'AR_Red',.001)
        for d in((.13,.042),(.042,.13)): b.box((0,skin(0,1.32,False,.040),1.325),(d[0],.008,d[1]),'AR_Red',.001)
        for x in(-.075,.02,.095): b.box((x,skin(x,1.15,True,.062),1.15),(.08,.05,.11),'AR_Green',.012,RZ(x*120))
    else:
        for x in(-.082,0,.082):   # magazines
            a=RZ(x*170); y=skin(x,1.16,True,.058); b.box((x,y,1.155),(.072,.040,.125),'AR_Green',.008,a); b.box((x,y-.004,1.222),(.074,.046,.035),'AR_Green',.008,a); b.box((x,y-.022,1.19),(.022,.006,.07),'AR_Tan',.002,a)
        y=skin(.07,1.34,True,.058); b.box((.075,y,1.33),(.060,.036,.115),'AR_Green',.008,RZ(12)); b.box((.075,y,1.385),(.050,.030,.07),'AR_Black',.006,RZ(12)); b.tube([(.092,y+.005,1.41),(.104,y+.03,1.53),(.110,y+.07,1.66)],.0035,'AR_Black',6)
        b.box((-.060,skin(-.06,1.35,True,.052),1.35),(.085,.020,.06),'AR_Green',.006,RZ(-10)); b.box((-.060,skin(-.06,1.35,True,.064),1.352),(.062,.004,.034),'AR_Black',.002,RZ(-10))
        b.text('HIMOYA',(-.060,skin(-.06,1.35,True,.0665),1.352),.0135,'AR_White',RZ(-10)@RX(90),.0006)
        b.box((.155,skin(.15,1.15,True,.03)-.0,1.15),(.05,.075,.10),'AR_Green',.01,RZ(40)); b.box((-.155,skin(.15,1.15,True,.03),1.15),(.05,.075,.10),'AR_Green',.01,RZ(-40))
        b.text('HIMOYA',(0,skin(0,1.42,False,.045),1.425),.042,'AR_White',RZ(180)@RX(90),.001)
    return b.end()
vest('Vest',False); vest('VestMed',True)
def pack(name,med):
    b=B(name); y=.175; c='AR_White' if med else 'AR_Camo'; g='AR_Red' if med else 'AR_Green'
    b.box((0,y+.085,1.285),(.30,.17,.40),c,.045,seg=4,taper=(.92,.86)); b.box((0,y+.19,1.215),(.22,.07,.20),c,.028,seg=3); b.box((0,y+.175,1.40),(.20,.05,.11),c,.022,seg=3)
    for s in(-1,1): b.box((s*.165,y+.09,1.19),(.06,.12,.18),c,.022,seg=3); b.box((s*.085,y+.19,1.28),(.022,.085,.34),'AR_Tan',.003)
    b.box((0,y+.085,1.49),(.24,.11,.012),'AR_Tan',.003); b.cyl((-.17,y+.07,1.055),(.17,y+.07,1.055),.060,'AR_Canvas' if not med else 'AR_White',bevel=.01)
    for s in(-1,1): b.cyl((s*.1-.01,y+.07,1.055),(s*.1+.01,y+.07,1.055),.063,'AR_Tan')
    if med:
        for d in((.14,.045),(.045,.14)): b.box((0,y+.228,1.225),(d[0],.006,d[1]),'AR_Red',.001)
    return b.end()
pack('Pack',False); pack('PackMed',True)
b=B('Belt'); rr=[]
for z in(.975,1.02):
    rr.append([(math.copysign(abs(math.cos(a))**.8,math.cos(a))*.190,-.028+math.copysign(abs(math.sin(a))**.8,math.sin(a))*.150,z) for a in [i/40*math.tau for i in range(40)]])
b.loft(rr,'AR_Tan',cap=False,solid=.006); b.box((0,-.182,.998),(.055,.012,.042),'AR_Black',.004)
b.box((.205,-.03,.93),(.045,.085,.15),'AR_Black',.012,RY(-4)); b.box((.215,-.045,1.01),(.030,.045,.07),'AR_Black',.006,RX(-14)); b.box((-.205,.0,.955),(.05,.10,.11),'AR_Green',.012); b.box((-.13,.115,.96),(.09,.05,.10),'AR_Green',.012,RZ(25)); b.box((.13,.115,.96),(.09,.05,.10),'AR_Green',.012,RZ(-25)); b.cyl((0,.14,.90),(0,.14,1.01),.038,'AR_Green',bevel=.008); b.end()

# ------------------------------------------------ the shield, looks along +X
b=B('Shield'); W,HH=.29,.56
def sh(y,z): return .05*(1-(y/W)**2)-.0+ -.02*max(0,(z-.38)/.18)
def sheet(y0,y1,z0,z1,th,m,off=0,ny=14,nz=10):
    rr=[[(sh(y0+(y1-y0)*i/ny,z0+(z1-z0)*k/nz)+off,y0+(y1-y0)*i/ny,z0+(z1-z0)*k/nz) for i in range(ny+1)] for k in range(nz+1)]
    b.loft(rr,m,closed=False,cap=False,solid=th)
sheet(-W,W,-HH,.24,.014,'AR_Black'); sheet(-W,-.20,.24,.42,.014,'AR_Black',ny=4); sheet(.20,W,.24,.42,.014,'AR_Black',ny=4); sheet(-W,W,.42,HH,.014,'AR_Black')
sheet(-.20,.20,.24,.42,.010,'AR_Clear')
E=[(sh(y,z)+.006,y,z) for y,z in [(-.20+.4*i/8,.24) for i in range(9)]+[(.20,.24+.18*i/4) for i in range(1,5)]+[(.20-.4*i/8,.42) for i in range(1,9)]+[(-.20,.42-.18*i/4) for i in range(1,5)]]; b.tube(E,.011,'AR_Green',8)
E=[(sh(y,z),y,z) for y,z in [(-W+2*W*i/14,-HH) for i in range(15)]+[(W,-HH+2*HH*i/12) for i in range(1,13)]+[(W-2*W*i/14,HH) for i in range(1,15)]+[(-W,HH-2*HH*i/12) for i in range(1,13)]]; b.tube(E,.011,'AR_Rubber',8)
for y in range(-2,3): 
    for z in(-.50,-.05,.20,.47): b.ball((sh(y*.125,z)+.012,y*.125,z),(.012,.018,.018),'AR_Metal',8)
bm=bmesh.new(); b.text('HIMOYA',(sh(0,.09)+.017,0,.09),.115,'AR_White',RZ(90)@RX(90),.001)
b.box((.0,0,-.10),(.03,.20,.10),'AR_Green',.01); b.tube([(-.00,-.09,-.10),(-.07,-.09,-.10),(-.07,.09,-.10),(-.0,.09,-.10)],.013,'AR_Rubber',8); b.box((sh(0,-.2)+.018,.0,.50),(.03,.10,.035),'AR_Black',.008); b.ball((.075,0,.50),(.014,.07,.022),'AR_Lamp',12); b.end()

# ------------------------------------------------ armoured car, +X is the front, wheels at 1.78 / -1.62
def hull(b):
    X=[(-2.75,.95,2.05),(-2.68,.62,2.20),(-1.2,.55,2.32),(.55,.55,2.32),(1.35,.60,2.22),(1.95,.62,1.62),(2.72,.66,1.48),(2.86,.80,1.25)]
    rr=[]
    for x,lo,hi in X:
        w=1.12; wt=.92 if hi>1.8 else 1.02; mid=1.22
        rr.append([(x,-.80,lo),(x,.80,lo),(x,w,min(mid,hi-.1)-.25),(x,w,min(mid,hi-.1)+.12),(x,wt,hi),(x,-wt,hi),(x,-w,min(mid,hi-.1)+.12),(x,-w,min(mid,hi-.1)-.25)])
    bm=bmesh.new(); L=[[bm.verts.new(p) for p in r] for r in rr]
    for a,c in zip(L,L[1:]):
        for i in range(8): bm.faces.new((a[i],a[(i+1)%8],c[(i+1)%8],c[i]))
    bm.faces.new(L[0]); bm.faces.new(L[-1][::-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:]); b.add(bm,'AR_Camo',.022,2)
def wagon(name,wheels):
    b=B(name); hull(b)
    for s in(-1,1):
        for x in(1.78,-1.62):      # arches
            rr=[[(x+math.cos(a)*r,s*(.92+d),.56+math.sin(a)*r) for a in [math.radians(-8+196*i/16) for i in range(17)]] for r,d in((.70,0),(.70,.27),(.64,.27))]
            b.loft(rr,'AR_Green',closed=False,cap=False,solid=.012)
            b.cyl((x,s*.60,.56),(x,s*.96,.56),.60,'AR_Black',n=24)
        for x,w in((1.02,.62),(.05,.70),(-.95,.60)):   # windows and doors
            rot=RX(-s*11.5); b.box((x,s*1.085,1.80),(w,.05,.42),'AR_Green',.02,RX(s*12)); b.box((x,s*1.110,1.80),(w-.12,.03,.30),'AR_Glass',.01,RX(s*12))
        for x in(1.02,-.0): 
            b.box((x,s*1.125,1.12),(.80,.03,.62),'AR_Camo',.02); b.box((x-.30,s*1.15,1.22),(.16,.03,.035),'AR_Black',.008); 
            for z in(.92,1.35): b.cyl((x+.42,s*1.14,z-.05),(x+.42,s*1.14,z+.05),.022,'AR_Black')
        b.box((.5,s*1.02,.50),(1.5,.24,.05),'AR_Black',.01); b.box((-1.9,s*1.13,1.20),(.55,.10,.42),'AR_Green',.02); b.cyl((-2.35,s*1.16,1.0),(-2.35,s*1.16,1.45),.085,'AR_Green',bevel=.015)
        b.box((2.80,s*.72,1.10),(.10,.34,.22),'AR_Black',.02); b.cyl((2.84,s*.72,1.10),(2.875,s*.72,1.10),.085,'AR_Lamp',n=24); b.tube([(2.84,s*.55,.96),(2.94,s*.55,1.0),(2.94,s*.55,1.2),(2.84,s*.55,1.24)],.012,'AR_Black'); b.tube([(2.84,s*.89,.96),(2.94,s*.89,1.0),(2.94,s*.89,1.2),(2.84,s*.89,1.24)],.012,'AR_Black')
        b.tube([(1.62,s*1.02,1.72),(1.78,s*1.28,1.78),(1.78,s*1.30,1.90)],.014,'AR_Black'); b.box((1.78,s*1.32,1.98),(.06,.20,.30),'AR_Black',.02); b.box((-2.77,s*.86,1.30),(.05,.12,.24),'AR_Red',.01)
        b.box((.66,s*.46,2.40),(.16,.30,.14),'AR_Black',.02); b.box((.745,s*.46,2.40),(.02,.24,.09),'AR_Lamp',.005)
    b.box((1.68,0,1.96),(.05,1.62,.50),'AR_Green',.02,RY(-46)); 
    for s in(-1,1): b.box((1.70,s*.40,1.975),(.05,.70,.40),'AR_Glass',.01,RY(-46))
    for i in range(7): b.box((2.865,0,.88+.065*i),(.05,1.0,.028),'AR_Black',.006)
    b.box((3.02,0,.70),(.22,2.1,.26),'AR_Green',.04); b.tube([(3.10,-.75,.80),(3.20,-.75,1.20),(3.20,.75,1.20),(3.10,.75,.80)],.035,'AR_Black'); b.tube([(3.16,-.25,.80),(3.20,-.25,1.20)],.025,'AR_Black'); b.tube([(3.16,.25,.80),(3.20,.25,1.20)],.025,'AR_Black'); b.cyl((3.12,-.16,.70),(3.12,.16,.70),.07,'AR_Metal')
    b.box((-2.78,.0,1.45),(.05,1.15,1.05),'AR_Green',.03); b.box((-2.80,.0,1.75),(.05,.5,.24),'AR_Glass',.01); b.box((-2.86,0,.72),(.20,2.0,.16),'AR_Black',.02)
    b.box((-.3,0,.60),(4.6,1.3,.24),'AR_Black',.03)
    for x in(1.78,-1.62): b.cyl((x,-.9,.56),(x,.9,.56),.07,'AR_Black'); b.ball((x,0,.56),(.34,.34,.34),'AR_Black',14)
    # the hatch with a shield and a machine gun
    b.cyl((-.55,0,2.30),(-.55,0,2.40),.52,'AR_Green',n=32,bevel=.01); b.cyl((-.55,0,2.38),(-.55,0,2.43),.44,'AR_Black',n=32)
    for s in(-1,1): b.box((-.02,s*.30,2.68),(.035,.44,.56),'AR_Camo',.01,RZ(-s*16)); b.box((-.52,s*.52,2.62),(.80,.035,.42),'AR_Camo',.01)
    b.box((.05,0,2.66),(.60,.12,.14),'AR_Black',.01); b.cyl((.3,0,2.68),(1.12,0,2.68),.020,'AR_Black'); b.cyl((1.05,0,2.68),(1.18,0,2.68),.030,'AR_Black'); b.cyl((.3,0,2.68),(.62,0,2.68),.036,'AR_Metal'); b.box((.05,.16,2.62),(.26,.16,.20),'AR_Green',.01); b.box((-.33,0,2.62),(.20,.05,.05),'AR_Black',.01); b.cyl((-.05,0,2.40),(0,0,2.62),.045,'AR_Black')
    b.box((-1.85,0,2.34),(1.3,1.5,.05),'AR_Black',.01)
    for i in range(3): b.box((-1.45-.38*i,(-.25,.3,-.1)[i],2.48),(.34,(.7,.5,.9)[i],.24),('AR_Green','AR_Canvas','AR_Green')[i],.03)
    b.tube([(-2.5,.8,2.2),(-2.5,.82,3.0),(-2.55,.85,4.1)],.010,'AR_Black',6); b.tube([(-2.5,-.8,2.2),(-2.5,-.82,3.3)],.008,'AR_Black',6)
    for s in(-1,1): b.text('HIMOYA',(-.45,s*1.148,1.37),.20,'AR_White',(RX(90) if s<0 else RZ(180)@RX(90)),.002)
    b.text('07',(2.40,0,1.565),.30,'AR_White',RZ(90)@RY(0)@RX(11),.002)
    if wheels:
        for x in(1.78,-1.62):
            for s in(-1,1): wheel(b,(x,s*1.04,.56),s)
    return b.end()
def wheel(b,c,s):
    P=[(.00,.30),(.14,.30),(.17,.34),(.175,.48),(.155,.535),(.12,.555),(-.12,.555),(-.155,.535),(-.175,.48),(-.17,.34),(-.14,.30)]
    n=48; bm=bmesh.new(); L=[[bm.verts.new((c[0]+math.cos(a)*r,c[1]+s*y,c[2]+math.sin(a)*r)) for y,r in P] for a in [i/n*math.tau for i in range(n)]]
    for i in range(n):
        for k in range(len(P)): bm.faces.new((L[i][k],L[i][(k+1)%len(P)],L[(i+1)%n][(k+1)%len(P)],L[(i+1)%n][k]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:]); b.add(bm,'AR_Rubber')
    for i in range(28):
        for d in(-1,1):
            a=i/28*math.tau+d*.05; b.box((c[0]+math.cos(a)*.562,c[1]+d*.072,c[2]+math.sin(a)*.562),(.030,.135,.065),'AR_Rubber',.006,M.Rotation(-a,4,'Y')@RX(d*24),seg=1)
    o=c[1]+s*.10; b.cyl((c[0],c[1]-s*.10,c[2]),(c[0],o,c[2]),.302,'AR_Green',n=32,bevel=.01); b.cyl((c[0],o,c[2]),(c[0],o+s*.05,c[2]),.13,'AR_Green',n=24,bevel=.01); b.cyl((c[0],o-s*.005,c[2]),(c[0],o+s*.012,c[2]),.235,'AR_Black',n=32)
    for i in range(10): a=i/10*math.tau; b.cyl((c[0]+math.cos(a)*.185,o,c[2]+math.sin(a)*.185),(c[0]+math.cos(a)*.185,o+s*.028,c[2]+math.sin(a)*.185),.016,'AR_Metal',n=8)
wagon('Wagon',False); wagon('WagonFull',True)
b=B('Wheel'); wheel(b,(0,0,0),-1); b.end()      # the outer side looks to UE +Y

# ------------------------------------------------ helicopter
b=B('Heli'); S=[(4.45,.05,.05,-.35),(4.30,.45,.42,-.33),(3.95,.78,.72,-.25),(3.4,1.00,.96,-.10),(2.6,1.16,1.14,.05),(1.5,1.22,1.24,.10),(-1.6,1.22,1.24,.10),(-2.6,1.10,1.10,.24),(-3.5,.72,.72,.58),(-4.4,.44,.46,.82),(-7.2,.30,.32,1.00),(-9.3,.20,.24,1.12)]
b.loft([[(x,math.copysign(abs(math.cos(a))**.8,math.cos(a))*w,z+math.copysign(abs(math.sin(a))**.8,math.sin(a))*h) for a in [i/32*math.tau for i in range(32)]] for x,w,h,z in S],'AR_Camo',smooth=.9)
S2=[(2.3,.15,.15,1.35),(1.9,.62,.42,1.45),(.6,.78,.56,1.55),(-.9,.74,.54,1.52),(-2.2,.45,.36,1.40),(-3.1,.10,.10,1.25)]
b.loft([[(x,math.cos(a)*w,z+math.sin(a)*h) for a in [i/24*math.tau for i in range(24)]] for x,w,h,z in S2],'AR_Green',smooth=.9)
for s in(-1,1):
    b.cyl((2.2,s*.36,1.56),(2.48,s*.36,1.56),.23,'AR_Black',n=24); b.cyl((-1.3,s*.62,1.62),(-1.7,s*.95,1.72),.17,'AR_Black',n=18)
    b.loft([[(3.55+.42*math.cos(a)+d*.0,s*(1.00+d),.22+.36*math.sin(a)) for a in [i/20*math.tau for i in range(20)]] for d in(-.06,.025)],'AR_Glass')
    for i in range(5): b.cyl((1.9-.85*i,s*1.16,.42),(1.9-.85*i,s*1.245,.42),.20,'AR_Glass',n=20); b.cyl((1.9-.85*i,s*1.14,.42),(1.9-.85*i,s*1.235,.42),.235,'AR_Green',n=20)
    b.tube([(.3,s*1.1,-.5),(.2,s*1.9,-.75),(.15,s*2.0,-1.25)],.07,'AR_Green'); b.cyl((.15,s*1.90,-1.45),(.15,s*2.16,-1.45),.36,'AR_Rubber',n=24,bevel=.04); b.cyl((.15,s*1.88,-1.45),(.15,s*2.18,-1.45),.17,'AR_Metal',n=16)
    b.cyl((-1.7,s*1.34,-.55),(1.3,s*1.34,-.55),.27,'AR_Green',n=24,bevel=.06); b.box((-.9,s*1.9,-.1),(.5,1.3,.08),'AR_Green',.02); b.cyl((-1.5,s*2.2,-.38),(-.1,s*2.2,-.38),.19,'AR_Black',n=20,bevel=.02)
    for i in range(6): a=i/6*math.tau; b.cyl((-.12,s*2.2+math.cos(a)*.11,-.38+math.sin(a)*.11),(-.07,s*2.2+math.cos(a)*.11,-.38+math.sin(a)*.11),.038,'AR_Metal',n=10)
    b.box((-8.7,s*.75,1.05),(.55,1.3,.07),'AR_Camo',.02); b.text('HIMOYA',(-5.9,s*.405,.98),.34,'AR_White',(RX(90)@RY(-1) if s<0 else RZ(180)@RX(90)),.003)
    b.box((4.02,s*.36,.17),(.70,.62,.06),'AR_Glass',.02,RZ(-s*18)@RY(38)); b.box((4.25,s*.40,-.42),(.35,.45,.05),'AR_Glass',.02,RZ(-s*24)@RY(70))
b.box((3.72,0,.38),(1.02,.05,.06),'AR_Green',.01,RY(38)); b.cyl((3.3,0,-1.0),(3.45,0,-1.55),.06,'AR_Green')
for s in(-1,1): b.cyl((3.45,s*.07,-1.60),(3.45,s*.22,-1.60),.25,'AR_Rubber',n=20,bevel=.03)
b.loft([[(x,y,z) for x,y,z in((-9.2+.0,-.06,1.1),(-9.2,.06,1.1),(-9.55-.3*k,.05,1.1+1.65*k),(-9.55-.3*k,-.05,1.1+1.65*k))] for k in(0,)]+[],'AR_Camo') if 0 else b.box((-9.55,0,1.95),(.75,.12,1.9),'AR_Camo',.03,RY(-16))
b.cyl((0,0,2.0),(0,0,2.55),.16,'AR_Metal'); b.cyl((-9.85,-.25,2.62),(-9.85,.0,2.62),.14,'AR_Metal'); b.ball((2.8,0,-1.05),(.35,.35,.30),'AR_Black',16); b.ball((2.8,0,-1.14),(.22,.22,.22),'AR_Lamp',14)
b.box((2.5,.60,-.95),(1.4,.18,.20),'AR_Black',.03); b.cyl((3.1,.60,-.95),(4.0,.60,-.95),.035,'AR_Black'); b.end()
b=B('Rotor'); b.cyl((0,0,-.16),(0,0,.14),.26,'AR_Metal',n=24,bevel=.03)
for i in range(5):
    R_=RZ(72*i); o=b.box((4.15,0,0),(7.2,.46,.045),'AR_Black',.015); o.data.transform(RX(0)); o.data.transform(R_); p=b.box((.42,0,0),(.60,.16,.11),'AR_Metal',.02); p.data.transform(R_); q=b.box((7.45,0,.002),(.5,.465,.05),'AR_Yellow',.01); q.data.transform(R_)
b.end()
b=B('TailRotor'); b.cyl((0,-.10,0),(0,.12,0),.12,'AR_Metal',n=16)
for i in range(3): R_=RY(120*i); o=b.box((.85,0.06,0),(1.35,.035,.24),'AR_Black',.01); o.data.transform(R_); q=b.box((1.42,.06,0),(.22,.04,.245),'AR_Red',.01); q.data.transform(R_)
b.end()

# ------------------------------------------------ the post of the army
def bag(b,c,y,w=.52,d=.30,h=.15):
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1); bmesh.ops.subdivide_edges(bm,edges=bm.edges[:],cuts=2,use_grid_fill=True)
    for v in bm.verts:
        u=(1-(abs(v.co.x)*2)**4*.30); v.co=V((v.co.x*w*(1-.10*(abs(v.co.z)*2)**2),v.co.y*d*u,v.co.z*h*u*(1-.25*(abs(v.co.y)*2)**3)))+V((R.uniform(-.008,.008),R.uniform(-.008,.008),R.uniform(-.006,.006)))
    b.add(bm,'AR_Sand',sub=1,smooth=1.3,t=M.Translation(c)@RZ(y+R.uniform(-4,4))@RX(R.uniform(-3,3)))
b=B('Sandbags')
for k in range(7):
    for i in range(5 if k%2==0 else 4):
        x=-1.0+.5*i+(0 if k%2==0 else .25)+R.uniform(-.02,.02); b_=.08+.135*k
        if k<6: bag(b,(x,-.15,b_),0); bag(b,(x,.15,b_),0)
        else: bag(b,(x,0,b_),0)
b.end()
b=B('SandCorner')
for k in range(6):
    for i in range(9):
        a=math.radians(-100+25*i+(12 if k%2 else 0)); r=1.5-.02*k; bag(b,(math.cos(a)*r,math.sin(a)*r,.08+.135*k),math.degrees(a)+90)
b.end()
b=B('Tent'); W,D,HH,E=2.6,3.6,2.9,1.75      # open to -Y... a roof and walls of canvas
def wave(x,y): return .03*math.sin(x*3.1+y*2.3)+.02*math.sin(y*5.7)
for s in(-1,1):
    b.loft([[(s*(W*t+.18*t*t),y,HH-(HH-E)*t-.10*math.sin(t*math.pi)*abs(math.sin((y+D)/(2*D)*math.pi*3))*1+wave(t*2,y)*.5) for t in [i/12 for i in range(13)]] for y in [-D+2*D*k/24 for k in range(25)]],'AR_Canvas',closed=False,cap=False,solid=.008,smooth=1.3)
    b.loft([[(s*(W+.06+.05*(1-t)+wave(y,t*3)),y,E*t) for t in [i/8 for i in range(9)]] for y in [-D+2*D*k/24 for k in range(25)]],'AR_Canvas',closed=False,cap=False,solid=.008,smooth=1.3)
    for y in(-D,-D/3,D/3,D): b.cyl((s*W,y,0),(s*W,y,E+.05),.03,'AR_Metal'); b.cyl((0,y,HH-.03),(s*W,y,E),.025,'AR_Metal'); b.tube([(s*(W+.1),y,E),(s*(W+1.1),y,.02)],.007,'AR_Tan',5)
    b.loft([[(s*(W*(1-.0)-u*.75),-D+.02+.05*math.sin(u*9),z) for u in [i/8 for i in range(9)]] for z in(0,.9,E,E+.35)],'AR_Canvas',closed=False,cap=False,solid=.008)
rr=[[(x,D,0),(x,D,(HH-(HH-E)*abs(x)/W)*.5),(x,D,HH-(HH-E)*abs(x)/W)] for x in [-W+2*W*i/10 for i in range(11)]]; b.loft(rr,'AR_Canvas',closed=False,cap=False,solid=.008)
b.cyl((0,-D,HH-.02),(0,D,HH-.02),.03,'AR_Metal')
for s in(-1,1):
    for d in((.55,.18),(.18,.55)): b.box((s*1.35,.0,2.345),(d[0],d[1],.01),'AR_Red',.001,RY(s*23.9))
b.end()
b=B('LightTower')
b.box((0,0,.52),(1.5,.85,.72),'AR_Yellow',.04); b.box((0,-.435,.55),(.9,.02,.42),'AR_Black',.01); b.box((.62,0,.95),(.10,.4,.16),'AR_Black',.01)
for s in(-1,1): b.cyl((s*.45,-.55,.24),(s*.45,-.40,.24),.24,'AR_Rubber',n=24,bevel=.02); b.cyl((s*.45,.40,.24),(s*.45,.55,.24),.24,'AR_Rubber',n=24,bevel=.02); b.box((s*1.0,0,.10),(.6,.07,.07),'AR_Black',.01); b.cyl((s*1.28,0,0),(s*1.28,0,.5),.03,'AR_Metal')
b.cyl((0,0,.85),(0,0,2.9),.07,'AR_Metal'); b.cyl((0,0,2.8),(0,0,4.9),.05,'AR_Metal'); b.cyl((0,0,4.8),(0,0,6.3),.035,'AR_Metal'); b.box((0,0,6.25),(.06,1.5,.06),'AR_Metal',.01)
for y in(-.62,-.22,.22,.62):
    for z in(6.05,6.50): b.box((.08,y,z),(.16,.34,.28),'AR_Black',.03,RY(22)); b.box((.163,y,z-.033),(.02,.29,.23),'AR_Lamp',.005,RY(22))
b.end()
b=B('Generator'); b.box((0,0,.62),(1.5,.78,.86),'AR_Green',.04); b.box((0,0,.12),(1.6,.84,.10),'AR_Black',.02)
for i in range(8): b.box((-.35+.0,-.40,.42+.06*i),(.55,.03,.025),'AR_Black',.005)
b.box((.42,-.40,.72),(.46,.03,.42),'AR_Black',.01)
for i in range(3): b.cyl((.28+.14*i,-.41,.84),(.28+.14*i,-.43,.84),.045,'AR_White',n=18)
for i,c in enumerate(('AR_Red','AR_Yellow','AR_Lamp')): b.cyl((.28+.14*i,-.41,.70),(.28+.14*i,-.445,.70),.022,c,n=14)
b.tube([(.6,-.41,.60),(.6,-.50,.60),(.6,-.50,.50)],.014,'AR_Red'); b.cyl((-.5,.1,1.05),(-.5,.1,1.35),.045,'AR_Black'); b.tube([(-.5,.1,1.33),(-.5,.1,1.42),(-.62,.1,1.48)],.045,'AR_Black'); b.cyl((.3,.1,1.04),(.3,.1,1.09),.06,'AR_Red'); b.tube([(-.6,-.2,1.05),(-.6,-.2,1.14),(.55,-.2,1.14),(.55,-.2,1.05)],.016,'AR_Black'); b.end()
def crate(name,d,lab):
    b=B(name); b.box((0,0,d[2]/2),d,'AR_Green',.008)
    for z in(.06,d[2]-.06): b.box((0,0,z),(d[0]+.03,d[1]+.03,.045),'AR_Canvas',.006)
    for s in(-1,1): b.box((s*(d[0]/2+.012),0,d[2]/2),(.02,.18,.04),'AR_Tan',.006); b.box((s*d[0]*.28,-d[1]/2-.012,d[2]*.72),(.05,.022,.09),'AR_Metal',.004)
    b.text(lab,(0,-d[1]/2-.004,d[2]*.42),d[2]*.20,'AR_White',RX(90),.001); return b.end()
crate('Ammo',(.72,.38,.34),'5.45 x 39'); crate('Crate',(1.25,.85,.85),'HIMOYA')
b=B('Supply'); b.box((0,0,.62),(1.5,1.2,1.0),'AR_Green',.02); b.box((0,0,.06),(1.55,1.25,.12),'AR_Sand',.01)
for s in(-1,1): b.box((s*.45,0,.62),(.07,1.23,1.03),'AR_Tan',.006); 
b.box((0,0,.62),(1.53,.07,1.03),'AR_Tan',.006); b.text('HIMOYA',(0,-.605,.75),.24,'AR_White',RX(90),.002)
n=26; rr=[]
for k in range(8): rr.append([(1.0+math.cos(a)*(.25+.28*k)*1.25+.5,.9+math.sin(a)*(.25+.28*k),.04+max(0,.34-.045*k)*(1+.6*math.sin(a*5+k))) for a in [i/n*math.tau for i in range(n)]])
b.loft(rr,'AR_White',cap=False,solid=.006,smooth=1.3)
for s in((-.5,-.4),(.5,-.4),(.5,.4),(-.5,.4)): b.tube([(s[0],s[1],1.13),(s[0]*.6+.5,s[1]*.6+.4,1.0),(1.3+s[0]*.5,1.0+s[1]*.5,.32)],.008,'AR_Tan',5)
b.end()
def cabinet(name,lever):
    b=B(name); b.box((0,0,1.02),(.80,.32,1.50),'AR_Metal',.015); b.box((0,0,.13),(.70,.26,.26),'AR_Black',.01); b.box((0,-.165,1.02),(.74,.015,1.42),'AR_Black',.006)
    if lever:
        for i in range(2): b.box((-.17+.34*i,-.18,1.35),(.22,.03,.26),'AR_White',.008); 
        for i in range(6): b.cyl((-.27+.108*i,-.172,1.10),(-.27+.108*i,-.20,1.10),.020,('AR_Red','AR_Lamp','AR_Yellow')[i%3],n=14)
        b.box((0,-.185,.80),(.20,.04,.30),'AR_Yellow',.01); b.box((0,-.24,.90),(.035,.12,.05),'AR_Black',.006); b.cyl((-.07,-.30,.90),(.07,-.30,.90),.022,'AR_Red')
    else:
        for i in range(4):
            for k in range(3): b.box((-.24+.16*i,-.185,1.42-.26*k),(.09,.05,.18),'AR_White',.006); b.box((-.24+.16*i,-.212,1.42-.26*k),(.03,.012,.06),'AR_Red' if (i+k)%4==0 else 'AR_Black',.003)
        for i in range(5): b.tube([(-.3+.15*i,-.18,.72),(-.28+.13*i,-.21,.60),(-.2+.1*i,-.18,.42)],.010,('AR_Red','AR_Black','AR_Yellow')[i%3],6)
        o=b.box((.66,-.29,1.02),(.55,.02,1.46),'AR_Metal',.006,RZ(-40))
    b.text('!',(0,-.18,1.62) if lever else (.68,-.325,1.3),.16,'AR_Yellow',RX(90) if lever else RZ(-40)@RX(90),.002); return b.end()
cabinet('Panel',True); cabinet('Fuses',False)
b=B('Fuse'); b.cyl((-.06,0,.05),(.06,0,.05),.045,'AR_White',n=20,bevel=.006)
for s in(-1,1): b.cyl((s*.06,0,.05),(s*.095,0,.05),.048,'AR_Metal',n=20,bevel=.004); b.box((s*.12,0,.05),(.06,.012,.05),'AR_Metal',.003)
b.end()
b=B('Canister'); b.box((0,0,.20),(.34,.16,.38),'AR_Green',.03,seg=3)
for s in(-1,1): b.box((0,s*.081,.20),(.20,.008,.22),'AR_Green',.02,RY(45))
for y in(-.045,0,.045): b.tube([(-.10,y,.38),(-.09,y,.43),(.07,y,.43),(.08,y,.38)],.009,'AR_Green',8)
b.cyl((.13,0,.37),(.155,0,.43),.03,'AR_Black'); b.end()
b=B('MedBag'); b.box((0,0,.19),(.52,.28,.34),'AR_White',.06,seg=4); b.tube([(-.12,0,.35),(-.10,0,.43),(.10,0,.43),(.12,0,.35)],.014,'AR_Tan')
for s in(-1,1):
    for d in((.20,.065),(.065,.20)): b.box((0,s*.142,.19),(d[0],.008,d[1]),'AR_Red',.001)
b.end()
b=B('Charge'); 
for i in range(3): b.box((-.07+.07*i,0,.10),(.062,.13,.20),'AR_Sand',.008)
b.box((0,-.072,.10),(.215,.02,.05),'AR_Black',.003); b.box((0,-.085,.13),(.11,.035,.07),'AR_Green',.006); b.box((0,-.104,.135),(.075,.004,.03),'AR_Lamp',.001)
for i in range(3): b.tube([(-.07+.07*i,0,.20),(-.05+.05*i,-.05,.235),(-.02+.02*i,-.085,.165)],.004,('AR_Red','AR_Yellow','AR_Black')[i],6)
b.end()
b=B('Radio'); b.box((0,0,.16),(.42,.26,.30),'AR_Green',.02); b.box((0,-.132,.16),(.36,.012,.24),'AR_Black',.006)
for x,z,r in((-.11,.21,.030),(.0,.21,.022),(.11,.21,.030),(-.11,.11,.018),(-.05,.11,.018)): b.cyl((x,-.136,z),(x,-.165,z),r,'AR_Metal',n=18)
b.box((.08,-.140,.11),(.14,.008,.05),'AR_Lamp',.002); b.tube([(.17,.08,.31),(.17,.08,1.3)],.006,'AR_Black',6); b.tube([(-.19,-.1,.2),(-.30,-.12,.10),(-.32,-.10,.03)],.007,'AR_Black',6); b.box((-.33,-.10,.03),(.07,.20,.05),'AR_Black',.02); b.end()
b=B('Table'); b.box((0,0,.74),(1.6,.8,.04),'AR_Canvas',.008)
for x in(-.7,.7):
    for y in(-.32,.32): b.cyl((x,y,0),(x*.94,y,.73),.018,'AR_Metal')
b.box((.1,0,.765),(.8,.55,.006),'AR_White',.001); b.tube([(-.2,-.1,.77),(.1,.05,.77),(.4,.2,.77)],.004,'AR_Red',5); b.end()
b=B('Siren'); b.cyl((0,0,0),(0,0,3.2),.05,'AR_Metal'); b.box((0,0,.03),(.5,.5,.06),'AR_Metal',.01); b.box((0,-.10,1.25),(.34,.16,.42),'AR_Green',.015); b.cyl((0,-.18,1.30),(0,-.215,1.30),.035,'AR_Red')
for s in((1,0),(-1,0),(0,1),(0,-1)):
    c=V((s[0],s[1],0)); b.cyl(c*.10+V((0,0,3.15)),c*.25+V((0,0,3.15)),.07,'AR_Metal'); b.cyl(c*.25+V((0,0,3.15)),c*.62+V((0,0,3.15)),.07,'AR_White',r2=.24,n=24,cap=False); 
b.end()
b=B('Lever'); b.box((0,0,.06),(.9,.34,.10),'AR_Black',.01); b.cyl((0,-.10,.20),(0,.10,.20),.16,'AR_Metal',n=24,bevel=.01); b.cyl((0,0,.20),(.34,0,1.15),.020,'AR_Metal'); b.cyl((.335,0,1.10),(.40,0,1.30),.026,'AR_Red'); b.cyl((-.28,0,.10),(-.28,0,1.5),.022,'AR_Metal'); b.box((-.28,0,1.55),(.30,.02,.18),'AR_White',.006); b.tube([(.1,0,.10),(.8,.5,.10),(1.6,.7,.10)],.025,'AR_Metal'); b.end()
b=B('Barricade')
for i in range(3):
    x=-1.5+1.5*i
    for r in(RX(45)@RZ(12),RX(-45)@RZ(-14),RY(50)): b.box((x,R.uniform(-.1,.1),.62),(.12,.12,1.9) if 1 else 0,'AR_Metal',.012,RZ(i*40)@r)
for i in range(5): b.box((R.uniform(-.5,.5),R.uniform(-.25,.25),.35+.20*i),(R.uniform(3.2,4.4),.20,.045),'AR_Sand',.006,RZ(R.uniform(-9,9))@RY(R.uniform(-7,7)))
for i in range(3): b.cyl((-1.7+1.6*i,-.55,.0),(-1.7+1.6*i,-.55,.88),.29,'AR_Red' if i%2 else 'AR_Green',n=24,bevel=.02)
b.tube([( -2.1+4.2*i/60,-.15+.22*math.cos(i*1.05),1.20+.22*math.sin(i*1.05)) for i in range(61)],.006,'AR_Metal',5); b.end()
b=B('Post'); b.cyl((-2.6,0,0),(-2.6,0,1.1),.09,'AR_Yellow',bevel=.01); b.box((-2.9,0,.95),(.5,.24,.3),'AR_Black',.02)     # the bar of the checkpoint
for i in range(7): b.cyl((-2.6+.75*i,0,1.02),(-1.85+.75*i,0,1.02),.045,'AR_Red' if i%2 else 'AR_White',n=16)
b.cyl((2.65,0,0),(2.65,0,.96),.06,'AR_Yellow'); b.box((.0,-.06,1.02),(.7,.02,.26),'AR_White',.006); b.text('STOP',(0,-.073,1.02),.17,'AR_Red',RX(90),.001); b.end()

# ------------------------------------------------ the phone: the glass looks to -Y... the hand sees it from -X
b=B('Phone')     # z up, x is the width, the screen on -Y side is turned by the code of the hand: front is -X
def ph(w,h,d,m,x,bev):
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1)
    for v in bm.verts: v.co=V((v.co.x*d,v.co.y*w,v.co.z*h))
    e=[q for q in bm.edges if abs(q.verts[0].co.x-q.verts[1].co.x)>d*.5]; bmesh.ops.bevel(bm,geom=e,offset=bev,segments=6,affect='EDGES',profile=.5)
    return bm,M.Translation((x,0,0))
bm,t=ph(.0765,.160,.0085,'',0,.011); b.add(bm,'AR_Black',.0012,2,t=t,smooth=.5)
bm=bmesh.new(); w,h=.0712,.1504; n=6; r=.0075; P=[]
for cx_,cz_,a0 in((w/2-r,h/2-r,0),(-w/2+r,h/2-r,90),(-w/2+r,-h/2+r,180),(w/2-r,-h/2+r,270)):
    for i in range(n+1): a=math.radians(a0+90*i/n); P.append((cx_+math.cos(a)*r,cz_+math.sin(a)*r))
f=bm.faces.new([bm.verts.new((-.00432,p[0],p[1])) for p in P]); bm.normal_update()
if f.normal.x>0: f.normal_flip()
l=bm.loops.layers.uv.new('UVMap')
for q in f.loops: q[l].uv=(.5-q.vert.co.y/w,.5+q.vert.co.z/h)      # Blender +y is the left side for the one who looks along +x
bmesh.ops.triangulate(bm,faces=[f]); b.add(bm,'AR_Screen',uv='keep')
b.box((.0052,.018,.058),(.0025,.032,.036),'AR_Black',.004)
for z in(.067,.050): b.cyl((.006,.024,z),(.0076,.024,z),.0062,'AR_Glass',n=18)
b.cyl((.006,.010,.058),(.0070,.010,.058),.004,'AR_Lamp',n=12); b.box((0,-.0388,.03),(.0035,.0012,.02),'AR_Metal',.0004); b.end()

obs=[o for o in bpy.data.objects if o.type=='MESH']
for o in obs: print('AR',o.name,len(o.data.vertices),[round(x,2) for x in o.dimensions],len(o.data.materials))
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=obs[0]
for o in obs:
    bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4]); bm.to_mesh(o.data); bm.free()
bpy.ops.export_scene.fbx(filepath=A[0],use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_tspace=False)
if len(A)>1:
    # the man with everything on, and all things in rows
    for n in('crewneck','jeans_belt','body','oxfords'):
        bpy.ops.import_scene.fbx(filepath=r'D:\Birkun\Assets\Export\body17\m_tal_nrw_%s.fbx'%n)
    sc=bpy.context.scene; worn={'SM_AR_Helmet','SM_AR_Vest','SM_AR_Pack','SM_AR_Belt'}; x=2.0; y=0
    for o in obs:
        if o.name in worn: continue
        d=max(o.dimensions.x,.3); big=max(o.dimensions)
        if 'Shield' in o.name: o.location=(-.9,-.3,.6); o.rotation_euler=(0,0,-1.3); continue
        if 'Phone' in o.name: o.scale=(6,6,6); o.location=(-1.9,-.5,.6); o.rotation_euler=(0,0,1.57); continue
        if o.name in('SM_AR_HelmetVisor','SM_AR_HelmetMed','SM_AR_Cap','SM_AR_VestMed','SM_AR_PackMed'): x+=.35; o.location.x=x; x+=.35; continue
        if x>26: x=0; y+=12
        o.location.x+=x+d/2+.4; o.location.y+=y+2.0; x+=d+.8
    sc.render.engine='BLENDER_WORKBENCH'; sh=sc.display.shading; sh.light='STUDIO'; sh.color_type='MATERIAL'; sh.show_cavity=True; sh.show_shadows=True; sc.render.resolution_x=1600; sc.render.resolution_y=900; sc.render.image_settings.file_format='PNG'
    cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam
    def shot(i,eye,to,lens=50): cam.location=eye; cam.data.lens=lens; cam.data.clip_end=500; cam.rotation_euler=(V(to)-V(eye)).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=A[1]+'%d.png'%i; bpy.ops.render.render(write_still=True)
    shot(1,(-1.6,-3.2,1.7),(-.25,0,1.0),40); shot(2,(1.9,2.6,1.9),(.2,0,1.1),40); shot(3,(.35,-1.3,1.75),(0,0,1.45),45); shot(4,(12,-16,7),(13,4,0),32); shot(5,(14,-6,8),(12,16,0),26); shot(6,(3.6,-2.2,1.9),(3.4,0,1.5),30)
print('ARMY OK')
