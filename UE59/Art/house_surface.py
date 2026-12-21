"""Run in the UE Python commandlet after bake_house.py."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Intermediate'/'HouseMaps'
tools=u.AssetToolsHelpers.get_asset_tools()
path='/Game/Winter'
E=u.MaterialEditingLibrary
P=u.MaterialProperty
S=u.MaterialSamplerType
m=tools.create_asset('Abandoned',path,u.Material,u.MaterialFactoryNew())
if not m:
    m=u.load_asset(path+'/Abandoned')
    E.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
for i,(suffix,pin) in enumerate([('Base_Color',P.MP_BASE_COLOR),('Roughness',P.MP_ROUGHNESS),('AmbientOcclusion',P.MP_AMBIENT_OCCLUSION),('Normal',P.MP_NORMAL),('Metallic',P.MP_METALLIC)]):
    name='AbHouse_'+suffix
    task=u.AssetImportTask()
    for k,v in dict(filename=str(src/(name+'.png')),destination_path=path,automated=True,save=False,replace_existing=True).items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    tex=u.load_asset(path+'/'+name)
    assert tex, name
    sampler=S.SAMPLERTYPE_COLOR
    if i:
        tex.set_editor_property('srgb',False)
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if i==3 else u.TextureCompressionSettings.TC_MASKS)
        sampler=S.SAMPLERTYPE_NORMAL if i==3 else S.SAMPLERTYPE_MASKS
    u.EditorAssetLibrary.save_loaded_asset(tex)
    node=E.create_material_expression(m,u.MaterialExpressionTextureSample,-510,330*i-400)
    node.set_editor_property('texture',tex)
    node.set_editor_property('sampler_type',sampler)
    assert E.connect_material_property(node,'RGB' if i in (0,3) else 'R',pin)
E.recompile_material(m)
u.EditorAssetLibrary.save_loaded_asset(m)
u.log('M37 house material saved')
