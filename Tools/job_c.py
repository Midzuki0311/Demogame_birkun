import unreal as X
EA=X.EditorAssetLibrary; ML=X.MaterialEditingLibrary; m=EA.load_asset('/Game/Birkun/Fx/M_Phone'); ML.delete_all_material_expressions(m)
E=lambda c,y: ML.create_material_expression(m,c,-300,y)
a=E(X.MaterialExpressionConstant3Vector,0); a.set_editor_property('constant',X.LinearColor(.02,.02,.022,1)); ML.connect_material_property(a,'',X.MaterialProperty.MP_BASE_COLOR)
r=E(X.MaterialExpressionConstant,150); r.set_editor_property('r',.15); ML.connect_material_property(r,'',X.MaterialProperty.MP_ROUGHNESS)
g=E(X.MaterialExpressionConstant3Vector,300); g.set_editor_property('constant',X.LinearColor(1.6,2.2,3.0,1)); ML.connect_material_property(g,'',X.MaterialProperty.MP_EMISSIVE_COLOR)
ML.recompile_material(m); print('JOB phone',EA.save_loaded_asset(m))
