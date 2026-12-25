
import unreal,bk_mats,bk_city,ue_city2 as c2
from bk_mats import X,EA
def nest():
    W=EA.load_asset('/Game/Birkun/Materials/M_BK_Wall'); O=bk_mats.inst('MK_Orange',W,{'A':'beige_wall_001'},dict(Tile=1,Grey=1,Dirt=.4,AvgLum=.6,RoughScale=.7),{'TintA':(.62,.17,.035),'TintB':(.62,.17,.035),'TintC':(.62,.17,.035)}); M={'MK_Orange':O}
    find=lambda s:next((EA.load_asset(p) for p in('/Game/Birkun/Materials/Kit/'+s,'/Game/Birkun/Park/Mat/'+s) if EA.does_asset_exist(p)),None); miss=set()
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\v9\kit_nest.fbx','/Game/Birkun/Kit'):
        m=EA.load_asset(p.split('.')[0])
        def f(s,n):
            s=s.split('.')[0]; s={'MK_Glass':'MK_GlassTower','MK_LED':'M_BK_LED'}.get(s,s); a=M.get(s) or find(s) or (EA.load_asset('/Game/Birkun/Materials/M_BK_LED') if s=='M_BK_LED' else None)
            if not a: miss.add(s)
            return a
        bk_city.slots(m,f); bk_city.nanite(m); print(m.get_name(),m.get_num_triangles(0))
    print('missing',miss); D=EA.load_asset('/Game/Birkun/Materials/Kit/MK_Dark'); R=EA.load_asset('/Game/Birkun/Materials/Kit/MI_G_Roof'); n=0
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\shell.fbx','/Game/Birkun/Shell'):
        m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,k:{'MS_Shell':D,'MS_Roof':R}.get(s.split('.')[0])); bk_city.nanite(m); n+=1
    EA.save_directory('/Game/Birkun/Kit'); EA.save_directory('/Game/Birkun/Shell'); print('shell',n)
def inside():
    M=c2.mats(); c2.imp('inter.fbx',c2.IP,M,coll=True); c2.imp('col.fbx',c2.KP,M,nan=lambda n:False,coll=True); c2.imp('signs.fbx',c2.FP,M); c2.place_inter(c2.twosided())
    for a in c2.AS.get_all_level_actors():      # room to walk around the tower
        if isinstance(a,X.NavMeshBoundsVolume): a.set_actor_location(X.Vector(1750,-6300,1000),False,False); s=a.get_actor_scale3d(); b=a.get_actor_bounds(False)[1]; a.set_actor_scale3d(X.Vector(s.x,s.y*(41000/max(1,b.y)),s.z)); print('nav',a.get_actor_bounds(False))
