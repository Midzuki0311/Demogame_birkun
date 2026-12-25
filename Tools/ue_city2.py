import unreal,json,math,struct,array,os,glob
import bk_mats,bk_city,bk_props
from bk_mats import G,X,EA,AT,ML,NZ,TD
AS=bk_city.AS; MP='/Game/Birkun/City2/Mat'; IP='/Game/Birkun/City2/Inter'; FP='/Game/Birkun/City2/Fur'; CP='/Game/Birkun/City2/Far'; KP='/Game/Birkun/City2/Col'; EX=r'D:\Birkun\Assets\Export\city'; DT='D:/Birkun/MapData/kit/'
T=lambda k,s:TD+'/T_'+k+'_'+s
def fin(g,nan=True):
    for u in(X.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,)+((X.MaterialUsage.MATUSAGE_NANITE,) if nan else ()): ML.set_material_usage(g.m,u)
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
def m_in():      # scanned surface laid along the dominant axis, so walls and floors need no uv
    g=G('M_BK_In',MP); wp=g.e('WorldPosition'); n=g.e('VertexNormalWS'); s=g.sp('Tile',2.)
    uv=g.custom('float3 a=abs(N); float2 q=a.z>.6?P.xy:(a.x>a.y?float2(P.y,-P.z):float2(P.x,-P.z)); return q/(S*100);',[('P',wp),('N',n),('S',s)],2)
    D=g.tex('A_D',T('white_plaster_02','D'),uv); O=g.tex('A_ORM',T('white_plaster_02','ORM'),uv,'M'); gr=g.sp('Grey',0)
    g.out(g.custom('float l=dot(D,float3(.3,.59,.11)); l=lerp(max(L,.05),l,K); float3 c=lerp(D,l.xxx/max(L,.05),G)*T; return c*lerp(1,O.r,.7);',[('D',D),('G',gr),('K',g.sp('Contrast',1)),('L',g.sp('AvgLum',.6)),('T',g.vp('Tint',(1,1,1))),('O',O)]),'BASE_COLOR'); g.out(g.custom('return saturate(O.g*R);',[('O',O),('R',g.sp('RoughScale',1))],1),'ROUGHNESS'); g.out(g.f(.4),'SPECULAR'); return fin(g)
def m_solid():
    g=G('M_BK_Solid',MP); rn=g.e('PerInstanceRandom'); lp=g.e('WorldPosition')
    g.out(g.custom('float3 p[6]={float3(.10,.16,.30),float3(.32,.05,.05),float3(.07,.20,.14),float3(.42,.33,.20),float3(.14,.13,.13),float3(.45,.40,.34)}; float3 c=C; if(Q>.5) c=p[(int)floor(frac(R*7.31)*5.99)]; return c;',[('C',g.vp('Color',(.5,.5,.5))),('Q',g.sp('Palette',0)),('R',rn)]),'BASE_COLOR'); g.out(g.sp('Rough',.5),'ROUGHNESS'); g.out(g.sp('Metal',0),'METALLIC'); g.out(g.custom('return C*E;',[('C',g.vp('GlowCol',(1,.9,.75))),('E',g.sp('Glow',0))]),'EMISSIVE_COLOR'); return fin(g)
def m_goods():
    g=G('M_BK_Goods',MP); tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); wp=g.e('WorldPosition')
    g.out(g.custom('float2 U=floor(UV*48+.5)/48; float h=frac(sin(dot(U+floor(R*9)*.137,float2(12.9898,78.233)))*43758.5453); float k=frac(h*17.3+R*3.1); float3 a=.5+.5*cos(6.2831*(k+float3(0,.33,.67))); a=lerp(a,dot(a,.333).xxx,.35); float v=lerp(.10,.75,frac(h*91.7)); a=h>.82?float3(.75,.74,.70):(h<.12?float3(.03,.03,.035):a*v); return a;',[('UV',tc),('R',rn)]),'BASE_COLOR'); g.out(g.f(.55),'ROUGHNESS'); return fin(g)
