#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Dispatch32
python3 Tools/check_dispatch32.py
if [[ ${TRIPLET:-0} != 1 ]];then
ffmpeg -v error -y -threads 5 -framerate 30 -i Saved/Dispatch32/f%05d.jpg -f s16le -ar 48000 -ac 1 -i Saved/Dispatch32/motor.pcm -vf 'scale=1280:720:flags=lanczos:out_color_matrix=bt709,format=yuv420p,fade=t=out:st=41:d=1' -af 'volume=4dB,alimiter=limit=0.82:level=0:latency=1,afade=t=in:d=0.22,afade=t=out:st=41:d=1' -c:v libx264 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -preset fast -threads 6 -b:v 3100k -maxrate 4360k -bufsize 6400k -c:a aac -b:a 112k -movflags +faststart "$dest/Dispatch32.mp4"
fi
ffmpeg -v error -xerror -i "$dest/Dispatch32.mp4" -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration "$dest/Dispatch32.mp4"
python3 Tools/check_play.py "$dest/Dispatch32.mp4" 42
python3 Tools/compare32.py
python3 Tools/inspect_movie.py "$dest/Dispatch32.mp4"
cp "$dest/DeepDesert.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Dispatch32.mp4"
