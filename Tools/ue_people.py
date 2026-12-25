import unreal,os,glob
import bk_mats,bk_city
from bk_mats import G,X,EA,AT,ML
PD='/Game/Birkun/People'; MP=PD+'/Mat'; TX=PD+'/Tex'; NZ=bk_mats.NZ
N3='struct Y{float h(float3 p){p=frac(p*.3183099+.1); p*=17.0; return frac(p.x*p.y*p.z*(p.x+p.y+p.z));} float n(float3 x){float3 i=floor(x),f=frac(x); f=f*f*(3-2*f); return lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+float3(1,1,1)),f.x),f.y),f.z);} float r(float3 x){return 1-abs(n(x)*2-1);}}; Y y;\n'
def psp(g):
    a=g.e('PreSkinnedPosition'); v=g.e('VertexInterpolator'); ok=ML.connect_material_expressions(a,'',v,'')
    if not ok: ok=ML.connect_material_expressions(a,'',v,'VS')
    if not ok: print('INTERP FAIL')
    return v
def fin(g):
    ML.set_material_usage(g.m,X.MaterialUsage.MATUSAGE_SKELETAL_MESH); ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
def textures():
    S=r'D:\Birkun\Assets\MPFB\skins'; fs=[(f,'T_'+os.path.splitext(os.path.basename(f))[0].replace(' ','_')) for f in glob.glob(S+r'\*.png')]; KEEP=('young_lightskinned_male_diffuse','young_lightskinned_male_diffuse2','young_lightskinned_male_diffuse3','middleage_lightskinned_male_diffuse','old_lightskinned_male_diffuse','middleage_lightskinned_male_diffuse2'); fs=[q for q in fs if q[1][2:] in KEEP and 'thumb' not in q[1].lower() and not EA.does_asset_exist(TX+'/'+q[1])]; bk_mats.imp(fs,TX); EA.save_directory(TX)
    L=[p.split('.')[0] for p in EA.list_assets(TX)]; print('tex',[l.split('/')[-1] for l in L]); return L
def skin(L):
    pick=lambda *k: next((l for l in L if all(q in l.lower() for q in k) and not any(b in l.lower() for b in('female','normal','bump','spec','_nm'))),None)
    d=pick('young','lightskinned','male','diffuse') or pick('male','diffuse'); print('skin texture',d); g=G('M_BK_Skin',MP); m=g.m; m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    vc=g.e('VertexColor'); p=psp(g); D=g.tex('Skin',d) if d else g.vp('Flat',(.55,.33,.22)); z=g.sp('Dead',0)
    c=g.custom(N3+'float3 c=D*T; float l=dot(c,float3(.3,.5,.2)); float n=y.n(P*.28),n2=y.n(P*.9+7),v=y.r(P*.42+y.n(P*.2)*2.2); float3 lip=lerp(float3(.75,.45,.42),float3(.35,.22,.2),Z); c=lerp(c,c*lip,VC.r*.55); float3 d=lerp(l.xxx,c,.30)*lerp(float3(.78,.84,.70),float3(.98,.92,.80),n); d*=lerp(1,.62,pow(saturate(v),14)*.9); d=lerp(d,float3(.16,.055,.075),smoothstep(.62,.9,n2*.6+n*.5)*.55); c=lerp(c,d,Z); c=lerp(c,c*lerp(float3(.62,.48,.45),float3(.12,.07,.10),Z),VC.g*lerp(.45,.92,Z)); c=lerp(c,c*float3(.30,.30,.33),VA*.55*(.7+n2*.5)); float b=saturate(VC.b*1.5-(.25+n2*.35)); c=lerp(c,lerp(float3(.026,.001,.001),float3(.070,.004,.003),n2),saturate(b*1.6)); return c;',[('D',D),('T',g.vp('Tone',(1,1,1))),('VC',vc),('VA',(vc,'A')),('P',p),('Z',z)])
    g.out(c,'BASE_COLOR'); g.out(g.custom(N3+'float n=y.n(P*3.1); float b=saturate(VC.b*1.5-(.25+y.n(P*.9+7)*.35)); return lerp(lerp(.42,.56,n)-VC.r*.12,.16+.2*n,saturate(b*1.6));',[('VC',vc),('P',p)],1),'ROUGHNESS'); g.out(g.f(.4),'SPECULAR'); g.out(g.f(1),'OPACITY')
    # pores, and wrinkles on the dead
    g.out(g.custom(N3+'float e=.06; float f=22,k=.10; float3 q=P*f; float a=y.n(q),x=y.n(q+float3(e*f,0,0))-a,w=y.n(q+float3(0,0,e*f))-a; float3 q2=P*2.3*float3(1,1,2.4); float a2=y.r(q2),x2=y.r(q2+float3(.2,0,0))-a2,w2=y.r(q2+float3(0,0,.2))-a2; return normalize(float3(x*k+x2*.55*Z,w*k+w2*.55*Z,1));',[('P',p),('Z',z)]),'NORMAL'); return fin(g)
