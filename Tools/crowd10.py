
import unreal as X
EA=X.EditorAssetLibrary; C='/Game/CitySampleCrowd/Character/'; AS=X.get_editor_subsystem(X.EditorActorSubsystem); ML=X.MaterialEditingLibrary
def put(p,x,y,z=0,yaw=0,lab='TMPCAR_P'):
    m=EA.load_asset(p)
    if isinstance(m,X.SkeletalMesh): a=AS.spawn_actor_from_class(X.SkeletalMeshActor,X.Vector(x,y,z),X.Rotator(0,0,yaw)); c=a.skeletal_mesh_component; c.set_skeletal_mesh_asset(m); c.set_forced_lod(1)
    else: a=AS.spawn_actor_from_class(X.StaticMeshActor,X.Vector(x,y,z),X.Rotator(0,0,yaw)); c=a.static_mesh_component; c.set_static_mesh(m)
    a.set_actor_label(lab); a.set_folder_path('TMP'); return c
def test(x,y,z):
    M=C+'Male/NormalWeight/Meshes/m_tal_nrw_'; F=C+'Female/NormalWeight/Meshes/f_tal_nrw_'
    put(M+'body',x,y,z); put(M+'body',x+120,y,z); 
    for i,(t,b,s) in enumerate((('buttonOpen_blazer','jeans','oxfords'),('crewneck','jeansLong','loafers'),('buttonDown_tie','slacks_belt','oxfords'))):
        X0=x+240+i*110
        for k in(t,b,s): put(M+k,X0,y,z)
        put(M+'body',X0,y,z); put(C+'Male/m_00%d/Face/m_00%d_nrw_FaceMesh'%(i+1,i+1),X0,y,z)
    for i,(t,b,s) in enumerate((('scoopneck_croppedJacket','jeans','dressFlats'),('turtleneck','skirt','loafers'))):
        X0=x+570+i*110
        for k in(t,b,s): put(F+k,X0,y,z)
        put(F+'body',X0,y,z); put(C+'Female/f_00%d/Face/f_00%d_nrw_FaceMesh'%(i+1,i+1),X0,y,z)
    out=[]
    for p in('Male/m_001/Hair/Hair/Hair_S_AfroFade','Male/m_001/Hair/Hair/Hair_S_AfroFade_CardsMesh_Group0_LOD0','Male/m_001/Hair/Helmets/Hair_S_AfroFade_Helmet_LOD5','Male/m_004/Hair/Hair/Hair_S_BuzzCut'):
        h=EA.load_asset(C+p); out.append((p,h.get_class().get_name(),[ (q.min.to_tuple(),q.max.to_tuple()) for q in ([h.get_bounding_box()] if hasattr(h,'get_bounding_box') else [])],[s.material_interface.get_name() if s.material_interface else None for s in h.static_materials] if hasattr(h,'static_materials') else ''))
    for n in('m_tal_nrw_body','m_tal_nrw_base','m_tal_nrw_buttonOpen_blazer'):
        m=EA.load_asset(C+'Male/NormalWeight/Meshes/'+n); b=m.get_bounds(); out.append((n,b.origin.to_tuple(),b.box_extent.to_tuple(),m.skeleton.get_path_name()))
    return out
def params(p):
    m=EA.load_asset(p); return [p.split('/')[-1],m.get_class().get_name(),'S',[(str(q),round(ML.get_material_instance_scalar_parameter_value(m,q),3)) for q in ML.get_scalar_parameter_names(m)],'V',[(str(q),tuple(round(w,3) for w in ML.get_material_instance_vector_parameter_value(m,q).to_tuple())) for q in ML.get_vector_parameter_names(m)],'T',[(str(q),(ML.get_material_instance_texture_parameter_value(m,q) or m).get_name()) for q in ML.get_texture_parameter_names(m)]]

def skin(x,y,z):
    n=0
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('TMPCAR_'): AS.destroy_actor(a)
    for j,(v) in enumerate((.2,.5,.8)):
        for i,u in enumerate((.1,.3,.5,.7,.9)):
            c=put(C+'Male/m_002/Face/m_002_nrw_FaceMesh',x+i*45,y,z+j*45-140)
            for k in range(c.get_num_materials()):
                m=c.create_dynamic_material_instance(k)
                if 'Head' in c.get_editor_property('skeletal_mesh_asset').materials[k].material_interface.get_name(): m.set_scalar_parameter_value('SourceU',u); m.set_scalar_parameter_value('SourceV',v)
    out=[]
    for s in('Male/m_00%d','Female/f_00%d'):
        for i in range(1,7):
            m=EA.load_asset(C+s%i+'/Materials/M_HeadSynthesized'); g=lambda q:round(ML.get_material_instance_scalar_parameter_value(m,q),2); t=lambda q:ML.get_material_instance_texture_parameter_value(m,q).get_name()
            out.append((s%i,g('AtlasSelector'),g('SourceU'),g('SourceV'),t('Color_MAIN'),t('HairAttributeMap'),t('BeardAttributeMap'),t('EyebrowsAttributeMap'),g('HairMelanin')))
    f=EA.load_asset(C+'Male/m_001/Face/m_001_nrw_FaceMesh'); 
    return out

