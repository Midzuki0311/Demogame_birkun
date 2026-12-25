
import sys,os,time,pickle; sys.path.insert(0,r'D:\Birkun\Tools'); sys.stdout=open(r'D:\Birkun\Tools\geo_run.log','w',buffering=1,encoding='utf8'); sys.stderr=sys.stdout
import geo; t=time.time(); P=r'D:\Birkun\MapData\full'; C=P+r'\parsed.pkl'
if os.path.exists(C): D=pickle.load(open(C,'rb'))
else: D=geo.read_pbf(P+r'\uzbekistan.osm.pbf'); pickle.dump(D,open(C,'wb'),protocol=4)
print({k:len(v) for k,v in D.items()},round(time.time()-t))
import numpy as np
if 'probe' in sys.argv:
    for tg,r,h in D['B']+D['A']:
        n=' '.join(str(tg.get(k,'')) for k in('name','name:ru','name:en')); l=n.lower()
        if any(k in l for k in('minor','chorsu','чорсу','hotel uzbekistan','узбекистан','телебаш','teleminora','tv tower','humo','хумо','milliy','navoi','навои','хаст','hazrati','istiqlol','дружб','цирк','sirk','magic','compass','samarqand darvoza','next','amir temur','амир')): x=np.array(r); c=x.mean(0); d=np.ptp(x,axis=0); print(n[:70],'|',tg.get('building',''),tg.get('height',''),tg.get('building:levels',''),[round(v) for v in c],[round(v) for v in d])
else:
    SK=pickle.load(open(P+r'\skip.pkl','rb')); geo.run(D,r'D:\Birkun\MapData\kit\city.pkl',(-1500,-1200,1500,1200),SK,bin_=(-1216,-1093,1265,1096))
print('RUN DONE',round(time.time()-t))
