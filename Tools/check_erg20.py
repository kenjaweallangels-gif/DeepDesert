"""Use the actual control and camera telemetry emitted by the game."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'erg20.log')
log=src.read_text(errors='replace')
for bad in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:','LogShaderCompilers: Error:',"Failed to find object 'MaterialInterface /Game/"):
 assert bad not in log,bad
assert 'ERG grid=1441 maxpitch=8.0' in log and 'RIDGE arrival' in log
def rows(tag):
 return [dict(f.split('=',1) for f in line.split(tag+' ')[1].split()) for line in log.splitlines() if tag+' t=' in line]
controls=rows('CONTROL')
flying=[r for r in controls if r['pilot']=='1']
assert any(float(r['gear'])==1 and float(r['alt'])>2000 for r in flying)
assert any(float(r['gear'])==0 and float(r['alt'])==0 for r in flying)
if src.name.startswith('reset'):
 assert any(r['craft']=='-67200,-32600' for r in controls)
 assert any(float(r['speed'])>2000 for r in flying)
 assert any(float(r['alt'])==0 and int(r['craft'].split(',')[0])>-63500 and r['pilot']=='0' and r['craft']!='0,0' for r in controls)
 assert controls[-1]['craft']=='0,0' and controls[-1]['pilot']=='0'
 print('Keyboard OK. Peak altitude',max(float(r['alt']) for r in flying))
else:
 path=[{k:float(v) for k,v in r.items()} for r in rows('TRANSECT') if float(r['t'])>=0]
 assert all(math.isfinite(v) for r in path for v in r.values())
 assert len(path)>=251 and path[-1]['t']>41.8 and path[-1]['pilot']==0
 assert all(a['x']<=b['x'] for a,b in zip(path,path[1:]))
 assert min(r['cam'] for r in path)>100
 assert all(r['agl']>440 for r in path if 4.5<=r['t']<=36.5)
 assert abs(path[0]['x']+67200)<1 and abs(path[-1]['x']-51200)<2
 assert path[0]['agl']==0 and abs(path[-1]['agl'])<.01
 assert Path('Saved/Erg20/matched.png').stat().st_size>10000
 print('First, last',path[0],path[-1])
 print('Lowest cruise clearance, m',min(r['agl'] for r in path if 4.5<=r['t']<=36.5)/100)
 print('Change in sand elevation, m',(max(r['ground'] for r in path)-min(r['ground'] for r in path))/100)
