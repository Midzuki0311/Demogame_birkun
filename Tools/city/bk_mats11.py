import unreal,os
EA=unreal.EditorAssetLibrary; AT=unreal.AssetToolsHelpers.get_asset_tools(); ML=unreal.MaterialEditingLibrary
X=unreal
def imp(files,dest):
    ts=[]
    for f,n in files:
        t=unreal.AssetImportTask(); t.filename=f; t.destination_path=dest; t.destination_name=n; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    AT.import_asset_tasks(ts)
    for f,n in files:
        a=EA.load_asset(dest+'/'+n)
        if not a: print('missing',n); continue
        if n.endswith('_N'): a.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_NORMALMAP); a.set_editor_property('srgb',False)
        elif n.endswith('_ORM'): a.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_MASKS); a.set_editor_property('srgb',False)
        else: a.set_editor_property('srgb',True)
R=r'D:\Birkun\Assets\PolyHaven\textures'; TD='/Game/Birkun/Surfaces'
def import_surfaces():
    fs=[]
    for k in sorted(os.listdir(R)):
        d=os.path.join(R,k)
        for f in os.listdir(d):
            b=os.path.splitext(f)[0]
            s={'Diffuse':'_D','nor_dx':'_N','arm':'_ORM'}.get(b)
            if s and not EA.does_asset_exist(TD+'/T_'+k+s): fs.append((os.path.join(d,f),'T_'+k+s))
    imp(fs,TD); print('surfaces',len(fs)); EA.save_directory(TD)
