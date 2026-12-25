
import subprocess,os,time
E=r'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
def go(name,rhi='-nullrhi'):
    log=r'D:\Birkun\Tools\v11\%s.log'%name
    if os.path.exists(log): os.remove(log)
    return subprocess.Popen([E,r'D:\Birkun\Work\Birkun.uproject',r'-ExecutePythonScript=D:\Birkun\Tools\v11\%s.py'%name,'-unattended','-nosplash','-nosound',rhi,'-abslog='+log],creationflags=0x08000000|0x200).pid
def tail(name,n=25,k=('Error','Python','OK')):
    s=open(r'D:\Birkun\Tools\v11\%s.log'%name,encoding='utf-8',errors='ignore').read().splitlines(); return '\n'.join([l[:400] for l in s if any(x in l for x in k)][-n:])
def txt(name): 
    p=r'D:\Birkun\Tools\v11\%s.txt'%name; return open(p,encoding='utf-8').read() if os.path.exists(p) else 'no txt'
