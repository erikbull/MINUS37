"""Convert the supplied Blender FBX 7400 and extract its five maps. Pass the original zip as argv[1]."""
import struct,io,zipfile,zlib,sys
from pathlib import Path
z=zipfile.ZipFile(sys.argv[1])
f=io.BytesIO(z.read('source/abandonhouse.fbx'))
assert f.read(27)[23:]==struct.pack('<I',7400)
def get(fmt):
 return struct.unpack('<'+fmt,f.read(struct.calcsize('<'+fmt)))
def prop():
 t=f.read(1).decode()
 if t in 'SR':
  b=f.read(get('I')[0]);return b.split(b'\0')[0].decode(errors='replace') if t=='S' else b
 if t in 'dfilbc':
  n,c,l=get('III');b=f.read(l);return struct.unpack('<'+str(n)+t.replace('l','q'),zlib.decompress(b) if c else b)
 return get(dict(Y='h',C='?',I='i',F='f',D='d',L='q')[t])[0]
def nodes(end):
 a=[]
 while f.tell()<end:
  e,n,l,m=get('IIIB')
  if not e: break
  k=f.read(m).decode()
  p=[prop() for _ in range(n)]
  a.append((k,p,nodes(e)))
 return a
def allof(a,key):return [(p,c) for k,p,c in a if k==key]
def one(a,key):return allof(a,key)[0][1]
def data(a,key):return allof(a,key)[0][0][0]
root=nodes(len(f.getbuffer()))
obj=one(root,'Objects')

base=Path(__file__).resolve().parents[1]
maps=base/'Intermediate'/'HouseMaps'
maps.mkdir(exist_ok=True,parents=True)
for suffix in ['Base_Color','Metallic','Roughness','AmbientOcclusion','Normal']:
 name='AbHouse_'+suffix+'.png'
 (maps/name).write_bytes(z.read('textures/'+name))
assert len(allof(obj,'Geometry'))==644
out=bytearray()
for p,c in allof(obj,'Geometry'):
 v=data(c,'Vertices')
 norm=data(one(c,'LayerElementNormal'),'Normals')
 uvnode=one(c,'LayerElementUV')
 uv=data(uvnode,'UV')
 idx=data(uvnode,'UVIndex')
 face=[]
 for j,k in enumerate(data(c,'PolygonVertexIndex')):
  i=3*(~k if k<0 else k)
  x,y,h=v[i:i+3]
  nx,ny,nz=norm[3*j:3*j+3]
  u,w=uv[idx[j]*2:idx[j]*2+2]
  # The entry jambs are centred at (2.60,-1.705) in the source.
  face.append(struct.pack('<8f',(2.6-x)*144,(y+1.705)*144,h*144,-nx,ny,nz,u,1-w))
  if k<0:
   for b in range(1,len(face)-1):
    out.extend(face[0]+face[b]+face[b+1])
   face=[]
 assert not face
print('Triangles:',len(out)//96)
(base/'Content'/'Runtime'/'abandoned.m37').write_bytes(out)
