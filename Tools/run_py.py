
import subprocess
def run(script,log):
    return subprocess.Popen([r'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe',r'D:\Birkun\Birkun\Birkun.uproject','-run=pythonscript','-script='+script,'-unattended','-nosplash','-abslog='+log],creationflags=0x08000000|0x200).pid
