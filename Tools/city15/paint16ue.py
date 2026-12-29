import sys,traceback
import unreal as X
out=open(r'D:\Birkun\Tools\v13\paint16ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush()); ML=X.MaterialEditingLibrary; EA=X.EditorAssetLibrary
try:
    n=0
    for p in EA.list_assets('/Game/Birkun/Cars10/Mat'):
        if '/MI_P_' not in p: continue
        i=EA.load_asset(p); r=[ML.set_material_instance_static_switch_parameter_value(i,k,False) for k in('Paint Variation','Albedo Variation')]
        ML.set_material_instance_scalar_parameter_value(i,'Dust Opacity PI',.35); ML.set_material_instance_scalar_parameter_value(i,'FlakeTintWeight',.15); ML.update_material_instance(i); EA.save_loaded_asset(i); n+=1
        if n<3: log(p,r,[ML.get_material_instance_static_switch_parameter_value(i,k) for k in('Paint Variation','Albedo Variation')])
    log(n,'PAINT OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
