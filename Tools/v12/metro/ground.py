# the ground again, with openings for the stairs of the metro. Only the tiles that change
import json,pickle,sys,numpy as np,shapely
sys.path.insert(0,'/tmp/claude-0/s/377803463869/scratchpad/gr'); from shapely.geometry import *; from shapely.ops import unary_union
src=open('/tmp/claude-0/s/377803463869/scratchpad/gr/mesh.py').read(); C=json.load(open('metro.json'))['CUT']; cut=unary_union([Polygon(c) for c in C])
src=src.replace("Z=pickle.load(open('zones.pkl','rb'))","Z=pickle.load(open('/tmp/claude-0/s/377803463869/scratchpad/gr/zones.pkl','rb')); Z={k:(v.difference(CUTG) if k in('road','pave','lawn','kerb','edge','line') else v) for k,v in Z.items()}").replace("for i,c in enumerate(cells):","for i,c in enumerate(cells):\n    if not c.intersects(CUTG): continue",1).replace("/mnt/user-data/outputs/v11/ground11.npz","/mnt/user-data/outputs/v12/metro/ground12.npz")
exec(src,dict(CUTG=cut,__name__='x'))
