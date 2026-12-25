# finer trees for "Bir kun": leaves a few centimetres long, thinner twigs, real branching. metres, Z up
import sys,math,bpy
sys.path.insert(0,r'D:\Birkun\Tools'); import numpy as np, plants
from plants import Mesh,rnv
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
def grow(name,H,stem,cr,nl,r0,seed,stakes,nb=22,leaf=(.042,.068),droop=.25,up=.55):
    R=np.random.default_rng(900+seed); plants.R=R; s=Mesh(); k=14; lean=R.normal(0,.05,2)*H/4
    T=np.array([[lean[0]*t**1.5+.012*H*math.sin(t*6+seed),lean[1]*t**1.5+.012*H*math.cos(t*4.6),H*.9*t] for t in np.linspace(0,1,k)]); rr=np.linspace(r0,r0*.16,k); rr[0]*=1.55; rr[1]*=1.08; s.tube(T,rr,k=12)
    if stakes:
        for a in(1,-1): s.tube([[.16*a,.10*a,0],[.16*a,.10*a,1.5]],[.02,.02],'MV_Stake',6)
    ends=[]
    def at(z): return np.array([np.interp(z,T[:,2],T[:,0]),np.interp(z,T[:,2],T[:,1]),z])
    for i in range(nb):
        q=(i/(nb-1))**.85; z=stem+(H*.88-stem)*q; b=at(z); a=i*2.39996+R.normal(0,.3); f=(1-q)**.55*.86+.14 if q>.25 else .72+q*1.12; L=cr*f*R.uniform(.82,1.12); d=np.array([math.cos(a),math.sin(a),R.uniform(up*.6,up*1.4)]); ts=np.linspace(0,1,7); rb=np.interp(z,T[:,2],rr)*.5
        W=np.cumsum(R.normal(0,.035*L,(7,3)),0)*np.array([1,1,.6]); pt=np.array([b+d*L*t+np.array([0,0,.10*L*t*t]) for t in ts])+W*ts[:,None]; s.tube(pt,np.linspace(rb,.004*H/4,7),k=6)
        for j in range(9):
            t=R.uniform(.22,1); c=np.array([np.interp(t,ts,pt[:,m]) for m in range(3)]); e=d*.45+rnv(1)[0]*.8; e[2]+=.12; e/=np.linalg.norm(e); M=L*R.uniform(.20,.42)*(1.1-.4*t); w=np.array([c+e*M*u+np.array([0,0,-.06*M*u*u]) for u in(0,.35,.7,1)]); s.tube(w,np.array([.0052,.004,.0028,.0014])*H/4,k=4); ends.append((c,e,M))
            for h in range(2): u=R.uniform(.3,.95); c2=c+e*M*u; e2=e*.5+rnv(1)[0]*.8; e2/=np.linalg.norm(e2); M2=M*R.uniform(.3,.55); s.tube([c2,c2+e2*M2*.5,c2+e2*M2],np.array([.003,.002,.001])*H/4,k=3); ends.append((c2,e2,M2))
    for u in np.linspace(.0,.5,14): c=T[-1]-[0,0,u*.9]; e=np.array([R.normal(0,.5),R.normal(0,.5),.9]); ends.append((c,e/np.linalg.norm(e),.10*H))
    w=np.array([e[2] for e in ends]); cnt=R.multinomial(nl,w/w.sum())
    P=[];D=[];Q=[]
    for (c,e,M),n in zip(ends,cnt):
        t=R.random(n)[:,None]**.8; P.append(c+e*M*t+R.normal(0,.016*H/4+.02,(n,3))); q=rnv(n)*.85+e*.7; q[:,2]-=droop; D.append(q); Q.append(np.full(n,R.random()))
    P=np.concatenate(P); D=np.concatenate(D); n=len(P); L=R.uniform(*leaf,n); s.leaves(P,D,rnv(n)*.8+[0,0,1.2],L,L*R.uniform(.55,.72,n),fold=.18,bend=.22,rnd=np.clip(np.concatenate(Q)*.75+R.random(n)*.25,0,.999)); return s.obj('SM_PK_'+name)
O=[grow('Tree_0',4.2,1.6,1.25,24000,.058,1,True),grow('Tree_1',3.7,1.4,1.4,24000,.055,2,True),grow('Tree_2',4.7,1.8,1.15,24000,.060,3,True),grow('Chinar_0',8.2,2.6,2.9,60000,.17,4,False,nb=30,leaf=(.09,.15)),grow('Chinar_1',9.4,2.9,2.6,60000,.18,5,False,nb=32,leaf=(.09,.15),up=.8),grow('Poplar_0',10.5,1.8,1.05,46000,.13,6,False,nb=44,leaf=(.06,.10),up=1.9)]
for o in O: print(o.name,len(o.data.polygons),[m.name for m in o.data.materials])
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in O]; bpy.context.view_layer.objects.active=O[0]
bpy.ops.export_scene.fbx(filepath=r'D:\Birkun\Assets\Export\trees11.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP')
# preview
for i,o in enumerate(O): o.location=(i*4.6,0,0)
def mt(n,c):
    m=bpy.data.materials.get(n); 
    if m: m.use_nodes=True; b=m.node_tree.nodes.get('Principled BSDF'); b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=.6
mt('MV_Leaf',(.09,.17,.02)); mt('MV_Bark',(.10,.075,.055)); mt('MV_Stake',(.3,.2,.1))
S=bpy.context.scene; S.render.engine='BLENDER_EEVEE' if 'BLENDER_EEVEE' in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items else 'BLENDER_EEVEE_NEXT'
w=bpy.data.worlds.new('w'); S.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.6,.7,.85,1)
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=4; l.rotation_euler=(.9,.2,.6); S.collection.objects.link(l)
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); S.collection.objects.link(c); c.location=(11.5,-24,4.5); c.rotation_euler=(math.radians(90),0,0); c.data.lens=30; S.camera=c; S.render.resolution_x=1500; S.render.resolution_y=700; S.render.image_settings.file_format='JPEG'; S.render.filepath=r'D:\Birkun\Tools\v11\trees.jpg'; bpy.ops.render.render(write_still=True)
c.location=(1.2,-2.4,3.0); c.rotation_euler=(math.radians(95),0,math.radians(25)); S.render.resolution_x=900; S.render.filepath=r'D:\Birkun\Tools\v11\trees2.jpg'; bpy.ops.render.render(write_still=True); print('TREES OK')
