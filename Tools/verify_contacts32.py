"""Replay initial approach and compare contact depths and release speeds.
No averaging of samples. The event reporting time is quantized by the UI tick.
"""
from pathlib import Path
import re,sys
def log(hz):
 text=Path(f'solver31-{hz}.log').read_text(errors='replace')
 def rows(tag):
  return [dict((k,float(v)) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)) for q in text.splitlines() if tag in q]
 state=rows('SOLVER hz=')
 shear=rows('SHEAR t=')
 assert len(state)==82 and state[0]['hz']==hz and state[-1]['attack']==35
 assert all(int(x['f'])+1==(i+1)*hz//2 for i,x in enumerate(state))
 assert len(shear)==state[-1]['parts'] and len(shear)>0
 assert all(x['speed']>0 and x['depth']>0 for x in shear)
 return state,shear
base,damage=log(20)
for rate in (map(int,sys.argv[1:]) if len(sys.argv)>1 else [60]):
 trial,hits=log(rate)
 for u,v in zip(base,trial,strict=True):
  for key in ['attack','x','depth','angle','bank','parts','sinks','error']:
   assert u[key]==v[key],(rate,u['attack'],key,u[key],v[key])
 times=[]
 for u,v in zip(damage,hits,strict=True):
  for key in ['module','depth','speed']:
   assert u[key]==v[key],(rate,u['module'],key,u[key],v[key])
  times.append(abs(u['t']-v['t']))
 print(rate,'Hz;',len(base),'states and',len(hits),'contact states match 20 Hz. Max reporting delay difference',round(max(times)*1000,2),'ms')
 assert max(times)<.051
