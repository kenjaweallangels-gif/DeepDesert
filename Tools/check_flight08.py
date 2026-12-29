from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('CONTROL ')[1].split()) for s in Path('film.log').read_text(errors='replace').splitlines() if 'CONTROL t=' in s]
rows=[tuple(float(r[k]) for k in ('t','pilot','alt','speed','view','gear')) for r in lines]
assert any(t>5 and p and h>2000 and g==1 for t,p,h,v,c,g in rows)
assert any(15<t<21 and p and c==3 and v>1000 for t,p,h,v,c,g in rows)
assert any(t>38 and h==0 and g==0 for t,p,h,v,c,g in rows)
print('Flight peak clearance (m)',max(r[2] for r in rows)/100,'final state',rows[-1])