def eye():
    g=G('M_BK_Eye',MP); vc=g.e('VertexColor'); p=psp(g); z=g.sp('Dead',0); uv=g.e('TextureCoordinate')
    c=g.custom(N3+'float2 q=UV-.5; float r=length(q)*2,a=atan2(q.y,q.x); float s=y.n(float3(a*9,r*30,1)); float3 iris=I*(.55+s*1.1)*lerp(1.3,.5,smoothstep(.09,.15,r)); float3 w=lerp(float3(.70,.66,.63),float3(.55,.24,.20),smoothstep(.22,.65,r)); w=lerp(w,float3(.5,.08,.06),pow(y.r(float3(q*26,3)),16)*.5*smoothstep(.16,.4,r)); float3 h=r<.066?.003:lerp(iris,w,smoothstep(.150,.165,r)); float3 d=lerp(float3(.62,.63,.56),float3(.40,.30,.20),smoothstep(.10,.17,r)); d=lerp(d,float3(.42,.03,.02),smoothstep(.17,.42,r)*.9+pow(y.r(float3(q*22,5)),10)*.7*smoothstep(.13,.3,r)); d=lerp(d,.75,smoothstep(.05,.02,r)*.3); return lerp(h,d,Z);',[('UV',uv),('I',g.vp('Iris',(.10,.045,.018))),('Z',z)])
    g.out(c,'BASE_COLOR'); g.out(g.f(.04),'ROUGHNESS'); g.out(g.f(.6),'SPECULAR'); g.out(g.custom('float r=length(UV-.5)*2; return C*(1-smoothstep(.1,.24,r))*E;',[('C',c),('E',g.sp('Shine',0)),('UV',uv)]),'EMISSIVE_COLOR'); return fin(g)
def hair():
    g=G('M_BK_Hair',MP); g.m.set_editor_property('two_sided',True); vc=g.e('VertexColor')
    g.out(g.custom('return C*lerp(.55,1.5,VC.g)*lerp(.5,1.25,VC.r);',[('C',g.vp('Color',(.016,.011,.009))),('VC',vc)]),'BASE_COLOR'); g.out(g.sp('Rough',.42),'ROUGHNESS'); g.out(g.f(.35),'SPECULAR'); return fin(g)
