import unreal as u
folder='/Game/Winter/Pass'
e=u.MaterialEditingLibrary
for name in ['M_Beacon','M_Exhaust']:
    path=folder+'/'+name
    m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    e.delete_all_material_expressions(m)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    c=e.create_material_expression(m,u.MaterialExpressionVectorParameter,-350,-200)
    c.set_editor_property('parameter_name','Tint')
    c.set_editor_property('default_value',u.LinearColor(.018,.024,.04,1))
    e.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    if name=='M_Exhaust':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        f=e.create_material_expression(m,u.MaterialExpressionFresnel,-800,100)
        f.set_editor_property('exponent',.48)
        inv=e.create_material_expression(m,u.MaterialExpressionOneMinus,-550,100)
        e.connect_material_expressions(f,'',inv,'')
        mul=e.create_material_expression(m,u.MaterialExpressionMultiply,-300,100)
        mul.set_editor_property('const_b',.27)
        e.connect_material_expressions(inv,'',mul,'A')
        e.connect_material_property(mul,'',u.MaterialProperty.MP_OPACITY)
    e.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m,False)
