"""Concretions, tilted sandstone and lag at the west foot of the arch.
Grid axes are Y X Z. Lengths in metres until file export. No source artwork."""
from pathlib import Path
import numpy as np,sys,os
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.ndimage import (map_coordinates, gaussian_filter, label, distance_transform_edt,
                           maximum_filter, binary_dilation)
from skimage.measure import marching_cubes
from struct import pack
root=Path(__file__).resolve().parents[1]
rng=np.random.default_rng(411760)
rand=rng.uniform
step=1/32
X=np.arange(-320,321,dtype='f')*step
Y=np.arange(-128,129,dtype='f')*step
Z=np.arange(-64,125,dtype='f')*step
ground=np.fromfile(sys.argv[1],'<f4').reshape(len(Y),len(X))*.01
field=np.full((*ground.shape,len(Z)),3.,dtype='f')
def smooth(a,b,k):
 return np.maximum(a,b)+np.maximum(k-np.abs(a-b),0)**2/(4*k)
def stone(x,y,a,b,h,az,tilt,age):
 # Sliced by two conjugate joint sets. Ledges weather faster in soft layers.
 base=ground[round(y*32)+128,round(x*32)+320]
 r=np.hypot(a,b)*1.32+.22
 i,j,k=[slice(*np.searchsorted(v,(lo,hi))) for v,lo,hi in
   [(X,x-r,x+r),(Y,y-r,y+r),(Z,base-h*.68-.42,base+h*1.35+.47)]]
 dx=X[None,i,None]-x;dy=Y[j,None,None]-y;z=Z[None,None,k]-base
 u=dx*np.cos(az)+dy*np.sin(az)
 v=dy*np.cos(az)-dx*np.sin(az)
 dip=z+tilt*u+.13*v+.063*a*np.sin(3.2*v+.53*u)
 w=min(.13,a*.23,h*.28)
 crags=w*(.36*np.sin(14*dip+age)+.14*np.sin(37*dip)+.38*np.sin(5.1*dip-.7))
 u1=u+.11*dip+.063*v
 v1=v+.041*dip
 wall=smooth(np.abs(u1)-a+.11*dip,np.abs(v1)-b+.056*dip,w*2.7)
 wall=smooth(wall,(np.abs(u1+.28*v1)+.77*np.abs(v1)-a-.33*b)*.79,w*.72)
 wall=smooth(wall,(-.74*u1+v1-.34*a-b)*.91,w*1.13)
 wall=wall+crags
 top=dip-h+.094*np.sin(2.4*u+age)*a+.043*v
 shape=smooth(smooth(wall,top,w*1.4),-z-h*.39-.094,w*1.43)
 if h>.44:
  # Undercut, weathering pits in isolated beds and long opening joints.
  shape+=.14*np.exp(-((dip-.23*h)/(.15*h))**2)*np.clip(.65+.37*np.sin(v*2.8+age),.2,1.1)
  for axis in (u+.39*v+.184*z-.22*a,v-.19*u-.16*z-.54*b):
   d=np.abs(axis+.023*np.sin(4.6*dip+1.6*v))
   shape+=.248*np.maximum(0,1.-d/.084)**1.44
  cells=np.cos(9.4*u+1.9*v)+np.cos(11.9*v+1.1*dip)+np.cos(16*dip+.9*np.sin(v*5.7))
  soft=.5+.5*np.cos(6.7*dip+.82*v+age)
  shape+=.135*np.maximum(0,cells-.84)**1.3*(.16+.84*soft)
  for sigma,amp in [((6,7,3),.038),((1.7,1.8,1.3),.016),((.6,.6,.51),.004)]:
   rough=gaussian_filter(rng.standard_normal(shape.shape,dtype='f'),sigma)
   shape+=amp*rough/rough.std()
 else:
  shape+=rng.standard_normal(shape.shape,dtype='f')*min(.0054,h*.049)
 np.minimum(field[j,i,k],shape,out=field[j,i,k])
# A winding corridor between a split slab and two spurs. Leave a traversable floor.
blocks=[(-6.34,2.29,1.14,.91,.73,-.22,.21),
 (-3.81,-2.36,1.89,1.016,1.68,.22,-.19),(-2.01,-2.68,.71,.67,.91,-.41,.2),
 (-.38,2.44,1.65,1.10,2.31,-.224,.156),(1.32,2.04,.92,.78,1.04,-.48,-.16),
 (2.66,-2.61,1.69,1.04,.85,.23,-.27),(4.33,-2.23,.84,.66,.42,-.49,-.24),
 (5.67,2.59,1.31,.84,1.47,.07,.29),(7.13,2.86,1.28,.73,.68,-.21,.26),
 (5.72,-.39,.53,.42,.71,-.19,.25),(-3.78,1.78,.44,.33,.31,.44,-.15)]
for i,q in enumerate(blocks):stone(*q,i*.73)
for n in range(310):
 x,y=rand(-8.9,8.3),rand(-3.52,3.52)
 if abs(y)<.62:continue
 a=min(abs(y)-.54,rand(.095,.46)**1.34)
 if a<.07:continue
 stone(x,y,a,a*rand(.44,.9),a*rand(.36,1.28),rand(-3,3),rand(-.4,.4),n)
