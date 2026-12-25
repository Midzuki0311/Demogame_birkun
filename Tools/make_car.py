
import bpy,sys,math
sys.path.insert(0,r'D:\Birkun\Tools')
bpy.ops.wm.read_homefile(use_empty=True)
import kit,car
o=car.car(); l=car.lamp()
dg=bpy.context.evaluated_depsgraph_get(); print(o.dimensions,sum(len(p.vertices)-2 for p in o.evaluated_get(dg).data.polygons),[m.name for m in o.data.materials])
bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); l.select_set(True); bpy.context.view_layer.objects.active=o
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\carlamp.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
l.location=(-4,2.5,0)
C={'MC_Paint':((.32,.33,.35),.25,.6),'MC_Glass':((.01,.015,.02),.04,0),'MC_Black':((.012,.012,.013),.5,0),'MC_Chrome':((.6,.6,.62),.18,1),'MC_Light':((.85,.88,.9),.08,.2),'MC_Tail':((.35,.01,.01),.12,0),'MC_Tyre':((.02,.02,.02),.8,0),'MC_Plate':((.8,.8,.78),.5,0)}
for n,(c,r,m) in C.items():
    q=bpy.data.materials[n]; q.use_nodes=True; b=[z for z in q.node_tree.nodes if z.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=r; b.inputs['Metallic'].default_value=m
sc=bpy.context.scene; bpy.ops.mesh.primitive_plane_add(size=60)
cam=bpy.data.objects.new('C',bpy.data.cameras.new('C')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.lens=40
t=bpy.data.objects.new('T',None); sc.collection.objects.link(t); t.location=(0,0,.65); q=cam.constraints.new('TRACK_TO'); q.target=t
s=bpy.data.objects.new('S',bpy.data.lights.new('S','SUN')); sc.collection.objects.link(s); s.data.energy=3; s.rotation_euler=(math.radians(55),0,math.radians(20))
w=bpy.data.worlds.new('W'); sc.world=w; w.use_nodes=True; [b for b in w.node_tree.nodes if b.type=='BACKGROUND'][0].inputs[0].default_value=(.45,.55,.7,1)
sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.render.resolution_x=1100; sc.render.resolution_y=640
for i,p in enumerate(((5.2,-4.6,1.9),(-5.0,-4.2,1.7))):
    cam.location=p; sc.render.filepath=r'D:\Birkun\MapData\kit\car%d.png'%(i+1); bpy.ops.render.render(write_still=True)
