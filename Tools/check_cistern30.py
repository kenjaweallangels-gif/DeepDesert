"""Verify actual water inventory, settling, actuation and controls in game."""
import re,sys
from pathlib import Path
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'cistern30.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
r=rows('WATER t=')
assert len(r)>(30 if keyboard else 200) and 'HALL entry' in s
assert 'Fatal error:' not in s and 'Failed to compile Material' not in s
a=r[-1]
for v in r:
 assert v['cam']>50 and abs(v['error'])<1.e-7 and 0<=v['opening']<=1
 assert abs(v['feed']+v['stream']+v['sump']-6.4)<2e-6
 assert abs(.295+v['sump']/12.96-v['level'])<.00001
 assert v['wave']+v['level']<.94
assert any(v['rate']>.063 and v['stream']>.013 and v['drops']>30 for v in r)
assert any(.05<v['opening']<.95 for v in r)
assert any(v['lamp'] for v in r) and any(not v['lamp'] for v in r)
assert any(v['wave']>.01 and v['energy']>.002 for v in r)
assert a['sump']>.15 and not any(a[k] for k in ('enabled','rate','stream','drops','opening'))
assert a['energy']<.00018
if keyboard:
 assert s.count('HALL entry')>=2 and 'HALL exit' in s
 assert 'HALL lamp=1' in s and 'HALL lamp=0' in s
 assert 'HALL gate=1' in s and 'HALL gate=0' in s
 first,second=s.split('HALL exit',1)
 reentry=next(v for v in second.splitlines() if 'WATER t=' in v)
 assert abs(float(re.search('sump=([0-9.]+)',reentry)[1])-a['sump'])<1.e-6
 assert max(v['x'] for v in r)-min(v['x'] for v in r)>320
 assert rows('CONTROL t=')[-1]['pilot']==0
 assert 'HALL reset' in second
else:
 assert len(list(Path('Saved/Cistern30').glob('f*.jpg')))==1260
 assert a['t']>=41.6 and 1.45<a['sump']<1.78
 print('Capture',len(r),'samples')
print('OK',src.name,'final volume L',1000*a['sump'],'height cm',100*a['level'],'peak cm',100*a['wave'],'max drops',max(v['drops'] for v in r))
