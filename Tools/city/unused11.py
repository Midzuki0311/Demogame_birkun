
import unreal as X,re,os,json,collections
R=X.AssetRegistryHelpers.get_asset_registry(); R.search_all_assets(True); R.wait_for_completion()
s=open(r'D:\Birkun\Birkun\Config\DefaultGame.ini',encoding='utf-8').read()+open(r'D:\Birkun\Birkun\Config\DefaultEngine.ini',encoding='utf-8').read(); D=re.findall(r'DirectoriesToAlwaysCook=\(Path="(/Game[^"]*)"',s)
O=X.AssetRegistryDependencyOptions(True,True,True,True,True); al=[str(a.package_name) for a in R.get_assets_by_path('/Game',True)]; al=sorted(set(al))
ok=lambda p: 'CitySampleVehicles' not in p or re.search(r'/SM_(Wheel|All_Trans)|_No_Wheel$',p)
q=[p for p in al if any(p.startswith(d+'/') for d in D) and ok(p)]+re.findall(r'/Game/[\w/]+',s); seen=set(q)
while q:
    p=q.pop()
    for d in (R.get_dependencies(p,O) or []):
        d=str(d)
        if d.startswith('/Game') and d not in seen: seen.add(d); q.append(d)
C=r'D:\Birkun\Birkun\Content'; un=[]; tot=collections.Counter(); 
for r,_,f in os.walk(C):
    for x in f:
        if x.endswith(('.uasset','.umap')):
            p='/Game'+os.path.join(r,x)[len(C):].replace('\\','/').rsplit('.',1)[0]; n=os.path.getsize(os.path.join(r,x))
            for e in('.ubulk','.uexp'): 
                q=os.path.join(r,x).rsplit('.',1)[0]+e; n+=os.path.getsize(q) if os.path.exists(q) else 0
            k='/'.join(p.split('/')[2:4]); tot[('used ' if p in seen else 'UNUSED ')+k]+=n
            if p not in seen: un.append([p,n])
json.dump(un,open(r'D:\Birkun\Tools\v11\unused.json','w')); o=open(r'D:\Birkun\Tools\v11\unused11.txt','w'); o.write('all %d used %d unused %d\n'%(len(al),len(seen),len(un))+'\n'.join('%s %.2f'%(k,v/2**30) for k,v in sorted(tot.items(),key=lambda t:-t[1]) if v>2**25)); o.close(); X.SystemLibrary.quit_editor()
