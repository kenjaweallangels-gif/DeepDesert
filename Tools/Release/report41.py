"""Generate one fresh, local game-only recording for a field report."""
import argparse, datetime, fcntl, hashlib, json, re, shutil, subprocess, time
from pathlib import Path
from night37 import routes
from survey37 import base, logs, player, check
from progress40 import names

root=base/'Reports'
def read(p):return json.loads(p.read_text())
def save(p,obj):
 t=p.with_suffix('.tmp')
 t.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n')
 t.replace(p)
def key(s):
 if not re.fullmatch('[a-zA-Z0-9_-]+',s):raise ValueError('Unsafe tag')
 return s

def snapshot():
 plan=max(logs.glob('night-*.json'),key=lambda f:f.stat().st_mtime)
 cfg=read(plan)
 journal=plan.with_suffix('.jsonl')
 events={e['index']:e for e in map(json.loads,journal.read_text().splitlines())}
 now=time.time()
 done=[e for e in events.values() if e['state']=='ok']
 ok=sorted(done,key=lambda e:e['index'])
 active=key((base/'Current').resolve().name)
 bad=[e['index']+1 for e in events.values() if e['state']=='error']
 stamp=lambda t:datetime.datetime.fromtimestamp(t).astimezone().isoformat(timespec='minutes')
 light=read(base/'Field/bake.json')
 info=dict(time=stamp(now),version=active,until=stamp(cfg['end']),completed=len(ok),total=len(routes),
    current=sum(e.get('version')==active for e in ok),errors=bad,
    lighting=light['samples'],calculated=light['at'],
    upcoming=[dict(time=stamp(t),route=routes[i][0],status=events.get(i,{}).get('state','pending')) for i,t in enumerate(cfg['slots']) if events.get(i,{}).get('state') not in ('ok','error') and (i+1==len(routes) or now<cfg['slots'][i+1])][:2])
 records=[read(p) for p in sorted(root.glob('*/report.json'))]
 last=records[-1] if records else {}
 previous=set(last.get('passed',range(1,last.get('completed',0)+1)))
 info.update(passed=[e['index']+1 for e in ok],previous_count=last.get('completed'),previous_light=last.get('lighting'),
   recent=[dict(n=e['index']+1,route=routes[e['index']][0],time=e['at']) for e in ok if e['index']+1 not in previous])
 available=[]
 for e in ok:
  i=e['index']
  scene,_,sun=routes[i]
  # Once the queue has ended, repeat earlier builds' routes on the installed
  # copy. Keep the original QA counts and logs separate from these new runs.
  if e.get('version')!=active and now<cfg['end']:continue
  tag=f'{active}-{i+1:02d}-{scene}-sun{sun}'
  if not any(r['source']==tag for r in records):
   available.append(dict(e,tag=tag))
 return info,available,records

def choose(eligible,records):
 # Prefer an unseen camera route before showing any lighting comparisons.
 for previous in (records,records[-2:]):
  seen={record['scene'] for record in previous}
  for item in reversed(eligible):
   if routes[item['index']][0] not in seen:return item
 return eligible[-1]

