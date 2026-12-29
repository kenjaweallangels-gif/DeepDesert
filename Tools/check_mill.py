"""Check persistence, volume change and stop/start in the actual UE take."""
from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('Mill ')[1].split()) for s in Path('mill.log').read_text(errors='replace').splitlines() if 'Mill t=' in s]
rows=[tuple(float(r[k]) for k in ('t','x','volume','rut','bank','bed','running')) for r in lines if float(r['t'])>=0]
steady=[r for r in rows if 25.2<r[0]<27.9]
assert len(steady)>=4 and len(set(s[1:] for s in steady))==1 and not steady[0][-1]
assert rows[-1][1]>steady[0][1] and rows[-1][2]>steady[0][2]
assert all(a[2]<=b[2] for a,b in zip(rows,rows[1:]))
assert all(-62<s[3]<-35 and 18<s[4]<44 and -39<s[5]<-19 for s in rows if s[0]>4)
print('time, X cm, removed m3, rut cm, bank cm, bed cm, running')
for s in [rows[0],steady[0],steady[-1],rows[-1]]:print(s)
print('OK')
