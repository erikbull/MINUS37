import unreal as u,csv
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game'])
with (base.parent/'Docs/ASSETS.csv').open('w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f)
 w.writerow(['Path','Type','Bounds cm','Pivot offset cm','Material slots','LOD','Simple collision','Nanite','Validation'])
 for a in registry.get_assets_by_path('/Game',recursive=True):
  kind=str(a.asset_class_path.asset_name)
  row=[str(a.package_name),kind]
  if kind=='StaticMesh':
   try:
    m=a.get_asset()
    b=m.get_bounding_box()
    fmt=lambda v:' '.join(str(round(x,1)) for x in (v.x,v.y,v.z))
    row.extend([fmt(b.max-b.min),fmt((b.max+b.min)*.5),len(m.get_editor_property('static_materials')),m.get_num_lods(),u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_simple_collision_count(m),m.get_editor_property('nanite_settings').get_editor_property('enabled'),'metadata'])
   except Exception as e:row.extend(['']*(8-len(row))+[str(e)])
  w.writerow(row)
 for p in (base/'Content/Runtime').rglob('*'):
  if p.is_file():w.writerow([str(p.relative_to(base)),p.suffix])
u.log('M37 inventory complete')
