"""Final release checks. Require streams, successful decode, seek index at
the front of the file, and byte equality of each archived copy."""
from pathlib import Path
import json,sys,subprocess
def verify(name,width):
 base=Path('Captures')/name
 videos=Path(subprocess.check_output(['xdg-user-dir','VIDEOS'],text=True).strip())
 for w in [width,1920,1280]:
  h=w*9//16
  file=base/((name+'_'+str(h)+'p' if w>1920 else 'DeepDesert' if w==1920 else name)+'.mp4')
  v,a=json.loads(subprocess.check_output(['ffprobe','-v','error','-of','json','-show_streams',file]))['streams']
  assert (v['width'],v['height'],v['avg_frame_rate'],v['nb_frames'],v['codec_name'])==(w,h,'30/1','1260','h264')
  assert a['codec_name']=='aac' and a['sample_rate']=='48000'
  assert max(abs(float(s['duration'])-42.) for s in [v,a])<.05
  with file.open('rb') as f:
   data=f.read(1024*1024)
   assert 0<data.find(b'moov')<data.find(b'mdat')
  if w>1280:
   mirror=videos/('DeepDesert-'+name+('-'+str(h)+'p' if w>1920 else '')+'.mp4')
   subprocess.run(['cmp',file,mirror],check=True)
  if '--decode' in sys.argv:
   subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(file),'-f','null','-'],check=True)
  print(name,f'{w}x{h}',f'{file.stat().st_size/1048576:.1f} MiB',v['nb_frames'],'frames',a['duration'],'s',flush=True)
for name in ['Crescent29','Cistern30','Fault31','Dispatch32']:
 if name in sys.argv or '--all' in sys.argv:verify(name,2560 if name=='Dispatch32' else 3840)
