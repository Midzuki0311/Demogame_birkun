# the graph of streets for the navigator of the phone -> Text/roads.bin
import pickle,struct,zlib,collections,math,numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
D=pickle.load(open('/mnt/user-data/uploads/Birkun/MapData/full/parsed.pkl','rb'))
CAR={'primary':1,'secondary':1,'tertiary':1,'trunk':1,'primary_link':1,'trunk_link':1,'secondary_link':1,'tertiary_link':1,'residential':1,'living_street':1,'unclassified':1,'unclassified_link':1,'service':2,'busway':2}
WALK={'footway':3,'pedestrian':3,'path':3,'steps':3}
adj=collections.defaultdict(dict); P={}
def key(p): return (round(p[0]*4),round(p[1]*4))
for t,l in D['R']:
    h=t.get('highway'); k=CAR.get(h) or WALK.get(h)
    if not k or t.get('tunnel')=='yes' and h in WALK: continue
    if k==3 and not any(math.hypot(l[0][0]-x,l[0][1]-y)<r for x,y,r in((0,0,900),(2300,-1800,1700),(3200,-2500,900),(1380,-1030,700))): continue
    for a,b in zip(l[:-1],l[1:]):
        if max(map(abs,(*a,*b)))>5990: continue
        A,B=key(a),key(b)
        if A!=B: adj[A][B]=adj[B][A]=min(k,adj[A].get(B,9))
# contraction of points between crossings with a tolerance of 1.2 m
keep={n for n,v in adj.items() if len(v)!=2 or len(set(v.values()))>1}; E=[]; seen=set()
def rdp(c,tol=5.):
    if len(c)<3: return c
    a,b=np.array(c[0],float),np.array(c[-1],float); d=b-a; L=np.hypot(*d); q=np.array(c,float)-a; r=np.abs(q[:,0]*d[1]-q[:,1]*d[0])/L if L>0 else np.hypot(*q.T); i=int(r.argmax())
    return [c[0],c[-1]] if r[i]<tol else rdp(c[:i+1])[:-1]+rdp(c[i:])
for n in list(keep):
    for m in adj[n]:
        if (n,m) in seen: continue
        c=[n,m]; k=adj[n][m]
        while c[-1] not in keep:
            x=[q for q in adj[c[-1]] if q!=c[-2]]
            if not x: break
            c.append(x[0])
            if c[-1]==n: break
        seen.add((c[0],c[1])); seen.add((c[-1],c[-2])); c=rdp(c); E+=[(a,b,k) for a,b in zip(c[:-1],c[1:])]
ids={}; X=[]
for a,b,k in E:
    for q in(a,b):
        if q not in ids: ids[q]=len(X); X.append(q)
I=np.array([(ids[a],ids[b],k) for a,b,k in E]); n=len(X); g=coo_matrix((np.ones(len(I)),(I[:,0],I[:,1])),(n,n)); _,lab=connected_components(g,False); big=np.bincount(lab).argmax(); ok=lab==big
new=np.cumsum(ok)-1; X=np.array(X)[ok]; I=I[ok[I[:,0]]]; I[:,0]=new[I[:,0]]; I[:,1]=new[I[:,1]]; print('nodes',len(X),'edges',len(I),'of parts',n)
b=struct.pack('<ii',len(X),len(I))+X.astype('<i2').tobytes()+I[:,:2].astype('<i4').tobytes()+I[:,2].astype('u1').tobytes()
open('../src/Text/roads.bin','wb').write(struct.pack('<i',len(b))+zlib.compress(b,9)); np.savez('roads17.npz',X=X/4.,I=I); import os; print(os.path.getsize('../src/Text/roads.bin'))
