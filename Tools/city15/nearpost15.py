import pickle,numpy as np,json,farpost15 as farpost,shapely
from shapely.geometry import *; from shapely.ops import unary_union
O=farpost.O; C=pickle.load(open(O+'near15.pkl','rb')); L=pickle.load(open(O+'near_lines15.pkl','rb')); r={}
for k,M in C.items():
    n='n%d_%d'%(k[0]+20,k[1]+20)
    for s,ids in((0,('SM_AQ_','AQ_Conc')),(1,('SM_AW_','AQ_Water')),(2,('SM_AQ_','AQ_Pipe'))):
        w=M['m']==s; f=M['f'][w]; u=M['u'].reshape(-1,4,2)[w]
        if len(f): r[ids[0]+n+'|'+ids[1]]=M['v'][f][:,[0,1,2,0,2,3]].reshape(-1,3); r['uv:'+ids[0]+n+'|'+ids[1]]=u[:,[0,1,2,0,2,3]].reshape(-1,2)
G={}
for c in L: m=c[0].mean(0); G.setdefault((int(m[0]//400),int(m[1]//400)),[]).append(c)
for k,l in G.items(): r['SM_AN_n%d_%d|COL'%(k[0]+20,k[1]+20)]=farpost.nav(l)
for k,g in pickle.load(open(O+'nearwater15.pkl','rb')).items():
    n='n%d_%d'%(k[0]+20,k[1]+20)
    for a,v in g.items(): r[{'F_Water':'SM_CW_','BR_Conc':'SM_BW_','BR_Rail':'SM_BW_'}.get(a,'SM_BK_')+n+'|'+a]=v
np.savez_compressed(O+'nearA15.npz',**r); print(len(r))
P=[]
for c,o in L+[c for c in pickle.load(open(O+'far_lines15.pkl','rb')) if np.abs(c[0]).max()<4300]:
    s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]
    for t in np.arange(4,s[-1],13.): P.append((round(float(np.interp(t,s,c[:,0]))*100),round(-float(np.interp(t,s,c[:,1]))*100),-5))
json.dump(P,open(O+'stream15.json','w'),separators=(',',':')); print('stream',len(P))
