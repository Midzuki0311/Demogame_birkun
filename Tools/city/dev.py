
import subprocess,os,glob
X=r'D:\Birkun\Game\Dev\Windows\Birkun\Binaries\Win64\Birkun.exe'
def run(name,render=True,w=1280,h=720,extra=()):
    lg='D:/Birkun/Tools/v11/%s.log'%name
    if os.path.exists(lg): os.remove(lg)
    a=[X,'-ResX=%d'%w,'-ResY=%d'%h,'-ForceRes','-windowed','-nosound','-unattended','-nosplash','-bktest=D:/Birkun/Tools/v11/%s.txt'%name,'-abslog='+lg]+(['-RenderOffscreen'] if render else ['-nullrhi'])+list(extra)
    return subprocess.Popen(a,creationflags=0x08000000|0x200).pid
def clean():
    for f in glob.glob(r'D:\Birkun\Tools\v10\shots\*.png'): os.remove(f)
