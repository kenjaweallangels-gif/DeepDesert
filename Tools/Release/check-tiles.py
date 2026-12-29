"""Compare the split subsidence grid to the original topology. No UE needed."""
import numpy as np
from pathlib import Path
src=(Path(__file__).resolve().parents[2]/'Source/DeepDesert/Breach.inl').read_text()
assert 'W=321,H=401,sx=64,sy=80' in src and 'm-sx-2,m-1,m,m-sx-2,m,m-sx-1' in src
assert 'cover||j<=252||j>308' in src
w=321;h=401
for covered in [False,True]:
 grid=np.arange(w*h).reshape(h,w)
 edges=grid[1:,1:]
 if not covered:edges=edges[(np.arange(1,h)<=252)|(np.arange(1,h)>308)]
 def faces(k,width):
  return np.stack((k-width-1,k-1,k,k-width-1,k,k-width),axis=-1).reshape(-1,6)
 reference=faces(edges,w)
 regions=[]
 for y in range(0,h-1,80):
  for x in range(0,w-1,64):
   tile=grid[y:y+81,x:x+65]
   local=np.arange(tile.size).reshape(tile.shape)[1:,1:]
   if not covered:
    rows=y+np.arange(1,81)
    local=local[(rows<=252)|(rows>308)]
   regions.append(tile.flatten()[faces(local,65)])
 got=np.concatenate(regions)
 got=got[np.argsort(got[:,2])]
 assert np.array_equal(got,reference)
 print('cover',covered,'triangles',len(got)*2,'identical coordinates, indices and winding')
