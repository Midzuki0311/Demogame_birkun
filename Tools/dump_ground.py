
import bpy,json
bpy.ops.wm.open_mainfile(filepath=r'D:\Birkun\MapData\tashkent_city.blend',load_ui=False)
O=[]
for o in bpy.data.objects:
    if o.type=='MESH' and o.name.startswith('BK_Gnd'):
        me=o.data
        for p in me.polygons: O.append([me.materials[p.material_index].name[3:],o.name]+[[round(c,3) for c in me.vertices[v].co] for v in p.vertices])
json.dump(O,open(r'D:\Birkun\MapData\kit\ground.json','w')); print('GROUND',len(O))
