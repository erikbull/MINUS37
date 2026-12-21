"""Bake the supplied GLB geometry and first-person tracks into UE coordinates."""
import json,struct,math,bisect,sys,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
b=zipfile.ZipFile(sys.argv[1]).read('source/romero.glb')
n=int.from_bytes(b[12:16],'little')
g=json.loads(b[20:20+n]);data=b[28+n:]
def view(i):
 v=g['bufferViews'][i];s=v.get('byteOffset',0);return data[s:s+v['byteLength']]
def acc(i):
 a=g['accessors'][i];fmt='<'+{'VEC3':'3','VEC4':'4','SCALAR':'1','VEC2':'2'}[a['type']]+{5126:'f',5123:'H',5125:'I',5121:'B'}[a['componentType']]
 return list(struct.iter_unpack(fmt,view(a['bufferView'])[a.get('byteOffset',0):]))
nodes=g['nodes']
def mul(a,b):return [[sum(x*y for x,y in zip(row,col)) for col in zip(*b)] for row in a]
def matrix(o):
 x,y,z,w=o.get('rotation',(0,0,0,1));a,b,c=o.get('translation',(0,0,0))
 return [[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),a],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),b],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),c],[0,0,0,1]]
def inv(m):
 r=[list(x[:3])+[0] for x in zip(*m)][:3]
 for row in r:row[3]=-sum(a*b[3] for a,b in zip(row,m))
 return r+[[0,0,0,1]]
def tracks(name):
 a=next(a for a in g['animations'] if a['name'].endswith('/2hr'+name))
 curves=[]
 for c in a['channels']:
  t=c['target'];s=a['samplers'][c['sampler']]
  curves.append((t['node'],t['path'],[x[0] for x in acc(s['input'])],acc(s['output'])))
 def sample(time):
  pose=[o.copy() for o in nodes]
  for i,key,ts,vs in curves:
   j=min(len(ts)-1,bisect.bisect_right(ts,time));k=max(0,j-1)
   t=min(1,max(0,(time-ts[k])/max(1e-8,ts[j]-ts[k])))
   sign=-1 if key=='rotation' and sum(a*b for a,b in zip(vs[j],vs[k]))<0 else 1
   v=[a+t*(sign*b-a) for a,b in zip(vs[k],vs[j])]
   if key=='rotation':v=[x/math.hypot(*v) for x in v]
   pose[i][key]=v
  world={}
  def visit(i,m):
   world[i]=mul(m,matrix(pose[i]))
   for j in nodes[i].get('children',[]):visit(j,world[i])
  visit(0,matrix({}))
  return world
 return sample
out=root/'Content/Runtime'
with (out/'Romero.m37').open('wb') as f:
 def write(fmt,*v):f.write(struct.pack('<'+fmt,*v))
 for i,m in enumerate(g['meshes'][:8]):
  p=m['primitives'][0];a=p['attributes'];idx=acc(p['indices'])
  tex=g['materials'][i]['pbrMetallicRoughness']['baseColorTexture']['index']
  (out/f'Romero{tex}.png').write_bytes(view(g['images'][g['textures'][tex]['source']]['bufferView']))
  verts=acc(a['POSITION']);write('iii',tex,len(verts),len(idx))
  for (x,y,z),(l,h,k),uv in zip(verts,acc(a['NORMAL']),acc(a['TEXCOORD_0'])):
   write('8f',(x-9.46)*1.6,z*1.6,(y-5.33)*1.6,l,k,h,*uv)
  for j, in idx:write('i',j)
 for name in ['AttackLeft','AttackLeftIS','ReloadJ']:
  s=tracks(name);initial=s(0)
  for j in range(111):
   m=s(j/30);d=mul(inv(initial[1]),m[1]);bar=mul(inv(m[1]),m[7])
   angle=lambda a,b:math.degrees(math.atan2(a,b))
   write('7f',d[0][3]*1.6,d[2][3]*1.6,d[1][3]*1.6,angle(d[1][0],d[0][0]),angle(d[2][0],d[0][0]),angle(d[1][2],d[2][2]),angle(bar[1][0],bar[0][0]))

