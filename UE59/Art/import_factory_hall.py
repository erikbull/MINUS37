"""Import the two SKC sampler finishes into separate Unreal asset folders."""
from pathlib import Path

import unreal


source = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
source /= "Art/FactoryHallSampler/GLB"

for finish in ("Derelict", "Clean"):
    destination = f"/Game/FactoryHallSampler/{finish}"
    if unreal.EditorAssetLibrary.list_assets(destination, recursive=True):
        unreal.log(f"Factory Hall: existing assets in {destination}")
        continue

    task = unreal.AssetImportTask()
    task.filename = str(source / f"SKC-Shop_B07-SAMPLER_{finish}.glb")
    task.destination_path = destination
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    meshes = [asset for asset in task.get_objects() if isinstance(asset, unreal.StaticMesh)]
    # Interchange preserves the individual caps, plinths, rails and fittings.
    if len(meshes) != 14:
        raise RuntimeError(f"Factory Hall {finish}: expected 14 mesh parts, got {len(meshes)}")
    unreal.log(f"Factory Hall {finish}: imported {len(meshes)} meshes")
