#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Worm12
ffmpeg -v error -y -framerate 30 -i Saved/Worm12/f%05d.jpg -f s16le -ar 48000 -ac 1 -i Saved/Worm12/motor.pcm -filter_complex "
[0:v]select='lt(n,720)+gte(n,765)',setpts=N/30/TB,scale=out_color_matrix=bt709,format=yuv420p,eq=gamma='if(between(n,585,719),1.48,if(between(n,720,809),1.15,1))':eval=frame,fade=t=in:d=0.36,fade=t=out:st=39.6:d=0.9[v];
[1:a]asplit=2[before][after];
[before]atrim=end=24,asetpts=PTS-STARTPTS,afade=t=out:st=23.965:d=0.035[a1];
[after]atrim=start=25.5,asetpts=PTS-STARTPTS,afade=t=in:d=0.035[a2];
[a1][a2]concat=n=2:v=0:a=1,volume=5dB,afade=t=in:d=0.36,afade=t=out:st=39.5:d=1[a]" -map '[v]' -map '[a]' -threads 8 -preset veryfast -c:v libx264 -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:a aac -b:a 160k -movflags +faststart "$dest/Cut.mp4"
cp "$dest/Cut.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Worm12.mp4"
bash Tools/mobile.sh "$dest/Cut.mp4" "$dest/Worm12.mp4"
for f in Cut Worm12; do
 ffmpeg -v error -xerror -i "$dest/$f.mp4" -f null -
 ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration "$dest/$f.mp4"
done
python3 Tools/check_play.py "$dest/Worm12.mp4" 40.5
