from pathlib import Path
import unreal as u

base = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Art/PolyHaven'
for name in ['old_drill_press','drill_press_01','metal_toolbox']:
    folder = '/Game/MillTools/'+name
    if u.EditorAssetLibrary.list_assets(folder,recursive=True):
        continue
    task = u.AssetImportTask()
    task.filename = str(base / name / (name+'.gltf'))
    task.destination_path = folder
    task.automated = True
    task.save = True
    pipeline = u.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.combine_static_meshes_behavior = u.InterchangeCombineStaticMeshesBehavior.ALL
    task.options = pipeline
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    for asset in task.get_objects():
        if isinstance(asset,u.StaticMesh):
            u.log('Mill saved '+asset.get_path_name()+' '+str(asset.get_bounding_box()))
