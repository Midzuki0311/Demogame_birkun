
import bpy,sys,os,glob,math
import numpy as np
A=sys.argv[sys.argv.index('--')+1:]; SRC,OUT=A[0],A[1]; os.makedirs(OUT,exist_ok=True)
def nz(p,seed):
    r=np.random.default_rng(seed); T=r.random((24,24,24)); i=np.floor(p).astype(int); f=p-i; f=f*f*(3-2*f); g=lambda a,b,c:T[(i[:,0]+a)%24,(i[:,1]+b)%24,(i[:,2]+c)%24]
    x=lambda b,c:g(0,b,c)*(1-f[:,0])+g(1,b,c)*f[:,0]; y=lambda c:x(0,c)*(1-f[:,1])+x(1,c)*f[:,1]; return (y(0)*(1-f[:,2])+y(1)*f[:,2])*2-1
def crush(v,kind,seed):
    v=v.copy(); lo,hi=v.min(0),v.max(0); W=hi[1]-lo[1]; H=hi[2]-lo[2]; r=np.random.default_rng(seed); s=100. if hi[0]-lo[0]>50 else 1.; m=lambda q:q*s
    n1=nz(v/m(.42)+seed,seed); n2=nz(v/m(.17)+seed*2,seed+1); n3=nz(v/m(.09)+seed*3,seed+2)
    def fold(v,sg,depth,k,side):
        x0=(hi[0]-m(depth)) if sg>0 else (lo[0]+m(depth)); t=np.clip((v[:,0]-x0)*sg/m(depth),0,1); yy=(v[:,1]-(lo[1]+hi[1])/2)/(W/2); hit=np.clip(1+side*yy*.9,.15,1.9); low=np.clip((v[:,2]-lo[2])/H,0,1)
        push=t**1.15*k*hit*(1+.35*n1)*(1.05-.35*low); v[:,0]-=sg*push*m(depth); up=np.sin(np.pi*np.clip(t*1.05,0,1))*np.clip(low*1.7-.45,0,1)
        v[:,2]+=up*m(.30)*hit*(.75+.5*n1)-t*m(.05)*hit*(1-low); v[:,1]+=np.sign(yy)*np.abs(yy)**.7*np.sin(np.pi*t)*m(.07)*hit+t*n1*m(.09); w=t**.6*np.clip(hit,0,1.3)
        v[:,0]+=n2*m(.055)*w; v[:,1]+=n1*m(.045)*w; v[:,2]+=n2*m(.050)*w+n3*m(.016)*w; return v
    if kind=='front': v=fold(v,1,1.35,.46,r.uniform(-.8,.8))
    if kind=='rear': v=fold(v,-1,1.05,.42,r.uniform(-.8,.8)); v=fold(v,1,.8,.16,r.uniform(-1,1))
    if kind=='roll':
        low=np.clip((v[:,2]-lo[2])/H,0,1); t=np.clip((low-.58)/.42,0,1); v[:,2]-=t**1.2*m(.27)*(1+.6*n1); v[:,1]+=t*m(.13)*np.sign(r.uniform(-1,1)); v[:,2]+=n2*m(.04)*t; v[:,1]+=n2*m(.03)*t; v=fold(v,1,1.0,.18,.6)
    low=np.clip((v[:,2]-lo[2])/H,0,1); d=np.clip(n1-.35,0,1)*np.clip(low*4-1.2,0,1); v[:,1]-=np.sign(v[:,1]-(lo[1]+hi[1])/2)*d*m(.075); return v
for f in sorted(glob.glob(os.path.join(SRC,'*.fbx'))):
    n=os.path.basename(f)[:-4]
    for i,k in enumerate(('front','rear','roll')):
        bpy.ops.wm.read_homefile(use_empty=True); bpy.ops.import_scene.fbx(filepath=f,use_custom_normals=True)
        O=[o for o in bpy.context.scene.objects if o.type=='MESH' and not o.name.startswith(('UCX','UBX'))]
        o=O[0]; bpy.context.view_layer.objects.active=o; [q.select_set(True) for q in O]
        if len(O)>1: bpy.ops.object.join()
        bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); me=o.data; c=np.zeros(len(me.vertices)*3); me.vertices.foreach_get('co',c); c=c.reshape(-1,3); L=c.max(0)-c.min(0); flip=c.copy()
        yf=L[1]>L[0]
        if yf: c=c[:,(1,0,2)]
        c=crush(c,k,i*7+int(n)+3)
        if yf: c=c[:,(1,0,2)]
        me.vertices.foreach_set('co',c.ravel()); me.update()
        try: bpy.ops.mesh.customdata_custom_splitnormals_clear()
        except Exception as e: print(e)
        o.name=me.name='SM_WR_%s_%s'%(n,k); [bpy.data.objects.remove(q,do_unlink=True) for q in list(bpy.context.scene.objects) if q!=o]
        o.select_set(True); bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,o.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
        print('OK',o.name,len(me.polygons),flip.min(0),flip.max(0),len(me.materials),flush=True)
