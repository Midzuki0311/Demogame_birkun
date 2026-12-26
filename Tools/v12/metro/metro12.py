import sys,os,json,math,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v12'); sys.path.insert(1,r'D:\Birkun\Tools\v11'); sys.path.insert(2,r'D:\Birkun\Tools')
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,NZ,ML,AT
AS=bk_city.AS; P='/Game/Birkun/Metro'; IM='/Game/Birkun/City2/Mat'; V=r'D:\Birkun\Tools\v12'; out=open(V+r'\metro12.txt','w',encoding='utf-8'); STEPS=open(V+r'\metro_steps.txt').read().split()
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
def usage(g,*u):
    for k in u: ML.set_material_usage(g.m,getattr(X.MaterialUsage,'MATUSAGE_'+k))
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
def mats():
    g=G('M_MT_Panel',P); tc=g.e('TextureCoordinate'); A,B,C=g.vp('A',(.8,.78,.72)),g.vp('B',(.35,.08,.04)),g.vp('C',(.7,.45,.12)); K=g.sp('Kind',0)
    code=NZ+'''struct Q{ float seg(float2 p,float2 a,float2 b){ float2 d=b-a; return length(p-a-d*saturate(dot(p-a,d)/dot(d,d))); } float star(float2 p,float r){ float a=atan2(p.y,p.x); float k=6.28318/8; a=abs(frac(a/k+.5)-.5)*k; float2 q=length(p)*float2(cos(a),sin(a)); return dot(q-float2(r,0),normalize(float2(.62,.78))); } float leaf(float2 p,float l,float w){ p.x=abs(p.x); float t=saturate(p.y/l); return p.x-w*sin(3.14159*pow(t,.75))-(p.y<0||p.y>l?.02:0); } }; Q q;
float2 u=UV; int k=(int)(Kd+.5); float3 c=A; float gl=0; float fw=max(fwidth(u.x),fwidth(u.y))*.7+.0008;
if(k==1){ float2 s=float2(1.5,1.45); float2 i=floor(u/s),p=(frac(u/s)-.5)*s; c=lerp(B,A,smoothstep(fw,-fw,max(abs(p.x)-.70,abs(p.y)-.675))); c=lerp(c,B*.8,smoothstep(.012+fw,.012,abs(length(p)-.60))); for(int n=0;n<5;n++){ float a=n*1.2566+.314; float2 v=float2(cos(a),sin(a)); float2 r=float2(dot(p,float2(-v.y,v.x)),dot(p,v)); float d=q.leaf(r,.52,.155); c=lerp(c,C,smoothstep(fw,-fw,d)); float b=length(p-v*.27)-.115; c=lerp(c,float3(.86,.85,.80)*(.85+.15*z.n(p*40)),smoothstep(fw,-fw,b)); } c=lerp(c,B,smoothstep(fw,-fw,length(p)-.075)); }
else if(k==2){ float2 s=.72; float2 p=(frac(u/s)-.5)*s; float d=q.star(p,.30); c=lerp(A,B,smoothstep(fw,-fw,d)); c=lerp(c,C,smoothstep(fw,-fw,abs(d)-.010)); float d2=q.star(p,.15); c=lerp(c,C,smoothstep(fw,-fw,d2)); float2 e=.36-abs(p); c=lerp(c,B*.6,smoothstep(.006+fw,.006,abs(e.x+e.y-.20))); gl=smoothstep(fw,-fw,d2); }
else if(k==3){ float l=1e3; for(int n=0;n<4;n++){ float a=n*.785398; float2 v=float2(cos(a),sin(a)); float t=abs(frac(dot(u,v)/.60+.25*(n%2))-.5)*.60; l=min(l,abs(t-.10)); } c=lerp(A,B,smoothstep(.2,.7,z.n(floor(u*12)/3))*.35); c=lerp(c,C,smoothstep(.014+fw,.014,l)); gl=smoothstep(.014+fw,.014,l); }
else if(k==4){ float v=saturate((u.y+10.3)/2.9); c=lerp(B,A,smoothstep(0,1,v)); float2 i=floor(u/.10); float h=z.h(i); float2 p=frac(u/.10)-.5-(float2(z.h(i+7),z.h(i+13))-.5)*.6; float st=step(.90,h)*smoothstep(.20,.02,length(p)); c+=st*float3(.7,.8,1); float2 m=float2((frac(u.x/3)-.5)*3,u.y+8.75); float d=length(m); c=lerp(c,C,smoothstep(.03+fw,.03,abs(d-.72))); c=lerp(c,A*.35+.12*z.n(m*5),smoothstep(fw,-fw,d-.69)); float hd=min(length((m-float2(0,.12))/float2(1,1.2))-.26,max(abs(m.x)-.42+.25*(m.y+.35),abs(m.y+.40)-.24)); c=lerp(c,C*.75,smoothstep(fw,-fw,hd)); gl=.5; }
else if(k==5){ float2 s=float2(.9,1.2); float2 p=(frac(u/s)-float2(.5,0))*s; float3 f=c; for(int n=-2;n<=2;n++){ float a=n*.42; float2 v=float2(sin(a),cos(a)); float2 r=float2(dot(p,float2(v.y,-v.x)),dot(p,v)); float d=q.leaf(r-float2(0,.12),.80-.10*abs(n),.075); f=lerp(f,n==0?C:B,smoothstep(fw,-fw,d)); f=lerp(f,A,smoothstep(.006+fw,.006,abs(d+.02))); } float d=length(p-float2(0,1.0))-.10; f=lerp(f,C,smoothstep(fw,-fw,d)); f=lerp(f,B,smoothstep(.012+fw,.012,min(abs(abs(p.x)-.43),abs(p.y-.03)))); c=f; }
else if(k==6){ float2 s=float2(.52,.62); u.x+=floor(u.y/s.y)*.26; float2 p=(frac(u/s)-float2(.5,.04))*s; float d=q.leaf(p,.54,.15); c=lerp(A,B,smoothstep(fw,-fw,d)); c=lerp(c,C,smoothstep(.007+fw,.007,abs(d+.035))); c=lerp(c,C,smoothstep(.006+fw,.006,abs(p.x))*step(d,-.02)); }
else if(k==7){ for(int n=0;n<5;n++){ float y=-9.2+n*.22+.16*sin(u.x*.9+n*.2); c=lerp(c,C,smoothstep(.012+fw,.012,abs(u.y-y))); } float2 s=float2(1.1,1); float i=floor(u.x/s.x); float h=z.h(float2(i,3)); float2 p=float2((frac(u.x/s.x)-.5)*s.x,u.y+9.2-floor(h*5)*.22-.16*sin(u.x*.9)); float d=length(p*float2(1,1.35))-.10; d=min(d,max(abs(p.x-.085)-.014,abs(p.y-.30)-.30)); c=lerp(c,B,smoothstep(fw,-fw,d)); }
else if(k==8){ float2 s=float2(.30,.15); u.x+=floor(u.y/s.y)*.15; float2 i=floor(u/s),p=min(frac(u/s),1-frac(u/s))*s; c=lerp(A,B,step(abs(u.y+3.05),.16))*(.92+.12*z.h(i)); c*=lerp(.55,1,smoothstep(.002,.002+fw,min(p.x,p.y))); }
else if(k==10){ float2 v=frac(u/float2(1.64,1.4)); c=float3(.80,.80,.77); float2 p=float2(frac((u.x)/1.64),frac((u.y)/1.4)); float d1=q.seg(p,float2(.08,.25),float2(.45,.5)); d1=min(d1,q.seg(p,float2(.45,.5),float2(.92,.62))); float d2=q.seg(p,float2(.2,.9),float2(.45,.55)); d2=min(d2,q.seg(p,float2(.45,.55),float2(.62,.15))); float d3=q.seg(p,float2(.70,.92),float2(.66,.3)); float d4=q.seg(p,float2(.12,.08),float2(.88,.10)); float w=.012; c=lerp(c,float3(.75,.03,.02),smoothstep(w+fw,w,d1)); c=lerp(c,float3(.02,.12,.70),smoothstep(w+fw,w,d2)); c=lerp(c,float3(.02,.42,.08),smoothstep(w+fw,w,d3)); c=lerp(c,float3(.85,.45,.02),smoothstep(w+fw,w,d4)); float dm=min(min(d1,d2),min(d3,d4)); float2 g=frac(p*11)-.5; float dots=smoothstep(.16,.10,length(g))*step(dm,.012); c=lerp(c,float3(.95,.95,.95),dots); c=lerp(c,float3(.02,.10,.35),step(.94,p.y)); gl=1; }
else if(k==11){ float2 i=floor(u/float2(2.3,2)); float h=z.h(i+3); float2 p=frac(u*.7+h*5); float3 a1=.5+.5*cos(6.2831*(h+float3(0,.33,.67))),b1=.5+.5*cos(6.2831*(h+.45+float3(0,.33,.67))); c=lerp(a1,b1,smoothstep(.2,.8,z.n(u*1.7+h*9)))*.6; c=lerp(c,float3(.9,.9,.88),step(.35,z.n(u*3.1+h*4))*step(z.n(u*3.1+h*4),.42)); gl=1; }
else if(k==9){ float3 n0=lerp(float3(.004,.010,.05),float3(.03,.06,.20),z.n(u*.35)*z.n(u*.9+4)*1.6); float2 i=floor(u/.22); float h=z.h(i); float2 p=frac(u/.22)-.5-(float2(z.h(i+7),z.h(i+13))-.5)*.7; c=n0; gl=step(.72,h)*smoothstep(.10,.01,length(p))*(.3+z.h(i+3)); }
return float4(c,gl);'''
    k=g.custom(code,[('UV',tc),('A',A),('B',B),('C',C),('Kd',K)],4); g.out(g.custom('return X.rgb;',[('X',k)]),'BASE_COLOR'); g.out(g.custom('return Kd>9.5?X.rgb*1.1:(Kd>8.5?X.a*float3(.8,.9,1)*5:0);',[('X',k),('Kd',K)]),'EMISSIVE_COLOR'); g.out(g.custom('return lerp(.22,.16,X.a);',[('X',k)],1),'ROUGHNESS'); g.out(g.custom('return (Kd>1.5&&Kd<3.5)?X.a*.8:0;',[('X',k),('Kd',K)],1),'METALLIC'); m=usage(g,'NANITE','INSTANCED_STATIC_MESHES')
    q=lambda n,kk,a,b,c: bk_mats.inst('MTP_'+n,m,None,{'Kind':kk},dict(A=a,B=b,C=c),P)
    W=(.74,.72,.67); q('Cotton',1,(.62,.54,.42),(.30,.075,.03),(.10,.24,.08)); q('Cotton2',1,(.70,.68,.62),(.05,.16,.34),(.45,.26,.05)); q('Star',2,W,(.05,.20,.42),(.72,.47,.15)); q('Star2',2,(.60,.50,.36),(.02,.28,.30),(.74,.46,.13)); q('Girih',3,W,(.45,.38,.28),(.70,.45,.14)); q('Cosmos',4,(.01,.015,.05),(.05,.30,.60),(.62,.64,.68)); q('Cosmos2',4,(.02,.06,.22),(.35,.50,.70),(.72,.47,.15)); q('Majolica',5,W,(.03,.13,.42),(.02,.42,.40)); q('Navoiy',5,(.70,.74,.72),(.015,.30,.38),(.70,.44,.12)); q('Almond',6,W,(.22,.42,.16),(.66,.42,.14)); q('Music',7,W,(.05,.05,.06),(.68,.43,.14)); q('Tile',8,(.66,.65,.60),(.05,.22,.40),(.7,.5,.2)); q('Map',10,W,W,W); q('Ad',11,W,W,W); q('Sky',9,(0,0,0),(0,0,0),(0,0,0))
    So=EA.load_asset(IM+'/M_BK_Solid'); In=EA.load_asset(IM+'/M_BK_In'); s=lambda n,c,r=.5,me=0,gl=0: bk_mats.inst('MT_'+n,So,None,dict(Rough=r,Metal=me,Glow=gl),dict(Color=c,GlowCol=c),P)
    i=lambda n,t,c,tile=2.4,r=.4,av=.45,k=1.: bk_mats.inst('MT_'+n,In,{'A':t},dict(Tile=tile,RoughScale=r,Grey=.85,AvgLum=av,Contrast=k),{'Tint':c},P)
    i('White','granite_tile_03',(.78,.77,.73),4.8,.4,.45,.35); i('Sand','granite_tile_03',(.62,.50,.35),4.8,.4,.45,.5); i('FGrey','granite_tile_03',(.40,.40,.39),2.4,.45); i('FDark','granite_tile_03',(.075,.075,.08),2.4,.35); i('FRed','granite_tile_03',(.34,.11,.075),2.4,.4); i('FGreen','granite_tile_03',(.12,.24,.15),2.4,.4); i('FBlue','granite_tile_03',(.10,.18,.32),2.4,.4); i('Ceil','white_plaster_02',(.72,.71,.68),3,1,.62,.25); i('Conc','brushed_concrete',(.22,.21,.20),3,1,.5); i('Bed','brushed_concrete',(.10,.095,.09),1.5,1,.5); i('Wood','weathered_planks',(.26,.15,.08),1.4,.8,.35)
    s('Dark',(.03,.03,.032),.5); s('Black',(.003,.003,.003),.9); s('Gold',(.72,.46,.15),.28,.95); s('Steel',(.55,.55,.57),.28,.95); s('Rail',(.35,.33,.31),.35,.9); s('Yellow',(.75,.52,.05),.6); s('StepV',(.26,.26,.255),.5); s('Red',(.40,.08,.05),.18); s('Green',(.06,.26,.13),.18); s('Blue',(.05,.17,.40),.18); s('Grey',(.33,.33,.34),.2); s('GlassBlue',(.012,.10,.32),.05,.2,.18); s('LED',(1,.95,.86),.6,0,3.6); s('LEDB',(.20,.5,1),.6,0,2.5); s('LEDG',(.05,1,.2),.6,0,6); s('LEDR',(1,.05,.03),.6,0,6); s('LEDS',(.75,.85,1),.6,0,1.6); s('LineR',(.80,.03,.02),.35,0,.8); s('LineB',(.02,.15,.80),.35,0,.8); s('LineG',(.02,.45,.08),.35,0,.8); s('CarBlue',(.015,.10,.34),.22,.2); s('CarWhite',(.66,.67,.66),.25,.2); s('CarIn',(.58,.56,.50),.5); s('Seat',(.30,.04,.03),.6); bk_mats.inst('MT_Majolica',m,None,{'Kind':5},dict(A=W,B=(.03,.13,.42),C=(.6,.3,.05)),P); log('mats')
