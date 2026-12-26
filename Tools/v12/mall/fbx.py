import bpy,bmesh,pickle,sys,numpy as np,math,random
sys.path.insert(0,r'D:\Birkun\Tools\pylib'); D=r'D:\Birkun\Tools\v12\mall'+'\\'
def clear(): bpy.ops.wm.read_homefile(use_empty=True)
def make(name,d):
    me=bpy.data.meshes.new(name); F=[tuple(int(i) for i in f[f>=0]) for f in d['f']]; me.from_pydata([tuple(map(float,v)) for v in d['v']],[],F)
    for m in d['mats']: me.materials.append(bpy.data.materials.get(str(m)) or bpy.data.materials.new(str(m)))
    me.polygons.foreach_set('material_index',d['m'].astype(np.int32)); u=me.uv_layers.new(name='UV'); co=np.array(d['v'],np.float32)
    lv=np.zeros(len(me.loops),np.int32); me.loops.foreach_get('vertex_index',lv); n=np.zeros(len(me.polygons)*3,np.float32); me.polygons.foreach_get('normal',n); n=n.reshape(-1,3); ls=np.zeros(len(me.polygons),np.int32); me.polygons.foreach_get('loop_total',ls); ln=np.repeat(n,ls,axis=0); p=co[lv]; up=abs(ln[:,2])>.6; h=-ln[:,1]*p[:,0]+ln[:,0]*p[:,1]; uv=np.where(up[:,None],p[:,:2],np.stack([h,p[:,2]],1)); u.data.foreach_set('uv',uv.astype(np.float32).ravel())
    me.update(); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); return o
def out(f):
    for o in bpy.data.objects: o.select_set(o.type=='MESH')
    bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export'+'\\'+f,use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z',bake_space_transform=False,add_leaf_bones=False); print('OUT',f)
def camel():      # a stylised golden camel, 2.3 m high
    me=bpy.data.meshes.new('ML_Camel'); bm=bmesh.new(); V={}
    P=dict(rump=(0,.95,1.45,.30),hip=(0,.70,1.62,.36),h2=(0,.45,1.95,.20),mid=(0,.12,1.62,.36),h1=(0,-.22,2.0,.20),chest=(0,-.62,1.55,.34),n0=(0,-.95,1.42,.20),n1=(0,-1.22,1.45,.14),n2=(0,-1.42,1.75,.115),n3=(0,-1.50,2.10,.11),head=(0,-1.66,2.28,.125),nose=(0,-1.98,2.18,.075),tail=(0,1.22,1.25,.05),tail2=(0,1.27,.95,.035))
    for s,x in((1,.2),(-1,-.2)):
        for nm,y in(('f',-.55),('b',.78)): P.update({nm+'a%d'%s:(x,y,1.2,.17),nm+'k%d'%s:(x,y+(-.03 if nm=='f' else .07),.68,.085),nm+'f%d'%s:(x,y+.02,.12,.065),nm+'h%d'%s:(x,y-.08,.05,.09)})
        P['ear%d'%s]=(x*.55,-1.60,2.46,.03)
    for k,(x,y,z,r) in P.items(): V[k]=bm.verts.new((x,y,z))
    E=[('rump','hip'),('hip','h2'),('hip','mid'),('mid','h1'),('mid','chest'),('chest','n0'),('n0','n1'),('n1','n2'),('n2','n3'),('n3','head'),('head','nose'),('rump','tail'),('tail','tail2')]+[(a,b) for s in(1,-1) for a,b in(('chest','fa%d'%s),('fa%d'%s,'fk%d'%s),('fk%d'%s,'ff%d'%s),('ff%d'%s,'fh%d'%s),('rump','ba%d'%s),('ba%d'%s,'bk%d'%s),('bk%d'%s,'bf%d'%s),('bf%d'%s,'bh%d'%s),('head','ear%d'%s))]
    for a,b in E: bm.edges.new((V[a],V[b]))
    bm.verts.ensure_lookup_table(); ks=list(P); bm.to_mesh(me); bm.free(); o=bpy.data.objects.new('ML_Camel',me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True)
    o.modifiers.new('S','SKIN'); 
    for i,k in enumerate(ks): r=P[k][3]; me.skin_vertices[0].data[i].radius=(r,r)
    me.skin_vertices[0].data[ks.index('mid')].use_root=True; m=o.modifiers.new('U','SUBSURF'); m.levels=2; r=o.modifiers.new('R','REMESH'); r.mode='VOXEL'; r.voxel_size=.035; d=o.modifiers.new('D','DECIMATE'); d.decimate_type='COLLAPSE'; d.ratio=.12
    dg=bpy.context.evaluated_depsgraph_get(); n=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o); n.name='ML_Camel'; n.materials.clear(); n.materials.append(bpy.data.materials.get('ML_Gold') or bpy.data.materials.new('ML_Gold')); n.materials.append(bpy.data.materials.get('IN_Marble2') or bpy.data.materials.new('IN_Marble2'))
    if not n.uv_layers: n.uv_layers.new()
    b=bmesh.new(); b.from_mesh(n); z=.30
    for v in b.verts: v.co.z+=z
    g=bmesh.ops.create_cube(b,size=1); 
    for v in g['verts']: v.co=(v.co.x*1.3,v.co.y*3.4-.3,v.co.z*z+z/2)
    for f in b.faces: f.material_index=1 if all(v in set(g['verts']) for v in f.verts) else 0
    b.to_mesh(n); b.free(); q=bpy.data.objects.new('ML_Camel',n); bpy.context.scene.collection.objects.link(q); print('camel',len(n.polygons))
