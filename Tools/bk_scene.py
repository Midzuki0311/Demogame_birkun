import unreal,json,math
import bk_city,bk_props,ue_park
X=unreal; AS=bk_city.AS; EA=X.EditorAssetLibrary
S=[(-5368,-26458),(-1649,-31775),(386,-32293),(2421,-32812),(-7134,-24182),(-5048,-23991),(-3548,-24213),(-9556,-22023),(-7554,-21390),(-883,-28448),(823,-29529),(2244,-30939),(4162,-34702),(499,-34821),(1699,-2634),(-6362,-14521),(-3669,-11297),(-2329,-9678),(-978,-8075),(379,-6488),(1803,-4944),(-4830,-13763),(798,-8415),(3670,-3556),(3321,-5776),(-9516,-18707)]
C=[(-11677,-11719),(-10700,-13540),(-9897,-14831),(-9094,-16121),(-2870,-21987),(-1453,-21493),(-55,-20902),(3985,-14016),(-2616,-17645),(-4115,-17526),(-7530,-14810),(-7872,-13337),(-8834,-12273),(-10250,-11728)]
ISL=[(400,-17600),(5800,-17200),(-3400,-20500),(11800,-26200)]
P=json.load(open('D:/Birkun/MapData/kit/park_poly.json'))
def ins(x,y):
    r=False; j=len(P)-1
    for i in range(len(P)):
        a,b=P[i],P[j]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: r=not r
        j=i
    return r
def light(lb,x,y,z,col,inten,rad):
    a=AS.spawn_actor_from_class(X.PointLight,X.Vector(x,y,z)); a.set_actor_label(lb); a.set_folder_path('Lights/Park'); l=a.point_light_component; l.set_editor_property('mobility',X.ComponentMobility.MOVABLE); l.set_editor_property('intensity_units',X.LightUnits.CANDELAS); l.set_intensity(inten); l.set_light_color(X.LinearColor(*col,1)); l.set_attenuation_radius(rad); l.set_cast_shadows(False); return a
def move():
    A={a.get_actor_label():a for a in AS.get_all_level_actors()}; p0,p1=X.Vector(26200,-19000,0),X.Vector(2500,-35200,0); yaw=-34.4
    if 'SafeMoved' not in [str(t) for t in A['BK_Safe_20_20'].tags]:
        for n in ['BK_Safe_20_20','SafeLight_0','Weapon_0_Rifle','Weapon_0_Pistol','Start_1','Start_2','Start_3','Start_4']:
            a=A[n]; v=a.get_actor_location(); d=X.Vector(v.x-p0.x,v.y-p0.y,0); c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); q=X.Vector(p1.x+d.x*c-d.y*s,p1.y+d.x*s+d.y*c,v.z); r=a.get_actor_rotation(); a.set_actor_location_and_rotation(q,X.Rotator(r.roll,r.pitch,r.yaw+yaw),False,True); print(n,[round(i) for i in q.to_tuple()],round(r.yaw+yaw))
        t=list(A['BK_Safe_20_20'].tags); t.append('SafeMoved'); A['BK_Safe_20_20'].tags=t
    d=A['Director']; c=list(d.get_editor_property('checkpoints')); print('cp',c); c[0]=X.Vector(2500,-35200,c[0].z); d.set_editor_property('checkpoints',c)
    for n in list(A):
        if n.startswith(('PL_',)): AS.destroy_actor(A[n])
    L=[a for n,a in A.items() if n.startswith('Lamp_') and ins(a.get_actor_location().x/100,-a.get_actor_location().y/100)]; print('old park lamps',len(L)); [AS.destroy_actor(a) for a in L]
    for i,(x,y) in enumerate(S): light('PL_Lamp_%d'%i,x,y,395,(1,.72,.42),46,1500)
    for i,(x,y) in enumerate(C): light('PL_Cube_%d'%i,x,y,70,(.45,.08,1),16,900)
    for i,(x,y) in enumerate(ISL): light('PL_Isl_%d'%i,x,y,150,(.55,.10,1),40,1600)
    k=0
    for n,a in A.items():
        if n.startswith('BK_Prop'): AS.destroy_actor(a); k+=1
    hard=('Car','Barrier','Planter','TrashCan')
    for c in A['CityProps'].get_components_by_class(X.InstancedStaticMeshComponent):
        if any(h in c.get_name() for h in hard):
            m=c.static_mesh
            if bk_city.SM.get_simple_collision_count(m)==0: bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX); EA.save_loaded_asset(m)
            c.set_collision_profile_name('BlockAll'); c.set_editor_property('can_ever_affect_navigation',True)
    print('colliders removed',k)
