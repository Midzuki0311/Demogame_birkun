import unreal as X,sys,glob,os,collections
sys.path.insert(1,r'D:\Birkun\Tools'); EA=X.EditorAssetLibrary; ts=[]; out=open(r'D:\Birkun\Tools\v11\guns11.txt','w',encoding='utf-8')
for f in glob.glob(r'D:\Birkun\Tools\v11\snd\*.wav'):
    t=X.AssetImportTask(); t.filename=f; t.destination_path='/Game/Birkun/Sound'; t.destination_name=os.path.basename(f)[:-4]; t.automated=True; t.replace_existing=True; t.save=True; ts.append(t)
X.AssetToolsHelpers.get_asset_tools().import_asset_tasks(ts)
les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); C=collections.Counter(); K=X.BKItemKind
for a in sorted(X.get_editor_subsystem(X.EditorActorSubsystem).get_all_level_actors(),key=lambda q:q.get_actor_label()):
    if a.get_class().get_name()=='BKPickup':
        i=a.get_editor_property('item'); C[str(i)]+=1; n=C[str(i)]; w=None
        if i==K.CARBINE and n%2==0: w=K.ASSAULT
        if i==K.RIFLE and n%3==0: w=K.QUIET
        if i==K.SMG and n%3==0: w=K.QUIET
        if w: a.set_editor_property('item',w); C['-> '+str(w)]+=1
out.write(str(C)+' save '+str(les.save_current_level())); out.close(); X.SystemLibrary.quit_editor()
