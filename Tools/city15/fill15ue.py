# trees, bushes, yard things and rubbish for the empty places of the whole map
import sys,struct,traceback,array
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats, bk_city
from bk_mats import EA,AT
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\fill15ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush()); L=EA.load_asset
YP='/Game/Birkun/City2/Yard'; MP='/Game/Birkun/City2/Mat'; STEPS=open(V+r'\fill_steps.txt').read().split()
def mats():
    So=L(MP+'/M_BK_Solid'); In=L(MP+'/M_BK_In'); q=lambda n,c,r=.6,m=0.,g=None:bk_mats.inst(n,So,None,dict(Rough=r,Metal=m,**({'Glow':g} if g else {})),dict(Color=c),YP); I=lambda n,k,s,t:bk_mats.inst(n,In,{'A':k},s,{'Tint':t},YP)
    return dict(YD_Blue=q('YD_Blue',(.03,.12,.30),.45),YD_Red=q('YD_Red',(.36,.035,.025),.45),YD_Yellow=q('YD_Yellow',(.55,.34,.03),.42),YD_White=q('YD_White',(.62,.61,.57),.7),YD_Dark=q('YD_Dark',(.02,.02,.022),.55),YD_Steel=q('YD_Steel',(.34,.35,.36),.35,.8),YD_Rust=q('YD_Rust',(.13,.055,.028),.85),YD_IronT=q('YD_IronT',(.20,.23,.24),.6,.3),
        YD_Iron0=q('YD_Iron0',(.05,.10,.075),.62),YD_Iron1=q('YD_Iron1',(.16,.075,.045),.75),YD_Iron2=q('YD_Iron2',(.09,.11,.13),.6),YD_CarpetA=q('YD_CarpetA',(.23,.022,.025),.95),YD_CarpetB=q('YD_CarpetB',(.05,.045,.16),.95),YD_Film=q('YD_Film',(.55,.58,.57),.3),YD_Straw=q('YD_Straw',(.40,.28,.10),.95),YD_Clay=q('YD_Clay',(.34,.22,.13),.95),
        YD_Reed=q('YD_Reed',(.075,.13,.028),.7),YD_ReedDry=q('YD_ReedDry',(.30,.23,.10),.85),YD_Tail=q('YD_Tail',(.075,.038,.018),.9),YD_Weed=q('YD_Weed',(.060,.105,.022),.75),YD_Weed2=q('YD_Weed2',(.115,.135,.038),.8),YD_BoardA=q('YD_BoardA',(.02,.16,.24),.4),YD_BoardB=q('YD_BoardB',(.42,.10,.03),.4),YD_Brick=I('YD_Brick','red_brick_pavers',dict(Tile=1.2,Grey=.2,AvgLum=.12),(.30,.12,.075)),
        YD_Wood=I('YD_Wood','weathered_planks',dict(Tile=1.4,Grey=.7,AvgLum=.35),(.36,.22,.12)),YD_WoodD=q('YD_WoodD',(.085,.045,.024),.7),YD_Conc=I('YD_Conc','brushed_concrete',dict(Tile=2.4,Grey=1,AvgLum=.127),(.36,.35,.32)))
def meshes():
    M=mats(); n=0
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\props15.fbx',YP):
        m=L(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        bk_city.slots(m,lambda s,_:M.get(s.split('.')[0])); bk_city.nanite(m,True)
        if m.get_name() in('SM_YD_Garage_0','SM_YD_Garage_1','SM_YD_Garage_2','SM_YD_Fence','SM_YD_Slabs','SM_YD_Ring','SM_YD_Green','SM_YD_Hay','SM_YD_Tapchan','SM_YD_Tower','SM_YD_Tandir','SM_YD_Bricks'):
            b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        n+=1
    X.EditorLoadingAndSavingUtils.save_dirty_packages(False,True); log('meshes',n)
def place():
    A=bk_city.AS
    for a in list(A.get_all_level_actors()):
        if a.get_actor_label()=='CityYards15': A.destroy_actor(a)
    h=bk_city.holder('CityYards15','City/Yards'); D={'YD':YP,'PK':'/Game/Birkun/Park/Mesh','PH':'/Game/Birkun/Props/Mesh','DB':'/Game/Birkun/Street','ST':'/Game/Birkun/Places'}; b=open(V+r'\fill15.bin','rb').read(); o=4; tot=0
    H={'SM_YD_Garage_0','SM_YD_Garage_1','SM_YD_Garage_2','SM_YD_Fence','SM_YD_Slabs','SM_YD_Ring','SM_YD_Green','SM_YD_Hay','SM_YD_Tapchan','SM_YD_Tower','SM_YD_Tandir','SM_YD_Bricks'}; FAR={'SM_YD_Tower':250000,'SM_YD_Board':90000,'SM_YD_Fence':42000,'SM_YD_Green':80000,'SM_YD_Gas':26000}
    Vc,R,T=X.Vector,X.Rotator,X.Transform
    for _ in range(struct.unpack_from('<I',b,0)[0]):
        n=struct.unpack_from('<I',b,o)[0]; k=b[o+4:o+4+n].decode(); o+=4+n; c=struct.unpack_from('<I',b,o)[0]; o+=4; v=array.array('f',b[o:o+c*20]); o+=c*20; m=L(D[k[3:5]]+'/'+k)
        if not m: log('no mesh',k); continue
        tree=k.startswith(('SM_PK_','SM_PH_Tree')); cu=250000 if tree else FAR.get(k,40000 if 'Garage' in k else 16000); q=bk_city.comp(h,'Y_'+k[3:]); q.set_editor_property('static_mesh',m); q.set_editor_property('num_custom_data_floats',0); q.set_editor_property('mobility',X.ComponentMobility.STATIC); hard=k in H
        q.set_collision_profile_name('BlockAll' if hard else 'NoCollision'); q.set_editor_property('can_ever_affect_navigation',hard); q.set_editor_property('cast_shadow',tree or hard or 'Shrub' in k); q.set_editor_property('affect_distance_field_lighting',False); q.set_editor_property('instance_start_cull_distance',int(cu*.8)); q.set_editor_property('instance_end_cull_distance',cu)
        try: q.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
        except Exception as e: log(e)
        q.add_instances([T(Vc(v[i]*100,-v[i+1]*100,v[i+2]*100),R(0,0,-v[i+3]),Vc(v[i+4],v[i+4],v[i+4])) for i in range(0,len(v),5)],False,True,False); tot+=c
    log('placed',tot)
try:
    if 'mesh' in STEPS: meshes()
    if 'place' in STEPS:
        les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); place(); log('saved',les.save_current_level())
    log('FILL OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
