
import urllib.request,time,os
L=open(r'D:\Birkun\Tools\geo.log','a',buffering=1,encoding='utf8'); D=r'D:\Birkun\MapData\full'
SRC=[('https://download.bbbike.org/osm/bbbike/Tashkent/Tashkent.osm.pbf','tashkent.osm.pbf'),('https://download.geofabrik.de/asia/uzbekistan-latest.osm.pbf','uzbekistan.osm.pbf')]
t0=time.time(); ok=False; dead=set()
while time.time()-t0<9000 and not ok:
    for u,n in SRC:
        if n in dead: continue
        O=os.path.join(D,n)
        try:
            have=os.path.getsize(O+'.part') if os.path.exists(O+'.part') else 0
            x=urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'Mozilla/5.0 BirKunGame/1.0','Range':'bytes=%d-'%have}),timeout=40); mode='ab' if x.status==206 else 'wb'; tot=have*(x.status==206)+int(x.headers['Content-Length']); t=time.time(); L.write('start %s %d/%d MB\n'%(n,have>>20,tot>>20))
            with open(O+'.part',mode) as f:
                k=0
                while True:
                    b=x.read(1<<17)
                    if not b: break
                    f.write(b); k+=len(b)
                    if k%(4<<20)<(1<<17): f.flush(); L.write('%s %d/%d MB %.0fs\n'%(n,f.tell()>>20,tot>>20,time.time()-t))
            if os.path.getsize(O+'.part')>=tot: os.replace(O+'.part',O); L.write('PBF OK %s\n'%n); ok=True; break
        except urllib.error.HTTPError as e:
            L.write('HTTP %s %s\n'%(n,e.code)); 
            if e.code in(403,404): dead.add(n)
            if e.code==416: os.replace(O+'.part',O); ok=True; break
        except Exception as e: L.write('ERR %s %s\n'%(n,str(e)[:80])); time.sleep(4)
