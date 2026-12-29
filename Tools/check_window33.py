"""UE view, control and volume regressions for the arch."""
from pathlib import Path
import re,sys
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'window33.log')
s=src.read_text(errors='replace')
def rows(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
assert 'Fatal error:' not in s and 'Failed to compile Material' not in s
window=rows('WINDOW vertices=')[0]
assert window['vertices']>100000 and window['faces']>300000 and window['spalls']>200 and 500<window['aperture']<1200
r=rows('SILL t=')
assert len(r)>60 and 'WINDOW entry' in s
assert all(abs(v['error'])<1.e-7 and abs(v['source']-v['bed']-v['air'])<1.e-6 for v in r)
assert any(v['air']>.1 and v['valve'] for v in r)
assert any(not v['valve'] and v['air']==0 and .1<v['source']<1.6 for v in r)
assert max(v['wind'] for v in r)>17
assert max(v['filled'] for v in r)>.0001
wind_start=next(x['t'] for x in r if x['wind']>7)
assert all(v['filled']==0 for v in r if v['t']<wind_start)
assert min(v['walk'] for v in r)>42
assert min(v['camera'] for v in r)>10
assert min(v['gap'] for v in r)>5
assert max(v['boots'] for v in r)>=12 and max(v['print'] for v in r)>1.9
a=max(r,key=lambda q:q['bed'])
assert a['slip']>.2 and a['peak']>35 and a['drift']>60
assert abs(a['bed']-2.88)<1.e-6 and not a['valve'] and a['air']==0
if keyboard:
 assert s.count('WINDOW entry')==2 and s.count('WINDOW release=1')==2 and 'WINDOW release=0' in s
 assert 'CRESCENT gust=1' in s and 'CRESCENT gust=0' in s and 'GUIDE open=1' in s
 assert r[-1]['source']==0 and not r[-1]['boots'] and r[-1]['peak']==0
 assert rows('CONTROL t=')[-1]['pos']==1370
else:
 assert len(r)>=200 and len(list(Path('Saved/Window33').glob('f*.jpg')))==1260
 assert r[-1]['boots']>=23 and r[-1]['x']>900 and r[-1]['air']==0
 assert r[-1]['wind']==0
print(src,window)
print('feet',max(v['boots'] for v in r),'depth cm',max(v['print'] for v in r),'minimum camera gap',min(v['gap'] for v in r),'camera height',min(v['camera'] for v in r))
print('volume',a['bed'],'m3, max residual',max(abs(v['error']) for v in r),'air',max(v['air'] for v in r),'height cm',a['peak'],'drift cm',a['drift'])
print('filled litres',1000*max(v['filled'] for v in r))
