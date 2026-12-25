import unreal,json,math,os,glob,random
import bk_mats,bk_city,ue_city2 as c2
from bk_mats import G,X,EA,AT,ML,NZ
AS=bk_city.AS; FX='/Game/Birkun/Fx'; SN='/Game/Birkun/Sound'; V='D:\\Birkun\\Tools\\v10\\'; V_=X.Vector
def world(): return X.get_editor_subsystem(X.UnrealEditorSubsystem).get_editor_world()
def blend():
    N=[k for k in dir(X.BlendMode) if k.isupper()]; print(N)
    for w in('GREY','GRAY','COLORED_TRANS','COLOR_TRANS','ALPHA_COMPOSITE'):
        for k in N:
            if w in k and 'ONLY' not in k: print('blend',k); return getattr(X.BlendMode,k)
def fx():
    bk_mats.imp([(f,os.path.basename(f)[:-4]) for f in glob.glob(V+r'tex\*.png')],FX)
    g=G('M_Blood',FX); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('material_domain',X.MaterialDomain.MD_DEFERRED_DECAL)
    D=g.tex('Tex',FX+'/T_Blood_Pool'); N=g.tex('Nrm',FX+'/T_Blood_Pool_N',None,'N'); w=g.sp('Wet',.85); f=g.e('DecalLifetimeOpacity')
    g.out(g.custom('return D*lerp(.55,1.,W);',[('D',D),('W',w)]),'BASE_COLOR'); g.out(g.custom('return lerp(.62,.09,W*saturate(A*1.2));',[('W',w),('A',(D,'A'))],1),'ROUGHNESS'); g.out(N,'NORMAL'); g.out(g.f(.5),'SPECULAR')
    g.out(g.custom('return saturate(A*F);',[('A',(D,'A')),('F',f)],1),'OPACITY'); ML.recompile_material(m); EA.save_loaded_asset(m)
    for k in('Pool','Splat_0','Splat_1','Splat_2','Smear'):
        q=bk_mats.inst('MI_Blood_'+k,m,None,dict(Wet=.9 if k=='Pool' else .55),{},FX); ML.set_material_instance_texture_parameter_value(q,'Tex',EA.load_asset(FX+'/T_Blood_'+k)); ML.set_material_instance_texture_parameter_value(q,'Nrm',EA.load_asset(FX+'/T_Blood_'+k+'_N')); EA.save_loaded_asset(q)
    g=G('M_NotePaper',FX); g.out(g.tex('Tex',FX+'/T_NotePaper'),'BASE_COLOR'); g.out(g.f(.8),'ROUGHNESS'); g.out(g.custom('return D*.06;',[('D',g.tex('Tex2',FX+'/T_NotePaper'))]),'EMISSIVE_COLOR'); ML.recompile_material(g.m); EA.save_loaded_asset(g.m)
    g=G('M_Phone',FX); n=g.e('VertexNormalWS'); o=g.e('ObjectOrientation') if hasattr(X,'MaterialExpressionObjectOrientation') else None; tc=g.e('TextureCoordinate')
    s=g.custom('float2 p=abs(UV-.5); return step(p.x,.46)*step(p.y,.46);',[('UV',tc)],1); g.out(g.custom('return lerp(float3(.02,.02,.022),float3(.01,.01,.012),S);',[('S',s)]),'BASE_COLOR'); g.out(g.f(.15),'ROUGHNESS')
    ti=g.e('Time'); g.out(g.custom('float b=step(.5,frac(T*2)); return float3(.55,.75,1)*S*lerp(1.5,7,b);',[('S',s),('T',ti)]),'EMISSIVE_COLOR'); ML.recompile_material(g.m); EA.save_loaded_asset(g.m)
    ts=[]
    for f in glob.glob(V+r'snd\*.wav'):
        t=X.AssetImportTask(); t.filename=f; t.destination_path=SN; t.destination_name=os.path.basename(f)[:-4]; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    AT.import_asset_tasks(ts); a=EA.load_asset(SN+'/S_Theme'); a.set_editor_property('looping',True); EA.save_directory(SN); EA.save_directory(FX); print('fx',EA.does_asset_exist(SN+'/S_Phone'))
