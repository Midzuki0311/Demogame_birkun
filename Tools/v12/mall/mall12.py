import sys,os,pickle,json,math,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v12'); sys.path.insert(1,r'D:\Birkun\Tools\v11'); sys.path.insert(2,r'D:\Birkun\Tools'); sys.path.insert(3,r'D:\Birkun\Tools\pylib')
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,NZ,ML,AT
AS=bk_city.AS; P='/Game/Birkun/Mall'; IM='/Game/Birkun/City2/Mat'; V=r'D:\Birkun\Tools\v12'; out=open(V+r'\mall12.txt','w',encoding='utf-8')
STEPS=open(V+r'\mall_steps.txt').read().split() if os.path.exists(V+r'\mall_steps.txt') else 'mats mods shell place'.split()
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
def usage(g,*u):
    for k in u: ML.set_material_usage(g.m,getattr(X.MaterialUsage,'MATUSAGE_'+k))
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
T=bk_mats.T
def two(m):
    o=m.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided',True); o.set_editor_property('two_sided',True); m.set_editor_property('base_property_overrides',o); ML.update_material_instance(m); EA.save_loaded_asset(m)
def cc(q):
    for n,c,r,m,g in(('Mech',(.09,.09,.10),.45,.7,0),('Dark',(.012,.012,.014),.5,0,0),('Leather',(.05,.045,.042),.6,0,0),('Seat',(.30,.035,.02),.55,0,0),('Chrome',(.62,.62,.64),.12,1,0),('Paint2',(.018,.019,.021),.25,.4,0),('LampS',(.8,.32,.03),.2,0,.6),('LampR',(.55,.01,.01),.2,0,1.6),('LampF',(.85,.9,1),.1,0,5),('Rim',(.10,.10,.11),.25,.9,0),('Rubber',(.012,.012,.012),.85,0,0)): q('CC_'+n,c,r,m,g)
    for n,c,m in(('Blue',(.004,.05,.42),.35),('Teal',(.01,.30,.30),.35),('Red',(.40,.004,.006),.2),('White',(.80,.80,.78),0),('Black',(.004,.004,.005),.2),('Orange',(.65,.13,.004),.2),('Silver',(.42,.43,.45),.75)): q('CP_'+n,c,.09,m)
    M=[p for p in ('/Game/Birkun/Mall/CC_Glass',)]
    bk_mats.inst('CC_Paint',EA.load_asset(IM+'/M_BK_Solid'),None,dict(Rough=.09,Metal=.3),dict(Color=(.004,.05,.42)),P); bk_mats.inst('CC_Glass',EA.load_asset(IM+'/M_BK_GlassIn'),None,{},{'Color':(.01,.013,.015)},P)
