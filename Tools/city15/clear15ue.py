import sys,json,traceback
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\clear15ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush())
try:
    les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); A={a.get_actor_label():a for a in X.get_editor_subsystem(X.EditorActorSubsystem).get_all_level_actors()}; n=k=0;bad=[]
    for l,nm,c,r,mv in json.load(open(V+r'\clear15.json')):
        q=[z for z in A[l].get_components_by_class(X.InstancedStaticMeshComponent) if z.get_name()==nm]
        if not q or q[0].get_instance_count()!=c: bad.append((l,nm,c,q and q[0].get_instance_count())); continue
        for i,dx,dy in mv:
            t=q[0].get_instance_transform(i,True); p=t.translation; t.translation=X.Vector(p.x+dx,p.y+dy,p.z); q[0].update_instance_transform(i,t,True,False,True)
        k+=len(mv)
        if r: q[0].remove_instances(r)
        n+=len(r)
    log('removed',n,'moved',k,'bad',len(bad),bad[:6]); log('saved',les.save_current_level(),'CLEAR OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
