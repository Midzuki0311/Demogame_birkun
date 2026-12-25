import unreal,json,math,os,glob,random,importlib
import bk_mats,bk_city
from bk_mats import G,X,EA,AT,ML,NZ,TD
AS=bk_city.AS; W='/Game/Birkun/Weapons'; FX='/Game/Birkun/Fx'; SN='/Game/Birkun/Sound'; CR='/Game/Birkun/Cars'; CM=CR+'/Mat'; T='D:\\Birkun\\Tools\\'; EX=r'D:\Birkun\Assets\Export\v9'
def fin(g,ism=False,nan=False):
    for u,on in((X.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,ism),(X.MaterialUsage.MATUSAGE_NANITE,nan)):
        if on: ML.set_material_usage(g.m,u)
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
def sounds():
    ts=[]
    for f in sorted(glob.glob(T+r'v9\snd\*.wav')):
        t=X.AssetImportTask(); t.filename=f; t.destination_path=SN; t.destination_name=os.path.basename(f)[:-4]; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    AT.import_asset_tasks(ts); n=0
    for p in EA.list_assets(SN):
        a=EA.load_asset(p)
        if isinstance(a,X.SoundWave):
            n+=1
            if a.get_name() in('S_Engine','S_Wind'): a.set_editor_property('looping',True)
    EA.save_directory(SN); print('sounds',n)
def fx():
    for name,code,unl in(('M_FX_Soft',1,1),('M_FX_Hot',2,1),('M_FX_Muzzle',3,1)):
        g=G(name,FX); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT if code==1 else X.BlendMode.BLEND_ADDITIVE); m.set_editor_property('two_sided',True); m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT)
        for k,v in(('disable_depth_test',False),('translucency_pass',None)):
            try:
                if v is not None: m.set_editor_property(k,v)
            except Exception as e: pass
        tc=g.e('TextureCoordinate')
        if code==1:
            C=g.vp('Color',(.5,.5,.5)); Gl=g.sp('Glow',0); Fa=g.sp('Fade',1); Se=g.sp('Seed',0)
            a=g.custom(NZ+'float2 p=UV*2-1; float r=length(p); float q=z.n(UV*3.1+S*37)*.55+z.n(UV*8.3+S*91)*.3+z.n(UV*21+S*13)*.15; float m=saturate(1.15-r-q*.75); return smoothstep(0,.55,m);',[('UV',tc),('S',Se)],1)
            g.out(g.custom('return C*(1+G)*lerp(.75,1.1,A);',[('C',C),('G',Gl),('A',a)]),'EMISSIVE_COLOR')
            df=g.e('DepthFade',fade_distance_default=18.); g.c(g.custom('return saturate(A*F);',[('A',a),('F',Fa)],1),df,'Opacity') if False else None
            g.out(g.custom('return saturate(A*F);',[('A',a),('F',Fa)],1),'OPACITY')
        elif code==2:
            g.out(g.custom('float e=saturate(1-abs(UV.y*2-1)); return float3(1,.62,.22)*14*F;',[('UV',tc),('F',g.sp('Fade',1))]),'EMISSIVE_COLOR'); g.sp('Glow',0); g.vp('Color',(1,1,1)); g.out(g.sp('Op',1),'OPACITY')
        else:
            ti=g.e('Time'); g.out(g.custom(NZ+'float2 p=UV*2-1; float r=length(p); float a=atan2(p.y,p.x); float s=floor(t*60)*.37; float k=z.n(float2(a*2.6+s*7+20,s))*.6+z.n(float2(a*7+s*3+40,s*2))*.4; float star=saturate(1-r/(.25+.75*k)); float core=saturate(1-r*2.6); return (float3(1,.45,.12)*star*star*9+float3(1,.85,.55)*core*core*26);',[('UV',tc),('t',ti)]),'EMISSIVE_COLOR'); g.out(g.f(1),'OPACITY')
        ML.recompile_material(m); EA.save_loaded_asset(m)
    print('fx ok')