def decal(k,x,y,z,yaw,s,label):
    # the decal looks down: local X down, the picture turned by yaw
    d=AS.spawn_actor_from_class(X.DecalActor,V_(x,y,z+8),X.Rotator(roll=yaw,pitch=-90,yaw=0)); c=d.decal; c.set_editor_property('decal_size',V_(40,s,s)); c.set_decal_material(EA.load_asset(FX+'/MI_Blood_'+k)); c.set_editor_property('fade_screen_size',.012); d.set_actor_label(label); d.set_folder_path('City/Blood'); return d
def ground(x,y,z0=240):
    h=X.SystemLibrary.line_trace_single(world(),V_(x,y,z0),V_(x,y,z0-600),X.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],X.DrawDebugTrace.NONE,True)
    if not h: return None
    d=h.to_tuple(); return d[4].z if d[0] else None
PH='D:\\Birkun\\Assets\\PolyHaven\\models2\\'; WP='/Game/Birkun/Weapons'
def prop_mat():
    p=WP+'/M_WPN_Scan'
    if EA.does_asset_exist(p): return EA.load_asset(p)
    g=G('M_WPN_Scan',WP); D=g.tex('D',FX+'/T_NotePaper'); N=g.tex('N',FX+'/T_Blood_Pool_N',None,'N'); O=g.tex('ORM',WP+'/T_service_pistol_ORM',None,'M'); t=g.vp('Tint',(1,1,1)); rs=g.sp('RoughScale',1)
    g.out(g.custom('return D*T*lerp(1,O.r,.6);',[('D',D),('T',t),('O',O)]),'BASE_COLOR'); g.out(N,'NORMAL'); g.out(g.custom('return saturate(O.g*S);',[('O',O),('S',rs)],1),'ROUGHNESS'); g.out(O,'METALLIC','B'); return g.done(True,True)
def scan_tex(k,dest,names=None):
    fs=[]
    for f in glob.glob(PH+k+r'\textures\*.jpg'):
        b=os.path.basename(f)[:-7]
        for a,s in(('_diff','_D'),('_nor_gl','_N'),('_arm','_ORM')):
            if b.endswith(a): fs.append((f,'T_'+b[:-len(a)]+s))
    bk_mats.imp(fs,dest)
    for f,n in fs:
        if n.endswith('_N'): q=EA.load_asset(dest+'/'+n); q.set_editor_property('flip_green_channel',True)
    return sorted({n.rsplit('_',1)[0][2:] for _,n in fs})
def scan_inst(k,dest,**s):
    q=bk_mats.inst('MI_'+k,prop_mat(),None,s,{},dest)
    for a in('D','N','ORM'): ML.set_material_instance_texture_parameter_value(q,a,EA.load_asset(dest+'/T_%s_%s'%(k,a)))
    EA.save_loaded_asset(q); return q
def phguns():
    M={}
    for k in('service_pistol','bolt_action_rifle_7_62','medical_box'):
        for n in scan_tex(k,WP): M[n]=n
    M={n:scan_inst(n,WP) for n in M}
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\v10\phguns.fbx',WP):
        m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,n:EA.load_asset(WP+'/MW_Glass') if 'glass' in s and EA.does_asset_exist(WP+'/MW_Glass') else M.get(s.split('.')[0].replace('_glass',''))); bk_city.nanite(m,False)
        if bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
        b=m.get_bounding_box(); print(m.get_name(),b.min,b.max,[str(s.material_slot_name) for s in m.static_materials])
    EA.save_directory(WP)
def props():
    done=[]
    for k in('concrete_road_barrier','concrete_road_barrier_02','old_tyre','rusted_wheel_rim_01','rusted_wheel_rim_02','vintage_suitcase','metal_jerrycan_green','old_military_crate','wheelchair_01','medical_tape'): done.append(k)
    print(done)