def m_screen():
    g=G('M_BK_Screen',MP); tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); ti=g.e('Time')
    g.out(g.custom(NZ+'float2 q=UV*float2(5,3)+float2(t*.25+R*40,R*17); float a=z.n(q),b=z.n(q*2.3+7); float3 c=lerp(float3(.02,.10,.35),float3(.9,.45,.12),smoothstep(.35,.75,a)); c=lerp(c,float3(.1,.6,.45),smoothstep(.55,.8,b)); float off=step(.62,frac(R*11.7)); return c*2.2*(1-off);',[('UV',tc),('R',rn),('t',ti)]),'EMISSIVE_COLOR'); g.out(g.f(.01),'BASE_COLOR'); g.out(g.f(.08),'ROUGHNESS'); return fin(g)
def m_glass():
    g=G('M_BK_GlassIn',MP); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True)
    try: m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE)
    except Exception as e: print(e)
    g.out(g.vp('Color',(.05,.09,.09)),'BASE_COLOR'); fr=g.e('Fresnel'); g.out(g.custom('return lerp(.13,.62,saturate(F));',[('F',fr)],1),'OPACITY'); g.out(g.f(.04),'ROUGHNESS'); g.out(g.f(.7),'SPECULAR'); return fin(g,False)
def m_far():     # facades of the far city: windows, balconies, shops drawn by the shader from wall coordinates
    g=G('M_BK_Far',MP); tc=g.e('TextureCoordinate'); vc=g.e('VertexColor'); wp=g.e('WorldPosition')
    code=NZ+'''float ty=C.r,ti=floor(C.g*255+.5)/255,se=floor(C.b*255+.5)/255; float2 q=UV; q.y=1-q.y; float2 f=frac(q),i=floor(q); float r=frac(sin(dot(i+se*91.7,float2(12.9898,78.233)))*43758.5453),r2=frac(r*57.31),r3=frac(r*131.7); float2 fw=fwidth(q); float far=saturate(max(fw.x,fw.y)*1.35-.15);
int T=ty<.15?0:(ty<.35?1:(ty<.55?2:(ty<.75?3:(ty<.9?4:5))));
float3 pal[12]={float3(.52,.44,.34),float3(.40,.30,.23),float3(.55,.52,.46),float3(.33,.20,.14), float3(.50,.46,.39),float3(.56,.50,.38),float3(.42,.43,.42),float3(.53,.42,.32), float3(.56,.53,.47),float3(.48,.40,.30),float3(.36,.37,.38),float3(.55,.47,.36)};
int b=T==0?0:(T==1?4:8); float3 w=pal[b+(int)floor(ti*3.99)]*lerp(.52,.82,frac(se*7.7)); if(T==5) w=lerp(float3(.30,.32,.34),float3(.42,.40,.36),ti);
float4 R_=T==0?float4(.30,.72,.30,.78):(T==1?float4(.20,.80,.30,.86):(T==2?float4(.14,.86,.26,.86):(T==3?float4(.07,.93,.16,.92):(T==4?float4(.05,.95,.05,.95):float4(.05,.95,.68,.90)))));
float on=1; if(T==0) on=step(.38,r); if(q.y<0||i.x<0) on=0; float bal=0; if(T==1&&i.y>0&&frac(i.x*.25+floor(se*4)*.25)<.3){bal=1; R_=float4(.05,.95,.44,.92);} if((T==1&&se>.6||T==3)&&i.y<1&&q.y>=0){R_=float4(.05,.95,.10,.80); on=1;}
float ins=step(R_.x,f.x)*step(f.x,R_.y)*step(R_.z,f.y)*step(f.y,R_.w)*on; float2 g_=(f-R_.xz)/(R_.yw-R_.xz); float mul=max(step(abs(g_.x-.5),.025),step(abs(g_.y-.72),.018)); float edge=1-step(.05,g_.x)*step(g_.x,.95)*step(.05,g_.y)*step(g_.y,.95); float fr=ins*saturate(max(mul,edge));
float gl=ins*(1-fr); float n=z.n(P.xy/310+P.z/500+99)*.6+z.n(float2(P.x+P.y,P.z)/47+99)*.4; float drt=smoothstep(.5,.95,n)*.35+saturate(1-P.z/90)*.35; w*=.86+.28*n; w=lerp(w,w*float3(.5,.45,.38),drt); w*=1-.35*smoothstep(.94,1,f.y)*step(1,T); if(bal>0&&f.y<.44&&f.y>.06&&f.x>.04&&f.x<.96) w=lerp(float3(.50,.48,.44),float3(.25,.32,.34),step(.6,r2))*(.8+.3*step(.5,frac(f.x*9)));
float sh=step(R_.x,f.x)*step(f.x,R_.y)*on*smoothstep(.06,0,R_.z-f.y)*step(f.y,R_.z); w*=1-.3*sh;
float3 room=lerp(float3(.035,.042,.05),float3(.10,.085,.065),r2)*(.6+.8*g_.y); room=lerp(room,float3(.30,.26,.21)*(.8+.3*sin(f.x*60)),step(.55,r3)*step(abs(g_.x-.5),.5)*smoothstep(.22,.26,abs(g_.x-.5))); float lit=step(.80,frac(r*7.77+.13)); float3 frame=T==4?float3(.05,.05,.06):float3(.42,.41,.39);
float cov=(R_.y-R_.x)*(R_.w-R_.z)*on; float3 c=lerp(w,frame,fr); c=lerp(c,room,gl); float3 av=lerp(w,float3(.06,.065,.07),cov*.85); c=lerp(c,av,far); '''
    ins=[('UV',tc),('C',vc),('P',wp)]
    g.out(g.custom(code+'return c;',ins),'BASE_COLOR'); g.out(g.custom(code+'float3 L=lerp(float3(1,.62,.30),float3(.70,.85,1),step(.8,r3))*(.5+.8*g_.y); return lerp(L*gl*lit,float3(1,.68,.38)*cov*.12,far)*E;',ins+[('E',g.sp('Glow',.55))]),'EMISSIVE_COLOR'); g.out(g.custom(code+'return lerp(lerp(.88,.08,gl),lerp(.88,.35,cov),far);',ins,1),'ROUGHNESS'); return fin(g)
