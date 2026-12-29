"""Log invariants for the real-input trial and the continuous flight shot."""
import re,sys
from pathlib import Path
keyboard=len(sys.argv)>1
src=Path(sys.argv[1] if keyboard else 'crescent29.log')
s=src.read_text(errors='replace')
rows=[dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if 'SICKLE t=' in q]
assert 'CRESCENT arrival' in s and rows and 'Fatal error' not in s
r=[v for v in rows if -59000<v['x']<-35000 and abs(v['y']+61000)<1800]
assert len(r)>45 and (keyboard or len(r)>=204),len(r)
for k in 'agl span cam rpm wind crest scour net moved slip lee wash start finish grains'.split():
 print('%-7s %11.5f %11.5f'%(k,min(v[k] for v in r),max(v[k] for v in r)))
assert all(abs(v['net'])<1e-5 and v['agl']>=-.1 and v['span']>0 and v['cam']>0 for v in r)
assert any(v['agl']>1800 and v['pilot'] and v['view']==3 for v in r)
assert any(-49000<v['x']<-46800 and v['agl']>400 and v['pilot'] for v in r)
assert max(v['wind'] for v in r)>17 and max(v['grains'] for v in r)>30
a=r[-1]
assert a['moved']>2 and a['slip']>.1 and a['wash']>.1
assert a['start']>.7 and a['finish']>.7 and a['scour']>1
assert abs(a['x']+37400)<1200 and a['agl']<1 and a['rpm']<.1 and not a['pilot'],a
assert not a['pending'] and not a['grains']
if keyboard:
 assert 'CRESCENT gust=1' in s and 'CRESCENT gust=0' in s
 z=rows[-1]
 assert z['x']>-35000 and not any(z[k] for k in ('moved','wash','steps','wind','pending','grains','start','finish'))
else:
 assert len(list(Path('Saved/Crescent29').glob('f*.jpg')))==1260
 assert a['t']>=41.6
print('OK',src.name,'samples',len(r),'touchdown x',a['x'])
