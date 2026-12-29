# UE: the ground with the canals, their walls, water, banks; the stream one hears
import sys,os,json,traceback,glob
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats, bk_city, ue_city2
from bk_mats import EA
AS=bk_city.AS; V=r'D:\Birkun\Tools\v13'; EXP=r'D:\Birkun\Assets\Export'; out=open(V+r'\city15ue.txt','w',encoding='utf-8'); ST=open(V+r'\city15_steps.txt').read().split()
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
MA='/Game/Birkun/Materials/'; FP='/Game/Birkun/City2/Far'; GP='/Game/Birkun/City11/Ground'; AP='/Game/Birkun/City2/Ariq'; L=EA.load_asset; CX=X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
def table():
    M=ue_city2.far_mats(); M.update(F_Bank=L(MA+'AQ_Bank'),AQ_Conc=L(MA+'AQ_Conc'),AQ_Pipe=L(MA+'AQ_Pipe'),AQ_Water=L(MA+'AQ_Water'),F_Water=L(MA+'MI_Water'),COL=L('/Game/Birkun/City2/Mat/COL'))
    M.update(BR_Conc=L(MA+'BR_Conc'),BR_Wall=L(MA+'BR_Wall'),BR_Rail=L(MA+'BR_Rail'),BR_Steel=L(MA+'BR_Steel'),BR_Lamp=L(MA+'BR_Lamp'),BR_Asph=M['F_Asphalt'],BR_Pave=M['F_Pave'],BR_Line=M['F_Line']); return M
def mats():
    In=L('/Game/Birkun/City2/Mat/M_BK_In'); So=L('/Game/Birkun/City2/Mat/M_BK_Solid')
    bk_mats.inst('BR_Conc',In,{'A':'brushed_concrete'},dict(Tile=2.2,Grey=1,AvgLum=.127,Contrast=.75),{'Tint':(.40,.39,.36)},MA[:-1]); bk_mats.inst('BR_Wall',In,{'A':'brushed_concrete'},dict(Tile=3.6,Grey=1,AvgLum=.127,Contrast=1),{'Tint':(.33,.32,.29)},MA[:-1])
    bk_mats.inst('BR_Rail',So,None,dict(Rough=.42,Metal=.0),dict(Color=(.035,.17,.16)),MA[:-1]); bk_mats.inst('BR_Steel',So,None,dict(Rough=.4,Metal=.6),dict(Color=(.30,.31,.32)),MA[:-1])
    try: bk_mats.inst('BR_Lamp',So,None,dict(Rough=.4,Glow=14),dict(Color=(1,.86,.62)),MA[:-1])
    except Exception as e: log('lamp',e)
def nodf(m):
    try: b=bk_city.SM.get_lod_build_settings(m,0); b.set_editor_property('distance_field_resolution_scale',0.0); bk_city.SM.set_lod_build_settings(m,0,b)
    except Exception: pass
