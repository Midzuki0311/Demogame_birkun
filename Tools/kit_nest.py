
import bpy,sys; sys.path.insert(0,r'D:\Birkun\Tools'); bpy.ops.wm.read_homefile(use_empty=True); import kit
O=[]
for n,f in kit.KIT.items():
    if not n.startswith('Nest_'): continue
    o=kit.build(n,f); bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier='B')
    used=sorted({p.material_index for p in o.data.polygons}); mp={a:i for i,a in enumerate(used)}; idx=[mp[p.material_index] for p in o.data.polygons]; keep=[o.data.materials[i] for i in used]; o.data.materials.clear(); [o.data.materials.append(m) for m in keep]; o.data.polygons.foreach_set('material_index',idx); O.append(o)
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in O]
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\v9\kit_nest.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
print('NEST OK',[o.name for o in O])
