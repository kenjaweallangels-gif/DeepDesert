"""Verify the actual UE take and keyboard trajectory, with volume in litres."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'defile26.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:'))
def records(tag):
 return [{k:float(v) for k,v in (f.split('=') for f in line.split(tag+' ')[1].split())} for line in log.splitlines() if tag+' t=' in line]
rock,trail,boots=map(records,['ROCK','TRAIL','BOOT'])
assert len(rock)==len(trail)>7 and len(boots)>3
assert all(math.isfinite(x) for e in rock+trail+boots for x in e.values())
err=max(abs(b['delta']+b['packed']+a['compact']-.0065*b['settled']) for a,b in zip(rock,trail))
print('Volume error L',err,'footsteps',len(boots),'peak deformation cm',max(e['dent'] for e in rock))
assert err<.04 and min(e['cam'] for e in rock)>6
assert log.count('ROCK release')==1
assert all(a['side']==-b['side'] and a['packed']<b['packed'] for a,b in zip(boots,boots[1:]))
rest=[s for s in rock if s['rest']==69]
assert rest and rest[0]['hits']>=69 and rest[0]['compact']>2 and rest[0]['dent']>4
assert all(s['gap']<.04 for s in rest)
print('Settled',rest[0])
assert any(0<e['rest']<69 for e in rock)
if src.name.startswith('reset'):
 assert log.count('TRAIL entry')==2
 assert rock[-1]['clock']==-1 and rock[-1]['rest']==rock[-1]['hits']==rock[-1]['compact']==rock[-1]['dent']==0
 assert trail[-1]['steps']==trail[-1]['packed']==0
 print('Keyboard test OK')
else:
 assert len(boots)==43 and rock[-1]['t']>=41
 assert all(s['hits']==0 for s in rock if s['t']<12)
 assert all(s['rest']==69 for s in rock if s['t']>=22)
 assert max(s['settled'] for s in trail)>30000
 assert all(a['compact']<=b['compact'] for a,b in zip(rock,rock[1:]))
