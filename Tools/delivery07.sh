#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=$(xdg-user-dir DESKTOP)
hd="$(xdg-user-dir VIDEOS)/DeepDesert-07.mp4"
mobile="$dest/DeepDesert-07.mp4"
short="$(xdg-user-dir VIDEOS)/DeepDesert-07-preview.mp4"
cp Captures/Mill07/DeepDesert.mp4 "$hd"
bash Tools/mobile.sh "$hd" "$mobile"
# Three seconds per angle. Fade the mechanical sound around each cut.
filter=''
join=''
i=0
for t in 3 11 15 31; do
 filter+="[0:v]trim=start=$t:duration=3,setpts=PTS-STARTPTS[v$i];[0:a]atrim=start=$t:duration=3,asetpts=PTS-STARTPTS,afade=in:d=0.07,afade=out:st=2.90:d=0.10[a$i];"
 join+="[v$i][a$i]"
 i=$((i+1))
done
ffmpeg -v error -y -i "$mobile" -filter_complex "${filter}${join}concat=n=4:v=1:a=1[v][a];[v]scale=854:480[out]" -map '[out]' -map '[a]' -c:v libx264 -threads 5 -profile:v baseline -level 3.1 -b:v 820k -maxrate 900k -bufsize 1500k -pix_fmt yuv420p -c:a aac -b:a 80k -movflags +faststart "$short"
for v in "$mobile" "$short"; do
 ffmpeg -v error -xerror -i "$v" -f null -
 ffprobe -v error -show_entries format=duration,size "$v"
 python3 Tools/check_play.py "$v"
done
