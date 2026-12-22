import unreal as u
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Art/PolyHaven'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/Winter/Pass'
def texture(path,normal=False):
    key=folder+'/'+path.stem
    if not lib.does_asset_exist(key):
        t=u.AssetImportTask()
        t.filename=str(path)
        t.destination_path=folder
        t.automated=True
        t.save=True
        tools.import_asset_tasks([t])
    tex=lib.load_asset(key)
    if normal:
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('srgb',False)
        lib.save_loaded_asset(tex,False)
    return tex
mud=texture(src/'muddy_tracks/muddy_tracks_diff_2k.jpg')
snow=texture(src/'snow_03/snow_03_diff_4k.jpg')
norm=texture(src/'muddy_tracks/muddy_tracks_nor_dx_2k.jpg',True)
key=folder+'/M_Slush'
mat=lib.load_asset(key) if lib.does_asset_exist(key) else tools.create_asset('M_Slush',folder,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
def node(kind,x,y):
    return edit.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
def wire(a,o,b,i):
    assert edit.connect_material_expressions(a,o,b,i),(o,i)
def prop(n,o,k):
    assert edit.connect_material_property(n,o,getattr(u.MaterialProperty,'MP_'+k))
v=node('VertexColor',-980,0)
def blend(a,b,y):
    n=node('LinearInterpolate',-500,y)
    wire(a,'RGB',n,'A')
    wire(b,'RGB',n,'B')
    wire(v,'A',n,'Alpha')
    return n
def sample(tex,y,normal=False):
    n=node('TextureSample',-960,y)
    n.set_editor_property('texture',tex)
    n.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    return n
base=blend(sample(mud,-620),sample(snow,-310),-450)
mul=node('Multiply',-270,-360)
wire(base,'',mul,'A')
wire(v,'',mul,'B')
prop(mul,'','BASE_COLOR')
prop(sample(norm,300,True),'RGB','NORMAL')
r=node('LinearInterpolate',-240,30)
r.set_editor_property('const_a',.18)
r.set_editor_property('const_b',.88)
wire(v,'A',r,'Alpha')
prop(r,'','ROUGHNESS')
edit.recompile_material(mat)
lib.save_loaded_asset(mat,False)
