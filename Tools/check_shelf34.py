"""Wind, contact, reset, camera clearance and movement checks on real UE logs."""
from pathlib import Path
import re,sys
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'shelf34.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
assert 'Fatal error:' not in s and 'Failed to compile Material' not in s and 'LogTemp: Error:' not in s
rock=rows('SHELF vertices=')[0]
assert rock['faces']>800000 and rock['vertices']>300000 and rock['lag']>500
data=rows('SHELF t=')
assert data and 'SHELF entry' in s
low=lambda k:min(q[k] for q in data)
high=lambda k:max(q[k] for q in data)
print(src.name,rock,len(data),'samples')
print('maxima',dict((k,high(k)) for k in ('steps','wind','moved','bare','buried','cut','drift','blocked')))
print('clearance',low('camera'),low('arch'),'x',low('x'),high('x'),'residual',max(abs(v['error']) for v in data))
assert len(data)>48 and high('wind')>15 and high('moved')>.7
assert high('bare')>8 and high('drift')>3 and high('cut')>2
assert max(abs(v['error']) for v in data)<1.e-7 and high('blocked')==0
assert low('camera')>10 and low('arch')>10 and high('steps')>=8
assert not data[-1]['wind'] and not data[0]['moved']
if keyboard:
 assert s.count('SHELF entry')==2 and 'CRESCENT gust=1' in s and 'CRESCENT gust=0' in s
 assert 'GUIDE open=1' in s and 'WINDOW entry' in s
 assert data[-1]['steps']==data[-1]['moved']==data[-1]['cut']==data[-1]['drift']==0
 assert rows('CONTROL t=')[-1]['pos']==1370
else:
 assert len(data)>=200 and len(list(Path('Saved/Shelf34').glob('f*.jpg')))==1260
 assert data[-1]['steps']>=16 and data[-1]['x']>342 and data[-1]['bare']>=20
 assert all(a['moved']<=b['moved'] for a,b in zip(data,data[1:]))
print('settled',int(high('settled')),'max drop cm',high('drop'))
assert data[0]['drop']==0 and high('settled')>10 and 1.<high('drop')<21.
if keyboard:
 assert not data[-1]['settled'] and not data[-1]['drop']
else:
 assert all(a['drop']<=b['drop'] for a,b in zip(data,data[1:]))
