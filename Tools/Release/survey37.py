"""Off-screen packaged Linux acceptance runs. Keep no more than a small
selection of frames for each test. A player always has priority over the GPU."""
import argparse, datetime, fcntl, json, os, re, shutil, signal, subprocess, time
from pathlib import Path
import numpy as np
from PIL import Image
scenes=set("Drift Spall Shelf Window Crescent Cistern Fault Dispatch Contact Sirocco Leeward Brink Defile Fissure Passage Erg Lift Wind Mill Tailings Hollow Draft Gorge Worm".split())
base=Path(os.environ.get('DD_BUILDS',Path.home()/'DeepDesertBuilds'))
logs=base/'Checks'
logs.mkdir(parents=True,exist_ok=True)
def player():
 with open(base/'.interactive','a') as f:
  try:fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
  except BlockingIOError:return True
 return False
def stop(proc):
 if proc.poll() is not None:return
 try:os.killpg(proc.pid,signal.SIGTERM)
 except ProcessLookupError:return
 try:proc.wait(10)
 except subprocess.TimeoutExpired:
  try:os.killpg(proc.pid,signal.SIGKILL)
  except ProcessLookupError:pass
  proc.wait()
def diagnostics(scene,s):
 def samples(name):
  rows=[{k:float(v) for k,v in re.findall(r'(\w+)=([-+\d.]+)',q)} for q in s.splitlines() if name+' t=' in q]
  if len(rows)<100:raise RuntimeError('Missing '+name+' samples')
  return rows
 if scene=='Drift':
  rows=samples('DRIFT')
  def peak(key):return max(abs(q[key]) for q in rows)
  result=dict(rest=peak('rest'),under=peak('under'),balance=peak('err'),flow=peak('hops'),steps=peak('boots'))
  if result['rest']!=77 or result['under'] or result['balance']>1.e-6 or result['flow']<50000 or result['steps']<4:
   raise RuntimeError('Drift sand or contact')
  return result
 if scene=='Fault':
  r=samples('FAULT')
  a=r[-1]
  assert a['clock']>33 and not a['visible'] and not a['worm'] and a['released']>=1
  assert any(q['visible'] and q['pads']==10 for q in r)
  assert any(q['worm'] and not q['visible'] for q in r)
  assert max(q['contacts'] for q in r)>0 and min(q['cam'] for q in r)>0
  assert max(abs(q['error']) for q in r)<1.e-5 and a['transport']>a['fallen']>1000
  return dict(released=int(a['released']),fallen=a['fallen'],contacts=max(q['contacts'] for q in r))
 if scene=='Cistern':
  r=samples('WATER')
  residual=max(abs(q['feed']+q['stream']+q['sump']-6.4) for q in r)
  assert residual<2e-6 and min(q['cam'] for q in r)>50
  assert any(q['rate']>.063 and q['drops']>30 for q in r)
  assert r[-1]['sump']>.15 and not r[-1]['rate']
  return dict(residual=residual,sump=r[-1]['sump'])
 if scene=='Dispatch':
  r=samples('GANTRY')
  top=max(q['altitude'] for q in r)
  assert 28<top<32 and any(q['attached'] and q['load']>.75 and q['rope']>3.5e6 for q in r)
  assert any(q['landed'] and q['released'] and q['rope']==0 and not q['attached'] for q in r)
  return dict(max_height=top)
 return {}
