import unreal,json
import bk_mats,bk_city,bk_props
from bk_mats import G,X,EA,ML,AT,NZ
AS=bk_city.AS; MP='/Game/Birkun/Park/Mat'; PH=r'D:\Birkun\Assets\PolyHaven\textures'
def tex():
    import os; fs=[]
    for k in ('Grass004','Grass001','Tiles107'):
        for a,b in(('Color','D'),('NormalDX','N'),('Roughness','R')):
            f=os.path.join(PH,'acg_'+k,'%s_2K-JPG_%s.jpg'%(k,a)); n='T_%s_%s'%(k,b)
            if os.path.exists(f) and not EA.does_asset_exist(bk_mats.TD+'/'+n): fs.append((f,n))
    bk_mats.imp(fs,bk_mats.TD); bk_mats.import_surfaces(); print('tex',len(fs))
    for k in ('Grass004','Grass001','Tiles107'):
        a=EA.load_asset(bk_mats.TD+'/T_%s_R'%k)
        if a: a.set_editor_property('srgb',False); EA.save_loaded_asset(a)
T=bk_mats.TD+'/T_'
def m_leaf():
    g=G('M_BK_LeafSolid'); m=g.m; m.set_editor_property('two_sided',True); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    uv=g.e('TextureCoordinate'); cd=g.e('PerInstanceCustomData',data_index=0,const_default_value=.1); wp=g.e('WorldPosition')
    A,B,C,D=[g.vp(n,v) for n,v in(('C0',(.07,.16,.02)),('C1',(.30,.30,.02)),('C2',(.075,.012,.022)),('C3',(.10,.20,.03)))]; fx=g.sp('UseGroups',1)
    c=g.custom(NZ+'float k=floor(saturate(S)*3.999); float f=frac(S*4); float3 c=k<1?A:(k<2?B:(k<3?C:D)); c=lerp(A,c,Q); c*=lerp(.72,1.3,UV.x)*lerp(.62,1.18,UV.y)*lerp(.85,1.15,f); c=lerp(c,c*float3(1.35,1.05,.5),step(.93,UV.x)*.7); return c;',[('S',cd),('A',A),('B',B),('C',C),('D',D),('Q',fx),('UV',uv),('P',wp)])
    g.out(c,'BASE_COLOR'); g.out(g.custom('return C*float3(1.25,1.15,.6)*T;',[('C',c),('T',g.sp('Through',.75))]),'SUBSURFACE_COLOR'); g.out(g.sp('Rough',.52),'ROUGHNESS'); g.out(g.f(.35),'SPECULAR'); return g.done()
def m_water():
    g=G('M_BK_Lake'); wp=g.e('WorldPosition'); ti=g.e('Time'); cv=g.e('CameraVectorWS')
    # slow crossing ripples; the pool floor is seen through them
    n=g.custom(NZ+'float2 p=P.xy/100+900; float2 e=float2(.06,0); float3 r=0; float2 q; float h0,hx,hy; for(int i=0;i<3;i++){ float s=(i==0?1.1:(i==1?3.1:7.7)); float a=(i==0?.5:(i==1?.32:.16)); float2 v=(i==0?float2(.22,.13):(i==1?float2(-.3,.21):float2(.5,-.42))); h0=z.n(p*s+v*t); hx=z.n((p+e.xy)*s+v*t); hy=z.n((p+e.yx)*s+v*t); r.xy+=float2(h0-hx,h0-hy)*a/.06*.16; } return normalize(float3(r.xy*K,1));',[('P',wp),('t',ti),('K',g.sp('Ripple',.75))])
    fl=g.custom('float3 v=normalize(-V); float2 off=(v.xy+N.xy*1.6)/max(.22,-v.z)*Dp; return (P.xy+off)/(S*100);',[('V',cv),('N',n),('Dp',g.sp('Depth',55)),('P',wp),('S',g.sp('Tile',1.6))],2)
    d=g.tex('Floor',T+'Tiles107_D',fl)
    ca=g.custom(NZ+'float2 p=P.xy/100+N.xy*2+900; float a=z.n(p*1.7+t*.35),b=z.n(p*1.9-t*.31+4); float c=1-abs(a-b)*4.2; return pow(saturate(c),5);',[('P',wp),('N',n),('t',ti)],1)
    lum=g.custom('float l=dot(D,float3(.33,.33,.33)); float f=pow(1-saturate(abs(V.z)),3); return lerp(A,B,f)*(.72+l*.5)*(1+C*.55);',[('D',d),('V',cv),('A',g.vp('Shallow',(.015,.34,.40))),('B',g.vp('Deep',(.004,.10,.15))),('C',ca)])
    g.out(g.custom('return C*.45;',[('C',lum)]),'BASE_COLOR'); g.out(g.custom('return C*E;',[('C',lum),('E',g.sp('Glow',.9))]),'EMISSIVE_COLOR'); g.out(g.f(.05),'ROUGHNESS'); g.out(g.f(.5),'SPECULAR'); g.out(n,'NORMAL'); return g.done()
