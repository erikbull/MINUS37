"""Rebuild seamless surfaces and preserve the original zombie GLB's UV layout."""
from pathlib import Path
import math, struct, random, json, zlib
root=Path(__file__).resolve().parents[1]
dst=root/'Content/Runtime'
N=1024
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
layers=[noise(i) for i in (4,13,45,220)]
maps={k:bytearray() for k in ('Hide','Walnut','Parker','Snowpack','Brick','Twill','Road')}
s=math.sin
for y in range(N):
    for buf in maps.values():buf.append(0)
    for x in range(N):
        a,b,c,d=[f(x,y) for f in layers]
        g=rng.uniform(-1,1)
        def pixel(k,v):
            maps[k].extend([int(max(20,min(255,v)))]*3)
        w=y*math.tau/32+10*a+2.6*b+.45*c
        pixel('Walnut',181+29*a+15*b+13*s(w)+14*s(w*3)+8*s(w*11)+11*g)
        pixel('Parker',210+17*a+12*b+14*g+8*s(2*math.pi*y/4)+28*(rng.random()<.006))
        pixel('Hide',195+19*a+15*b+14*c+18*d+14*g-65*max(0,1-abs(d)*9))
        pixel('Twill',202+22*s((x+y)*math.pi/2)+14*s((x-y)*math.pi/2)+20*g+14*b)
        pixel('Snowpack',221+18*a+18*b+14*c+8*d+13*g-30*max(0,s(x*math.pi/64+2*a+b))**6)
        # UVs on the cube's upper face. Fade tracks into granular snow.
        dist=abs(abs(y*.5-N/4+6*s(x*math.tau/N)+2*b)-64+2*d)
        wear=max(0,1-dist/19)**.65
        edge=max(0,1-abs(dist-17)/8)
        pixel('Road',212+23*a+19*b+16*c+12*d+17*g+24*edge-wear*(61+19*b+19*s((x+abs(y-512))*math.pi/8)))
        row=y//64;col=(x+64*(row%2))%N
        mortar=min(y%64,63-y%64,col%128,127-col%128)
        rim=max(0,1-abs(mortar-5)/2)
        pixel('Brick',(116 if mortar<3+c+2*d else 207+24*s(17*row+39*(col//128)))+15*a+15*b+17*c+19*d+16*g+18*rim)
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
