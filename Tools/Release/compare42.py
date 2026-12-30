"""Make a matched video wipe only for two successful, visibly different UE runs."""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import time
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from night37 import routes
from progress40 import names
from survey37 import logs
from report41 import root, read, save, key, snapshot

def label(text):
    font=ImageFont.truetype('DejaVuSans-Bold.ttf',18)
    badge=Image.new('RGBA',(round(font.getlength(text))+34,40))
    brush=ImageDraw.Draw(badge)
    brush.rounded_rectangle((0,0,badge.width-1,39),radius=6,fill=(10,18,23,211))
    brush.text((17,8),text,font=font,fill=(255,239,210,255))
    return badge

def load_run(name,index):
    path=logs/key(name)
    m=read(path/'metrics.json')
    scene,_,sun=routes[index]
    expected=1080 if scene=='Brink' else 1260
    if not (m['ok'] and m['scene']==scene and m['mode']==sun and m['width']==1280
            and m['frames']==expected and not m['black']):
        raise ValueError(f'Cannot use this capture for {scene}')
    frames=sorted(path.glob('f*.jpg'))
    if [f.name for f in frames]!=[f'f{i:05d}.jpg' for i in range(expected)]:
        raise ValueError('Missing frames')
    return frames,m

def differences(a,b):
    # Test the original pixels before any annotation. Never count the label,
    # compression settings, a new timestamp or the moving wipe as a change.
    out=[]
    for i in range(0,len(a),15):
        def probe(p):
            with Image.open(p) as im:
                return np.asarray(im.convert('L').resize((320,180)),dtype=np.int16)
        error=np.abs(probe(a[i])-probe(b[i]))
        out.append((float(np.mean(error>=8)),float(error.mean()),i))
    if np.median([d[0] for d in out])<.025 or np.mean([d[1] for d in out])<1.6:
        raise ValueError('No material change detected in the source frames')
    return out

def export(before,after,movie,first,last):
    badges=[label('ДО   '+first),label('ПОСЛЕ   '+last)]
    args=['ffmpeg','-nostdin','-v','error','-xerror','-threads','3','-f','rawvideo','-pix_fmt','rgb24',
          '-s','1280x720','-framerate','30','-i','-','-map_metadata','-1','-an','-c:v','libx264',
          '-threads','4','-preset','veryfast','-crf','19','-maxrate','2350k','-bufsize','4300k',
          '-pix_fmt','yuv420p','-movflags','+faststart',str(movie)]
    proc=subprocess.Popen(args,stdin=subprocess.PIPE)
    try:
        for i,(old,new) in enumerate(zip(before,after)):
            # An uninterrupted matched view in each six-second cycle.
            phase=(i%180)/30.
            t=min(1.,max(0.,(phase-.65)/2.75))
            cut=round(1280*(1.-t*t*(3.-2.*t)))
            with Image.open(new) as frame:
                if cut:
                    with Image.open(old) as ref:
                        frame.paste(ref.crop((0,0,cut,720)),(0,0))
                if 0<cut<1280:frame.paste((255,235,195),(cut-1,0,cut+1,720))
                if cut>badges[0].width+40:frame.paste(badges[0],(24,22),badges[0])
                if cut<1240-badges[1].width:frame.paste(badges[1],(1256-badges[1].width,22),badges[1])
                proc.stdin.write(frame.tobytes())
        proc.stdin.close()
        if proc.wait(timeout=60):raise RuntimeError('MP4 encoding failed')
    finally:
        if proc.poll() is None:proc.kill();proc.wait()
    meta=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries',
        'stream=nb_frames,codec_name,width,height,avg_frame_rate','-of','json',movie]))['streams'][0]
    assert (meta['width'],meta['height'],meta['codec_name'],meta['avg_frame_rate'],int(meta['nb_frames']))==(1280,720,'h264','30/1',len(before))
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',movie,'-f','null','-'],check=True)

def compare(index,old,new,start,finish,target=0):
    scene,_,sun=routes[index]
    first,a=load_run(old,index)
    last,b=load_run(new,index)
    if a['spp']!=b['spp'] or start==finish:raise ValueError('Need two versions under matched lighting')
    start_frame=0
    if scene=='Defile' and (start,finish)==('v42a','v42b'):
        # Frame 360 is the initial detachment. End after the deposits settle.
        start_frame=360
        first=first[start_frame:720]
        last=last[start_frame:720]
        scene='Clasts'
    source=f'{key(finish)}-{index+1:02d}-{scene}-sun{sun}'
    if any(read(f)['source']==source for f in root.glob('*/report.json')):
        raise ValueError('This change already has a clip')
    delta=differences(first,last)
    when=datetime.datetime.fromtimestamp(max(time.time(),target)).astimezone()
    folder=root/(when.strftime('%Y%m%d-%H%M%S')+'-'+source)
    folder.mkdir(parents=True)
    movie=folder/'scene.mp4'
    export(first,last,movie,start,finish)
    region=sorted(delta,reverse=True)
    k=region[min(3,len(region)-1)][2]
    j=next(row[2] for row in region if abs(row[2]-k)>len(last)//3)
    if scene=='Clasts':
        k=630-start_frame
        j=565-start_frame
    for n,p in enumerate((first[k],last[k],last[j]),1):
        shutil.copyfile(p,folder/f'still{n}.jpg')
    files={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in folder.iterdir()}
    data,_,records=snapshot()
    if any(r['hashes']['scene.mp4']==files['scene.mp4'] for r in records):raise ValueError('Repeated video')
    data.update(version=finish,baseline=start,comparison=True,scene=scene,label='Камнепад в ущелье' if scene=='Clasts' else names[scene],
                source=source,sequence=index+1,render_samples=b['spp'],frames=len(last),seconds=len(last)//30,
                size=movie.stat().st_size,hashes=files,paired_frame=k+start_frame,other_frame=j+start_frame,
                changed_fraction=round(float(np.median([d[0] for d in delta])),4))
    if target:time.sleep(max(0,target-time.time()))
    data['time']=datetime.datetime.now().astimezone().isoformat(timespec='minutes')
    save(folder/'report.json',data)
    print('REPORT',folder,flush=True)
    return folder

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('index',type=int,choices=range(1,len(routes)+1))
    parser.add_argument('before')
    parser.add_argument('after')
    parser.add_argument('old')
    parser.add_argument('new')
    parser.add_argument('--at',type=int,default=0)
    args=parser.parse_args()
    compare(args.index-1,args.before,args.after,args.old,args.new,args.at)
