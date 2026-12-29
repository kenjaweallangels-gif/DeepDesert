"""Audit a capture or keyboard run. Air, floor and filter are in loose litres."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'draft27.log')
log=src.read_text(errors='replace')
for bad in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:','LogShaderCompilers: Error:',"Failed to find object 'MaterialInterface /Game/"):
 assert bad not in log,bad
rows=[{k:float(v) for k,v in (f.split('=') for f in line.split('INTAKE ')[1].split())} for line in log.splitlines() if 'INTAKE t=' in line]
assert all(math.isfinite(x) for r in rows for x in r.values())
run=[r for r in rows if r['on']]
idle=[r for r in rows if not r['on'] and r['t']>run[-1]['t'] and r['filter']>0]
assert len(run)>30 and len(idle)>5
assert max(r['rpm'] for r in run)>245 and max(r['flow'] for r in run)>95
assert max(r['motes'] for r in run)>100
assert any(r['gate']<80 and r['rpm']<120 for r in run)
assert idle[-1]['gate']==idle[-1]['flow']==0 and idle[-1]['rpm']<15
assert idle[0]['rpm']>idle[-1]['rpm'] and idle[0]['gate']>20
balance=max(abs(r['out']-r['air']-r['floor']-r['filter']) for r in rows)
error=max(abs(r['floor']-r['mesh']) for r in rows)
print('volume balance L',balance,'floor error L',error,'max flow m3/s',max(r['flow'] for r in run))
print('final sample before reset',idle[-1])
assert balance<.00001 and error<.005
assert idle[-1]['air']==0 and idle[-1]['filter']>1 and idle[-1]['floor']>75
assert all(a['filter']<=b['filter'] for a,b in zip(run,run[1:]))
assert 'POUR tick=900' in log
if src.name.startswith('reset'):
 assert rows[-1]['on']==rows[-1]['floor']==rows[-1]['filter']==rows[-1]['rpm']==0
 assert 'FLOOR restored=1' in log and 'HOLLOW entry' in log
 spills=[{k:float(v) for k,v in (f.split('=') for f in line.split('POUR ')[1].split())} for line in log.splitlines() if 'POUR tick=900' in line]
 assert len(spills)==2
 active,passive=spills
 assert abs(active['release']-passive['release'])<.0001
 assert passive['air']==0 and abs(passive['landed']-passive['release'])<.0001
 assert abs(passive['landed']-active['landed']-idle[-1]['filter'])<.001
 assert abs(passive['peak']-active['peak'])>.5
 print('Keyboard test OK. Peak height cm with fan, without fan',active['peak'],passive['peak'])
else:
 assert rows[-1]['t']>41 and min(r['clearance'] for r in rows)>10
