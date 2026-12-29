"""Validate the exact packed surfaces that UE and the contact solver load."""
from pathlib import Path
import numpy as np
from struct import unpack
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
with open(Path(__file__).resolve().parents[1]/'Content/Spall35.bin','rb') as f:
 magic,n=unpack('<4sI',f.read(8))
 assert magic==b'SPL5' and n==77
 f.seek(257*175*137,1)
 volume=0
 for i in range(n):
  nv,ni,*data=unpack('<2I9f',f.read(44))
  key=np.fromfile(f,'<f4',26*3).reshape(-1,3)
  points=np.fromfile(f,'<f4',nv*6).reshape(-1,6)
  assert np.all(np.isfinite(points))
  v=points[:,:3].astype(float)
  tri=np.fromfile(f,'<u4',ni).reshape(-1,3)
  assert tri.max()<nv and np.allclose(np.linalg.norm(points[:,3:],axis=1),1,atol=.01)
  assert all(np.any(np.all(v==p,axis=1)) for p in key)
  a=tri.ravel().astype(np.int64)
  b=np.roll(tri,1,1).ravel().astype(np.int64)
  assert np.array_equal(np.sort(a*nv+b),np.sort(b*nv+a)) and len(np.unique(a*nv+b))==ni,i
  matrix=coo_matrix((np.ones(len(a)),(a,b)),shape=(nv,nv))
  assert connected_components(matrix,directed=False,return_labels=False)==1,i
  t=v[tri]
  signed=np.sum(t[:,0]*np.cross(t[:,1],t[:,2]),axis=1)/6.
  assert abs(abs(signed.sum())/data[4]-1)<.00001
  assert np.linalg.norm((signed[:,None]*t.sum(axis=1)).sum(axis=0)/signed.sum()/4)<.001
  volume+=abs(signed.sum())
 assert not f.read(1)
 print(n,'closed, connected solids, probes and centres verified. Volume %.3f L, mass %.3f kg at 2240 kg/m³'%(volume*.001,volume*.00224))
