import unreal,os,json
import bk_mats,bk_city
from bk_mats import G,X,EA,AT,ML,TD
AS=bk_city.AS; TP='/Game/Birkun/Props/Tex'; MP='/Game/Birkun/Props/Mat'; PP='/Game/Birkun/Props'
def import_tex():
    d=r'D:\Birkun\Assets\Export\tex'; fs=[(os.path.join(d,f),f[:-4]) for f in sorted(os.listdir(d)) if f.endswith('.png') and 'facade' not in f and 'electricity' not in f and 'chainlink' not in f and not EA.does_asset_exist(TP+'/'+f[:-4])]
    bk_mats.imp(fs,TP); print('prop textures',len(fs)); EA.save_directory(TP)
def m_prop():
    g=G('M_BK_Prop'); a=TP+'/T_concrete_road_barrier'; tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom')
    D=g.tex('A_D',a+'_D',tc); N=g.tex('A_N',a+'_N',tc,'N'); O=g.tex('A_ORM',a+'_ORM',tc,'M')
    g.out(g.custom('return D*T*(.82+.32*R)*lerp(1,O.r,.8);',[('D',D),('T',g.vp('Tint',(1,1,1))),('R',rn),('O',O)]),'BASE_COLOR'); g.out(g.custom('return saturate(O.g*S);',[('O',O),('S',g.sp('RoughScale',1))],1),'ROUGHNESS'); g.out(O,'METALLIC','B'); g.out(N,'NORMAL'); return g.done()
def m_leaf():
    g=G('M_BK_Foliage'); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided',True); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); m.set_editor_property('opacity_mask_clip_value',.4)
    a=TP+'/T_grass_medium_01'; tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); D=g.tex('A_D',a+'_D',tc); N=g.tex('A_N',a+'_N',tc,'N'); O=g.tex('A_ORM',a+'_ORM',tc,'M')
    t1=g.vp('TintA',(.85,.95,.6)); t2=g.vp('TintB',(1.15,1.0,.55)); br=g.sp('Bright',1)
    c=g.custom('float3 c=D*lerp(A,B,saturate(R*1.25-.12))*S; return c;',[('D',D),('A',t1),('B',t2),('R',rn),('S',br)])
    g.out(c,'BASE_COLOR'); g.out(g.custom('return C*T;',[('C',c),('T',g.sp('Through',.55))]),'SUBSURFACE_COLOR'); g.out(D,'OPACITY_MASK','A'); g.out(g.custom('return saturate(O.g*.9+.08);',[('O',O)],1),'ROUGHNESS'); g.out(N,'NORMAL'); g.out(g.f(.25),'SPECULAR')
    wp=g.e('WorldPosition'); lp=g.e('LocalPosition') if hasattr(X,'MaterialExpressionLocalPosition') else g.e('PreSkinnedPosition'); ti=g.e('Time')
    g.out(g.custom('float h=saturate(L.z/60.0); float s=sin(t*1.7+P.x*.004+P.y*.003)+.5*sin(t*3.9+P.x*.02); return float3(s*.8,s*.5,-abs(s)*.12)*h*h*W;',[('P',wp),('L',lp),('t',ti),('W',g.sp('Wind',4))]),'WORLD_POSITION_OFFSET'); return g.done()
def m_simple():
    g=G('M_BK_Simple'); cd=g.e('PerInstanceCustomData',data_index=1,const_default_value=.4); wp=g.e('WorldPosition')
    A,B,C,D=[g.vp(n,v) for n,v in(('ColA',(.60,.60,.58)),('ColB',(.035,.037,.04)),('ColC',(.20,.21,.23)),('ColD',(.12,.02,.018)))]; pal=g.sp('Palette',0); base=g.vp('Color',(.02,.02,.02)); du=g.sp('Dust',.3)
    dm=g.custom(bk_mats.NZ+'float2 q=P.xy+P.zz*1.3+90000; float n=z.n(q/42)*.6+z.n(q/11)*.4; return saturate(smoothstep(.45,.95,n)+saturate(1-P.z/50.0)*.7)*D;',[('D',du),('P',wp)],1)
    g.out(g.custom('float3 p=C<.42?A:(C<.6?B:(C<.86?E:F)); float3 c=lerp(K,p,Q); return lerp(c,float3(.24,.20,.15),saturate(M));',[('A',A),('B',B),('E',C),('F',D),('C',cd),('K',base),('Q',pal),('M',dm)]),'BASE_COLOR')
    g.out(g.custom('return saturate(R+M*.6);',[('R',g.sp('Rough',.3)),('M',dm)],1),'ROUGHNESS'); g.out(g.sp('Metal',0),'METALLIC'); g.out(g.custom('return C*E;',[('C',g.vp('GlowCol',(1,.75,.45))),('E',g.sp('Glow',0))]),'EMISSIVE_COLOR'); return g.done()
