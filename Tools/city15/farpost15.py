# water apart from the ground, banks and beds under it; everything into small npz files for Blender on the PC
import pickle,numpy as np,shapely,math,sys,collections
sys.path.insert(0,'/mnt/user-data/uploads/Birkun/Tools'); import geo
from shapely.geometry import *; from shapely.ops import unary_union
from multiprocessing import Pool
O='/mnt/user-data/outputs/v14/city/'
def poly(V): return unary_union(shapely.set_precision(shapely.polygons(V.reshape(-1,3,3)[:,:,:2].astype(float)),.001))
def bed(W,ed=lambda p:False):
    out=[]
    for g in getattr(W,'geoms',[W]):
        if g.geom_type!='Polygon' or g.area<1: continue
        g=g.simplify(.05); inn=Polygon(); d=.35
        for d in(1.5,.9,.5):
            inn=g.buffer(-d,join_style=2,mitre_limit=2)
            if inn.area>.38*g.area: break
        z=-min(1.15,.25+d*.62); inn=inn.simplify(.05); 
        if not g.contains(inn): inn=inn.intersection(g)
        b=g.boundary; ib=inn.buffer(-.01); shapely.prepare(ib)
        for t in geo.tris(inn) if not inn.is_empty else []: out+=[(*a[:2],z) for a in t]
        s=g.difference(inn); bi=inn.boundary if not inn.is_empty else None
        for t in geo.tris(s):
            h=[z if bi is not None and bi.distance(Point(a[:2]))<.004 else .02 for a in t]
            if min(h)>0:
                c=np.mean([a[:2] for a in t],0); cz=-min(-z,.62*b.distance(Point(c))+.0); 
                for i in range(3): out+=[(*t[i][:2],.02),(*t[(i+1)%3][:2],.02),(c[0],c[1],cz)]
            else: out+=[(*a[:2],q) for a,q in zip(t,h)]
    return np.array(out,np.float32)
def nav(L):
    return np.array([(*p[:2],.13) for t in geo.tris(shapely.set_precision(unary_union([LineString(c).buffer(o+.21,cap_style='flat',join_style=2) for c,o in L]),.005)) for p in t],np.float32)
WAT={'F_Water','F_Bank','BR_Conc','BR_Rail'}
def one(a):
    k,(G,M,L)=a; r={}; n='%d_%d'%(k[0]+50,k[1]+50)
    for s,V in G.items():
        if s=='F_Water': r['SM_CW_%s|F_Water'%n]=V
        elif s in('BR_Conc','BR_Rail'): r['SM_BW_%s|%s'%(n,s)]=V
        else: r['SM_CG_%s|%s'%(n,s)]=V
    if M:
        for s,ids in((0,('SM_AQ_','AQ_Conc')),(1,('SM_AW_','AQ_Water')),(2,('SM_AQ_','AQ_Pipe'))):
            f=M['f'][M['m']==s]; u=M['u'].reshape(-1,4,2)[M['m']==s]
            if len(f): v=M['v'][f]; r[ids[0]+n+'|'+ids[1]]=v[:,[0,1,2,0,2,3]].reshape(-1,3); r['uv:'+ids[0]+n+'|'+ids[1]]=u[:,[0,1,2,0,2,3]].reshape(-1,2)
    if len(L) and max(abs(k[0]+.5),abs(k[1]+.5))<4: r['SM_AN_%s|COL'%n]=nav(L)
    return k,r,L
if __name__=='__main__':
    R=pickle.load(open(O+'far15.pkl','rb')); part=0; D={}; sz=0; LN=[]
    with Pool(2) as p:
        for k,r,L in p.imap_unordered(one,R.items()):
            LN+=L; D.update(r); sz+=sum(v.nbytes for v in r.values())
            if sz>55e6: np.savez_compressed(O+'gz%d.npz'%part,**D); print('part',part,sz,flush=True); part+=1; D={}; sz=0
    np.savez_compressed(O+'gz%d.npz'%part,**D); pickle.dump(LN,open(O+'far_lines15.pkl','wb')); print('POST',part+1,len(LN))
