# a clear bright day: a photographed sky (Poly Haven, CC0) instead of the evening haze
import sys,traceback,json,os
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats
from bk_mats import EA,G,ML,AT
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\sky15ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush())
C=dict(bright=1.0,sun=7.5,sky=1.25,bias=.75,fog=.010,sat=1.08); 
if os.path.exists(V+r'\sky15.json'): C.update(json.load(open(V+r'\sky15.json')))
YAW=242.; U=.5947265625; ELEV=48.
def tex():
    p='/Game/Birkun/Textures/T_Sky15'
    if not EA.does_asset_exist(p):
        t=X.AssetImportTask(); t.filename=r'D:\Birkun\Assets\Sky15\T_Sky15.exr'; t.destination_path='/Game/Birkun/Textures'; t.destination_name='T_Sky15'; t.automated=True; t.replace_existing=True; t.save=False; AT.import_asset_tasks([t]); a=EA.load_asset(p); log('tex',a and (a.blueprint_get_size_x(),a.blueprint_get_size_y()))
        a.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_HDR_COMPRESSED); a.set_editor_property('srgb',False); a.set_editor_property('lod_group',X.TextureGroup.TEXTUREGROUP_SKYBOX); a.set_editor_property('address_y',X.TextureAddress.TA_CLAMP); a.set_editor_property('address_x',X.TextureAddress.TA_WRAP); a.set_editor_property('max_texture_size',16384)
        try: a.set_editor_property('virtual_texture_streaming',False)
        except Exception as e: log(e)
        EA.save_loaded_asset(a)
    return EA.load_asset(p)
def mat():
    t=tex(); g=G('M_Sky15','/Game/Birkun/Materials'); m=g.m; m.set_editor_property('shading_model',X.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided',True); m.set_editor_property('is_sky',True)
    cv=g.e('CameraVectorWS'); uv=g.custom('float3 d=-V; float a=atan2(d.y,d.x)/6.2831853; float e=asin(clamp(d.z,-1,1))/1.5707963; return float2(frac(a+R+1),clamp(1-e,0,.9985));',[('V',cv),('R',g.sp('Turn',0))],2)
    s=g.e('TextureSample',texture=t); s.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); s.set_editor_property('mip_value_mode',X.TextureMipValueMode.TMVM_MIP_LEVEL); g.c(uv,s,'UVs'); lv=g.f(.45)
    ok=False
    for pin in('Level','MipLevel','MipValue'):
        if ML.connect_material_expressions(lv,'',s,pin): ok=True; break
    log('mip',ok)
    c=g.custom('float3 d=-V; float3 c=S; float l=dot(c,float3(.2126,.7152,.0722)); c=max(lerp(l.xxx,c,K),0); float h=saturate(d.z*7); c=lerp(H,c,smoothstep(0,1,h*1.0+.0)); c=lerp(c,H*.55,saturate(-d.z*4)); return c*B;',[('V',cv),('S',s),('K',g.sp('Sat',1.12)),('H',g.vp('Horizon',(.62,.74,.90))),('B',g.sp('Bright',1))])
    g.out(c,'EMISSIVE_COLOR'); ML.recompile_material(m); EA.save_loaded_asset(m); return m
try:
    m=mat(); les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity'); AS=X.get_editor_subsystem(X.EditorActorSubsystem); A={}
    for a in list(AS.get_all_level_actors()):
        l=a.get_actor_label(); c=a.get_class().get_name()
        if l=='SkyDome15' or c=='VolumetricCloud': AS.destroy_actor(a); continue
        if c in('DirectionalLight','SkyLight','ExponentialHeightFog','PostProcessVolume','SkyAtmosphere'): A[c]=a
    i=bk_mats.inst('MI_Sky15',m,None,dict(Turn=(U-YAW/360.)%1,Bright=C['bright'],Sat=C['sat']),None,'/Game/Birkun/Materials')
    d=EA.load_asset('/Engine/EngineSky/SM_SkySphere'); b=d.get_bounding_box(); r=(b.max.x-b.min.x)/2; k=1200000./r; a=AS.spawn_actor_from_object(d,X.Vector(0,0,0)); a.set_actor_label('SkyDome15'); a.set_folder_path('Light'); a.set_actor_scale3d(X.Vector(k,k,k)); q=a.static_mesh_component; q.set_mobility(X.ComponentMobility.MOVABLE); q.set_material(0,i); q.set_collision_profile_name('NoCollision'); q.set_editor_property('cast_shadow',False)
    for n in('affect_distance_field_lighting','affect_dynamic_indirect_lighting','can_ever_affect_navigation','visible_in_ray_tracing'):
        try: q.set_editor_property(n,False)
        except Exception as e: log(n,e)
    log('dome r',r,'scale',k)
    s=A['DirectionalLight']; s.set_actor_rotation(X.Rotator(0,-ELEV,YAW-180),False); q=s.light_component; q.set_editor_property('intensity',C['sun']); q.set_editor_property('light_color',X.Color(r=255,g=243,b=226,a=255)); q.set_editor_property('light_source_angle',.55); q.set_editor_property('volumetric_scattering_intensity',.6)
    q=A['SkyLight'].light_component; q.set_editor_property('intensity',C['sky']); q.set_editor_property('real_time_capture',True); q.set_editor_property('lower_hemisphere_is_black',True)
    q=A['ExponentialHeightFog'].component
    for n,v in dict(fog_density=C['fog'],fog_height_falloff=.12,start_distance=4000.,fog_max_opacity=.72,fog_cutoff_distance=1000000.,enable_volumetric_fog=False).items():
        try: q.set_editor_property(n,v)
        except Exception as e: log(n,e)
    p=A['PostProcessVolume']; s=p.get_editor_property('settings'); v4=lambda a,b,c:X.Vector4(a,b,c,1)
    for n,v in dict(auto_exposure_bias=C['bias'],auto_exposure_min_brightness=.10,auto_exposure_max_brightness=3.2,bloom_intensity=.35,color_contrast=v4(1.05,1.05,1.05),color_saturation=v4(1.06,1.06,1.06),color_gain_highlights=v4(1.0,1.0,1.0),color_gain_shadows=v4(.97,1.0,1.04),film_grain_intensity=.03,scene_fringe_intensity=0.,sharpen=.85,vignette_intensity=.18,white_temp=6350.).items(): s.set_editor_property('override_'+n,True); s.set_editor_property(n,v)
    p.set_editor_property('settings',s); log('saved',les.save_current_level(),'SKY OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
