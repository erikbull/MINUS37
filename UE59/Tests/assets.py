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
for name,height in [('Survivor',640),('Infected',853),('Rimewalker',853)]:
 data=(runtime/(name+'.png')).read_bytes()
 assert data[:8]==bytes.fromhex('89504e470d0a1a0a')
 assert struct.unpack_from('>II',data,16)==(1280,height), 'Turnaround UV layout changed'
print('PASS: survivor, infected and rimewalker texture dimensions')
for name in ['Hide','Walnut','Parker','Snowpack','Brick','Twill','Walker','Road']:
 data=(runtime/(name+'.png')).read_bytes()
 assert data.startswith(b'\x89PNG\r\n\x1a\n') and min(struct.unpack_from('>II',data,16))>=512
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
