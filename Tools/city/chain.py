
import sys,os,time,subprocess,re
sys.path.insert(0,r'D:\Birkun\Tools\v11'); V=r'D:\Birkun\Tools\v11'
def say(*a): open(V+r'\chain.txt','a',encoding='utf-8').write(time.strftime('%H:%M:%S ')+' '.join(map(str,a))+'\n')
open(V+r'\chain.txt','w').close()
import cyc,ue
def alive(pid): return str(pid) in subprocess.run('tasklist /FI "PID eq %d" /FO CSV /NH'%pid,shell=True,capture_output=True).stdout.decode('cp866','ignore')
def wait(pid,t):
    e=time.time()+t
    while time.time()<e:
        if not alive(pid): return True
        time.sleep(3)
    subprocess.run('taskkill /PID %d /T /F'%pid,shell=True); return False
def build():
    n,p=cyc.go('editor'); ok=wait(p,900); s=open(r'D:\Birkun\Tools\build_log.txt',errors='ignore').read(); good='Result: Succeeded' in s; say('build',n,ok,good); return good
def script(n,t=900,**k):
    ok=wait(ue.go(n,**k),t); say(n,ok,ue.txt(n)[-160:].replace('\n',' | ')); return ok
def package(bat='package2.bat'):
    r=subprocess.run(['cmd','/c','D:\\Birkun\\Tools\\'+bat],creationflags=0x08000000).returncode; s=open(r'D:\Birkun\Tools\package_log.txt',errors='ignore').read(); say('package',r,s[-60:].replace('\n',' '),'BUILD SUCCESSFUL' in s)
for step in sys.argv[1:]:
    say('>',step)
    if step=='build':
        if not build(): break
    elif step=='dev': package()
    elif step=='release': package('package_release.bat')
    else: script(step)
say('CHAIN DONE')