def m_ground():      # soil, dry grass and yards seen from the street and from the air
    g=G('M_BK_FarGround',MP); wp=g.e('WorldPosition')
    g.out(g.custom(NZ+'float2 p=P.xy+2e6; float a=z.n(p/2300)*.6+z.n(p/700)*.4,b=z.n(p/90)*.5+z.n(p/23)*.3+z.n(p/6)*.2,c=z.n(p/9000); float3 gr=lerp(float3(.030,.046,.014),float3(.085,.088,.036),b); float3 so=lerp(float3(.105,.088,.064),float3(.175,.155,.122),b); float3 k=lerp(so,gr,saturate(smoothstep(.36,.56,a*.75+c*.25)*(1-Y)+Q)); return k*(.75+.5*b);',[('P',wp),('Q',g.sp('Grass',0)),('Y',g.sp('Yard',.15))]),'BASE_COLOR'); g.out(g.f(.93),'ROUGHNESS'); g.out(g.f(.15),'SPECULAR'); return fin(g)
def m_roof():
    g=G('M_BK_FarRoof',MP); vc=g.e('VertexColor'); wp=g.e('WorldPosition'); n=g.e('VertexNormalWS')
    g.out(g.custom(NZ+'float3 p[5]={float3(.23,.22,.21),float3(.30,.12,.07),float3(.10,.17,.25),float3(.33,.31,.28),float3(.12,.20,.13)}; float a=z.n(P.xy/130+99),b=z.n(P.xy/37+9); float3 c=C.r<.15?p[(int)floor(min(.999,floor(C.g*255+.5)/255)*4.99)]:lerp(float3(.13,.125,.12),float3(.25,.235,.21),C.g); if(C.r<.15){ float2 t=normalize(N.xy+1e-4); float s=frac(dot(P.xy,float2(-t.y,t.x))/18); c*=.72+.4*smoothstep(0,.5,s)*smoothstep(1,.5,s)*2*.6; } return c*(.7+.5*a+.15*b);',[('P',wp),('N',n),('C',vc)]),'BASE_COLOR'); g.out(g.f(.8),'ROUGHNESS'); return fin(g)
