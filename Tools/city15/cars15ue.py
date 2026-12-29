import sys,json,math,traceback,random
sys.path[:0]=[r'D:\Birkun\Tools\v13',r'D:\Birkun\Tools\v11',r'D:\Birkun\Tools']
import unreal as X
out=open(r'D:\Birkun\Tools\v13\cars15ue.txt','w',encoding='utf-8'); V='D:/Birkun/Tools/v13/'
def log(*a): out.write(' '.join(map(str,a))+'\n'); out.flush()
def go(src,h,b,seed,glass=1400):
    s=open(r'D:\Birkun\Tools\cars10.py',encoding='utf-8').read().replace("'CityCars10'","'%s'"%h).replace("'CityCarBoxes'","'%s'"%b).replace('D:/Birkun/Tools/v10/street/streets.json',V+src).replace('random.Random(77)','random.Random(%d)'%seed).replace('d0<1400','d0<%d'%glass); J=json.load(open(V+src)); G={'__name__':'c14'}
    s=s.replace('z>60','z>1500').replace("'blue':(.012,.03,.09),'red':(.17,.012,.010)","'blue':(.018,.075,.27),'red':(.34,.016,.012)").replace("'white':(.62,.62,.60)","'white':(.74,.74,.73)").replace("'silver':(.30,.31,.32)","'silver':(.36,.38,.41)").replace('cw=(.48,.17,.12,.12,.06,.05)','cw=(.36,.15,.14,.08,.15,.12)')
    if 'hz' in J: s=s.replace('z=ue_v9c.ground(x*100,-y*100)','z=HZ.get((x,y))'); G['HZ']={(a,b_):c for a,b_,c in J['hz']}
    exec(compile(s,'c14','exec'),G); log(h,G['spawn_cars']()); return G
try:
    les=X.get_editor_subsystem(X.LevelEditorSubsystem); les.load_level('/Game/Birkun/Maps/L_TashkentCity')
    G=go('streets15.json','CityCars10','CityCarBoxes',77); G['paints'](); G=go('cars15.json','CityCars13','CityCarBoxes13',1414); go('carsfar15.json','CityCarsFar','CityCarBoxesFar',55)
    AS=G['AS']
    for a in list(AS.get_all_level_actors()):
        if a.get_actor_label().startswith('DR3_'): AS.destroy_actor(a)
    r=random.Random(5); n=0
    for i,(x,y,a) in enumerate(json.load(open(V+'cars15.json'))['drive']):
        z=G['HZ'].get((x,y))
        if z is None or z>60: continue
        q=AS.spawn_actor_from_class(X.BKCar,X.Vector(x*100,-y*100,z+6),X.Rotator(0,0,-math.degrees(a))); q.set_actor_label('DR3_%02d'%i); q.set_folder_path('City/Drive'); q.set_editor_property('body',r.randint(0,4)); q.set_editor_property('paint',r.randint(0,5))
        try: q.rerun_construction_scripts()
        except Exception: pass
        n+=1
    log('drive',n,'saved',les.save_current_level(),'CARS OK')
except Exception: log(traceback.format_exc())
out.close(); X.SystemLibrary.quit_editor()