def mats():
    g=G('M_ML_Floor',P); wp=g.e('WorldPosition'); uv=g.custom('return P.xy/160;',[('P',wp)],2); D=g.tex('A_D',T('granite_tile_03','D'),uv); O_=g.tex('A_ORM',T('granite_tile_03','ORM'),uv,'M')
    k=g.custom(NZ+'''float2 p=P.xy/100+float2(700,900); float a0=-.094; p=float2(p.x*cos(a0)-p.y*sin(a0),p.x*sin(a0)+p.y*cos(a0)); float3 r=float3(0,0,0); float2 w=fwidth(p)+.002;
for(int i=0;i<3;i++){ float a=i==0?1.5708:(i==1?.52:-.52); float2 d=float2(cos(a),sin(a)); float s=dot(p,d),t=dot(p,float2(-d.y,d.x)); float c=floor(s/2.4); float h=z.h(float2(c,i*17+3)); float o=(c+.5+(h-.5)*.7)*2.4; float wd=.05+.16*z.h(float2(c,i*5+1)); float seg=floor(t/6.8+h*9); float on=step(.42,z.h(float2(c+i*31,seg))); float l=on*smoothstep(wd+max(w.x,w.y),wd,abs(s-o)); if(z.h(float2(c,seg+7))>.42) r.x=max(r.x,l); else r.y=max(r.y,l); }
float2 q=frac(p/float2(1.2,.6)); float2 e=min(q,1-q)*float2(1.2,.6); r.z=1-smoothstep(.0015,.0015+max(w.x,w.y),min(e.x,e.y)); return r;''',[('P',wp)])
    g.out(g.custom('float l=dot(D,float3(.3,.59,.11)); float3 b=lerp(float3(.235,.24,.235),float3(.33,.335,.325),saturate((l-.25)*2.2)); b=lerp(b,float3(.72,.71,.68),K.x); b=lerp(b,float3(.028,.029,.032),K.y); return b*(1-.45*K.z);',[('D',D),('K',k)]),'BASE_COLOR'); g.out(g.custom('return saturate(.13+.10*O.g+.3*K.z);',[('O',O_),('K',k)],1),'ROUGHNESS'); g.out(g.f(.55),'SPECULAR'); usage(g,'NANITE','INSTANCED_STATIC_MESHES')
    g=G('M_Sign',P); g.m.set_editor_property('blend_mode',X.BlendMode.BLEND_MASKED); g.m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT); g.m.set_editor_property('opacity_mask_clip_value',.42)
    t=g.e('TextureSampleParameter2D',parameter_name='Text',texture=EA.load_asset('/Engine/EngineResources/WhiteSquareTexture')); g.out(g.custom('return C*G;',[('C',g.vp('Color',(1,1,1))),('G',g.sp('Glow',5))]),'EMISSIVE_COLOR'); g.out(t,'OPACITY_MASK','R'); ML.recompile_material(g.m); EA.save_loaded_asset(g.m)
    S=EA.load_asset(IM+'/M_BK_Solid'); A=EA.load_asset(IM+'/M_BK_In'); q=lambda n,c,r=.5,m=0,gl=0,pal=0: bk_mats.inst(n,S,None,dict(Rough=r,Metal=m,Glow=gl,Palette=pal),dict(Color=c,GlowCol=c),P)
    bk_mats.inst('ML_Floor',EA.load_asset(P+'/M_ML_Floor'),None,{},{},P)
    q('ML_Oak',(.46,.27,.11),.42); q('ML_Gold',(.74,.47,.15),.27,.95); q('ML_Trim',(.034,.036,.04),.38,.5); q('ML_Glow',(1,.97,.90),.6,0,2.6); q('ML_Bronze',(.15,.095,.055),.42,.7); q('ML_Canopy',(.055,.057,.062),.45,.3); q('ML_Play',(.09,.24,.55),.55,0,0,1); q('ML_Brown',(.19,.105,.058),.55); q('ML_Beige',(.47,.37,.26),.6); q('ML_GreenA',(.085,.14,.105),.4); q('ML_GreenB',(.15,.225,.155),.42); q('ML_GreenC',(.29,.32,.29),.42); q('ML_Step',(.11,.11,.12),.42,.7); q('ML_Yellow',(.78,.52,.04),.5); q('ML_Rope',(.33,.008,.014),.75); q('ML_Black',(.006,.006,.007),.07); two(q('ML_Leaf',(.035,.115,.026),.55)); two(q('ML_Pine',(.012,.052,.022),.75))
    bk_mats.inst('ML_Marble',A,{'A':'white_plaster_02'},dict(Tile=4,Grey=.95,AvgLum=.62,Contrast=.18,RoughScale=.45),{'Tint':(.84,.83,.80)},P); cc(q); log('mats')
def table():
    M={}
    for d in(IM,P):
        for p in EA.list_assets(d):
            n=p.split('/')[-1].split('.')[0]
            if n.startswith(('IN_','ML_','FU_','COL','CC_')): M[n]=p
    M['IN_Carpet']=P+'/ML_Rope'
    M['IN_Glass']=IM+'/M_BK_GlassIn'; M['FU_Screen']=IM+'/M_BK_Screen'; M['F_Roof']=bk_city.KM+'MI_G_Roof'; M['Glass']=M['IN_Glass']; C={}
    def f(s): 
        s=s.split('.')[0]
        if s in M and s not in C: C[s]=EA.load_asset(M[s])
        return C.get(s)
    return f