def level():
    d=[a for a in AS.get_all_level_actors() if isinstance(a,X.BKDirector)][0]; m=lambda x,y,z=.2:V_(x*100,-y*100,z*100)
    cp=[(25,352),(-49.5,140.4),(51.66,-85.68),(-161,-121.3),(-357.99,-191.54)]
    d.set_editor_property('checkpoints',[m(*q) for q in cp])
    P=[('Старт',(25,352)),('Первое убежище',(-49.5,140.4)),('Торговый центр, вход',(35,14)),('Nest One, холл',(0,0)),('Второе убежище',(51.66,-85.68)),('Третье убежище',(-161,-121.3)),('Финал: ворота метро',(-357.99,-191.54))]
    for a in AS.get_all_level_actors():
        if isinstance(a,X.BKMetro):
            v=a.get_actor_location()
            if v.length()<160000: P.append(('Метро «%s»'%a.get_editor_property('station'),(v.x/100,-v.y/100)))
    d.set_editor_property('places',[m(*q) for _,q in P]); d.set_editor_property('place_names',[n for n,_ in P])
    c2.kill(('NOTE_',)); R=[(5,310),(-58,150),(20,54),(31,-60),(-111,-99),(-330,-190)]
    for i,(x,y) in enumerate(R):
        z=None
        for dx,dy in((0,0),(1.5,0),(0,1.5),(-1.5,-1.5)):
            z=ground((x+dx)*100,-(y+dy)*100,200)
            if z is not None and z<60: break
        a=AS.spawn_actor_from_class(X.BKNote,V_((x+dx)*100,-(y+dy)*100,(z or 0)+.6),X.Rotator(0,0,random.uniform(0,360))); a.set_actor_label('NOTE_%d'%i); a.set_folder_path('Gameplay/Notes'); a.set_editor_property('page',i); print('note',i,x+dx,y+dy,z)
    print(len(P))

def city_ground():
    g=G('M_BK_City',c2.MP); wp=g.e('WorldPosition'); T=lambda k,q:bk_mats.T(k,q)
    uv=lambda s,a:g.custom('float c=cos(%f),k=sin(%f); float2 p=P.xy/%f; return float2(p.x*c-p.y*k,p.x*k+p.y*c);'%(a,a,s*100),[('P',wp)],2)
    L=(('worn_asphalt',4.2,.35),('concrete_pavers_02',2.6,0.),('sparse_grass',2.9,1.1),('asphalt_02',5.1,1.9))
    S=[(g.tex('D%d'%i,T(k,'D'),uv(s,a)),g.tex('N%d'%i,T(k,'N'),uv(s,a),'N'),g.tex('O%d'%i,T(k,'ORM'),uv(s,a),'M')) for i,(k,s,a) in enumerate(L)]
    pave=g.sp('Pave',.5); dirt=g.sp('Dirt',.5); wet=g.sp('Wet',.55)
    hs=[('D%d'%i,S[i][0]) for i in range(4)]
    K=g.custom(NZ+'float2 p=P.xy+2e6; float l0=dot(D0,.333),l1=dot(D1,.333),l2=dot(D2,.333); float z1=z.n(p/2900)*.6+z.n(p/830)*.4; float b1=saturate((z1-(1-Pv))*14+(l1-l0)*1.5+.5); float z2=z.n(p/640)*.42+z.n(p/170)*.3+z.n(p/47)*.18+z.n(p/13)*.10; float b2=saturate((z2-(1.02-Di*.86))*9+(l2-.25)*2.2); float z3=z.n(p/1500+9)*.6+z.n(p/420+3)*.4; float b3=saturate((z3-.52)*8+(l0-.2)*2); float w=z.n(p/560+7.3)*.5+z.n(p/190+3.1)*.33+z.n(p/44)*.17; float t=1-We*.62; float pu=smoothstep(t,t+.05,w)*(1-b2*.75); return float4(b1,b2,b3,pu);',[('P',wp),('Pv',pave),('Di',dirt),('We',wet)]+hs[:3],4)
    col=g.custom(NZ+'float2 p=P.xy+2e6; float3 a=lerp(D0*.92,D3*1.05,K.z); float gm=dot(D1,.333); a=lerp(a,lerp(gm.xxx,D1,.6)*float3(.80,.77,.72),K.x); float3 d=lerp(dot(D2,.333).xxx,D2,.55)*float3(.78,.70,.52); a=lerp(a,d,K.y); float m=z.n(p/1300)*.5+z.n(p/260)*.3+z.n(p/60)*.2; a*=.62+.72*m; float st=smoothstep(.66,.86,z.n(p/37)*.6+z.n(p/11)*.4); a*=1-.45*st; return a*lerp(1,.42,K.w);',[('P',wp),('K',K)]+hs)
    ro=g.custom('float r=lerp(lerp(O0.g,O3.g,K.z),O1.g*.95,K.x); r=lerp(r,.95,K.y); return lerp(r,.04,K.w);',[('K',K)]+[('O%d'%i,S[i][2]) for i in(0,1,3)],1)
    no=g.custom('float3 n=lerp(lerp(N0,N3,K.z),N1,K.x); n=lerp(n,N2,K.y); n=normalize(n); return normalize(lerp(n,float3(0,0,1),K.w*.96));',[('K',K)]+[('N%d'%i,S[i][1]) for i in range(4)])
    ao=g.custom('return lerp(lerp(O0.r,O1.r,K.x),O2.r,K.y);',[('K',K)]+[('O%d'%i,S[i][2]) for i in range(3)],1)
    g.out(col,'BASE_COLOR'); g.out(ro,'ROUGHNESS'); g.out(no,'NORMAL'); g.out(ao,'AMBIENT_OCCLUSION'); m=g.done()
    for a in AS.get_all_level_actors():
        if a.get_actor_label()=='PG_SM_PG_Old_Ground': a.static_mesh_component.set_material(0,m); print('ground set',a.get_actor_bounds(False)[1])
    q=EA.load_asset('/Game/Birkun/Park/Mat/P_Lawn'); ML.set_material_instance_vector_parameter_value(q,'Tint',X.LinearColor(.50,.60,.30,1)); EA.save_loaded_asset(q)
