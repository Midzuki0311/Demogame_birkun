import sys,json,os,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v11'); sys.path.insert(1,r'D:\Birkun\Tools')
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,NZ,ML
AS=bk_city.AS; MP='/Game/Birkun/City11/Mat'; GP='/Game/Birkun/City11/Ground'; TP='/Game/Birkun/Park/Mesh'; V=r'D:\Birkun\Tools\v11'
FRESH=not EA.does_asset_exist(GP+'/SM_K11_00')
def log(*a): print('A11',*a); open(V+r'\apply11.txt','a',encoding='utf-8').write(' '.join(map(str,a))+'\n')
def paint():
    g=G('M_BK_Paint',MP) if not EA.does_asset_exist(MP+'/M_BK_Paint') else G('M_BK_Paint',MP); wp=g.e('WorldPosition')
    k=g.custom(NZ+'float2 p=P.xy+2e5; float w=z.n(p/61)*.38+z.n(p/17)*.32+z.n(p/5.3)*.30; float big=z.n(p/830); return saturate((w-(.18+.30*big))*7);',[('P',wp)],1)
    g.out(g.custom('return lerp(float3(.035,.034,.033),float3(.50,.49,.45),K);',[('K',k)]),'BASE_COLOR'); g.out(g.custom('return lerp(.85,.55,K);',[('K',k)],1),'ROUGHNESS'); return g.done()
def mats():
    gr=bk_mats.ground(); I=lambda n,t,s,v: bk_mats.inst(n,gr,t,s,v,MP); M={}
    M['G11_Road']=I('G11_Road',{'A':'asphalt_02','B':'worn_asphalt'},dict(TileA=3.4,TileB=5.2,Mix=.38,Wet=.34,Vary=.32,Rot=-5,Patches=1,Cracks=1),{'Tint':(.74,.75,.80)})
    M['G11_Pave']=I('G11_Pave',{'A':'concrete_pavers_02','B':'rectangular_paving'},dict(TileA=2.4,TileB=2.8,Mix=0,Wet=.27,Vary=.30,Rot=-5),{'Tint':(1.12,1.06,.97)})
    M['G11_Lawn']=I('G11_Lawn',{'A':'grass_ground','B':'leafy_grass'},dict(TileA=2.2,TileB=3,Mix=.36,Wet=.05,Vary=.42),{'Tint':(.36,.52,.21)}); q=EA.load_asset('/Game/Birkun/Park/Mat/MV_Grass'); ML.set_material_instance_vector_parameter_value(q,'C0',X.LinearColor(.085,.185,.030,1)); EA.save_loaded_asset(q); q=EA.load_asset('/Game/Birkun/Park/Mat/MV_Leaf'); ML.set_material_instance_vector_parameter_value(q,'C2',X.LinearColor(.13,.045,.018,1)); EA.save_loaded_asset(q)
    M['G11_Kerb']=I('G11_Kerb',{'A':'brushed_concrete','B':'concrete_wall_008'},dict(TileA=1.5,TileB=2.2,Mix=.3,Wet=.05,Vary=.45,Rot=-5),{'Tint':(1.25,1.22,1.15)}); M['G11_Edge']=M['G11_Kerb']; M['G11_Line']=paint(); log('mats',{k:bool(v) for k,v in M.items()}); return M
def ground(M):
    n=0; P=bk_city.fbx(r'D:\Birkun\Assets\Export\ground11.fbx',GP) if FRESH else EA.list_assets(GP); log('ground import',len(P))
    for p in P:
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        bk_city.slots(m,lambda s,nm:M.get(s.split('.')[0])); bk_city.nanite(m)
        m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); n+=1
    EA.save_directory(GP); log('ground meshes',n)
def trees():
    L=lambda q:EA.load_asset('/Game/Birkun/Park/Mat/'+q); D={k:L(k) for k in('MV_Leaf','MV_Bark','MV_Stake')}
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\trees11.fbx',TP):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        bk_city.slots(m,lambda s,nm:D.get(s.split('.')[0])); s=bk_city.SM.get_nanite_settings(m) if hasattr(bk_city.SM,'get_nanite_settings') else m.get_editor_property('nanite_settings')
        for k,v in(('enabled',True),('shape_preservation',getattr(getattr(X,'NaniteShapePreservation',None),'PRESERVE_AREA',None)),('preserve_area',True)):
            if v is None: continue
            try: s.set_editor_property(k,v); log('nanite',m.get_name(),k)
            except Exception as e: pass
        bk_city.SM.set_nanite_settings(m,s,True); EA.save_loaded_asset(m)
    log('trees ok')
