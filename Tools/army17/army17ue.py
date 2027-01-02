# the army in the engine: pictures, materials, models, sounds
import unreal as X,zipfile,os,traceback
out=open(r'D:\Birkun\Tools\v13\army17ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush()); EA=X.EditorAssetLibrary; ML=X.MaterialEditingLibrary; P='/Game/Birkun/Army'; AT=X.AssetToolsHelpers.get_asset_tools()
try:
    D='D:\\Birkun\\Assets\\Army17'; os.makedirs(D,exist_ok=True); zipfile.ZipFile(r'D:\Birkun\Tools\v13\army17a.zip').extractall(D); T=[]; W=[f for f in os.listdir(D)]
    for f in W:
        t=X.AssetImportTask(); t.filename=D+'\\'+f; t.destination_path=P if f.endswith('.png') else '/Game/Birkun/Sound'; t.automated=True; t.replace_existing=True; t.save=False; T.append(t)
    AT.import_asset_tasks(T); EA.load_asset('/Game/Birkun/Sound/S_Heli').set_editor_property('looping',True)
    for f in W:
        if f.endswith('.wav'): EA.save_asset('/Game/Birkun/Sound/'+f[:-4])
    def tex(n,srgb,comp):
        t=EA.load_asset(P+'/'+n); t.set_editor_property('srgb',srgb); t.set_editor_property('compression_settings',comp); t.set_editor_property('virtual_texture_streaming',False); EA.save_loaded_asset(t); return t
    TC=X.TextureCompressionSettings; camo=tex('T_AR_Camo',True,TC.TC_DEFAULT); clo=tex('T_AR_Cloth_N',False,TC.TC_NORMALMAP); wear=tex('T_AR_Wear',False,TC.TC_MASKS)
    ST=X.MaterialSamplerType; MP=X.MaterialProperty
    def new(n):
        if EA.does_asset_exist(P+'/'+n): 
            m=EA.load_asset(P+'/'+n); ML.delete_all_material_expressions(m); return m
        return AT.create_asset(n,P,X.Material,X.MaterialFactoryNew())
    class G:
        def __init__(s,n): s.m=new(n); s.y=0
        def e(s,c,**k):
            o=ML.create_material_expression(s.m,getattr(X,'MaterialExpression'+c),-900,s.y); s.y+=140
            for a,b in k.items(): o.set_editor_property(a,b)
            return o
        def l(s,a,b,i='',o=''): 
            r=ML.connect_material_expressions(a,o,b,i)
            if not r: log('no link',s.m.get_name(),a.get_class().get_name(),b.get_class().get_name(),i,o)
            return b
        def mul(s,a,b,ao='',bo=''): k=s.e('Multiply'); s.l(a,k,'A',ao); s.l(b,k,'B',bo); return k
        def add(s,a,b,ao='',bo=''): k=s.e('Add'); s.l(a,k,'A',ao); s.l(b,k,'B',bo); return k
        def lerp(s,a,b,c,co='',ao='',bo=''): k=s.e('LinearInterpolate'); s.l(a,k,'A',ao); s.l(b,k,'B',bo); s.l(c,k,'Alpha',co); return k
        def num(s,n,v): return s.e('ScalarParameter',parameter_name=n,default_value=v)
        def con(s,v): return s.e('Constant',r=v)
        def out(s,a,p,o=''):
            if not ML.connect_material_property(a,o,p): log('no out',s.m.get_name(),p)
        def done(s,*use):
            for u in use: ML.set_base_material_usage(s.m,u) if hasattr(ML,'set_base_material_usage') else ML.set_material_usage(s.m,u)
            ML.recompile_material(s.m); EA.save_loaded_asset(s.m); return s.m
    U=X.MaterialUsage
    def cloth(name,soft):
        g=G(name); uv=g.e('TextureCoordinate'); sh=g.num('Shift',0.); uv2=g.add(g.mul(uv,g.num('Tile',3. if soft else 1.5)),sh)
        c=g.e('TextureSampleParameter2D',parameter_name='Camo',texture=camo,sampler_type=ST.SAMPLERTYPE_COLOR); g.l(uv2,c,'UVs'); w=g.e('TextureSampleParameter2D',parameter_name='Wear',texture=wear,sampler_type=ST.SAMPLERTYPE_MASKS); g.l(g.mul(uv,g.num('WearTile',1.3)),w,'UVs')
        v=g.e('Constant3Vector',constant=X.LinearColor(.16,.125,.085,1)); dirt=g.mul(w,g.num('Dirt',.3),'R'); col=g.lerp(g.mul(c,g.num('Light',.62),'RGB'),g.mul(v,g.con(.8)),dirt); g.out(col,MP.MP_BASE_COLOR)
        g.out(g.num('Rough',.92 if soft else .8),MP.MP_ROUGHNESS); g.out(g.con(.25),MP.MP_SPECULAR)
        n=g.e('TextureSampleParameter2D',parameter_name='Weave',texture=clo,sampler_type=ST.SAMPLERTYPE_NORMAL); g.l(g.mul(uv,g.num('WeaveTile',14. if soft else 6.)),n,'UVs')
        if soft:
            f=g.e('TextureSampleParameter2D',parameter_name='Folds',texture=EA.load_asset('/Game/CitySampleCrowd/Character/Male/NormalWeight/Textures/longSleevedTee/T_m_tal_nrw_longSleeve_N'),sampler_type=ST.SAMPLERTYPE_VIRTUAL_NORMAL); g.l(uv,f,'UVs')
            z=g.e('Constant3Vector',constant=X.LinearColor(.6,.6,0,0)); a=g.add(f,g.mul(n,z,'RGB'),'RGB'); nn=g.e('Normalize'); g.l(a,nn,'VectorInput'); g.out(nn,MP.MP_NORMAL)
        else: g.out(n,MP.MP_NORMAL,'RGB')
        return g.done(U.MATUSAGE_SKELETAL_MESH) if soft else g.done(U.MATUSAGE_NANITE,U.MATUSAGE_INSTANCED_STATIC_MESHES)
    cloth('M_AR_Camo',True); M={'AR_Camo':cloth('M_AR_CamoHard',False)}
    g=G('M_AR_Paint'); uv=g.e('TextureCoordinate'); w=g.e('TextureSampleParameter2D',parameter_name='Wear',texture=wear,sampler_type=ST.SAMPLERTYPE_MASKS); g.l(g.mul(uv,g.num('Tile',1.2)),w,'UVs'); C=g.e('VectorParameter',parameter_name='Color',default_value=X.LinearColor(.1,.12,.07,1))
    d=g.lerp(C,g.e('Constant3Vector',constant=X.LinearColor(.13,.105,.075,1)),g.mul(w,g.num('Dirt',.28),'R')); s2=g.lerp(d,g.e('Constant3Vector',constant=X.LinearColor(.35,.35,.34,1)),g.mul(w,g.num('Scratch',.5),'G')); g.out(g.mul(s2,g.add(g.con(.72),g.mul(w,g.con(.56),'B'))),MP.MP_BASE_COLOR); g.out(g.add(g.num('Rough',.6),g.mul(w,g.num('RoughVar',.2),'R')),MP.MP_ROUGHNESS); g.out(g.num('Metal',0.),MP.MP_METALLIC); base=g.done(U.MATUSAGE_NANITE,U.MATUSAGE_INSTANCED_STATIC_MESHES)
    def inst(n,c,r,metal=0.,dirt=.28,scr=.4,rv=.2):
        i=EA.load_asset(P+'/MI_'+n) if EA.does_asset_exist(P+'/MI_'+n) else AT.create_asset('MI_'+n,P,X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(i,base); ML.set_material_instance_vector_parameter_value(i,'Color',X.LinearColor(*c,1))
        for k,v in(('Rough',r),('Metal',metal),('Dirt',dirt),('Scratch',scr),('RoughVar',rv)): ML.set_material_instance_scalar_parameter_value(i,k,v)
        ML.update_material_instance(i); EA.save_loaded_asset(i); M[n]=i
    inst('AR_Green',(.072,.088,.046),.62); inst('AR_Black',(.016,.016,.017),.55,0,.10,.25); inst('AR_Metal',(.36,.37,.38),.38,.9,.20,.3); inst('AR_Rubber',(.018,.018,.018),.86,0,.35,0); inst('AR_Tan',(.185,.145,.085),.9,0,.2,0); inst('AR_Red',(.42,.018,.015),.5,0,.12,.2); inst('AR_White',(.70,.70,.67),.6,0,.15,.1); inst('AR_Canvas',(.095,.105,.062),.93,0,.35,0); inst('AR_Sand',(.30,.245,.16),.95,0,.3,0); inst('AR_Yellow',(.62,.36,.015),.5,0,.22,.5); inst('AR_Glass',(.012,.02,.022),.06,0,.05,0,.1)
    g=G('M_AR_Clear'); g.m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); g.m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); g.out(g.e('Constant3Vector',constant=X.LinearColor(.20,.25,.27,1)),MP.MP_BASE_COLOR); g.out(g.con(.08),MP.MP_ROUGHNESS); g.out(g.con(.5),MP.MP_SPECULAR); g.out(g.num('Alpha',.16),MP.MP_OPACITY); M['AR_Clear']=g.done()
    g=G('M_AR_Lamp'); g.out(g.mul(g.e('VectorParameter',parameter_name='Color',default_value=X.LinearColor(1,.86,.62,1)),g.num('Power',14.)),MP.MP_EMISSIVE_COLOR); g.out(g.con(0),MP.MP_BASE_COLOR); M['AR_Lamp']=g.done(U.MATUSAGE_NANITE,U.MATUSAGE_INSTANCED_STATIC_MESHES)
    g=G('M_AR_Screen'); t=g.e('TextureSampleParameter2D',parameter_name='Picture',texture=camo,sampler_type=ST.SAMPLERTYPE_COLOR); ey=g.e('EyeAdaptationInverse'); one=g.mul(t,g.num('Power',1.15),'RGB')
    if not ML.connect_material_expressions(one,'',ey,'LightValue'): log('eye pins',[str(x) for x in ML.get_material_expression_input_names(ey)]); ML.connect_material_expressions(one,'',ey,ML.get_material_expression_input_names(ey)[0])
    al=ML.get_material_expression_input_names(ey)
    if len(al)>1: ML.connect_material_expressions(g.con(1.),'',ey,al[1])
    g.out(ey,MP.MP_EMISSIVE_COLOR); g.out(g.con(.004),MP.MP_BASE_COLOR); g.out(g.con(.12),MP.MP_ROUGHNESS); M['AR_Screen']=g.done()
    log('materials',sorted(M))
    # models
    t=X.AssetImportTask(); t.filename=r'D:\Birkun\Assets\Export\army17.fbx'; t.destination_path=P; t.automated=True; t.replace_existing=True; t.save=False; o=X.FbxImportUI(); o.set_editor_property('import_mesh',True); o.set_editor_property('import_as_skeletal',False); o.set_editor_property('import_materials',False); o.set_editor_property('import_textures',False); o.set_editor_property('import_animations',False); o.set_editor_property('mesh_type_to_import',X.FBXImportType.FBXIT_STATIC_MESH); q=o.static_mesh_import_data; q.set_editor_property('combine_meshes',False); q.set_editor_property('auto_generate_collision',False); q.set_editor_property('normal_import_method',X.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS); q.set_editor_property('generate_lightmap_u_vs',False); t.options=o; AT.import_asset_tasks([t])
    SM=X.get_editor_subsystem(X.StaticMeshEditorSubsystem); COMPLEX={'Wagon','WagonFull','Tent','SandCorner','LightTower','Barricade','Post','Siren','Table','Supply','Shield'}; NAN={'WagonFull','Tent','SandCorner','Sandbags','LightTower','Barricade','Generator','Supply'}; n=0
    for p in EA.list_assets(P,False):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        k=m.get_name().replace('SM_AR_',''); 
        for i,s in enumerate(m.static_materials):
            z=str(s.material_slot_name); a=M.get(z) or M.get(z.split('.')[0])
            if a: m.set_material(i,a)
            else: log('no material',k,z)
        ns=m.get_editor_property('nanite_settings'); ns.set_editor_property('enabled',k in NAN); SM.set_nanite_settings(m,ns,True); b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if k in COMPLEX else X.CollisionTraceFlag.CTF_USE_DEFAULT)
        if k not in COMPLEX and not SM.get_simple_collision_count(m): SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
        b=m.get_bounding_box(); log(k,m.get_num_triangles(0),[round(v) for v in(b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z)]); EA.save_loaded_asset(m); n+=1
    X.EditorLoadingAndSavingUtils.save_dirty_packages(False,True); log(n,'ARMY OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
