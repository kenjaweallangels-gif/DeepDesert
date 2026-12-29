#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Worm13
python3 Tools/check_worm13.py
# Grade the underground segment before trimming so n stays in source frames.
ffmpeg -v error -y -framerate 30 -i Saved/Worm13/f%05d.jpg -f s16le -ar 48000 -ac 1 -i Saved/Worm13/motor.pcm -filter_complex "
[0:v]scale=out_color_matrix=bt709,format=yuv420p,eq=gamma='if(between(n,585,701),1.42,if(between(n,702,829),1.53,if(between(n,830,854),1.20,1)))':eval=frame,select='lt(n,90)+gte(n,300)',setpts=N/30/TB,fade=t=out:st=34.1:d=0.9[v];
[1:a]asplit=2[before][after];
[before]atrim=end=3,asetpts=PTS-STARTPTS,afade=t=out:st=2.965:d=0.035[a1];
[after]atrim=start=10,asetpts=PTS-STARTPTS,afade=t=in:d=0.035[a2];
[a1][a2]concat=n=2:v=0:a=1,volume=4dB,alimiter=limit=0.94:level=0:latency=1,afade=t=in:d=0.28,afade=t=out:st=34:d=1[a]" -map '[v]' -map '[a]' -threads 8 -preset veryfast -c:v libx264 -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:a aac -b:a 160k -movflags +faststart "$dest/Cut.mp4"
bash Tools/mobile.sh "$dest/Cut.mp4" "$dest/Worm13.mp4"
for f in Cut Worm13; do
 ffmpeg -v error -xerror -i "$dest/$f.mp4" -f null -
 ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration "$dest/$f.mp4"
done
python3 Tools/check_play.py "$dest/Worm13.mp4" 35
cp "$dest/Cut.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Worm13.mp4"
