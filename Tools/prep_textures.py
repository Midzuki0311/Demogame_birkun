import bpy,os,re,json,collections,traceback
import numpy as np
R=r'D:\Birkun\Assets\PolyHaven\models'; OUT=r'D:\Birkun\Assets\Export\tex'; os.makedirs(OUT,exist_ok=True); LOG=open(os.path.join(OUT,'tex.log'),'w',buffering=1)
def px(p):
    im=bpy.data.images.load(p); im.colorspace_settings.name='Non-Color'
    w,h=im.size; a=np.empty(w*h*4,np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); return a.reshape(h,w,4)
def fit(a,h,w):
    if a.shape[:2]==(h,w): return a
    yi=(np.arange(h)*a.shape[0]/h).astype(int); xi=(np.arange(w)*a.shape[1]/w).astype(int); return a[yi][:,xi]
def save(a,p):
    h,w=a.shape[:2]; im=bpy.data.images.new('t',w,h,alpha=True); im.colorspace_settings.name='Non-Color'; im.alpha_mode='CHANNEL_PACKED'
    im.pixels.foreach_set(np.clip(a,0,1).astype(np.float32).ravel()); im.filepath_raw=p; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
info={}
for k in sorted(os.listdir(R)):
    d=os.path.join(R,k,'textures'); G=collections.defaultdict(dict)
    if not os.path.isdir(d): continue
    for f in os.listdir(d):
        m=re.match(r'(.+?)_(dry_diff|diff|nor_gl|nor_dx|rough|metal|metallic|arm|ao|alpha|opacity|translucent|disp|emission|emissive|spec|mask)_\dk\.(\w+)$',f,re.I)
        if m: G[m.group(1)][m.group(2).lower()]=os.path.join(d,f)
        else: LOG.write('?? %s %s\n'%(k,f))
    for g,M in G.items():
        try:
            if 'diff' not in M: LOG.write('no diff %s %s\n'%(g,sorted(M))); continue
            if os.path.exists(os.path.join(OUT,'T_'+g+'_ORM.png')): continue
            D=px(M['diff']).copy(); h,w=D.shape[:2]; al=M.get('alpha') or M.get('opacity')
            D[:,:,3]=fit(px(al),h,w)[:,:,0] if al else D[:,:,3]
            save(D,os.path.join(OUT,'T_'+g+'_D.png'))
            n=M.get('nor_gl') or M.get('nor_dx')
            if n:
                N=fit(px(n),h,w).copy(); 
                if 'nor_gl' in M: N[:,:,1]=1-N[:,:,1]
                N[:,:,3]=1; save(N,os.path.join(OUT,'T_'+g+'_N.png'))
            O=np.ones((h,w,4),np.float32)
            if 'arm' in M: O[:,:,:3]=fit(px(M['arm']),h,w)[:,:,:3]
            else:
                O[:,:,0]=fit(px(M['ao']),h,w)[:,:,0] if 'ao' in M else 1; O[:,:,1]=fit(px(M['rough']),h,w)[:,:,0] if 'rough' in M else .7
                me=M.get('metal') or M.get('metallic'); O[:,:,2]=fit(px(me),h,w)[:,:,0] if me else 0
            save(O,os.path.join(OUT,'T_'+g+'_ORM.png')); info[g]={'model':k,'alpha':bool(D[:,:,3].min()<.4)}; LOG.write('ok %s %s %s\n'%(g,(w,h),info[g]))
        except Exception: LOG.write(g+traceback.format_exc())
json.dump(info,open(os.path.join(OUT,'tex.json'),'w')); LOG.write('ALL DONE\n')
