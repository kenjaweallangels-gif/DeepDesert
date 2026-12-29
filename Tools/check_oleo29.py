"""Landing mechanics. Use actual loads from the UE5 run."""
from pathlib import Path
import re,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'crescent29.log')
q=[dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',line)) for line in src.read_text(errors='replace').splitlines() if 'OLEO t=' in line]
assert len(q)>40
assert all(abs(s['balance'])<1e-6 and 0<=s['contacts']<=4 and s['stroke']<39.51 for s in q)
assert any(s['contacts']==4 and s['pitA']>2.5 for s in q)
assert any(s['gear']>.99 and s['agl']>1300 and s['contacts']==0 for s in q)
assert all(s['gear']<.01 for s in q if s['contacts']>0)
f=[s for s in q if s['hits'] and s['x']>-39500]
assert f and q[-1]['contacts']==4 and q[-1]['hits']==1
assert 18000<q[-1]['peak']<95000 and q[-1]['loss']>1000
assert q[-1]['pitB']>2.5 and q[-1]['rim']>.01 and q[-1]['pack']>.03
assert max(s['stroke'] for s in f)>18.2 and abs(q[-1]['stroke']-18)<2.5
print('OLEO',src,'samples',len(q),'hits',q[-1]['hits'],'peak',q[-1]['peak'],'N','loss',q[-1]['loss'],'J')
print('Stroke',max(s['stroke'] for s in f),'cm. Footprints',q[-1]['pitA'],q[-1]['pitB'],'cm. Packed',1000*q[-1]['pack'],'L, berm',1000*q[-1]['rim'],'L.')