def imp(fbx,coll,P=P):
    f=table(); miss=set(); n=0
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export'+'\\'+fbx,P):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        [miss.add(str(s.material_slot_name)) for s in m.static_materials if not f(str(s.material_slot_name))]; bk_city.slots(m,lambda s,q:f(s)); gl=any('Glass' in str(s.material_slot_name) for s in m.static_materials); only=all(str(s.material_slot_name).startswith('COL') for s in m.static_materials); bk_city.nanite(m,not gl and not only)
        if coll: b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); b.set_editor_property('double_sided_geometry',True)
        n+=1
    log(fbx,n,'missing',miss); EA.save_directory(P)
def inside(poly,x,y):
    c=False; j=len(poly)-1
    for i in range(len(poly)):
        a,b=poly[i],poly[j]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: c=not c
        j=i
    return c
def clean(D):
    O=D['O']; cx=sum(p[0] for p in O)/len(O); cy=sum(p[1] for p in O)/len(O); big=[(cx+(x-cx)*1.03,cy+(y-cy)*1.02) for x,y in O]; bb=[min(p[0] for p in big),max(p[0] for p in big),min(p[1] for p in big),max(p[1] for p in big)]; tot={}
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l.startswith(('MZ_','MZL_')) or l in('MallThings','MallSigns','MallCars','BK_Sign_SHAHAR_MARKAZI') or l.startswith(('INL_Mall','IN_SM_IN_Mall','COL_SM_COL_Mall','COL_SM_Mall')): tot[l.split('_')[0]+'*']=tot.get(l.split('_')[0]+'*',0)+1; AS.destroy_actor(a); continue
        if l in('CityFacades','CityOpen','CityInside','CityProps','CityStreets'):
            for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
                n=c.get_instance_count(); L=[]
                for i in range(n):
                    t=c.get_instance_transform(i,True).translation; x,y=t.x/100,-t.y/100
                    if bb[0]<x<bb[1] and bb[2]<y<bb[3] and inside(big,x,y): L.append(i)
                if L: c.remove_instances(L); tot[l+'/'+c.get_name()]=len(L)
    log('cleaned',tot)
def near_labels(D):
    r=[]
    for a in AS.get_all_level_actors():
        l=a.get_actor_label(); o,e=a.get_actor_bounds(False); x,y=o.x/100,-o.y/100
        if inside(D['O'],x,y) and e.x<20000: r.append((l,round(o.z),round(e.x),round(e.y),round(e.z)))
    log('inside mall now',len(r),r[:120])
def spawn(m,label,coll,vis=True,shadow=True):
    a=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); a.set_actor_label(label); a.set_folder_path('City/Mall'); c=a.static_mesh_component; c.set_collision_profile_name(coll); c.set_editor_property('affect_distance_field_lighting',False); c.set_editor_property('cast_shadow',shadow)
    if not vis: c.set_editor_property('visible',False); c.set_editor_property('cast_shadow',False)
    return a
FUR=('/Game/Birkun/Mall/SM_','/Game/Birkun/Kit/SM_','/Game/Birkun/City2/Fur/SM_','/Game/Birkun/Props/Mesh/SM_','/Game/Birkun/Park/Mesh/SM_','/Game/Birkun/Break/SM_')
def place(D):
    clean(D); things(D,'Mall','SM_MZ_',lambda n: not n.startswith('Store_'))
