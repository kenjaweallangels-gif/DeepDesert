"""Measure the actual packaged sky, dunes and cavern from locked cameras."""
from pathlib import Path
import datetime,fcntl,re,os,subprocess,sys,time,json,shutil
import numpy as np
from PIL import Image
from survey37 import base,logs,stop,player
version,tag=sys.argv[1:3]
assert all(re.fullmatch('[a-zA-Z0-9_-]+',v) for v in (version,tag))
width=int(sys.argv[3]) if len(sys.argv)>3 else 1280
assert width in (960,1280,1600,1920)
game=base/'Versions'/version/'Linux'
out=logs/tag
out.mkdir()
raw=game/'DeepDesert/Saved/Atlas39'
log=out/'game.log'
with open(base/'.survey','a') as lock:
 fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
 assert not player()
 if raw.exists():raw.rename(raw.with_name('Atlas39-old-'+str(time.time_ns())))
 raw.mkdir(parents=True)
 with open(out/'stdout.txt','w') as stream:
  args=[game/'DeepDesert.sh','-RenderOffscreen','-nosound','-NoVSync','-unattended','-nosplash','-windowed','-ForceRes','-NoScreenMessages',
    '-Atlas39',f'-ResX={width}',f'-ResY={width*9//16}','-stdout','-FullStdOutLogOutput','-abslog='+str(log),
    '-Transfer37='+str(base/'Field/Light37.bin')]
  proc=subprocess.Popen(args,cwd=game,stdout=stream,stderr=subprocess.STDOUT,start_new_session=True)
  deadline=time.time()+360
  try:
   while proc.poll() is None:
    if time.time()>deadline or player():raise InterruptedError()
    time.sleep(1)
   assert proc.returncode==0
  finally:stop(proc)
 for p in raw.glob('*.png'):shutil.move(p,out/p.name)
s=log.read_text(errors='replace')
for k in ['Fatal error:','Ensure condition failed','LogTemp: Error:','Failed to compile Material','Failed to find object \'Material','using base rock colours']:
 assert k not in s,k
shots=sorted(out.glob('p*.png'))
events=[int(k) for k in re.findall('ATLAS39 shot=([0-9]+)',s)]
assert len(shots) in (27,33) and events==list(range(len(shots)))
m=[]
for i,p in enumerate(shots):
 with Image.open(p) as im:
  assert im.size==(width,width*9//16)
  rgb=np.asarray(im.convert('RGB')).astype('f')
  y=rgb@np.array([.213,.715,.072],dtype='f')
  row=dict(frame=i,mean=rgb.mean(axis=(0,1),dtype=np.float64).round(2).tolist(),brightness=round(float(y.mean()),2),
           percentiles=np.percentile(y,[5,50,95]).round(2).tolist(),clipped=round(float((y>251).mean()),4),black=round(float((y<4).mean()),4))
  m.append(row)
  print(row,flush=True)
(out/'metrics.json').write_text(json.dumps(m,indent=2))
assert all(a['brightness']>4 and a['black']<.96 and a['clipped']<.5 for a in m)
for day,night in [(0,2),(4,7),(12,13)]:
 assert m[day]['brightness']>1.45*m[night]['brightness']
