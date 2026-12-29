#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Tailings25
python3 Tools/check_tailings25.py
ffmpeg -v error -y -threads 5 -framerate 30 -i Saved/Tailings25/f%05d.jpg -f s16le -ar 48000 -ac 1 -i Saved/Tailings25/motor.pcm -vf 'scale=1280:720:out_color_matrix=bt709,format=yuv420p,fade=t=out:st=41:d=1' -af 'volume=4dB,alimiter=limit=0.94:level=0:latency=1,afade=t=in:d=0.22,afade=t=out:st=41:d=1' -c:v libx264 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -preset fast -threads 6 -b:v 2140k -maxrate 2760k -bufsize 3000k -c:a aac -b:a 112k -movflags +faststart "$dest/Tailings25.mp4"
ffmpeg -v error -xerror -i "$dest/Tailings25.mp4" -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration "$dest/Tailings25.mp4"
python3 Tools/check_play.py "$dest/Tailings25.mp4" 42
python3 Tools/compare25.py
cp "$dest/DeepDesert.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Tailings25.mp4"
