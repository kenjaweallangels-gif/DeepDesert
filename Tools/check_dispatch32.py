"""Crosswind lift, load transfer, screen closure and hand constraints."""
from pathlib import Path
import re,sys
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'dispatch32.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
r=rows('GANTRY t=')
assert len(r)>185 and 'DECK entry' in s
assert 'Fatal error:' not in s and 'Failed to compile Material' not in s
assert all(v['hand']<.01 and 0<=v['slant']<=1.4 for v in r)
assert any(v['lift']>11 and v['load']>.75 and v['attached'] and v['rope']>3.5e6 for v in r)
top=max(v['altitude'] for v in r)
assert 28<top<32
assert any(v['seal'] and v['slant']>1.0 and v['gust']>24 and v['air']<10 for v in r)
assert max(abs(v['side']) for v in r)>.65
assert any(v['landed'] and v['released'] and v['rope']==0 and not v['attached'] for v in r)
assert any(v['lift']>36 and v['slant']<.2 and not v['seal'] and v['load']<.05 for v in r)
assert max(v['yaw'] for v in r)-min(v['yaw'] for v in r)>24
if keyboard:
 assert any(v['forced'] and v['slant']>1.1 for v in r)
 assert 'DECK close=0' in s and 'DECK view=1' in s and 'DECK dispatch' in s and 'DECK reset' in s
 assert max(v['x'] for v in r)-min(v['x'] for v in r)>92
 rest=s.split('DECK reset',1)[1]
 for mark in ('HALL entry','HALL lamp=1','HALL reset','SURVEY entry','SURVEY reset','CRESCENT arrival','pilot=1','pilot=0','GUIDE open=0'):
  assert mark in rest,mark
  rest=rest.split(mark,1)[1]
 assert s.count('DECK close=')==2
 assert 'GANTRY t=' not in s.split('HALL entry',1)[1] and 'FAULT t=' not in s.split('CRESCENT arrival',1)[1]
 print('Direct transition route verified. Deck > gallery lamp > receivers > dune > pilot > exit')
else:
 assert len(list(Path('Saved/Dispatch32').glob('f*.jpg')))==1260 and len(r)>=200
print('OK',src.name,'height',top,'lateral',max(abs(v['side']) for v in r),'peak gust',max(v['gust'] for v in r))
print('peak force',max(v['rope'] for v in r),'max angle',max(v['slant'] for v in r),'hand residual',max(v['hand'] for v in r))
