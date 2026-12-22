"""Planning raster, 10 m cells, row 0 north. Quotas in hectares."""
import sys
sys.path.insert(0,'Intermediate/geo')
import numpy as np
from pathlib import Path
out=Path('Content/Runtime')
y,x=np.mgrid[-1995:2000:10,-1995:2000:10]
s=np.clip((abs(y)-40)/280,0,1)
river=-165+s*s*(3-2*s)*(124*np.sin(y/233)+57*np.sin(y/96)+21*np.sin(y/47))
warp=45*np.sin(x/110+y/180)+25*np.sin(y/58-x/47)
east=x+warp;south=y-23*np.cos(x/53)
h=np.fromfile(out/'Powers.r16',dtype='<u2').reshape(4033,4033)[np.rint((y+2000)*1.008).astype(int),np.rint((x+2000)*1.008).astype(int)]/65535
z=np.zeros(x.shape,dtype='u1')
def assign(i,ha,cost):
 ids=np.argsort(np.where(z,np.inf,cost),axis=None)[:100*ha]
 z.flat[ids]=i
assign(1,80,abs(x-river)/(1+.16*np.sin(y/115)))
assign(2,80,np.minimum.reduce([abs(y),abs(x-np.clip((abs(y)-80)/580,0,1)*57*np.sin(y/220)),abs(y+1100),abs(x-900+warp)]))
assign(3,100,np.maximum(abs(east-910)*.93,abs(south+1140))+h*400)
assign(4,50,np.hypot(east*1.35,south-1250)+h*400)
assign(5,150,np.hypot(east-115,south*.88)+h*700)
assign(6,200,np.hypot(east-100,south*.84)+h*1900)
assert list(np.bincount(z.ravel()))==[94000,8000,8000,10000,5000,15000,20000]
z.tofile(out/'Zones.bin')
print(np.bincount(z.ravel()))
