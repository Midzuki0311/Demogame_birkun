# Moves a person onto the Unreal mannequin skeleton (same joints, own thickness) and writes an FBX
import bpy,numpy as np,math,os
import people as pp
ORDER=['pelvis','spine_01','spine_02','spine_03','neck_01','head']; TO={'spine_01':'spine_01','spine_02':'spine_03','spine_03':'spine_04'}
CH={'pelvis':'spine_01','spine_01':'spine_02','spine_02':'spine_03','spine_03':'neck_01','neck_01':'head'}
for s in('_l','_r'):
    CH.update({'clavicle'+s:'upperarm'+s,'upperarm'+s:'lowerarm'+s,'lowerarm'+s:'hand'+s,'thigh'+s:'calf'+s,'calf'+s:'foot'+s,'foot'+s:'ball'+s})
    for f in('thumb','index','middle','ring','pinky'): CH[f+'_01'+s]=f+'_02'+s; CH[f+'_02'+s]=f+'_03'+s
PAR={}
for s in('_l','_r'):
    PAR.update({'clavicle'+s:'spine_03','upperarm'+s:'clavicle'+s,'lowerarm'+s:'upperarm'+s,'hand'+s:'lowerarm'+s,'thigh'+s:'pelvis','calf'+s:'thigh'+s,'foot'+s:'calf'+s,'ball'+s:'foot'+s})
    for f in('thumb','index','middle','ring','pinky'): PAR[f+'_01'+s]='hand'+s; PAR[f+'_02'+s]=f+'_01'+s; PAR[f+'_03'+s]=f+'_02'+s
def rmin(a,b):
    a=a/np.linalg.norm(a); b=b/np.linalg.norm(b); v=np.cross(a,b); c=a@b; K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]); return np.eye(3)+K+K@K/(1+c)
def frame(d,a): d=d/np.linalg.norm(d); a=a-d*(a@d); a/=np.linalg.norm(a); return np.stack([d,a,np.cross(d,a)],1)
def manny(path):
    bpy.ops.import_scene.fbx(filepath=path); arm=[o for o in bpy.context.selected_objects if o.type=='ARMATURE'][0]; mw=arm.matrix_world; J={b.name:np.array(mw@b.head_local) for b in arm.data.bones}
    ref=[o for o in bpy.context.selected_objects if o.type=='MESH'][0]; return arm,J,ref
def warp(P,J,Q,girth=1.):
    M={b:Q[TO.get(b,b)] for b in J if TO.get(b,b) in Q}; hs=(Q['head'][2]-Q['ball_l'][2])/(J['head'][2]-J['ball_l'][2]); s0=hs*girth; T={}
    def bone(b):
        if b in T: return T[b]
        R0=bone(PAR[b])[0] if b in PAR and PAR[b] in M else np.eye(3); c=CH.get(b); ax=None; k=1
        if b in('pelvis','spine_01','spine_02','spine_03','neck_01','head'): R=np.eye(3); ax=np.array([0,0,1.]); k=1 if b=='head' else (M[c][2]-M[b][2])/(J[c][2]-J[b][2])/s0
        elif b.startswith('hand'):
            s=b[-2:]; g=lambda D:frame(D['middle_01'+s]-D['hand'+s],D['index_01'+s]-D['pinky_01'+s]); R=g(M)@g(J).T; ax=J['middle_01'+s]-J[b]; k=np.linalg.norm(M['middle_01'+s]-M[b])/np.linalg.norm(ax)/s0
        elif b.startswith('ball') : R=np.eye(3)
        elif b.startswith('foot'): R=np.eye(3); a_=J[c]-J[b]; b_=M[c]-M[b]; y=math.atan2(b_[1],b_[0])-math.atan2(a_[1],a_[0]); R=np.array([[math.cos(y),-math.sin(y),0],[math.sin(y),math.cos(y),0],[0,0,1]]); ax=np.array([a_[0],a_[1],0]); k=np.linalg.norm(b_[:2])/np.linalg.norm(a_[:2])/s0
        elif c and c in M: d=J[c]-J[b]; R=rmin(R0@d,M[c]-M[b])@R0; ax=d; k=np.linalg.norm(M[c]-M[b])/np.linalg.norm(d)/s0
        else: R=R0
        S=np.eye(3)*(hs if b in('head','neck_01') or b.startswith(('hand','foot','ball','thumb','index','middle','ring','pinky')) else s0)
        if ax is not None: a=ax/np.linalg.norm(ax); k=k*s0/S[0,0]; S=S@(np.eye(3)+(k-1)*np.outer(a,a))
        T[b]=(R,R@S); return T[b]
    for b in M: bone(b)
    jz=np.array([Q[b][2] for b in('pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','neck_01')]); names=['pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','neck_01']
    for p in P:
        n=len(p.V); A=np.zeros((n,3)); W=np.zeros(n)
        for b,w in p.W.items():
            if b not in T or w.max()<=0: continue
            A+=w[:,None]*((p.V-J[b])@T[b][1].T+M[b]); W+=w
        bad=W<1e-4; W[bad]=1; A[bad]=(p.V[bad]-J['head'])@T['head'][1].T+M['head']; p.V=A/W[:,None]
        # weights on the mannequin's own bones
        N={}
        def ad(b,w): N[b]=N.get(b,0)+w
        z=p.V[:,2]
        for b,w in p.W.items():
            w=w/W
            if b in('spine_01','spine_02','spine_03'):
                t=np.interp(z,jz+np.array([0,.01,.03,.04,.07,.04,.0]),np.arange(7.)); t=np.clip(t,1,5)
                for k in range(1,6): ad(names[k],w*np.clip(1-np.abs(t-k),0,1))
            elif b=='neck_01': t=np.clip((z-Q['neck_01'][2]-.01)/.05,0,1); ad('neck_01',w*(1-t)); ad('neck_02',w*t)
            elif b[:-2] in('upperarm','lowerarm','thigh','calf'):
                s=b[-2:]; e=CH[b]; d=Q[e]-Q[b]; t=np.clip((p.V-Q[b])@d/(d@d),0,1)
                if b.startswith(('lowerarm','calf')): f1,f2=b[:-2]+'_twist_02'+s,b[:-2]+'_twist_01'+s
                else: f1,f2=b[:-2]+'_twist_01'+s,b[:-2]+'_twist_02'+s
                x=np.interp(t,[0,.2,.45,.75,1],[0,0,1,2,2]) if not b.startswith('calf') else np.zeros(n)
                ad(b,w*np.clip(1-x,0,1)); ad(f1,w*np.clip(1-np.abs(x-1),0,1)); ad(f2,w*np.clip(x-1,0,1))
            elif b in Q: ad(b,w)
        if bad.any(): ad('head',bad.astype(float))
        p.W=N
    lo=min(p.V[:,2].min() for p in P); return hs
