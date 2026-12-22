import unreal as u,json
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Content'/'Runtime'
z=json.loads((src/'Powers.json').read_text())
assert abs(z['min'])<15
lib=u.EditorAssetLibrary
m=u.load_asset('/Game/Winter/Mountain')
assert m
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert not lib.does_asset_exist('/Game/Oregon/Timber')
assert le.new_level('/Game/Oregon/Timber',True)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert u.FrostMode.build_valley(world,m,z['range_cm'],z['base_cm'])
assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
u.log('M37 Powers saved')

