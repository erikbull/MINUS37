"""Generate original tileable grayscale textures and a tintable UE surface."""
import random, math, struct
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Art'
tools=u.AssetToolsHelpers.get_asset_tools()
path='/Game/Winter'
N=512
rng=random.Random(37)
def field(nx,ny):
    grid=[[rng.uniform(-1,1) for i in range(nx)] for j in range(ny)]
    def sample(x,y):
        a,b=x*nx/N,y*ny/N
        i,j=int(a),int(b)
        s,t=a-i,b-j
        s,t=s*s*(3-2*s),t*t*(3-2*t)
        p,q=grid[j],grid[(j+1)%ny]
        k=(i+1)%nx
        return (p[i]*(1-s)+p[k]*s)*(1-t)+(q[i]*(1-s)+q[k]*s)*t
    return sample
textures=[]
for name,wood in [('Rime',False),('Timber',True)]:
    layers=[field(k,k*(8 if wood else 1)) for k in (3,8,24,64)]
    data=bytearray(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,24,32))
    for y in range(N):
        for x in range(N):
            a,b,c,d=[fn(x,y) for fn in layers]
            v=218+20*a+17*b+19*c+16*d+rng.uniform(-22,22)
            if wood:
                v+=17*math.sin(y*math.pi/4+a*7+b*3)
                if y%64<3:v-=84
            data.extend([max(0,min(255,int(v)))]*3)
    file=root/(name+'.tga')
    file.write_bytes(data)
    task=u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path=path,automated=True,save=True,replace_existing=True).items():
        task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    textures.append(u.load_asset(path+'/'+name))
m=tools.create_asset('WinterSurface',path,u.Material,u.MaterialFactoryNew())
E=u.MaterialEditingLibrary
def expr(cls,x,y,**kw):
    obj=E.create_material_expression(m,cls,x,y)
    for k,v in kw.items():obj.set_editor_property(k,v)
    return obj
def connect(src,dst,key):
    assert E.connect_material_expressions(src,'',dst,key)
uv=expr(u.MaterialExpressionTextureCoordinate,-1000,0)
sx=expr(u.MaterialExpressionScalarParameter,-1200,240,parameter_name='UScale',default_value=1.)
sy=expr(u.MaterialExpressionScalarParameter,-1200,400,parameter_name='VScale',default_value=1.)
scale=expr(u.MaterialExpressionAppendVector,-950,300)
connect(sx,scale,'A')
connect(sy,scale,'B')
mul=expr(u.MaterialExpressionMultiply,-700,0)
connect(uv,mul,'A')
connect(scale,mul,'B')
tex=expr(u.MaterialExpressionTextureSampleParameter2D,-500,0,parameter_name='Grain',texture=textures[0])
connect(mul,tex,'UVs')
tint=expr(u.MaterialExpressionVectorParameter,-500,350,parameter_name='Color',default_value=u.LinearColor(1,1,1,1))
color=expr(u.MaterialExpressionMultiply,-180,0)
connect(tex,color,'A')
connect(tint,color,'B')
E.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
rough=expr(u.MaterialExpressionScalarParameter,-200,300,parameter_name='Rough',default_value=.82)
E.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
E.recompile_material(m)
u.EditorAssetLibrary.save_loaded_asset(m)
u.log('M37 materials saved')
