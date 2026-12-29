"""Verify decoded movie streams, frame count and audio duration."""
import subprocess, json, os
from pathlib import Path
src=Path(os.environ.get('OUTPUT','Captures/Flight04'))/'DeepDesert.mp4'
duration=int(os.environ.get('SECONDS_FILM','42'))
streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(src)]))['streams']
v,a=streams
print(v['codec_name'],v['width'],v['height'],v['avg_frame_rate'],v['nb_frames'],v['duration'])
print(a['codec_name'],a['sample_rate'],a['duration'],src.stat().st_size)
assert (v['width'],v['height'],v['nb_frames'],v['avg_frame_rate'])==(1920,1080,str(30*duration),'30/1')
assert abs(float(a['duration'])-duration)<.08 and a['sample_rate']=='48000'
subprocess.run(['ffmpeg','-v','error','-xerror','-i',str(src),'-f','null','-'],check=True)
