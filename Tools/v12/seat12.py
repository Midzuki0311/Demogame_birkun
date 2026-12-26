
import sys,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v12'); sys.path.insert(1,r'D:\Birkun\Tools\v11'); sys.path.insert(2,r'D:\Birkun\Tools'); sys.path.insert(3,r'D:\Birkun\Tools\pylib')
import unreal as X,bk_mats,bk_city
out=open(r'D:\Birkun\Tools\v12\seat12.txt','w',encoding='utf-8')
try:
    les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); EA=X.EditorAssetLibrary; n=0
    bk_mats.inst('ML_SeatRed',EA.load_asset('/Game/Birkun/City2/Mat/M_BK_Solid'),None,dict(Rough=.9),dict(Color=(.20,.018,.022)),'/Game/Birkun/Mall'); m=EA.load_asset('/Game/Birkun/Mall/ML_SeatRed'); EA.save_loaded_asset(m)
    for a in bk_city.AS.get_all_level_actors():
        if a.get_actor_label() in('MallThings','CityInside'):
            for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
                s=c.get_editor_property('static_mesh')
                if s and s.get_name()=='SM_FU_Seat':
                    for i,q in enumerate(s.static_materials):
                        if 'Fabric' in str(q.material_slot_name): c.set_material(i,m); n+=1
    out.write('seats %d saved %s'%(n,les.save_current_level()))
except Exception: out.write(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
