"""Audit the delivered triangles against the native dune height, including isolated shells."""
from pathlib import Path
import numpy as np,sys,os
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.ndimage import map_coordinates
from struct import unpack
with Path(os.environ.get('SHELF_OUT','Content/Shelf34.bin')).open('rb') as f:
 s,n,i,x,y=unpack('<4s4I',f.read(20));assert s==b'SHF4' and (x,y)==(641,257)
 v=np.fromfile(f,'<f4',n*8).reshape(n,8);t=np.fromfile(f,'<i4',i).reshape(-1,3)
 h,d,e,w=np.fromfile(f,'<f4').reshape(y,x,4).transpose(2,0,1)
assert np.isfinite(v).all() and t.min()==0 and t.max()==n-1
assert np.max(np.abs(np.linalg.norm(v[:,3:6],axis=1)-1))<.0001
a,b,c=v[t,:3].transpose(1,0,2)
areas=.5*np.linalg.norm(np.cross(b-a,c-a),axis=1)
assert np.min(areas)>0

ground=np.fromfile(sys.argv[1],'<f4').reshape(y,x)
p=v[:,:3]
z=map_coordinates(ground,[128.+p[:,1]/3.125,320.+p[:,0]/3.125],order=1)
cc,labels=connected_components(coo_matrix((np.ones(i,dtype='i1'),(t.ravel(),np.roll(t,1,axis=1).ravel())),shape=(n,n)),directed=False)
gap=np.full(cc,np.inf)
np.minimum.at(gap,labels,p[:,2]-z)
print('shells',cc,'above base',sum(gap>0),'vertices above base in isolated shells',sum(gap[labels]>0),'minimum triangle area',areas.min())
slope=max(np.max(np.abs(np.diff(ground+d,axis=k))) for k in (0,1))/3.125
print('worst axis slope',slope,'minimum root depth cm',-max(gap))
assert max(gap)<-10. and slope<.62
