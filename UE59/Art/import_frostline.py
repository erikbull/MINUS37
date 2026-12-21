"""UE Python commandlet. Put Frostline Assets/PNG files in Intermediate/Frostline."""
from pathlib import Path
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Intermediate'/'Frostline'
path='/Game/Minus37/UI/Frostline/Textures'
tools=u.AssetToolsHelpers.get_asset_tools()
for png in sorted(src.glob('*.png')):
    task=u.AssetImportTask()
    for k,v in dict(filename=str(png),destination_path=path,automated=True,save=False,replace_existing=True).items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    tex=u.load_asset(path+'/'+png.stem)
    assert tex, png
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('filter',u.TextureFilter.TF_BILINEAR)
    tex.set_editor_property('never_stream',True)
    assert u.EditorAssetLibrary.save_loaded_asset(tex)