def things(D,tag,pre,want):
    CH=X.CollisionChannel; RS=X.CollisionResponseType
    for p in EA.list_assets(P):
        m=EA.load_asset(p)
        if not isinstance(m,X.StaticMesh) or not m.get_name().startswith(pre): continue
        n=m.get_name()[6:]
        if not want(n): continue
        if n in('Rail','Ramp'):
            a=spawn(m,'MZ_'+n,'BlockAll',False); c=a.static_mesh_component
            if n=='Rail': c.set_collision_response_to_channel(CH.ECC_VISIBILITY,RS.ECR_IGNORE); c.set_collision_response_to_channel(CH.ECC_CAMERA,RS.ECR_IGNORE)
        else: spawn(m,'MZ_'+n,'BlockAll')
    h=bk_city.holder(tag+'Things','City/'+tag); miss=[]; pane=EA.load_asset('/Game/Birkun/Break/SM_Pane')
    if bk_city.SM.get_simple_collision_count(pane)==0: bk_city.SM.add_simple_collisions(pane,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(pane)
    HARD=('GD_','Counter','Gondola','Shelf','Rack','Bookcase','Stall','FU_Table','HM_Table','Fountain','Sofa','ScreenWall','Fridge','Arcade','Piano','Camel','Planter','Column','Tramp','XTree','Seat','RopePost')
    for k,rows in D['I'].items():
        m=next((EA.load_asset(q+k) for q in FUR if EA.does_asset_exist(q+k)),None)
        if not m: miss.append(k); continue
        hard=any(q in k for q in HARD)
        if hard and bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.NDOP18 if k in('ML_Camel','ML_XTree') else X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m)
        fac=k.startswith('ML_F') and len(k)==5
        c=bk_city.ism(h,'M_'+k,m,rows,2,coll=hard or k=='Pane',cull=None if fac or k.startswith('Roof_') or k in('Pane','ML_Column','ML_XTree','ML_Balus','ML_Escal','ML_Padel') else 8500,shadow=k not in('FU_Panel','Pane'),df=False)
        if k=='Pane':
            c.set_material(0,EA.load_asset(IM+'/M_BK_GlassIn')); c.set_collision_response_to_all_channels(RS.ECR_IGNORE)
            for ch in(CH.ECC_PAWN,CH.ECC_PHYSICS_BODY): c.set_collision_response_to_channel(ch,RS.ECR_BLOCK)
            c.set_editor_property('can_ever_affect_navigation',False)
    log('things',sum(map(len,D['I'].values())),'missing',miss)
    s=AS.spawn_actor_from_class(X.BKSigns,X.Vector(0,0,0)); s.set_actor_label(tag+'Signs'); s.set_folder_path('City/Mall'); L=[]
    for t,x,y,z,yaw,H,r,g,b,gl in D['S']:
        q=X.BKSign(); [q.set_editor_property(a,v) for a,v in dict(text=t,at=X.Vector(x,y,z),yaw=yaw,height=H,color=X.LinearColor(r,g,b,1),glow=gl).items()]; L.append(q)
    s.set_editor_property('signs',L)
    for i,(x,y,z,I_,r,cr,cg,cb) in enumerate(D['L']):
        l=AS.spawn_actor_from_class(X.PointLight,X.Vector(x,y,z)); l.set_actor_label(('MZL_%d' if tag=='Mall' else tag+'L_%d')%i); l.set_folder_path('City/MallLight'); c=l.point_light_component; c.set_editor_property('mobility',X.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units',X.LightUnits.CANDELAS); c.set_intensity(I_*(.5 if tag=='Mall' else .7)); c.set_editor_property('source_radius',30.); c.set_editor_property('soft_source_radius',60.); c.set_light_color(X.LinearColor(cr,cg,cb,1)); c.set_attenuation_radius(r); c.set_cast_shadows(False); far=9000 if r>2200 else 3800; c.set_editor_property('max_draw_distance',far); c.set_editor_property('max_distance_fade_range',far*.35)
    log('lights',len(D['L']))
def stores():
    D=json.load(open(V+r'\mall\stores.json')); n=0
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l.startswith(('MZ_Store_','StoreL_')) or l in('StoreThings','StoreSigns'): AS.destroy_actor(a)
        elif l=='CityFacades':
            K={}
            for x,y in D['KILL']: K.setdefault((int(x//200),int(y//200)),[]).append((x,y))
            for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
                L=[]
                for i in range(c.get_instance_count()):
                    t=c.get_instance_transform(i,True).translation
                    if t.z>60: continue
                    q=(int(t.x//200),int(t.y//200))
                    if any(abs(x-t.x)<25 and abs(y-t.y)<25 for d in((0,0),(1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)) for x,y in K.get((q[0]+d[0],q[1]+d[1]),())): L.append(i)
                if L: c.remove_instances(L); n+=len(L)
    r=0
    for a in AS.get_all_level_actors():
        if a.get_actor_label() in('CityFacades','CityOpen'):
            for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
                L=[i for i in range(c.get_instance_count()) if any(inside(p,c.get_instance_transform(i,True).translation.x/100,-c.get_instance_transform(i,True).translation.y/100) for p in D['REM'])] if D['REM'] and c.get_instance_count()<30000 else []
                if L: c.remove_instances(L); r+=len(L)
    log('small houses over the metro stairs',r)
    log('ground modules taken away',n,'wanted',len(D['KILL'])); things(D,'Store','SM_MZ_',lambda n:n.startswith('Store_'))
def turn():      # sofas look at the television, the television at the sofa
    S={}
    for a in AS.get_all_level_actors():
        for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
            m=c.get_editor_property('static_mesh'); n=m.get_name() if m else ''
            if n in('SM_HM_Sofa','SM_HM_TV','SM_HM_Bed'): S.setdefault(n,[]).extend((c,i,c.get_instance_transform(i,True)) for i in range(c.get_instance_count()))
    TV={}; done={}
    for c,i,t in S.get('SM_HM_TV',[]): p=t.translation; TV.setdefault((int(p.x//800),int(p.y//800)),[]).append(p)
    SO={}
    for c,i,t in S.get('SM_HM_Sofa',[]): p=t.translation; SO.setdefault((int(p.x//800),int(p.y//800)),[]).append(p)
    def near(G,p):
        b=None; a,q=int(p.x//800),int(p.y//800)
        for k in range(a-1,a+2):
            for l in range(q-1,q+2):
                for o in G.get((k,l),()):
                    d=math.hypot(o.x-p.x,o.y-p.y)
                    if abs(o.z-p.z)<60 and d<750 and (b is None or d<b[0]): b=(d,o)
        return b and b[1]
    for n,G,sg in(('SM_HM_Sofa',TV,1),('SM_HM_TV',SO,1)):
        for c,i,t in S.get(n,[]):
            p=t.translation; o=near(G,p)
            if not o: continue
            f=t.rotation.rotate_vector(X.Vector(0,1,0))
            if (f.x*(o.x-p.x)+f.y*(o.y-p.y))*sg<0:
                r=t.rotation.rotator(); c.update_instance_transform(i,X.Transform(p,X.Rotator(r.roll,r.pitch,r.yaw+180),t.scale3d),True,False,True); done[n]=done.get(n,0)+1
    for c,i,t in S.get('SM_HM_Bed',[]):       # the head of the bed stands at the outer wall
        p=t.translation; o=near(TV,p); q=near(SO,p)
        if not o or not q: continue
        f=t.rotation.rotate_vector(X.Vector(0,1,0)); w=(o.x-q.x,o.y-q.y)
        if f.x*w[0]+f.y*w[1]>0: r=t.rotation.rotator(); c.update_instance_transform(i,X.Transform(p,X.Rotator(r.roll,r.pitch,r.yaw+180),t.scale3d),True,False,True); done['bed']=done.get('bed',0)+1
    log('turned',done,{k:len(v) for k,v in S.items()})
def homes():
    D=json.load(open(V+r'\mall\homes.json')); r=0
    B=[(min(p[0] for p in c),max(p[0] for p in c),min(p[1] for p in c),max(p[1] for p in c)) for c in D['REM']]
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l.startswith(('HO_','HOL_')) or l in('HomeKit','HomeThings'): AS.destroy_actor(a); continue
        if l!='CityFacades': continue
        for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
            L=[]
            for i in range(c.get_instance_count()):
                t=c.get_instance_transform(i,True).translation; x,y=t.x/100,-t.y/100
                if any(b[0]<x<b[1] and b[2]<y<b[3] and inside(p,x,y) for b,p in zip(B,D['REM'])): L.append(i)
            if L: c.remove_instances(L); r+=len(L)
    for p in EA.list_assets('/Game/Birkun/Homes'):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh): spawn(m,'HO_'+m.get_name()[6:],'BlockAll').set_folder_path('City/Homes')
    k_=bk_city.holder('HomeKit','City/Homes'); h=bk_city.holder('HomeThings','City/Homes'); miss=[]
    for k,rows in D['K'].items():
        m=EA.load_asset('/Game/Birkun/City2/Inter/SM_'+k)
        if m: bk_city.ism(k_,k,m,rows)
        else: miss.append(k)
    for k,rows in D['I'].items():
        m=next((EA.load_asset(q+k) for q in FUR if EA.does_asset_exist(q+k)),None)
        if not m: miss.append(k); continue
        hard=any(q in k for q in('Sofa','Bed','Cabinet','Kitchen','Table','Shelf','TV'))
        if hard and bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m)
        bk_city.ism(h,'H_'+k,m,rows,2,coll=hard,cull=8000,shadow='Panel' not in k,df=False)
    for i,(x,y,z,I_,r_,cr,cg,cb) in enumerate(D['L']):
        l=AS.spawn_actor_from_class(X.PointLight,X.Vector(x,y,z)); l.set_actor_label('HOL_%d'%i); l.set_folder_path('City/HomeLight'); c=l.point_light_component; c.set_editor_property('mobility',X.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units',X.LightUnits.CANDELAS); c.set_intensity(I_*2.4); c.set_editor_property('source_radius',20.); c.set_light_color(X.LinearColor(cr,cg,cb,1)); c.set_attenuation_radius(r_*1.3); c.set_cast_shadows(False); c.set_editor_property('max_draw_distance',4500); c.set_editor_property('max_distance_fade_range',1200)
    log('homes: old modules',r,'missing',miss,'lights',len(D['L']))
def walls():
    for f,d,k in((r'D:\Birkun\Assets\Export\shell.fbx','/Game/Birkun/Shell','MS_'),(r'D:\Birkun\Assets\Export\city\col.fbx','/Game/Birkun/City2/Col','COL')):
        old={}
        for p in EA.list_assets(d):
            m=EA.load_asset(p)
            if isinstance(m,X.StaticMesh): old.update({str(s.material_slot_name):s.material_interface for s in m.static_materials if s.material_interface})
        n=0
        for p in bk_city.fbx(f,d):
            m=EA.load_asset(p.split('.')[0])
            if not isinstance(m,X.StaticMesh): continue
            bk_city.slots(m,lambda s,q:old.get(s)); bk_city.nanite(m,k!='COL'); n+=1
            if k=='COL': b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); b.set_editor_property('double_sided_geometry',True)
        log('walls',k,n,list(old)); EA.save_directory(d)
def cars(D):
    h=[a for a in AS.get_all_level_actors() if a.get_actor_label().startswith('MZC_')]; [AS.destroy_actor(a) for a in h]
    K=json.load(open(V+r'\mall\show.json')); n=0
    for i,(x,y,z,a,k) in enumerate(D['C']):
        o=K[k] if isinstance(K[k],list) and isinstance(K[k][0],str) else K[k][i%len(K[k])]; root=None
        for p in o[2:]:
            m=EA.load_asset(p)
            if not m: log('no car part',p); continue
            q=AS.spawn_actor_from_object(m,X.Vector(x*100,-y*100,z*100)); q.set_actor_label('MZC_%d_%s'%(i,m.get_name())); q.set_folder_path('City/MallCars'); q.set_actor_rotation(X.Rotator(0,0,-math.degrees(a)),False); c=q.static_mesh_component; c.set_collision_profile_name('BlockAll'); n+=1
            if o[1]:
                s=c.get_material_index('veh_carPaint') if o[0]=='city' else c.get_material_index('CC_Paint')
                if s>=0: c.set_material(s,EA.load_asset(o[1]))
    log('cars',n)
try:
    if 'mats' in STEPS: mats()
    if 'mods' in STEPS: imp('mall_mods.fbx',False)
    if 'mods' in STEPS: imp('show.fbx',False)
    if 'walls' in STEPS: walls()
    if 'homemesh' in STEPS: imp('homes12.fbx',True,'/Game/Birkun/Homes')
    if 'storemesh' in STEPS: imp('stores12.fbx',True)
    if 'shell' in STEPS: imp('mall_shell.fbx',True)
    if any(s in STEPS for s in('place','cars','look','stores','homes')):
        D=json.load(open(V+r'\mall\mall.json')); les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity')
        if 'look' in STEPS: near_labels(D)
        if 'place' in STEPS: place(D); near_labels(D)
        if 'stores' in STEPS: stores()
        if 'homes' in STEPS: homes(); turn()
        if 'cars' in STEPS: cars(D)
        if 'look' not in STEPS: log('saved',les.save_current_level())
    log('MALL OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