def signals():
    D=json.load(open(V+r'\metro\signals.json')); SP='/Game/Birkun/Street/Signal'; So=EA.load_asset(IM+'/M_BK_Solid')
    g=G('M_SG_Lamp',SP); ti=g.e('Time'); c=g.e('PerInstanceCustomData',data_index=0,const_default_value=0); on=g.custom('float t=frac(T/46+G*.5); float r=step(.5,t),gr=step(t,.42),y=step(.42,t)*step(t,.5); if(t<.42&&t>.36) gr=step(.5,frac(T*1.4)); return K<.5?r:(K<1.5?y:(K<2.5?gr:(K<3.5?.8:.6)));',[('T',ti),('G',c),('K',g.sp('Kind',0))],1)
    g.out(g.custom('return C*(.05+.02*O);',[('C',g.vp('Color',(1,0,0))),('O',on)]),'BASE_COLOR'); g.out(g.custom('return C*O*14;',[('C',g.vp('Color',(1,0,0))),('O',on)]),'EMISSIVE_COLOR'); g.out(g.f(.25),'ROUGHNESS'); m=usage(g,'NANITE','INSTANCED_STATIC_MESHES'); I=lambda n,k,c_: bk_mats.inst('SG_'+n,m,None,{'Kind':k},{'Color':c_},SP)
    M=dict(SG_R=I('R',0,(1,.02,.01)),SG_Y=I('Y',1,(1,.45,.01)),SG_G=I('G',2,(.01,1,.35)),SG_T=I('T',3,(1,.12,.02)),SG_Y0=I('Y0',4,(.5,.35,.02))); s=lambda n,c_,r=.5,me=0: bk_mats.inst('SG_'+n,So,None,dict(Rough=r,Metal=me),dict(Color=c_),SP)
    M.update(SG_Dark=s('Dark',(.012,.012,.013),.5),SG_White=s('White',(.75,.75,.72),.5),SG_Grey=s('Grey',(.27,.28,.29),.45,.6)); h=None
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l=='CitySignals': AS.destroy_actor(a)
        elif l=='CityStreets':
            for c_ in a.get_components_by_class(X.InstancedStaticMeshComponent):
                if c_.static_mesh and c_.static_mesh.get_name()=='SM_DB_Signal': log('old lights',c_.get_instance_count()); c_.clear_instances()
    h=bk_city.holder('CitySignals','City/Streets')
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\signals12.fbx',SP):
        q=EA.load_asset(p.split('.')[0])
        if not isinstance(q,X.StaticMesh): continue
        bk_city.slots(q,lambda n,_:M.get(n.split('.')[0])); bk_city.nanite(q); n=q.get_name(); R=[]
        if bk_city.SM.get_simple_collision_count(q)==0: bk_city.SM.add_simple_collisions(q,X.ScriptCollisionShapeType.CAPSULE if n!='SM_SG_Arm' else X.ScriptCollisionShapeType.NDOP10_Z)
        for x,y,f,w,gg in D['PED' if n=='SM_SG_Ped' else 'POLE']:
            if n=='SM_SG_Arm' and w<6.6 or n=='SM_SG_Pole' and w>=6.6: continue
            R.append((x*100,-y*100,12,-(math.degrees(f)+90),1,1,1,gg,0))
        if n=='SM_SG_Arm': bk_city.SM.remove_collisions(q)
        if R: bk_city.ism(h,n,q,R,2,coll=n!='SM_SG_Arm',cull=60000)
        log(n,len(R))
    EA.save_directory(SP)