def mats():
    A,S,Go,Sc,Gl,Fa,Ro=m_in(),m_solid(),m_goods(),m_screen(),m_glass(),m_far(),m_roof(); I=lambda n,k,s,t=(1,1,1): bk_mats.inst(n,A,{'A':k},s,{'Tint':t},MP); q=lambda n,s,v,gv=None: bk_mats.inst(n,S,None,s,dict(Color=v,**({'GlowCol':gv} if gv else {})),MP); M={}
    M['IN_Marble']=I('IN_Marble','granite_tile_03',dict(Tile=2.4,RoughScale=.45,Grey=.7,AvgLum=.45),(.62,.58,.50)); M['IN_Marble2']=I('IN_Marble2','granite_tile_03',dict(Tile=3,RoughScale=.5,Grey=.9,AvgLum=.45),(.30,.27,.24)); M['IN_Tile']=I('IN_Tile','granite_tile_03',dict(Tile=1.2,RoughScale=.6,Grey=.8,AvgLum=.45),(.42,.38,.33)); M['IN_Wood']=I('IN_Wood','wood_floor_deck',dict(Tile=1.8,RoughScale=.75),(1,.78,.58)); M['IN_Stone']=I('IN_Stone','brushed_concrete',dict(Tile=2,Grey=.6,AvgLum=.5),(.42,.40,.37)); M['IN_Step']=q('IN_Step',dict(Rough=.35,Metal=.8),(.22,.22,.23))
    for n,t in(('IN_Wall',(.70,.66,.58)),('IN_WallA',(.24,.36,.38)),('IN_WallB',(.55,.34,.20)),('IN_WallC',(.42,.44,.32)),('IN_WallH',(.48,.52,.44)),('IN_White',(.74,.73,.70)),('IN_Ceil',(.72,.71,.68))): M[n]=I(n,'white_plaster_02',dict(Tile=2.5,Grey=.95,AvgLum=.62,Contrast=.22 if n in('IN_White','IN_Ceil') else .45),t)
    M.update(IN_Frame=q('IN_Frame',dict(Rough=.5),(.30,.18,.10)),IN_Door=q('IN_Door',dict(Rough=.45),(.14,.07,.04)),IN_Steel=q('IN_Steel',dict(Rough=.28,Metal=.95),(.50,.50,.52)),IN_Dark=q('IN_Dark',dict(Rough=.45),(.025,.026,.03)),IN_LED=q('IN_LED',dict(Glow=9),(.5,.5,.5),(1,.86,.68)),IN_Sign=q('IN_Sign',dict(Glow=7),(.8,.8,.8),(1,.95,.85)),IN_Sky=q('IN_Sky',dict(Glow=1.1),(.3,.4,.5),(.55,.68,.90)),IN_Glass=Gl,IN_Bronze=EA.load_asset('/Game/Birkun/Park/Mat/MK_Bronze'),COL=q('COL',{},(.5,.5,.5)))
    M.update(FU_White=q('FU_White',dict(Rough=.45),(.62,.61,.58)),FU_Wood=I('FU_Wood','weathered_planks',dict(Tile=1.4,Grey=.7,AvgLum=.35,RoughScale=.8),(.34,.20,.11)),FU_WoodD=q('FU_WoodD',dict(Rough=.4),(.06,.030,.018)),FU_Fabric=q('FU_Fabric',dict(Rough=.92,Palette=1),(.2,.2,.3)),FU_Metal=q('FU_Metal',dict(Rough=.32,Metal=.9),(.42,.42,.43)),FU_Dark=q('FU_Dark',dict(Rough=.4),(.015,.015,.017)),FU_Screen=Sc,FU_Goods=Go,FU_LED=q('FU_LED',dict(Glow=6),(.8,.8,.8),(1,.90,.74)),FU_Glass=Gl,FU_Skin=q('FU_Skin',dict(Rough=.6),(.5,.35,.25)),FU_Stone=I('FU_Stone','granite_tile_03',dict(Tile=3,Grey=.9,AvgLum=.45,RoughScale=.5),(.38,.36,.33)),FU_Water=EA.load_asset('/Game/Birkun/Park/Mat/P_Water'),FU_Planet=q('FU_Planet',dict(Rough=.7,Palette=1),(.4,.3,.2)))
    M.update(LM_White=I('LM_White','white_plaster_02',dict(Tile=6,Grey=.9,AvgLum=.62),(.80,.79,.75)),LM_Blue=q('LM_Blue',dict(Rough=.28),(.015,.21,.30)),LM_Conc=I('LM_Conc','brushed_concrete',dict(Tile=5,Grey=.6,AvgLum=.5),(.52,.49,.44)),LM_Window=EA.load_asset(bk_city.KM+'MK_GlassTower'),LM_Gold=q('LM_Gold',dict(Rough=.3,Metal=.9),(.65,.42,.13)),LM_Red=q('LM_Red',dict(Rough=.5,Glow=.6),(.45,.03,.02),(1,.06,.04)))
    L=EA.load_asset; M.update(F_Wall=Fa,F_Roof=Ro,F_Asphalt=L(bk_city.KM+'MI_G_Asphalt'),F_Pave=L(bk_city.KM+'MI_G_Pave'),F_Ground=L(bk_city.KM+'MI_G_Ground'),F_Grass=L(bk_city.KM+'MI_G_Grass'),F_Water=L('/Game/Birkun/Materials/MI_Water'),F_Line=L('/Game/Birkun/Materials/MI_Line'),F_Rail=L(bk_city.KM+'MI_G_Roof'))
    print('mats',len(M),[k for k,v in M.items() if not v]); return M