class G:
    def __init__(s,name,folder='/Game/Birkun/Materials'):
        p=folder+'/'+name
        if EA.does_asset_exist(p): s.m=EA.load_asset(p); ML.delete_all_material_expressions(s.m)
        else: s.m=AT.create_asset(name,folder,X.Material,X.MaterialFactoryNew())
        s.y=0
    def e(s,cls,**k):
        n=ML.create_material_expression(s.m,getattr(X,'MaterialExpression'+cls),-900+(s.y%4)*200,s.y*60-600); s.y+=1
        for a,b in k.items(): n.set_editor_property(a,b)
        return n
    def c(s,a,b,pin='',out=''): 
        if not ML.connect_material_expressions(a,out,b,pin): print('CONNECT FAIL',a.get_class().get_name(),'->',b.get_class().get_name(),pin)
    def out(s,a,prop,o=''): 
        if not ML.connect_material_property(a,o,getattr(X.MaterialProperty,'MP_'+prop)): print('PROP FAIL',prop)
    def f(s,v): return s.e('Constant',r=v)
    def op(s,cls,a,b,ao='',bo=''):
        n=s.e(cls); s.c(a,n,'A',ao); s.c(b,n,'B',bo); return n
    def sp(s,n,v,g='BK'): return s.e('ScalarParameter',parameter_name=n,default_value=v,group=g)
    def vp(s,n,v,g='BK'): return s.e('VectorParameter',parameter_name=n,default_value=X.LinearColor(*v,1),group=g)
    def tex(s,n,path,uv=None,kind='D'):
        t=s.e('TextureSampleParameter2D',parameter_name=n,texture=EA.load_asset(path)); t.set_editor_property('sampler_type',{'D':X.MaterialSamplerType.SAMPLERTYPE_COLOR,'N':X.MaterialSamplerType.SAMPLERTYPE_NORMAL,'M':X.MaterialSamplerType.SAMPLERTYPE_MASKS}[kind]); t.set_editor_property('sampler_source',X.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if uv: s.c(uv,t,'UVs')
        return t
    def custom(s,code,ins,typ=3):
        n=s.e('Custom',code=code,output_type={1:X.CustomMaterialOutputType.CMOT_FLOAT1,2:X.CustomMaterialOutputType.CMOT_FLOAT2,3:X.CustomMaterialOutputType.CMOT_FLOAT3,4:X.CustomMaterialOutputType.CMOT_FLOAT4}[typ])
        L=[]
        for k,_ in ins: q=X.CustomInput(); q.set_editor_property('input_name',k); L.append(q)
        n.set_editor_property('inputs',L)
        for k,a in ins:
            if isinstance(a,tuple): s.c(a[0],n,k,a[1])
            else: s.c(a,n,k)
        return n
    def done(s,ism=True,nan=True,skel=False):
        for u,on in((X.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,ism),(X.MaterialUsage.MATUSAGE_NANITE,nan)):
            if on: ML.set_material_usage(s.m,u)
        ML.recompile_material(s.m); EA.save_loaded_asset(s.m); return s.m
NZ='struct Z{float h(float2 p){p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x*7.31);} float n(float2 p){float2 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y);}}; Z z;\n'
T=lambda k,s:TD+'/T_'+k+'_'+s
# ---- ground: two scanned layers, macro variation, wet patches
def ground():
    g=G('M_BK_Ground'); wp=g.e('WorldPosition')
    rot=g.sp('Rot',0); def_uv='float a=R*0.0174533; float2 q=float2(P.x*cos(a)-P.y*sin(a),P.x*sin(a)+P.y*cos(a)); return q/(S*100.0);'
    def uv(p): return g.custom(def_uv,[('P',wp),('S',p),('R',rot)],2)
    ta=g.sp('TileA',3.0); tb=g.sp('TileB',4.0); ua=uv(ta); ub=uv(tb); um=uv(g.f(37)); um2=uv(g.f(11.3))
    A=g.tex('A_D',T('asphalt_02','D'),ua); AN=g.tex('A_N',T('asphalt_02','N'),ua,'N'); AM=g.tex('A_ORM',T('asphalt_02','ORM'),ua,'M')
    B=g.tex('B_D',T('worn_asphalt','D'),ub); BN=g.tex('B_N',T('worn_asphalt','N'),ub,'N'); BM=g.tex('B_ORM',T('worn_asphalt','ORM'),ub,'M')
    mix=g.sp('Mix',.5); wet=g.sp('Wet',.4); tint=g.vp('Tint',(1,1,1)); vary=g.sp('Vary',.5); rs=g.sp('RoughScale',1)
    mask=g.custom(NZ+'float2 p=P.xy+90000; float m=z.n(p/1100)*.5+z.n(p/310)*.32+z.n(p/75)*.18; float w=z.n(p/520+7.3)*.55+z.n(p/170+3.1)*.33+z.n(p/38)*.12; float bl=saturate((m-(1-Mix))*4+.5)*step(.001,Mix); float th=1-Wet*.75; float pud=smoothstep(th,th+.07,w); return float3(bl,pud,m);',[('P',wp),('Mix',mix),('Wet',wet)])
    # street wear: repaired squares, cracks and oil, only where the instance asks for it
    ptc=g.sp('Patches',0); crk=g.sp('Cracks',0)
    we=g.custom(NZ+'if(Pt+Cr<.001) return float3(0,0,0); float a=R*0.0174533; float2 q=float2(P.x*cos(a)-P.y*sin(a),P.x*sin(a)+P.y*cos(a))+3e5; float2 s=float2(610,330); float2 c=floor(q/s); float h=z.h(c); float2 f=frac(q/s); float2 m=float2(.08+.30*z.h(c+7),.08+.30*z.h(c+13)); float2 e=min(f-m,1-m.yx-f)*s; float d=min(e.x,e.y)+ (z.n(q/9)-.5)*5; float on=step(1-.30*Pt,h); float pa=on*smoothstep(0,3,d); float rim=on*(1-smoothstep(0,5,abs(d))); float w1=z.n(q/210)*.62+z.n(q/71)*.26+z.n(q/19)*.12; float w2=z.n(q/96+40)*.6+z.n(q/33+9)*.28+z.n(q/11)*.12; float zone=smoothstep(.45,.7,z.n(q/900+3)); float k=max((1-smoothstep(0,.006,abs(w1-.5)))*.9,(1-smoothstep(0,.009,abs(w2-.52)))*zone); k=max(k*(1-pa),rim*.8)*Cr; float oil=smoothstep(.72,.9,z.n(q/47+77)*.7+z.n(q/13)*.3)*.6*max(Pt,Cr); return float3(pa*(.6+.8*z.h(c+31)),k,oil);',[('P',wp),('R',rot),('Pt',ptc),('Cr',crk)])
    col=g.custom('float3 c=lerp(A,B,K.x)*T; c*=lerp(1,.62+K.z*.75,V); c*=lerp(1,.55,saturate(W.x)); c*=1-.78*W.y; c*=1-.5*W.z; float dk=lerp(1,.38,K.y); return c*dk*lerp(1,lerp(OA.r,OB.r,K.x),.7);',[('A',A),('B',B),('K',mask),('T',tint),('V',vary),('OA',AM),('OB',BM),('W',we)])
    ro=g.custom('float r=saturate(lerp(OA.g,OB.g,K.x)*S); r=lerp(r,.35,W.z); return lerp(r,.06,K.y);',[('OA',AM),('OB',BM),('K',mask),('S',rs),('W',we)],1)
    no=g.custom('float3 n=normalize(lerp(A,B,K.x)); return normalize(lerp(n,float3(0,0,1),K.y*.94));',[('A',AN),('B',BN),('K',mask)])
    g.out(col,'BASE_COLOR'); g.out(ro,'ROUGHNESS'); g.out(no,'NORMAL'); return g.done()
# ---- facade surface: scanned wall, palette per building, dirt near the ground and streaks
def wall():
    g=G('M_BK_Wall'); wp=g.e('WorldPosition'); tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); cd=g.e('PerInstanceCustomData',data_index=0,const_default_value=.5)
    ti=g.sp('Tile',2.5); uv=g.custom('return UV/S+float2(frac(R*7.13),frac(R*3.71));',[('UV',tc),('S',ti),('R',rn)],2)
    D=g.tex('A_D',T('plastered_wall_04','D'),uv); N=g.tex('A_N',T('plastered_wall_04','N'),uv,'N'); M=g.tex('A_ORM',T('plastered_wall_04','ORM'),uv,'M')
    a=g.vp('TintA',(1,.92,.78)); b=g.vp('TintB',(.86,.86,.84)); c=g.vp('TintC',(.92,.74,.58)); gr=g.sp('Grey',.6); di=g.sp('Dirt',.6); mt=g.sp('Metal',0); rs=g.sp('RoughScale',1)
    col=g.custom(NZ+'float l=dot(D,float3(.3,.59,.11)); float3 d=lerp(D,l.xxx/max(A0,.05),G); float3 t=C<.4?A:(C<.72?B:K); float2 q=float2(P.x+P.y+90000,P.z+9000); float s=z.n(q/float2(26,520))*.55+z.n(q/240)*.45; float low=saturate(1-P.z/(120+110*z.n(q.xx/90))); float g=saturate(low*.8+smoothstep(.56,.95,s)*.75)*Di; d*=t; return lerp(d,d*float3(.36,.31,.25),g)*lerp(1,O.r,.8);',
        [('D',D),('A0',g.sp('AvgLum',.55)),('G',gr),('A',a),('B',b),('K',c),('C',cd),('P',wp),('Di',di),('O',M)])
    g.out(col,'BASE_COLOR'); g.out(g.custom('return saturate(O.g*S);',[('O',M),('S',rs)],1),'ROUGHNESS'); g.out(N,'NORMAL'); g.out(mt,'METALLIC'); return g.done()
