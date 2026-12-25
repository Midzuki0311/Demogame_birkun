# One background job: unpack data, build city kit, park ground, people, weapon props. Log: D:\Birkun\Tools\build_all.log
import subprocess,os,sys,zipfile,shutil,json,time,traceback,glob
T=r'D:\Birkun\Tools'; B='F:\\blender.exe'; LOG=open(os.path.join(T,'build_all.log'),'w',buffering=1)
def log(*a): LOG.write(time.strftime('%H:%M:%S ')+' '.join(map(str,a))+'\n')
def bl(script,*a):
    t=time.time(); r=subprocess.run([B,'-b','--factory-startup','--python',script,'--',*a],capture_output=True,text=True,errors='replace',creationflags=0x08000000); o=(r.stdout+r.stderr); bad=[l for l in o.splitlines() if ('Error' in l or 'Traceback' in l or 'OK' in l or 'PERSON' in l) and 'FBXElem' not in l][-16:]; log(os.path.basename(script),a[:1],'exit',r.returncode,round(time.time()-t),'s',bad)
try:
    MP=r'D:\Birkun\Assets\MPFB'; D=os.path.join(MP,'data')
    if not os.path.exists(os.path.join(D,'done')):
        with zipfile.ZipFile(os.path.join(MP,'mpfb.zip')) as z:
            for n in z.namelist():
                i=n.find('data/')
                if i<0 or n.endswith('/') or not any(('data/'+k) in n for k in('3dobjs','rigs/standard','targets','mesh_metadata')): continue
                p=os.path.normpath(os.path.join(MP,n[i:]))
                if not p.startswith(MP): continue
                os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(z.read(n))
        open(os.path.join(D,'done'),'w').close()
    log('data ready')
    S=os.path.join(MP,'skins'); os.makedirs(S,exist_ok=True)
    with zipfile.ZipFile(os.path.join(MP,'makehuman_system_assets_cc0.zip')) as z:
        N=[n for n in z.namelist() if n.lower().endswith('.png') and ('skins/' in n or 'eyes/' in n)]; log('skins',N)
        for n in N:
            p=os.path.join(S,os.path.basename(n))
            if not os.path.exists(p): open(p,'wb').write(z.read(n))
except Exception: log(traceback.format_exc())
bl(os.path.join(T,'build_ground.py')); bl(os.path.join(T,'run_plants.py')); bl(os.path.join(T,'prep_assets.py'),'city'); bl(os.path.join(T,'make_people.py'),D,r'D:\Birkun\Assets\UE\manny.fbx',r'D:\Birkun\Assets\Export\people')
try:
    J=r'D:\Birkun\Assets\Export\tex\tex.json'; old=json.load(open(J)); shutil.copy(J,J+'.bak'); bl(os.path.join(T,'prep_textures.py')); new=json.load(open(J)); old.update(new); json.dump(old,open(J,'w')); log('textures',len(new),list(new))
    s=open(os.path.join(T,'prep_assets.py')).read()
    if 'service_pistol' not in s:
        s=s.replace("A={ ","A={ 'service_pistol':[('GunPistol',['*'],0)],'bolt_action_rifle_7_62':[('GunBolt',['*'],0)],'ammo_box':[('AmmoBox',['*'],0)],'crowbar_01':[('Crowbar',['*'],0)],'machete':[('Machete',['*'],0)],'wooden_military_crate':[('MilCrateB',['*'],0)],'old_military_crate':[('MilCrate',['*'],0)],'metal_jerrycan_green':[('Jerrycan',['*'],0)],'vintage_radio_transceiver':[('Radio',['*'],0)],'vintage_suitcase':[('Suitcase',['*'],0)],'hatchet':[('Hatchet',['*'],0)],\n ",1); open(os.path.join(T,'prep_assets.py'),'w').write(s)
    bl(os.path.join(T,'prep_assets.py'),'service_pistol','bolt_action_rifle_7_62','ammo_box','crowbar_01','machete','wooden_military_crate','old_military_crate','metal_jerrycan_green','vintage_radio_transceiver','vintage_suitcase','hatchet'); log(open(r'D:\Birkun\Assets\Export\prep.log').read()[-5000:])
except Exception: log(traceback.format_exc())
log('ALL FINISHED')