def extra():
    I=bk_city.read(r'D:\Birkun\MapData\kit\park.bin'); a=[q for q in AS.get_all_level_actors() if q.get_actor_label()=='CityPark'][0]
    H={c.get_name() for c in a.get_components_by_class(X.InstancedStaticMeshComponent)}
    for k in('PH_Suitcase','PH_MilCrate'):
        m=EA.load_asset(bk_props.PP+'/Mesh/SM_'+k)
        if m and k not in H: bk_city.ism(a,k,m,I[k],2,coll=False); print('added',k,len(I[k]))
def nav():
    A={a.get_actor_label():a for a in AS.get_all_level_actors()}; v=A['NavRoute']; o,e=v.get_actor_bounds(False); print('nav',o,e); s=v.get_actor_scale3d(); v.set_actor_location(X.Vector(-4500,-8300,300),False,True); v.set_actor_scale3d(X.Vector(s.x,s.y*32500/e.y,s.z)); print(v.get_actor_bounds(False))
    X.SystemLibrary.execute_console_command(X.get_editor_subsystem(X.UnrealEditorSubsystem).get_editor_world(),'RebuildNavigation')
def sun(p=-6,yaw=None,i=5.0,sky=1.6):
    for a in AS.get_all_level_actors():
        l=a.get_actor_label()
        if l=='Sun': r=a.get_actor_rotation(); print('sun',r); a.set_actor_rotation(X.Rotator(0,p,r.yaw if yaw is None else yaw),False); a.light_component.set_intensity(i)
        if l=='SkyLight': a.light_component.set_intensity(sky)

def furnish():
    A={a.get_actor_label():a for a in AS.get_all_level_actors()}
    for n,a in A.items():
        if n.startswith('SafeProp'): AS.destroy_actor(a)
    M=lambda n:EA.load_asset('/Game/Birkun/Props/Mesh/SM_PH_'+n); k=0
    ROOM=[(2500,-35200,96.3),(5165.65,8567.85,174.2),(-35798.5,19154.1,-0.8)]
    # f forward to the door, r right, z height, turn, name, solid
    L=[(-40,-245,101,95,'Radio',0),(-105,-240,101,80,'AmmoBox',0),(-135,-232,101,100,'AmmoBox',0),(-175,-240,101,20,'Hatchet',0),(-318,165,12,2,'MilCrateB',1),(-318,150,58.5,-4,'AmmoBox',0),(-250,268,12,30,'Jerrycan',0),(-212,272,12,-12,'Jerrycan',0),(-318,262,12,75,'Jerrycan',0),(-318,-185,12,3,'Suitcase',0),(-40,262,12,91,'MilCrate',1),(210,180,81,65,'AmmoBox',0),(300,-270,12,40,'Chair',0),(292,240,12,10,'TrashBag',0)]
    for cx,cy,yaw in ROOM:
        c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        for f,r,z,t,n,solid in L:
            m=M(n)
            if not m: print('no',n); continue
            a=AS.spawn_actor_from_object(m,X.Vector(cx+f*c-r*s,cy+f*s+r*c,z),X.Rotator(0,0,yaw+t+90)); a.set_actor_label('SafeProp_%d_%s'%(k,n)); a.set_folder_path('City/Safe'); a.static_mesh_component.set_collision_profile_name('BlockAll' if solid else 'NoCollision'); k+=1
    print('safe props',k)

