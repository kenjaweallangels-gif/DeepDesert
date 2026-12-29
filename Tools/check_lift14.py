"""Verify suspension, timing and interlocks for the actual recorded take."""
import sys,math
from pathlib import Path
src=Path(sys.argv[1] if len(sys.argv)>1 else 'lift14.log')
log=src.read_text(errors='replace')
assert not any(x in log for x in ('Fatal error:','Frame write failed','Ensure condition failed','SHEAR t=','REBOUND t='))
events=[{k:float(v) for k,v in (f.split('=') for f in line.split('HOIST ')[1].split())} for line in log.splitlines() if 'HOIST t=' in line]
assert events and all(math.isfinite(x) for e in events for x in e.values())
assert all(a['t']<=b['t'] for a,b in zip(events,events[1:]))
air=[e for e in events if e['load']>0]
assert len(air)>20 and all(e['lock']==1 and e['grip']==1 and e['gap']<.1 and e['min']>0 and e['mining']==0 for e in air)
assert max(e['swing'] for e in air)>50 and max(e['travel'] for e in air)>6100
assert all(abs(e['min']-1759)<.02 and abs(e['max']-1759)<.02 for e in air)
assert max(e['swing'] for e in air)<800 and max(e['load'] for e in air)<3600
assert all(e['min']>0 and e['max']>=e['min'] for e in events)
assert events[0]['gap']>1400
assert any(e['t']>=34.8 and e['load']==0 and e['travel']==0 and not e['lock'] and e['gap']>100 for e in events)
assert any(e['t']>=36.5 and e['mining'] for e in events)
assert all(e['mining']==0 for e in events if e['t']<36)
assert any(e['wash']>.97 for e in events)
assert all('attack=-1.' in line for line in log.splitlines() if 'CONTROL t=' in line)
print('Hoist samples',len(events),'airborne',len(air),'peak cm',{k:max(e[k] for e in air) for k in ('load','swing','gap','travel')})
if src.name.startswith('reset'):
    cams=[int(e['camera']) for e in events]
    assert cams[0]==cams[-1]==1 and sum(a!=b for a,b in zip(cams,cams[1:]))==2
    assert 'CONTROL t=' in log.split('HOIST t=')[-1] and 'fov=71.0' in log.split('HOIST t=')[-1]
    print('L toggles and reset OK')
