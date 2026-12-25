import unreal,struct,array,os
X=unreal; EA=X.EditorAssetLibrary; AT=X.AssetToolsHelpers.get_asset_tools(); AS=X.get_editor_subsystem(X.EditorActorSubsystem); SM=X.get_editor_subsystem(X.StaticMeshEditorSubsystem)
KM='/Game/Birkun/Materials/Kit/'
def fbx(path,dest,combine=False):
    ui=X.FbxImportUI(); ui.set_editor_property('import_mesh',True); ui.set_editor_property('import_as_skeletal',False); ui.set_editor_property('import_materials',False); ui.set_editor_property('import_textures',False); ui.set_editor_property('mesh_type_to_import',X.FBXImportType.FBXIT_STATIC_MESH); ui.set_editor_property('automated_import_should_detect_type',False)
    d=ui.static_mesh_import_data; d.set_editor_property('combine_meshes',combine); d.set_editor_property('auto_generate_collision',False); d.set_editor_property('generate_lightmap_u_vs',False); d.set_editor_property('normal_import_method',X.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS); d.set_editor_property('build_nanite',True)
    t=X.AssetImportTask(); t.filename=path; t.destination_path=dest; t.automated=True; t.replace_existing=True; t.save=False; t.options=ui
    AT.import_asset_tasks([t]); return [str(p) for p in t.imported_object_paths]
def nanite(m,on=True,foliage=False):
    s=SM.get_nanite_settings(m) if hasattr(SM,'get_nanite_settings') else m.get_editor_property('nanite_settings')
    s.set_editor_property('enabled',on); SM.set_nanite_settings(m,s,True)
def slots(m,f):          # all materials in one go: every single change would rebuild the mesh
    A=[]; ch=False
    for s in m.static_materials:
        a=f(str(s.material_slot_name),m.get_name())
        if a: s.set_editor_property('material_interface',a); ch=True
        A.append(s)
    if ch: m.set_editor_property('static_materials',A)
def import_city():
    D='/Game/Birkun/Kit'; P=fbx(r'D:\Birkun\Assets\Export\kit.fbx',D)+fbx(r'D:\Birkun\Assets\Export\shell.fbx','/Game/Birkun/Shell'); print('imported',len(P),P[:3])
    M={n:EA.load_asset(KM+n) for n in('MK_Wall','MK_Trim','MK_Frame','MK_Glass','MK_Metal','MK_Dark','MK_Panjara','MK_Door','MK_GlassTower')}; M['MS_Shell']=M['MK_Dark']; M['MS_Roof']=EA.load_asset(KM+'MI_G_Roof')
    n=0
    for d in(D,'/Game/Birkun/Shell'):
        for p in EA.list_assets(d):
            m=EA.load_asset(p)
            if not isinstance(m,X.StaticMesh): continue
            def f(s,nm):
                s=s.split('.')[0]
                if s=='MK_Glass' and '_Glass_' in nm: return M['MK_GlassTower']
                return M.get(s)
            slots(m,f); nanite(m); n+=1
        EA.save_directory(d)
    print('meshes',n)
def comp(actor,name,cls=None):
    S=X.get_engine_subsystem(X.SubobjectDataSubsystem); L=X.SubobjectDataBlueprintFunctionLibrary; h=S.k2_gather_subobject_data_for_instance(actor)[0]
    q=X.AddNewSubobjectParams(); q.set_editor_property('parent_handle',h); q.set_editor_property('new_class',cls or X.InstancedStaticMeshComponent); q.set_editor_property('conform_transform_to_parent',True)
    r,fail=S.add_new_subobject(q); S.rename_subobject(r,name); return L.get_object(L.get_data(r))
def holder(label,folder):
    for a in AS.get_all_level_actors():
        if a.get_actor_label()==label: AS.destroy_actor(a)
    a=AS.spawn_actor_from_class(X.Actor,X.Vector(0,0,0)); a.set_actor_label(label); a.set_folder_path(folder)
    if not a.root_component: pass
    return a
def ism(actor,name,mesh,rows,nc=2,coll=False,cull=None,shadow=True,df=False):
    c=comp(actor,name); c.set_editor_property('static_mesh',mesh); c.set_editor_property('num_custom_data_floats',nc)
    c.set_editor_property('mobility',X.ComponentMobility.STATIC)
    c.set_collision_profile_name('BlockAll' if coll else 'NoCollision'); c.set_editor_property('can_ever_affect_navigation',bool(coll)); c.set_editor_property('cast_shadow',shadow); c.set_editor_property('affect_distance_field_lighting',df)
    if cull: c.set_editor_property('instance_start_cull_distance',int(cull*.7)); c.set_editor_property('instance_end_cull_distance',int(cull))
    V,R,T=X.Vector,X.Rotator,X.Transform; ts=[T(V(r[0],r[1],r[2]),R(0,0,r[3]),V(r[4],r[5],r[6])) for r in rows]
    c.add_instances(ts,False,True,False)
    if nc:
        for i,r in enumerate(rows):
            for k in range(nc): c.set_custom_data_value(i,k,r[7+k],False)
    return c
def read(path):
    b=open(path,'rb').read(); o=4; out={}
    for _ in range(struct.unpack_from('<I',b,0)[0]):
        n=struct.unpack_from('<I',b,o)[0]; o+=4; k=b[o:o+n].decode(); o+=n; c=struct.unpack_from('<I',b,o)[0]; o+=4
        a=struct.unpack_from('<%df'%(c*9),b,o); o+=c*36; out[k]=[a[i*9:i*9+9] for i in range(c)]
    return out
def place():
    I=read(r'D:\Birkun\MapData\kit\inst.bin'); a=holder('CityFacades','City/Kit')
    for k,rows in I.items(): ism(a,k,EA.load_asset('/Game/Birkun/Kit/SM_'+k),rows)
    n=0
    for p in EA.list_assets('/Game/Birkun/Shell'):
        m=EA.load_asset(p)
        if not isinstance(m,X.StaticMesh): continue
        lb='BK_'+m.get_name()
        for q in [x for x in AS.get_all_level_actors() if x.get_actor_label()==lb]: AS.destroy_actor(q)
        s=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); s.set_actor_label(lb); s.set_folder_path('City/Shell'); s.static_mesh_component.set_collision_profile_name('NoCollision'); s.static_mesh_component.set_editor_property('can_ever_affect_navigation',False); n+=1
    print('modules',len(I),sum(map(len,I.values())),'shells',n)
def old_city(vis):
    G={'MI_Asphalt':'MI_G_Asphalt','MI_Pave':'MI_G_Pave','MI_Ground':'MI_G_Ground','MI_Grass':'MI_G_Grass'}; c=0
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        if l.startswith('BK_Bld'): a.static_mesh_component.set_editor_property('visible',vis); c+=1
        if l.startswith('BK_Gnd'):
            m=a.static_mesh_component
            for i,s in enumerate(m.static_mesh.static_materials):
                g=G.get(str(s.material_slot_name))
                if g: m.set_material(i,EA.load_asset(KM+g))
    print('old buildings',c)
