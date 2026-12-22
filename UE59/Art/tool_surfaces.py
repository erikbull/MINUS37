import unreal as u
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
for name in ['drill_press_01','old_drill_press','metal_toolbox']:
    root = f'/Game/MillTools/{name}/{name}'
    dest = f'/Game/MillTools/M_{name}'
    mat = lib.load_asset(dest) if lib.does_asset_exist(dest) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_'+name,'/Game/MillTools',u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property('used_with_nanite',True)
    prop = u.MaterialProperty
    st = u.MaterialSamplerType
    for i,channel in enumerate(['diff','nor_gl','metal-'+name+'_rough']):
        tex = lib.load_asset(root+'/Textures/'+name+'_'+channel)
        node = edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*290)
        node.set_editor_property('texture',tex)
        node.set_editor_property('sampler_type',[st.SAMPLERTYPE_COLOR,st.SAMPLERTYPE_NORMAL,st.SAMPLERTYPE_MASKS if tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_MASKS else st.SAMPLERTYPE_LINEAR_COLOR][i])
        for output,slot in [[('RGB',prop.MP_BASE_COLOR)],[('RGB',prop.MP_NORMAL)],[('G',prop.MP_ROUGHNESS),('B',prop.MP_METALLIC)]][i]:
            assert edit.connect_material_property(node,output,slot)
    edit.recompile_material(mat)
    lib.save_loaded_asset(mat)
    for asset in lib.list_assets(root+'/StaticMeshes'):
        mesh = lib.load_asset(asset)
        mesh.set_material(0,mat)
        lib.save_loaded_asset(mesh)
    u.log('Mill saved '+name)
