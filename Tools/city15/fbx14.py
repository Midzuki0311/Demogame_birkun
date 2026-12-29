# npz -> FBX: python fbx14.py out.fbx a.npz b.npz
import bpy,sys,numpy as np
A=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_homefile(use_empty=True); N={}
mat=lambda n: bpy.data.materials.get(n) or bpy.data.materials.new(n)
for f in A[1:]:
    Z=np.load(f)
    for k in Z.files:
        if k.startswith('uv:'): continue
        a,m=k.split('|'); N.setdefault(a,{})[m]=(Z[k],Z['uv:'+k] if 'uv:'+k in Z.files else Z[k][:,:2])
for a,ms in N.items():
    me=bpy.data.meshes.new(a); V=[];U=[];MM=[]
    for i,(m,(v,u)) in enumerate(ms.items()):
        if not len(v): continue
        me.materials.append(mat(m)); V.append(v); U.append(u); MM.append(np.full(len(v)//3,len(me.materials)-1,np.int32))
    if not V: continue
    V=np.concatenate(V); U=np.concatenate(U); MM=np.concatenate(MM); n=len(MM); w,inv=np.unique(np.round(V,4),axis=0,return_inverse=True); inv=inv.ravel()
    me.vertices.add(len(w)); me.vertices.foreach_set('co',w.astype(np.float32).ravel()); me.loops.add(n*3); me.loops.foreach_set('vertex_index',inv.astype(np.int32)); me.polygons.add(n); me.polygons.foreach_set('loop_start',np.arange(0,n*3,3,dtype=np.int32)); me.polygons.foreach_set('material_index',MM)
    l=me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv',U.astype(np.float32).ravel()); me.update(calc_edges=True); me.validate(); bpy.context.scene.collection.objects.link(bpy.data.objects.new(a,me))
obs=list(bpy.data.objects); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]; bpy.context.view_layer.objects.active=obs[0]
bpy.ops.export_scene.fbx(filepath=A[0],use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_tspace=False)
open(A[0]+'.ok','w').write('%d'%len(obs)); print('FBX14',len(obs))
