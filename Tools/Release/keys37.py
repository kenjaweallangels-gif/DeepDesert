"""X11 acceptance run for the installed Play.sh. Keys target our game's PID only."""
import os, re, time, subprocess as sp, shutil, json, signal
from pathlib import Path
from survey37 import base,player,stop
def x(*opts):
 return sp.check_output(['xdotool',*map(str,opts)],text=True).strip()
def run(itinerary,entry,video):
 assert not player()
 before=x('getactivewindow')
 game=(base/'Current/Linux').resolve(strict=True)
 shots=game/'DeepDesert/Saved/Screenshots/Linux'
 path=base/'Checks'/time.strftime('controls-%Y%m%d-%H%M%S')
 path.mkdir()
 print(path,flush=True)
 start=time.monotonic()
 logs=set((base/'Logs').glob('play-*.log'))
 p=sp.Popen([base/'Play.sh','-ControlLog','-stdout','-FullStdOutLogOutput'],start_new_session=True)
 def until(fn,seconds=15,what=''):
  end=time.monotonic()+seconds
  while time.monotonic()<end:
   if p.poll() is not None:raise RuntimeError('exit '+str(p.returncode)+' '+what)
   v=fn()
   if v:return v
   time.sleep(.15)
  raise TimeoutError(what)
 report={}
 recorder=None
 def finish_video():
  if recorder is None or recorder.poll() is not None:return
  recorder.send_signal(signal.SIGINT)
  try:recorder.wait(10)
  except sp.TimeoutExpired:stop(recorder)
 try:
  log=until(lambda:next(iter(set((base/'Logs').glob('play-*.log'))-logs),None),60,'startup')
  def content():return Path(str(log)+'.stdout').read_text(errors='replace')
  def expect(pattern,after=0,timeout=12):
   result=until(lambda: re.search(pattern,content()[after:]),timeout,pattern)
   print(result[0][:130],flush=True)
   return result
  expect('CONTROL t=',timeout=240)
  report.update(first_control_seconds=round(time.monotonic()-start,2),log=log.name)
  print(report,flush=True)
  def own_window():
   for d in Path('/proc').glob('[0-9]*'):
    try:
     pid=int(d.name)
     if os.getpgid(pid)!=p.pid or (d/'exe').resolve()!=game/'DeepDesert/Binaries/Linux/DeepDesert':continue
     return pid,x('search','--onlyvisible','--pid',pid).splitlines()[-1]
    except (OSError,sp.CalledProcessError,IndexError):continue
  pid,w=until(own_window,15,'window')
  def our_window():
   return p.poll() is None and int(x('getwindowpid',w))==pid and os.getpgid(pid)==p.pid
  def press(key,event=None,duration=.29,hold=None):
   if not our_window():raise RuntimeError('window changed')
   n=len(content())
   x('keydown','--window',w,key)
   try:
    time.sleep(duration)
    if hold:expect(hold,n,35)
   finally:
    if key!='Escape' and our_window():x('keyup','--window',w,key)
   if event:expect(event,n)
   time.sleep(.3)
  def snap(name):
   old=set(shots.glob('*.png'))
   press('F9')
   src=until(lambda:next(iter(set(shots.glob('*.png'))-old),None),9,'screenshot')
   time.sleep(.33)
   shutil.copyfile(src,path/(name+'.png'))
   print(name,src.name,flush=True)
  expect(entry)
  expect('CONTROL t=2[.]',timeout=40)
  if os.environ.get('DD_CAPTURE')=='1':
   assert our_window()
   # Limit capture to the game XID. No desktop, microphone or system audio.
   rect=dict(line.split('=',1) for line in x('getwindowgeometry','--shell',w).splitlines())
   size=rect['WIDTH']+'x'+rect['HEIGHT']
   with open(path/'capture.log','w') as err:
    recorder=sp.Popen(['ffmpeg','-nostdin','-v','warning','-f','x11grab','-draw_mouse','0','-window_id',w,
      '-framerate','30','-video_size',size,'-i',os.environ['DISPLAY'],'-an','-t','165','-c:v','h264_nvenc',
      '-preset','p4','-rc','vbr','-cq','19','-b:v','10M','-pix_fmt','yuv420p','-movflags','+faststart',
      str(path/video)],stdout=sp.DEVNULL,stderr=err,start_new_session=True)
   time.sleep(.8)
  itinerary(press,snap,expect,content,report,recorder is not None)
  finish_video()
  press('Escape')
  assert p.wait(35)==0
  s=content()
  assert not any(b in s for b in ['Fatal error:','Ensure condition failed','LogTemp: Error:'])
  report.update(ok=True,screenshots=len(list(path.glob('*.png'))),
    max_alt_cm=max(int(k) for k in re.findall('CONTROL .*? alt=(-?\\d+)',s)),elapsed=round(time.monotonic()-start,1))
  print(report,flush=True)
 finally:
  finish_video()
  stop(p)
  (path/'controls.json').write_text(json.dumps(report,indent=2)+'\n')
  if before:
   try:x('windowactivate',before)
   except sp.CalledProcessError:pass
