import numpy as np, zipfile, wave, glob
from PIL import Image
from scipy import ndimage as N, signal as G
r=np.random.default_rng(4); S=1024
def noise(s,seed):
    a=np.random.default_rng(seed).standard_normal((S,S)); a=N.gaussian_filter(a,s,mode='wrap'); return (a-a.mean())/a.std()
# camouflage of four colours with ragged edges
b=sum(noise(s,i+1)*w for i,(s,w) in enumerate(((46,1),(18,.55),(6,.22)))); c=sum(noise(s,i+11)*w for i,(s,w) in enumerate(((38,1),(14,.6),(5,.25)))); d=sum(noise(s,i+21)*w for i,(s,w) in enumerate(((30,1),(10,.7),(4,.3))))
C=np.array([(108,106,74),(74,82,48),(60,48,32),(30,33,26)],float)/255
I=np.zeros((S,S,3))+C[0]; I[b>-.05]=C[1]; I[c>.75]=C[2]; I[d>1.0]=C[3]
I=N.gaussian_filter(I,(.7,.7,0),mode='wrap'); yy,xx=np.mgrid[:S,:S]
weave=.5+.25*np.sin(xx*np.pi/2)+.25*np.sin(yy*np.pi/2); rip=((xx%32<1.5)|(yy%32<1.5))*1.0
I*=(.90+.14*weave)[...,None]*(1+.06*noise(60,50))[...,None]*(1-.10*rip)[...,None]; Image.fromarray((I.clip(0,1)*255).astype('uint8')).save('a/T_AR_Camo.png')
h=weave*.5+rip*.9+.15*noise(2,7); gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.45; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.45; n=np.dstack([-gx,-gy,np.ones_like(h)]); n/=np.linalg.norm(n,axis=2,keepdims=True); Image.fromarray(((n*.5+.5)*255).astype('uint8')).save('a/T_AR_Cloth_N.png')
# wear: R spots of dirt, G scratches, B fine grain
dirt=(noise(40,60)*.6+noise(12,61)*.5+noise(3,62)*.35); dirt=(dirt*.22+.5).clip(0,1); sc=np.zeros((S,S))
for i in range(420):
    x,y=r.integers(0,S,2); a=r.normal(.3,.9); l=r.exponential(60)
    for t in range(int(l)): sc[int(y+np.sin(a)*t)%S,int(x+np.cos(a)*t)%S]=r.uniform(.4,1)
sc=N.gaussian_filter(sc,.6,mode='wrap'); gr=(noise(1,70)*.16+.5).clip(0,1); Image.fromarray((np.dstack([dirt,sc.clip(0,1),gr])*255).astype('uint8')).save('a/T_AR_Wear.png')
# sounds
F=44100
def put(n,a,g=.85):
    a=np.asarray(a,float); a=a/np.abs(a).max()*g; w=wave.open('a/S_%s.wav'%n,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(F); w.writeframes((a*32767).astype('<i2').tobytes()); w.close()
t=lambda s:np.arange(int(F*s))/F
def tone(f,s,dec=6,h=((1,1),(2,.35),(3,.12))): x=t(s); return sum(a*np.sin(2*np.pi*f*k*x) for k,a in h)*np.exp(-x*dec)*np.minimum(1,x*400)
def at(L,s): 
    o=np.zeros(int(F*s))
    for p,a in L: i=int(p*F); k=min(len(a),len(o)-i); o[i:i+k]+=a[:k]
    return o
put('Ring',at([(p,tone(f,.5,5)) for p,f in((0,880),(.16,1108.7),(.32,1318.5),(.48,1108.7),(.80,880),(.96,1108.7),(1.12,1318.5),(1.28,1760))],2.0),.55)
def buzz(s): x=t(s); return (np.sin(2*np.pi*158*x)+.5*np.sign(np.sin(2*np.pi*158*x))*.6+.3*np.sin(2*np.pi*316*x))*np.minimum(1,np.minimum(x*40,(s-x)*40))
put('Buzz',at([(0,buzz(.45)),(.62,buzz(.45))],1.3),.45)
x=t(1.0); put('Dial',np.sin(2*np.pi*425*x)*np.minimum(1,np.minimum(x*60,(1-x)*60)),.35)
put('Hang',at([(p,np.sin(2*np.pi*425*t(.16))*np.hanning(int(F*.16))**.3) for p in(0,.28,.56)],.8),.35)
put('TaskDone',at([(0,tone(587.3,1.6,3)),(.14,tone(880,1.6,3)),(.30,tone(1174.7,1.8,2.6))],2.0),.55)
# helicopter: blades, turbine, rush of air. The loop closes exactly
s=4.0; x=t(s); nn=np.random.default_rng(1).standard_normal(len(x)); sp=np.fft.rfft(nn); fr=np.fft.rfftfreq(len(x),1/F)
def band(a,b,p=0): q=sp*((fr>a)&(fr<b))/np.maximum(fr,20)**p; y=np.fft.irfft(q,len(x)); return y/y.std()
ph=(x*16)%1; thump=np.exp(-ph*9)*np.minimum(1,ph*30); low=band(28,140,.5)*thump*2.4+np.sin(2*np.pi*32*x)*thump*1.6; slap=band(300,2600,.5)*np.exp(-ph*16)*.9; tur=sum(np.sin(2*np.pi*f*x+i)*a for i,(f,a) in enumerate(((1180,.10),(2360,.05),(1772,.05),(3540,.02)))); put('Heli',low+slap+tur+band(80,900,.6)*.35,.9)
def work(k):
    g=np.random.default_rng(k); L=[]
    for i in range(5): f=g.uniform(1700,3600); q=t(.05); L.append((i*.055,(np.sin(2*np.pi*f*q)+g.standard_normal(len(q))*.8)*np.exp(-q*90)))
    q=t(.22); L.append((.30,np.sin(2*np.pi*g.uniform(620,900)*q)*np.exp(-q*22)+g.standard_normal(len(q))*np.exp(-q*60)*.6)); return at(L,.6)
for k in(1,2,3): put('Work_%d'%k,work(k),.6)
q=t(.5); ns=np.random.default_rng(9).standard_normal(len(q)); b_,a_=G.butter(3,[500/(F/2),3200/(F/2)],'band'); put('RadioClick',G.lfilter(b_,a_,ns)*np.where(q<.04,1.6,np.exp(-(q-.04)*9)),.45)
z=zipfile.ZipFile('army17a.zip','w',zipfile.ZIP_DEFLATED); [z.write(f,f[2:]) for f in sorted(glob.glob('a/*'))]; z.close(); print([f for f in z.namelist()])
