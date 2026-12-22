from pathlib import Path
import json, struct
root=Path(__file__).resolve().parents[1]
proj=json.loads((root/'Minus37.uproject').read_text())
assert proj['EngineAssociation']=='5.9'
assert proj['Modules'][0]['Name']=='Minus37'
with (root/'Content/Runtime/walk.m37').open('rb') as f:
 def read(fmt):
  return struct.unpack('<'+fmt, f.read(struct.calcsize('<'+fmt)))
 frames,n,k=read('iii')
 assert (frames,n,k)==(16,11008,18)
 count=0
 for i in range(k):
  r,g,b,l=read('iiii')
  assert 0<l<=51000 and l%3==0
  ix=read(f'{l}i')
  assert min(ix)>=0 and max(ix)<n
  count+=l//3
 poses=set()
 for _ in range(frames):
  v=read(f'{n*3}h')
  assert 1700<max(v[2::3])<2200
  poses.add(v)
 assert len(poses)==16 and not f.read(1)
print(f'PASS: {count} triangles, {len(poses)} poses, {k} materials')
runtime=root/'Content/Runtime'
for symbol in ('cold','infection','hunger'):
 assert (root/'Content'/'Minus37'/'UI'/'Frostline'/'Textures'/(symbol+'.uasset')).is_file()
print('PASS: Frostline status textures')
for name,height in [('Survivor',640),('Infected',853),('Rimewalker',853)]:
 data=(runtime/(name+'.png')).read_bytes()
 assert data[:8]==bytes.fromhex('89504e470d0a1a0a')
 assert struct.unpack_from('>II',data,16)==(1280,height), 'Turnaround UV layout changed'
print('PASS: survivor, infected and rimewalker texture dimensions')
for name in ['Hide','Walnut','Parker','Snowpack','Brick','Twill','Walker','Road']:
 data=(runtime/(name+'.png')).read_bytes()
 assert data.startswith(b'\x89PNG\r\n\x1a\n') and min(struct.unpack_from('>II',data,16))>=(512 if name=='Walker' else 1024)
house=(runtime/'abandoned.m37').read_bytes()
assert len(house)==12234*3*32
for x,y,z,nx,ny,nz,u,v in struct.iter_unpack('<8f',house):
 assert max(abs(x),abs(y),abs(z))<1800 and .99<nx*nx+ny*ny+nz*nz<1.01
 assert -.001<=u<=1.001 and -.001<=v<=1.001
for name in ['Abandoned','AbHouse_Base_Color','AbHouse_Roughness','AbHouse_Normal','AbHouse_Metallic','AbHouse_AmbientOcclusion']:
 assert (root/'Content'/'Winter'/(name+'.uasset')).stat().st_size>1000
print('PASS: 12234 house triangles, normals, UVs and 5 material maps')
with (runtime/'walker.uv').open('rb') as f:
 uv=read('ff'*n)
 assert all(abs(v)<100 for v in uv)
 mapped=0
 for _ in range(6):
  r,g,b,l=read('iiii')
  assert 0<l<=count*3 and l%3==0
  indices=read('i'*l)
  assert min(indices)>=0 and max(indices)<n
  mapped+=l//3
 assert not f.read(1) and mapped==count
print(f'PASS: 8 maps, {n} UV pairs, {mapped} triangles in 6 source materials')
gear=root/'Content'/'Winter'/'Gear'
for kind in ('Leather','Steel','Canvas','Oak'):
 for asset in ('M_'+kind,kind+'Masks',kind+'Normal'):
  assert (gear/(asset+'.uasset')).stat().st_size>1000,asset
print('PASS: 4 first-person materials and 8 gear texture assets present')

for name in ('Cold','Health_fill','Health_track','Health_low','Round_full','Round_empty'):
 data=(runtime/'HUD'/(name+'.png')).read_bytes()
 assert data.startswith(b'\x89PNG\r\n\x1a\n'), name
 w,h=struct.unpack_from('>II',data,16)
 assert w>0 and h>0 and data[25]==6, name
print('PASS: 6 RGBA HUD textures')

# Numeric face is bundled locally and must remain a real TrueType file.
font=(runtime/'HUD/Gauge.ttf').read_bytes()
assert font.startswith(b'\x00\x01\x00\x00')
tables={tag:(offset,size) for tag,_,offset,size in
        (struct.unpack_from('>4sIII',font,12+16*i) for i in range(struct.unpack_from('>H',font,4)[0]))}
assert all(offset+size<=len(font) for offset,size in tables.values())
assert {'cmap','glyf','hmtx','maxp'} <= {t.decode('ascii') for t in tables}
assert struct.unpack_from('>H',font,tables[b'maxp'][0]+4)[0]==16
print('PASS: Gauge face with ten numerals, MINUS and .notdef')
menu=runtime/'Menu'
assert (menu/'Checkpoint.png').read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
pcm=(menu/'Minus37OST.pcm').stat().st_size
assert pcm % 4 == 0 and 64 < pcm / (44100*4) < 65
print('PASS: title backdrop and 44.1 kHz stereo OST')
for name in ('Focus','Open','Back','Start'):
 audio=(menu/(name+'.pcm')).read_bytes()
 assert 0<len(audio)<88200 and len(audio)%2==0 and any(audio),name
for name in ('GolosText','IBMPlexMono-Regular','RussoOne-Regular'):
 assert (menu/(name+'.ttf')).read_bytes()[:4]==b'\x00\x01\x00\x00'
 assert (menu/(name.split('-')[0]+'-OFL.txt')).is_file()
assert (menu/'DossierAtlas.jpg').read_bytes()[:2]==b'\xff\xd8'
print('PASS: menu sounds, font faces, licenses and dossier atlas')
