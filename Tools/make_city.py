# Blender: pickles -> FBX for Unreal. args: inter | city, data folder, out folder
import bpy,sys,os,pickle,math,struct,time
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
A=sys.argv[sys.argv.index('--')+1:]; MODE,D,OUT=A[:3]; os.makedirs(OUT,exist_ok=True)
def mat(n): return bpy.data.materials.get(n) or bpy.data.materials.new(n)
def mesh(name,parts):       # parts: material -> dict(v,f,u,c)
    parts={k:p for k,p in parts.items() if len(p['f'])}
    if not parts: return None
    V=[];F=[];M=[];U=[];C=[];o=0; hu=any('u' in p for p in parts.values()); me=bpy.data.meshes.new(name)
    for i,(k,p) in enumerate(parts.items()):
        me.materials.append(mat(k)); V.append(p['v']); F.append(p['f']+o); M.append(np.full(len(p['f']),i,np.int32)); U.append(p.get('u',p['v'][:,:2])); C.append(p.get('c',np.zeros((len(p['v']),4),np.float32))); o+=len(p['v'])
    V=np.concatenate(V).astype(np.float32);F=np.concatenate(F).astype(np.int32);M=np.concatenate(M);U=np.concatenate(U).astype(np.float32);C=np.concatenate(C).astype(np.float32); n=len(F)
    me.vertices.add(len(V)); me.vertices.foreach_set('co',V.ravel()); me.loops.add(n*3); me.loops.foreach_set('vertex_index',F.ravel()); me.polygons.add(n); me.polygons.foreach_set('loop_start',np.arange(0,n*3,3,dtype=np.int32)); me.polygons.foreach_set('material_index',M)
    u=me.uv_layers.new(name='UVMap'); u.data.foreach_set('uv',U[F.ravel()].ravel())
    if hu: c=me.color_attributes.new('Col','FLOAT_COLOR','CORNER'); c.data.foreach_set('color',C[F.ravel()].ravel())
    me.update(calc_edges=True); ob=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(ob); return ob
def fbx(obs,path):
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]; bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.export_scene.fbx(filepath=path,use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_tspace=False,colors_type='LINEAR')
bpy.ops.wm.read_homefile(use_empty=True)
if MODE=='inter':
    I=pickle.load(open(os.path.join(D,'inter.pkl'),'rb')); K=pickle.load(open(os.path.join(D,'col.pkl'),'rb')); B={}
    for (n,m),(v,f) in I['M'].items(): B.setdefault(n,{})[m]=dict(v=v,f=f)
    P={}
    def box(m,o,u0,u1,a,b,z0,z1):
        x0,y0,th=o; c,s=math.cos(th),math.sin(th); q=P.setdefault(m,dict(v=[],f=[])); i=len(q['v']); q['v']+=[(x0+u*c-v*s,y0+u*s+v*c,z) for z in(z0,z1) for u,v in((u0,a),(u1,a),(u1,b),(u0,b))]
        for f in((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)): q['f']+=[(i+f[0],i+f[1],i+f[2]),(i+f[0],i+f[2],i+f[3])]
    for bi,k,x0,y0,th,m0,m1,d0,d1,h,fh in K['P']:
        o=(x0,y0,th); W={'Mall':'IN_Bronze','Pav':'IN_Dark','Public':'IN_White','Apart':'IN_WallH','NestG':'IN_Bronze'}[k]
        box(W,o,m0,d0,-.02,.24,0,fh); box(W,o,d1,m1,-.02,.24,0,fh); box(W,o,d0,d1,-.02,.24,h,fh)
        for u in(d0,d1): box('IN_Steel',o,u-.05,u+.05,-.10,.30,0,h+.06)
        box('IN_Steel',o,d0-.05,d1+.05,-.10,.30,h,h+.10); box('IN_LED',o,d0,d1,-.09,-.05,h+.10,h+.14); box('IN_Dark',o,d0-.7,d1+.7,-1.3,-.02,h+.35,h+.47); box('IN_Stone',o,d0-.4,d1+.4,-1.1,.24,-.05,.045)
        if k!='Mall':
            for u,s in((d0,-1),(d1,1)): c=.85; box('IN_Glass',(x0+u*math.cos(th),y0+u*math.sin(th),th+(math.pi/2-.25)*1),0,c,-.02,.02,.05,h-.05)
    B['Portals']={m:dict(v=np.array(q['v'],np.float32),f=np.array(q['f'],np.int32)) for m,q in P.items()}
    fbx([o for o in (mesh('SM_IN_'+n,p) for n,p in B.items()) if o],os.path.join(OUT,'inter.fbx'))
    fbx([o for o in (mesh('SM_COL_'+n.replace('-','m').strip('_'),{'COL':dict(v=np.array(v,np.float32),f=np.array(f,np.int32))}) for n,(v,f) in K['C'].items()) if o],os.path.join(OUT,'col.fbx'))
    import fur; O=fur.make(); fbx([o for o in O if '_LM_' not in o.name],os.path.join(OUT,'fur.fbx')); fbx([o for o in O if '_LM_' in o.name],os.path.join(OUT,'landmarks.fbx')); T=[]
    for i,k in enumerate(x for x in I['I'] if x.startswith('TX_')):
        c=bpy.data.curves.new(k,'FONT'); c.body=k[3:].replace('ʻ',"'"); c.align_x='CENTER'; c.align_y='BOTTOM'; c.size=.62; c.extrude=.03; o=bpy.data.objects.new(k,c); bpy.context.scene.collection.objects.link(o); dg=bpy.context.evaluated_depsgraph_get(); me=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); me.transform(__import__('mathutils').Matrix.Rotation(math.pi/2,4,'X')); me.materials.clear(); me.materials.append(mat('IN_Sign')); q=bpy.data.objects.new('SM_TX_%d'%i,me); bpy.context.scene.collection.objects.link(q); T.append((k,q)); bpy.data.objects.remove(o)
    fbx([q for _,q in T],os.path.join(OUT,'signs.fbx')); R={k:i for i,(k,_) in enumerate(T)}; I2={('TX_%d'%R[k] if k in R else k):v for k,v in I['I'].items()}
    with open(os.path.join(D,'inter.bin'),'wb') as f:
        f.write(struct.pack('<I',len(I2)))
        for k,r in I2.items(): n=k.encode(); f.write(struct.pack('<I',len(n))+n+struct.pack('<I',len(r))+np.array(r,np.float32).tobytes())
    import json; json.dump(I['L'],open(os.path.join(D,'inter_lights.json'),'w')); print('INTER OK',len(B),len(T))
else:
    t=time.time(); C=pickle.load(open(os.path.join(D,'city.pkl'),'rb')); G={}; H={}
    for k,p in C['S'].items(): n,x,y=k.split('_'); (H if n in('Wall','Roof') else G).setdefault((int(x),int(y)),{})['F_'+n]=p
    for tag,S in(('CG',G),('CB',H)):
        L=sorted(S)
        for i in range(0,len(L),24):
            obs=[o for o in (mesh('SM_%s_%d_%d'%(tag,*q),S[q]) for q in L[i:i+24]) if o]; fbx(obs,os.path.join(OUT,'city_%s_%02d.fbx'%(tag,i//24)))
            for o in obs: me=o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
            print('CITY',tag,i,round(time.time()-t),flush=True)
    a=np.array(C['trees'],np.float32) if C['trees'] else np.zeros((0,4),np.float32); a.tofile(os.path.join(D,'city_trees.bin')); print('CITY OK',len(a))
