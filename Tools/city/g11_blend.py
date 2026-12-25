import bpy,numpy as np
bpy.ops.wm.read_homefile(use_empty=True); Z=np.load(r'D:\Birkun\Tools\v11\ground11.npz'); N={}
for k in Z.files: a,m=k.split('|'); N.setdefault(a,{})[m]=Z[k]
obs=[]
for a,ms in N.items():
    V=[];M=[]
    me=bpy.data.meshes.new(a)
    for i,(m,v) in enumerate(ms.items()): V.append(v); M.append(np.full(len(v)//3,i,np.int32)); me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
    V=np.concatenate(V); M=np.concatenate(M); n=len(M)
    u,inv=np.unique(np.round(V,4),axis=0,return_inverse=True); inv=inv.ravel()
    me.vertices.add(len(u)); me.vertices.foreach_set('co',u.astype(np.float32).ravel()); me.loops.add(n*3); me.loops.foreach_set('vertex_index',inv.astype(np.int32)); me.polygons.add(n); me.polygons.foreach_set('loop_start',np.arange(0,n*3,3,dtype=np.int32)); me.polygons.foreach_set('material_index',M)
    l=me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv',V[:,:2].astype(np.float32).ravel()); me.update(calc_edges=True); me.validate(); o=bpy.data.objects.new(a,me); bpy.context.scene.collection.objects.link(o); obs.append(o); o.select_set(True)
bpy.context.view_layer.objects.active=obs[0]
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\ground11.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
print('G11 OK',len(obs))
