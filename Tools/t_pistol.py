
import bpy
bpy.ops.wm.read_homefile(use_empty=True); bpy.ops.import_scene.fbx(filepath=r"D:/Birkun/Assets/Export/service_pistol/service_pistol.fbx")
from mathutils import Vector
o=[o for o in bpy.data.objects if o.type=='MESH'][0]; c=[o.matrix_world@Vector(b) for b in o.bound_box]; print('BB',[round(min(v[i] for v in c),3) for i in range(3)],[round(max(v[i] for v in c),3) for i in range(3)])
sc=bpy.context.scene; cam=bpy.data.objects.new('C',bpy.data.cameras.new('C')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=.3
w=bpy.data.worlds.new('W'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.8,.8,.8,1)
sc.render.engine='CYCLES'; sc.cycles.samples=16; sc.render.resolution_x=500; sc.render.resolution_y=400
for n,l,r in(('front',(0,-1,.05),(1.5708,0,0)),('top',(0,0,1),(0,0,0))):
    cam.location=l; cam.rotation_euler=r; sc.render.filepath=r"D:/Birkun/Tools/pistol_%s.png"%n; bpy.ops.render.render(write_still=True)
