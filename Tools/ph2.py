
import urllib.request,json,os,concurrent.futures as cf
R=r"D:\Birkun\Assets\PolyHaven\models2"; H={'User-Agent':'BirKun/1.0'}
K=['service_pistol','bolt_action_rifle_7_62','medical_box','medical_tape','concrete_road_barrier','concrete_road_barrier_02','old_tyre','rusted_wheel_rim_01','rusted_wheel_rim_02','vintage_suitcase','metal_jerrycan_green','old_military_crate','wheelchair_01','machete','hatchet','cardboard_box_01','plastic_bottle_gallon','metal_trash_can','covered_car','stick_grenade']
def get(u,p):
    if os.path.exists(p): return
    os.makedirs(os.path.dirname(p),exist_ok=True); b=urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read(); open(p,'wb').write(b)
J=[]
for k in K:
    f=json.load(urllib.request.urlopen(urllib.request.Request('https://api.polyhaven.com/files/'+k,headers=H),timeout=30)); q=f['gltf']['2k']['gltf']; J.append((q['url'],os.path.join(R,k,os.path.basename(q['url']))))
    J+=[(v['url'],os.path.join(R,k,n)) for n,v in q['include'].items()]
with cf.ThreadPoolExecutor(4) as e: list(e.map(lambda a:get(*a),J))
open(os.path.join(R,'done.txt'),'w').write('ok %d'%len(J))