def cloth():
    g=G('M_BK_Cloth',MP); g.m.set_editor_property('two_sided',True); vc=g.e('VertexColor'); p=psp(g); uv=g.e('TextureCoordinate')
    A,B=g.vp('Color',(.05,.06,.09)),g.vp('Second',(.3,.3,.3)); w=g.sp('Weave',90); d=g.sp('Dirt',0); b=g.sp('Blood',0); st=g.sp('Stripe',0); z0=g.sp('StripeZ',118); hz=g.sp('Zip',0)
    c=g.custom(N3+'float3 c=C; float s=step(abs(P.z-ZZ),4.5)*step(.5,ST); c=lerp(c,S,s); c=lerp(c,S,step(abs(P.x),.55)*step(0,P.y)*step(.5,ZP)*step(P.z,140)); float n=y.n(P*.09),n2=y.n(P*.35),n3=y.n(P*1.4); c*=lerp(.62,1.16,VC.r)*lerp(.88,1.1,n3)*1.0; float m=smoothstep(.42,.8,n*.6+n2*.4+saturate(.35-P.z/160)); c=lerp(c,float3(.075,.055,.035),m*D*.85); float q=smoothstep(.62,.72,y.n(P*.055+3)*.65+n2*.35+saturate((P.z-95)/200)*.35); c=lerp(c,lerp(float3(.018,.0012,.001),float3(.050,.003,.0025),n3),saturate(q*B)); return c;',[('C',A),('S',B),('P',p),('VC',vc),('W',w),('D',d),('B',b),('ST',st),('ZZ',z0),('ZP',hz)])
    g.out(c,'BASE_COLOR'); g.out(g.sp('Rough',.88),'ROUGHNESS'); g.out(g.f(.2),'SPECULAR'); return fin(g)
def simple():
    g=G('M_BK_Body',MP); vc=g.e('VertexColor'); g.out(g.vp('Color',(.5,.5,.5)),'BASE_COLOR'); g.out(g.sp('Rough',.5),'ROUGHNESS'); g.m.set_editor_property('two_sided',True); return fin(g)
