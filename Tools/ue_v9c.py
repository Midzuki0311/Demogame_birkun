import unreal,json,math,random,time
import bk_mats,bk_city,ue_city2 as c2
from bk_mats import X,EA
AS=bk_city.AS; DP='/Game/Birkun/Street'; DM=DP+'/Mat'; T='D:\\Birkun\\Tools\\v9\\street\\'
def world(): return X.get_editor_subsystem(X.UnrealEditorSubsystem).get_editor_world()
def debris():
    A,S,G=EA.load_asset(c2.MP+'/M_BK_In'),EA.load_asset(c2.MP+'/M_BK_Solid'),EA.load_asset(c2.MP+'/M_BK_GlassIn'); I=lambda n,k,s,t: bk_mats.inst(n,A,{'A':k},s,{'Tint':t},DM); q=lambda n,s,v,g=None: bk_mats.inst(n,S,None,s,dict(Color=v,**({'GlowCol':g} if g else {})),DM)
    M=dict(DB_Conc=I('DB_Conc','brushed_concrete',dict(Tile=1.3,Grey=.7,AvgLum=.5),(.36,.34,.31)),DB_Conc2=I('DB_Conc2','concrete_floor_worn_001',dict(Tile=1.1,Grey=.6,AvgLum=.45),(.27,.255,.235)),DB_Rock=I('DB_Rock','concrete_floor_worn_001',dict(Tile=.9,Grey=.8,AvgLum=.42,Contrast=1.5),(.24,.22,.19)),DB_Marble=I('DB_Marble','granite_tile_03',dict(Tile=1.6,Grey=.8,AvgLum=.45,RoughScale=.7),(.46,.43,.38)),DB_Brick=q('DB_Brick',dict(Rough=.9),(.27,.085,.045)),DB_Rust=q('DB_Rust',dict(Rough=.85,Metal=.3),(.10,.042,.018)),DB_Paper=q('DB_Paper',dict(Rough=.8),(.50,.48,.43)),DB_Card=q('DB_Card',dict(Rough=.85),(.28,.17,.085)),DB_Plastic=q('DB_Plastic',dict(Rough=.2),(.20,.30,.34)),DB_Can=q('DB_Can',dict(Rough=.3,Metal=.7),(.40,.06,.05)),DB_Glass=q('DB_Glass',dict(Rough=.06),(.16,.24,.21)),DB_Green=I('DB_Green','beige_wall_001',dict(Tile=2,Grey=1,AvgLum=.6),(.035,.13,.055)),DB_Black=q('DB_Black',dict(Rough=.5),(.012,.012,.014)),DB_Steel=q('DB_Steel',dict(Rough=.42,Metal=.8),(.24,.25,.26)),DB_LampR=q('DB_LampR',dict(Rough=.3,Glow=3),(.4,.02,.01),(1,.05,.02)),DB_LampY=q('DB_LampY',dict(Rough=.3),(.16,.10,.01)),DB_LampG=q('DB_LampG',dict(Rough=.3),(.01,.10,.04)),DB_Blue=q('DB_Blue',dict(Rough=.35,Glow=.5),(.02,.09,.32),(.03,.14,.6)),DB_LED=q('DB_LED',dict(Glow=9),(.8,.8,.8),(.9,.95,1)),DB_Wood=I('DB_Wood','weathered_planks',dict(Tile=1.2,Grey=.5,AvgLum=.35),(.30,.18,.10)),DB_GlassT=G); miss=set()
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\v9\debris.fbx',DP):
        m=EA.load_asset(p.split('.')[0]); n=m.get_name()
        def f(s,k):
            a=M.get(s.split('.')[0]); 
            if not a: miss.add(s)
            return a
        bk_city.slots(m,f); bk_city.nanite(m,not any(k in n for k in('BusStop','Metro')))
        if any(k in n for k in('BusStop','Metro','Rubble','Dumpster','Signal','Rock')): m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EA.save_directory(DP); print('debris, missing',miss)
CULL={'DB_Litter':7000,'DB_Rock':14000,'DB_Rubble':25000,'PH_TrashBag':9000,'CAR_':110000,'CW_':110000,'DB_':60000,'StreetLamp':90000,'ST_':250000}
def ground(x,y):
    h=X.SystemLibrary.line_trace_single(world(),X.Vector(x,y,240),X.Vector(x,y,-300),X.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],X.DrawDebugTrace.NONE,True)
    if not h: return None
    d=h.to_tuple(); return d[4].z if d[0] else None
