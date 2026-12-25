
import urllib.request,os,time,zipfile
B=r'D:\Birkun\Assets\MPFB'; L=open(os.path.join(B,'dl.log'),'w',buffering=1)
for n in 'makehuman_system_assets skins02 skins01 hair01 bodyparts05 shirts01 pants01 shoes01 suits01 eyebrows01'.split():
    p=os.path.join(B,n+'_cc0.zip')
    for h in ('files','files2'):
        try:
            if not os.path.exists(p):
                r=urllib.request.urlopen(urllib.request.Request('https://%s.makehumancommunity.org/asset_packs/%s/%s_cc0.zip'%(h,n,n),headers={'User-Agent':'BirKunGameTools/1.0'}),timeout=120)
                with open(p+'.part','wb') as f:
                    while True:
                        c=r.read(1<<20)
                        if not c: break
                        f.write(c)
                os.replace(p+'.part',p)
            z=zipfile.ZipFile(p); L.write('%s %d MB files %d bad %s\n'%(n,os.path.getsize(p)/1e6,len(z.namelist()),z.testzip())); break
        except Exception as e: L.write('%s %s %r\n'%(n,h,e))
L.write('DONE\n')