def look():
    for a in AS.get_all_level_actors():
        n=a.get_class().get_name()
        if n=='PostProcessVolume':
            s=a.settings; V4=X.Vector4
            for k,v in dict(auto_exposure_bias=1.15,auto_exposure_max_brightness=2.0,auto_exposure_min_brightness=.22,bloom_intensity=.45,color_contrast=V4(1.10,1.10,1.10,1),color_saturation=V4(.84,.84,.84,1),film_grain_intensity=.22,sharpen=.5,vignette_intensity=.46,white_temp=5150.,color_gain_shadows=V4(.94,1.0,1.06,1),color_gain_highlights=V4(1.02,1.0,.97,1),scene_fringe_intensity=.22,film_toe=.62,ambient_occlusion_intensity=.7,lumen_final_gather_quality=1.0).items():
                try: s.set_editor_property('override_'+k,True); s.set_editor_property(k,v)
                except Exception as e: print('pp',k,e)
            a.set_editor_property('settings',s)
        if n=='ExponentialHeightFog':
            c=a.component; c.set_editor_property('fog_density',.028); c.set_editor_property('fog_height_falloff',.10); c.set_editor_property('enable_volumetric_fog',True) if hasattr(c,'enable_volumetric_fog') else None
            for k,v in dict(volumetric_fog=True,volumetric_fog_extinction_scale=1.4,volumetric_fog_scattering_distribution=.45,fog_max_opacity=.94).items():
                try: c.set_editor_property(k,v)
                except Exception as e: print('fog',k,str(e)[:90])
        if n=='DirectionalLight':
            c=a.get_component_by_class(X.DirectionalLightComponent); c.set_editor_property('intensity',4.2); c.set_editor_property('light_color',X.Color(r=255,g=222,b=188,a=255)); c.set_editor_property('volumetric_scattering_intensity',1.6)