HL=r"""struct Z{ float h(float3 p){p=frac(p*.3183099+.1);p*=17;return frac(p.x*p.y*p.z*(p.x+p.y+p.z));}
float n(float3 x){float3 i=floor(x),f=frac(x);f=f*f*(3-2*f);return lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+float3(1,1,1)),f.x),f.y),f.z);} }; Z z;
float3 q=P+float3(S*31.7,S*17.3,S*23.1)+200; float n1=z.n(q*.31),n2=z.n(q*.87),n3=z.n(q*2.6),nn=n1*.5+n2*.3+n3*.2;
float3 d=P-M; float mo=smoothstep(5.2,1.6,length(d*float3(.85,.5,1.05))+(nn-.5)*7);
float down=saturate(-d.z/(26+26*frac(S*5.3))); float col=z.n(float3(P.x*.85+S*91,S*37,P.z*.045)); float dr=(d.z<.5&&d.y>-10)?smoothstep(.50,.66,col+(1-down)*.30-abs(d.x)/(6+9*down)*.42-down*down*.35):0;
float bt=0,fl=0; float4 Q[2]={A,B};
for(int i=0;i<2;i++){ float R=max(.01,Q[i].w); float3 e=P-Q[i].xyz; float r=length(e)+(nn-.5)*R*1.5; fl=max(fl,smoothstep(R*.62,R*.36,r)); bt=max(bt,smoothstep(R*1.75,R*.7,r)); float g=saturate(-e.z/(R*7)); if(e.z<0) bt=max(bt,smoothstep(.52,.70,z.n(float3((P.x+P.y)*.8+S*51,i*9.,P.z*.05))+(1-g)*.28-length(e.xy)/(R*1.6)*.45-g*g*.4)); }
float sp=smoothstep(.70,.77,z.n(q*1.45)*.62+z.n(q*.12+9)*.52-(1-G)*.3);
sp*=lerp(1.,.30*step(.5,z.n(q*.5)),K); float bl=saturate(max(max(mo,dr),max(bt,sp*.85)))*step(.01,G);
float ve=(1-smoothstep(0,.13,abs(z.n(q*.42+n2*1.2)*2-1)))*smoothstep(.40,.62,n1)*K; float pa=K*(.07+.13*n1); float gr=(1-K)*smoothstep(.42,.75,nn)*.55*step(.01,G);
float3 c=lerp(float3(.17,.185,.15),float3(.030,.018,.045),ve*.85); c=lerp(c,float3(.032,.026,.019),1-K); float a=1-(1-pa)*(1-ve*.42)*(1-gr);
float hc=saturate(max(X.r*Q1*.95,X.g*Q2*.62)); c=lerp(c,H*(.55+X.b*1.1),saturate(hc/max(.001,1-(1-a)*(1-hc)))); a=1-(1-a)*(1-hc);
float3 bc=lerp(float3(.115,.0045,.0035),float3(.020,.0016,.0014),saturate(n2*1.5-.25)); bc=lerp(bc,lerp(float3(.20,.022,.014),float3(.05,.004,.004),n3),fl);
float ab=bl*.95; float o=1-(1-a)*(1-ab); return float4(lerp(c,bc,saturate(ab/max(.001,o))),o);"""
def blight():
    p='/Game/Birkun/People/M_BK_Blight'
    AT=X.AssetToolsHelpers.get_asset_tools()
    if EA.does_asset_exist(p): EA.delete_asset(p)
    m=AT.create_asset('M_BK_Blight','/Game/Birkun/People',X.Material,X.MaterialFactoryNew()); E=lambda c,x,y:ML.create_material_expression(m,c,x,y)
    m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE)
    pre=E(X.MaterialExpressionPreSkinnedPosition,-1300,0); vi=E(X.MaterialExpressionVertexInterpolator,-1100,0); ML.connect_material_expressions(pre,'',vi,'')
    def sp(n,v,y): s=E(X.MaterialExpressionScalarParameter,-1000,y); s.set_editor_property('parameter_name',n); s.set_editor_property('default_value',v); return s
    def vp(n,v,y): s=E(X.MaterialExpressionVectorParameter,-1000,y); s.set_editor_property('parameter_name',n); s.set_editor_property('default_value',X.LinearColor(*v)); return s
    c=E(X.MaterialExpressionCustom,-500,0); AT2=X.AssetImportTask(); AT2.filename='D:/Birkun/Tools/v10/T_Scalp.png'; AT2.destination_path='/Game/Birkun/People'; AT2.destination_name='T_Scalp'; AT2.automated=True; AT2.replace_existing=True; AT.import_asset_tasks([AT2]); tx=EA.load_asset('/Game/Birkun/People/T_Scalp'); tx.set_editor_property('srgb',False); tx.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_MASKS); tx.set_editor_property('virtual_texture_streaming',False); EA.save_loaded_asset(tx)
    ts=E(X.MaterialExpressionTextureSampleParameter2D,-1000,950); ts.set_editor_property('parameter_name','Scalp'); ts.set_editor_property('texture',tx); ts.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_MASKS)
    ins=[('X',ts,'RGB'),('H',vp('HairColor',(.01,.009,.008,1),1100),''),('Q1',sp('Cut',0,1200),''),('Q2',sp('Beard',0,1300),''),('P',vi,''),('S',sp('Seed',.37,150),''),('M',vp('Mouth',(0,14,165,0),250),''),('A',vp('BiteA',(9,2,150,6),400),'RGBA'),('B',vp('BiteB',(-20,10,120,8),550),'RGBA'),('K',sp('Skin',1,700),''),('G',sp('Gore',1,800),'')]
    L=[]
    for n,_,_ in ins: i=X.CustomInput(); i.set_editor_property('input_name',n); L.append(i)
    c.set_editor_property('inputs',L); c.set_editor_property('code',HL); c.set_editor_property('output_type',X.CustomMaterialOutputType.CMOT_FLOAT4)
    for n,s,o in ins:
        if not ML.connect_material_expressions(s,o,c,n):
            r=ML.connect_material_expressions(s,'',c,n); print('link',n,o,r)
    k=E(X.MaterialExpressionComponentMask,-250,0); [k.set_editor_property(q,v) for q,v in(('r',True),('g',True),('b',True),('a',False))]; ML.connect_material_expressions(c,'',k,''); ML.connect_material_property(k,'',X.MaterialProperty.MP_BASE_COLOR)
    a=E(X.MaterialExpressionComponentMask,-250,150); [a.set_editor_property(q,v) for q,v in(('r',False),('g',False),('b',False),('a',True))]; ML.connect_material_expressions(c,'',a,''); ML.connect_material_property(a,'',X.MaterialProperty.MP_OPACITY)
    r=E(X.MaterialExpressionScalarParameter,-250,300); r.set_editor_property('parameter_name','Rough'); r.set_editor_property('default_value',.42); ML.connect_material_property(r,'',X.MaterialProperty.MP_ROUGHNESS)
    for u in(X.MaterialUsage.MATUSAGE_SKELETAL_MESH,): ML.set_material_usage(m,u)
    ML.recompile_material(m); EA.save_loaded_asset(m); return [str(q) for q in ML.get_material_errors(m)] if hasattr(ML,'get_material_errors') else 'ok'
