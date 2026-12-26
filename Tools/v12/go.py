
import subprocess
def go(*a): return subprocess.Popen([r'F:\5.3\python\bin\python.exe',r'D:\Birkun\Tools\v12\chain.py',*a],creationflags=0x08000000|0x200,stdout=open(r'D:\Birkun\Tools\v12\chain.err','w'),stderr=subprocess.STDOUT).pid
