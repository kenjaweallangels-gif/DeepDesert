#!/bin/bash
# One decode per source frame for all three releases. Scale the mobile
# version directly from the native frame, bypassing intermediate H.264.
set -euo pipefail
cd "$(dirname "$0")/.."
pass=${1:?sequence}
width=${2:?width}
height=${3:?height}
len=${4:-42}
frames="Saved/$pass"
target="Captures/$pass"
if [[ -n ${TEST_DEST:-} ]]; then target="$TEST_DEST"; fi
mkdir -p "$target"
master="$target/${pass}_${height}p.mp4"
hd="$target/DeepDesert.mp4"
small="$target/$pass.mp4"
((width>=1920 && width*9==height*16 && len>=2))
video=(-c:v libx264 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -preset veryfast -movflags +faststart -c:a aac)
filters="scale=out_color_matrix=bt709,format=yuv420p,fade=t=out:st=$((len-1)):d=1"
sound="volume=4dB,alimiter=limit=0.82:level=0:latency=1,afade=t=in:d=0.22,afade=t=out:st=$((len-1)):d=1"
ffmpeg -v error -xerror -y -threads 4 -framerate 30 -t "$len" -i "$frames/f%05d.jpg" \
 -f s16le -ar 48000 -ac 1 -t "$len" -i "$frames/motor.pcm" -filter_complex_threads 4 \
 -filter_complex "[0:v]$filters,split=3[v0][h][l];[h]scale=1920:1080:flags=lanczos[v1];[l]scale=1280:720:flags=lanczos[v2];[1:a]$sound,asplit=3[a0][a1][a2]" \
 -map '[v0]' -map '[a0]' "${video[@]}" -threads 7 -crf 16 -b:a 192k "$master" \
 -map '[v1]' -map '[a1]' "${video[@]}" -threads 4 -crf 15 -b:a 192k "$hd" \
 -map '[v2]' -map '[a2]' "${video[@]}" -threads 3 -b:v 3100k -maxrate 4360k -bufsize 6400k -b:a 112k "$small"
python3 - "$master" "$hd" "$small" "$width" "$height" "$len" <<'PY'
import json,subprocess,sys
x,y,t=map(int,sys.argv[-3:])
for p,size in zip(sys.argv[1:4],[(x,y),(1920,1080),(1280,720)]):
 v,a=json.loads(subprocess.check_output(['ffprobe','-v','error','-of','json','-show_streams',p]))['streams']
 assert (v['width'],v['height'])==size and v['nb_frames']==str(30*t) and v['avg_frame_rate']=='30/1'
 assert v['codec_name']=='h264' and a['codec_name']=='aac' and a['sample_rate']=='48000'
 assert max(abs(float(s['duration'])-t) for s in (v,a))<.04
 print(p,size,v['nb_frames'],a['duration'])
PY
OUTPUT="$target" SECONDS_FILM="$len" python3 Tools/check_video.py
if [[ -z ${TEST_DEST:-} ]];then
 cp "$master" "$(xdg-user-dir VIDEOS)/DeepDesert-${pass}-${height}p.mp4"
 cp "$hd" "$(xdg-user-dir VIDEOS)/DeepDesert-${pass}.mp4"
fi
date '+Encoded %F %T'
