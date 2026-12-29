"""Check the UE capture or an interactive walk using the log from that run."""
import math,sys
from pathlib import Path
src=Path(sys.argv[1] if len(sys.argv)>1 else 'fissure22.log')
log=src.read_text(errors='replace')
for bad in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:','LogShaderCompilers: Error:',"Failed to find object 'MaterialInterface /Game/"):
 assert bad not in log,bad
rows=[{k:float(v) for k,v in (f.split('=') for f in l.split('CAVERN ')[1].split())} for l in log.splitlines() if 'CAVERN t=' in l]
assert all(math.isfinite(x) for r in rows for x in r.values())
walk=[r for r in rows if -7600<r['y']<-3900]
assert walk and walk[0]['x']<-3450 and max(r['x'] for r in walk)>2390
inner=[r for r in walk if -2380<r['x']<2220]
assert len(inner)>30 and min(r['clearance'] for r in inner)>127
assert max(r['z'] for r in inner)-min(r['z'] for r in inner)>55
assert max(r['steps'] for r in walk)>49
print('Entry, centre, exit',walk[0],min(inner,key=lambda r:abs(r['x'])),walk[-1])
print('Minimum nominal side distance cm',min(r['clearance'] for r in inner))
if src.name.startswith('reset'):
 assert 'HOLLOW entry' in log and rows[-1]['steps']==0 and rows[-1]['x']==1370
 assert any(r['clearance']<163 for r in inner)
else:
 assert rows[-1]['t']>41 and rows[-1]['steps']>=84
 assert all(a['steps']<=b['steps'] for a,b in zip(walk,walk[1:]))
if src.name.startswith('reset'):assert 'FISSURE active=0' in log and 'FLOOR restored=1' in log
assert 'FAN blocks=6130' in log and 'FISSURE active=1' in log
spill=[{k:float(v) for k,v in (f.split('=') for f in l.split('POUR ')[1].split())} for l in log.splitlines() if 'POUR tick=' in l]
assert [s['tick'] for s in spill]==list(range(30,901,30))
assert max(s['air'] for s in spill)>10
assert max(abs(s['air']+s['landed']-s['release']) for s in spill)<.0001
assert max(abs(s['landed']-s['change']) for s in spill)<.005
assert all(a['landed']<=b['landed'] for a,b in zip(spill,spill[1:]))
assert spill[-1]['air']==0 and 100<spill[-1]['landed']<150 and 18<spill[-1]['peak']<60
print('Spill',spill[-1])
if not src.name.startswith('reset'):
 treads=[{k:float(v) for k,v in (f.split('=') for f in line.split('TREAD ')[1].split())} for line in log.splitlines() if 'TREAD buildup=' in line]
 assert any(r['buildup']>8 and r['cut']>0 for r in treads),treads
 print('Tread',treads)
