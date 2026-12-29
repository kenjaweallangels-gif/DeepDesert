"""Preserve finished checks under their own version when changing releases."""
import argparse,fcntl,json,re,time
from night37 import base,logs,publish,routes
def carry(old,new,end):
 assert all(re.fullmatch('[a-zA-Z0-9_-]+',name) for name in (old,new))
 assert (base/'Versions'/new/'passed.txt').stat().st_size
 with open(base/'.night37','a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
  source=logs/f'night-{old}-{end}.jsonl'
  target=logs/f'night-{new}-{end}.jsonl'
  assert not target.exists() and not target.with_suffix('.json').exists()
  plan=json.loads(source.with_suffix('.json').read_text())
  assert plan['version']==old and plan['end']==end and len(plan['slots'])==len(routes)
  history=[json.loads(line) for line in source.read_text().splitlines()]
  done={e['index']:e for e in history if e['state'] in ('ok','error')}
  for i,e in done.items():
   assert 0<=i<len(routes)
   if e['state']=='ok':
    actual=json.loads((logs/e['tag']/'metrics.json').read_text())
    assert actual['ok'] and (actual['scene'],actual['width'],actual['mode'])==routes[i]
    assert actual['frames']==e['metrics']['frames']
  assert time.time()<end-1200
  for e in history:e.setdefault('version',old)
  plan['version']=new
  publish(target.with_suffix('.json'),json.dumps(plan,indent=2))
  publish(target,'\n'.join(json.dumps(e) for e in history))
  print(len(done),'completed checks retained for',old,'continuing with',new)
if __name__=='__main__':
 p=argparse.ArgumentParser()
 p.add_argument('old')
 p.add_argument('new')
 p.add_argument('end',type=int)
 args=p.parse_args()
 carry(args.old,args.new,args.end)