def nodf(m):
    try:
        b=bk_city.SM.get_lod_build_settings(m,0); b.set_editor_property('distance_field_resolution_scale',0.0); bk_city.SM.set_lod_build_settings(m,0,b)
    except Exception as e: log('df',e)
def table():
    M={}; C={}
    for d in(IM,P):
        for p in EA.list_assets(d):
            n=p.split('/')[-1].split('.')[0]
            if n.startswith(('IN_','MT_','MTP_','COL')): M[n]=p
    M['IN_Glass']=IM+'/M_BK_GlassIn'
    def f(s):
        s=s.split('.')[0]
        if s in M and s not in C: C[s]=EA.load_asset(M[s])
        return C.get(s)
    return f
def imp(fbx,coll):
    f=table(); miss=set(); n=0
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export'+'\\'+fbx,P):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        [miss.add(str(s.material_slot_name)) for s in m.static_materials if not f(str(s.material_slot_name))]; bk_city.slots(m,lambda s,q:f(s)); gl=any('Glass'==str(s.material_slot_name).split('_')[-1] for s in m.static_materials); bk_city.nanite(m,not gl); nodf(m)
        if coll or m.get_name().startswith('SM_MT_Car'): b=m.get_editor_property('body_setup'); b.set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); b.set_editor_property('double_sided_geometry',True)
        n+=1
    log(fbx,n,'missing',miss); EA.save_directory(P)
