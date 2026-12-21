"""Build the first-person materials from gear_maps.cpp using UE Python."""
import unreal as u
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Intermediate'/'Gear'
tools=u.AssetToolsHelpers.get_asset_tools()
path='/Game/Winter/Gear'
E=u.MaterialEditingLibrary
P=u.MaterialProperty
S=u.MaterialSamplerType
def expr(cls,x,y,**settings):
    node=E.create_material_expression(m,cls,x,y)
    for k,v in settings.items():
        node.set_editor_property(k,v)
    return node
def wire(a,pin,b,key):
    assert E.connect_material_expressions(a,pin,b,key)
for kind in ['Leather','Oak','Steel','Canvas']:
    name='M_'+kind
    m=u.load_asset(path+'/'+name) if u.EditorAssetLibrary.does_asset_exist(path+'/'+name) else tools.create_asset(name,path,u.Material,u.MaterialFactoryNew())
    E.delete_all_material_expressions(m)
    for normal in [False,True]:
        asset=kind+('Normal' if normal else 'Masks')
        task=u.AssetImportTask()
        for k,v in dict(filename=str(src/(asset+'.tga')),destination_path=path,automated=True,save=False,replace_existing=True).items():
            task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
        tex=u.load_asset(path+'/'+asset)
        assert tex
        tex.set_editor_property('srgb',False)
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property('never_stream',True)
        tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_WEAPON_NORMAL_MAP if normal else u.TextureGroup.TEXTUREGROUP_WEAPON)
        u.EditorAssetLibrary.save_loaded_asset(tex)
        node=expr(u.MaterialExpressionTextureSample,-920,400 if normal else -80,texture=tex,sampler_type=S.SAMPLERTYPE_NORMAL if normal else S.SAMPLERTYPE_MASKS)
        if normal:
            assert E.connect_material_property(node,'RGB',P.MP_NORMAL)
        else:
            masks=node
    color=expr(u.MaterialExpressionVectorParameter,-920,-380,parameter_name='Color',default_value=u.LinearColor(1,1,1,1))
    rough=expr(u.MaterialExpressionScalarParameter,-650,240,parameter_name='Rough',default_value=1.)
    for v,ch,pin,y in [(color,'R',P.MP_BASE_COLOR,-250),(rough,'G',P.MP_ROUGHNESS,80)]:
        mul=expr(u.MaterialExpressionMultiply,-320,y)
        wire(masks,ch,mul,'A')
        wire(v,'',mul,'B')
        assert E.connect_material_property(mul,'',pin)
    assert E.connect_material_property(masks,'B',P.MP_AMBIENT_OCCLUSION)
    if kind=='Steel':
        metal=expr(u.MaterialExpressionConstant,-320,310,r=.65)
        assert E.connect_material_property(metal,'',P.MP_METALLIC)
    E.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m)

