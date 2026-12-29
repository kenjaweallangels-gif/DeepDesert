"""Wind transport regression using actual engine telemetry and rendered frames."""
from pathlib import Path
import re,sys
live=len(sys.argv)>1
src=Path(sys.argv[1] if live else 'drift36.log')
s=src.read_text(errors='replace')
data=[{k:float(v) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)} for q in s.splitlines() if 'DRIFT t=' in q and ' eye=' in q]
assert all(token not in s for token in ['Fatal error:','Failed to compile Material','LogTemp: Error:','Ensure condition failed'])
assert len(data)>100
def peak(k):return max(r[k] for r in data)
def bottom(k):return min(r[k] for r in data)
print(src.name,len(data),'samples')
print('peaks',dict((k,peak(k)) for k in ('low','boots','rest','wind','cells','lee','stops','hops','under','tail','edge','creep','veil')))
print('clearance',bottom('eye'),bottom('room'),'sand residual',max(abs(r['err']) for r in data))
assert peak('rest')==77 and peak('boots')>=4
assert peak('wind')>15 and not data[-1]['wind']
assert peak('cells')>180 and peak('lee')>180 and peak('stops')>=1000
assert peak('hops')>50000 and peak('under')==0 and peak('tail')>.0001 and peak('edge')>.0001
assert peak('veil')>60 and peak('creep')>0 and max(abs(r['err']) for r in data)<1.e-7
assert bottom('eye')>12 and bottom('room')>6
if live:
 assert s.count('SHELF entry')==2 and s.count('SPALL start')==1
 assert 'CRESCENT gust=1' in s and 'CRESCENT gust=0' in s and 'GUIDE open=1' in s
 assert s.count('DRIFT inspect=1')==1 and s.count('DRIFT inspect=0')==1
 assert any(r['low']==1 and r['eye']<50 for r in data)
 assert any(r['low']==0 and r['eye']>170 and r['hops']>100 for r in data)
 assert data[-1]['hops']==data[-1]['wind']==data[-1]['rest']==data[-1]['low']==0
 assert 'pos=1370,' in [l for l in s.splitlines() if 'CONTROL t=' in l][-1]
else:
 import numpy as np, cv2
 assert len(data)>=200 and len(list(Path('Saved/Drift36').glob('f*.jpg')))==1260
 assert 'DRIFT preroll rest=77' in s and data[-1]['veil']==0
 before=next(r for r in data if r['t']>=8.8)
 after=next(r for r in data if r['t']>=32.8)
 print('lee at x=-37.5 y=9.4 cm',before['z'],after['z'],'change',round(after['z']-before['z'],4))
 assert after['z']-before['z']>.5
 assert max(abs(after[k]-before[k]) for k in ('x','y'))<.01
 a,b=[cv2.imread('Saved/Drift36/f%05d.jpg'%i,0) for i in [264,984]]
 delta=cv2.absdiff(a,b)
 print('pixel change >12',round(float((delta>12).mean()),4),'mean',round(float(delta.mean()),2))
 assert (delta>12).mean()>.01