def ground():
    GP='/Game/Birkun/City11/Ground'; old={}
    for p in EA.list_assets(GP):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh): old.update({str(s.material_slot_name):s.material_interface for s in m.static_materials if s.material_interface})
    og=EA.load_asset('/Game/Birkun/Park/Ground/SM_PG_Old_Ground'); old['G11_Under']=og.static_materials[0].material_interface; n=0
    gp=EA.load_asset('/Game/Birkun/City11/Mat/M_BK_Paint'); y=EA.duplicate_asset('/Game/Birkun/City11/Mat/M_BK_Paint','/Game/Birkun/City11/Mat/M_BK_PaintY') if not EA.does_asset_exist('/Game/Birkun/City11/Mat/M_BK_PaintY') else EA.load_asset('/Game/Birkun/City11/Mat/M_BK_PaintY')
    g=G('M_BK_PaintY','/Game/Birkun/City11/Mat'); wp=g.e('WorldPosition'); k=g.custom(NZ+'float2 p=P.xy+2e5; float w=z.n(p/61)*.38+z.n(p/17)*.32+z.n(p/5.3)*.30; float big=z.n(p/830); return saturate((w-(.18+.30*big))*7);',[('P',wp)],1); g.out(g.custom('return lerp(float3(.035,.034,.033),float3(.62,.40,.03),K);',[('K',k)]),'BASE_COLOR'); g.out(g.custom('return lerp(.85,.55,K);',[('K',k)],1),'ROUGHNESS'); old['G11_Yellow']=g.done()
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\ground12.fbx',GP):
        m=EA.load_asset(p.split('.')[0])
        if not isinstance(m,X.StaticMesh): continue
        bk_city.slots(m,lambda s,q:old.get(s)); bk_city.nanite(m); m.get_editor_property('body_setup').set_editor_property('collision_trace_flag',X.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); n+=1
    EA.save_directory(GP); log('ground',n,list(old))
