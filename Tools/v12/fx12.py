import sys,os,glob,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v11'); sys.path.insert(1,r'D:\Birkun\Tools')
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,NZ,ML,AT
P='/Game/Birkun/Break'; V=r'D:\Birkun\Tools\v12'; out=open(V+r'\fx12.txt','w',encoding='utf-8')
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
def usage(g,*u):
    for k in u: ML.set_material_usage(g.m,getattr(X.MaterialUsage,'MATUSAGE_'+k))
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
def put(files,dest):
    ts=[]
    for f in files:
        t=X.AssetImportTask(); t.filename=f; t.destination_path=dest; t.destination_name=os.path.basename(f)[:-4]; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    AT.import_asset_tasks(ts)
def decal_mat():
    g=G('M_Hole',P); g.m.set_editor_property('material_domain',X.MaterialDomain.MD_DEFERRED_DECAL); g.m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT)
    tc=g.e('TextureCoordinate'); cell=g.vp('Cell',(0,0,0)); uv=g.custom('return (UV+floor(C.xy+.5))*.25;',[('UV',tc),('C',cell)],2)
    D=g.e('TextureSampleParameter2D',parameter_name='D',texture=EA.load_asset(P+'/T_Hole_D')); g.c(uv,D,'UVs'); N=g.e('TextureSampleParameter2D',parameter_name='N',texture=EA.load_asset(P+'/T_Hole_N')); N.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); g.c(uv,N,'UVs')
    fade=g.e('DecalLifetimeOpacity')
    g.out(D,'BASE_COLOR','RGB'); g.out(g.custom('return A*F;',[('A',(D,'A')),('F',fade)],1),'OPACITY'); g.out(g.custom('float2 n=(N.xy*2-1)*1.15; return normalize(float3(n,sqrt(saturate(1-dot(n,n)))+.15));',[('N',(N,'RGB'))]),'NORMAL'); g.out(N,'ROUGHNESS','B'); g.out(N,'METALLIC','A'); g.out(g.f(.3),'SPECULAR'); usage(g)
    for r,n in enumerate(('Stone','Metal','Wood','Soil')):
        for c in range(4): bk_mats.inst('MI_%s_%d'%(('Soft',n)[not(r==3 and c>1)],c%2 if r==3 else c),g.m,None,None,{'Cell':(c,r,0)},P)
    g=G('M_Scorch',P); g.m.set_editor_property('material_domain',X.MaterialDomain.MD_DEFERRED_DECAL); g.m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); D=g.e('TextureSampleParameter2D',parameter_name='D',texture=EA.load_asset(P+'/T_Scorch')); D.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE); g.out(g.e('Constant3Vector',constant=X.LinearColor(.008,.007,.006,1)),'BASE_COLOR'); g.out(g.custom('return A*F*.93;',[('A',(D,'R')),('F',g.e('DecalLifetimeOpacity'))],1),'OPACITY'); g.out(g.f(.95),'ROUGHNESS'); usage(g)
