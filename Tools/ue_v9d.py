
import unreal,random,math,bk_city,ue_city2 as c2
X=unreal; EA=X.EditorAssetLibrary
def lights():
    r=random.Random(4); n=0; k=0
    for a in list(bk_city.AS.get_all_level_actors()):
        l=a.get_actor_label()
        if l.startswith('INL_Mall') or l.startswith('INL_Nest'):
            c=a.point_light_component; i=c.intensity
            if l.startswith('INL_Mall') and r.random()<.38: bk_city.AS.destroy_actor(a); k+=1; continue
            c.set_intensity(i*(.42 if 'Mall' in l else .55)); n+=1
    print('lights',n,'removed',k)
def plaza():
    c2.kill(('NEST_Plaza',)); m=EA.load_asset('/Engine/BasicShapes/Cube'); a=bk_city.AS.spawn_actor_from_object(m,X.Vector(33020,27020,-47.6),X.Rotator(0,0,math.degrees(math.atan2(14.5,183.4)))); a.set_actor_label('NEST_Plaza'); a.set_folder_path('City/Inside'); a.set_actor_scale3d(X.Vector(206,82,1)); a.static_mesh_component.set_material(0,EA.load_asset(c2.MP+'/IN_Tile')); a.static_mesh_component.set_editor_property('affect_distance_field_lighting',False)
def seats():
    for p in bk_city.fbx(r'D:\Birkun\Assets\Export\v9\seat.fbx',c2.FP):
        m=EA.load_asset(p.split('.')[0]); bk_city.slots(m,lambda s,n:EA.load_asset(c2.MP+'/'+s.split('.')[0])); bk_city.nanite(m); bk_city.SM.add_simple_collisions(m,X.ScriptCollisionShapeType.BOX)
    EA.save_directory(c2.FP); I=bk_city.read(c2.DT+'inter.bin'); h=bk_city.holder('CityCinema','City/Inside'); bk_city.ism(h,'I_FU_Seat',EA.load_asset(c2.FP+'/SM_FU_Seat'),I['FU_Seat'],2,coll=True,cull=7000); print('seats',len(I['FU_Seat']))
