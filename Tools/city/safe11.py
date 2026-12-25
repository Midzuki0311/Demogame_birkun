
import unreal as X
out=open(r'D:\Birkun\Tools\v11\safe11.txt','w',encoding='utf-8'); les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); W=X.EditorAssetLibrary.load_asset('/Game/Birkun/Park/Mat/P_Deck')
for a in X.get_editor_subsystem(X.EditorActorSubsystem).get_all_level_actors():
    l=a.get_actor_label()
    if l.startswith('BK_Safe'):
        c=a.static_mesh_component; m=c.static_mesh; out.write('%s %s\n'%(l,m.get_path_name()))
        for i,s in enumerate(m.static_materials):
            t=c.get_material(i); n=t.get_name() if t else 'NONE'; out.write('   %d %s %s\n'%(i,s.material_slot_name,t.get_path_name() if t else None))
            if any(k in n.lower() or k in str(s.material_slot_name).lower() for k in('tile','grid','wood','table','panel')): c.set_material(i,W); out.write('      -> P_Deck\n')
out.write('save '+str(les.save_current_level())); out.close(); X.SystemLibrary.quit_editor()
