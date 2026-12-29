# the walk of the infected, point by point -> light meshes, textures of movement, colours
import os; os.environ['OPENCV_IO_ENABLE_OPENEXR']='1'
import struct,numpy as np,OpenEXR,sys,json
D=open('/mnt/user-data/uploads/Birkun/Tools/v13/far.bin','rb').read(); o=0
def rd(f):
    global o; v=struct.unpack_from('<'+f,D,o); o+=struct.calcsize('<'+f); return v if len(v)>1 else v[0]
def txt(): 
    global o; n=rd('i'); s=D[o:o+n].decode(); o+=n; return s
def arr(t,n):
    global o; a=np.frombuffer(D,t,n,o).copy(); o+=a.nbytes; return a
nm,NW,NR=rd('iii'); out={}; info=[]; W=4096
for k in range(nm):
    seed,wom,hair,beard=rd('iiii'); dark,grey,su,sv=rd('ffff'); C=np.array(rd('9f')).reshape(3,3); np_=rd('i'); parts=[]; nv0=0; IDX=[];REST=[];COL=[]; rg=np.random.default_rng(seed)
    skin=np.array([(.33,.225,.165),(.27,.18,.125),(.36,.26,.20),(.23,.15,.10)][seed%4])*np.array((.80,.90,.92)); hl=.055+(.009-.055)*dark; hc=np.array((hl*1.25,hl,hl*.8))*(1-grey)+np.array((.3,.3,.29))*grey
    side=rg.choice((-1,1)); bites=[(np.array((5.8*side,2,148.)),6.),(np.array((rg.uniform(-13,13),12,rg.uniform(100,130))),rg.uniform(7,13)),(np.array((-side*rg.uniform(24,45),4,rg.uniform(110,135))),8.)]
    for p in range(np_):
        name=txt(); lod,nv,ni,ns=rd('iiii'); secs=[(txt(),)+rd('ii') for _ in range(ns)]; idx=arr('<u4',ni).astype(np.int64); vb=arr('<f4',nv*5).reshape(-1,5); r=vb[:,2:5]; col=np.tile(skin,(nv,1)); keep=np.ones(ni//3,bool)
        for s,a,n in secs:
            u=np.unique(idx[a:a+n*3]); S=s.lower(); q=None
            if 'blazer' in S or 'jacket' in S: q=C[1]
            elif 'button' in S or 'neck' in S or 'top' in S or 'shirt' in S or 'tee' in S: q=C[0]
            elif 'slack' in S or 'skirt' in S: q=C[2]
            elif 'jean' in S: q=np.array((.045,.065,.115))
            elif 'belt' in S or 'oxford' in S or 'loafer' in S or 'shoe' in S or 'flat' in S or 'tie' in S: q=np.array((.018,.014,.012))
            elif 'eyelash' in S or 'eyeshell' in S or 'edge' in S or 'cartilage' in S or 'saliva' in S: keep[a//3:a//3+n]=False
            elif 'teeth' in S: q=np.array((.12,.10,.07))
            elif 'eye' in S: q=np.array((.30,.30,.27))
            if q is not None: col[u]=q
        if 'Face' in name:
            z=r[:,2]; top=z.max(); y=r[:,1]; yc=np.median(y[z>top-20]); x=np.abs(r[:,0])
            if not(hair==4 and not wom): m=(z>top-6.5)|((y<yc-1.0)&(z>top-(27 if wom else 16)))|((x>6.2)&(y<yc+2)&(z>top-(24 if wom else 12))); col[m]=hc
            m=(y>yc+4)&(np.abs(z-(top-11.8))<1.6)&(x<5.4)&(x>1.2); col[m]*=.38
            m=(y>yc+5)&(np.abs(z-(top-19.5))<3.0)&(x<3.6); col[m]=col[m]*.25+np.array((.11,.006,.005))*.75
            if beard and not wom: m=(y>yc+1)&(z<top-17)&(z>top-25); col[m]=col[m]*.45+hc*.55
        for c,rr in bites:
            d=np.linalg.norm((r-c)*np.array((1,.6,.75)),axis=1)+3*np.sin(r[:,0]*.9+seed)*np.cos(r[:,2]*.7); m=np.clip((rr-d)/3.5,0,1)[:,None]; col=col*(1-m*.92)+np.array((.085,.006,.005))*m*.92
        col*=(.86+.28*rg.random(nv))[:,None]; t=idx.reshape(-1,3)[keep]; IDX.append(t+nv0); REST.append(r); COL.append(col); nv0+=nv; parts.append((name,lod,len(t)))
    clips=[]
    for N in(NW,NR): sp,per=rd('ff'); clips.append((sp,per,arr('<f4',N*nv0*3).reshape(N,nv0,3)))
    idx=np.concatenate(IDX); col=np.concatenate(COL); P=np.concatenate([c[2] for c in clips]); print(k,seed,'woman' if wom else 'man',nv0,len(idx),[(a[-26:],b,c) for a,b,c in parts],'walk %.0f %.2f run %.0f %.2f'%(clips[0][0],clips[0][1],clips[1][0],clips[1][1]),'z',P[:,:,2].min().round(1),P[:,:,2].max().round(1),'loop',np.abs(clips[0][2][0]-clips[0][2][-1]).mean().round(2))
    used=np.unique(idx); mp=np.full(nv0,-1); mp[used]=np.arange(len(used)); idx=mp[idx]; P=P[:,used]; col=col[used]; n=len(used); W=4096 if n<=4096 else 8192; assert n<=W,n
    P[:,:,2]-=P[:,:,2].min(1).mean()-.5
    b=P[0]; T=np.zeros((NW+NR+1,W,3),np.float32); T[0,:n]=np.clip(col,0,1); T[1:,:n]=P-b; OpenEXR.File({'compression':OpenEXR.ZIP_COMPRESSION,'type':OpenEXR.scanlineimage},{'RGB':OpenEXR.Channel(T.astype(np.float16))}).write('T_Far_%d.exr'%k)
    v=b[idx].reshape(-1,3)*np.array((.01,-.01,.01)); uv=np.stack([(idx.ravel()+.5)/W,np.full(idx.size,.5)],1); v=v.reshape(-1,3,3)[:,::-1].reshape(-1,3); uv=uv.reshape(-1,3,2)[:,::-1].reshape(-1,2)
    out['SM_Far_%d|FAR_%d'%(k,k)]=v.astype(np.float32); out['uv:SM_Far_%d|FAR_%d'%(k,k)]=uv.astype(np.float32); info.append('%.1f %.1f %d'%(clips[0][0],clips[1][0],seed)); np.savez('/tmp/far%d.npz'%k,P=P,idx=idx,col=col)
np.savez_compressed('far15.npz',**out); open('/mnt/user-data/outputs/v14/src/Text/far.txt','w').write('\n'.join(info)+'\n'); print(info)
