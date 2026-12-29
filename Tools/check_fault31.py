"""Verify the geophone readings, slope failure, harvester contacts and reset."""
from pathlib import Path
import re,sys
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'fault31.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
r=rows('FAULT t=')
assert len(r)>145 and 'SURVEY entry' in s and 'Fatal error:' not in s and 'Failed to compile Material' not in s
assert all(abs(v['error'])<1.e-5 and v['cam']>0 for v in r)
times=[]
for k in 'abc':
 sample=max((v for v in r if v['clock']<10),key=lambda q:q[k])
 assert sample[k]>.08
 times.append(sample['clock'])
assert times[0]+1.5<times[1] and times[1]+1.3<times[2],times
assert any(v['clock']<9 and v['pads']==10 for v in r)
assert any(10<v['clock']<21 and v['pads']<5 for v in r)
assert any(v['worm'] and not v['visible'] for v in r)
a=r[-1]
assert a['clock']>33 and not a['worm'] and not a['visible'] and a['transport']>a['fallen']>1000
assert a['released']>=1 and max(v['contacts'] for v in r)>0
assert max(v['spray'] for v in r)>0 and max(v['rate'] for v in r)>3000
assert a['rate']==0 and not a['spray']
if keyboard:
 assert any(v['watch'] for v in r) and 'SURVEY trigger' in s
 assert 'SURVEY reset' in s and 'SURVEY watch=1' in s
 assert rows('CONTROL t=')[-1]['attack']<0
else:
 assert len(list(Path('Saved/Fault31').glob('f*.jpg')))==1260 and len(r)>=200
 assert rows('BITE t=')
print('OK',src.name,'peaks',times,'sink',a['fallen'],'m3, max residual',max(abs(v['error']) for v in r))
print('Released',a['released'],'contacts',max(v['contacts'] for v in r),'peak spray',max(v['spray'] for v in r),'minimum camera height',min(v['cam'] for v in r))
