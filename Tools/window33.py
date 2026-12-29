"""Generate the arch, occlusion and collision from one isosurface.
Requires numpy, scipy and scikit-image 0.23.2. No external geometry.
XYZ in metres from the base of the cliff. Field negative inside rock.
"""
from pathlib import Path
import numpy as np
from scipy.ndimage import map_coordinates, gaussian_filter, label, binary_dilation
from skimage.measure import marching_cubes
from struct import pack
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
root=Path(__file__).resolve().parents[1]
rng=np.random.default_rng(4137)
pitch=.125
shape=(177,449,233)
origin=np.array([-11.,-28.,-5.],np.float32)
field=np.empty(shape,np.float32)
def smin(a,b,r):
 return np.minimum(a,b)-.25/r*np.maximum(r-np.abs(a-b),0)**2
def shape_field(x,y,z):
 dip=z+.073*y-.14*x+.24*np.sin(.62*y+.18*x)
 u=x-.31*np.sin(y*.75)-.13*y+.049*z
 t=y+.44*np.sin(.53*x+.34*z)
 ledge=.19*np.sin(3.44*dip+.47*np.sin(dip))+.069*np.sin(9.93*dip+.79)+.047*np.sin(19.03*dip)
 size=.63*np.cos(dip*.79)+.24*np.cos(1.71*dip+1.12)
 erode=(.93*np.exp(-((dip-2.1)*.52)**2)+.32*np.cos(.79*x+.83*y))*np.exp(-.002*dip**2)
 def monolith(cx,cy,dx,dy,height,slant):
  p=u-cx+slant*z
  v=t-cy-.031*z
  wx=np.abs(p)-dx+.077*z+erode
  wy=np.abs(v)-dy+.032*z
  roof=z-height+.16*(t-cy)+.084*x
  return -smin(smin(-wx,-wy,1.63),-roof,1.21)
 outer=monolith(0.,-.1,4.03,13.2,13.1,.035)
 for a in [(.2,8.5,4.98,5.3,16.3,-.037),(-1.3,-10.7,4.3,4.8,18.3,.01),
           (.5,-16.3,3.8,6.1,12.7,-.031),(2.3,-18.7,3.2,5.3,8.,-.02),
           (-2.4,14.8,3.6,4.2,11.,.039),(-.7,17.4,3.9,5.2,6.9,-.08),
           (2.35,12.7,3.6,3.1,8.3,.02),(-3.2,-8.6,3.1,2.4,7.1,-.04)]:
  outer=smin(outer,monolith(*a),.56)
 # Carve an asymmetric vaulted opening. The hard band above it persists.
 sy=t-.53*np.sin(.41*dip)+.37-.087*x
 cut=(np.hypot(sy*1.04,np.maximum(0,z-2.52+.16*sy)*.87)-5.46-.61*np.sin(.48*z)-.055*x*x)
 wall=-smin(-outer,cut,1.32)
 relief=.21*np.sin(.93*u+1.59*y+.24*z)+.27*np.cos(1.41*x-.66*y-.08*z)
 wall+=ledge+.22*size+relief*.87
 for f,tilt,freq in [(t+.31*x,.113,2.83),(x-.34*t,-.12,3.42),(.4*t+x,.041,1.64)]:
  # Narrow fractures shared across several beds
  d=np.abs(np.sin((f+z*tilt+.083*np.sin(f*2.7))*np.pi/freq))
  wall+=(.36+.14*np.sin(f*.94))*(np.maximum(0,1.-d*3.4)**1.43)
 # Fluted niches on the abraded faces.
 cells=np.cos(2.23*dip+1.71*np.sin(.89*t)+.32*np.sin(3.71*x))+np.sin(2.83*t+.48*dip)+np.cos(3.21*x+.32*t)
 return wall+.41*np.maximum(0,cells-1.42)**1.44
X,Y,Z=[np.arange(s,dtype='f')*pitch+k for s,k in zip(shape,origin)]
for i in range(0,len(X),7):
 x,y,z=X[i:i+7,None,None],Y[None,:,None],Z[None,None,:]
 field[i:i+7]=shape_field(x,y,z)
for scale,amp in [((17.,19.,14.),.44),((7.,8.,5.2),.19),((2.3,2.8,1.51),.093),((.74,.81,.65),.034)]:
 rough=gaussian_filter(rng.standard_normal(shape,dtype=np.float32),scale)
 field+=amp*rough/rough.std()
del rough
# Thin spurs fail under their own weight. Strip the unsupported cores
# before extracting the render mesh AND the flight / walking field.
groups,count=label(field<-.195)
main=np.argmax(np.bincount(groups[:,:,0].ravel())[1:])+1
core=groups==main
del groups
support=binary_dilation(core,iterations=4)
field[~support]=np.maximum(field[~support],.14)
del core,support
groups,count=label(field<0)
main=np.argmax(np.bincount(groups[:,:,0].ravel())[1:])+1
floating=(groups>0)&(groups!=main)
print('removed unsupported',floating.sum(),'samples from',count,'regions')
field[floating]=.12
del floating,groups
assert label(field<0)[1]==1
assert all(np.min(face)>0 for face in [field[0],field[-1],field[:,0],field[:,-1],field[:,:,-1]])
p,f,n,_=marching_cubes(field,level=0.,allow_degenerate=False)
# Separate air pockets can leave invisible internal faces. Keep the
# exterior connected shell only, without modifying surviving vertices.
graph=coo_matrix((np.ones(f.size,dtype=np.uint8),(f.ravel(),np.roll(f,1,axis=1).ravel())),shape=(len(p),len(p)))
components,part=connected_components(graph,directed=False)
keep=part==np.argmax(np.bincount(part))
f=(np.cumsum(keep)-1)[f[keep[f[:,0]]]]
p,n=p[keep],n[keep]
print('shells',components,'retained',keep.sum(),'of',len(keep),flush=True)
del graph,part,keep
# Orient for UE front-face conventions. Positive distances are air.
def sample(pos):return map_coordinates(field,pos.T,order=1,mode='nearest')
if np.mean(sample(p+n)-sample(p-n))<0:n=-n
forward=(np.cross(p[f[:,1]]-p[f[:,0]],p[f[:,2]]-p[f[:,0]])*n[f].mean(axis=1)).sum(axis=1)
if np.mean(forward)>0:f=f[:,::-1]
ao=np.zeros(len(p),dtype='f')
for d,w in [(1.8,.22),(4.,.23),(11.,.25),(24.,.18),(53.,.12)]:
 ao+=w*np.clip((sample(p+d*n)/(pitch*d)+.09),.0,1.)
col=np.clip(.39+.61*ao,0,1)
p=origin+p*pitch
v=np.column_stack([p*100,n,col]).astype('<f4')
collision=np.clip(np.rint(field[::2,::2,::2]*100),-32767,32767).astype('<i2')
# Validate clear centre aisle and choose a continuous ceiling vent.
assert np.min(field[:,220:228,20:43])>1
vent=1.6
heights=Z[field[len(X)//2,int(round((28+vent)/pitch))]<0]
assert len(heights)>3 and 5<heights[0]<14
path=root/'Content'/'Window33.bin'
with path.open('wb') as out:
 out.write(pack('<4s5If',b'ARC3',len(p),f.size,*collision.shape,heights[0]*100+12))
 v.tofile(out);np.ascontiguousarray(f,dtype='<i4').tofile(out);collision.tofile(out)
print('Mesh',len(p),len(f),'bounds',p.min(0),p.max(0),'vent',heights[0],'distance field',collision.shape,flush=True)
