# Generic saloon car (own design) and street lamp. Car: +Y forward? no: length along X, front = +X. metres.
import bpy,bmesh,math
from mathutils import Vector
def mat(n): return bpy.data.materials.get(n) or bpy.data.materials.new(n)
def lerp(a,b,t): return a+(b-a)*t
def interp(T,x):
    for (x0,v0),(x1,v1) in zip(T,T[1:]):
        if x0<=x<=x1:
            t=(x-x0)/(x1-x0); return lerp(v0,v1,t*t*(3-2*t) if False else t)
    return T[0][1] if x<T[0][0] else T[-1][1]
def car():
    bpy.ops.object.select_all(action='DESELECT')
    # profiles along x (rear -2.25 .. front 2.25)
    top=[(-2.25,.86),(-2.18,.98),(-1.75,1.05),(-1.55,1.07),(-.75,1.40),(-.3,1.45),(.15,1.43),(.95,1.04),(1.2,.99),(1.9,.86),(2.15,.74),(2.25,.60)]
    belt=[(-2.25,.80),(-2.1,.93),(-1.55,.96),(0,.93),(1.0,.92),(1.9,.80),(2.15,.68),(2.25,.55)]
    bot=[(-2.25,.42),(-2.1,.26),(-1.6,.20),(1.7,.19),(2.1,.22),(2.25,.36)]
    hw=[(-2.25,.62),(-2.15,.76),(-1.7,.865),(-.5,.895),(.8,.89),(1.6,.86),(2.05,.74),(2.2,.60),(2.25,.52)]
    rw=[(-2.25,.58),(-1.6,.70),(-1.45,.66),(-.75,.565),(-.3,.56),(.15,.575),(.95,.70),(1.2,.76),(1.9,.70),(2.25,.48)]
    X=[-2.25,-2.18,-2.02,-1.85,-1.74,-1.58,-1.44,-1.12,-.82,-.70,-.42,-.12,-.04,.12,.28,.62,.94,1.04,1.22,1.5,1.72,1.95,2.12,2.21,2.25]
    bm=bmesh.new(); rows=[]
    for x in X:
        t,b,z0,w,r=interp(top,x),interp(belt,x),interp(bot,x),interp(hw,x),interp(rw,x); m=(z0+b)/2
        P=[(0,z0),(w*.80,z0),(w*.965,z0+.05),(w,lerp(z0,b,.38)),(w*.995,lerp(z0,b,.62)),(w*.975,b-.05),(w*.945,b),(lerp(w*.93,r,.5),lerp(b,t,.5)),(r,t-.035 if t-b>.12 else lerp(b,t,.75)),(r*.80,t),(0,t+.012)]
        rows.append([bm.verts.new((x,-y,z)) for y,z in P])
    for i in range(len(X)-1):
        for j in range(len(rows[0])-1):
            f=bm.faces.new((rows[i][j],rows[i+1][j],rows[i+1][j+1],rows[i][j+1])); xm=(X[i]+X[i+1])/2; f.material_index=0
            if j in(6,7) and -1.44<xm<.94 and not(-.12<xm<-.04) and not (-.82<xm<-.70 and False): f.material_index=1
            if j in(8,9) and (-1.44<xm<-.80 or .28<xm<.94): f.material_index=1
            if j in(0,): f.material_index=2
            if j==1: f.material_index=2
    for r,s in((rows[0],1),(rows[-1],-1)): f=bm.faces.new(r if s>0 else r[::-1]); f.material_index=0
    me=bpy.data.meshes.new('body'); bm.to_mesh(me); bm.free()
    o=bpy.data.objects.new('SM_Car',me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True)
    for n in('MC_Paint','MC_Glass','MC_Black','MC_Chrome','MC_Light','MC_Tail','MC_Tyre','MC_Plate'): me.materials.append(mat(n))
    m=o.modifiers.new('m','MIRROR'); m.use_axis=(False,True,False); m.use_clip=True; m.merge_threshold=.001
    s=o.modifiers.new('s','SUBSURF'); s.levels=2; s.render_levels=2
    WX=(-1.36,1.40); parts=[]
    for wx in WX:
        bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=.375,depth=2.4,location=(wx,0,.315),rotation=(math.pi/2,0,0)); c=bpy.context.view_layer.objects.active; c.name='cut'; c.data.materials.append(mat('MC_Black')); parts.append(c)
        b=o.modifiers.new('b','BOOLEAN'); b.object=c; b.operation='DIFFERENCE'; b.solver='EXACT'; b.material_mode='TRANSFER'
    dg=bpy.context.evaluated_depsgraph_get(); me2=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); o.modifiers.clear(); o.data=me2
    for c in parts: bpy.data.objects.remove(c)
    for p in me2.polygons: p.use_smooth=True
    names=[m.name for m in me2.materials]
    def add(ob,mt,bev=0,sm=True):
        ob.data.materials.clear(); ob.data.materials.append(mat(mt))
        if bev: b=ob.modifiers.new('b','BEVEL'); b.width=bev; b.segments=2; b.limit_method='ANGLE'
        if sm:
            for p in ob.data.polygons: p.use_smooth=True
        ex.append(ob); return ob
    ex=[]
    def box(x,y,z,sx,sy,sz,mt,bev=.008,rot=(0,0,0)):
        bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z),rotation=rot); q=bpy.context.view_layer.objects.active; q.scale=(sx,sy,sz); bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); return add(q,mt,bev)
    for wx in WX:      # wheels
        for sg in(-1,1):
            y=sg*.76
            bpy.ops.mesh.primitive_torus_add(major_radius=.245,minor_radius=.075,major_segments=48,minor_segments=14,location=(wx,y,.315),rotation=(math.pi/2,0,0)); t=bpy.context.view_layer.objects.active; t.scale=(1,1,1.25); add(t,'MC_Tyre')
            for v in t.data.vertices:
                r=math.hypot(v.co.x,v.co.y); 
                if r>.302: k=.302/r; v.co.x*=k; v.co.y*=k
            bpy.ops.mesh.primitive_cylinder_add(vertices=40,radius=.215,depth=.03,location=(wx,y+sg*.005,.315),rotation=(math.pi/2,0,0)); add(bpy.context.view_layer.objects.active,'MC_Black',0,False)
            bpy.ops.mesh.primitive_torus_add(major_radius=.205,minor_radius=.014,major_segments=48,minor_segments=8,location=(wx,y+sg*.075,.315),rotation=(math.pi/2,0,0)); add(bpy.context.view_layer.objects.active,'MC_Chrome')
            for k in range(10):
                a=k*math.pi/5; box(wx+.115*math.cos(a),y+sg*.062,.315+.115*math.sin(a),.185,.022,.030,'MC_Chrome',.006,(0,-a,0))
            bpy.ops.mesh.primitive_cylinder_add(vertices=24,radius=.045,depth=.05,location=(wx,y+sg*.06,.315),rotation=(math.pi/2,0,0)); add(bpy.context.view_layer.objects.active,'MC_Chrome',.006)
    from mathutils.bvhtree import BVHTree
    B=BVHTree.FromPolygons([v.co[:] for v in me2.vertices],[p.vertices[:] for p in me2.polygons])
    def hug(x,z,sg,off=.004):
        h=B.ray_cast(Vector((x,sg*2,z)),Vector((0,-sg,0))); return h[0]+h[1]*off if h[0] else None
    def strip(pts,w,mt,sg,off=.004):      # thin line that follows the body side
        c=bpy.data.curves.new('l','CURVE'); c.dimensions='3D'; c.bevel_depth=w/2; c.bevel_resolution=1; sp=c.splines.new('POLY'); Q=[]
        for (x0,z0),(x1,z1) in zip(pts,pts[1:]):
            for k in range(9): 
                h=hug(lerp(x0,x1,k/8),lerp(z0,z1,k/8),sg,off)
                if h: Q.append(h)
        if len(Q)<2: return
        sp.points.add(len(Q)-1)
        for p,q in zip(sp.points,Q): p.co=(*q,1)
        q=bpy.data.objects.new('l',c); bpy.context.scene.collection.objects.link(q); d=bpy.data.meshes.new_from_object(q.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(q); q=bpy.data.objects.new('l',d); bpy.context.scene.collection.objects.link(q); add(q,mt)
    for sg in(-1,1):
        strip([(.92,.93),(.86,.62),(.86,.27)],.007,'MC_Black',sg,.0); strip([(-.08,.95),(-.10,.27)],.007,'MC_Black',sg,.0); strip([(-1.02,.95),(-1.0,.72),(-.86,.45),(-.84,.27)],.007,'MC_Black',sg,.0); strip([(.86,.27),(-.84,.27)],.006,'MC_Black',sg,.0)
        strip([(1.0,.935),(-1.5,.965)],.014,'MC_Chrome',sg,.004); strip([(1.0,.40),(-.95,.40)],.018,'MC_Black',sg,.004)
        for x in(.08,-.88): h=hug(x,.80,sg); box(h.x,h.y+sg*.012,h.z,.17,.022,.024,'MC_Chrome',.008)
        h=hug(.80,.97,sg); box(.80,sg*.955,1.0,.10,.19,.12,'MC_Paint',.03); box(.748,sg*.955,1.0,.012,.165,.095,'MC_Chrome',.004); box(.80,sg*.86,.965,.05,.08,.03,'MC_Black',.008)
        box(2.055,sg*.545,.655,.30,.30,.10,'MC_Light',.035,(0,.30,sg*-.60)); box(2.10,sg*.50,.592,.26,.34,.02,'MC_Black',.006,(0,.22,sg*-.55))
        box(-2.15,sg*.58,.80,.16,.26,.13,'MC_Tail',.03,(0,0,sg*.35)); box(2.17,sg*.52,.36,.06,.14,.07,'MC_Light',.02,(0,0,sg*-.4))
        box(-2.13,sg*.45,.27,.10,.09,.05,'MC_Chrome',.015)
    box(2.215,0,.50,.05,.92,.20,'MC_Black',.02)
    for i in range(5): box(2.245,0,.43+i*.036,.012,.88,.010,'MC_Chrome',.003)
    box(2.24,0,.30,.02,.50,.105,'MC_Plate',.004); box(-2.262,0,.62,.02,.50,.105,'MC_Plate',.004); box(-2.255,0,.72,.02,.62,.025,'MC_Chrome',.006); box(-2.17,0,.36,.10,1.0,.10,'MC_Black',.03)
    for sg in(-1,1): box(.93,sg*.30,1.055,.02,.50,.012,'MC_Black',.004,(0,.42,sg*.10))
    box(-.62,0,1.425,.15,.03,.05,'MC_Black',.012,(0,.25,0))
    dg=bpy.context.evaluated_depsgraph_get(); bpy.ops.object.select_all(action='DESELECT')
    for q in ex:
        d=bpy.data.meshes.new_from_object(q.evaluated_get(dg)); q.modifiers.clear(); q.data=d; q.select_set(True)
    o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.join(); o=bpy.context.view_layer.objects.active; o.data.name='SM_Car'
    if not o.data.uv_layers: o.data.uv_layers.new(name='UVMap')
    n=o.modifiers.new('w','WEIGHTED_NORMAL'); n.keep_sharp=True
    return o
def lamp():
    import kit
    s=kit.K(); M=kit.METAL
    s.cyl(0,0,0,.06,.20,M,24); s.cyl(0,0,.06,.75,.095,M,24,.085); s.cyl(0,0,.75,.80,.10,M,24); s.cyl(0,0,.80,8.3,.065,M,20,.045)
    for a in range(4): s.cyl(.15*math.cos(a*1.57+.78),.15*math.sin(a*1.57+.78),.06,.10,.018,M,6)
    s.box(-.05,.05,-.105,-.08,.30,.60,kit.DARK); s.box(-.035,1.5,-.035,.035,8.22,8.29,M); s.bar((.03,7.7),(.75,8.24),.035,-.015,.015,M)
    s.box(1.0,1.75,-.14,.14,8.24,8.31,M); s.box(1.04,1.71,-.11,.11,8.228,8.242,kit.FRAME)
    for i in range(8): s.box(1.06+i*.085,1.085+i*.085,-.12,.12,8.31,8.335,M)
    kit.KIT['_']=None; del kit.KIT['_']; o=None
    fn=lambda q:(q.v.extend(s.v),q.f.extend(s.f),q.m.extend(s.m),q.uv.extend(s.uv)); o=kit.build('StreetLamp',fn,.004)
    for i,m in enumerate(o.data.materials):
        if m.name=='MK_Frame': o.data.materials[i]=mat('MC_LampLED')
    return o
