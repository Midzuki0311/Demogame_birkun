
import unreal as X, json, math, random
EA=X.EditorAssetLibrary; R='/Game/CitySampleVehicles/'; ML=X.MaterialEditingLibrary
AS=X.get_editor_subsystem(X.EditorActorSubsystem)
V={'01':('Van','vehVan'),'02':('Car','vehCar'),'03':('Car','vehCar'),'04':('Truck','vehTruck'),'05':('Car','vehCar'),'06':('Car','vehCar'),'07':('Car','vehCar'),'09':('Van','vehVan'),'10':('Bus','vehBus'),'11':('Truck','vehTruck'),'12':('Car','vehCar'),'13':('Car','vehCar')}
def parts(n):
    k,p=V[n]; d=R+'vehicle%s_%s/Mesh/'%(n,k); s='%s_vehicle%s'%(p,n)
    return {'body':d+'SM_%s_No_Wheel'%s,'glass':d+'SM_All_Trans_'+s,'FL':d+'SM_Wheel_Front_L_'+s,'FR':d+'SM_Wheel_Front_R_'+s,'RL':d+'SM_Wheel_Rear_L_'+s,'RR':d+'SM_Wheel_Rear_R_'+s}
def lineup(x0,y0,z0,step=700):
    out=[]
    for i,n in enumerate(V):
        for k,p in parts(n).items():
            m=EA.load_asset(p)
            if not m: out.append('NO '+p); continue
            a=AS.spawn_actor_from_class(X.StaticMeshActor,X.Vector(x0+(i%4)*step*1.6,y0+(i//4)*step*0.8,z0),X.Rotator(0,0,90)); a.static_mesh_component.set_static_mesh(m); a.set_actor_label('TMPCAR_%s_%s'%(n,k)); a.set_folder_path('TMP')
            if n in('05','10'): out.append('%s %s tri %d nan %s mats %s'%(n,k,m.get_num_triangles(0),m.get_editor_property('nanite_settings').enabled,[str(s.material_slot_name) for s in m.static_materials]))
    return out
def clear():
    c=0
    for a in AS.get_all_level_actors():
        if a.get_actor_label().startswith('TMPCAR_'): AS.destroy_actor(a); c+=1
    return c

SM=X.get_editor_subsystem(X.StaticMeshEditorSubsystem)
AT=X.AssetToolsHelpers.get_asset_tools()
D='/Game/Birkun/Cars10/'
COL={'white':(.62,.62,.60),'silver':(.30,.31,.32),'black':(.008,.008,.009),'grey':(.075,.08,.085),'blue':(.012,.03,.09),'red':(.17,.012,.010)}
CARS=['02','03','05','06','07']
def paints():
    out=[]
    for n in V:
        m=EA.load_asset(parts(n)['body'])
        base=[s.material_interface for s in m.static_materials if str(s.material_slot_name)=='veh_carPaint'][0]
        for c,rgb in COL.items():
            p=D+'Mat/MI_P_%s_%s'%(n,c)
            i=EA.load_asset(p) if EA.does_asset_exist(p) else AT.create_asset(p.split('/')[-1],D+'Mat',X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew())
            par=EA.load_asset(R+'Material/MI/MI_Veh_CarPaint') if n in('12','13') else base
            ML.set_material_instance_parent(i,par)
            ML.set_material_instance_vector_parameter_value(i,'BaseColor',X.LinearColor(rgb[0],rgb[1],rgb[2],1))
            EA.save_loaded_asset(i)
        out.append((n,base.get_name(),base.parent.get_name(),[(str(q),round(ML.get_material_instance_scalar_parameter_value(base,q),2)) for q in ML.get_scalar_parameter_names(base) if 'Amt' in str(q) or 'Thresh' in str(q) or 'Mask' in str(q)]))
    return out
def burnt():
    p=D+'Mat/M_Burnt'
    if EA.does_asset_exist(p): EA.delete_asset(p)
    m=AT.create_asset('M_Burnt',D+'Mat',X.Material,X.MaterialFactoryNew()); E=lambda c,x,y:ML.create_material_expression(m,c,x,y)
    m.set_editor_property('two_sided',True)
    pos=E(X.MaterialExpressionLocalPosition,-1200,0)
    def noise(sc,lv,y,lo=0.,hi=1.):
        n=E(X.MaterialExpressionNoise,-900,y); n.set_editor_property('scale',sc); n.set_editor_property('levels',lv); n.set_editor_property('output_min',lo); n.set_editor_property('output_max',hi); n.set_editor_property('noise_function',X.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX3D); ML.connect_material_expressions(pos,'',n,'Position'); return n
    def c3(r,g,b,y): k=E(X.MaterialExpressionConstant3Vector,-700,y); k.set_editor_property('constant',X.LinearColor(r,g,b,1)); return k
    def lerp(a,b,t,x,y): l=E(X.MaterialExpressionLinearInterpolate,x,y); ML.connect_material_expressions(a,'',l,'A'); ML.connect_material_expressions(b,'',l,'B'); ML.connect_material_expressions(t,'',l,'Alpha'); return l
    def sharp(n,mul,add,y):
        a=E(X.MaterialExpressionMultiply,-650,y); a.set_editor_property('const_b',mul); ML.connect_material_expressions(n,'',a,'A'); b=E(X.MaterialExpressionAdd,-550,y); b.set_editor_property('const_b',add); ML.connect_material_expressions(a,'',b,'A'); s=E(X.MaterialExpressionSaturate,-450,y); ML.connect_material_expressions(b,'',s,''); return s
    n1=noise(.03,4,0); n2=noise(.12,3,200); n3=noise(.5,2,400)
    a=lerp(c3(.012,.011,.010,600),c3(.13,.045,.018,700),sharp(n1,3.2,-1.35,0),-300,0)
    b=lerp(a,c3(.24,.22,.20,800),sharp(n2,5,-3.1,200),-150,100)
    ML.connect_material_property(b,'',X.MaterialProperty.MP_BASE_COLOR)
    r=E(X.MaterialExpressionConstant,-150,400); r.set_editor_property('r',.86); ML.connect_material_property(r,'',X.MaterialProperty.MP_ROUGHNESS)
    k=E(X.MaterialExpressionConstant,-150,500); k.set_editor_property('r',.25); ML.connect_material_property(k,'',X.MaterialProperty.MP_METALLIC)
    m.set_editor_property('used_with_instanced_static_meshes',True); m.set_editor_property('used_with_nanite',True)
    ML.recompile_material(m); EA.save_loaded_asset(m); return 'burnt ok'
def export(n,pct=.10):
    import os
    q=D+'Tmp/T_%s'%n; src=parts(n)['body']
    m=EA.load_asset(q) if EA.does_asset_exist(q) else EA.duplicate_asset(src,q)
    s=m.get_editor_property('nanite_settings'); s.set_editor_property('fallback_percent_triangles',pct)
    try: s.set_editor_property('fallback_target',X.NaniteFallbackTarget.PERCENT_TRIANGLES)
    except Exception as e: print(e)
    SM.set_nanite_settings(m,s,True); t=m.get_num_triangles(0)
    o='D:/Birkun/Tools/v10/crash_in'; os.makedirs(o,exist_ok=True)
    k=X.AssetExportTask(); k.object=m; k.filename='%s/%s.fbx'%(o,n); k.automated=True; k.prompt=False; k.replace_identical=True
    f=X.FbxExportOption(); f.collision=False; f.level_of_detail=False; f.vertex_color=True; k.options=f; k.exporter=X.StaticMeshExporterFBX()
    return n,t,X.Exporter.run_asset_export_task(k)

def wrecks():
    import glob,os
    out=[]
    for f in sorted(glob.glob('D:/Birkun/Tools/v10/crash_out/*.fbx')):
        s=os.path.basename(f)[:-4]; n=s.split('_')[2]; p=D+'Wreck/'+s
        if not EA.does_asset_exist(p):
            t=X.AssetImportTask(); t.filename=f; t.destination_path=D+'Wreck'; t.destination_name=s; t.automated=True; t.replace_existing=True; t.save=False
            o=X.FbxImportUI(); o.import_mesh=True; o.import_as_skeletal=False; o.import_materials=False; o.import_textures=False; o.import_animations=False; o.mesh_type_to_import=X.FBXImportType.FBXIT_STATIC_MESH
            o.static_mesh_import_data.combine_meshes=True; o.static_mesh_import_data.auto_generate_collision=False; o.static_mesh_import_data.normal_import_method=X.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS; o.static_mesh_import_data.build_nanite=True
            t.options=o; AT.import_asset_tasks([t])
        m=EA.load_asset(p); src={str(q.material_slot_name):q.material_interface for q in EA.load_asset(parts(n)['body']).static_materials}
        names=[str(q.material_slot_name) for q in m.static_materials]
        for i,q in enumerate(names):
            b=src.get(q) or src.get(q.split('.')[0]) 
            if b: m.set_material(i,b)
        ns=m.get_editor_property('nanite_settings')
        if not ns.enabled: ns.enabled=True; SM.set_nanite_settings(m,ns,True)
        b=m.get_bounding_box(); EA.save_loaded_asset(m); out.append((s,m.get_num_triangles(0),ns.enabled,(round(b.min.x),round(b.min.y),round(b.min.z)),(round(b.max.x),round(b.max.y),round(b.max.z)),[q for q in names if q not in src]))
        open('D:/Birkun/Tools/v10/wr.txt','a').write(str(out[-1])+'\n')
    open('D:/Birkun/Tools/v10/wr.txt','a').write('DONE\n')
def show_wrecks(x0,y0,z0):
    k=0
    for n in ('02','03','05','06','07','01'):
        for j,w in enumerate(('front','rear','roll')):
            m=EA.load_asset(D+'Wreck/SM_WR_%s_%s'%(n,w)); a=AS.spawn_actor_from_class(X.StaticMeshActor,X.Vector(x0+k*320,y0+j*650,z0),X.Rotator(0,0,60)); c=a.static_mesh_component; c.set_static_mesh(m); a.set_actor_label('TMPCAR_W%s%s'%(n,w))
            if j==2:
                for i in range(len(m.static_materials)): c.set_material(i,EA.load_asset(D+'Mat/M_Burnt'))
            else:
                col=list(COL)[(k+j)%6]; i=[str(q.material_slot_name) for q in m.static_materials].index('veh_carPaint'); c.set_material(i,EA.load_asset(D+'Mat/MI_P_%s_%s'%(n,col)))
        k+=1

def fix_slots():
    out=[]
    for a in EA.list_assets(D+'Wreck'):
        m=EA.load_asset(a); n=m.get_name().split('_')[2]
        src={q.material_interface.get_name():(q.material_interface,str(q.material_slot_name)) for q in EA.load_asset(parts(n)['body']).static_materials if q.material_interface}
        L=list(m.static_materials); miss=[]
        for i,q in enumerate(L):
            k=str(q.material_slot_name); 
            if k in src: q.material_interface=src[k][0]; q.material_slot_name=src[k][1]
            elif not k.startswith('veh'): miss.append(k)
            L[i]=q
        m.set_editor_property('static_materials',L); EA.save_loaded_asset(m); out.append((m.get_name(),miss,[str(q.material_slot_name) for q in m.static_materials][:4]))
    return out

def spawn_cars(LIM=None):
    import bk_city, ue_v9c, collections, time
    t0=time.time(); J=json.load(open('D:/Birkun/Tools/v10/street/streets.json')); r=random.Random(77)
    BB={}
    def bb(p):
        if p not in BB: b=EA.load_asset(p).get_bounding_box(); BB[p]=(b.min.to_tuple(),b.max.to_tuple())
        return BB[p]
    WC=['02','03','05','06','07']; cn=list(COL); cw=(.48,.17,.12,.12,.06,.05); G=collections.defaultdict(list); BX=[]; st=collections.Counter()
    for (k,x,y,a,pose,rn) in J['cars'][:LIM]:
        z=ue_v9c.ground(x*100,-y*100)
        if z is None or z>60: st['none']+=1; continue
        yaw=-math.degrees(a); col=r.choices(cn,cw)[0]; roll=pitch=0.; dz=-1.; wreck=None; glass=True; burn=False; miss=set()
        if k=='C': n=r.choices(WC+['12','13'],(.16,.26,.2,.2,.18,.04,.03))[0]
        elif k=='V': n=r.choices(('01','09','04'),(.4,.25,.35))[0]
        else: n=r.choices(('10','11'),(.6,.4))[0]
        can=n in WC+['04']
        if pose=='crash':
            if k=='C' and not can: n=r.choice(WC); can=True
            if k=='V' and r.random()<.6: n='04'; can=True
            if can: wreck=r.choices(('front','rear','roll'),(.6,.32,.08))[0]; glass=False
            pitch=r.gauss(0,.8); roll=r.gauss(0,.8)
            if can and r.random()<.22: w=r.choice(('FL','FR') if wreck=='front' else ('RL','RR')); miss.add(w); pitch=(-3.2 if w[0]=='F' else 3.0); roll=(-2.6 if w[1]=='L' else 2.6); dz=-7
        elif pose=='burnt':
            burn=True; glass=False; dz=-12; roll=r.gauss(0,1.2)
            if k=='C' and not can: n=r.choice(WC); can=True
            if can: wreck=r.choice(('front','roll','rear','roll'))
            if r.random()<.5: miss.add(r.choice(('FL','FR','RL','RR')))
        elif pose in('side','roof'):
            if not can: n=r.choice(WC) if k=='C' else '04'; can=True
            wreck='roll'; glass=False
        P=parts(n); body=D+'Wreck/SM_WR_%s_%s'%(n,wreck) if wreck else P['body']; lo,hi=bb(body); X0,Y0=x*100,-y*100; ca,sa=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        if pose=='side':
            s=r.choice((1,-1)); roll=90*s+r.gauss(0,3); h=hi[1] if s>0 else -lo[1]; dz=h-4; off=-s*hi[2]*.5; X0+=-sa*off; Y0+=ca*off; pitch=0
            dims=(hi[0]-lo[0],hi[2],2*h*.95)
        elif pose=='roof': roll=180+r.gauss(0,2.5); pitch=r.gauss(0,1.5); dz=hi[2]-5; dims=(hi[0]-lo[0],hi[1]-lo[1],hi[2]*.95)
        else: dims=(hi[0]-lo[0],hi[1]-lo[1],hi[2])
        row=(X0,Y0,z+dz,yaw,roll,pitch); d0=math.hypot(x,y)
        G['B',n,wreck or '','burn' if burn else ('orig' if n in('12','13') and not wreck else col)].append(row)
        for w in('FL','FR','RL','RR'):
            if w not in miss: G['W',n,w,'burn' if burn else ''].append(row)
        if glass and EA.does_asset_exist(P['glass']) and d0<1400: G['G',n,'',''].append(row)
        BX.append((x*100,-y*100,z,yaw,dims,pose)); st[pose]+=1
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label() in('CityCars10','CityCarBoxes'): AS.destroy_actor(a)
    h=bk_city.holder('CityCars10','City/Streets'); BM=EA.load_asset(D+'Mat/M_Burnt'); T=X.Transform; VV=X.Vector; RR=X.Rotator
    for (kind,n,w,c),rows in sorted(G.items()):
        p=parts(n)['glass'] if kind=='G' else parts(n)[w] if kind=='W' else (D+'Wreck/SM_WR_%s_%s'%(n,w) if w else parts(n)['body']); m=EA.load_asset(p)
        if not m: st['nomesh '+p]+=1; continue
        q=bk_city.comp(h,'_'.join(filter(None,(kind,n,w,c)))); q.set_editor_property('static_mesh',m); q.set_editor_property('mobility',X.ComponentMobility.STATIC); q.set_collision_profile_name('NoCollision'); q.set_editor_property('can_ever_affect_navigation',False)
        q.set_editor_property('affect_distance_field_lighting',False); q.set_editor_property('cast_shadow',kind!='G'); cu={'G':7000,'W':26000,'B':130000}[kind]; q.set_editor_property('instance_start_cull_distance',int(cu*.8)); q.set_editor_property('instance_end_cull_distance',cu)
        try: q.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
        except Exception: pass
        q.add_instances([T(VV(*e[:3]),RR(e[4],e[5],e[3]),VV(1,1,1)) for e in rows],False,True,False)
        if c=='burn':
            for i in range(len(m.static_materials)): q.set_material(i,BM)
        elif kind=='B' and c in COL:
            for i,s in enumerate(m.static_materials):
                if str(s.material_slot_name)=='veh_carPaint': q.set_material(i,EA.load_asset(D+'Mat/MI_P_%s_%s'%(n,c)))
    b=bk_city.holder('CityCarBoxes','City/Streets'); q=bk_city.comp(b,'Boxes'); q.set_editor_property('static_mesh',EA.load_asset('/Engine/BasicShapes/Cube')); q.set_editor_property('mobility',X.ComponentMobility.STATIC); q.set_collision_profile_name('BlockAll'); q.set_editor_property('can_ever_affect_navigation',True); q.set_editor_property('cast_shadow',False); q.set_editor_property('hidden_in_game',True); q.set_editor_property('visible',False)
    ts=[]
    for x,y,z,yaw,(L,W,H),pose in BX:
        if pose in('side','roof') or L>900 or H>220: ts.append(T(VV(x,y,z+H/2),RR(0,0,yaw),VV(L*.96/100,W*.94/100,H/100)))
        else:
            ts.append(T(VV(x,y,z+H*.29),RR(0,0,yaw),VV(L*.95/100,W*.92/100,H*.58/100))); ca,sa=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); o=-.04*L; ts.append(T(VV(x+ca*o,y+sa*o,z+H*.74),RR(0,0,yaw),VV(L*.48/100,W*.72/100,H*.46/100)))
    q.add_instances(ts,False,True,False)
    return dict(st),len(G),round(time.time()-t0)
