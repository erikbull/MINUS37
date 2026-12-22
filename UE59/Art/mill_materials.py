import unreal as u
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
for finish in ['Clean','Derelict']:
    root = f'/Game/FactoryHallSampler/{finish}/SKC-Shop_B07-SAMPLER_{finish}'
    for key in ['001','008_Plain','010','016']:
        if key != '010' and lib.does_asset_exist(f'/Game/FactoryHallSampler/Surfaces/M_Mill_{finish}_{key}'):
            continue
        name = f'M_Mill_{finish}_{key}'
        folder = '/Game/FactoryHallSampler/Surfaces'
        path = folder+'/'+name
        mat = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
        edit.delete_all_material_expressions(mat)
        mat.set_editor_property('used_with_instanced_static_meshes',True)
        mat.set_editor_property('used_with_nanite',True)
        for i,channel in enumerate(['basecolor','normal','orm']):
            tex = lib.load_asset(root+'/Textures/'+key+'_'+channel)
            node = edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*290)
            node.set_editor_property('texture',tex)
            st = u.MaterialSamplerType
            node.set_editor_property('sampler_type',[st.SAMPLERTYPE_COLOR,st.SAMPLERTYPE_NORMAL,st.SAMPLERTYPE_MASKS if tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_MASKS else st.SAMPLERTYPE_LINEAR_COLOR][i])
            prop = u.MaterialProperty
            for output,slot in [[('RGB',prop.MP_BASE_COLOR)],[('RGB',prop.MP_NORMAL)],[('G',prop.MP_ROUGHNESS),('B',prop.MP_METALLIC)]][i]:
                assert edit.connect_material_property(node,output,slot)
        edit.recompile_material(mat)
        lib.save_loaded_asset(mat)
        for asset in lib.list_assets(root+'/StaticMeshes'):
            if asset.split('/')[-1].startswith(key+'_'):
                mesh = lib.load_asset(asset)
                mesh.set_material(0,mat)
                lib.save_loaded_asset(mesh)
        u.log('Mill saved '+name)
