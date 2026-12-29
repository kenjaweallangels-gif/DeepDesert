"""Check actual UE terrain, storm timing and player input."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'wind17.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:'))
def records(tag):
 return [{k:float(v) for k,v in (f.split('=') for f in line.split(tag+' ')[1].split())} for line in log.splitlines() if tag+' t=' in line]
steps,bed,wind=map(records,['BOOT','TRAIL','GALE'])
assert bed and steps and wind and len(bed)==len(wind)
assert all(math.isfinite(x) for e in bed+wind for x in e.values())
err=max(abs(e['delta']+e['packed']-.0065*e['settled']) for e in bed)
print('Steps',len(steps),'max grains',max(e['settled'] for e in bed),'max volume error L',err)
assert err<.025
assert all(a['side']==-b['side'] and a['packed']<b['packed'] for a,b in zip(steps,steps[1:]))
assert max(e['gust'] for e in wind)>.7 and max(e['shifted'] for e in wind)>100
if src.name.startswith('reset'):
 assert len(steps)>=11 and bed[-1]['steps']==0 and bed[-1]['packed']==0
 assert wind[-1]['shifted']==0 and wind[-1]['gust']==0
 assert log.count('TRAIL entry')==2
 assert any('pos=1370,-1660' in s for s in log.split('BOOT t=')[-1].splitlines())
else:
 assert len(steps)==12 and bed[-1]['t']>=41
 bytime={int(e['t']):e for e in wind}
 for n in (6,13,19,26,34,41): print(bytime[n])
 assert bytime[6]['shifted']==0 and bytime[6]['depth']>1.3
 assert bytime[34]['shifted']==bytime[41]['shifted'] and bytime[34]['gust']==0
 assert bytime[34]['hollow']<bytime[6]['hollow']*.69
 assert bytime[34]['depth']<bytime[6]['depth']
 assert all(a['shifted']<=b['shifted'] for a,b in zip(wind,wind[1:]))
