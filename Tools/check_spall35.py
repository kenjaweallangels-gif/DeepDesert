"""Regression on the actual Spall35 camera sequence or windowed key-test log."""
from pathlib import Path
import re,sys
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'spall35.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
assert all(token not in s for token in ['Fatal error:','Failed to compile Material','LogTemp: Error:','Ensure condition failed'])
info=rows('SPALL count=')[0]
assert info['vertices']>100000 and info['faces']>240000 and info['count']==77
data=rows('SPALL t=')
assert len(data)>100
low=lambda k:min(q[k] for q in data)
high=lambda k:max(q[k] for q in data)
print(src.name,info,len(data),'samples')
print('maxima',dict((k,high(k)) for k in ('free','rest','landed','pair','rock','hits','dust','dents','peak','packed','turn','range','wind')))
print('pebbles',dict((k,high(k)) for k in ('kicked','bumps','roll','travel')))
print('clearance',low('ground'),low('clearance'),'residual',max(abs(v['error']) for v in data))
assert data[0]['free']==data[0]['hits']==0 and data[0]['clock']<0
assert high('free')==77 and high('rest')>=70 and high('landed')>45
assert high('pair')>40 and high('rock')>4 and high('dust')>10
assert high('turn')>2 and high('range')>55 and high('packed')>.002 and high('dents')>24
assert high('kicked')>15 and high('bumps')>0 and high('roll')>.5 and high('travel')>5
assert max(abs(v['error']) for v in data)<1.e-7 and low('ground')>10 and low('clearance')>6
assert high('wind')>15 and not data[-1]['wind']
if keyboard:
 assert s.count('SHELF entry')==2 and s.count('SPALL start')==1
 assert 'CRESCENT gust=1' in s and 'CRESCENT gust=0' in s and 'GUIDE open=1' in s
 assert data[-1]['free']==data[-1]['hits']==data[-1]['bumps']==data[-1]['packed']==0
 assert rows('CONTROL t=')[-1]['pos']==1370
else:
 assert len(data)>=200 and len(list(Path('Saved/Spall35').glob('f*.jpg')))==1260
 assert data[-1]['free']==77 and data[-1]['dust']==0
 assert all(a['free']<=b['free'] for a,b in zip(data,data[1:]))
 # The packed sheet detaches in four waves. Wind reactivates parts of
 # the pile after they came to rest and the final frame is stable.
 assert max(q['rest'] for q in data if q['t']<26.2)==77
 assert any(q['rest']<77 and q['wind']>15 for q in data)
 assert all(q['rest']==77 for q in data[-5:])
 previous=0
 for a,b in [(7.25,10.9),(11.1,14.8),(15.1,18.95),(19.5,22.5)]:
  last=max(q['free'] for q in data if q['t']<b)
  assert last-previous>=10 and all(q['free']<=previous for q in data if q['t']<a)
  print('release',a,b,last-previous)
  previous=last
 # Check the matching cameras on the static sides of the corridor.
 import numpy as np, cv2
 p,q=[cv2.imread('Saved/Spall35/f%05d.jpg'%i,0) for i in [48,948]]
 mask=np.full_like(p,255)
 mask[:,int(.24*p.shape[1]):int(.77*p.shape[1])]=0
 x=cv2.goodFeaturesToTrack(p,750,.02,16,mask=mask)
 y,k,t=cv2.calcOpticalFlowPyrLK(p,q,x,None)
 drift=np.linalg.norm(x[k==1]-y[k==1],axis=1)
 print('median displacement in matched background',round(float(np.median(drift)),3),'px')
 assert len(drift)>100 and np.median(drift)<.6
