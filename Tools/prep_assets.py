# Background job: kit + city shell + Poly Haven props -> FBX/PNG for Unreal
import bpy,sys,os,json,fnmatch,math,traceback,collections
import numpy as np
from mathutils import Vector,Matrix
sys.path.insert(0,r'D:\Birkun\Tools'); import kit
OUT=r'D:\Birkun\Assets\Export'; os.makedirs(OUT,exist_ok=True); LOG=open(os.path.join(OUT,'prep.log'),'w',buffering=1)
def log(*a): LOG.write(' '.join(map(str,a))+'\n')
def clean():
    bpy.ops.wm.read_homefile(use_empty=True)
def fbx(objs,path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active=objs[0]
    bpy.ops.export_scene.fbx(filepath=path,use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',apply_scale_options='FBX_SCALE_ALL',add_leaf_bones=False,bake_anim=False,path_mode='STRIP',use_tspace=False)
def do_kit():
    clean(); obs=[kit.build(n,f) for n,f in kit.KIT.items()]; fbx(obs,os.path.join(OUT,'kit.fbx')); log('kit',len(obs))
def do_shell():
    clean(); S=json.load(open(r'D:\Birkun\MapData\kit\shell.json')); cells=collections.defaultdict(lambda:([],[],[],[]))
    for b in S:
        c=b['w'][0][0] if b['w'] else b['r'][0][0]; v,f,m,uv=cells[int(c[0]//300),int(c[1]//300)]
        for q in b['w']: i=len(v); v+=q; f.append((i,i+1,i+2,i+3)); m.append(0)
        for q in b['r']: i=len(v); v+=q; f.append(tuple(range(i,i+len(q)))); m.append(1)
    obs=[]
    for (a,b),(v,f,m,_) in cells.items():
        me=bpy.data.meshes.new('SM_Shell_%d_%d'%(a+10,b+10)); me.from_pydata(v,[],f)
        for n in('MS_Shell','MS_Roof'): me.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
        u=me.uv_layers.new(name='UVMap')
        for p,k in zip(me.polygons,m):
            p.material_index=k
            for li in p.loop_indices: co=me.vertices[me.loops[li].vertex_index].co; u.data[li].uv=(co.x/4,co.y/4) if k else ((co.x+co.y)/4,co.z/4)
        o=bpy.data.objects.new(me.name,me); bpy.context.scene.collection.objects.link(o); obs.append(o)
    fbx(obs,os.path.join(OUT,'shell.fbx')); log('shell',len(obs))
def px(img,size=2048):
    im=img.copy(); 
    if im.size[0]>size: im.scale(size,size)
    a=np.empty(im.size[0]*im.size[1]*4,dtype=np.float32); im.pixels.foreach_get(a); r=a.reshape(im.size[1],im.size[0],4); bpy.data.images.remove(im); return r
def save(a,path):
    h,w=a.shape[:2]; im=bpy.data.images.new('t',w,h,alpha=True,float_buffer=False); im.colorspace_settings.name='Non-Color'; im.alpha_mode='CHANNEL_PACKED'
    im.pixels.foreach_set(np.clip(a,0,1).astype(np.float32).ravel()); im.filepath_raw=path; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
def textures(mat,D):
    im={}
    if not mat.use_nodes: return {}
    for n in mat.node_tree.nodes:
        if n.type=='TEX_IMAGE' and n.image:
            s=os.path.basename(n.image.filepath).lower()
            for k,ws in (('N',('nor_gl','nor_dx','_nor')),('A',('alpha','opacity')),('ARM',('_arm',)),('R',('rough',)),('M',('metal',)),('AO',('_ao',)),('T',('translucen',)),('D',('diff','_col','albedo'))):
                if any(w in s for w in ws) and k not in im: im[k]=n.image; break
    if 'D' not in im: return {}
    im['D'].colorspace_settings.name='Non-Color'
    d=px(im['D']).copy(); h,w=d.shape[:2]
    def ch(k,c=0,df=1.0):
        if k not in im: return np.full((h,w),df,np.float32)
        im[k].colorspace_settings.name='Non-Color'; q=px(im[k],w); return q[:,:,c] if q.shape[:2]==(h,w) else np.full((h,w),df,np.float32)
    if 'A' in im: d[:,:,3]=ch('A')
    save(d,os.path.join(D,mat.name+'_D.png'))
    if 'N' in im:
        im['N'].colorspace_settings.name='Non-Color'; q=px(im['N'],w).copy(); q[:,:,1]=1-q[:,:,1]; q[:,:,3]=1; save(q,os.path.join(D,mat.name+'_N.png'))
    o=np.ones((h,w,4),np.float32)
    if 'ARM' in im:
        o[:,:,0]=ch('ARM',0); o[:,:,1]=ch('ARM',1); o[:,:,2]=ch('ARM',2)
    else: o[:,:,0]=ch('AO'); o[:,:,1]=ch('R',0,.7); o[:,:,2]=ch('M',0,0.0)
    save(o,os.path.join(D,mat.name+'_ORM.png'))
    return {'alpha':bool('A' in im and d[:,:,3].min()<.5),'maps':sorted(im)}
A={ 'service_pistol':[('GunPistol',['*'],0)],'bolt_action_rifle_7_62':[('GunBolt',['*'],0)],'ammo_box':[('AmmoBox',['*'],0)],'crowbar_01':[('Crowbar',['*'],0)],'machete':[('Machete',['*'],0)],'wooden_military_crate':[('MilCrateB',['*'],0)],'old_military_crate':[('MilCrate',['*'],0)],'metal_jerrycan_green':[('Jerrycan',['*'],0)],'vintage_radio_transceiver':[('Radio',['*'],0)],'vintage_suitcase':[('Suitcase',['*'],0)],'hatchet':[('Hatchet',['*'],0)],
 'concrete_road_barrier':[('Barrier_A',['*_LOD0'],0)],'concrete_road_barrier_02':[('Barrier_B',['*_LOD0'],0)],'covered_car':[('CoveredCar',['*'],0)],
 'fire_hydrant':[('Hydrant',['*[!d]'],0)],'metal_trash_can':[('TrashCan',['metal_trash_can','metal_trash_can_lid','metal_trash_can_handle*'],0)],
 'street_lamp_01':[('Lamp_A',['*'],0)],'street_lamp_02':[('Lamp_B',['*'],0)],'utility_box_01':[('UtilBox_A',['*'],0)],'utility_box_02':[('UtilBox_B',['*'],0)],
 'water_manhole_cover':[('Manhole',['*'],0)],'trashbag':[('TrashBag',['*'],0)],'old_tyre':[('Tyre',['*'],0)],'rusted_wheel_rim_01':[('Rim',['*'],0)],
 'planter_box_01':[('Planter_A',['*'],0)],'planter_box_02':[('Planter_B',['*'],0)],'potted_plant_04':[('PottedPlant',['*'],0)],
 'plastic_monobloc_chair_01':[('Chair',['*'],0)],'outdoor_table_chair_set_01':[('CafeTable',['*table'],0),('CafeChair',['*chair_01'],0)],'wooden_picnic_table':[('Picnic',['*'],0)],
 'rollershutter_door':[('Shutter',['rollershutter_door'],0),('ShutterGraf',['*graffiti'],0)],'security_light':[('WallLight',['*'],0)],
 'dry_branches_medium_01':[('Branches',['*'],1)],'dandelion_01':[('Dandelion',['*_LOD0'],1)],'weed_plant_02':[('Weed',['*_LOD0'],1)],'nettle_plant':[('Nettle',['*_LOD0'],1)],
 'shrub_01':[('ShrubA',['*_LOD0'],1)],'shrub_02':[('ShrubB',['*_LOD0'],1)],'shrub_03':[('ShrubC',['*_LOD0'],1)],'shrub_04':[('ShrubD',['*_LOD0'],1)],
 'grass_medium_01':[('GrassA',['*_LOD0'],1)],'grass_medium_02':[('GrassB',['grass_medium_02_?'],1)],'grass_bermuda_01':[('GrassC',['grass_bermuda_01_*'],1)],
 'jacaranda_tree':[('TreeA',['jacaranda_tree_LOD0','jacaranda_tree_trunk_LOD0'],0)],'tree_small_02':[('TreeB',['tree_small_02_LOD0','tree_small_02_trunk'],0)],'island_tree_02':[('TreeC',['*'],0)],'searsia_lucida':[('BushTree',['*_LOD0'],1)],
 'modular_street_seating':[('Seat',['*'],1)],'flood_lights':[('Flood',['*standing*'],1)] }
info={}
def do_asset(k):
    clean(); p=os.path.join(r'D:\Birkun\Assets\PolyHaven\models',k,k+'.blend'); bpy.ops.wm.open_mainfile(filepath=p,load_ui=False,use_scripts=False)
    names={o.name:o for o in bpy.data.objects}; log('==',k,[(n,o.type,tuple(round(q,2) for q in o.matrix_world.translation),tuple(round(q,2) for q in o.dimensions),[m.type for m in o.modifiers]) for n,o in names.items()][:14])
    dg=bpy.context.evaluated_depsgraph_get(); made=[]
    def real(sel):
        parts=[]
        for i in dg.object_instances:
            src=i.parent.original if i.is_instance and i.parent else i.object.original
            if src.name in sel and i.object.type=='MESH': parts.append((i.object.original.name if not i.is_instance else src.name,i.object.evaluated_get(dg) if not i.is_instance else i.object,i.matrix_world.copy()))
        out=[]
        for n,o,mw in parts:
            me=bpy.data.meshes.new_from_object(o,preserve_all_data_layers=True,depsgraph=dg); me.transform(mw)
            if mw.determinant()<0: me.flip_normals()
            out.append((n,me))
        return out
    for o in bpy.data.objects:
        try: o.hide_viewport=False; o.hide_set(False)
        except Exception: pass
    for lc in bpy.context.view_layer.layer_collection.children: lc.exclude=False; lc.hide_viewport=False
    bpy.context.view_layer.update(); dg=bpy.context.evaluated_depsgraph_get()
    for nm,pat,sep in A[k]:
        sel={n for n,o in names.items() if o.type=='MESH' and any(fnmatch.fnmatchcase(n,q) for q in pat)}
        if k=='fire_hydrant': sel={n for n in sel if 'aged' not in n}
        P=real(sel); groups=collections.defaultdict(list)
        for n,me in P: groups[n if sep else nm].append(me)
        for gi,(g,ms) in enumerate(sorted(groups.items())):
            obs=[]
            for me in ms: o=bpy.data.objects.new('x',me); bpy.context.scene.collection.objects.link(o); obs.append(o)
            bpy.ops.object.select_all(action='DESELECT')
            for o in obs: o.select_set(True)
            bpy.context.view_layer.objects.active=obs[0]
            if len(obs)>1: bpy.ops.object.join()
            o=bpy.context.view_layer.objects.active; o.name='SM_PH_'+nm+('_%d'%gi if sep else ''); o.data.name=o.name
            c=[v.co for v in o.data.vertices]
            if not c: continue
            lo=[min(v[a] for v in c) for a in range(3)]; hi=[max(v[a] for v in c) for a in range(3)]
            if k in('jacaranda_tree','tree_small_02','island_tree_02'):
                base=[v for v in c if v.z<lo[2]+.4]; cx=sum(v.x for v in base)/len(base); cy=sum(v.y for v in base)/len(base)
            else: cx,cy=(lo[0]+hi[0])/2,(lo[1]+hi[1])/2
            o.data.transform(Matrix.Translation((-cx,-cy,-lo[2])))
            while len(o.data.uv_layers)>1: o.data.uv_layers.remove(o.data.uv_layers[-1])
            made.append(o); log('  ',o.name,g,'tris',sum(len(p.vertices)-2 for p in o.data.polygons),'size',[round(hi[a]-lo[a],2) for a in range(3)],[m.name if m else None for m in o.data.materials])
    if not made: log('  NOTHING'); return
    D=os.path.join(OUT,k); os.makedirs(D,exist_ok=True); mats={m for o in made for m in o.data.materials if m}; info[k]={m.name:textures(m,D) for m in mats}
    fbx(made,os.path.join(D,k+'.fbx')); info[k]['_meshes']=[o.name for o in made]; json.dump(info,open(os.path.join(OUT,'info.json'),'w')); log('  ok',info[k])
arg=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
for fn in ((do_kit,do_shell) if not arg or 'city' in arg else ()):
    try: fn()
    except Exception: log(traceback.format_exc())
for k in A:
    if arg and k not in arg and 'props' not in arg: continue
    try: do_asset(k)
    except Exception: log(k,traceback.format_exc())
log('ALL DONE')