if 'mods' in sys.argv:
    clear(); [make(('SM_'+k),d) for k,d in pickle.load(open(D+'mods.pkl','rb')).items()]; camel(); bpy.data.objects['ML_Camel'].name='SM_ML_Camel'; out('mall_mods.fbx')
if 'mall' in sys.argv:
    clear(); [make('SM_MZ_'+k,d) for k,d in pickle.load(open(D+'mall.pkl','rb'))['M'].items()]; out('mall_shell.fbx')
def std(f):
    obs=[o for o in bpy.data.objects if o.type=='MESH']; bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]; bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.export_scene.fbx(filepath=f,use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_tspace=False); print('STD',f,len(obs))
if 'stores' in sys.argv:
    import json,collections
    clear(); [make('SM_MZ_'+k,d) for k,d in pickle.load(open(D+'stores.pkl','rb'))['M'].items()]; out('stores12.fbx')
    clear()
    for k,(v,f) in pickle.load(open(D+'col6.pkl','rb')).items():
        if not f: continue
        n='SM_COL_'+k.replace('-','m').strip('_'); me=bpy.data.meshes.new(n); me.from_pydata(v,[],f); me.materials.append(bpy.data.materials.get('COL') or bpy.data.materials.new('COL')); me.uv_layers.new(name='UVMap'); bpy.context.scene.collection.objects.link(bpy.data.objects.new(n,me))
    std(r'D:\Birkun\Assets\Export\city\col.fbx')
    clear(); cells=collections.defaultdict(lambda:([],[],[]))
    for b in json.load(open(D+'shell6.json')):
        if not b['w'] and not b['r']: continue
        c=b['w'][0][0] if b['w'] else b['r'][0][0]; v,f,m=cells[int(c[0]//300),int(c[1]//300)]
        for q in b['w']: i=len(v); v+=q; f.append((i,i+1,i+2,i+3)); m.append(0)
        for q in b['r']: i=len(v); v+=q; f.append(tuple(range(i,i+len(q)))); m.append(1)
    for (a,b),(v,f,m) in cells.items():
        me=bpy.data.meshes.new('SM_Shell_%d_%d'%(a+10,b+10)); me.from_pydata(v,[],f)
        for n in('MS_Shell','MS_Roof'): me.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
        u=me.uv_layers.new(name='UVMap')
        for p,k in zip(me.polygons,m):
            p.material_index=k
            for li in p.loop_indices: co=me.vertices[me.loops[li].vertex_index].co; u.data[li].uv=(co.x/4,co.y/4) if k else ((co.x+co.y)/4,co.z/4)
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(me.name,me))
    std(r'D:\Birkun\Assets\Export\shell.fbx')
if 'homes' in sys.argv:
    clear(); B={}
    for k,(v,f) in pickle.load(open(D+'homes_m.pkl','rb')).items(): n,m=k.split('|'); B.setdefault(n,{})[m]=(v,f)
    for n,P in B.items():
        V=[];F=[];M=[]; me=bpy.data.meshes.new('SM_HO_'+n)
        for i,(m,(v,f)) in enumerate(P.items()): o=len(V); V+=v; F+=[tuple(a+o for a in t) for t in f]; M+=[i]*len(f); me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        me.from_pydata(V,[],F); me.polygons.foreach_set('material_index',M); me.uv_layers.new(name='UVMap'); me.update(); bpy.context.scene.collection.objects.link(bpy.data.objects.new(me.name,me))
    std(r'D:\\Birkun\\Assets\\Export\\homes12.fbx')
if 'metro' in sys.argv:
    Q=r'D:\Birkun\Tools\v12\metro'+'\\'
    clear(); [make('SM_'+k,d) for k,d in pickle.load(open(Q+'mt_mods.pkl','rb')).items()]; out('metro_mods.fbx')
    clear(); [make(k,d) for k,d in pickle.load(open(Q+'sig.pkl','rb')).items()]; out('signals12.fbx')
    clear(); [make('SM_'+k,d) for k,d in pickle.load(open(Q+'metro.pkl','rb')).items() if len(d['f'])]; out('metro12.fbx')
    clear(); Z=np.load(Q+'ground12.npz'); N={}
    for k in Z.files: a,m=k.split('|'); N.setdefault(a,{})[m]=Z[k]
    for a,ms in N.items():
        V=[];MM=[]; me=bpy.data.meshes.new(a)
        for i,(m,v) in enumerate(ms.items()): V.append(v); MM.append(np.full(len(v)//3,i,np.int32)); me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        V=np.concatenate(V); MM=np.concatenate(MM); n=len(MM); u,inv=np.unique(np.round(V,4),axis=0,return_inverse=True); inv=inv.ravel()
        me.vertices.add(len(u)); me.vertices.foreach_set('co',u.astype(np.float32).ravel()); me.loops.add(n*3); me.loops.foreach_set('vertex_index',inv.astype(np.int32)); me.polygons.add(n); me.polygons.foreach_set('loop_start',np.arange(0,n*3,3,dtype=np.int32)); me.polygons.foreach_set('material_index',MM)
        l=me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv',V[:,:2].astype(np.float32).ravel()); me.update(calc_edges=True); me.validate(); bpy.context.scene.collection.objects.link(bpy.data.objects.new(a,me))
    std(r'D:\Birkun\Assets\Export\ground12.fbx')
print('FBX DONE')
