"""Run against game telemetry from the fixed capture or X11 control test."""
import math,sys
from pathlib import Path
src=Path(sys.argv[1] if len(sys.argv)>1 else 'brink21.log')
log=src.read_text(errors='replace')
for bad in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:','LogShaderCompilers: Error:',"Failed to find object 'MaterialInterface /Game/"):
 assert bad not in log,bad
assert 'BRINK entry' in log
rows=[{k:float(v) for k,v in (f.split('=') for f in line.split('DRIFT ')[1].split())} for line in log.splitlines() if 'DRIFT t=' in line]
assert all(math.isfinite(x) for r in rows for x in r.values())
assert all(abs(r['fore']-r['lee']-r['packed'])<.002 for r in rows)
assert max(abs(r['error']) for r in rows)<.00001
assert max(r['grains'] for r in rows)>100
assert max(r['moved'] for r in rows)>100
if src.name.startswith('reset'):
 assert 'BRINK breeze=1' in log and 'BRINK breeze=0' in log
 assert max(r['steps'] for r in rows)>=9 and max(r['packed'] for r in rows)>1
 assert rows[-1]['x']==1370 and all(rows[-1][k]==0 for k in ('steps','grains','packed','depth','fall','moved'))
 still=[r for r in rows if r['moved']>0 and r['grains']==0 and r['u']<=.245]
 assert len(still)>=2 and still[-1]['moved']==still[-2]['moved']
 print('Input and reset OK',still[-1])
else:
 assert rows[-1]['t']>=35.5
 def s(t):return min(rows,key=lambda a:abs(t-a['t']))
 for t in (8,16,21,29,35.5):print(s(t))
 assert s(8)['steps']==11 and s(8)['moved']==0 and s(8)['depth']>1.3
 assert s(29)['grains']==0 and s(29)['moved']==s(35.5)['moved']
 assert s(29)['fall']>s(8)['fall'] and s(29)['lee']>5
 assert s(29)['depth']<s(8)['depth']
 assert all(a['moved']<=b['moved'] for a,b in zip(rows,rows[1:]))