def facts():
    out=[]
    for g in('Male/m_002/Face/m_002_nrw_FaceMesh','Female/f_002/Face/f_002_nrw_FaceMesh'):
        c=put(C+g,2300,-31900,5)
        for b in('head','neck_01','FACIAL_C_Jaw','FACIAL_C_MouthUpper','FACIAL_C_LipLower','FACIAL_L_Eye','FACIAL_C_LipUpper','upperarm_l'):
            out.append((g[-14:],b,c.get_bone_index(b),[round(q-w,1) for q,w in zip(c.get_socket_location(b).to_tuple(),(2300,-31900,5))]))
        out.append(('num',c.get_num_bones()))
    c=put(C+'Male/NormalWeight/Meshes/m_tal_nrw_body',2300,-31900,5); out.append(('body',c.get_num_bones(),[str(c.get_bone_name(i)) for i in range(c.get_num_bones())][:130]))
    m=EA.load_asset(C+'Shared/Materials/MetaHuman/HairCards/MI_Hair_Cards_M_SideSweptFringe'); out.append(params(C+'Shared/Materials/MetaHuman/HairCards/MI_Hair_Cards_M_SideSweptFringe'))
    return out

def nothing():
    p='/Game/Birkun/People/M_BK_Nothing'
    if EA.does_asset_exist(p): return 'have'
    m=X.AssetToolsHelpers.get_asset_tools().create_asset('M_BK_Nothing','/Game/Birkun/People',X.Material,X.MaterialFactoryNew()); m.set_editor_property('blend_mode',X.BlendMode.BLEND_MASKED); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT)
    k=ML.create_material_expression(m,X.MaterialExpressionConstant,-200,0); k.set_editor_property('r',0.); ML.connect_material_property(k,'',X.MaterialProperty.MP_OPACITY_MASK); ML.set_material_usage(m,X.MaterialUsage.MATUSAGE_SKELETAL_MESH); ML.recompile_material(m); EA.save_loaded_asset(m); return 'ok'
