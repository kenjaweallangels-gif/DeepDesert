"""One starting state at 20/60 Hz. Compare destruction at the same solver times."""
from pathlib import Path
import re
def run(hz):
 lines=Path('solver31-%s.log'%hz).read_text(errors='replace').splitlines()
 a=[dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in lines if 'SOLVER hz=' in q]
 assert len(a)>=80 and all(abs(v['error'])<1.e-5 for v in a)
 assert a[-1]['attack']>=33 and a[-1]['sinks']>1000 and a[-1]['parts']>=1
 hits=[int(re.search('module=([0-9]+)',l)[1]) for l in lines if 'SHEAR t=' in l]
 return {round(q['attack']*30):q for q in a if q['attack']>=1},hits
a,left=run(20);b,right=run(60)
print('20 Hz released',left)
print('60 Hz released',right)
keys=sorted(set(a).intersection(b))
print('same solver instants',len(keys))
assert len(keys)>60
for k in 'x depth angle bank sinks parts'.split():
 delta=max(abs(a[i][k]-b[i][k]) for i in keys)
 print(k,'maximum difference',delta)
 assert delta<(.025 if k in ['x','depth','sinks'] else .0001)
assert left==right
