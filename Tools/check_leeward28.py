"""Measure terrain, wind instrument response and a planted boot print in UE."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'leeward28.log')
log=src.read_text(errors='replace')
for bad in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:','LogShaderCompilers: Error:',"Failed to find object 'MaterialInterface /Game/"):
 assert bad not in log,bad
rows=[{k:float(v) for k,v in (f.split('=') for f in line.split('LEE ')[1].split())} for line in log.splitlines() if 'LEE t=' in line]
assert all(math.isfinite(x) for r in rows for x in r.values())
pre=[r for r in rows if r['stamp']>=0 and not r['moved']]
fwd=[r for r in rows if r['speed']>12]
rev=[r for r in rows if r['speed']<-12]
calm=[r for r in rows if r['moved'] and abs(r['speed'])<1 and r['dir']==-1 and not r['on']]
assert pre and fwd and rev and calm
for r in (pre[-1],fwd[-1],rev[-1],calm[-1]):print(r)
print('max error L',max(abs(r['error']) for r in rows),'max net L',max(abs(r['net']) for r in rows))
assert max(abs(r['error']) for r in rows)<.01
assert max(abs(r['net']) for r in rows)<.03
assert max(r['stretch'] for r in rows)<.01
assert max(r['grains'] for r in fwd)>250 and max(r['grains'] for r in rev)>250
assert max(r['rate'] for r in rev)>8 and max(r['rate'] for r in fwd)>8
assert max(r['tip'] for r in fwd)>120 and min(r['tip'] for r in rev)<-120
assert pre[-1]['depth']>2 and fwd[-1]['depth']<pre[-1]['depth']-.75
assert fwd[-1]['east']>0 and rev[-1]['west']>fwd[-1]['west']
assert calm[-1]['grains']==0
if src.name.startswith('reset'):
 assert rows[-1]['stamp']==-1 and rows[-1]['steps']==rows[-1]['moved']==rows[-1]['net']==0
 assert 'FLOOR restored=1' in log
 print('Keyboard test OK')
else:
 assert rows[-1]['t']>41 and min(r['cam'] for r in rows)>6
 assert all(a['moved']<=b['moved'] for a,b in zip(rows,rows[1:]))
