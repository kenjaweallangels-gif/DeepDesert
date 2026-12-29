#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Worm11/Replay11.mp4
# Two 90-frame windows from the same simulation, played at half speed.
ffmpeg -v error -y -i Captures/Worm11/DeepDesert.mp4 -i Saved/Trial11/Capture/DeepDesert.mp4 -filter_complex "
[0:v]trim=start_frame=588:end_frame=678,setpts=2*(PTS-STARTPTS),fps=30,scale=1280:720,eq=gamma=1.34:saturation=1.06,fade=t=in:d=0.16,fade=t=out:st=5.8:d=0.2[v0];
[1:v]trim=start_frame=588:end_frame=678,setpts=2*(PTS-STARTPTS),fps=30,scale=1280:720,eq=gamma=1.34:saturation=1.06,fade=t=in:d=0.16,fade=t=out:st=5.8:d=0.2[v1];
[0:a]atrim=start=19.6:end=22.6,asetpts=PTS-STARTPTS,atempo=0.5,apad,atrim=duration=6,afade=in:d=0.2,afade=out:st=5.7:d=0.3[a0];
[1:a]atrim=start=19.6:end=22.6,asetpts=PTS-STARTPTS,atempo=0.5,apad,atrim=duration=6,afade=in:d=0.2,afade=out:st=5.7:d=0.3[a1];
[v0][a0][v1][a1]concat=n=2:v=1:a=1[v][a]" -map '[v]' -map '[a]' -threads 6 -c:v libx264 -preset fast -crf 18 -pix_fmt yuv420p -c:a aac -b:a 128k -movflags +faststart "$dest"
ffmpeg -v error -xerror -i "$dest" -f null -
python3 Tools/check_play.py "$dest" 12
cp "$dest" "$(xdg-user-dir VIDEOS)/DeepDesert-Replay11.mp4"