def glass_mats():
    g=G('M_Crack',P); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True); m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE)
    tc=g.e('TextureCoordinate'); r=g.e('PerInstanceRandom'); uv=g.custom('float2 u=frac(R*7.3)>.5?float2(1-UV.x,UV.y):UV; if(frac(R*3.1)>.5) u=u.yx; u.x=(u.x+(frac(R*17.7)>.5?1:0))*.5; return u;',[('UV',tc),('R',r)],2)
    D=g.e('TextureSampleParameter2D',parameter_name='D',texture=EA.load_asset(P+'/T_Crack')); D.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); g.c(uv,D,'UVs')
    g.out(g.custom('return lerp(float3(.62,.70,.70),float3(.004,.004,.004),D.b);',[('D',(D,'RGB'))]),'BASE_COLOR'); g.out(g.custom('return saturate(D.r*.85+D.g*.7+D.b);',[('D',(D,'RGB'))],1),'OPACITY'); g.out(g.f(.35),'ROUGHNESS'); g.out(g.f(.8),'SPECULAR'); usage(g,'INSTANCED_STATIC_MESHES')
    g=G('M_Shard',P); m=g.m; m.set_editor_property('two_sided',True); fr=g.e('Fresnel'); g.out(g.custom('return lerp(float3(.10,.16,.15),float3(.42,.52,.50),F);',[('F',fr)]),'BASE_COLOR'); g.out(g.f(.06),'ROUGHNESS'); g.out(g.f(1),'SPECULAR'); usage(g,'INSTANCED_STATIC_MESHES','NANITE')
    g=G('M_Rim',P); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True); m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE); fr=g.e('Fresnel'); g.out(g.e('Constant3Vector',constant=X.LinearColor(.16,.24,.23,1)),'BASE_COLOR'); g.out(g.custom('return lerp(.34,.85,saturate(F));',[('F',fr)],1),'OPACITY'); g.out(g.f(.05),'ROUGHNESS'); g.out(g.f(.9),'SPECULAR'); usage(g,'INSTANCED_STATIC_MESHES')
    g=G('M_Chip',P); r=g.e('PerInstanceRandom'); g.out(g.custom('return C*lerp(.6,1.3,R);',[('C',g.vp('Color',(.4,.38,.35))),('R',r)]),'BASE_COLOR'); g.out(g.f(.9),'ROUGHNESS'); usage(g,'INSTANCED_STATIC_MESHES','NANITE')
    # a room seen through a broken window of a closed building
    g=G('M_RoomView',P); tc=g.e('TextureCoordinate'); wp=g.e('WorldPosition'); cam=g.e('CameraPositionWS'); n=g.e('VertexNormalWS'); W,H,S=[g.e('PerInstanceCustomData',data_index=i,const_default_value=v) for i,v in enumerate((160.,160.,.3))]
    code=NZ+'''float3 N=normalize(Nn); float3 Rr=normalize(cross(float3(0,0,1),N)); float3 v=normalize(P-C); float3 d=float3(dot(v,Rr),v.z,-dot(v,N)); d.z=max(d.z,.02);
float sd=S*57.3; float3 h3=frac(sin(float3(sd,sd+1.7,sd+4.1))*43758.5); float2 q=float2((UV.x-.5)*W,(1-UV.y)*H); float3 o=float3(q.x,q.y,0);
float X0=-(150+90*h3.x),X1=150+90*h3.y,Y0=-88,Y1=182,Z1=330+140*h3.z; float tx=d.x>0?(X1-o.x)/d.x:(X0-o.x)/min(d.x,-1e-4); float ty=d.y>0?(Y1-o.y)/max(d.y,1e-4):(Y0-o.y)/min(d.y,-1e-4); float tz=Z1/d.z; float t=min(tx,min(ty,tz)); float3 p=o+d*t;
float3 pal[6]={float3(.52,.45,.33),float3(.33,.40,.38),float3(.50,.36,.28),float3(.44,.46,.36),float3(.55,.52,.46),float3(.36,.34,.42)}; float3 wl=pal[(int)floor(h3.x*5.99)]; float3 c; float ao=1;
if(t==tz){ c=wl*(.86+.14*step(.5,frac(p.x/14))); float dx=abs(p.x-lerp(-70,70,h3.y)); if(dx<45&&p.y<Y0+205) c=dx>41||p.y>Y0+201?float3(.30,.24,.17):float3(.20,.12,.07)*(1-.35*step(abs(abs(dx-20)-15),1.2)); float2 f=abs(float2(p.x-lerp(90,-90,h3.y),p.y-60)); if(f.x<34&&f.y<24) c=f.x>31||f.y>21?float3(.12,.07,.03):lerp(float3(.14,.22,.30),float3(.45,.30,.16),z.n(p.xy/11)); ao=saturate((p.y-Y0)/60+.45)*saturate((Y1-p.y)/50+.5); }
else if(t==ty&&d.y<0){ float2 g=p.xz; float s=floor(g.x/12); c=float3(.26,.15,.07)*(.75+.5*z.h(float2(s,floor((g.y+s*37)/90)))); float2 r=abs(g-float2(0,Z1*.5)); if(r.x<95&&r.y<95){ c=lerp(float3(.32,.04,.035),float3(.45,.34,.16),step(.62,frac(max(r.x,r.y)/23))); } ao=saturate(min(p.x-X0,X1-p.x)/50+.4); }
else if(t==ty){ c=float3(.62,.61,.58); ao=.75; float2 r=p.xz-float2(0,Z1*.5); if(dot(r,r)<400) c=float3(.75,.73,.68); }
else { c=wl*(.86+.14*step(.5,frac(p.z/14))); ao=saturate((p.y-Y0)/60+.45); if(d.x>0&&p.z>Z1*.35&&p.z<Z1*.8&&p.y<Y0+190){ c=float3(.22,.13,.07)*(.8+.4*z.n(p.zy/float2(7,60))); if(abs(frac((p.z-Z1*.35)/(Z1*.225))-.5)>.485) c*=.3; } }
// a sofa in front of the back wall
float zs=Z1*.72; float ts=zs/d.z; if(ts<t){ float3 k=o+d*ts; float2 a=abs(float2(k.x-lerp(-60,60,h3.z),k.y-(Y0+38))); if(a.x<92&&a.y<38){ c=pal[(int)floor(h3.z*5.99)].zxy*.55*(.8+.2*step(3,abs(a.x-30))); ao=.9; p=k; } }
float dp=saturate(1-p.z/520); return c*ao*(.22+.78*dp);'''
    I=[('P',wp),('C',cam),('Nn',n),('UV',tc),('W',W),('H',H),('S',S)]
    k=g.custom(code,I); g.out(g.custom('return C*.55;',[('C',k)]),'BASE_COLOR'); g.out(g.custom('return C*E;',[('C',k),('E',g.sp('Glow',.05))]),'EMISSIVE_COLOR'); g.out(g.f(.95),'ROUGHNESS'); g.out(g.f(.1),'SPECULAR'); usage(g,'INSTANCED_STATIC_MESHES','NANITE')
