
import urllib.request,urllib.parse,json,gzip,time,os,sys
O=r'D:\Birkun\MapData\full'; os.makedirs(O,exist_ok=True); LOG=open(O+r'\dl.log','a',buffering=1)
A,B,C,D=41.225,69.150,41.385,69.365; N=6
U=['https://overpass-api.de/api/interpreter','https://overpass.kumi.systems/api/interpreter']
QS={'b':'(way["building"](BB);relation["building"]["type"="multipolygon"](BB););out geom qt;',
 'r':'(way["highway"~"^(motorway|trunk|primary|secondary|tertiary|residential|unclassified|service|living_street|pedestrian|footway|cycleway|steps|path|.*_link)$"](BB);way["railway"~"^(rail|tram|subway)$"](BB);way["waterway"~"^(river|canal|stream|ditch)$"](BB););out geom qt;',
 'a':'(way["natural"~"^(water|wood|scrub)$"](BB);relation["natural"="water"](BB);way["leisure"~"^(park|garden|pitch|stadium|playground)$"](BB);relation["leisure"~"^(park|garden)$"](BB);way["landuse"](BB);node["natural"="tree"](BB);way["natural"="tree_row"](BB);node["railway"~"^(station|subway_entrance|halt)$"](BB);node["place"](BB);node["shop"="mall"](BB););out geom qt;'}
def get(q):
    for k in range(8):
        u=U[k%2 if k>1 else 0]
        try:
            r=urllib.request.Request(u,data=urllib.parse.urlencode({'data':'[out:json][timeout:170];'+q}).encode(),headers={'User-Agent':'BirKunGame/1.0 (hobby offline map)','Accept-Encoding':'gzip'})
            x=urllib.request.urlopen(r,timeout=200); d=x.read(); d=gzip.decompress(d) if x.headers.get('Content-Encoding')=='gzip' else d; j=json.loads(d)
            if 'remark' in j and 'error' in j['remark']: raise RuntimeError(j['remark'][:80])
            return j['elements']
        except Exception as e: LOG.write('retry %s %s\n'%(k,str(e)[:100])); time.sleep(8+10*k)
    return None
for i in range(N):
    for j in range(N):
        for t,q in QS.items():
            f=O+'\\%s_%d_%d.json.gz'%(t,i,j)
            if os.path.exists(f): continue
            bb='%.5f,%.5f,%.5f,%.5f'%(A+(C-A)*i/N,B+(D-B)*j/N,A+(C-A)*(i+1)/N,B+(D-B)*(j+1)/N); s=time.time(); e=get(q.replace('BB',bb))
            if e is None: LOG.write('FAIL %s\n'%f); continue
            KEEP=('building','building:levels','height','name','name:ru','amenity','shop','highway','railway','waterway','natural','leisure','landuse','lanes','width','bridge','tunnel','layer','area','place','surface','oneway','tourism','man_made','station','building:colour','building:material','roof:shape')
            out=[]
            for x in e:
                y={'i':x['id'],'t':x['type'][0],'g':{k:v for k,v in x.get('tags',{}).items() if k in KEEP}}
                if 'geometry' in x: y['p']=[[round(p['lat'],6),round(p['lon'],6)] for p in x['geometry'] if p]
                elif 'lat' in x: y['p']=[[x['lat'],x['lon']]]
                elif 'members' in x: y['m']=[[m['role'],[[round(p['lat'],6),round(p['lon'],6)] for p in m['geometry'] if p]] for m in x['members'] if m.get('geometry')]
                out.append(y)
            with gzip.open(f+'.tmp','wt') as z: json.dump(out,z,separators=(',',':'))
            os.replace(f+'.tmp',f); LOG.write('%s %d %d n=%d %.0fs\n'%(t,i,j,len(out),time.time()-s)); time.sleep(2)
LOG.write('DONE\n')
