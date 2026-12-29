import sys,traceback
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats, bk_city
from bk_mats import EA,G,ML,AT
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\far15ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush()); FP='/Game/Birkun/People/Far'
try:
    for i in range(10):
        t=X.AssetImportTask(); t.filename=V+r'\crowd\T_Far_%d.exr'%i; t.destination_path=FP; t.destination_name='T_Far_%d'%i; t.automated=True; t.replace_existing=True; t.save=False; AT.import_asset_tasks([t]); a=EA.load_asset(FP+'/T_Far_%d'%i)
        for k,v in dict(compression_settings=X.TextureCompressionSettings.TC_HDR,srgb=False,mip_gen_settings=X.TextureMipGenSettings.TMGS_NO_MIPMAPS,filter=X.TextureFilter.TF_NEAREST,never_stream=True,address_x=X.TextureAddress.TA_CLAMP,address_y=X.TextureAddress.TA_CLAMP,power_of_two_mode=X.TexturePowerOfTwoSetting.NONE).items(): a.set_editor_property(k,v)
        EA.save_loaded_asset(a); log(i,a.blueprint_get_size_x(),a.blueprint_get_size_y())
    [EA.delete_asset(FP+'/M_BK_FarDead2') for _ in(0,) if EA.does_asset_exist(FP+'/M_BK_FarDead2')]; g=G('M_BK_FarDead2',FP); m=g.m; uv=g.e('TextureCoordinate'); cd=[g.e('PerInstanceCustomData',data_index=i,const_default_value=0.) for i in range(5)]; tx=g.e('TextureObjectParameter',parameter_name='Moves',texture=EA.load_asset(FP+'/T_Far_0')); tx.set_editor_property('sampler_type',X.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    mv=lambda k:g.custom('float N=R>.5?32:64; float B=R>.5?65:1; float f=frac(C)*N; float a=floor(f); float b=a+1>=N?0:a+1; uint tw,th; T.GetDimensions(tw,th); int x=(int)floor(UV.x*tw); float3 p=T.Load(int3(x,(int)(B+a),0)).xyz; float3 q=T.Load(int3(x,(int)(B+b),0)).xyz; return lerp(p,q,f-a);',[('UV',uv),('C',k),('R',cd[1]),('T',tx)])
    of=g.e('PreviousFrameSwitch'); g.c(mv(cd[0]),of,'Current Frame'); g.c(mv(cd[4]),of,'Previous Frame')
    tr=g.e('Transform',transform_source_type=X.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=X.MaterialVectorCoordTransform.TRANSFORM_WORLD); g.c(of,tr); g.out(tr,'WORLD_POSITION_OFFSET')
    co=g.custom('uint tw,th; T.GetDimensions(tw,th); return T.Load(int3((int)floor(UV.x*tw),0,0)).xyz;',[('UV',uv),('T',tx)]); vi=g.e('VertexInterpolator'); g.c(co,vi)
    g.out(g.custom('return C*lerp(.8,1.15,frac(R*7.7));',[('C',vi),('R',cd[2])]),'BASE_COLOR'); g.out(g.f(.82),'ROUGHNESS'); g.out(g.f(.3),'SPECULAR')
    m.set_editor_property('tangent_space_normal',False); wp=g.e('WorldPosition'); g.out(g.custom('float3 n=normalize(cross(ddy(P),ddx(P))); float3 v=normalize(V-P); return dot(n,v)<0?-n:n;',[('P',wp),('V',g.e('CameraPositionWS'))]),'NORMAL')
    ML.set_material_usage(m,X.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); ML.recompile_material(m); EA.save_loaded_asset(m); M={}
    for i in range(10):
        p=FP+'/MI_Far_%d'%i; k=EA.load_asset(p) if EA.does_asset_exist(p) else AT.create_asset('MI_Far_%d'%i,FP,X.MaterialInstanceConstant,X.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(k,m); ML.set_material_instance_texture_parameter_value(k,'Moves',EA.load_asset(FP+'/T_Far_%d'%i)); ML.update_material_instance(k); EA.save_loaded_asset(k); M['FAR_%d'%i]=k
    S=X.get_editor_subsystem(X.StaticMeshEditorSubsystem)
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\far15.fbx',FP):
        a=EA.load_asset(p.split('.')[0])
        if not isinstance(a,X.StaticMesh): continue
        bk_city.nanite(a,False); b=S.get_lod_build_settings(a,0); b.set_editor_property('use_full_precision_u_vs',True); b.set_editor_property('generate_lightmap_u_vs',False); b.set_editor_property('remove_degenerates',False); S.set_lod_build_settings(a,0,b); bk_city.slots(a,lambda s,_:M.get(s.split('.')[0])); a.set_editor_property('positive_bounds_extension',X.Vector(90,90,60)); a.set_editor_property('negative_bounds_extension',X.Vector(90,90,30)); EA.save_loaded_asset(a); log(a.get_name(),a.get_num_triangles(0),a.get_num_vertices(0) if hasattr(a,'get_num_vertices') else '',a.get_material(0).get_name(),a.get_bounding_box().max.z)
    log('FAR OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
