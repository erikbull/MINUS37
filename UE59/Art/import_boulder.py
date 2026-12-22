import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder='/Game/Winter/Boulder'
if not u.EditorAssetLibrary.list_assets(folder,recursive=True):
    task=u.AssetImportTask()
    task.filename=str(root/'Art/PolyHaven/boulder_01/boulder_01_1k.gltf')
    task.destination_path=folder
    task.automated=True
    task.save=True
    pipe=u.InterchangeGenericAssetsPipeline()
    pipe.mesh_pipeline.combine_static_meshes_behavior=u.InterchangeCombineStaticMeshesBehavior.ALL
    task.options=pipe
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
base=folder+'/boulder_01_1k'
material=u.load_asset(base+'/Materials/M_Granite') if u.EditorAssetLibrary.does_asset_exist(base+'/Materials/M_Granite') else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Granite',base+'/Materials',u.Material,u.MaterialFactoryNew())
lib=u.MaterialEditingLibrary
lib.delete_all_material_expressions(material)
for i,(suffix,key,sampler) in enumerate([('diff','BASE_COLOR','COLOR'),('nor_gl','NORMAL','NORMAL'),('rough','ROUGHNESS','LINEAR_COLOR')]):
    node=lib.create_material_expression(material,u.MaterialExpressionTextureSample,-480,i*280)
    tex=u.load_asset(base+'/Textures/boulder_01_'+suffix)
    node.set_editor_property('texture',tex)
    if suffix=='rough':
        sampler='MASKS' if tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_MASKS else ('COLOR' if tex.get_editor_property('srgb') else 'LINEAR_COLOR')
    node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
    lib.connect_material_property(node,'R' if i==2 else 'RGB',getattr(u.MaterialProperty,'MP_'+key))
for prop in ('used_with_instanced_static_meshes','used_with_nanite'):
    material.set_editor_property(prop,True)
u.MaterialEditingLibrary.recompile_material(material)
u.EditorAssetLibrary.save_loaded_asset(material,False)
rock=u.load_asset(base+'/StaticMeshes/boulder_01_1k')
rock.set_material(0,material)
u.EditorAssetLibrary.save_loaded_asset(rock,False)
for d in [folder,'/Game/OldWest/VOL1/Meshes','/Game/OldFurniturePack_01/Meshes']:
    for path in u.EditorAssetLibrary.list_assets(d,recursive=True):
        m=u.load_asset(path)
        if isinstance(m,u.StaticMesh):
            b=m.get_bounding_box()
            u.log('HousingMesh '+m.get_name()+' '+str(b.max-b.min))
