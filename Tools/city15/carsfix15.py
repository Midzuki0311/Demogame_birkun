import json,pickle,numpy as np,math,shapely
from shapely.geometry import *; from shapely.strtree import STRtree
import wtr15,geo
S=pickle.load(open('strips15.pkl','rb')); pol=[];inf=[]
for q in S:
    if q['k']!='road': continue
    p,h,on=q['p'],q['h'],q['on']
    for e in range(len(p)-1):
        if on[e] and on[e+1]:
            d=p[e+1]-p[e]; L=np.hypot(*d)
            if L<.05: continue
            d=d/L; n=np.array([-d[1],d[0]])*q['wd']; pol.append(Polygon([p[e]-n-d*.6,p[e+1]-n+d*.6,p[e+1]+n+d*.6,p[e]+n-d*.6])); inf.append((p[e],d,L,h[e],h[e+1]))
T=STRtree(pol); D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb'))
WL=[LineString(l).buffer(wtr15.kind(t)[1]+.3,cap_style='flat',quad_segs=2) for t,l in D['R'] if len(l)>1 and t.get('waterway') and wtr15.kind(t)]; TW=STRtree(WL)
RD=[LineString(l).buffer(max(1.5,(geo.num(t.get('width'),0) or (geo.num(t.get('lanes'),0)*3.4+.8) or geo.W_[t['highway']])/2),cap_style='flat',quad_segs=2) for t,l in D['R'] if len(l)>1 and t.get('highway') in geo.W_]; TR=STRtree(RD)
def lift(x,y,a=None):
    P=Point(x,y); best=0
    for j in T.query(P,predicate='intersects'):
        q=inf[j]
        if a is None or abs(math.cos(a)*q[1][0]+math.sin(a)*q[1][1])>.80: t=np.clip((np.array([x,y])-q[0])@q[1]/q[2],0,1); best=max(best,q[3]+(q[4]-q[3])*t)
    return best
wet=lambda x,y:len(TW.query(Point(x,y),predicate='intersects')) and not len(TR.query(Point(x,y),predicate='intersects'))
if __name__=='__main__':
  for f in('streets14.json','cars14.json','carsfar.json'):
    J=json.load(open(f)); hz={(a,b):c for a,b,c in J['hz']}; up=out=0; keep=[]
    for c in J['cars']:
        x,y,a=c[1:4]; b=lift(x,y,a)
        if b>.05: hz[(x,y)]=(hz.get((x,y)) or 5)+b*100+3; up+=1
        elif wet(x,y): out+=1; continue
        keep.append(c)
    J['cars']=keep; J['hz']=[(a,b,round(c,1) if c is not None else c) for (a,b),c in hz.items()]; json.dump(J,open(f.replace('14','15') if '14' in f else 'carsfar15.json','w')); print(f,'up',up,'out',out,len(keep))
