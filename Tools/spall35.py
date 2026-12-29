"""Detach a fitted sandstone skin from the actual west face. Units in cm."""
import numpy as np
from pathlib import Path
from scipy.spatial import cKDTree
from scipy.ndimage import distance_transform_edt, minimum_filter, gaussian_filter
from struct import pack,unpack
from skimage.measure import marching_cubes
root=Path(__file__).resolve().parents[1]
rng=np.random.default_rng(4335)
with (root/'Content/Shelf34.bin').open('rb') as f:
 s,n,i,x,y=unpack('<4s4I',f.read(20));assert s==b'SHF4'
 v=np.fromfile(f,'<f4',n*8).reshape(n,8)
# Sample distance and sign only near the surface. The normal comes from
# the same high resolution shell as the visible cliff.
p=v[:,:3]
m=(abs(p[:,0])<422)&(abs(p[:,1])<294)&(p[:,2]>-126)
p=p[m];norm=v[m,3:6]
origin=np.array([-384,-256,-84],dtype='f')
shape=(257,175,137)
q=np.round((p-origin)/3).astype(int)
near=np.ones(shape,dtype=bool)
near[tuple(q[((q>=0)&(q<shape)).all(axis=1)].T)]=False
ij=np.argwhere(distance_transform_edt(near)<=11.3)
grid=np.full(shape,127,dtype='i1')
tree=cKDTree(p)
for j in range(0,len(ij),72000):
 k=ij[j:j+72000];xyz=k*3.+origin
 d,idx=tree.query(xyz,workers=4)
 dot=((xyz-p[idx])*norm[idx]).sum(1)
 d=np.where(d<3.6,dot,np.copysign(d,dot))
 grid[tuple(k.T)]=np.clip(np.rint(d*4),-127,127).astype('i1')
print('sampled',len(ij),'wall distances',flush=True)
# Front surface, including small recesses and a narrow overlap at the joints.
xs=np.arange(-200,105,dtype='f');zs=np.arange(62,282,dtype='f')
front=np.full((len(xs),len(zs)),230,dtype='f')
m=(p[:,0]>=-200)&(p[:,0]<104)&(p[:,1]>53)&(p[:,2]>=62)&(p[:,2]<281)
np.minimum.at(front,tuple(np.round(p[m][:,[0,2]]+[200,-62]).astype(int).T),p[m,1])
front=gaussian_filter(minimum_filter(front,size=5),1.)
# Vertical joint families intersect the inclined weak beds.
seed=[]
for j in range(7):
 for i in range(11):
  seed.append([-150+i*20+rng.uniform(-9.,9.),115+j*17+rng.uniform(-7.3,7.3)])
