
import install,shutil,subprocess,os
def go(target='editor'):
    n=install.go()
    S=r'D:\Birkun\Birkun\Source'; W=r'D:\Birkun\Work\Source'
    for a,_,c in os.walk(S):
        for f in c:
            p=os.path.join(a,f); q=p.replace(S,W); os.makedirs(os.path.dirname(q),exist_ok=True)
            if not os.path.exists(q) or open(q,'rb').read()!=open(p,'rb').read(): shutil.copyfile(p,q)
    open(r'D:\Birkun\Tools\build_log.txt','w').write('start')
    return n,subprocess.Popen(['cmd','/c',r'D:\Birkun\Tools\build_wg.bat' if target=='game' else r'D:\Birkun\Tools\build_w.bat'],creationflags=0x08000000|0x200).pid
