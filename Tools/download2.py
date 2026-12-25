
import urllib.request,json,os,hashlib,sys,time
from concurrent.futures import ThreadPoolExecutor
R=r'D:\Birkun\Assets\PolyHaven'; H={'User-Agent':'BirKunGameTools/1.0'}
T='grass_ground running_track rubberized_track wood_floor_deck weathered_planks marble_mosaic_tiles white_plaster_02 white_plaster_rough_01 red_brick_pavers concrete_pavement denim_fabric brown_leather'.split()
M='bolt_action_rifle_7_62 service_pistol ammo_box crowbar_01 machete wooden_military_crate old_military_crate metal_jerrycan_green vintage_radio_transceiver vintage_suitcase hatchet'.split()
log=open(os.path.join(R,'download2.log'),'w',buffering=1)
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
import zipfile,io
for a in ('Grass004','Grass001','Tiles107'):
    try:
        d=get('https://ambientcg.com/get?file=%s_2K-JPG.zip'%a); z=zipfile.ZipFile(io.BytesIO(d)); b=os.path.join(R,'textures','acg_'+a); os.makedirs(b,exist_ok=True)
        for i in z.namelist():
            if i.lower().endswith('.jpg') and '/' not in i and '..' not in i: open(os.path.join(b,i),'wb').write(z.read(i))
        log.write('acg %s %d\n'%(a,len(d)))
    except Exception as e: log.write('acg fail %s %r\n'%(a,e))
log.write('FINISHED ok %d of %d\n'%(n,len(jobs)))
