import pickle,cv2,numpy as np,sys
d=pickle.load(open('mall.pkl','rb')); S=6; X0,Y0=280,22; W,H=int(190*S),int(322*S)
def im(k):
    a=np.full((H,W,3),255,np.uint8); T=lambda x,y:(int((x-X0)*S),int((Y0+322-y)*S))
    for n,m in d['M'].items():
        c={'F':(235,235,235),'S':(90,90,90)}.get(n[0]); 
        v=m['v']; 
        for f,mm in zip(m['f'],m['m']):
            p=v[f[f>=0]]; z0,z1=p[:,2].min(),p[:,2].max(); mt=m['mats'][mm]
            if z1-z0<.02 and abs(z0-k*6)<.05: col={'ML_Floor':(235,235,240),'IN_Wood':(150,190,220),'IN_Marble':(200,215,220),'IN_Marble2':(150,150,150),'IN_Tile':(215,205,190),'IN_Stone':(190,190,190),'IN_Carpet':(120,120,200),'ML_Play':(200,160,220)}.get(mt,(245,245,245)); cv2.fillPoly(a,[np.array([T(*q[:2]) for q in p],int)],col)
    for n,m in d['M'].items():
        v=m['v']
        for f,mm in zip(m['f'],m['m']):
            p=v[f[f>=0]]; z0,z1=p[:,2].min(),p[:,2].max()
            if z1-z0>.5 and z0<k*6+1 and z1>k*6+.9 and n not in('Roof',): cv2.polylines(a,[np.array([T(*q[:2]) for q in p],int)],False,(60,60,60) if n!='Rail' else (0,120,220),1)
    C={'Pane':(255,120,0),'FU_Counter':(0,0,200),'PH_CafeTable':(0,140,0),'PH_CafeChair':(0,200,0),'FU_Mannequin':(200,0,200),'FU_Gondola':(120,60,0),'FU_Rack':(0,90,160),'FU_Panel':None}
    for n,L in d['I'].items():
        c=C.get(n,(110,110,110))
        if c is None: continue
        for r in L:
            if k*600-1<=r[2]<k*600+500: cv2.circle(a,T(r[0]/100,-r[1]/100),2,c,-1)
    for x,y,z,ang,kk in d['C']:
        if abs(z-k*6)<1: cv2.circle(a,T(x,y),14,(0,0,255),2)
    for s in d['S']:
        if k*600<=s[3]<k*600+600: cv2.putText(a,s[0][:10],T(s[1]/100,-s[2]/100),0,.32,(0,0,0),1)
    return a
cv2.imwrite('/tmp/v0.png',np.hstack([im(0),im(1)])); cv2.imwrite('/tmp/v1.png',np.hstack([im(2),im(3)]))
