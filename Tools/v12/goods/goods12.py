import sys,os,traceback
sys.path.insert(0,r'D:\Birkun\Tools\v12'); sys.path.insert(1,r'D:\Birkun\Tools\v11'); sys.path.insert(2,r'D:\Birkun\Tools'); sys.path.insert(3,r'D:\Birkun\Tools\pylib')
import unreal as X,bk_mats,bk_city
from bk_mats import EA,G,NZ,ML,AT
V=r'D:\Birkun\Tools\v12'; P='/Game/Birkun/Mall/Goods'; IM='/Game/Birkun/City2/Mat'; out=open(V+r'\goods12.txt','w',encoding='utf-8')
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
try:
    for n in('T_GD_Pack','T_GD_Cloth','T_GD_Pal'):
        t=X.AssetImportTask(); t.filename=V+'\\goods\\'+n+'.png'; t.destination_path=P; t.automated=True; t.replace_existing=True; t.save=True; AT.import_asset_tasks([t])
    q=EA.load_asset(P+'/T_GD_Pal'); q.set_editor_property('filter',X.TextureFilter.TF_NEAREST); q.set_editor_property('mip_gen_settings',X.TextureMipGenSettings.TMGS_NO_MIPMAPS); q.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_EDITOR_ICON); EA.save_loaded_asset(q)
    def mat(name,tex,shift,rough,glow=0.,ext=''):
        g=G(name,P); k=g.e('PerInstanceCustomData',data_index=0,const_default_value=0); uv=g.e('TextureCoordinate')
        if shift: uv=g.custom('float a=floor(frac(K*7.13)*8)/8,b=floor(frac(K*31.7)*8)/8; return UV+float2(%s,b);'%('a' if shift>1 else '0'),[('UV',uv),('K',k)],2)
        t=g.tex('Tex',P+'/'+tex,uv)
        c=g.custom(ext or 'return C*.92;',[('C',t)]); 
        if glow: g.out(g.custom('return C*%s;'%glow,[('C',t)]),'EMISSIVE_COLOR')
        g.out(c,'BASE_COLOR'); g.out(g.f(rough),'ROUGHNESS'); g.out(g.f(.45),'SPECULAR')
        for u in('NANITE','INSTANCED_STATIC_MESHES'): ML.set_material_usage(g.m,getattr(X.MaterialUsage,'MATUSAGE_'+u))
        ML.recompile_material(g.m); EA.save_loaded_asset(g.m); return g.m
    M={'GD_Pack':mat('GD_Pack','T_GD_Pack',1,.38),'GD_Menu':mat('GD_Menu','T_GD_Pack',1,.5,2.2),'GD_Cloth':mat('GD_Cloth','T_GD_Cloth',2,.88,0.,'return C*.85;'),'GD_Pal':mat('GD_Pal','T_GD_Pal',0,.34)}
    for p in EA.list_assets(IM):
        n=p.split('/')[-1].split('.')[0]
        if n.startswith('FU_'): M[n]=EA.load_asset(p)
    M['FU_Screen']=EA.load_asset(IM+'/M_BK_Screen'); miss=set(); n=0
    for f,d in(('goods_fu.fbx','/Game/Birkun/City2/Fur'),('goods_gd.fbx','/Game/Birkun/Mall')):
        for p in bk_city.fbx(r'D:\Birkun\Assets\Export'+'\\'+f,d):
            m=EA.load_asset(p.split('.')[0])
            if not isinstance(m,X.StaticMesh): continue
            [miss.add(str(s.material_slot_name)) for s in m.static_materials if str(s.material_slot_name) not in M]; bk_city.slots(m,lambda s,q:M.get(s)); bk_city.nanite(m)
            b=bk_city.SM.get_lod_build_settings(m,0); b.set_editor_property('distance_field_resolution_scale',0.); bk_city.SM.set_lod_build_settings(m,0,b)
            bk_city.SM.remove_collisions(m); bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m); n+=1; log(m.get_path_name(),m.get_num_triangles(0),bk_city.SM.get_simple_collision_count(m))
    log('meshes',n,'missing',miss); log('GOODS OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