def attach(name,P,arm):
    o=pp.to_object(name,P); mi=arm.matrix_world.inverted(); o.data.transform(mi); o.parent=arm; m=o.modifiers.new('Armature','ARMATURE'); m.object=arm; return o
def arms_only(P):
    out=[]
    for p in P:
        if p.mat not in('MP_Skin','MP_Top','MP_Shirt') or p.name in('Hood','Collar','Lapel','Flap','Pocket','Crew'): continue
        w=sum((v for k,v in p.W.items() if k.startswith(('upperarm','lowerarm','hand','index','middle','ring','pinky','thumb'))),np.zeros(len(p.V))); keep=[i for i,f in enumerate(p.F) if np.mean(w[f])>.35]
        used=sorted({i for k in keep for i in p.F[k]}); m={u:j for j,u in enumerate(used)}
        if used: q=pp.Part(p.name,p.V[used],[[m[i] for i in p.F[k]] for k in keep],[p.UV[k] for k in keep],p.mat,{b:v[used] for b,v in p.W.items() if v[used].max()>0},p.C[used]); out.append(q)
    return out
def export(obs,arm,path):
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); [o.select_set(True) for o in obs]; bpy.context.view_layer.objects.active=arm
    bpy.ops.export_scene.fbx(filepath=path,use_selection=True,object_types={'ARMATURE','MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_armature_deform_only=False,primary_bone_axis='Y',secondary_bone_axis='X',apply_scale_options='FBX_SCALE_NONE',colors_type='LINEAR')

def room(P):      # the MetaHuman head comes with neck and shoulders: give the clothes 1.6 cm more there
    top=max(p.V[:,2].max() for p in P if p.mat=='MP_Skin'); k=top/180.; yc=np.mean([p.V[(p.V[:,2]>125*k)&(p.V[:,2]<140*k)][:,1].mean() for p in P if p.mat=='MP_Top' and ((p.V[:,2]>125*k)&(p.V[:,2]<140*k)).any()])
    for p in P:
        if p.mat=='MP_Skin': continue
        V=p.V; t=np.clip((V[:,2]-118*k)/(16*k),0,1); t=t*t*(3-2*t); d=np.stack([V[:,0]*.6,V[:,1]-yc,np.full(len(V),7*k)],1); d/=np.linalg.norm(d,axis=1)[:,None]+1e-9; p.V=V+d*(1.6*k*t)[:,None]
def body_only(P):      # the same person without head: a MetaHuman head goes there
    room(P); out=[]
    for p in P:
        if p.mat in('MP_Hair','MP_Eye','MP_Teeth','MP_Tongue'): continue
        if p.mat!='MP_Skin': out.append(p); continue
        w=sum((v for k,v in p.W.items() if k.startswith(('hand','lowerarm','index','middle','ring','pinky','thumb'))),np.zeros(len(p.V))); keep=[i for i,f in enumerate(p.F) if np.mean(w[f])>.35]
        used=sorted({i for k in keep for i in p.F[k]}); m={u:j for j,u in enumerate(used)}
        if used: out.append(pp.Part(p.name,p.V[used],[[m[i] for i in p.F[k]] for k in keep],[p.UV[k] for k in keep],p.mat,{b:v[used] for b,v in p.W.items() if v[used].max()>0},p.C[used]))
    return out
