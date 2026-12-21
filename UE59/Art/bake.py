# Rebuild runtime geometry from GLB. Requires numpy, scipy, Pillow.
import numpy as np, json,io,struct
from scipy.spatial.transform import Rotation
from PIL import Image
from pathlib import Path
root=Path(__file__).resolve().parents[1]
b=(root/'Art/zombie_base1.glb').read_bytes()
n=int.from_bytes(b[12:16],'little')
g=json.loads(b[20:20+n]);data=b[28+n:]
def view(i):
 v=g['bufferViews'][i];s=v.get('byteOffset',0);return data[s:s+v['byteLength']]
def acc(i):
 a=g['accessors'][i];return np.frombuffer(view(a['bufferView']),{5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']],offset=a.get('byteOffset',0)).reshape(a['count'],-1)
img=np.array(Image.open(io.BytesIO(view(g['images'][0]['bufferView']))).convert('RGB'))
a=g['animations'][0];nodes=g['nodes']
frames=[];faces=[];colors=[]
for f in range(0,32,2):
 for c in a['channels']:
  t=c['target'];nodes[t['node']][t['path']]=acc(a['samplers'][c['sampler']]['output'])[f]
 vs=[]
 def visit(i,parent):
  o=nodes[i];m=np.eye(4);m[:3,3]=o.get('translation',[0]*3)
  m[:3,:3]=Rotation.from_quat(o.get('rotation',[0,0,0,1])).as_matrix()*o.get('scale',[1]*3)
  m=parent@m
  if 'mesh' in o:
   p=g['meshes'][o['mesh']]['primitives'][0];at=p['attributes']
   v=acc(at['POSITION'])@m[:3,:3].T+m[:3,3]
   if not f:
    tri=acc(p['indices']).astype(int).reshape(-1,3)
    faces.append(tri+sum(map(len,vs)))
    mat=g['materials'][p['material']]['pbrMetallicRoughness']
    if 'baseColorTexture' in mat:
     uv=acc(at['TEXCOORD_0'])[tri].mean(1)%1
     colors.extend(img[(uv[:,1]*len(img)).astype(int),(uv[:,0]*img.shape[1]).astype(int)])
    else: colors.extend([np.array(mat['baseColorFactor'][:3])**(1/2.2)*255]*len(tri))
   vs.append(v[:,[2,0,1]]*100)
  for j in o.get('children',[]):visit(j,m)
 visit(71,np.eye(4));frames.append(np.vstack(vs))
v=np.array(frames);v[:,:,2]-=v[:,:,2].min(axis=1)[:,None]
tri=np.vstack(faces)
q=Image.fromarray(np.uint8(colors).reshape(-1,1,3)).quantize(18)
pal=np.array(q.getpalette()).reshape(-1,3)
with open(root/'Content/Runtime/walk.m37','wb') as out:
 out.write(struct.pack('<iii',len(v),len(v[0]),18))
 for i in range(18):
  ix=tri[np.asarray(q).ravel()==i].ravel()
  out.write(struct.pack('<iiii',*pal[i],len(ix)));out.write(ix.astype('<i4').tobytes())
 out.write(np.round(v*10).astype('<i2').tobytes())
print(v.shape,v.min((0,1)),v.max((0,1)),tri.max())