def mats():
    gr=EA.load_asset('/Game/Birkun/Materials/M_BK_Ground'); wl=EA.load_asset('/Game/Birkun/Materials/M_BK_Wall'); si=EA.load_asset('/Game/Birkun/Props/Mat/../../Materials/M_BK_Simple') or EA.load_asset('/Game/Birkun/Materials/M_BK_Simple'); L,WA=m_leaf(),m_water()
    I=lambda n,p,t=None,s=None,v=None: bk_mats.inst(n,p,t,s,v,MP); M={}
    M['P_Lawn']=I('P_Lawn',gr,{'A':'grass_ground','B':'leafy_grass'},dict(TileA=2.2,TileB=3,Mix=.22,Wet=0,Vary=.35),{'Tint':(.42,.72,.22)})
    M['P_Bed']=I('P_Bed',gr,{'A':'sparse_grass','B':'sparse_grass'},dict(TileA=1.4,TileB=1.4,Mix=0,Wet=0,Vary=.4),{'Tint':(.42,.30,.24)})
    M['P_Path']=I('P_Path',gr,{'A':'granite_tile_03','B':'concrete_pavement'},dict(TileA=2.0,TileB=3,Mix=.12,Wet=.24,Vary=.25),{'Tint':(1.45,1.38,1.25)})
    M['P_Track']=I('P_Track',gr,{'A':'rubberized_track','B':'running_track'},dict(TileA=1.6,TileB=3,Mix=.25,Wet=.22,Vary=.25),{'Tint':(1.0,.62,.58)})
    M['P_Rubber']=I('P_Rubber',gr,{'A':'rubberized_track','B':'rubberized_track'},dict(TileA=1.6,TileB=1.6,Mix=0,Wet=.1,Vary=.3),{'Tint':(.9,1.0,.5)})
    M['P_Deck']=I('P_Deck',gr,{'A':'wood_floor_deck','B':'weathered_planks'},dict(TileA=1.6,TileB=2,Mix=.12,Wet=.30,Vary=.3),{'Tint':(1.0,.80,.70)})
    M['P_Step']=M['P_Path']; M['P_Bench']=M['P_Deck']
    M['P_Curb']=I('P_Curb',gr,{'A':'brushed_concrete','B':'brushed_concrete'},dict(TileA=1.5,TileB=1.5,Mix=0,Wet=.1,Vary=.3),{'Tint':(1.5,1.46,1.38)}); M['P_Rim']=M['P_Curb']
    M['P_Pool']=I('P_Pool',si,None,dict(Rough=.2,Dust=.1,Glow=.25),{'Color':(.02,.30,.34),'GlowCol':(.02,.5,.6)}); M['P_LakeBed']=M['P_Pool']; M['P_Water']=I('P_Water',WA)
    q=lambda n,s,v: I(n,si,None,s,v)
    lf=lambda n,v,s=None: I(n,L,None,s or {},v)
    M.update({'MV_Leaf':lf('MV_Leaf',{}),'MV_Core':q('MV_Core',dict(Rough=.9,Dust=0),{'Color':(.010,.018,.005)}),'MV_Bark':q('MV_Bark',dict(Rough=.9,Dust=.25),{'Color':(.10,.075,.055)}),'MV_Stake':q('MV_Stake',dict(Rough=.85,Dust=.2),{'Color':(.22,.14,.075)}),
     'MV_Flower':lf('MV_Flower',{'C0':(.62,.02,.07),'C1':(.55,.02,.16),'C2':(.7,.66,.6),'C3':(.60,.10,.24)}),'MV_Lav':lf('MV_Lav',{'C0':(.16,.08,.42)},{'UseGroups':0}),'MV_Grass':lf('MV_Grass',{'C0':(.065,.165,.018)},{'UseGroups':0,'Through':.9}),
     'MV_Sail':q('MV_Sail',dict(Rough=.75,Dust=.10),{'Color':(.78,.77,.72)}),'MV_Pole':q('MV_Pole',dict(Rough=.35,Metal=.8,Dust=.15),{'Color':(.5,.5,.5)}),'MV_Black':q('MV_Black',dict(Rough=.45,Metal=.4,Dust=.2),{'Color':(.012,.012,.013)}),'MV_Steel':q('MV_Steel',dict(Rough=.3,Metal=1,Dust=.15),{'Color':(.45,.45,.46)}),'MV_WoodRail':q('MV_WoodRail',dict(Rough=.5,Dust=.15),{'Color':(.16,.075,.035)}),
     'MV_WarmLED':q('MV_WarmLED',dict(Glow=22,Dust=0),{'Color':(.6,.55,.45),'GlowCol':(1,.66,.34)}),'MV_CoolLED':q('MV_CoolLED',dict(Glow=26,Dust=0),{'Color':(.6,.6,.6),'GlowCol':(.72,.86,1)}),
     'MV_Cube':q('MV_Cube',dict(Glow=7,Dust=0),{'Color':(.5,.4,.55),'GlowCol':(.62,.06,1)}),
     'MK_WallW':bk_mats.inst('MK_WallW',wl,{'A':'white_plaster_02'},dict(Tile=2.5,Grey=.8,Dirt=.32,AvgLum=.62),{'TintA':(.70,.66,.56),'TintB':(.74,.72,.66),'TintC':(.62,.54,.42)}),'MK_TrimW':bk_mats.inst('MK_TrimW',wl,{'A':'white_plaster_rough_01'},dict(Tile=2,Grey=.9,Dirt=.35,AvgLum=.6),{'TintA':(.78,.75,.68),'TintB':(.80,.79,.74),'TintC':(.74,.68,.58)}),
     'MK_Slate':q('MK_Slate',dict(Rough=.45,Dust=.15),{'Color':(.035,.036,.042)}),'MK_Bronze':q('MK_Bronze',dict(Rough=.38,Metal=.55,Dust=.2),{'Color':(.085,.046,.028)}),'MK_LED':led()})
    return M