# The smallest stones are sampled by only a few cells. Filter sub-voxel
# noise in the isosurface and its contact field together, before extraction.
field=gaussian_filter(np.minimum(field,.105),(.56,.56,.52))
# Remove undercut fragments whose cores are not seated below the bed.
chain,cc=label(field<-.012)
base=np.zeros(cc+1,bool)
for j in range(len(Y)):base[chain[j][Z<ground[j,:,None]-.109]]=1
base[0]=False
keep=binary_dilation(base[chain],iterations=2)
field[~keep]=np.maximum(field[~keep],.04)
del keep,chain
chain,cc=label(field<0);base=np.zeros(cc+1,bool)
for j in range(len(Y)):base[chain[j][Z<ground[j,:,None]-.109]]=1
base[0]=False
field[(chain>0)&~base[chain]]=.033
print('grounded masses',base.sum(),'detached removed',cc-base.sum(),flush=True)
del chain
assert np.min(field[[0,-1]])>0 and np.min(field[:,[0,-1]])>0
assert np.min(field[:,:,[0,-1]])>0
p,f,n,_=marching_cubes(field,level=0.,allow_degenerate=False)
def sample(q):return map_coordinates(field,q.T,order=1,mode='nearest')
if np.mean(sample(p+n)-sample(p-n))<0:n=-n
ao=np.zeros(len(p),'f')
for d,weight in [(1.97,.14),(4.41,.22),(9.,.29),(19.,.22),(35.,.13)]:
 ao+=weight*np.clip(sample(p+d*n)/(d*step)+.083,0.,1.)
grade=map_coordinates(ground,p[:,:2].T,order=1)
p=p[:,[1,0,2]]*step+np.array([-10,-4,-2],dtype='f')
n=n[:,[1,0,2]]
# Separate cavities can survive as disconnected shells after triangulation.
# Keep only connected surfaces penetrating below the maximum scour depth.
cc,part=connected_components(coo_matrix((np.ones(f.size,dtype='i1'),(f.ravel(),np.roll(f,1,axis=1).ravel())),shape=(len(p),len(p))),directed=False)
gap=np.full(cc,np.inf)
np.minimum.at(gap,part,p[:,2]-grade)
keep=gap[part]<-.104
print('mesh shells',cc,'seated',sum(gap<-.104),'removed vertices',sum(~keep))
f=(np.cumsum(keep)-1)[f[keep[f[:,0]]]]
p,n,ao,grade=p[keep],n[keep],ao[keep],grade[keep]
orient=np.cross(p[f[:,1]]-p[f[:,0]],p[f[:,2]]-p[f[:,0]])
if np.mean((orient*n[f].mean(axis=1)).sum(axis=1))>0:f=f[:,::-1]
coat=np.exp(-np.maximum(0,p[:,2]-grade)*6.)*.53
color=np.clip(.33+.67*ao,.23,1)
verts=np.column_stack([p*100,n,color,coat]).astype('<f4')
# The upper solid intersection, not the height of a triangle's bounding box.
idx=len(Z)-1-(field[:,:,::-1]<0).argmax(axis=2)
j,i=np.indices(ground.shape);idx=np.minimum(idx,len(Z)-2)
a=field[j,i,idx];b=field[j,i,idx+1]
top=np.where(a<0,Z[idx]-step*a/np.maximum(b-a,1.e-6),-10)
hard=top>ground-.032
dist,near=distance_transform_edt(~hard,return_indices=True)
dy,dx=j-near[0],i-near[1]
scale=np.clip((top-ground)[tuple(near)],.035,.85)
edge=np.exp(-dist*step/(.031+.51*scale))
# Wind striping, scour collars, lateral sand lobes, and narrow lee tails.
wake=np.zeros_like(ground)
for i in range(1,len(X)):
 wake[:,i]=np.maximum(wake[:,i-1]-.016,np.clip((top[:,i]-ground[:,i])/.36,0,1))
warp=gaussian_filter(rng.standard_normal(ground.shape),(8,19));warp/=warp.std()
phase=22*X[None,:]+2.7*Y[:,None]+1.7*warp+edge*dx*.41
sand=(.0057*(np.sin(phase)+.26*np.sin(phase*2-.5))+.005*warp)*(1-.91*wake)
sand+=scale*edge*(.16-.24*np.clip(-dx/6,0,1))+.106*wake
sand+=.023*gaussian_filter(edge,5)
fade=np.clip(np.minimum((10-np.abs(X))[None,:],(4-np.abs(Y))[:,None])/.87,0,1)
sand=gaussian_filter(sand,4.7)*fade
# Project the initial dry surface onto a sub-repose height envelope.
surface=sand+ground
for iteration in range(84):
 change=np.zeros_like(surface)
 for axis in (0,1):
  a,b=(surface,change) if axis==0 else (surface.T,change.T)
  delta=np.diff(a,axis=0)
  flow=.23*(delta-np.clip(delta,-step*.564,step*.564))
  b[:-1]+=flow;b[1:]-=flow
 surface+=change
 if np.max(np.abs(change))<1e-6:break
sand=surface-ground
sand[[0,-1]]=0;sand[:,[0,-1]]=0
# Preserve identical seam heights with the surrounding triangulated coarse bed.
metadata=np.stack([top*100,sand*100,edge,wake],axis=-1).astype('<f4')
assert np.max((top-ground)[np.abs(Y)<.30,:455])<.2
assert np.isfinite(verts).all() and np.isfinite(metadata).all()
out=Path(os.environ.get('SHELF_OUT',root/'Content'/'Shelf34.bin'))
with out.open('wb') as o:
 o.write(pack('<4s4I',b'SHF4',len(verts),f.size,len(X),len(Y)))
 verts.tofile(o);np.ascontiguousarray(f,dtype='<i4').tofile(o);metadata.tofile(o)
print('vertices',len(p),'triangles',len(f),'peak',top.max(),'footprint cells',hard.sum(),'size',out.stat().st_size)
