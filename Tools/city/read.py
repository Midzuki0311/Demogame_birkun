import json,struct,numpy as np,collections
U='/mnt/user-data/uploads/Birkun/'
def read(path):
    b=open(path,'rb').read(); o=4; out={}
    for _ in range(struct.unpack_from('<I',b,0)[0]):
        n=struct.unpack_from('<I',b,o)[0]; o+=4; k=b[o:o+n].decode(); o+=n; c=struct.unpack_from('<I',b,o)[0]; o+=4
        out[k]=np.frombuffer(b,np.float32,c*9,o).reshape(-1,9); o+=c*36
    return out
P=read(U+'MapData/kit/props.bin')
for k,v in P.items(): print(k,len(v),v[0].round(2),'z',v[:,2].min(),v[:,2].max())
T=json.load(open(U+'MapData/kit/trunks.json')); print(len(T),T[:2] if isinstance(T,list) else list(T.items())[:1])
s=open(U+'Tools/ue_v10.py').read(); i=s.find("def ground"); print(s[i-200:i+900]); print(s[10000:])