def guns():
    A=EA.load_asset('/Game/Birkun/People/Mat/M_BK_Gun') if EA.does_asset_exist('/Game/Birkun/People/Mat/M_BK_Gun') else EA.load_asset(W+'/MW_Steel').get_editor_property('parent')
    for k,r,v in(('MW_Green',.55,(.035,.055,.022)),('MW_Red',.45,(.26,.012,.010)),('MW_White',.5,(.62,.62,.60))): bk_mats.inst(k,A,None,dict(Rough=r,Metal=0,Wood=0),{'Color':v},W)
    for p in bk_city.fbx(EX+r'\guns2.fbx',W):
        m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,n:EA.load_asset(W+'/'+s.split('.')[0])); bk_city.nanite(m,False)
        if bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
        b=m.get_bounding_box(); print(m.get_name(),b.min.to_tuple(),b.max.to_tuple())
    for n in('Carbine','Launcher','Pistol'):
        m=EA.load_asset(W+'/SM_WPN_'+n)
        if bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
    EA.save_directory(W)
# ---- cars
PAL=[(.62,.62,.60),(.36,.37,.38),(.012,.012,.014),(.10,.105,.11),(.02,.045,.13),(.22,.012,.012)]
def m_car():     # paint with flakes and city dust; instanced cars take the colour from their own number (mostly white)
    g=G('M_CR_Paint',CM); m=g.m; m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_DEFAULT_LIT); wp=g.e('WorldPosition'); rn=g.e('PerInstanceRandom'); n=g.e('VertexNormalWS'); lp=g.e('LocalPosition') if hasattr(X,'MaterialExpressionLocalPosition') else g.e('PreSkinnedPosition')
    P=g.sp('Palette',0); C=g.vp('Color',PAL[0]); D=g.sp('Dust',.35)
    q=','.join('float3(%g,%g,%g)'%p for p in PAL)
    d=g.custom(NZ+'float a=z.n(P.xy/23+P.z/17+R*50)*.6+z.n(P.xz/5+R*20)*.4; float low=saturate(1-(P.z-15)/55); float up=saturate(N.z)*.35; return saturate((low*.75+up)*smoothstep(.15,.9,a)*D*1.5);',[('P',lp),('N',n),('R',rn),('D',D)],1)
    g.out(g.custom('float3 p[6]={%s}; float k=frac(R*37.7); int i=k<.60?0:k<.72?1:k<.82?2:k<.91?3:k<.96?4:5; float3 c=lerp(C,p[i],step(.5,Q)); return lerp(c,float3(.26,.215,.16),A);'%q,[('R',rn),('C',C),('Q',P),('A',d)]),'BASE_COLOR')
    g.out(g.custom('return lerp(.13,.85,A);',[('A',d)],1),'ROUGHNESS'); g.out(g.sp('Metal',.25),'METALLIC'); fin(g,True,True)
    g=G('M_CR_Part',CM); rn=g.e('PerInstanceRandom'); lp=g.e('LocalPosition') if hasattr(X,'MaterialExpressionLocalPosition') else g.e('PreSkinnedPosition')
    d=g.custom(NZ+'float a=z.n(P.xz/9+R*50)*.6+z.n(P.xy/4+R*20)*.4; return saturate((saturate(1-(P.z-10)/60)*.8+.2)*smoothstep(.2,.9,a)*D*1.6);',[('P',lp),('R',rn),('D',g.sp('Dust',.3))],1)
    g.out(g.custom('return lerp(C,float3(.22,.18,.14),A);',[('C',g.vp('Color',(.02,.02,.02))),('A',d)]),'BASE_COLOR'); g.out(g.custom('return lerp(R,.9,A);',[('R',g.sp('Rough',.5)),('A',d)],1),'ROUGHNESS'); g.out(g.sp('Metal',0),'METALLIC'); g.out(g.custom('return C*E;',[('C',g.vp('GlowCol',(1,1,1))),('E',g.sp('Glow',0))]),'EMISSIVE_COLOR'); fin(g,True,True)
    # plate: white field, region number box, letters and flag strip are drawn as made-up glyphs
    g=G('M_CR_Plate',CM); tc=g.e('TextureCoordinate'); rn=g.e('PerInstanceRandom'); ob=g.e('ObjectPositionWS')
    g.out(g.custom('''struct S{float seg(float2 p,int d){ int m[10]={119,36,93,109,46,107,123,37,127,111}; int k=m[d]; float w=.17; float2 q=p; float r=0; if(q.x<0||q.x>1||q.y<0||q.y>1) return 0;
if((k&1)&&q.y>1-w*.6)r=1; if((k&2)&&q.x<w&&q.y>.5)r=1; if((k&4)&&q.x>1-w&&q.y>.5)r=1; if((k&8)&&abs(q.y-.5)<w*.32)r=1; if((k&16)&&q.x<w&&q.y<.5)r=1; if((k&32)&&q.x>1-w&&q.y<.5)r=1; if((k&64)&&q.y<w*.6)r=1; return r;}}; S s;
float2 u=UV; float r=frac(R*13.37+frac(dot(O.xy,float2(.0123,.0457)))); float3 c=float3(.72,.72,.70); float e=min(min(u.x,1-u.x)*4.6,min(u.y,1-u.y)); if(e<.06) return float3(.02,.02,.02); if(abs(u.x-.20)<.006) return float3(.02,.02,.02);
float i=0; if(u.x<.19){ float2 p=float2((u.x-.045)/.135,(u.y-.2)/.6); float k=floor(p.x*2); int d=k<1?0:1; i=s.seg(float2(frac(p.x*2)*1.35-.15,p.y),d);} else if(u.x<.90){ float2 p=float2((u.x-.225)/.665,(u.y-.18)/.64); float k=floor(p.x*6); int d=(int)floor(frac(r*(k*3.7+5.1)+k*.317)*9.99); i=s.seg(float2(frac(p.x*6)*1.35-.15,p.y),d);} else { if(u.y>.62&&u.x<.965) return u.y>.80?float3(.02,.22,.45):(u.y>.71?float3(.7,.7,.7):float3(.03,.30,.08)); }
return lerp(c,float3(.015,.015,.015),i);''',[('UV',tc),('R',rn),('O',ob)]),'BASE_COLOR'); g.out(g.f(.35),'ROUGHNESS'); fin(g,True,True)
    # burnt and rusty body
    g=G('M_CR_Rust',CM); rn=g.e('PerInstanceRandom'); lp=g.e('LocalPosition') if hasattr(X,'MaterialExpressionLocalPosition') else g.e('PreSkinnedPosition')
    a=g.custom(NZ+'float2 q=P.xz+P.y*.7+R*400+900; float a=z.n(q/31)*.5+z.n(q/9)*.3+z.n(q/2.7)*.2; float b=z.n((P.xy+P.z*.6)/47+R*90+60)*.7+z.n((P.xy+P.z)/6+7)*.3; return float3(a,b,z.n(q/.9));',[('P',lp),('R',rn)])
    g.out(g.custom('float3 r=lerp(float3(.085,.030,.012),float3(.20,.085,.030),A.x); r=lerp(r,float3(.30,.17,.09),smoothstep(.62,.85,A.z)*.35); float3 s=float3(.018,.016,.015)*(.6+A.x); float3 p=float3(.38,.37,.34)*(.5+.5*A.z); float k=smoothstep(.42,.62,A.y+B*.35-.1); float3 c=lerp(r,s,k); return lerp(c,p,smoothstep(.62,.70,A.x+(1-B)*.18)*(1-k));',[('A',a),('B',g.sp('Burnt',.5))]),'BASE_COLOR'); g.out(g.custom('return lerp(.72,.95,A.x);',[('A',a)],1),'ROUGHNESS'); g.out(g.f(.15),'METALLIC'); fin(g,True,True)
    # clear glass for the cars that can be driven
    g=G('M_CR_Clear',CM); m=g.m; m.set_editor_property('blend_mode',X.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided',True); m.set_editor_property('translucency_lighting_mode',X.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    g.out(g.vp('Color',(.01,.015,.015)),'BASE_COLOR'); fr=g.e('Fresnel'); g.out(g.custom('return lerp(.10,.6,saturate(F));',[('F',fr)],1),'OPACITY'); g.out(g.f(.04),'ROUGHNESS'); g.out(g.f(.6),'SPECULAR'); fin(g)
def car_mats():
    P,Q=EA.load_asset(CM+'/M_CR_Paint'),EA.load_asset(CM+'/M_CR_Part'); M={}
    for i,c in enumerate(PAL): bk_mats.inst('MC_Paint_%d'%i,P,None,dict(Dust=.45,Metal=.25 if i in(1,3,4) else 0),{'Color':c},CM)
    M['CR_Paint']=bk_mats.inst('MC_PaintPark',P,None,dict(Palette=1,Dust=.9,Metal=.1),{},CM); I=lambda n,s,c,gc=None: bk_mats.inst(n,Q,None,s,dict(Color=c,**({'GlowCol':gc} if gc else {})),CM)
    M.update(CR_Trim=I('CR_Trim',dict(Rough=.6),(.012,.012,.013)),CR_Chrome=I('CR_Chrome',dict(Rough=.16,Metal=1,Dust=.15),(.62,.62,.63)),CR_Light=I('CR_Light',dict(Rough=.06,Metal=.6,Dust=.1),(.75,.77,.80)),CR_Red=I('CR_Red',dict(Rough=.10,Dust=.15),(.30,.006,.006)),CR_Tire=I('CR_Tire',dict(Rough=.88,Dust=.6),(.012,.012,.012)),CR_Rim=I('CR_Rim',dict(Rough=.30,Metal=.9,Dust=.3),(.42,.43,.44)),CR_Seat=I('CR_Seat',dict(Rough=.85,Dust=.1),(.030,.029,.030)),CR_Amber=I('CR_Amber',dict(Rough=.1),(.62,.17,.012)),CR_Under=I('CR_Under',dict(Rough=.95,Dust=.4),(.006,.006,.006)),CR_Plate=EA.load_asset(CM+'/M_CR_Plate'),CR_Glass=I('CR_Glass',dict(Rough=.04,Dust=.12),(.006,.008,.009)),CR_Clear=EA.load_asset(CM+'/M_CR_Clear'))
    R=EA.load_asset(CM+'/M_CR_Rust'); M['RA']=bk_mats.inst('MC_Rust',R,None,dict(Burnt=.15),{},CM); M['RB']=bk_mats.inst('MC_Burnt',R,None,dict(Burnt=.95),{},CM); return M
def cars():
    m_car(); M=car_mats(); miss=set(); n=0
    for p in bk_city.fbx(EX+r'\cars.fbx',CR):
        m=EA.load_asset(p.split('.')[0]); q=m.get_name(); w='Wreck' in q; drive=q.endswith(('_Body','_Wheel'))
        def fn(s,nm):
            s=s.split('.')[0]
            if w and s in('CR_Paint','CR_Rim','CR_Chrome','CR_Plate','CR_Trim','CR_Seat','CR_Tire') and not(s=='CR_Tire' and int(q[-1])%2==0): return M['RB' if int(q[-1])%2 or s=='CR_Tire' else 'RA']
            if s=='CR_Glass' and drive: return M['CR_Clear']
            if s not in M: miss.add(s)
            return M.get(s)
        bk_city.slots(m,fn); bk_city.nanite(m,not drive)
        if drive or bk_city.SM.get_simple_collision_count(m): bk_city.SM.remove_collisions(m)
        if not drive:
            bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.NDOP10_X if False else X.ScriptCollisionShapeType.BOX)
        n+=1
    EA.save_directory(CR); print('cars',n,'missing',miss)