seed=np.array(seed)
pieces=[]
for num,(px,pz) in enumerate(seed):
 x=np.arange(px-36,px+37,1.05,dtype='f')
 z=np.arange(pz+.147*px-36,pz+.147*px+37,1.05,dtype='f')
 a=x[:,None];b=z[None,:]
 fx=a+1.35*np.sin(b*.22)+.45*np.cos(a*.34+.21*b)
 fz=b-.147*a+2.7*np.sin(a*.057)+.42*np.sin(a*.44+b*.37)
 # Worn edges follow crooked partings. The weathered skin thins near the rim.
 rim=np.maximum.reduce(np.broadcast_arrays(fx-58+4.4*np.sin(.126*b)+.038*np.maximum(0.,abs(fz-165)-28)**2*.23,
                  -159-fx+6.*np.cos(.107*b)+.027*np.maximum(0.,abs(fz-162)-28)**2*.33,
                  fz-225+4.*np.sin(.14*a)+.006*np.maximum(0.,abs(fx+40)-61)**2,
                  104-fz+6.6*np.cos(.091*a)+.004*np.maximum(0.,abs(fx+50)-65)**2))
 d=rim
 for u,w in seed:
  r=np.hypot(u-px,w-pz)
  if not 0<r<95:continue
  d=np.maximum(d,((fx-.5*(u+px))*(u-px)+(fz-.5*(w+pz))*(w-pz))/r)
 contact=front[np.clip(np.rint(a+200).astype(int),0,len(xs)-1),np.clip(np.rint(b-62).astype(int),0,len(zs)-1)]
 thick=11.+2.7*np.cos(.24*fz+.5*np.cos(fx*.15))+2.6*np.sin(.052*fx+.035*b)+1.4*np.sin(.29*fx+.13*b)
 thick*=.31+.69*np.clip(-rim/17,0,1)
 back=contact+1.6
 face=np.minimum(gaussian_filter(contact,3.8),contact+1.3)-thick
 y=np.arange(np.min(face)-5,np.max(back)+6,1.05,dtype='f')
 shell=np.maximum(face[:,:,None]-y,y-back[:,:,None])
 side=d[:,:,None]+.072
 scalar=np.maximum(shell,side)
 scalar+=np.maximum(0.,1.04-np.abs(shell-side))**2/4.16
 scalar+=rng.normal(0,.108,scalar.shape).astype('f')
 # Discard stray islands cut off by a notch, before computing mass or supports.
 from scipy.ndimage import label
 labels,count=label(scalar<0.)
 if count>1:scalar[(labels>0)&(labels!=np.bincount(labels.ravel())[1:].argmax()+1)]=.02
 if scalar.min()>-.9:continue
 assert min(np.min(s) for s in (scalar[0],scalar[-1],scalar[:,0],scalar[:,-1]))>0
 points,tri,ns,_=marching_cubes(scalar,level=0.,allow_degenerate=False)
 points=points[:,[0,2,1]]*1.05+np.array([x[0],y[0],z[0]],'f')
 ns=-ns[:,[0,2,1]]
 if np.mean(np.sum((points-points.mean(0))*ns,axis=1))<0:ns=-ns
 orient=np.cross(points[tri[:,1]]-points[tri[:,0]],points[tri[:,2]]-points[tri[:,0]])
 if ((orient*ns[tri].mean(axis=1)).sum(1)).mean()>0:tri=tri[:,::-1]
 # Centre of mass and volume by signed tetrahedra about an interior reference.
 ref=points.mean(0)
 t=points[tri]-ref
 dv=(t[:,0]*np.cross(t[:,1],t[:,2])).sum(axis=1)/6.
 center=ref+(dv[:,None]*t.sum(axis=1)).sum(0)/(4.*dv.sum())
 volume=abs(dv.sum())
 local=points-center
 if volume<72:continue
 extent=np.max(np.linalg.norm(local,axis=1))
 probes=[]
 for k in range(26):
  direction=np.array([np.sqrt(1-(1-(2*k+1)/26)**2)*np.cos(2.4*k),np.sqrt(1-(1-(2*k+1)/26)**2)*np.sin(2.4*k),1-(2*k+1)/26])
  probes.append(local[np.argmax(local@direction)])
 # Failure starts at the toe and runs up one joint at a time.
 group=min(3,int((px+160)/55))
 delay=[0.,3.85,7.85,12.25][group]+(pz-110)*.012+rng.uniform(.09,.49)
 speed=rng.uniform(48,103)
 meta=[*center,extent,volume,delay,rng.uniform(-39,38),-speed,rng.uniform(0,20)]
 pieces.append((meta,np.array(probes,'<f4'),np.column_stack([local,ns]).astype('<f4'),np.ascontiguousarray(tri,dtype='<i4')))
assert len(pieces)>60
with (root/'Content/Spall35.bin').open('wb') as out:
 out.write(pack('<4sI',b'SPL5',len(pieces)));grid.tofile(out)
 for meta,key,v,t in pieces:
  out.write(pack('<2I9f',len(v),t.size,*meta));key.tofile(out);v.tofile(out);t.tofile(out)
print('fitted',len(pieces),'pieces',sum(len(q[2]) for q in pieces),'vertices,',sum(len(q[3]) for q in pieces),'triangles')
print('total mass kg at 2240 kg/m3',sum(q[0][4] for q in pieces)*.00224,'bounds',np.min([q[0][:3] for q in pieces],axis=0),np.max([q[0][:3] for q in pieces],axis=0))