def holes(D):      # nothing may stand over the stairs
    C=[]
    for c in D['CUT']:
        cx=sum(p[0] for p in c)/4; cy=sum(p[1] for p in c)/4; C.append([(cx+(x-cx)*1.35,cy+(y-cy)*1.35) for x,y in c])
    def ins(p,x,y):
        r=False; j=len(p)-1
        for i in range(len(p)):
            a,b=p[i],p[j]
            if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: r=not r
            j=i
        return r
    B=[(min(p[0] for p in c)-.1,max(p[0] for p in c)+.1,min(p[1] for p in c)-.1,max(p[1] for p in c)+.1) for c in C]; tot={}
    hit=lambda x,y: any(b[0]<x<b[1] and b[2]<y<b[3] and ins(c,x,y) for b,c in zip(B,C))
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        for c in a.get_components_by_class(X.InstancedStaticMeshComponent):
            if l in('CityFacades','CityOpen','MallThings','StoreThings','MetroThings','CityInside'): continue
            L=[]
            for i in range(c.get_instance_count()):
                t=c.get_instance_transform(i,True).translation
                if t.z<900 and hit(t.x/100,-t.y/100): L.append(i)
            if L: c.remove_instances(L); tot[l+'/'+c.get_name()]=len(L)
        if l.startswith(('CAR','DRV','BODY','NOTE','PL_')):
            t=a.get_actor_location()
            if hit(t.x/100,-t.y/100): tot[l]=1; AS.destroy_actor(a)
    log('taken away over the stairs',tot)