def package(src,info,item,records,release=0):
 r=read(src/'metrics.json')
 scene=routes[item['index']][0]
 if not (r['ok'] and r['scene']==scene and r['mode']==routes[item['index']][2]
         and r['width']==1280 and r['frames']==(1080 if scene=='Brink' else 1260)):raise ValueError('Need a successful 30 fps capture')
 photos=sorted(src.glob('f*.jpg'))
 if [p.name for p in photos]!=[f'f{n:05d}.jpg' for n in range(r['frames'])]:raise RuntimeError('Incomplete frames')
 when=datetime.datetime.fromtimestamp(max(time.time(),release)).astimezone()
 folder=root/(when.strftime('%Y%m%d-%H%M%S')+'-'+key(item['tag']))
 folder.mkdir()
 video=folder/'scene.mp4'
 def encode(*args):subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-threads','3',*map(str,args)],check=True,timeout=240)
 encode('-framerate','30','-i',src/'f%05d.jpg','-map_metadata','-1','-an','-c:v','libx264','-threads','4','-preset','veryfast','-crf','21','-maxrate','1550k','-bufsize','3100k','-pix_fmt','yuv420p','-movflags','+faststart',video)
 probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_entries','stream=nb_frames,codec_name,width,height','-of','json',video]))
 st=probe['streams']
 if (len(st)!=1 or st[0]['codec_name']!='h264' or (st[0]['width'],st[0]['height'])!=(1280,720)
     or int(st[0]['nb_frames'])!=len(photos)):raise ValueError('Video validation failed')
 encode('-i',video,'-vf','fps=1/3,scale=256:-2,tile=4x4','-frames:v','1',folder/'preview.jpg')
 # These are complete frames from the 30 fps UE camera run.
 for n,idx in enumerate((len(photos)//6,len(photos)//2,5*len(photos)//6),1):
  shutil.copyfile(photos[idx],folder/f'still{n}.jpg')
 digests={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in folder.iterdir()}
 if any(e.get('hashes',{}).get('scene.mp4')==digests['scene.mp4'] for e in records):raise ValueError('Repeated video')
 if release:time.sleep(max(0,release-time.time()))
 latest,_,_=snapshot()
 if latest['version']!=info['version']:raise RuntimeError('Build changed during capture')
 info=latest
 info.update(scene=scene,label=names[scene],baseline=item['version'],source=item['tag'],sequence=item['index']+1,
  render_samples=r['spp'],frames=r['frames'],seconds=len(photos)//30,size=video.stat().st_size,hashes=digests)
 save(folder/'report.json',info)
 print('REPORT',folder,flush=True)
 print(json.dumps({k:v for k,v in info.items() if k!='hashes'},ensure_ascii=False),flush=True)
 return folder

def main():
 ap=argparse.ArgumentParser()
 ap.add_argument('--status',action='store_true')
 ap.add_argument('--reuse',help='Existing full 30 fps game capture tag')
 ap.add_argument('--index',type=int)
 ap.add_argument('--release-at',type=int,default=0,help='Publish locally at this Unix time, up to 5 minutes ahead')
 a=ap.parse_args()
 if a.release_at>time.time()+300:ap.error('Release too far ahead')
 root.mkdir(exist_ok=True)
 if a.status:
  info,eligible,_=snapshot()
  print(json.dumps(dict(**info,available=[e['tag'] for e in eligible]),ensure_ascii=False))
  return
 with open(root/'.capture','a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
  info,eligible,records=snapshot()
  if a.index is not None:eligible=[e for e in eligible if e['index']+1==a.index]
  if not eligible:
   print(json.dumps(dict(**info,available=[e['tag'] for e in eligible]),ensure_ascii=False))
   return
  item=choose(eligible,records)
  if a.reuse and item['version']!=info['version']:ap.error('Route requires a fresh recording on this build')
  src=logs/key(a.reuse) if a.reuse else logs/('media41-'+str(time.time_ns()))
  if not a.reuse:
   scene,_,sun=routes[item['index']]
   with open(base/'.survey','a') as gpu:
    until=time.monotonic()+210
    while True:
     if player():raise InterruptedError('Player active')
     try:fcntl.flock(gpu,fcntl.LOCK_EX|fcntl.LOCK_NB);break
     except BlockingIOError:
      if time.monotonic()>=until:raise InterruptedError('GPU busy')
      time.sleep(5)
    check(base/'Versions'/info['version']/'Linux',scene,1280,sun,src.name,time.time()+510,True,True,1)
  package(src,info,item,records,a.release_at)
  if not a.reuse:
   # Only clear temporary frames produced by this invocation after validation.
   for f in src.glob('f[0-9][0-9][0-9][0-9][0-9].jpg'):f.unlink()
if __name__=='__main__':main()
