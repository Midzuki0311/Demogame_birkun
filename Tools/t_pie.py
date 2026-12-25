
import unreal as X
def W(): return X.get_editor_subsystem(X.UnrealEditorSubsystem).get_game_world()
def H(): return X.GameplayStatics.get_player_pawn(W(),0)
def all(c): return X.GameplayStatics.get_all_actors_of_class(W(),c)
def look(p=0,y=0): X.GameplayStatics.get_player_controller(W(),0).set_control_rotation(X.Rotator(roll=0,pitch=p,yaw=y))
def at(x,y,z=120,p=0,yaw=None):
    H().set_actor_location(X.Vector(x,y,z),False,True)
    if yaw is not None: look(p,yaw)
def face(a,d=170,h=0,side=0):
    f=a.get_actor_forward_vector(); r=a.get_actor_right_vector(); v=a.get_actor_location(); q=v+f*d+r*side; H().set_actor_location(q,False,True)
    t=X.MathLibrary.find_look_at_rotation(q+X.Vector(0,0,64),v+X.Vector(0,0,h)); look(t.pitch,t.yaw)
def take(kind,yaw=None):
    for a in all(X.BKPickup):
        if a.get_editor_property('item')==kind:
            v=a.get_actor_location(); H().set_actor_location(X.Vector(v.x-90,v.y,v.z+95),False,True); t=X.MathLibrary.find_look_at_rotation(X.Vector(v.x-90,v.y,v.z+160),v); look(t.pitch,t.yaw); print('at',v.to_tuple()); return
def cam(x,y,z,p,yw,fov=60):
    pc=X.GameplayStatics.get_player_controller(W(),0); c=[a for a in all(X.CameraActor) if a.actor_has_tag('T')]
    c=c[0] if c else X.GameplayStatics.begin_deferred_actor_spawn_from_class(W(),X.CameraActor,X.Transform())