# ---- windows: fake rooms behind the glass, some with light
ROOM='''float3 d=normalize(-V); d=float3(d.x*SX,-d.y*SY,-abs(d.z)); d.z=min(d.z,-.05);
float2 q=UV*2-1; q.y=-q.y; float3 p=float3(q,0); float dep=1.7; float3 id=1/d;
float tx=(sign(d.x)-p.x)*id.x, ty=(sign(d.y)-p.y)*id.y, tz=(-dep-p.z)*id.z; if(abs(d.x)<1e-4)tx=1e5; if(abs(d.y)<1e-4)ty=1e5;
float t=min(tx,min(ty,tz)); float3 h=p+d*t; float r1=frac(R*17.31),r2=frac(R*41.7),r3=frac(R*93.1);
float3 wc=lerp(float3(.62,.55,.43),float3(.45,.52,.55),r1)*(.7+.5*r2); float3 c;
if(t==ty){ if(d.y>0){ float2 l=abs(float2(h.x,h.z+dep*.5)); c=float3(.75,.73,.68); if(max(l.x/.32,l.y/.12)<1) c=8; } else { c=lerp(float3(.22,.13,.07),float3(.3,.27,.24),r3)*(.8+.3*frac(h.x*3)); } }
else if(t==tx){ c=wc*.8; float2 k=float2(h.z+.9+r2*.3,h.y-.05); if(abs(k.x)<.22&&abs(k.y)<.28) c=lerp(float3(.12,.2,.25),float3(.45,.25,.12),r3); }
else { c=wc; float2 k=float2(h.x-(r1*1.2-.6),h.y+.25); if(abs(k.x)<.33&&k.y<.75){ c=float3(.2,.11,.06)*(1+.4*step(.3,frac(k.y*3))); } if(h.y<-.45&&h.x*sign(r2-.5)>0) c=lerp(float3(.25,.08,.06),float3(.12,.16,.2),r2)*(.8+.4*h.y); }
c*=lerp(1.0,.45,saturate(-h.z/dep));
float cu=smoothstep(.30+r2*.65,.34+r2*.65,abs(q.x)); float fold=.65+.35*sin(q.x*46+r1*9); float3 cc=lerp(float3(.7,.62,.5),float3(.42,.16,.13),step(.6,r3))*fold; c=lerp(c,cc*.75,cu*step(.35,r1)); if(r2>.86) c=float3(.6,.56,.48)*(.75+.25*step(.12,frac(UV.y*22)));
float on=step(1-Lit,frac(R*7.77+.13)); float3 lc=lerp(float3(1,.66,.34),float3(.75,.88,1),step(.82,r3)); return float4(c,on)*float4(lerp(float3(1,1,1),lc,on),1);'''
def glass():
    g=G('M_BK_Window'); tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); cd=g.e('PerInstanceCustomData',data_index=1,const_default_value=.37); wp=g.e('WorldPosition')
    tr=g.e('Transform',transform_source_type=X.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=X.MaterialVectorCoordTransform.TRANSFORM_TANGENT); g.c(g.e('CameraVectorWS'),tr)
    seed=g.custom('return frac(A*13.7+B*5.1);',[('A',rn),('B',cd)],1)
    lit=g.sp('Lit',.22); em=g.sp('Glow',1.6); tint=g.vp('Tint',(.55,.75,.82)); mir=g.sp('Mirror',.0)
    rm=g.custom(ROOM,[('UV',tc),('V',tr),('R',seed),('Lit',lit),('SX',g.sp('SX',1)),('SY',g.sp('SY',1))],4)
    dirt=g.custom(NZ+'float2 q=UV+R*float2(31,77); return saturate(z.n(q*float2(5,2.2))*.6+z.n(q*17)*.4);',[('UV',tc),('R',seed)],1)
    g.out(g.custom('float d=smoothstep(.55,1,M)*.22; return lerp(X.rgb*T*.16*(1-Mi),float3(.35,.31,.26),d);',[('X',rm),('T',tint),('M',dirt),('Mi',mir)]),'BASE_COLOR')
    g.out(g.custom('return X.rgb*T*(X.a*E+.035)*(1-Mi*.6);',[('X',rm),('T',tint),('E',em),('Mi',mir)]),'EMISSIVE_COLOR')
    g.out(g.custom('return .035+smoothstep(.45,1,M)*.22;',[('M',dirt)],1),'ROUGHNESS'); g.out(g.f(1.0),'SPECULAR'); g.out(g.sp('Metal',.0),'METALLIC'); return g.done()