def streets():
    for a in AS.get_all_level_actors():
        if a.get_actor_label()=='CityProps':
            for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
                if c.static_mesh and c.static_mesh.get_name()=='SM_Car': c.clear_instances()
    c2.kill(('CityStreets','DRV_','MET_')); I=bk_city.read(T+'streets.bin'); h=bk_city.holder('CityStreets','City/Streets'); n=0; none=0; t=time.time()
    P=lambda k:'/Game/Birkun/Cars/SM_CAR_'+k[4:] if k.startswith('CAR_') else '/Game/Birkun/Cars/SM_CAR_Wreck_'+k[3:] if k.startswith('CW_') else '/Game/Birkun/Park/Mesh/SM_PK_Tree_'+k[3:] if k.startswith('ST_') else DP+'/SM_'+k if k.startswith('DB_') else '/Game/Birkun/Props/Mesh/SM_'+k
    Z={}
    for k,rows in I.items():
        out=[]
        for q in rows:
            z=ground(q[0],q[1])
            if z is None or z>60: none+=1; continue
            out.append((q[0],q[1],z+q[2]+(-6*q[4] if 'Rock' in k else 0),*q[3:]))
        Z[k]=out
    for k,rows in Z.items():
        m=EA.load_asset(P(k)); cu=next(v for a,v in CULL.items() if k.startswith(a)); hard=k.startswith(('CAR_','CW_','DB_Rubble','DB_Dumpster','DB_Bus','DB_Signal')) 
        c=bk_city.ism(h,k,m,rows,2,coll=hard,cull=cu,shadow='Litter' not in k,df=False); n+=len(rows)
        if k.startswith(('ST_','CAR_','CW_')):
            try: c.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
            except Exception as e: print(e)
    print('streets',n,'skipped',none,round(time.time()-t),'s')
    J=json.load(open(T+'streets.json'))
    for i,(x,y,a,body,paint) in enumerate(J['drive']):
        z=ground(x*100,-y*100) or 0; q=AS.spawn_actor_from_class(X.BKCar,X.Vector(x*100,-y*100,z+6),X.Rotator(0,0,-math.degrees(a))); q.set_actor_label('DRV_%02d'%i); q.set_folder_path('City/Drive'); q.set_editor_property('body',int(body)); q.set_editor_property('paint',int(paint))
        try: q.rerun_construction_scripts()
        except Exception: pass
    G=EA.load_asset(DP+'/SM_DB_Metro'); done=set()
    for nm,x,y,a,c in J['metro']:
        if nm=="Gafur G'ulom": continue
        z=ground(x*100,-y*100) or 0; q=AS.spawn_actor_from_class(X.BKMetro,X.Vector(x*100,-y*100,z),X.Rotator(0,0,-math.degrees(a))); q.set_actor_label('MET_'+nm); q.set_folder_path('City/Metro'); q.set_editor_property('station',nm); q.set_editor_property('line',X.LinearColor(*c,1)); q.get_component_by_class(X.StaticMeshComponent).set_editor_property('static_mesh',G)
    print('drive',len(J['drive']),'metro',len(J['metro']))
def pickups():
    K=X.BKItemKind; c2.kill(('PCK_',)); L=[]; old=[a for a in AS.get_all_level_actors() if 'Pickup' in a.get_class().get_name() and not isinstance(a,X.BKPickup)]; r=random.Random(3)
    kinds=[K.CARBINE,K.SHOTGUN,K.AMMO,K.MEDKIT,K.RIFLE,K.GRENADE,K.AMMO,K.SMG,K.MEDKIT,K.LAUNCHER]
    for i,a in enumerate(old): L.append((a.get_actor_location(),kinds[i%len(kinds)]))
    for a in old: AS.destroy_actor(a)
    J=json.load(open(T+'pickups.json'))
    for x,y,z,k in J: L.append((X.Vector(x*100,-y*100,z*100),getattr(K,k)))
    for i,(p,k) in enumerate(L):
        q=AS.spawn_actor_from_class(X.BKPickup,p+X.Vector(0,0,25),X.Rotator(0,0,r.uniform(0,360))); q.set_actor_label('PCK_%03d'%i); q.set_folder_path('Gameplay/Pickups'); q.set_editor_property('item',k)
        try: q.rerun_construction_scripts()
        except Exception: pass
    print('pickups',len(L),'old',len(old))
