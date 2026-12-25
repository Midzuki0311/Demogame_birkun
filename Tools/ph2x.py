
import bpy,os
S=r'D:\Birkun\Assets\PolyHaven\models2'; O=r'D:\Birkun\Assets\Export\v10\ph2'; os.makedirs(O,exist_ok=True)
for k in('cardboard_box_01','plastic_bottle_gallon','wheelchair_01','metal_trash_can','medical_tape'):
    bpy.ops.wm.read_homefile(use_empty=True); g=[f for f in os.listdir(S+'\\'+k) if f.endswith('.gltf')][0]; bpy.ops.import_scene.gltf(filepath=S+'\\'+k+'\\'+g)
    M=[o for o in bpy.context.scene.objects if o.type=='MESH']; bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in M]; bpy.context.view_layer.objects.active=M[0]
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    if len(M)>1: bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active; bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); o.name=o.data.name='SM_P2_'+k
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.export_scene.fbx(filepath=O+'\\'+o.name+'.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',bake_anim=False,path_mode='STRIP'); print('OK',k,tuple(o.dimensions),[m.name for m in o.data.materials],len(o.data.polygons),flush=True)
