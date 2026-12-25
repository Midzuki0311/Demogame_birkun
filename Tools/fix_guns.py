
import bpy,bmesh,math
from mathutils import Matrix,Vector
bpy.ops.wm.read_homefile(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r"D:\Birkun\Tools\guns.fbx"); G=[o for o in bpy.data.objects if o.type=='MESH']
bpy.ops.import_scene.fbx(filepath=r"D:\Birkun\Assets\Export\service_pistol\service_pistol.fbx"); P=[o for o in bpy.data.objects if o.type=='MESH' and o not in G][0]
R=Matrix.Rotation(-math.pi/2,4,'Z')
for o in G+[P]:
    o.data.transform(o.matrix_world); o.matrix_world=Matrix.Identity(4)
    if o is P:
        b=bmesh.new(); b.from_mesh(o.data); seen=set(); kill=[]; kept=0
        for v in b.verts:
            if v in seen: continue
            st=[v]; isl=[]; seen.add(v)
            while st:
                a=st.pop(); isl.append(a)
                for e in a.link_edges:
                    c=e.other_vert(a)
                    if c not in seen: seen.add(c); st.append(c)
            xs=[a.co.x for a in isl]; zs=[a.co.z for a in isl]; cx=(min(xs)+max(xs))/2; cz=(min(zs)+max(zs))/2
            if max(zs)>.135 or max(xs)<-.066 or (abs(cx-.031)<.012 and cz<.04): kill+=isl
            else: kept+=1
        bmesh.ops.delete(b,geom=kill,context='VERTS'); b.to_mesh(o.data); b.free(); off=Vector((.026,0,-.024)); o.name=o.data.name='SM_WPN_Pistol'; print('ISL kept',kept,len(kill))
    else: off=Vector((.045,0,.095))
    o.data.transform(R@Matrix.Translation(off)); c=[v.co for v in o.data.vertices]; print('GUN',o.name,[round(min(v[i] for v in c),3) for i in range(3)],[round(max(v[i] for v in c),3) for i in range(3)],len(c),[m.name for m in o.data.materials])
    o.parent=None
bpy.ops.object.select_all(action='DESELECT')
for o in G+[P]: o.select_set(True)
bpy.context.view_layer.objects.active=P
bpy.ops.export_scene.fbx(filepath=r"D:\Birkun\Tools\guns2.fbx",use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
