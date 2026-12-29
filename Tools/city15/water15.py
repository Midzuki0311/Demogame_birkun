# UE: water that lets the light in (single layer water), the stream of the canals and the concrete of their walls
import sys,traceback
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,ML,NZ
out=open(r'D:\Birkun\Tools\v13\water15.txt','w',encoding='utf-8')
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
MA='/Game/Birkun/Materials'
def water():
    
    if EA.does_asset_exist(MA+'/M_BK_Water16'): return EA.load_asset(MA+'/M_BK_Water16')
    g=G('M_BK_Water16',MA); m=g.m
    m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_SINGLE_LAYER_WATER); m.set_editor_property('blend_mode',X.BlendMode.BLEND_OPAQUE); m.set_editor_property('two_sided',False)
    wp=g.e('WorldPosition'); ti=g.e('Time'); uv=g.e('TextureCoordinate'); cam=g.e('CameraPositionWS'); cv=g.e('CameraVectorWS')
    p=g.custom('return lerp(P.xy/100+900,UV,U);',[('P',wp),('UV',uv),('U',g.sp('UseUV',0))],2); fl=g.vp('Flow',(.25,.12,0)); fo=g.sp('Foam',0)
    W=NZ+'''struct W_{ float n(float2 q){ Z z; return z.n(q);}
float2 g(float2 q,float2 F,float t,float d,float S){ float2 o=0; q=q*S-F*t*.55*S; float v=length(F)+.15;
 const float f[8]={.8,1.45,2.3,3.7,5.9,9.1,14.3,22}; const float a[8]={.42,.40,.36,.33,.27,.20,.12,.07}; const float r[8]={.3,2.0,-.9,1.1,2.9,-.2,.75,-1.7};
 for(int i=0;i<8;i++){ float2 D=float2(cos(r[i]),sin(r[i])); float2 E=float2(-D.y,D.x); float k=f[i]; float b=dot(E,q)*k*.41+i*2.1+t*.13*k; float p=dot(D,q)*k+1.5*sin(b)+.8*sin(b*.37+dot(D,q)*k*.23)+t*sqrt(k)*1.25; float m=saturate(1.35-d*k*S/170); o+=(D*cos(p)+E*.41*1.5*cos(b)*cos(p))*a[i]*m; } return o*(.55+.9*n(q*.23+3)); } }; W_ w;
'''
    n=g.custom(W+'float d=distance(P,V)/100; float2 s=w.g(Q0,F.xy,t,d,S)*K; return normalize(float3(-s,1));',[('Q0',p),('P',wp),('V',cam),('t',ti),('F',fl),('K',g.sp('Ripple',.10)),('S',g.sp('Scale',1))])
    foam=g.custom(W+'float2 q=Q0-F.xy*t; float s=w.n(q*float2(1.6,9)*S+w.n(q*3)*2)*.6+w.n(q*float2(7,17)*S)*.4; return smoothstep(.66,.86,s)*A;',[('Q0',p),('t',ti),('F',fl),('A',fo),('S',g.sp('Scale',1))],1)
    ca=g.custom(W+'float2 q=Q0*1.9-F.xy*t*.6; float a=w.n(q+t*.33+N.xy*3),b=w.n(q*1.13-t*.29+4+N.xy*3); float c=pow(saturate(1-abs(a-b)*3.4),3); return (1+c*C).xxx;',[('Q0',p),('t',ti),('F',fl),('N',n),('C',g.sp('Caustic',1.2))])
    g.out(g.custom('return float3(.62,.64,.60);',[('F',foam)]),'BASE_COLOR'); g.out(g.custom('return lerp(R,.75,saturate(F*1.5));',[('F',foam),('R',g.sp('Rough',.045))],1),'ROUGHNESS'); g.out(g.f(.255),'SPECULAR'); g.out(n,'NORMAL'); g.out(foam,'OPACITY')
    o=g.e('SingleLayerWaterMaterialOutput'); g.c(g.vp('Scatter',(.0022,.0034,.0024)),o,'ScatteringCoefficients'); g.c(g.vp('Absorb',(.013,.006,.009)),o,'AbsorptionCoefficients'); g.c(g.f(.35),o,'PhaseG'); g.c(ca,o,'ColorScaleBehindWater')
    try: m.set_editor_property('refraction_method',X.RefractionMode.RM_INDEX_OF_REFRACTION); g.out(g.sp('IOR',1.25),'REFRACTION')
    except Exception as e: log('refr',e)
    ML.set_material_usage(m,X.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); ML.recompile_material(m); EA.save_loaded_asset(m); return m
def inst(path,parent,s,v):
    d,n=path.rsplit('/',1)
    if EA.does_asset_exist(path): i=EA.load_asset(path); ML.set_material_instance_parent(i,parent); ML.clear_all_material_instance_parameters(i)
    else: i=bk_mats.AT.create_asset(n,d,X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(i,parent)
    for a,b in s.items(): ML.set_material_instance_scalar_parameter_value(i,a,b)
    for a,b in v.items(): ML.set_material_instance_vector_parameter_value(i,a,X.LinearColor(*b,1))
    ML.update_material_instance(i); EA.save_loaded_asset(i); return i
try:
    m=water(); log('errors',ML.get_statistics(m).num_pixel_shader_instructions if hasattr(ML,'get_statistics') else '')
    inst(MA+'/MI_Water',m,dict(Ripple=.085,Foam=.03,Scale=.8,Caustic=.35,Rough=.035),dict(Flow=(.45,.25,0),Scatter=(.0019,.0033,.0026),Absorb=(.0140,.0058,.0090)))
    inst('/Game/Birkun/Park/Mat/P_Water',m,dict(Ripple=.055,Foam=0,Scale=1.2,Caustic=1.6,Rough=.03),dict(Flow=(.10,.06,0),Scatter=(.0006,.0017,.0019),Absorb=(.0085,.0021,.0016)))
    inst(MA+'/AQ_Water',m,dict(Ripple=.075,Foam=.07,Scale=2.2,UseUV=1,Caustic=1.1,Rough=.045),dict(Flow=(.80,0,0),Scatter=(.0024,.0040,.0040),Absorb=(.0075,.0034,.0044)))
    In=EA.load_asset('/Game/Birkun/City2/Mat/M_BK_In'); So=EA.load_asset('/Game/Birkun/City2/Mat/M_BK_Solid')
    bk_mats.inst('AQ_Conc',In,{'A':'brushed_concrete'},dict(Tile=1.6,Grey=1,AvgLum=.127,Contrast=.8),{'Tint':(.31,.30,.275)},MA); bk_mats.inst('AQ_Bank',In,{'A':'brushed_concrete'},dict(Tile=4,Grey=1,AvgLum=.127,Contrast=.9),{'Tint':(.24,.235,.205)},MA); bk_mats.inst('AQ_Pipe',So,None,dict(Rough=.9),dict(Color=(.004,.004,.004)),MA)
    [EA.delete_asset(MA+'/'+q) for q in('M_BK_Water14','M_BK_Water15') if EA.does_asset_exist(MA+'/'+q)]; log('WATER OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
