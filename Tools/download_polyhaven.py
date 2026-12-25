
import urllib.request,json,os,hashlib,sys,time
from concurrent.futures import ThreadPoolExecutor
R=r'D:\Birkun\Assets\PolyHaven'; H={'User-Agent':'BirKunGameTools/1.0'}
T='asphalt_02 worn_asphalt granite_tile granite_tile_03 concrete_pavers_02 rectangular_paving leafy_grass sparse_grass brushed_concrete concrete_wall_008 exterior_wall_cladding rectangular_facade_tiles_02 plastered_wall_04 beige_wall_001 concrete_floor_worn_001 granite_wall'.split()
M='concrete_road_barrier concrete_road_barrier_02 covered_car fire_hydrant metal_trash_can modular_street_seating modular_urban_apartments_facade street_lamp_01 street_lamp_02 utility_box_01 utility_box_02 water_manhole_cover trashbag old_tyre rusted_wheel_rim_01 planter_box_01 planter_box_02 shrub_01 shrub_02 shrub_03 shrub_04 dandelion_01 weed_plant_02 nettle_plant grass_medium_01 grass_medium_02 grass_bermuda_01 jacaranda_tree island_tree_02 tree_small_02 searsia_lucida dry_branches_medium_01 rollershutter_door rollershutter_window_01 security_light modular_chainlink_fence outdoor_table_chair_set_01 plastic_monobloc_chair_01 modular_electricity_poles flood_lights wooden_picnic_table potted_plant_04'.split()
log=open(os.path.join(R,'download.log'),'w',buffering=1)
def get(u): return urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read()
def safe(base,rel):
    p=os.path.normpath(os.path.join(base,rel))
    assert p.startswith(base+os.sep),p
    return p
jobs=[]
for k in T:
    f=json.loads(get('https://api.polyhaven.com/files/'+k))
    for m in ('Diffuse','nor_dx','arm','Displacement'):
        if m in f and '2k' in f[m]:
            x=f[m]['2k'].get('jpg') or f[m]['2k'].get('png'); b=os.path.join(R,'textures',k); jobs.append((x,safe(b,m+os.path.splitext(x['url'])[1])))
for k in M:
    f=json.loads(get('https://api.polyhaven.com/files/'+k)); x=f['blend']['2k']['blend']; b=os.path.join(R,'models',k)
    jobs.append((x,safe(b,k+'.blend')))
    for rel,i in x.get('include',{}).items(): jobs.append((i,safe(b,rel)))
log.write('jobs %d MB %.0f\n'%(len(jobs),sum(j[0]['size'] for j in jobs)/1e6))
def go(j):
    x,p=j
    assert x['url'].startswith('https://dl.polyhaven.org/'),x['url']
    for a in range(4):
        try:
            if not(os.path.exists(p) and os.path.getsize(p)==x['size']):
                d=get(x['url']); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(d)
            if hashlib.md5(open(p,'rb').read()).hexdigest()==x['md5']: return 1
            os.remove(p)
        except Exception as e: err=repr(e); time.sleep(2)
    log.write('FAIL %s\n'%p); return 0
n=0
with ThreadPoolExecutor(6) as e:
    for i,r in enumerate(e.map(go,jobs)):
        n+=r
        if i%25==0: log.write('done %d ok %d\n'%(i+1,n))
log.write('FINISHED ok %d of %d\n'%(n,len(jobs)))
