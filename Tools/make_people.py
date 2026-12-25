import bpy,sys,os,time,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); import people as pp,cast,fit
def seed(n): return len(n)*7+ord(n[-1])
if __name__=='__main__':
    a=sys.argv[sys.argv.index('--')+1:]; data,mannyfbx,out=a[:3]; names=a[3:] or list(cast.CAST); pp.load(data); os.makedirs(out,exist_ok=True)
    for n in names:
        t=time.time(); bpy.ops.wm.read_homefile(use_empty=True); arm,Q,ref=fit.manny(mannyfbx); bpy.data.objects.remove(ref)
        P,V,J,M=pp.build(n,cast.CAST[n],seed=seed(n)); fit.warp(P,J,Q,cast.CAST[n].get('girth',1.)); o=fit.attach('SK_'+n,P,arm); fit.export([o],arm,os.path.join(out,'SK_%s.fbx'%n)); k=[len(o.data.vertices)]
        if n=='Hero': bpy.data.objects.remove(o); o=fit.attach('SK_HeroArms',fit.arms_only(P),arm); fit.export([o],arm,os.path.join(out,'SK_HeroArms.fbx'))
        if n=='Hero' or n[:3]=='Fri': [bpy.data.objects.remove(q) for q in list(bpy.data.objects) if q.type=='MESH']; o=fit.attach('SK_%s_Body'%n,fit.body_only(P),arm); fit.export([o],arm,os.path.join(out,'SK_%s_Body.fbx'%n))
        print('PERSON',n,k,round(time.time()-t,1),flush=True)