FB='struct F{float h(float2 p){p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x*7.31);} float n(float2 p){float2 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y);} float b(float2 p){return n(p)*.5+n(p*2.03+7)*.27+n(p*4.1+3)*.15+n(p*8.3+1)*.08;}}; F f;\n'
def fire_mats():
    g=G('M_FX_Flame',FX); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_ADDITIVE); m.set_editor_property('two_sided',True); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT)
    tc=g.e('TextureCoordinate'); ti=g.e('Time'); op=g.e('ObjectPositionWS')
    g.out(g.custom(FB+'float s=frac(dot(O,float3(.013,.017,.011)))*50; float h=1-UV.y; float2 p=float2((UV.x-.5)*2,h); float q=f.b(float2(p.x*1.6+s,h*1.9-T*1.35+s)); float w=f.b(float2(p.x*3.4-s,h*3.7-T*2.5)); p.x+=(q-.5)*1.1*h; float body=saturate(1-abs(p.x)*(1.15+h*1.5))*saturate(1.12-h)*saturate(h*7+.25); float e=saturate(body*1.9-(1-(q*.62+w*.38))*(.55+h*1.15)); e*=smoothstep(0,.06,UV.y)*smoothstep(0,.04,UV.x)*smoothstep(0,.04,1-UV.x); float3 c=lerp(float3(.75,.06,.008),float3(1,.36,.05),saturate(e*2.2)); c=lerp(c,float3(1,.78,.36),saturate(e*2.2-.9)); return c*e*e*34;',[('UV',tc),('T',ti),('O',op)]),'EMISSIVE_COLOR'); ML.recompile_material(m); EA.save_loaded_asset(m)
    g=G('M_FX_Column',FX); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT)
    tc=g.e('TextureCoordinate'); ti=g.e('Time'); op=g.e('ObjectPositionWS'); sp=g.sp('Speed',.22); al=g.sp('Alpha',.62); gl=g.sp('Glow',1.); as_=g.sp('Aspect',3.); br=g.sp('Bright',.055)
    a=g.custom(FB+'float s=frac(dot(O,float3(.0013,.0017,.0011)))*50; float h=1-UV.y; float2 p=float2((UV.x-.5)*2,h*A); float lean=h*h*.42*sin(s*9); p.x-=lean; float q=f.b(float2(p.x*2.1+s,p.y*2.1-T*S*A)); float w=f.b(float2(p.x*4.5-s,p.y*4.5-T*S*A*1.5)); float wide=.16+.62*pow(h,.75); float d=saturate(1-abs(p.x+(q-.5)*.8*wide)/wide); float r=saturate(d*1.7-(1-(q*.6+w*.4))*1.05); r*=smoothstep(0,.05,h)*smoothstep(1,.45,h); r*=smoothstep(0,.07,UV.x)*smoothstep(0,.07,1-UV.x); return float2(saturate(r*1.5),q);',[('UV',tc),('T',ti),('S',sp),('A',as_),('O',op)],2)
    g.out(g.custom('float h=1-UV.y; float3 c=B*lerp(float3(.7,.68,.68),float3(1.5,1.4,1.32),A.y); return c+float3(.5,.13,.02)*G*pow(saturate(1-h*5),2)*A.x;',[('UV',tc),('A',a),('B',br),('G',gl)]),'EMISSIVE_COLOR'); g.out(g.custom('return saturate(A.x*O);',[('A',a),('O',al)],1),'OPACITY'); ML.recompile_material(m); EA.save_loaded_asset(m)
    bk_mats.inst('MI_FX_FarSmoke',m,None,dict(Speed=.016,Alpha=.9,Glow=.8,Aspect=3.5,Bright=.075),{},FX); print('fire mats')
def fires():
    c2.kill(('FIRE_','SMOKE_')); r=random.Random(5); J=json.load(open(V+'street\\streets.json')); import json as _
    from math import hypot
    B=[c for c in J['cars'] if c[4]=='burnt']; R=[tuple(p[:2]) for p in json.load(open(V+'route.json'))]
    def dist(c): return min(hypot(c[1]-x,c[2]-y) for x,y in R)
    B.sort(key=dist); out=[]
    for c in B:
        if len(out)>=16: break
        if all(hypot(c[1]-q[1],c[2]-q[2])>38 for q in out): out.append(c)
    for i,c in enumerate(out):
        z=ground(c[1]*100,-c[2]*100,900) or 0; a=AS.spawn_actor_from_class(X.BKFire,V_(c[1]*100,-c[2]*100,min(z,160)+35),X.Rotator(0,0,-math.degrees(c[3]))); a.set_actor_label('FIRE_%02d'%i); a.set_folder_path('City/Fire'); a.set_editor_property('size',r.uniform(.8,1.25)); a.rerun_construction_scripts() if hasattr(a,'rerun_construction_scripts') else None
    for i,(x,y,s) in enumerate(((620,380,1.),(-700,-260,1.25),(-420,820,.9),(980,-540,1.4),(150,-900,1.1),(-1500,600,1.9),(1700,900,2.))):
        a=AS.spawn_actor_from_class(X.BKFire,V_(x*100,-y*100,0)); a.set_actor_label('SMOKE_%d'%i); a.set_folder_path('City/Fire'); a.set_editor_property('only_smoke',True); a.set_editor_property('size',s); a.rerun_construction_scripts() if hasattr(a,'rerun_construction_scripts') else None
    print('fires',len(out))
