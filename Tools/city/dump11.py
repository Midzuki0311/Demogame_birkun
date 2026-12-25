import unreal,json
X=unreal; les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity')
A=X.get_editor_subsystem(X.EditorActorSubsystem).get_all_level_actors(); O=[]; P=[]
W=('StreetLamp','DB_Signal','DB_BusStop','Planter_B','PK_Bench','PK_Bin','PK_Lamp','PH_TreeA','PK_Tree','PK_Thuja','ShrubD','DB_Dumpster','PH_TrashCan','PK_Mound','PK_Rose','PK_Lavender')
for a in A:
    l=a.get_actor_label()
    for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
        m=c.static_mesh
        if m and any(w in m.get_name() for w in W) and 'Far' not in l:
            r=[]
            for i in range(c.get_instance_count()):
                t=c.get_instance_transform(i,True).translation
                if abs(t.x)<150000 and abs(t.y)<120000: r.append([i,round(t.x,1),round(t.y,1),round(t.z,1)])
            O.append([l,c.get_name(),m.get_name(),r])
    if l.startswith(('PL_','DRV','PCK','NOTE','BK_Safe','Start','BODY','SafeLight','ROOM')): t=a.get_actor_location(); P.append([l,a.get_class().get_name(),t.x,t.y,t.z])
json.dump(dict(I=O,P=P),open(r'D:\Birkun\Tools\v11\dump11.json','w')); print('DUMP11 OK',len(O),len(P))