CLO={ # top, second, stripe, zip, pants, shoe, sole
'Hero':((.012,.017,.046),(.3,.3,.3),0,0,(.011,.015,.040),(.010,.010,.011),(.012,.012,.012)),
'Friend_0':((.0085,.0085,.0095),(.3,.3,.3),0,0,(.0085,.0085,.0095),(.010,.010,.011),(.012,.012,.012)),
'Friend_1':((.030,.030,.033),(.1,.1,.1),0,0,(.09,.075,.055),(.45,.44,.42),(.6,.6,.58)),
'Friend_2':((.055,.075,.045),(.3,.3,.3),0,0,(.015,.015,.018),(.10,.06,.035),(.06,.05,.045)),
'Friend_3':((.026,.078,.055),(.05,.05,.05),0,0,(.010,.010,.012),(.20,.20,.195),(.60,.59,.55)),
'Zombie_0':((.14,.15,.17),(.2,.2,.2),0,0,(.03,.035,.05),(.04,.03,.025),(.03,.03,.03)),'Zombie_1':((.33,.31,.27),(.06,.10,.2),1,0,(.05,.045,.04),(.1,.1,.1),(.2,.2,.19)),'Zombie_2':((.05,.08,.07),(.2,.2,.2),0,1,(.02,.02,.025),(.02,.02,.02),(.2,.2,.2)),
'Zombie_3':((.10,.06,.04),(.2,.2,.2),0,1,(.04,.04,.04),(.03,.02,.015),(.02,.02,.02)),'Zombie_4':((.03,.09,.18),(.6,.6,.58),1,0,(.03,.03,.035),(.25,.25,.25),(.4,.4,.4)),'Zombie_5':((.13,.12,.06),(.2,.2,.2),0,0,(.05,.06,.08),(.06,.04,.03),(.1,.1,.1)),
'Ajina':((.30,.29,.27),(.2,.2,.2),0,0,(.27,.26,.24),(.05,.04,.04),(.03,.03,.03)),'Dev':((.035,.03,.028),(.2,.2,.2),0,0,(.04,.03,.02),(.02,.015,.01),(.02,.02,.02))}
CLO['HeroArms']=CLO['Hero']; [CLO.__setitem__(k+'_Body',CLO[k]) for k in('Hero','Friend_0','Friend_1','Friend_2','Friend_3')]; TONE={'Hero':(.70,.67,.64),'HeroArms':(.70,.67,.64),'Friend_0':(.70,.65,.61),'Friend_1':(.67,.62,.57),'Friend_2':(.62,.56,.50),'Friend_3':(.88,.85,.82),'Dev':(.55,.49,.46),'Ajina':(.85,.88,.90)}
def run(only=None):
    L=textures(); S,E,H,C,B=skin(L),eye(),hair(),cloth(),simple(); SK=EA.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple'); skel=SK.get_editor_property('skeleton'); pa=SK.get_editor_property('physics_asset'); q=lambda n,b,s,v: bk_mats.inst(n,b,None,s,v,MP)
    for f in sorted(glob.glob(r'D:\Birkun\Assets\Export\people\SK_*.fbx')):
        n=os.path.basename(f)[3:-4]
        if only and n not in only: continue
        ui=X.FbxImportUI(); [ui.set_editor_property(a,b) for a,b in dict(import_mesh=True,import_as_skeletal=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,automated_import_should_detect_type=False,mesh_type_to_import=X.FBXImportType.FBXIT_SKELETAL_MESH,skeleton=skel).items()]
        d=ui.skeletal_mesh_import_data; d.set_editor_property('vertex_color_import_option',X.VertexColorImportOption.REPLACE); d.set_editor_property('normal_import_method',X.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS); d.set_editor_property('use_t0_as_ref_pose',False); d.set_editor_property('update_skeleton_reference_pose',False); d.set_editor_property('import_morph_targets',False)
        t=X.AssetImportTask(); t.filename=f; t.destination_path=PD; t.destination_name='SK_'+n; t.automated=True; t.replace_existing=True; t.save=False; t.options=ui; AT.import_asset_tasks([t]); m=EA.load_asset(PD+'/SK_'+n)
        if not isinstance(m,X.SkeletalMesh): print('FAIL',n,[str(p) for p in t.imported_object_paths]); continue
        z=n[:3] in('Zom','Aji','Dev'); a,s,st,zp,pn,sh,so=CLO[n]; mk=n.replace('_Body',''); zv=1 if z else 0
        M={'MP_Skin':q('MI_%s_Skin'%mk,S,{'Dead':zv},{'Tone':TONE.get(n,(.74,.74,.74))}),'MP_Eye':q('MI_%s_Eye'%mk,E,{'Dead':zv,'Shine':(.10 if n[:3]=='Zom' else .55) if z else 0},{'Iris':(.10,.045,.018) if mk!='Friend_3' else (.09,.10,.05)}),'MP_Hair':q('MI_%s_Hair'%mk,H,{'Rough':.7 if z else .42},{'Color':(.045,.04,.035) if z and n!='Ajina' else ((.035,.022,.014) if mk=='Friend_3' else (.013,.009,.008))}),
         'MP_Top':q('MI_%s_Top'%mk,C,{'Stripe':st,'Zip':zp,'Dirt':.9 if z else .15,'Blood':1 if z else 0},{'Color':a,'Second':s}),'MP_Shirt':q('MI_Shirt',C,{'Dirt':.05,'Blood':0},{'Color':(.62,.62,.61)}),'MP_Tie':q('MI_Tie',C,{'Dirt':0,'Blood':0,'Rough':.5},{'Color':(.16,.008,.020)}),'MP_Pants':q('MI_%s_Pants'%mk,C,{'Dirt':.9 if z else .15,'Blood':.7 if z else 0},{'Color':pn}),'MP_Shoe':q('MI_%s_Shoe'%mk,C,{'Dirt':.6 if z else .2,'Rough':.6},{'Color':sh}),'MP_Sole':q('MI_%s_Sole'%mk,C,{'Dirt':.6 if z else .3,'Rough':.8},{'Color':so}),
         'MP_Teeth':q('MI_Teeth_%d'%zv,B,{'Rough':.25},{'Color':(.26,.18,.07) if z else (.62,.58,.5)}),'MP_Tongue':q('MI_Tongue_%d'%zv,B,{'Rough':.3},{'Color':(.05,.008,.01) if z else (.30,.08,.075)})}
        tx={'Hero':'young_lightskinned_male_diffuse2','HeroArms':'young_lightskinned_male_diffuse2','Friend_1':'young_lightskinned_male_diffuse','Friend_0':'young_lightskinned_male_diffuse3','Friend_3':'young_lightskinned_male_diffuse','Friend_2':'middleage_lightskinned_male_diffuse','Zombie_1':'old_lightskinned_male_diffuse','Zombie_3':'old_lightskinned_male_diffuse','Ajina':'old_lightskinned_male_diffuse'}.get(n,'middleage_lightskinned_male_diffuse2'); ta=EA.load_asset(TX+'/T_'+tx)
        if ta: ML.set_material_instance_texture_parameter_value(M['MP_Skin'],'Skin',ta); ML.update_material_instance(M['MP_Skin']); EA.save_loaded_asset(M['MP_Skin'])
        else: print('no skin tex',tx)
        ms=list(m.materials); 
        for i in ms:
            k=str(i.material_slot_name).split('.')[0]
            if k in M: i.set_editor_property('material_interface',M[k])
            else: print('no material',n,k)
        m.set_editor_property('materials',ms); m.set_editor_property('physics_asset',pa)
        E_=X.get_editor_subsystem(X.SkeletalMeshEditorSubsystem)
        try: print(n,'lod',E_.regenerate_lod(m,3 if z else 2) if n!='HeroArms' else '-')
        except Exception as e: print('lod',e)
        EA.save_loaded_asset(m); b=m.get_bounds(); print(n,'slots',len(ms),'size',[round(v*2,1) for v in b.box_extent.to_tuple()],'origin',[round(v,1) for v in b.origin.to_tuple()],'verts',E_.get_num_verts(m,0))
    EA.save_directory(PD)
