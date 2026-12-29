"""Recorded game and manual-control runs. Log units are cm, kN, m/s."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'lift15.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','REBOUND t=','SHEAR t='))
events=[{k:float(v) for k,v in (f.split('=') for f in line.split('HOIST ')[1].split())} for line in log.splitlines() if 'HOIST t=' in line]
assert events and all(math.isfinite(x) for e in events for x in e.values())
assert all(a['t']<=b['t'] for a,b in zip(events,events[1:]))
air=[e for e in events if e['load']>30]
assert len(air)>60
assert all(e['lock'] and e['gap']<.01 and e['min']>=1759 and e['max']<1780 and e['kN']>0 and not e['support'] and not e['mining'] for e in air)
assert all(e['middle']==0 for e in events)
assert all(e['contact'] and e['support']>3900 and e['kN']<110 for e in events if e['released'])
assert all(0<=e['thrust']<=9800 and abs(2*1.18*4*math.pi*9.3**2*e['disk']**2/1000-e['thrust'])<2 for e in events)
assert all(e['kN']==0 and abs(e['support']-4120.2)<1 for e in events if e['t']<10)
assert all(e['mining']==0 for e in events if e['t']<36)
assert any(e['t']>36 and e['travel']>8200 and e['pad']<-30 and e['mining'] for e in events)
assert any(e['t']>34 and e['released'] and e['grip']==0 and 0<e['vz']<1.6 for e in events)
assert 2900<max(e['load'] for e in air)<3100
print('Peak height (m), peak tension (kN), touchdown speed (m/s), first landing mark (cm):',max(e['load'] for e in events)/100,max(e['kN'] for e in events),events[-1]['vz'],events[-1]['pad'])
if src.name.startswith('reset'):
 cams=[int(e['camera']) for e in events]
 assert cams[0]==cams[-1]==1 and sum(a!=b for a,b in zip(cams,cams[1:]))==2
 assert 'fov=71.0' in log.split('HOIST t=')[-1] and 'x=14' in log.split('HOIST t=')[-1]
 print('L toggles and reset OK')
