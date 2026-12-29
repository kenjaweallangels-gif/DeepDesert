"""Check actual UE logs from the camera pass or an interactive G/H/R drive."""
from pathlib import Path
import math,sys
src=Path(sys.argv[1] if len(sys.argv)>1 else 'tailings25.log')
log=src.read_text(errors='replace')
assert not any(f in log for f in ('Fatal error:', 'Ensure condition failed','Frame write failed','Failed to compile Material','LogMaterial: Error:'))
rows=[{k:float(v) for k,v in (f.split('=') for f in l.split('TAIL ')[1].split())} for l in log.splitlines() if 'TAIL t=' in l]
assert all(math.isfinite(x) for r in rows for x in r.values())
def balance(r):
 return abs(r['input']-sum(r[key] for key in ('belt','product','air','landed')))
error=max(abs(r['measured']-r['landed']) for r in rows)
assert max(map(balance,rows))<.00001
assert error<.002
halt=[r for r in rows if r['halt']]
still=[r for r in halt if not r['speed']]
assert any(0<r['speed']<2.1 for r in halt)
assert len(still)>5 and len({r['x'] for r in still})==1
assert still[0]['input']==still[-1]['input']
assert still[-1]['landed']>still[0]['landed']+10
assert still[-1]['belt']==still[-1]['air']==0
assert abs(still[-1]['product']-.08*still[-1]['input'])<.0001
restart=[r for r in rows if r['t']>still[-1]['t']]
assert any(0<r['speed']<2 for r in restart)
assert any(r['flow']>6 for r in restart)
print('at rest',still[0]['t'],still[-1]['t'],'discharged',round(still[-1]['landed']-still[0]['landed'],3),'m3, max terrain error',error,'m3')
if src.name.startswith('reset'):
 assert any(r['station']==3 for r in rows)
 assert rows[-1]['station']==0 and rows[-1]['speed']==2.1
 assert rows[-1]['landed']==rows[-1]['measured']==rows[-1]['peak']==0
 assert rows[-1]['input']<50
 print('Keyboard test OK')
else:
 assert rows[-1]['t']>=41 and any(r['station']==5 for r in rows)
 assert all(a['landed']<=b['landed'] for a,b in zip(rows,rows[1:]))
 assert all(r['air']==0 for r in restart if r['t']<24.9)
 assert still[-1]['peak']>still[0]['peak']+25
 print('peak cm',still[-1]['peak'],'final',rows[-1])