def led():
    g=G('M_BK_LED'); cd=g.e('PerInstanceCustomData',data_index=0,const_default_value=.9); wp=g.e('WorldPosition'); ti=g.e('Time')
    g.out(g.custom('float h=saturate(P.z/11000); float3 a=lerp(float3(.12,1,.62),float3(.85,1,1),h); float3 b=float3(1,.03,.02); float3 w=float3(1,.72,.42); float3 c=S<.25?a:(S<.6?lerp(float3(.1,.45,1),float3(.9,.95,1),h):(S<.85?b:w)); float s=.75+.25*sin(P.z/900-t*1.2); return c*s*G;',[('S',cd),('P',wp),('t',ti),('G',g.sp('Glow',14))]),'EMISSIVE_COLOR'); g.out(g.f(.05),'BASE_COLOR'); return g.done()
def import_kit(M):
    import os
    for f in ('kit.fbx','shell.fbx','park_kit.fbx','park_ground.fbx'):
        d={'kit.fbx':'/Game/Birkun/Kit','shell.fbx':'/Game/Birkun/Shell','park_kit.fbx':'/Game/Birkun/Park/Mesh','park_ground.fbx':'/Game/Birkun/Park/Ground'}[f]; miss=set(); n=0
        for p in bk_city.fbx(os.path.join(r'D:\Birkun\Assets\Export',f),d):
            m=EA.load_asset(p.split('.')[0])
            if not isinstance(m,X.StaticMesh): continue
            def fn(s,nm):
                s=s.split('.')[0]
                if s=='MK_Glass' and '_Glass_' in nm: s='MK_GlassTower'
                if s in M: return M[s]
                s={'MS_Shell':'MK_Dark','MS_Roof':'MI_G_Roof','O_Asphalt':'MI_G_Asphalt','O_Pave':'MI_G_Pave','O_Ground':'MI_G_Ground','O_Grass':'MI_G_Grass'}.get(s,s)
                a=EA.load_asset(bk_city.KM+s) if EA.does_asset_exist(bk_city.KM+s) else (EA.load_asset('/Game/Birkun/Materials/'+s.replace('O_','MI_')) if EA.does_asset_exist('/Game/Birkun/Materials/'+s.replace('O_','MI_')) else None)
                if not a: miss.add(s)
                return a
            bk_city.slots(m,fn); bk_city.nanite(m,not('Water' in m.get_name())); n+=1
            if f=='park_ground.fbx': m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        EA.save_directory(d); print(f,n,'missing',miss)
