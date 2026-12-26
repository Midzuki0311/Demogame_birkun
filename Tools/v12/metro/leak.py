import pickle,json,numpy as np,math,sys
M=pickle.load(open('metro.pkl','rb')); D=json.load(open('metro.json')); 
T={}
for k,d in M.items():
    v=np.array(d['v'],float); f=[]
    for q in d['f']:
        q=[j for j in q if j>=0]
        for i in range(1,len(q)-1): f.append((q[0],q[i],q[i+1]))
    if f: T[k]=v[np.array(f)]
A=np.concatenate(list(T.values())); C=A.mean(1)
rng=np.random.default_rng(1); L=np.array([(l[0]/100,-l[1]/100,l[2]/100) for l in D['L']])
near={'Xalqlar doʻstligi','Oʻzbekiston','Paxtakor','Alisher Navoiy'}; st={t[0]:t for t in D['T']}
out=[]
for li,p in enumerate(L):
    s=min(st.values(),key=lambda t:math.hypot(t[1]-p[0],t[2]-p[1]))
    if s[0] not in near and s[0]!='Chorsu': continue
    if p[2]>-.95 and p[2]>1: continue
    o=p-np.array([0,0,.6]); m=np.linalg.norm(C[:,:2]-o[:2],axis=1)<75; B=A[m]; e1=B[:,1]-B[:,0]; e2=B[:,2]-B[:,0]
    n=150; d=rng.normal(size=(n,3)); d[:,2]*=.5; d/=np.linalg.norm(d,axis=1)[:,None]; esc=[]
    for r in d:
        h=np.cross(r,e2); a=(e1*h).sum(1); ok=abs(a)>1e-9; f=1/np.where(ok,a,1); q=o-B[:,0]; u=f*(q*h).sum(1); w=np.cross(q,e1); v=f*(w@r); t=f*(e2*w).sum(1); hit=ok&(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)&(t>.02)
        if not hit.any(): esc.append((r,'none',99)); continue
        i=np.argmin(np.where(hit,t,1e9)); 
        jj=np.where(hit&(t<t[i]+.012))[0]; nr=(np.cross(e1[jj],e2[jj])@r).min()
        if nr>0: esc.append((r,'back',t[i]))
    b=[(tuple(float(c) for c in np.round(o+x[0]*min(x[2],99),1))) for x in esc if x[1]=='back']; nn=[tuple(float(c) for c in np.round(x[0],2)) for x in esc if x[1]=='none' and not(x[0][2]>.35 and o[2]>-2)]
    if len(b)>0 or nn: out.append((s[0],tuple(float(c) for c in np.round(o,1)),len(b),b[:3],len(nn),nn[:3]))
print(len(out)); 
for r in out[:60]: print(*r)
