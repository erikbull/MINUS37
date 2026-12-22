from pathlib import Path
import array,json
root=Path(__file__).resolve().parents[1]/'Content'
data=root/'Runtime'
q=array.array('H',(data/'Powers.r16').read_bytes())
meta=json.loads((data/'Powers.json').read_text())
assert len(q)==4033**2 and min(q)==0 and max(q)==65535
assert 20000<=meta['range_cm']<=35000 and 4000<=meta['length_m']<=6000
def height(x,y):
 return q[round(2016+y*1.008)*4033+round(2016+x*1.008)]*meta['range_cm']/65535+100*meta['min']
for x in range(-60,121,5):
 for y in range(-60,61,5):assert abs(height(x,y))<1
assert height(-165,0)<-450
assert height(-130,0)>-15
zones=(data/'Zones.bin').read_bytes()
assert [zones.count(i) for i in range(7)]==[94000,8000,8000,10000,5000,15000,20000]
assert (root/'Oregon/Timber.umap').is_file()
assert len(list((root/'__ExternalActors__/Oregon/Timber').rglob('*.uasset')))>=64
print('PASS: Timber range, area quotas, town grade, channel, bridge approach and external packages')
