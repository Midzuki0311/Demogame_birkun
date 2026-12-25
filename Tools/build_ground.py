import bpy,json
bpy.ops.wm.read_homefile(use_empty=True); G=json.load(open(r'D:\Birkun\MapData\kit\ground2.json')); obs=[]
for g,ms in G.items():
    for m,(v,f) in ms.items():
        if not f: continue
        n='SM_PG_'+('Old_'+m if g=='old' else m[2:]); me=bpy.data.meshes.new(n); me.from_pydata(v,[],f); s=m if g=='park' else 'O_'+m; me.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s)); u=me.uv_layers.new(name='UVMap'); u.data.foreach_set('uv',[c for l in me.loops for c in me.vertices[l.vertex_index].co[:2]]); me.validate()
        up=sum(p.normal.z*p.area for p in me.polygons)
        if up<0: me.flip_normals()
        o=bpy.data.objects.new(n,me); bpy.context.scene.collection.objects.link(o); obs.append(o)
for o in obs: o.select_set(True)
bpy.context.view_layer.objects.active=obs[0]
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\park_ground.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
print('GROUND OK',len(obs))