def place():
    bk_city.place()
    for q in list(AS.get_all_level_actors()):
        l=q.get_actor_label()
        if l.startswith(('BK_Gnd','BK_Tree','PG_')): AS.destroy_actor(q)
    for p in EA.list_assets('/Game/Birkun/Park/Ground'):
        m=EA.load_asset(p)
        if not isinstance(m,X.StaticMesh): continue
        s=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); n=m.get_name(); s.set_actor_label('PG_'+n); s.set_folder_path('City/Park'); c=s.static_mesh_component; solid=not any(k in n for k in('Water','Line','Curb')); c.set_collision_profile_name('BlockAll' if solid else 'NoCollision'); c.set_editor_property('can_ever_affect_navigation',solid)
        if 'Water' in n: c.set_editor_property('cast_shadow',False)
    I=bk_city.read(r'D:\Birkun\MapData\kit\park.bin'); a=bk_city.holder('CityPark','City/Park'); miss=[]
    CULL={'Lawn':5200,'Lavender':14000,'Rose':16000,'Mound':20000}; HARD=('Bench','Bin','Lamp','Rail','Islet','Tree_','Thuja','Barrier','Bloom','MilCrate','CafeTable')
    for k,rows in I.items():
        m=EA.load_asset('/Game/Birkun/Park/Mesh/SM_'+k) or EA.load_asset(bk_props.PP+'/Mesh/SM_'+k)
        if not m: miss.append(k); continue
        cu=next((v for q,v in CULL.items() if q in k),None); hard=any(q in k for q in HARD)
        if hard and bk_city.SM.get_simple_collision_count(m)==0:
            if 'Tree_' in k or 'Bloom' in k: pass
            else: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
        c=bk_city.ism(a,k,m,rows,2,coll=hard and 'Tree_' not in k and 'Bloom' not in k,cull=cu,shadow='Lawn' not in k,df=False)
        c.set_editor_property('shadow_cache_invalidation_behavior',X.ShadowCacheInvalidationBehavior.STATIC)
    print('park',sum(map(len,I.values())),'missing',miss)
