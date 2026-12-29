"""One real keyboard route. Abort if leaving a scene leaks its camera or hotkeys."""
from pathlib import Path
import re
s=Path('field32.log').read_text(errors='replace')
assert not any(k in s for k in ['Fatal error:', 'Failed to compile Material'])
marks=['GUIDE open=1','SURVEY aim','SURVEY entry','GUIDE open=0','SURVEY trigger','SURVEY watch=1','SURVEY reset','DECK entry','DECK dispatch','DECK view=1','DECK reset','CRESCENT arrival']
rest=s
for token in marks:
 assert token in rest,token
 rest=rest.split(token,1)[1]
assert 'GANTRY t=' not in rest and 'FAULT t=' not in rest
assert 'FAULT t=' not in s.split('DECK entry',1)[1]
def data(tag):
 return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in s.splitlines() if tag in q]
trace=data('FAULT t=')
peaks=[max(trace,key=lambda row:row[k])['clock'] for k in ['a','b','c']]
assert min(peaks)>0 and peaks[0]<peaks[1]<peaks[2],peaks
assert all(abs(r['error'])<1.e-5 for r in trace)
r=data('GANTRY t=')
assert any(x['attached'] and x['load']>.75 and x['rope']>3.5e6 for x in r)
assert max(x['altitude'] for x in r)>24. and r[-1]['attached']
assert all(x['hand']<.01 for x in r)
print('Transitions during collapse and lift. Recorder', data('SURVEY aim')[0], 'sensor peaks',peaks,'deck exit',r[-1]['altitude'],'m')
