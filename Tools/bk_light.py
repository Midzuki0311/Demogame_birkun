import unreal
import bk_city
X=unreal; AS=bk_city.AS
def info():
    for a in AS.get_all_level_actors():
        c=a.get_class().get_name()
        if any(k in c for k in('Light','Sky','Fog','PostProcess','Cloud','Atmos')) and 'PointLight' not in c: print(a.get_actor_label(),c,a.get_actor_rotation().to_tuple())
    P=[a for a in AS.get_all_level_actors() if a.get_class().get_name()=='PointLight']; print('points',len(P)); 
    if P: l=P[0].point_light_component; print({k:str(l.get_editor_property(k)) for k in('intensity','attenuation_radius','cast_shadows','light_color','intensity_units','mobility')},P[0].get_actor_location().to_tuple())
    v=[a for a in AS.get_all_level_actors() if 'PostProcess' in a.get_class().get_name()]
    if v:
        s=v[0].settings; print({k:str(s.get_editor_property(k)) for k in('auto_exposure_method','auto_exposure_bias','auto_exposure_min_brightness','auto_exposure_max_brightness','bloom_intensity','vignette_intensity','film_slope','color_saturation','color_contrast','lumen_scene_lighting_quality','lumen_final_gather_quality','lumen_reflection_quality') if s.get_editor_property('override_'+k)})
    for a in AS.get_all_level_actors():
        if a.get_class().get_name()=='DirectionalLight': l=a.light_component; print('sun',{k:str(l.get_editor_property(k)) for k in('intensity','light_color','use_temperature','temperature','dynamic_shadow_distance_movable_light','dynamic_shadow_cascades','light_source_angle')})
        if a.get_class().get_name()=='ExponentialHeightFog': l=a.component; print('fog',{k:str(l.get_editor_property(k)) for k in('fog_density','fog_height_falloff','fog_inscattering_luminance','volumetric_fog','enable_volumetric_fog') if k in dir(l)})
def rename():
    import json; E=X.EditorAssetLibrary; M='/Game/Birkun/Props/Mesh/'
    N={'concrete_road_barrier':'Barrier_A','concrete_road_barrier_02':'Barrier_B','covered_car':'CoveredCar','fire_hydrant':'Hydrant','metal_trash_can':'TrashCan','street_lamp_01':'Lamp_A','street_lamp_02':'Lamp_B','utility_box_01':'UtilBox_A','utility_box_02':'UtilBox_B','water_manhole_cover':'Manhole','trashbag':'TrashBag','old_tyre':'Tyre','rusted_wheel_rim_01':'Rim','planter_box_01':'Planter_A','planter_box_02':'Planter_B','potted_plant_04':'PottedPlant','plastic_monobloc_chair_01':'Chair','wooden_picnic_table':'Picnic','security_light':'WallLight','jacaranda_tree':'TreeA','tree_small_02':'TreeB','island_tree_02':'TreeC'}
    for a,b in N.items():
        if E.does_asset_exist(M+a) and not E.does_asset_exist(M+'SM_PH_'+b): E.rename_asset(M+a,M+'SM_PH_'+b)
    L=[p.split('/')[-1].split('.')[0] for p in E.list_assets(M)]; print(len(L),[l for l in L if not l.startswith('SM_PH')][:30]); E.save_directory(M)
