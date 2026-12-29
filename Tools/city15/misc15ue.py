# facades of the far houses with plaster and depth, the map of the city
import sys,traceback,re
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X, bk_mats, ue_city2
from bk_mats import EA,ML,AT
V=r'D:\Birkun\Tools\v13'; out=open(V+r'\misc15ue.txt','w',encoding='utf-8'); log=lambda *a:(out.write(' '.join(map(str,a))+'\n'),out.flush())
try:
    t=X.AssetImportTask(); t.filename=V+r'\T_Map15.jpg'; t.destination_path='/Game/Birkun/UI'; t.destination_name='T_Map15'; t.automated=True; t.replace_existing=True; t.save=False; AT.import_asset_tasks([t]); a=EA.load_asset('/Game/Birkun/UI/T_Map15'); a.set_editor_property('lod_group',X.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property('never_stream',True); a.set_editor_property('compression_settings',X.TextureCompressionSettings.TC_DEFAULT); a.set_editor_property('mip_gen_settings',X.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP); EA.save_loaded_asset(a); log('map',a.blueprint_get_size_x())
    s=open(r'D:\Birkun\Tools\ue_city2.py',encoding='utf-8').read(); i=s.index('def m_far('); j=s.index('def m_ground('); f=s[i:j]
    def rep(a,b):
        global f
        if a not in f: log('NOT FOUND',a[:50])
        f=f.replace(a,b)
    rep("float mul=max(","float2 e_=f; float mul=max(")
    rep("w*=1-.35*smoothstep(.94,1,f.y)*step(1,T);","w*=1-.35*smoothstep(.94,1,f.y)*step(1,T); w*=lerp(1,clamp(PD.g/.52,.55,1.35),1-far*.8)*1.06; if(T<4&&on>.5&&f.x>R_.x-.025&&f.x<R_.y+.025&&f.y>R_.z-.05&&f.y<R_.z) w=float3(.60,.585,.55);")
    rep("float cov=(R_.y-R_.x)","float rs=T<4?ins*saturate(smoothstep(.80,1.,g_.y)*.62+smoothstep(.10,0.,g_.x)*.45+smoothstep(.93,1.,g_.x)*.2):0; room*=1-rs; frame*=1-rs*.8; float cov=(R_.y-R_.x)")
    rep("ins=[('UV',tc),('C',vc),('P',wp)]","pu=g.custom('float3 a=abs(N); float2 t=a.x>a.y?float2(P.y,-P.z):float2(P.x,-P.z); return t/260;',[('P',wp),('N',g.e('VertexNormalWS'))],2); pd=g.tex('A_D',bk_mats.T('plastered_wall_04','D'),pu); pn=g.tex('A_N',bk_mats.T('plastered_wall_04','N'),pu,'N'); ins=[('UV',tc),('C',vc),('P',wp),('PD',pd)]")
    rep("g.sp('Glow',.55)","g.sp('Glow',.10)")
    rep("return fin(g)","g.out(g.custom(code+'return normalize(float3(NN.xy*(1-ins)*(1-far)*1.1,1));',ins+[('NN',pn)]),'NORMAL'); return fin(g)")
    G=dict(ue_city2.__dict__); G['bk_mats']=bk_mats; exec(compile(f,'mfar','exec'),G); m=G['m_far'](); log('far',m.get_name() if m else m,'MISC OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
