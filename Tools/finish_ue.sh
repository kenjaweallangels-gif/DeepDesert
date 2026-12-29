#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export PASS="$1" OUTPUT="Captures/$1" SECONDS_FILM="${4:-42}"
width="$2"; height="$3"
duration="$SECONDS_FILM"
frames="Saved/$PASS"
if ((width>1920));then
 full="$OUTPUT/${PASS}_${height}p.mp4"
 ffmpeg -y -v error -threads 5 -framerate 30 -i "$frames/f%05d.jpg" -f s16le -ar 48000 -ac 1 -i "$frames/motor.pcm" -vf "scale=out_color_matrix=bt709,format=yuv420p,fade=t=out:st=$((duration-1)):d=1" -af "volume=4dB,alimiter=limit=0.94:level=0:latency=1,afade=t=in:d=0.22,afade=t=out:st=$((duration-1)):d=1" -c:v libx264 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -preset veryfast -threads 8 -crf 16 -c:a aac -b:a 192k -movflags +faststart "$full"
 ffmpeg -y -v error -xerror -threads 5 -i "$full" -vf 'scale=1920:1080:flags=lanczos,format=yuv420p' -threads 8 -c:v libx264 -preset fast -crf 15 -c:a copy -movflags +faststart "$OUTPUT/DeepDesert.mp4"
 ffprobe -v error -select_streams v -of csv=p=0 -show_entries stream=codec_name,width,height,avg_frame_rate,nb_frames,duration "$full"
 cp "$full" "$(xdg-user-dir VIDEOS)/DeepDesert-${PASS}-${height}p.mp4"
else
 bash Tools/encode.sh
fi
python3 Tools/check_video.py
date '+Encoded %F %T'
