#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
duration=${SECONDS_FILM:-42}
ffmpeg -v error -y -framerate 30 -i "Saved/${PASS:-Pass04}/f%05d.jpg" -f s16le -ar 48000 -ac 1 -i "Saved/${PASS:-Pass04}/motor.pcm" -frames:v "$((30*duration))" -vf "fade=t=in:d=0.4,fade=t=out:st=$((duration-1)):d=1,scale=out_color_matrix=bt709,format=yuv420p" -c:v libx264 -threads 8 -preset veryfast -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -af "volume=5dB,afade=t=in:d=0.5,afade=t=out:st=$((duration-2)).8:d=1.2" -c:a aac -b:a 160k -movflags +faststart "${OUTPUT:-Captures/Flight04}/DeepDesert.mp4"