def guns():
    M={'MW_Steel':(dict(Rough=.36,Metal=.85,Dust=.10),(.035,.037,.041)),'MW_Wood':(dict(Rough=.40,Metal=0,Dust=.08),(.17,.060,.020)),'MW_Black':(dict(Rough=.6,Metal=.1,Dust=.1),(.012,.012,.012)),'MW_Brass':(dict(Rough=.3,Metal=1,Dust=0),(.6,.4,.15))}; W='/Game/Birkun/Weapons'
    m_gun(); A=EA.load_asset(MP+'/M_BK_Gun'); I={k:bk_mats.inst(k,A,None,dict(Rough=s['Rough'],Metal=s['Metal'],Wood=1 if k=='MW_Wood' else 0),{'Color':v},W) for k,(s,v) in M.items()}
    for p in bk_city.fbx(r'D:\Birkun\Tools\guns2.fbx',W):
        m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,n:I.get(s.split('.')[0]) or EA.load_asset('/Game/Birkun/Props/Mat/MI_service_pistol')); bk_city.nanite(m,False); print('gun',m.get_name(),[round(v*2,1) for v in m.get_bounds().box_extent.to_tuple()])
    EA.save_directory(W)
def m_gun():
    g=G('M_BK_Gun',MP); lp=g.e('LocalPosition') if hasattr(X,'MaterialExpressionLocalPosition') else g.e('PreSkinnedPosition'); C=g.vp('Color',(.05,.05,.05)); R=g.sp('Rough',.4); w=g.sp('Wood',0); me=g.sp('Metal',.8); n=g.e('VertexNormalWS')
    a=g.custom(N3+'float n=y.n(P*.8),s=y.n(P*float3(3,9,9)),f=y.n(P*float3(.35,3.2,3.2)+y.n(P*.4)*1.5); float3 g=float3(P.y*.10,P.x*2.6,P.z*2.6+y.n(float3(P.y*.05,P.x*.3,P.z*.3))*5); float gr=y.n(g)*.6+y.n(g*2.7)*.4; return float3(lerp(n*.6+s*.4,gr*.7+f*.3,W),smoothstep(.72,.86,s*.55+n*.5),n);',[('P',lp),('W',w)])
    g.out(g.custom('float3 m=C*lerp(.7,1.35,A.x)+A.y*.10*float3(1,.96,.9); float3 w=C*lerp(.35,1.55,A.x); return lerp(m,w,W);',[('C',C),('A',a),('W',w)]),'BASE_COLOR'); g.out(g.custom('return saturate(R+(A.z-.5)*.25-A.y*.1);',[('R',R),('A',a)],1),'ROUGHNESS'); g.out(me,'METALLIC')
    ML.recompile_material(g.m); EA.save_loaded_asset(g.m)