def western(press,snap,expect,content,report,recording):
  snap('shelf')
  for mode in [1,2,0]:
   press('F8','SUN37 mode='+str(mode))
   if mode:time.sleep(.7); snap('sun'+str(mode))
  press('Tab','GUIDE open=1')
  snap('guide')
  press('Tab','GUIDE open=0')
  a=len(content())
  press(25,duration=1.86)
  time.sleep(1.05)
  coords=set(re.findall(r'CONTROL .*? pos=(-?\d+,-?\d+)',content()[a:]))
  print("Walk",coords,flush=True)
  assert len(coords)>1,coords
  report['walking']=len(coords)
  press(14,'SPALL start')
  press(55,'DRIFT inspect=1')
  press(10,'CRESCENT gust=1')
  time.sleep(5)
  snap('wind')
  if recording:
   time.sleep(11)
   snap('fallen')
  press(10,'CRESCENT gust=0')
  press(55,'DRIFT inspect=0')
  press(15,'SHELF entry')
  press(11,'WINDOW entry')
  press(14,'WINDOW release=1')
  snap('arch')
  press(14,'WINDOW release=0')
  press(12,'CRESCENT arrival')
  press(26,'CONTROL .*pilot=1')
  expect('SICKLE .*pilot=1 .*rpm=1.000',timeout=45)
  press(65,hold=r'CONTROL .*pilot=1 .*alt=[1-9]\d{3,} ')
  press(55,'CONTROL .*pilot=1 .*view=3')
  press(25,duration=.9)
  if recording:time.sleep(2)
  snap('flight')
  press(55)
  press(37,hold=r'SICKLE .*agl=-?0[.]0\d pilot=1')
  time.sleep(2.5)
  press(26,'CONTROL .*pilot=0')
  press(13,'HALL entry')
  press(14,'HALL gate=')
  press(15,'HALL lamp=')
  snap('hall')
  press(13,'HALL exit')
  press(16,'SURVEY entry')
  press(17,'SURVEY trigger')
  time.sleep(8)
  press(18,'SURVEY watch=1')
  snap('survey')
  if recording:
   expect(r'FAULT t=.*clock=2[345].*released=[1-9]',timeout=70)
   snap('sink')
   time.sleep(4)
  press(19,'DECK entry')
  press(14,'DECK dispatch')
  press(15,'DECK close=')
  press(17,'DECK view=1')
  snap('carrier')
  if recording:
   press(15,'DECK close=')
   time.sleep(4)
   snap('lift')
  press(27)
if __name__=='__main__':
 os.environ['DD_START']='-Field37'
 run(western,'SHELF entry','Walk37.mp4')
