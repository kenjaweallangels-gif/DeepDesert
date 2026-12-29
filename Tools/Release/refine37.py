"""Finite local CPU light bake. Publish complete, checked tables atomically."""
from pathlib import Path
import argparse, os, struct, time, subprocess, sys, json, shutil, datetime
import numpy as np
root=Path(__file__).resolve().parents[2]
os.chdir(root)
def read(path):
 raw=path.read_bytes()
 magic,a,b,n,stamp=struct.unpack_from('<5I',raw)
 assert (magic,a,b,stamp,len(raw))==(0x37334c44,396727,422756,3694860104,20+819483*4)
 assert 12<=n<=131072
 v=np.frombuffer(raw,'u1',offset=20).reshape(-1,4)
 assert (v[:,3]<=v[:,2]).all() and (v[:,2]<=120).all()
 med=v.mean(axis=0)
 assert 20<med[0]<180 and 5<med[1]<180 and 2<med[2]<92 and med[3]>0.1
 return n,v
def replace(path,text):
 tmp=path.with_suffix('.next')
 tmp.write_text(text)
 os.replace(tmp,path)
def run():
 ap=argparse.ArgumentParser()
 ap.add_argument('--until',type=int,required=True)
 ap.add_argument('--threads',type=int,default=2)
 ap.add_argument('--limit',type=int,default=131072)
 opts=ap.parse_args()
 work=root/'Saved/Shift37'
 out=Path(os.environ.get('DD_BUILDS',Path.home()/'DeepDesertBuilds'))/'Field'
 out.mkdir(parents=True,exist_ok=True)
 live=out/'Light37.bin'; build=work/'Light37.bin'
 start,v=read(live)
 elapsed=.4
 while time.time()<opts.until-15:
  current,_=read(build)
  if current>=opts.limit and current==start:break
  budget=opts.until-time.time()-10
  step=min(max(256,current//3),int(min(520,budget*.83)/elapsed),2600)
  if step<8:break
  if current==start:
   target=min(current+step,opts.limit)
   t0=time.monotonic()
   if shutil.disk_usage(out).free<1024**3:raise RuntimeError('No space')
   try:
    subprocess.run([work/'light37',work/'irradiance.bin',build,str(target)],check=True,timeout=budget,
        env={**os.environ,'OMP_NUM_THREADS':str(opts.threads)})
   except subprocess.TimeoutExpired:break
   elapsed=(time.monotonic()-t0)/(target-current)
  n,b=read(build)
  if n<=start:raise RuntimeError('Sample count did not increase')
  change=float(np.mean((b.astype('f')-v)**2)**.5)
  if change>12:raise RuntimeError('Unstable transfer weights')
  tmp=live.with_suffix('.new')
  shutil.copyfile(build,tmp)
  assert read(tmp)[0]==n
  os.replace(tmp,live)
  meta=dict(at=datetime.datetime.now().astimezone().isoformat(timespec='seconds'),previous=start,samples=n,
     count=len(b),rms=round(change,5),seconds_per_sample=round(elapsed,4),means=b.mean(axis=0).round(2).tolist())
  line=json.dumps(meta)
  with open(work/'light.jsonl','a') as f:f.write(line+'\n')
  replace(out/'bake.json',line+'\n')
  print(line,flush=True)
  start,v=n,b
 print('Final sample count',start,flush=True)
if __name__=='__main__':run()
