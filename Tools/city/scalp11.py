import unreal as X
t=X.AssetImportTask(); t.filename=r'D:\Birkun\Tools\v11\T_Scalp.png'; t.destination_path='/Game/Birkun/People'; t.destination_name='T_Scalp'; t.automated=True; t.replace_existing=True; t.save=False
X.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); tx=X.EditorAssetLibrary.load_asset('/Game/Birkun/People/T_Scalp'); tx.set_editor_property('srgb',False); tx.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_MASKS); tx.set_editor_property('virtual_texture_streaming',False)
open(r'D:\Birkun\Tools\v11\scalp11.txt','w').write('scalp '+str(X.EditorAssetLibrary.save_loaded_asset(tx))); X.SystemLibrary.quit_editor()
