
import unreal as X,importlib,ue_v10,crowd10
EA=X.EditorAssetLibrary; ML=X.MaterialEditingLibrary; AS=crowd10.AS
def polish():
    out=[]
    d=[a for a in AS.get_all_level_actors() if isinstance(a,X.BKDirector)][0]
    d.set_editor_property('menu_view',X.Transform(X.Vector(2250,-2300,175),X.Rotator(roll=0,pitch=-3,yaw=80),X.Vector(1,1,1)))
    for n,c in(('DB_Card',(.17,.115,.066)),('DB_Brick',(.15,.058,.038)),('DB_Paper',(.36,.35,.32))):
        m=EA.load_asset('/Game/Birkun/Street/Mat/'+n); ML.set_material_instance_vector_parameter_value(m,'Color',X.LinearColor(*c,1)); EA.save_loaded_asset(m)
    for a in AS.get_all_level_actors():
        if a.get_class().get_name()=='PostProcessVolume':
            s=a.settings
            for k,v in dict(auto_exposure_bias=1.55,color_contrast=X.Vector4(1.06,1.06,1.06,1),auto_exposure_min_brightness=.15).items(): s.set_editor_property('override_'+k,True); s.set_editor_property(k,v)
            a.set_editor_property('settings',s); out.append('pp')
    m=EA.load_asset('/Game/Birkun/Fx/M_Blood')
    r=ML.get_material_property_input_node(m,X.MaterialProperty.MP_OPACITY); out.append((r.get_class().get_name(),r.get_editor_property('code')))
    tc=ML.create_material_expression(m,X.MaterialExpressionTextureCoordinate,-900,900); c=ML.create_material_expression(m,X.MaterialExpressionCustom,-100,900); L=[]
    for q in('O','UV'): i=X.CustomInput(); i.set_editor_property('input_name',q); L.append(i)
    c.set_editor_property('inputs',L); c.set_editor_property('output_type',X.CustomMaterialOutputType.CMOT_FLOAT1); c.set_editor_property('code','float2 d=(.5-abs(UV-.5)); float n=frac(sin(dot(floor(UV*90),float2(12.9,78.2)))*43758.5)*.05; return O*smoothstep(0,.16,min(d.x,d.y)-n+.02);')
    ML.connect_material_expressions(r,'',c,'O'); ML.connect_material_expressions(tc,'',c,'UV'); ML.connect_material_property(c,'',X.MaterialProperty.MP_OPACITY); ML.recompile_material(m); EA.save_loaded_asset(m)
    reg=X.AssetRegistryHelpers.get_asset_registry(); 
    for a in reg.get_assets_by_path('/Game/Birkun',True):
        n=str(a.asset_name)
        if ('rass' in n or 'awn' in n): out.append((str(a.package_name),str(a.asset_class_path.asset_name)))
    return out

def props2():
    import bk_mats,bk_city,glob,os
    D='/Game/Birkun/Props/P2'; out=[]
    for f in glob.glob(r'D:\Birkun\Assets\Export\v10\ph2\*.fbx'):
        k=os.path.basename(f)[6:-4]; M={n:ue_v10.scan_inst(n,D) for n in ue_v10.scan_tex(k,D)}
        for p in bk_city.fbx(f,D):
            m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,n:M.get(s.split('.')[0]) or list(M.values())[0]); bk_city.nanite(m,k not in('plastic_bottle_gallon',))
            if bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
            b=m.get_bounding_box(); out.append((m.get_name(),[round(q) for q in b.min.to_tuple()],[round(q) for q in b.max.to_tuple()],list(M)))
    EA.save_directory(D); return out
def room():
    import bk_mats,random,math
    A=EA.load_asset('/Game/Birkun/City2/Mat/M_BK_In') if EA.does_asset_exist('/Game/Birkun/City2/Mat/M_BK_In') else None
    if not A: import ue_city2; A=EA.load_asset(ue_city2.MP+'/M_BK_In')
    I=lambda n,k,s,t: bk_mats.inst(n,A,{'A':k},s,{'Tint':t},'/Game/Birkun/Materials')
    fl=I('MR_Floor','concrete_floor_worn_001',dict(Tile=2.4,Grey=.35,AvgLum=.45,RoughScale=.9),(.62,.58,.52)); wl=I('MR_Wall','plastered_wall_04',dict(Tile=2.6,Grey=.3,AvgLum=.55),(.62,.62,.54)); ct=I('MR_Tile','rectangular_facade_tiles_02',dict(Tile=1.3,Grey=.8,AvgLum=.5,RoughScale=.6),(.52,.55,.50)); up=I('MR_Ceil','white_plaster_rough_01',dict(Tile=3.,Grey=.6,AvgLum=.6),(.5,.49,.45))
    n=0
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        if l.startswith('BK_Safe_'):
            c=a.static_mesh_component
            for i,m in((0,fl),(1,wl),(3,up),(4,ct)): c.set_material(i,m)
            n+=1; print(l,[q.get_name() if q else None for q in c.get_materials()])
        if l.startswith('SafeLight'):
            q=a.point_light_component; q.set_editor_property('use_temperature',True); q.set_editor_property('temperature',4700.); q.set_light_color(X.LinearColor(1,.96,.88,1)); print(l,q.get_editor_property('intensity'),q.get_editor_property('intensity_units')); q.set_intensity(q.get_editor_property('intensity')*(.55 if not a.actor_has_tag('dim') else 1)); a.tags=list(a.tags)+['dim']
    return n
def dress_room():
    import random,math,ue_v10
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('ROOM_'): AS.destroy_actor(a)
    r=random.Random(8); P='/Game/Birkun/Props/P2/SM_P2_'; H='/Game/Birkun/Props/Mesh/SM_PH_'; k=0
    def put(p,x,y,yaw,z=None,s=1.):
        nonlocal k
        m=EA.load_asset(p)
        if not m: print('no',p); return
        if z is None: z=12
        a=AS.spawn_actor_from_class(X.StaticMeshActor,X.Vector(x,y,z-m.get_bounding_box().min.z*s),X.Rotator(0,0,yaw)); a.static_mesh_component.set_static_mesh(m); a.set_actor_scale3d(X.Vector(s,s,s)); a.set_actor_label('ROOM_%02d'%k); a.set_folder_path('Gameplay/Room'); k+=1
    B=P+'cardboard_box_01'
    for x,y,w,z in((2245,-35120,12,12),(2252,-35118,-8,54),(2290,-35105,35,12),(2742,-34945,70,12),(2700,-34905,15,12),(2255,-35345,5,12)): put(B,x,y,w,z)
    for x,y,w in((2330,-35540,20),(2349,-35548,80),(2320,-35522,140)): put(P+'plastic_bottle_gallon',x,y,w)
    put(P+'metal_trash_can',2760,-34985,30); put(P+'wheelchair_01',2300,-34930,215); put(H+'Tyre',2262,-35205,0)
    for t,x,y,a,s in(('Smear',2480,-35010,95,90),('Splat_1',2560,-35120,40,60),('Pool',2310,-34960,0,48),('Splat_0',2650,-35400,10,45)): ue_v10.decal(t,x,y,12,a,s,'BLD_R%d'%k); k+=1
    return k
