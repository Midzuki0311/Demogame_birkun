
import zipfile,os,shutil
S=r'D:\Birkun\Birkun\Source\Birkun'
def go():
    z=zipfile.ZipFile(r'D:\Birkun\Tools\v11\src.zip'); n=0
    for i in z.namelist():
        d=z.read(i)
        if i.endswith('/'): continue
        if i.startswith('Text/'): p=r'D:\Birkun\Birkun\Content\Text\\'+i[5:]
        elif i=='Birkun.Build.cs': p=S+'\\'+i
        else:
            p=S+'\\Campaign\\'+i; d=b'\xef\xbb\xbf'+d.lstrip(b'\xef\xbb\xbf')
        os.makedirs(os.path.dirname(p),exist_ok=True)
        if not os.path.exists(p) or open(p,'rb').read()!=d: open(p,'wb').write(d); n+=1
    return n
