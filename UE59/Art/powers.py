"""USGS 3DEP 1 arcsecond N43W125. Run from UE59. X east, Y south."""
import sys,json,hashlib
from pathlib import Path
sys.path.insert(0,'Intermediate/geo')
import numpy as np,tifffile
from scipy.ndimage import map_coordinates
src=Path('Intermediate/powers.tif')
a=tifffile.imread(src)
assert a.shape==(3612,3612)
out=Path('Content/Runtime')
v=np.linspace(-2000,2000,4033,dtype=np.float32)
def smooth(t):
 t=np.clip(t,0,1);return t*t*(3-2*t)
def river(y):
 return -165+smooth((abs(y)-40)/280)*(124*np.sin(y/233)+57*np.sin(y/96)+21*np.sin(y/47))
def half(y):return 19+4*np.sin(y/163)+11*np.exp(-((y-980)/120)**2)
height=[]
x=v[None,:]
for start in range(0,len(v),64):
 y=v[start:start+64,None]
 z=map_coordinates(a,np.broadcast_arrays(398+y/30.86,3340+x/22.69),order=3)
 z=340*np.tanh(np.maximum(z-76,0)/340)
 # Branching gullies and uneven shoulders between the 30 m DEM samples.
 warp=17*np.sin(y/36+x/89)+11*np.cos(x/27-y/45)+3*np.sin(x/8+y/9)
 margin=np.maximum(np.maximum(-x-62,x-124),abs(y)-64)
 rough=1.35*np.sin((x+warp)/23)*np.cos(y/37)+.33*np.sin(y/6+x/13)+.085*np.sin(x/2-y/3)
 z=(z+rough+3)*smooth((margin+warp*smooth(margin/70))/185)
 # industrial terrace and approach roads
 z*=smooth((np.maximum(abs(x-910)-305,abs(y+1140)-270)+warp)/380)
 z*=.16+.84*smooth((abs(x)-5)/180)
 h=half(y);d=abs(x-river(y))
 water=-4-y*.0016
 z=water-2+(z-water+2)*smooth((d-h+6)/13)
 bank=smooth((d-h-4)/(38+112*smooth((abs(y)-210)/270)))
 z=water-2+(z-water+2)*(.16+.84*bank)
 z=np.where(d<h+6,water-2+2.35*smooth((d-h+5)/11),z)
 z*=smooth(margin/25)
 for by in (0,-1100,1210):
  w=(1-smooth((abs(y-by)-6)/45))*(1-smooth((abs(x-river(by))-48)/125))*smooth((d-h)/9)
  z=z*(1-w)+(-by*.0016)*w
 height.append(z)
z=np.vstack(height)
lo=float(z.min());hi=float(z.max());r=hi-lo
q=np.rint((z-lo)*65535/r).astype('<u2')
q.tofile(out/'Powers.r16')
info=dict(min=lo,max=hi,range_cm=r*100,base_cm=(lo+r*32768/65535)*100,source_sha256=hashlib.sha256(src.read_bytes()).hexdigest(),length_m=float(np.hypot(np.diff(river(v)),4000/4032).sum()))
print(info)
(out/'Powers.json').write_text(json.dumps(info,indent=2))
assert abs(z[2016,2016])<.01