def place():
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l in('PG_SM_PG_Old_Asphalt','PG_SM_PG_Old_Pave','PG_SM_PG_Old_Line','PG_SM_PG_Old_Grass') or l.startswith('G11_'): AS.destroy_actor(a)
    n=0
    for p in EA.list_assets(GP):
        m=EA.load_asset(p)
        if not isinstance(m,X.StaticMesh): continue
        k=m.get_name(); s=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); s.set_actor_label('G11_'+k[3:]); s.set_folder_path('City/Ground'); c=s.static_mesh_component; solid='_G11_' in k
        c.set_collision_profile_name('BlockAll' if solid else 'NoCollision'); c.set_editor_property('can_ever_affect_navigation',solid); n+=1
    log('ground placed',n)
def green():
    I=bk_city.read(V+r'\green.bin'); a=bk_city.holder('CityGreen','City/Ground'); CULL={'Lawn':5200,'Lavender':12000,'Rose':14000,'Mound':20000}
    for k,rows in I.items():
        m=EA.load_asset(TP+'/SM_'+k) if k!='StreetLamp' else EA.load_asset('/Game/Birkun/Props/Mesh/SM_StreetLamp')
        if not m: log('missing',k); continue
        cu=next((v for q,v in CULL.items() if q in k),None); hard=any(q in k for q in('Bench','Bin','Lamp'))
        c=bk_city.ism(a,k,m,rows,2,coll=hard,cull=cu,shadow='Lawn' not in k,df=False)
        try: c.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
        except Exception as e: log(e)
    # simple trunks: walls for people and cars
    b=EA.load_asset('/Engine/BasicShapes/Cylinder'); rows=[]
    for k,rr in I.items():
        w={'PK_Chinar_0':.40,'PK_Chinar_1':.42,'PK_Poplar_0':.32}.get(k,.20 if 'Tree' in k else .5 if 'Thuja' in k else 0)
        if w: rows+=[(r[0],r[1],150,0,w*(r[4] if 'PK_Tree' not in k else r[4]*.6),w*(r[4] if 'PK_Tree' not in k else r[4]*.6),3,0,0) for r in rr]
    c=bk_city.ism(a,'Trunks',b,rows,0,coll=True,shadow=False); c.set_editor_property('hidden_in_game',True); c.set_editor_property('visible',False); log('green',sum(map(len,I.values())),'trunks',len(rows))
def moves():
    J=json.load(open(V+r'\moves.json')); T,R,Ve=X.Transform,X.Rotator,X.Vector; D={(a,b,c):r for a,b,c,r in J['I']}; n=0
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        if l in J['P']: q=J['P'][l]; p=a.get_actor_location(); a.set_actor_location(Ve(q[0],q[1],p.z),False,False); n+=1
        for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
            r=D.get((l,c.get_name(),c.static_mesh.get_name() if c.static_mesh else ''))
            if not r: continue
            for i,x,y in r:
                t=c.get_instance_transform(i,True)
                if x is None: t.scale3d=Ve(.001,.001,.001); t.translation=Ve(t.translation.x,t.translation.y,-5000)
                else: t.translation=Ve(x,y,t.translation.z)
                c.update_instance_transform(i,t,True,False,True); n+=1
    log('moved',n)
def look():
    for a in AS.get_all_level_actors():
        if a.get_class().get_name()=='PostProcessVolume':
            s=a.settings; V4=X.Vector4
            for k,v in dict(auto_exposure_bias=1.35,auto_exposure_min_brightness=.16,color_saturation=V4(.95,.95,.95,1),color_contrast=V4(1.06,1.06,1.06,1),vignette_intensity=.34,film_toe=.55,local_exposure_shadow_contrast_scale=.72,local_exposure_highlight_contrast_scale=.80,local_exposure_detail_strength=1.12,film_grain_intensity=.14,scene_fringe_intensity=.10,ambient_occlusion_intensity=.8,lumen_scene_lighting_quality=1.0,lumen_final_gather_quality=1.5,lumen_reflection_quality=1.2).items():
                try: s.set_editor_property('override_'+k,True); s.set_editor_property(k,v)
                except Exception as e: log('pp',k,str(e)[:80])
            a.set_editor_property('settings',s)
def main():
    les=X.get_editor_subsystem(X.LevelEditorSubsystem); S=open(V+r'\steps.txt').read().split(); M=mats() if 'mats' in S else {}
    if 'ground' in S: ground(M)
    if 'trees' in S: trees()
    les.load_level('/Game/Birkun/Maps/L_TashkentCity')
    for k,f in(('place',place),('green',green),('moves',moves),('look',look)):
        if k in S: f()
    log('save',les.save_current_level()); log('APPLY11 OK')
if __name__=='__main__':
    open(V+r'\apply11.txt','w').close()
    try: main()
    except Exception: log(traceback.format_exc())
    X.SystemLibrary.quit_editor()