def place():
    D=json.load(open(V+r'\metro\metro.json')); G0=EA.load_asset('/Game/Birkun/Street/SM_DB_Metro')
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label(); 
        if isinstance(a,X.BKMetro):
            G0=a.get_component_by_class(X.StaticMeshComponent).static_mesh or G0; AS.destroy_actor(a)
        elif l.startswith(('MTS_','MTL_','MTD_')) or l in('MetroThings','MetroSigns'): AS.destroy_actor(a)
        elif l=='PG_SM_PG_Old_Ground': a.static_mesh_component.set_static_mesh(EA.load_asset('/Game/Birkun/City11/Ground/SM_G11_Under')); a.static_mesh_component.set_editor_property('override_materials',[])
        elif l=='FAR_Plane': a.set_actor_location(X.Vector(0,0,-4000),False,True)
    log('gate',G0 and G0.get_path_name()); holes(D)
    for p in EA.list_assets(P):
        m=EA.load_asset(p)
        if isinstance(m,X.StaticMesh) and m.get_name() not in('SM_MT_Bench','SM_MT_Car','SM_MT_CarGlass'):
            a=AS.spawn_actor_from_object(m,X.Vector(0,0,0)); a.set_actor_label('MTS_'+m.get_name()); a.set_folder_path('City/Metro'); c=a.static_mesh_component; c.set_collision_profile_name('BlockAll'); c.set_editor_property('affect_distance_field_lighting',False); c.set_editor_property('can_ever_affect_navigation',True)
    h=bk_city.holder('MetroThings','City/Metro')
    for k,rows in D['I'].items():
        m=next((EA.load_asset(q+k) for q in(P+'/SM_','/Game/Birkun/City2/Fur/SM_','/Game/Birkun/Props/Mesh/SM_') if EA.does_asset_exist(q+k)),None)
        if not m: log('no mesh',k); continue
        hard=k in('MT_Bench','MT_Car','MT_CarGlass','FU_Fridge','FU_ScreenWall')
        if k=='MT_Bench' and bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m)
        bk_city.ism(h,'T_'+k,m,rows,2,coll=hard,cull=None if 'Car' in k else 9000,shadow=k!='FU_Panel',df=False)
    s=AS.spawn_actor_from_class(X.BKSigns,X.Vector(0,0,0)); s.set_actor_label('MetroSigns'); s.set_folder_path('City/Metro'); L=[]
    for t,x,y,z,yaw,H,r,g,b,gl in D['S']:
        q=X.BKSign(); [q.set_editor_property(a,v) for a,v in dict(text=t,at=X.Vector(x,y,z),yaw=yaw,height=H,color=X.LinearColor(r,g,b,1),glow=gl).items()]; L.append(q)
    s.set_editor_property('signs',L)
    for i,(x,y,z,I_,r,cr,cg,cb) in enumerate(D['L']):
        l=AS.spawn_actor_from_class(X.PointLight,X.Vector(x,y,z)); l.set_actor_label('MTL_%d'%i); l.set_folder_path('City/MetroLight'); c=l.point_light_component; c.set_editor_property('mobility',X.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units',X.LightUnits.CANDELAS); c.set_intensity(I_); c.set_editor_property('source_radius',30.); c.set_editor_property('soft_source_radius',60.); c.set_light_color(X.LinearColor(cr,cg,cb,1)); c.set_attenuation_radius(r); c.set_cast_shadows(False); c.set_editor_property('max_draw_distance',6500 if I_>100 else 4200); c.set_editor_property('max_distance_fade_range',1500)
    way={}
    for nm,x,y,z,yaw,ln in D['T']:
        q=AS.spawn_actor_from_class(X.BKMetro,X.Vector(x*100,-y*100,z*100+4),X.Rotator(0,0,yaw)); q.set_actor_label('MET_'+nm); q.set_folder_path('City/Metro'); q.set_editor_property('station',nm); q.set_editor_property('line',X.LinearColor(*ln,1)); way[nm]=(x,y,z,yaw)
    ups={d[1]:d for d in D['D'] if d[0]=='up'}; gates={d[1]:d for d in D['D'] if d[0]=='gate'}
    for nm,d in gates.items():
        _,_,x,y,z,yaw,ln=d; u=ups[nm]; z0=0
        hit=X.SystemLibrary.line_trace_single(a,X.Vector(x*100,-y*100,900),X.Vector(x*100,-y*100,-300),X.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],X.DrawDebugTrace.NONE,True)
        if hit: z0=hit.to_tuple()[4].z
        q=AS.spawn_actor_from_class(X.BKDoorway,X.Vector(x*100,-y*100,z0),X.Rotator(0,0,yaw)); q.set_actor_label('MTD_gate_'+nm); q.set_folder_path('City/Metro'); q.get_component_by_class(X.StaticMeshComponent).set_editor_property('static_mesh',G0); q.set_editor_property('station',nm); q.set_editor_property('down',True); q.set_editor_property('use_at',X.Vector(260,0,100)); ua=math.radians(u[5]+180); q.set_editor_property('to',X.Vector(u[2]*100,-u[3]*100,u[4]*100+110)); q.set_editor_property('to_yaw',u[5])
        w=AS.spawn_actor_from_class(X.BKDoorway,X.Vector(u[2]*100,-u[3]*100,u[4]*100),X.Rotator(0,0,u[5])); w.set_actor_label('MTD_up_'+nm); w.set_folder_path('City/Metro'); w.set_editor_property('station',nm); w.set_editor_property('down',False); w.set_editor_property('use_at',X.Vector(-60,0,110)); r=math.radians(yaw); w.set_editor_property('to',X.Vector(x*100+math.cos(r)*480,-y*100+math.sin(r)*480,z0+110)); w.set_editor_property('to_yaw',yaw)
    d=[q for q in AS.get_all_level_actors() if isinstance(q,X.BKDirector)][0]; names=[str(n) for n in d.get_editor_property('place_names')]; pl=list(d.get_editor_property('places')); keep=[(n,p) for n,p in zip(names,pl) if not n.startswith('Метро ')]
    for nm,(x,y,z,yaw) in way.items():
        if math.hypot(x,y)<1700: keep.append(('Метро «%s»'%nm,X.Vector(x*100,-y*100,z*100+20)))
    d.set_editor_property('places',[p for _,p in keep]); d.set_editor_property('place_names',[n for n,_ in keep]); log('stations',len(way),'gates',len(gates),'places',[n for n,_ in keep])
try:
    if 'mats' in STEPS: mats()
    if 'mods' in STEPS: imp('metro_mods.fbx',False)
    if 'mesh' in STEPS: imp('metro12.fbx',True)
    if 'ground' in STEPS: ground()
    if 'place' in STEPS: les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); place(); (signals() if 'signals' in STEPS else None); log('saved',les.save_current_level())
    log('METRO OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
