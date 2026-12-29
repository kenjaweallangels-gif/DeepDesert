"""Checks shared game telemetry from the camera pass and from keyboard input."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'contact18.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:'))
rows=[{k:float(v) for k,v in (f.split('=') for f in l.split('TRACK ')[1].split())} for l in log.splitlines() if 'TRACK t=' in l]
assert all(math.isfinite(x) for r in rows for x in r.values())
paused=[r for r in rows if r['halt']]
stopped=[r for r in paused if r['speed']==0]
assert len(stopped)>2 and len({r['x'] for r in stopped})==1
assert any(0<r['speed']<2.1 and r['slip']<0 for r in paused)
assert any(0<r['speed']<2 and r['slip']>0 for r in rows if r['t']>stopped[-1]['t'])
assert max(r['moved'] for r in rows)>10 and max(abs(r['error']) for r in rows)<.1
print('stop',stopped[0],'max volume error L',max(abs(r['error']) for r in rows))
if src.name.startswith('reset'):
 assert rows[-1]['moved']==0 and rows[-1]['rotor']==0 and rows[-1]['speed']==2.1
 assert any(r['agl']>1900 for r in rows)
 assert any(r['moved']>0 and r['agl']<1 and r['rotor']==0 for r in rows)
 assert 'station=1' in log
 print('Keyboard test OK')
else:
 assert rows[-1]['t']>=41
 assert all(a['moved']<=b['moved'] for a,b in zip(rows,rows[1:]))
 def sample(t):return min(rows,key=lambda a:abs(t-a['t']))
 for t in (6,10,14,23,26,28,31,34,36,41): print(sample(t))
 assert sample(23)['agl']>1900 and sample(28)['agl']<1 and sample(41)['agl']>2500
 assert sample(31)['rotor']==0 and sample(31)['moved']==sample(34)['moved']<sample(41)['moved']
 assert abs(sample(31)['ground']-sample(23)['ground'])>.05
 assert sample(31)['ground']==sample(34)['ground']