def inst(name,parent,tex=None,sc=None,vec=None,folder='/Game/Birkun/Materials/Kit'):
    p=folder+'/'+name; m=EA.load_asset(p) if EA.does_asset_exist(p) else AT.create_asset(name,folder,X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(m,parent)
    for k,v in (tex or {}).items():
        for s in('D','N','ORM'): ML.set_material_instance_texture_parameter_value(m,k+'_'+s,EA.load_asset(T(v,s)))
    for k,v in (sc or {}).items(): ML.set_material_instance_scalar_parameter_value(m,k,v)
    for k,v in (vec or {}).items(): ML.set_material_instance_vector_parameter_value(m,k,X.LinearColor(*v,1))
    ML.update_material_instance(m); EA.save_loaded_asset(m); return m
def all_mats():
    g=ground(); w=wall(); q=glass()
    inst('MI_G_Asphalt',g,{'A':'asphalt_02','B':'worn_asphalt'},{'TileA':3.5,'TileB':5,'Mix':.45,'Wet':.52,'Vary':.6})
    inst('MI_G_Pave',g,{'A':'granite_tile','B':'concrete_pavers_02'},{'TileA':3,'TileB':3,'Mix':.0,'Wet':.40,'Vary':.45})
    inst('MI_G_Ground',g,{'A':'rectangular_paving','B':'concrete_floor_worn_001'},{'TileA':3,'TileB':4,'Mix':.35,'Wet':.42,'Vary':.6})
    inst('MI_G_Grass',g,{'A':'leafy_grass','B':'sparse_grass'},{'TileA':2.6,'TileB':3.2,'Mix':.5,'Wet':0,'Vary':.7})
    inst('MI_G_Roof',g,{'A':'concrete_floor_worn_001','B':'brushed_concrete'},{'TileA':4,'TileB':4,'Mix':.5,'Wet':.45,'Vary':.7})
    W={'MK_Wall':('plastered_wall_04',dict(Tile=2.5,Grey=.75,Dirt=.75,AvgLum=.55),{'TintA':(.62,.52,.37),'TintB':(.60,.58,.53),'TintC':(.56,.38,.26)}),
       'MK_Trim':('brushed_concrete',dict(Tile=2,Grey=.9,Dirt=.8,AvgLum=.45),{'TintA':(.58,.55,.49),'TintB':(.46,.45,.43),'TintC':(.62,.57,.48)}),
       'MK_Panjara':('concrete_wall_008',dict(Tile=1.5,Grey=.9,Dirt=.6,AvgLum=.5),{'TintA':(.62,.56,.45),'TintB':(.55,.53,.49),'TintC':(.62,.50,.38)}),
       'MK_Frame':('beige_wall_001',dict(Tile=1,Grey=1,Dirt=.5,AvgLum=.6,RoughScale=.55),{'TintA':(.62,.62,.60),'TintB':(.60,.60,.58),'TintC':(.16,.10,.07)}),
       'MK_Metal':('brushed_concrete',dict(Tile=1,Grey=1,Dirt=.5,AvgLum=.45,RoughScale=.6,Metal=.75),{'TintA':(.16,.16,.17),'TintB':(.22,.22,.23),'TintC':(.10,.10,.11)}),
       'MK_Dark':('beige_wall_001',dict(Tile=1,Grey=1,Dirt=.2,AvgLum=.6,RoughScale=.4),{'TintA':(.018,.022,.028),'TintB':(.02,.024,.026),'TintC':(.02,.018,.016)}),
       'MK_Door':('beige_wall_001',dict(Tile=1,Grey=1,Dirt=.6,AvgLum=.6,RoughScale=.8),{'TintA':(.20,.085,.035),'TintB':(.05,.12,.16),'TintC':(.06,.13,.075)})}
    for n,(t,s,v) in W.items(): inst(n,w,{'A':t},s,v)
    inst('MK_Glass',q); inst('MK_GlassTower',q,None,{'Lit':.16,'Glow':1.3,'Mirror':.35},{'Tint':(.42,.66,.78)})
    print('materials ok')
