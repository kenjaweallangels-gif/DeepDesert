"""Packaged flight, landing and sandstorm. Run with a version and a new test name.
FPS is estimated from UE log timestamps and frame counters, including six PNG captures."""
from pathlib import Path
import sys,os,time,subprocess,fcntl,json,re,datetime,shutil,wave
import numpy as np

import survey37 as qa
with (qa.base/'.survey').open('a') as lock:
 fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
 assert not qa.player()
 version,tag=sys.argv[1:]
 assert all(re.fullmatch('[a-zA-Z0-9_-]+',name) for name in (version,tag))
 game=qa.base/'Versions'/version/'Linux'
 out=qa.logs/tag
 out.mkdir()
 log=out/'game.log'
 with (out/'stdout.txt').open('w') as f:
  p=subprocess.Popen([game/'DeepDesert.sh','-RenderOffscreen','-unattended','-AudioMixer','-ForceRes','-windowed','-ResX=1600','-ResY=900','-NoVSync','-NoScreenMessages','-BasinTest','-ControlLog','-ExecCmds=t.MaxFPS 60','-Transfer37='+str(qa.base/'Field/Light37.bin'),'-abslog='+str(log),'-stdout','-FullStdOutLogOutput'],cwd=game,start_new_session=True,stdout=f,stderr=subprocess.STDOUT,env={**os.environ,'SDL_AUDIODRIVER':'dummy'})
  until=time.time()+240
  try:
   while p.poll() is None:
    if qa.player() or time.time()>until:raise InterruptedError()
    time.sleep(1)
   assert p.returncode==0
  finally:qa.stop(p)
 s=log.read_text(errors='replace')
 rows=[]
 for dt,frame,t,fly,h,storm in re.findall(r'\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\]\[\s*(\d+)\]LogTemp: Display: CONTROL t=([.\d]+) pilot=(\d) .*?alt=(-?\d+) .*?storm=([.\d]+)',s):
  rows.append((datetime.datetime.strptime(dt,'%Y.%m.%d-%H.%M.%S:%f').timestamp(),int(frame),float(t),int(fly),int(h),float(storm)))
 assert len(rows)>70
 fps=[(b[1]-a[1])%1000/(b[0]-a[0]) for a,b in zip(rows,rows[5:]) if b[0]-a[0]>.5 and a[2]>1]
 data=dict(maxheight=max(q[4] for q in rows),altitude_end=rows[-1][4],storm=max(q[5] for q in rows),median_fps=float(np.round(np.median(fps),1)),p10_fps=float(np.round(np.percentile(fps,10),1)),duration=round(rows[-1][0]-rows[0][0],2))
 for lo,hi,name in [(0,2.2,'start'),(2.3,5,'takeoff'),(5,12,'attack'),(12.3,18.1,'storm')]:
  r=[q for q in rows if lo<=q[2]<hi]
  data[name+'_fps']=round((r[-1][1]-r[0][1])%1000/(r[-1][0]-r[0][0]),2)
 src=game/'DeepDesert/Saved'
 for name in ('air','dust','cabin','ground','event','wash'):
  raw=src/(name+'.png')
  assert raw.stat().st_mtime>until-240
  shutil.copyfile(raw,out/raw.name)
 wav=src/'BouncedWavFiles/FlightMix.wav'
 if wav.exists() and wav.stat().st_mtime>until-240:
  shutil.copyfile(wav,out/wav.name)
  with wave.open(str(wav),'rb') as f:
   data['mix_seconds']=round(f.getnframes()/f.getframerate(),2)
   assert f.getnframes()>0 and any(f.readframes(f.getnframes()))
 changed=[int(q) for q in re.findall(r'TILES38 t=.*?uploaded=(\d+)',s)]
 if changed:data.update(tiles_median=float(np.median(changed)),tiles_max=max(changed))
 print(data)
 assert data['maxheight']>1000 and data['storm']>.4 and data['altitude_end']<120
 assert not any(t in s for t in ['Fatal error:','Ensure condition failed','LogTemp: Error:'])
 (out/'metrics.json').write_text(json.dumps(data,indent=2))
