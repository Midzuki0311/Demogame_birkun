import unreal as X,collections
out=open(r'D:\Birkun\Tools\v11\scan11.txt','w',encoding='utf-8'); C=collections.Counter()
X.get_editor_subsystem(X.LevelEditorSubsystem).load_level('/Game/Birkun/Maps/L_TashkentCity')
for a in X.get_editor_subsystem(X.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(X.StaticMeshComponent):
        m=c.static_mesh
        if not m: C[('NOMESH',a.get_actor_label().rstrip('0123456789_'),a.get_class().get_name(),c.get_name())]+=1; continue
        for i in range(c.get_num_materials()):
            t=c.get_material(i); n=t.get_name() if t else 'NONE'
            if n in('NONE','WorldGridMaterial','DefaultMaterial','BasicShapeMaterial'): l=a.get_actor_location(); C[(n,a.get_actor_label(),m.get_path_name(),i,round(l.x),round(l.y),c.visible,c.hidden_in_game)]+=1
for k,v in C.most_common(300): out.write('%d %s\n'%(v,k))
for p in X.EditorAssetLibrary.list_assets('/Game/Birkun'):
    m=X.EditorAssetLibrary.load_asset(p)
    if isinstance(m,X.StaticMesh):
        b=[str(s.material_slot_name) for s in m.static_materials if not s.material_interface or s.material_interface.get_name() in('WorldGridMaterial','DefaultMaterial')]
        if b: out.write('MESH %s %s\n'%(p,b))
out.close(); X.SystemLibrary.quit_editor()
