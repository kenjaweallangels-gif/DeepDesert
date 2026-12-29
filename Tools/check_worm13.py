from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('CONTROL ')[1].split()) for s in Path('worm13.log').read_text(errors='replace').splitlines() if 'CONTROL t=' in s]
samples=[(float(d['t']),float(d['attack']),int(d['puffs'])) for d in lines]
assert any(t<4 and a<0 for t,a,n in samples)
assert any(7<t<13 and a>1 and n>120 for t,a,n in samples)
assert any(t>38 and a>32 for t,a,n in samples)
assert all(a<=b for (_,a,_),(_,b,_) in zip(samples,samples[1:]))
print('Final seconds, attack time, dust count',samples[-1])
import math
states=[dict(field.split('=',1) for field in s.split('SUPPORT ')[1].split()) for s in Path('worm13.log').read_text(errors='replace').splitlines() if 'SUPPORT t=' in s]
telemetry=[tuple(float(s[k]) for k in ('t','pads','z','pitch','roll','visible')) for s in states]
assert all(all(math.isfinite(x) for x in row) and 0<=row[1]<=10 for row in telemetry)
assert all(n==10 and z==0 and visible for t,n,z,p,r,visible in telemetry if 0<t<13.9)
failure=[s for s in telemetry if 14<s[0]<25]
assert len(failure)>=18
assert min(s[1] for s in failure)<10
assert min(s[2] for s in failure)<-2400
assert max(abs(s[3]) for s in failure)>3
assert all(not s[-1] for s in telemetry if s[0]>26.5)
print('time pads z pitch roll visible')
for row in failure[::2]:print(*row)
def events(tag):
 return [dict(field.split('=',1) for field in s.split(tag+' ')[1].split()) for s in Path('worm13.log').read_text(errors='replace').splitlines() if tag+' t=' in s]
hits=events('SHEAR')
curve=events('BITE')
ids=[int(e['module']) for e in hits]
assert len(ids)==len(set(ids)) and len(ids)>0 and all(0<=i<37 for i in ids)
assert all(16<float(e['t'])<26.1 and float(e['speed'])>0 and float(e['depth'])>0 for e in hits)
assert all(int(e['released'])==0 and int(e['grains'])==0 for e in curve if float(e['t'])<14)
assert max(int(e['released']) for e in curve)==len(ids)
assert max(int(e['grains']) for e in curve)==768
assert any(int(e['teeth'])>0 for e in curve if 16<float(e['t'])<26)
print('Contact peak',max(int(e['teeth']) for e in curve),'released',len(ids),'from',hits[0],'to',hits[-1])
steel=events('STEEL')
assert steel and all(0<=float(s['shift'])<=105.01 and math.isfinite(float(s['shift'])) for s in steel)
deformed={int(s['module']) for s in steel if float(s['shift'])>1}
assert len(deformed)>1
before={int(s['module']) for s in steel if s['detached']=='0' and float(s['shift'])>1}
after={int(s['module']) for s in steel if s['detached']=='1' and float(s['shift'])>1}
assert before&after
bounces=events('REBOUND')
assert bounces and all(int(e["module"]) in ids and float(e["speed"])>95 for e in bounces)
print('Dent count',len(deformed),'both before and at release',len(before&after),'largest displacement in cm',max(float(s['shift']) for s in steel))
print('Throat rebounds',len(bounces),'distinct pieces',len({e['module'] for e in bounces}))
from collections import Counter
released_at={int(s['module']):float(s['t']) for s in hits}
last={}
for e in bounces:
    k=int(e['module'])
    t=float(e['t'])
    speed=float(e['speed'])
    outgoing=float(e['exit'])
    assert released_at[k]<=t<=released_at[k]+3.51
    assert t-last.get(k,0)>=.119
    last[k]=t
    assert e['surface'] in ('tooth','fold')
    restitution=.29 if e['surface']=='tooth' else .14
    assert abs(outgoing-speed*restitution)<.08
    assert 0<outgoing<speed and 0<=float(e['wall'])<=3400
    assert all(math.isfinite(float(e[a])) for a in ('x','y','z'))
print('Contacts by surface',Counter(e['surface'] for e in bounces))
assert {e['surface'] for e in bounces}=={'tooth','fold'}
assert any(float(e['t'])-released_at[int(e['module'])]>.25 for e in bounces)
assert not any(x in Path('worm13.log').read_text(errors='replace') for x in ('Fatal error:', 'Failed to compile Material /Game/Dentine', 'Frame write failed'))