def materials():
    P,L,S=m_prop(),m_leaf(),m_simple(); info=json.load(open(r'D:\Birkun\Assets\Export\tex\tex.json')); out={}
    for n,i in info.items():
        if not EA.does_asset_exist(TP+'/T_'+n+'_D'): continue
        leaf=i['alpha'] and 'glass' not in n; m=bk_mats.inst('MI_'+n,L if leaf else P,folder=MP); 
        for s in('D','N','ORM'):
            if EA.does_asset_exist(TP+'/T_'+n+'_'+s): ML.set_material_instance_texture_parameter_value(m,'A_'+s,EA.load_asset(TP+'/T_'+n+'_'+s))
        if leaf and any(q in n for q in('tree','jacaranda','searsia')): ML.set_material_instance_scalar_parameter_value(m,'Wind',0); ML.set_material_instance_scalar_parameter_value(m,'Bright',1.0)
        ML.update_material_instance(m); EA.save_loaded_asset(m); out[n]=m
    q=lambda n,s,v=None: bk_mats.inst(n,S,None,s,v,MP)
    out.update({'MC_Paint':q('MC_Paint',dict(Palette=1,Rough=.18,Metal=.35,Dust=.35)),'MC_Glass':q('MC_Glass',dict(Rough=.05,Dust=.22),{'Color':(.006,.009,.011)}),'MC_Black':q('MC_Black',dict(Rough=.5,Dust=.35),{'Color':(.012,.012,.013)}),'MC_Chrome':q('MC_Chrome',dict(Rough=.2,Metal=1,Dust=.25),{'Color':(.55,.55,.57)}),'MC_Light':q('MC_Light',dict(Rough=.06,Metal=.3,Dust=.15),{'Color':(.7,.72,.74)}),'MC_Tail':q('MC_Tail',dict(Rough=.1,Dust=.2),{'Color':(.25,.008,.008)}),'MC_Tyre':q('MC_Tyre',dict(Rough=.85,Dust=.5),{'Color':(.014,.014,.014)}),'MC_Plate':q('MC_Plate',dict(Rough=.4),{'Color':(.6,.6,.58)}),'MC_LampLED':q('MC_LampLED',dict(Glow=60,Dust=0),{'Color':(.5,.5,.5)}),'_glass':q('MC_ClearGlass',dict(Rough=.08,Dust=.15,Glow=.0),{'Color':(.05,.055,.055)}),'_bulb':q('MC_Bulb',dict(Glow=25,Dust=0),{'Color':(.5,.5,.5)})})
    return out
ALIAS={'wooden_picnic_table_table':'wooden_picnic_table_top','tire_r13_01':'old_tyre','grass_bermuda_01_sphere':'grass_bermuda_01'}
def pick(M,s):
    s=ALIAS.get(s,s)
    for k in(s,s.split('.')[0]):
        if k in M: return M[k]
    if 'glass' in s: return M['_glass']
    if 'bulb' in s: return M['_bulb']
    if s.startswith('MK_'): return EA.load_asset(bk_city.KM+s)
    c=[k for k in M if k.startswith(s) or s.startswith(k)]; return M[max(c,key=len)] if c else None
def meshes(M,only=None):
    R=r'D:\Birkun\Assets\Export'; n=0; miss=set()
    L=[(k,os.path.join(R,k,k+'.fbx')) for k in sorted(os.listdir(R)) if os.path.exists(os.path.join(R,k,k+'.fbx'))]+[('carlamp',os.path.join(R,'carlamp.fbx'))]
    for k,f in L:
        if only and k not in only: continue
        if not only and k in('flood_lights','grass_bermuda_01'): continue
        for p in bk_city.fbx(f,PP+'/Mesh'):
            m=EA.load_asset(p.split('.')[0])
            if not isinstance(m,X.StaticMesh): continue
            def fn(s,nm):
                a=pick(M,s)
                if not a: miss.add(s)
                return a
            bk_city.slots(m,fn); big='Tree' in m.get_name() and 'Bush' not in m.get_name()
            s=bk_city.SM.get_nanite_settings(m); s.set_editor_property('enabled',True)
            if any(q in m.get_name() for q in('Tree','Shrub','Grass','Weed','Dandelion','Nettle')):
                for a,v in(('shape_preservation',getattr(getattr(X,'NaniteShapePreservation',None),'VOXELIZE',None)),('preserve_area',True)):
                    try:
                        if v is not None: s.set_editor_property(a,v)
                    except Exception as e: miss.add(a)
            if big: s.set_editor_property('fallback_percent_triangles',.02)
            bk_city.SM.set_nanite_settings(m,s,True); n+=1
        EA.save_directory(PP+'/Mesh')
    print('meshes',n,'missing',miss)
CULL={'Grass':6500,'Weed':6500,'Dandelion':5000,'ShrubC':6000,'Branches':9000}
def place():
    I=bk_city.read(r'D:\Birkun\MapData\kit\props.bin'); a=bk_city.holder('CityProps','City/Kit'); mi=[]
    for k,rows in I.items():
        nm='SM_'+k; m=EA.load_asset(PP+'/Mesh/'+nm)
        if not m: mi.append(k); continue
        cu=next((v for q,v in CULL.items() if q in k),None); small=cu is not None
        bk_city.ism(a,k,m,rows,2,coll=False,cull=cu,shadow=not('Weed' in k or 'Dandelion' in k),df=False)
    for q in AS.get_all_level_actors():
        if q.get_actor_label().startswith(('BK_Prop','BK_Tree')): q.static_mesh_component.set_editor_property('visible',False)
    print('placed',sum(map(len,I.values())),'missing',mi)