def twosided():      # see-through and two-sided copies of the facade materials for the open buildings
    out={}; Gl=EA.load_asset(MP+'/M_BK_GlassIn')
    for n in('MK_Wall','MK_Trim','MK_Frame','MK_Metal','MK_Dark','MK_Panjara','MK_Door','MK_WallW','MK_TrimW','MK_Slate','MK_Bronze'):
        s=next((p for p in('/Game/Birkun/Materials/Kit/'+n,'/Game/Birkun/Park/Mat/'+n) if EA.does_asset_exist(p)),None)
        if not s: print('no',n); continue
        d=MP+'/OP_'+n; m=EA.load_asset(d) if EA.does_asset_exist(d) else EA.duplicate_asset(s,d); o=m.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided',True); o.set_editor_property('two_sided',True); m.set_editor_property('base_property_overrides',o); ML.update_material_instance(m); EA.save_loaded_asset(m); out[n]=m
    out['MK_Glass']=out['MK_GlassTower']=Gl; out['MK_LED']=EA.load_asset('/Game/Birkun/Materials/M_BK_LED'); return out
def imp(f,dest,M,nan=lambda n:True,coll=None):
    r=[]; miss=set()
    for p in bk_city.fbx(os.path.join(EX,f),dest):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        def fn(s,nm):
            a=M.get(s.split('.')[0]); 
            if not a: miss.add(s)
            return a
        bk_city.slots(m,fn); glass=any('Glass' in str(s.material_slot_name) or 'Water' in str(s.material_slot_name) for s in m.static_materials); bk_city.nanite(m,nan(m.get_name()) and not glass)
        if coll:
            b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            try: b.set_editor_property('double_sided_geometry',True)
            except Exception as e: print('ds',e)
        r.append(m)
    EA.save_directory(dest); print(f,len(r),'missing',miss); return r
def inter(M):
    imp('inter.fbx',IP,M,coll=True); imp('col.fbx',KP,M,nan=lambda n:False,coll=True); imp('fur.fbx',FP,M); imp('signs.fbx',FP,M); imp('landmarks.fbx',CP,M,coll=True)
def kill(pre):
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith(pre): AS.destroy_actor(a)
def spawn(m,label,folder,coll='BlockAll',nav=True,vis=True,shadow=True):
    a=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); a.set_actor_label(label); a.set_folder_path(folder); c=a.static_mesh_component; c.set_collision_profile_name(coll); c.set_editor_property('can_ever_affect_navigation',nav); c.set_editor_property('affect_distance_field_lighting',False); c.set_editor_property('cast_shadow',shadow)
    if not vis: c.set_editor_property('visible',False); c.set_editor_property('cast_shadow',False)
    return a
