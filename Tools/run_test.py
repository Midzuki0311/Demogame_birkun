
import subprocess,sys,os,glob
def run(name,w=1280,h=720,extra=()):
    for f in glob.glob(r'D:\Birkun\Tools\v10\shots\*.png'): os.remove(f)
    a=[r'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe',r'D:\Birkun\Birkun\Birkun.uproject','/Game/Birkun/Maps/L_TashkentCity','-game','-RenderOffscreen','-ResX=%d'%w,'-ResY=%d'%h,'-ForceRes','-windowed','-nosound','-unattended','-nosplash','-bktest=D:/Birkun/Tools/v10/%s.txt'%name,'-abslog=D:/Birkun/Tools/v10/%s.log'%name]+list(extra)
    return subprocess.Popen(a,creationflags=0x08000000|0x200).pid
