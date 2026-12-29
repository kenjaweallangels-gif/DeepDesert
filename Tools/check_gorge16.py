"""Test the deformation budget, track spacing and reset in engine logs."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'gorge16.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:'))
def records(tag):
 return [{k:float(v) for k,v in (f.split('=') for f in line.split(tag+' ')[1].split())} for line in log.splitlines() if tag+' t=' in line]
steps=records('BOOT')
samples=records('TRAIL')
assert samples and steps
assert all(math.isfinite(x) for e in samples for x in e.values())
err=max(abs(e['delta']+e['packed']-.0065*e['settled']) for e in samples)
print('Steps',len(steps),'max grains',max(e['settled'] for e in samples),'max volume error L',err)
assert err<.025
assert all(a['side']==-b['side'] and a['packed']<b['packed'] and b['step']==a['step']+1 for a,b in zip(steps,steps[1:]))
assert max(e['settled'] for e in samples)>6000
assert all(3900<s['x']<8100 and -400<s['y']<400 for s in steps)
if src.name.startswith('reset'):
 assert max(s['x'] for s in steps)>6650
 assert samples[-1]['steps']==0 and samples[-1]['packed']==0
 assert log.count('TRAIL entry')==2
 assert any('pos=1370,-1660' in s for s in log.split('BOOT t=')[-1].splitlines())
else:
 assert len(steps)==47 and all(68<=b['x']-a['x']<=78 for a,b in zip(steps,steps[1:]))
 assert max(e['settled'] for e in samples)>30000 and samples[-1]['t']>=41
 assert all(e['steps']==24 for e in samples if 16<=e['t']<=23)
 assert not any('HOIST t=' in s or 'SHEAR t=' in s for s in log.splitlines())
