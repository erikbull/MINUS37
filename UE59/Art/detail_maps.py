"""Rebuild seamless surfaces and preserve the original zombie GLB's UV layout."""
from pathlib import Path
import math, struct, random, json, zlib
root=Path(__file__).resolve().parents[1]
dst=root/'Content/Runtime'
N=512
rng=random.Random(1881)
def chunk(tag,b):
    return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
def write(name,raw):
    ihdr=struct.pack('>IIBBBBB',N,N,8,2,0,0,0)
    (dst/(name+'.png')).write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',ihdr)+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
def noise(n):
    a=[[rng.uniform(-1,1) for _ in range(n)] for _ in range(n)]
    def f(x,y):
        u,v=x*n/N,y*n/N
        i,j=int(u),int(v)
        p,q=u-i,v-j
        p=p*p*(3-2*p);q=q*q*(3-2*q)
        lo,hi=a[j],a[(j+1)%n];k=(i+1)%n
        return (lo[i]*(1-p)+lo[k]*p)*(1-q)+(hi[i]*(1-p)+hi[k]*p)*q
    return f
layers=[noise(i) for i in (4,13,45,128)]
maps={k:bytearray() for k in ('Hide','Walnut','Parker','Snowpack','Brick','Twill','Road')}
s=math.sin
for y in range(N):
    for buf in maps.values():buf.append(0)
    for x in range(N):
        a,b,c,d=[f(x,y) for f in layers]
        g=rng.uniform(-1,1)
        def pixel(k,v):
            maps[k].extend([int(max(20,min(255,v)))]*3)
        w=y*math.tau/16+5*a+1.6*b+.38*c
        pixel('Walnut',187+30*a+18*s(w)+17*s(w*3)+9*s(w*7)+12*g)
        pixel('Parker',210+17*a+12*b+14*g+8*s(2*math.pi*y/4)+28*(rng.random()<.006))
        pixel('Hide',195+19*a+15*b+14*c+18*d+14*g-65*max(0,1-abs(d)*9))
        pixel('Twill',202+22*s((x+y)*math.pi/2)+14*s((x-y)*math.pi/2)+20*g+14*b)
        pixel('Snowpack',221+18*a+18*b+14*c+8*d+13*g-30*max(0,s(x*math.pi/64+2*a+b))**6)
        # UVs on the cube's upper face. Fade tracks into granular snow.
        dist=abs(abs(y-N/2+6*s(x*math.tau/N)+2*b)-64+2*d)
        wear=max(0,1-dist/19)**.65
        edge=max(0,1-abs(dist-17)/8)
        pixel('Road',215+20*a+16*b+14*c+10*d+18*g+23*edge-wear*(45+18*b+12*s((x+abs(y-256))*math.pi/4)))
        row=y//32;col=(x+32*(row%2))%512
        mortar=min(y%32,31-y%32,col%64,63-col%64)
        pixel('Brick',(129 if mortar<1.6+d else 211+21*s(17*row+39*(col//64)))+18*a+9*b+19*c+21*g)
for k,v in maps.items():write(k,v)

glb=(root/'Art/zombie_base1.glb').read_bytes()
length=struct.unpack_from('<I',glb,12)[0]
doc=json.loads(glb[20:20+length]);binary=glb[28+length:]
def view(i):
    v=doc['bufferViews'][i];start=v.get('byteOffset',0)
    return binary[start:start+v['byteLength']]
(dst/'Walker.png').write_bytes(view(doc['images'][0]['bufferView']))
uv=[];indices=[[] for _ in doc['materials']]
def visit(node):
    item=doc['nodes'][node]
    if 'mesh' in item:
        primitive=doc['meshes'][item['mesh']]['primitives'][0]
        attrs=primitive['attributes'];count=doc['accessors'][attrs['POSITION']]['count']
        a=doc['accessors'][primitive['indices']]
        ix=struct.unpack_from('<'+str(a['count'])+{5123:'H',5125:'I'}[a['componentType']],view(a['bufferView']),a.get('byteOffset',0))
        indices[primitive['material']].extend(id+len(uv) for id in ix)
        if 'TEXCOORD_0' in attrs:
            a=doc['accessors'][attrs['TEXCOORD_0']]
            assert a['componentType']==5126
            uv.extend(struct.unpack_from('<ff',view(a['bufferView']),a.get('byteOffset',0)+i*8) for i in range(count))
        else:uv.extend([(0.,0.)]*count)
    for child in item.get('children',[]):visit(child)
visit(71)
assert len(uv)==11008 and sum(map(len,indices))==16932*3
with (dst/'walker.uv').open('wb') as out:
    for pair in uv:out.write(struct.pack('<ff',*pair))
    for mat,ix in zip(doc['materials'],indices):
        rgb=mat['pbrMetallicRoughness'].get('baseColorFactor',[1]*4)
        out.write(struct.pack('<iiii',*(round(255*t**(1/2.2)) for t in rgb[:3]),len(ix)))
        out.write(struct.pack('<%di'%len(ix),*ix))
print('walker',len(uv),[len(i)//3 for i in indices])
