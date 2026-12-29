"""Read the game's own input telemetry. All positions are in cm."""
from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('CONTROL ')[1].split()) for s in Path('controls.log').read_text(errors='replace').splitlines() if 'CONTROL t=' in s]
def samples():
 for row in lines:
  yield [float(row[k]) for k in ('t','pilot','alt','speed','view','puffs','gear','storm')]
assert any(p and view==3 and gear==1 and h>2000 for t,p,h,v,view,n,gear,r in samples()),'Cabin flight'
assert any(view==3 and r>.25 for t,p,h,v,view,n,gear,r in samples()),'Visibility warning'
assert any(not p and t>10 and h==0 and n==0 for t,p,h,v,view,n,gear,r in samples()),'Exit and settling'
descent=[(t,h,v,g) for t,p,h,v,view,n,g,r in samples() if p and t>7 and h>=0]
top=max(range(len(descent)),key=lambda i:descent[i][1])
down=descent[top:]
touch=next(i for i,sample in enumerate(down) if sample[1]==0)
approach=down[:touch+1]
assert approach[-1][-1]==0 and approach[-1][2]<1
assert any(0<h<350 and v<1000 for _,h,v,_ in approach)
print('Time, altitude, speed, retraction',approach[-8:])
print('OK: cabin, visibility warning, braking, gear, touchdown, exit, settling')
