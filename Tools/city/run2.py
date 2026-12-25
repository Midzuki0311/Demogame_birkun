
import subprocess,os
E=r'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe'; U=r'D:\Birkun\Work\Birkun.uproject'; M='/Game/Birkun/Maps/L_TashkentCity?game=/Script/Birkun.BKGame'
def run(name,render=True,w=960,h=540,extra=(),start=M):
    a=[E,U,start,'-game','-ResX=%d'%w,'-ResY=%d'%h,'-ForceRes','-windowed','-nosound','-unattended','-nosplash','-bktest=D:/Birkun/Tools/v11/%s.txt'%name,'-abslog=D:/Birkun/Tools/v11/%s.log'%name]+(['-RenderOffscreen'] if render else ['-nullrhi'])+list(extra)
    return subprocess.Popen(a,creationflags=0x08000000|0x200).pid
def log(name,keys=('BKTest','BKState','BirKun','Fatal','Assertion','Error: ','LogNet: Warn'),n=60):
    L=open(r'D:\Birkun\Tools\v11\%s.log'%name,encoding='utf-8',errors='ignore').read().splitlines()
    return '\n'.join([l[l.find(']['):][:330] for l in L if any(k in l for k in keys) and 'LogBlueprint' not in l][-n:])
