import bpy,sys,math,time
sys.path.insert(0,r'D:\Birkun\Tools'); bpy.ops.wm.read_homefile(use_empty=True)
import plants; t=time.time(); O=plants.build(); print('built',time.time()-t); dg=bpy.context.evaluated_depsgraph_get(); print({o.name[6:]:len(o.data.polygons) for o in O})
bpy.ops.object.select_all(action='DESELECT')
for o in O: o.select_set(True)
bpy.context.view_layer.objects.active=O[0]
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\park_kit.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
C={'MV_Leaf':(.13,.24,.04),'MV_Core':(.012,.022,.006),'MV_Bark':(.16,.12,.09),'MV_Stake':(.35,.24,.14),'MV_Flower':(.6,.03,.10),'MV_Lav':(.25,.15,.5),'MV_Grass':(.09,.2,.03),'MV_Sail':(.85,.84,.8),'MV_Pole':(.5,.5,.5),'MV_WarmLED':(1,.8,.5),'MV_Black':(.015,.015,.015),'MV_Steel':(.35,.35,.36),'MV_WoodRail':(.25,.13,.07),'MV_Cube':(.6,.2,.9),'P_Rim':(.75,.74,.7),'P_Bed':(.1,.06,.04),'MV_CoolLED':(.8,.9,1)}
for n,c in C.items():
    q=bpy.data.materials.get(n)
    if q: q.use_nodes=True; b=[z for z in q.node_tree.nodes if z.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=.6
x=-14
for o in O:
    w=max(o.dimensions.x,1.0); 
    if 'Lawn' in o.name: o.location=(x+.5,-1.0,0); x+=1.1; continue
    o.location=(x+w/2,0 if o.dimensions.z>1 else -1,0); x+=w+.35
sc=bpy.context.scene; bpy.ops.mesh.primitive_plane_add(size=200); 
cam=bpy.data.objects.new('C',bpy.data.cameras.new('C')); sc.collection.objects.link(cam); sc.camera=cam; cam.location=(x/2-7,-26,6); cam.data.lens=26; tg=bpy.data.objects.new('T',None); sc.collection.objects.link(tg); tg.location=(x/2-7,0,1.4); c=cam.constraints.new('TRACK_TO'); c.target=tg
s=bpy.data.objects.new('S',bpy.data.lights.new('S','SUN')); sc.collection.objects.link(s); s.data.energy=4; s.rotation_euler=(math.radians(50),0,math.radians(-30))
w=bpy.data.worlds.new('W'); sc.world=w; w.use_nodes=True; [b for b in w.node_tree.nodes if b.type=='BACKGROUND'][0].inputs[0].default_value=(.45,.55,.7,1)
sc.render.engine='CYCLES'; sc.cycles.samples=20; sc.render.resolution_x=2200; sc.render.resolution_y=640; sc.render.filepath=r'D:\Birkun\MapData\kit\plants.png'; bpy.ops.render.render(write_still=True); print('OK')