def take(fbx,dest,M):
    n=0; miss=set()
    for p in bk_city.fbx(EXP+'\\'+fbx,dest):
        m=L(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        q=m.get_name(); [miss.add(str(s.material_slot_name)) for s in m.static_materials if not M.get(str(s.material_slot_name).split('.')[0])]
        bk_city.slots(m,lambda s,_:M.get(s.split('.')[0])); bk_city.nanite(m,q.startswith(('SM_CG','SM_AQ','SM_G11','SM_K11','SM_BR','SM_BW','SM_BK'))); nodf(m) if q.startswith(('SM_AN','SM_AW','SM_CW','SM_AQ','SM_BW','SM_BK')) else None
        b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',CX); b.set_editor_property('double_sided_geometry',True); n+=1
    X.EditorLoadingAndSavingUtils.save_dirty_packages(False,True); X.SystemLibrary.collect_garbage(); log(fbx,n,'missing',miss)
def only(c,ch):      # nothing but one channel meets it
    c.set_collision_profile_name('Custom'); c.set_collision_enabled(X.CollisionEnabled.QUERY_ONLY if ch!='pawn' else X.CollisionEnabled.QUERY_AND_PHYSICS); c.set_collision_response_to_all_channels(X.CollisionResponseType.ECR_IGNORE); c.set_collision_response_to_channel(X.CollisionChannel.ECC_VISIBILITY if ch!='pawn' else X.CollisionChannel.ECC_PAWN,X.CollisionResponseType.ECR_BLOCK)
def place():
    M=table(); n=0; A=list(AS.get_all_level_actors())
    for a in A:
        l=a.get_actor_label()
        if l.startswith(('AQ_','AW_','AN_','CW_','BR_','BW_','BK_')) or isinstance(a,X.BKStream): AS.destroy_actor(a); continue
        if isinstance(a,X.StaticMeshActor) and ('FAR_CG' in l):
            c=a.static_mesh_component; m=c.static_mesh; c.set_editor_property('override_materials',[])
            for i,z in enumerate(m.static_materials): c.set_material(i,M.get(str(z.material_slot_name).split('.')[0]))
            n+=1
        elif isinstance(a,X.StaticMeshActor):
            c=a.static_mesh_component; m=c.static_mesh; q=m.get_name() if m else ''
            if 'Water' in q and not l.startswith(('CW_','AW_')): only(c,'see'); m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',CX); EA.save_loaded_asset(m); log('water',l,q,[str(s.material_slot_name) for s in m.static_materials])
    log('ground skins',n); k={}; NEW=set(json.load(open(V+r'\names15.json'))); old=[]
    for d in(FP,AP):
        for p in EA.list_assets(d):
            q=p.split('/')[-1].split('.')[0]
            if not q.startswith(('SM_AQ_','SM_AW_','SM_AN_','SM_CW_','SM_BR_','SM_BW_','SM_BK_')): continue
            if q not in NEW: old.append(p); continue
            t=q[3:5]; a=AS.spawn_actor_from_object(L(p),X.Vector(0,0,0)); a.set_actor_label(q[3:]); a.set_folder_path('City/Ariq'); c=a.static_mesh_component; c.set_editor_property('affect_distance_field_lighting',False); c.set_editor_property('can_ever_affect_navigation',t=='AN'); c.set_editor_property('cast_shadow',t in('BR','BW'))
            if t in('BR','BK','BW'): c.set_collision_profile_name('BlockAll'); c.set_editor_property('can_ever_affect_navigation',True); c.set_editor_property('affect_distance_field_lighting',t=='BR')
            elif t=='AQ': c.set_collision_profile_name('BlockAll'); c.set_editor_property('ld_max_draw_distance',90000)
            elif t=='AN': only(c,'pawn'); a.set_actor_hidden_in_game(True); c.set_editor_property('visible',False); a.set_editor_property('tags',['BKAriq'])
            else: only(c,'see'); t=='AW' and c.set_editor_property('ld_max_draw_distance',60000)
            k[t]=k.get(t,0)+1
    s=AS.spawn_actor_from_class(X.BKStream,X.Vector(0,0,0)); s.set_actor_label('CityStream'); s.set_folder_path('City/Ariq'); P=json.load(open(V+r'\stream15.json')); s.set_editor_property('spots',[X.Vector(x,y,z) for x,y,z in P]); log('placed',k,'stream',len(P)); [EA.delete_asset(p) for p in old]; log('old',len(old))
try:
    mats(); M=table(); log('no',[a for a,b in M.items() if not b])
    if 'far' in ST:
        for f in sorted(glob.glob(EXP+r'\gz*.fbx')): take(os.path.basename(f),FP,M)
    if 'near' in ST:
        old=dict(M)
        for p in EA.list_assets(GP):
            m=L(p)
            if isinstance(m,X.StaticMesh): old.update({str(s.material_slot_name).split('.')[0]:s.material_interface for s in m.static_materials if s.material_interface})
        take('ground15.fbx',GP,old); take('nearA15.fbx',AP,M); take('bridges15.fbx',AP,M)
    if 'place' in ST: les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); place(); log('saved',les.save_current_level())
    log('CITY OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
