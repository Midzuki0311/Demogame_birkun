import urllib.request,json,os,zipfile
r=json.load(urllib.request.urlopen(urllib.request.Request('https://api.github.com/repos/cli/cli/releases/latest',headers={'User-Agent':'x'}),timeout=60)); a=[q for q in r['assets'] if q['name'].endswith('windows_amd64.zip')][0]
z=r'D:\Birkun\Tools\gh.zip'
if not(os.path.exists(z) and os.path.getsize(z)==a['size']): urllib.request.urlretrieve(a['browser_download_url'],z)
print(os.path.getsize(z),a['size']); zipfile.ZipFile(z).extractall(r'D:\Birkun\Tools\gh'); print('OK')
