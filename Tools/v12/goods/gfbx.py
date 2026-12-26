import bpy,pickle,sys,math,random,numpy as np
D=r'D:\Birkun\Tools\v12\goods'+'\\'
bpy.ops.wm.read_homefile(use_empty=True); O=pickle.load(open(D+'goods.pkl','rb')); L=[]
COL={'FU_Metal':(.45,.46,.48),'FU_White':(.85,.85,.84),'FU_Dark':(.03,.03,.035),'FU_Wood':(.5,.31,.16),'FU_WoodD':(.2,.11,.06),'FU_LED':(1,1,.95),'FU_Screen':(.1,.4,.9),'FU_Fabric':(.7,.2,.15),'FU_Stone':(.3,.3,.3)}
def mat(n):
    m=bpy.data.materials.get(n)
    if m: return m
    m=bpy.data.materials.new(n); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=.45
    if n.startswith('GD_'):
        t=m.node_tree.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(D+{'GD_Pack':'T_GD_Pack.png','GD_Menu':'T_GD_Pack.png','GD_Cloth':'T_GD_Cloth.png','GD_Pal':'T_GD_Pal.png'}[n],check_existing=True); m.node_tree.links.new(t.outputs[0],b.inputs['Base Color'])
    else: b.inputs['Base Color'].default_value=(*COL.get(n,(.5,.5,.5)),1)
    if n in('FU_LED','FU_Screen'): b.inputs['Emission Color'].default_value=(*COL[n],1); b.inputs['Emission Strength'].default_value=2
    return m
for k,d in O.items():
    me=bpy.data.meshes.new('SM_'+k); me.from_pydata(d['v'],[],d['f']); [me.materials.append(mat(n)) for n in d['mats']]; me.polygons.foreach_set('material_index',np.array(d['m'],np.int32)); u=me.uv_layers.new(name='UV'); u.data.foreach_set('uv',np.array([c for f in d['uv'] for c in f],np.float32).ravel())
    if k.startswith(('GD_Prod','FU_Stall','GD_Shoes','GD_Toys','GD_Bar','GD_Home','GD_Perf','FU_Fridge','FU_Gond','FU_Wall','FU_Rack','GD_Wall','GD_Gond')):      # soft edges where the angle is small
        import bmesh; b=bmesh.new(); b.from_mesh(me); bmesh.ops.remove_doubles(b,verts=b.verts,dist=.0004); b.to_mesh(me); b.free(); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); me.set_sharp_from_angle(angle=math.radians(48))
    me.update(); o=bpy.data.objects.new('SM_'+k,me); bpy.context.scene.collection.objects.link(o); L.append(o)
def out(f,S):
    for o in bpy.data.objects: o.select_set(o in S)
    bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export'+'\\'+f,use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z',bake_space_transform=False,add_leaf_bones=False); print('OUT',f)
out('goods_fu.fbx',[o for o in L if o.name.startswith('SM_FU_')]); out('goods_gd.fbx',[o for o in L if o.name.startswith('SM_GD_')])
for i,o in enumerate(L): o.location=((i%7)*2.4,(i//7)*-3.2,0)
S=bpy.context.scene; S.render.engine='BLENDER_EEVEE'; S.render.resolution_x=2100; S.render.resolution_y=1500; S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.9,1); S.world.node_tree.nodes['Background'].inputs[1].default_value=.8
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=2.5; l.rotation_euler=(.7,.2,.4); S.collection.objects.link(l); c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); S.collection.objects.link(c); S.camera=c
for r in range(3):
    c.location=(7.2,-r*3.2-9.5,2.6); c.rotation_euler=(math.radians(80),0,0); c.data.lens=20; c.data.clip_end=60
    for i,o in enumerate(L): o.hide_render=(i//7)!=r
    c.data.lens=24; S.render.resolution_y=620; S.render.filepath=D+'pre%d.png'%r; bpy.ops.render.render(write_still=True)
print('GOODS DONE')