def check(game,scene,size,sun,tag,deadline,transfer=True,retain=False,stride=30):
 assert scene in scenes and 1<=stride<=120 and re.fullmatch('[a-zA-Z0-9_-]+',tag)
 assert size in (960,1280,1600,1920,2560,3840) and sun in (0,1,2)
 if player():raise InterruptedError('Player active')
 if deadline<=time.time():raise TimeoutError(tag)
 out=logs/tag
 out.mkdir(exist_ok=True)
 frames=game/'DeepDesert/Saved/Survey37'
 frames.mkdir(parents=True,exist_ok=True)
 if any(frames.glob('f*.jpg')):
  frames.rename(frames.with_name('Survey37-old-'+str(time.time_ns())))
  frames.mkdir()
 assert shutil.disk_usage(base).free>6*1024**3
 log=out/'game.log'
 argv=[game/'DeepDesert.sh','-RenderOffscreen','-nosound','-unattended','-nosplash','-NoScreenMessages',
  '-ForceRes','-windowed',f'-ResX={size}',f'-ResY={size*9//16}','-DesertFilm','-QuickCapture',
  '-Survey37',f'-SampleStride={stride}',f'-Sun37={sun}',f'-{scene}Film','-ControlLog','-NoVSync',
  '-stdout','-FullStdOutLogOutput',f'-abslog={log}']
 if transfer:argv.append('-Transfer37='+str(base/'Field/Light37.bin'))
 t0=time.monotonic()
 print('Start',tag,datetime.datetime.now().astimezone().isoformat(timespec='seconds'),flush=True)
 with open(out/'stdout.txt','w') as stream:
  proc=subprocess.Popen(argv,stdout=stream,stderr=subprocess.STDOUT,cwd=game,start_new_session=True)
  try:
   while proc.poll() is None:
    if time.time()>deadline:raise TimeoutError(tag)
    if player():raise InterruptedError('Player active')
    try:proc.wait(timeout=2)
    except subprocess.TimeoutExpired:pass
   if proc.returncode:raise RuntimeError('exit '+str(proc.returncode))
  finally:stop(proc)
 duration=time.monotonic()-t0
 s=log.read_text(errors='replace')
 for bad in ['Fatal error:','Ensure condition failed','LogTemp: Error:','Failed to compile Material','Missing Spall35.bin','Failed to find object \'Material','using base rock colours']:
  if bad in s:raise RuntimeError(bad)
 for mark in ['Basin ready:','SHELF vertices=','SPALL count=77','SKY37 samples=']:
  if mark not in s:raise RuntimeError('missing '+mark)
 png=sorted(frames.glob('f*.jpg'))
 expected=list(range(0,1080 if scene=='Brink' else 1260,stride))
 assert [int(f.stem[1:]) for f in png]==expected,(len(png),len(expected),str(frames))
 values=[];prev=None
 for index,f in enumerate(png):
  with Image.open(f) as im:
   assert im.size==(size,size*9//16)
   a=np.array(im.resize((256,144)).convert('L'),dtype='f')
  values.append([float(a.mean()),float(a.std()),float((a<6).mean()),float((a>250).mean()),float(abs(a-prev).mean()) if prev is not None else 0])
  prev=a
 v=np.array(values)
 record=dict(scene=scene,mode=sun,width=size,frames=len(png),elapsed=round(duration,2),spp=int(re.search(r'SKY37 samples=(\d+)',s)[1]),
  luma=np.round(np.percentile(v[:,0],[5,50,95]),2).tolist(),darkest=float(v[:,2].max()),brightest=float(v[:,3].max()),
  black=[expected[i] for i in np.where(v[:,0]<6)[0]],still=int((v[1:,4]<.09).sum()))
 record.update(diagnostics(scene,s))
 record['ok']=not record['black'] and record['still']<len(png)//3 and record['brightest']<.98
 (out/'metrics.json').write_text(json.dumps(record,indent=2)+'\n')
 print(json.dumps(record),flush=True)
 for i,f in enumerate(png):
  if retain or i in {len(png)//6,len(png)//2,5*len(png)//6} or not record['ok']:
   os.replace(f,out/f.name)
  else:f.unlink()
 if not record['ok']:raise RuntimeError('visual anomaly in '+tag)
 return record
def main():
 ap=argparse.ArgumentParser()
 ap.add_argument('version');ap.add_argument('tag')
 ap.add_argument('--scene',default='Drift');ap.add_argument('--sun',type=int,default=0)
 ap.add_argument('--size',type=int,default=1280);ap.add_argument('--stride',type=int,default=30)
 ap.add_argument('--bundled',action='store_true')
 a=ap.parse_args()
 with open(base/'.survey','a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
  check(base/'Versions'/a.version/'Linux',a.scene,a.size,a.sun,a.tag,time.time()+900,not a.bundled,True,a.stride)
if __name__=='__main__':main()
