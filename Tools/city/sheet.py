
import zipfile,glob,os,bpy
def pack(out=r'D:\Birkun\Tools\v11\shots.zip',pat='*.png',w=960,q=82):
    z=zipfile.ZipFile(out,'w',zipfile.ZIP_STORED); n=[]
    sc=bpy.context.scene; r=sc.render.image_settings; old=(r.file_format,r.quality)
    try: vt=sc.view_settings.view_transform; sc.view_settings.view_transform='Standard'
    except Exception: vt=None
    for f in sorted(glob.glob(r'D:\Birkun\Tools\v10\shots\\'+pat)):
        i=bpy.data.images.load(f); a,b=i.size; k=min(1.0,w/a); i.scale(int(a*k),int(b*k)); r.file_format='JPEG'; r.quality=q
        j=f[:-4]+'.jpg'; i.file_format='JPEG'; i.save_render(j,scene=sc); bpy.data.images.remove(i); z.write(j,os.path.basename(j)); os.remove(j); n.append(os.path.basename(j))
    z.close()
    if vt: sc.view_settings.view_transform=vt
    return n,os.path.getsize(out)//1024