HARD=('Counter','Gondola','Shelf','Rack','Bookcase','Stall','Table','Fountain','Kitchen','Sofa','Bed','Cabinet','ScreenWall','Fridge','HM_TV')
def place_inter(OP):
    kill(('IN_','COL_','BK_Bld','CityInside','CityOpen','INL_'))
    for p in EA.list_assets(IP):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh): spawn(m,'IN_'+m.get_name(),'City/Inside')
    for p in EA.list_assets(KP):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh): spawn(m,'COL_'+m.get_name(),'City/Collision',vis=False)
    I=bk_city.read(DT+'inter.bin'); h=bk_city.holder('CityInside','City/Inside'); miss=[]
    for k,rows in I.items():
        m=next((EA.load_asset(q) for q in(FP+'/SM_'+k,'/Game/Birkun/Props/Mesh/SM_'+k,'/Game/Birkun/Park/Mesh/SM_'+k) if EA.does_asset_exist(q)),None)
        if not m: miss.append(k); continue
        hard=any(q in k for q in HARD) and not k.startswith('PH_')
        if hard and bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m)
        bk_city.ism(h,'I_'+k,m,rows,2,coll=hard,cull=None if k.startswith(('TX','FU_Panel','FU_P','FU_Sun')) else 9000,shadow='Panel' not in k and 'TX_' not in k,df=False)
    print('inside',sum(map(len,I.values())),'missing',miss)
    J=bk_city.read(DT+'inst.bin'); o=bk_city.holder('CityOpen','City/Kit'); a=bk_city.holder('CityFacades','City/Kit'); n=0
    for k,rows in J.items():
        op=k.startswith('Open_'); b=k[5:] if op else k; m=EA.load_asset('/Game/Birkun/Kit/SM_'+b)
        if op:
            d=IP+'/SM_Open_'+b; q=EA.load_asset(d) if EA.does_asset_exist(d) else EA.duplicate_asset('/Game/Birkun/Kit/SM_'+b,d); bk_city.nanite(q,False); bk_city.slots(q,lambda s,nm:OP.get(s.split('.')[0])); EA.save_loaded_asset(q); m=q
        bk_city.ism(o if op else a,k,m,rows); n+=len(rows)
    for p in EA.list_assets('/Game/Birkun/Shell'):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh): lb='BK_'+m.get_name(); [AS.destroy_actor(q) for q in list(AS.get_all_level_actors()) if q.get_actor_label()==lb]; spawn(m,lb,'City/Shell','NoCollision',False)
    print('facades',n); [q.set_actor_location(X.Vector(0,0,1.6),False,True) for q in AS.get_all_level_actors() if q.get_actor_label()=='IN_SM_IN_Planet']
    for i,(nm,x,y,z,I_,r,cr,cg,cb) in enumerate(json.load(open(DT+'inter_lights.json'))):
        l=AS.spawn_actor_from_class(X.PointLight,X.Vector(x,y,z)); l.set_actor_label('INL_%s_%d'%(nm,i)); l.set_folder_path('Lights/Inside'); c=l.point_light_component; c.set_editor_property('mobility',X.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units',X.LightUnits.CANDELAS); LF=dict(Mall=3.2 if r==2400 else 7.5,Bozor=6,Uy=5,Nest=7,Galereya=4,Kafe=4,Planet=1.2).get(nm,3); c.set_intensity(I_*.55*LF); c.set_editor_property('source_radius',40.); c.set_editor_property('soft_source_radius',60.); c.set_light_color(X.LinearColor(cr,cg,cb,1)); c.set_attenuation_radius(r*dict(Mall=1.45,Bozor=1.4,Uy=1.3).get(nm,1.2)); c.set_cast_shadows(False); c.set_editor_property('max_draw_distance',3600 if nm=='Mall' else 7000); c.set_editor_property('max_distance_fade_range',1500)
def far(M,tag,lo,hi):
    import time
    for f in sorted(glob.glob(EX+r'\city_%s_*.fbx'%tag))[lo:hi]:
        t=time.time(); n=0
        for p in bk_city.fbx(f,CP):
            m=EA.load_asset(p.split('.')[0])
            if not isinstance(m,X.StaticMesh): continue
            q=m.get_name(); x,y=[(int(v)-50+.5)*1000 for v in q.split('_')[2:4]]
            if tag=='CG' or math.hypot(x,y)<4200: m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            n+=1
        X.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
        open(r'D:\Birkun\Tools\far.log','a').write('%s %d %.1f s\n'%(os.path.basename(f),n,time.time()-t))
        X.SystemLibrary.collect_garbage()
def far_mats():
    L=lambda q:EA.load_asset(q); K=bk_city.KM
    return dict(F_Wall=L(MP+'/M_BK_Far'),F_Roof=L(MP+'/M_BK_FarRoof'),F_Asphalt=L(K+'MI_G_Asphalt'),F_Pave=L(K+'MI_G_Pave'),F_Ground=L(MP+'/F_Ground'),F_Grass=L(MP+'/F_Grass'),F_Water=L('/Game/Birkun/Materials/MI_Water'),F_Line=L('/Game/Birkun/Materials/MI_Line'),F_Rail=L(K+'MI_G_Roof'))
def place_far():
    kill(('FAR_','LM_','CityFarTrees')); n=0; FM=far_mats()
    for p in EA.list_assets(CP):
        m=EA.load_asset(p); q=m.get_name() if m else ''
        if q.startswith(('SM_CG','SM_CB')):
            x,y=[(int(v)-50+.5)*1000 for v in q.split('_')[2:4]]; near=math.hypot(x,y)<4200; A=spawn(m,'FAR_'+q[3:],'City/Far','BlockAll' if near or q.startswith('SM_CG') else 'NoCollision',abs(x)<3500 and abs(y)<3500,shadow=q.startswith('SM_CB')); n+=1; [A.static_mesh_component.set_material(i,FM.get(str(z.material_slot_name).split('.')[0])) for i,z in enumerate(m.static_materials)]
    for k,x,y,yaw in(('TVTower',3075,3446,0),('Chorsu',-1076,1358,0),('Minor',2270,2314,0),('HotelUz',2903,-342,90),('Arch',1760,142,90)):
        m=EA.load_asset(CP+'/SM_LM_'+k); a=spawn(m,'LM_'+k,'City/Landmarks'); a.set_actor_location_and_rotation(X.Vector(x*100,-y*100,0),X.Rotator(0,0,yaw),False,True)
    b=open('D:/Birkun/MapData/kit/city_trees.bin','rb').read(); v=array.array('f',b); T=[v[i:i+4] for i in range(0,len(v),4)]; R={0:[],1:[],2:[]}
    for x,y,s,t in T:
        if (x*x+y*y>16e6 and s>.5) or (x*x+y*y>64e6 and s>.25): continue
        k=int(s*997)%3; z=(1.9 if t==0 else 1.25 if t==1 else 1.7)*(.75+.5*s); R[k].append((x*100,-y*100,0,s*360,z,z,z*1.08,.02+.45*(s*7%1),s))
    h=bk_city.holder('CityFarTrees','City/Far')
    for k,r in R.items():
        if r: c=bk_city.ism(h,'FT%d'%k,EA.load_asset('/Game/Birkun/Park/Mesh/SM_PK_Tree_%d'%k),r,2,cull=250000); c.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
    print('far actors',n,'trees',len(T))

def fix_far():
    g=m_ground(); m_far(); m_roof(); bk_mats.inst('F_Ground',g,None,{'Grass':0,'Yard':.1},{},MP); bk_mats.inst('F_Grass',g,None,{'Grass':1},{},MP); FM=far_mats(); print([k for k,v in FM.items() if not v]); n=0
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        if l.startswith('FAR_CG'):
            c=a.static_mesh_component
            for i,z in enumerate(c.static_mesh.static_materials): c.set_material(i,FM.get(str(z.material_slot_name).split('.')[0]))
            n+=1
    for k in('PG_SM_PG_Old_Ground','PG_SM_PG_Old_Grass'):
        for a in AS.get_all_level_actors():
            if a.get_actor_label()==k: a.static_mesh_component.set_material(0,FM['F_Grass' if 'Grass' in k else 'F_Ground'])
    for k in('TVTower','Chorsu','Minor','HotelUz','Arch'): bk_city.nanite(EA.load_asset(CP+'/SM_LM_'+k),False); EA.save_asset(CP+'/SM_LM_'+k)
    kill(('FAR_Plane',)); a=AS.spawn_actor_from_object(EA.load_asset('/Engine/BasicShapes/Plane'),X.Vector(0,0,-140)); a.set_actor_label('FAR_Plane'); a.set_folder_path('City/Far'); a.set_actor_scale3d(X.Vector(150000,150000,1)); c=a.static_mesh_component; c.set_material(0,FM['F_Ground']); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation',False); c.set_cast_shadow(False); c.set_editor_property('affect_distance_field_lighting',False); print('fixed',n)

def reinter():
    M=mats(); imp('inter.fbx',IP,M,coll=True); imp('col.fbx',KP,M,nan=lambda n:False,coll=True); imp('signs.fbx',FP,M); place_inter(twosided())

def in_mats():
    L=EA.load_asset; M={}
    for p in EA.list_assets(MP):
        n=p.split('/')[-1].split('.')[0]
        if n.startswith('IN_'): M[n]=L(p)
    M['IN_Glass']=L(MP+'/M_BK_GlassIn'); M['IN_Bronze']=L('/Game/Birkun/Park/Mat/MK_Bronze'); return M