def meshes():
    M={k:EA.load_asset(P+'/'+v) for k,v in dict(Glass='M_Rim',Room='M_RoomView',Crack='M_Crack',Shard='M_Shard',Chip='M_Chip').items()}
    K={n:EA.load_asset('/Game/Birkun/Materials/Kit/'+n) for n in('MK_Wall','MK_Trim','MK_Frame','MK_Glass','MK_Metal','MK_Dark','MK_Panjara','MK_Door','MK_GlassTower')}; n=0
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\hole12.fbx',P):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        nm=m.get_name(); src=EA.load_asset('/Game/Birkun/Kit/SM_'+nm[8:]) if nm.startswith('SM_Hole_') else None; S={str(s.material_slot_name).split('.')[0]:s.material_interface for s in src.static_materials} if src else {}
        bk_city.slots(m,lambda s,q:S.get(s.split('.')[0]) or M.get(s.split('.')[0]) or K.get(s.split('.')[0])); bk_city.nanite(m,nm.startswith('SM_Hole_')); n+=1
    log('meshes',n); EA.save_directory(P)
def tests():     # things that fall over need a simple body
    for q in('/Game/Birkun/Props/Mesh/SM_PH_CafeChair','/Game/Birkun/Props/Mesh/SM_PH_CafeTable','/Game/Birkun/Props/Mesh/SM_PH_PottedPlant','/Game/Birkun/Props/Mesh/SM_PH_TrashCan','/Game/Birkun/Props/Mesh/SM_PH_TrashBag','/Game/Birkun/City2/Fur/SM_HM_Chair','/Game/Birkun/City2/Fur/SM_FU_Mannequin','/Game/Birkun/Park/Mesh/SM_PK_Bin','/Game/Birkun/City2/Fur/SM_HM_CoffeeTable'):
        m=EA.load_asset(q)
        if not m: log('no',q); continue
        c=bk_city.SM.get_simple_collision_count(m)
        if c==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.NDOP18)
        b=m.get_bounding_box(); log(q.split('/')[-1],c,b.min.to_tuple(),b.max.to_tuple()); EA.save_loaded_asset(m)
try:
    put(glob.glob(V+r'\fx\*.png'),P); put(glob.glob(V+r'\fx\*.wav'),'/Game/Birkun/Sound')
    for n,s in(('T_Hole_D',1),('T_Hole_N',0),('T_Crack',0),('T_Scorch',0)):
        a=EA.load_asset(P+'/'+n); a.set_editor_property('srgb',bool(s)); a.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_BC7 if n!='T_Scorch' else X.TextureCompressionSettings.TC_GRAYSCALE)
    log('textures'); decal_mat(); log('decals'); glass_mats(); log('glass'); meshes(); tests(); EA.save_directory(P); EA.save_directory('/Game/Birkun/Sound'); log('FX OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
