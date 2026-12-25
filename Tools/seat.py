
import bpy,sys; sys.path.insert(0,r'D:\Birkun\Tools'); bpy.ops.wm.read_homefile(use_empty=True); import fur
O=fur.make(['FU_Seat']); [setattr(o,'name','SM_FU_Seat') for o in O]
bpy.ops.object.select_all(action='SELECT'); bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\v9\seat.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP'); print('SEAT OK',[o.name for o in O])