def corpses(n=90):
    import json,math,ue_v9c
    J=json.load(open('D:/Birkun/Tools/v10/street/streets.json')); R=json.load(open('D:/Birkun/Tools/v10/route.json')); k=0
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('BODY_'): AS.destroy_actor(a)
    pts=R if isinstance(R,list) else R.get('route',[])+R.get('route2',[]) 
    near=lambda b: min((math.hypot(b[0]-q[0],b[1]-q[1]) for q in pts),default=1e9)
    L=sorted(((near(b),b) for b in J['body']),key=lambda q:q[0]); step=max(1,len([q for q in L if q[0]<55])//n)
    for d,b in [q for q in L if q[0]<55][::step][:n]:
        z=ue_v9c.ground(b[0]*100,-b[1]*100)
        if z is None or z>60: continue
        a=AS.spawn_actor_from_class(X.BKCorpse,X.Vector(b[0]*100,-b[1]*100,z),X.Rotator(0,0,-math.degrees(b[2]))); a.set_actor_label('BODY_%03d'%k); a.set_folder_path('City/Bodies'); a.set_editor_property('seed',k+1); k+=1
    return k,len(L),str(R)[:200]
def clear():
    n=0
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('TMPCAR_'): AS.destroy_actor(a); n+=1
    return n

def blood(n=480):
    import json,math,random,ue_v9c,ue_v10
    J=json.load(open('D:/Birkun/Tools/v10/street/streets.json')); R=json.load(open('D:/Birkun/Tools/v10/route.json')); pts=R if isinstance(R,list) else R.get('route',[])+R.get('route2',[]); r=random.Random(5); k=0
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('BLD_'): AS.destroy_actor(a)
    near=lambda x,y: min((math.hypot(x-q[0],y-q[1]) for q in pts),default=1e9)
    L=[b for b in J['blood'] if near(b[1],b[2])<60]; r.shuffle(L); L=L[:n]
    for t,x,y,a,s in L:
        z=ue_v9c.ground(x*100,-y*100)
        if z is None or z>60: continue
        ue_v10.decal(('Pool' if t=='pool' else 'Smear' if t=='smear' and r.random()<.25 else 'Splat_%d'%r.randrange(3)),x*100,-y*100,z,-math.degrees(a),s*(95 if t=='pool' else 120 if t=='smear' else 85),'BLD_%03d'%k); k+=1
    return k,len(J['blood'])

def hairtest(x,y,z):
    import unreal as X
    H=C+'Shared/Textures/Hair/'; f=C+'Male/m_002/Face/m_002_nrw_FaceMesh'; base=EA.load_asset(C+'Male/m_002/Materials/M_HeadSynthesized'); tex=EA.load_asset(H+'Hair_S_BuzzCut_baked/Hair_S_BuzzCut_baked')
    p='/Game/Birkun/People/Tmp_Head'
    if EA.does_asset_exist(p): EA.delete_asset(p)
    mi=X.AssetToolsHelpers.get_asset_tools().create_asset('Tmp_Head','/Game/Birkun/People',X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(mi,base); ML.set_material_instance_texture_parameter_value(mi,'HairAttributeMap',tex); ML.update_material_instance(mi)
    for i in range(4):
        c=put(f,x+i*45,y,z); c.set_forced_lod(1)
        if i==1: m=c.create_dynamic_material_instance(0); m.set_texture_parameter_value('HairAttributeMap',tex)
        if i==2: c.set_material(0,mi)
        if i==3: m=c.create_dynamic_material_instance(0,mi); m.set_scalar_parameter_value('HairMelanin',.95); m.set_scalar_parameter_value('BakedGroomTexturesBlendSeed',0.)
