#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export OUTPUT=Captures/Mill08
mkdir -p "$OUTPUT"
# The 34-second cut uses the prior in-game motor stem at the same frame rate and stop cues.
ffmpeg -v error -y -framerate 30 -i Saved/Mill08/f%05d.jpg -f s16le -ar 48000 -ac 1 -i Saved/Pass07/motor.pcm -t 34 -vf 'fade=t=in:d=0.4,fade=t=out:st=33.2:d=0.8,scale=out_color_matrix=bt709,format=yuv420p' -c:v libx264 -threads 8 -preset veryfast -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -af 'volume=5dB,afade=t=in:d=0.5,afade=t=out:st=33:d=1' -c:a aac -b:a 160k -movflags +faststart "$OUTPUT/DeepDesert.mp4"
ffmpeg -v error -xerror -i "$OUTPUT/DeepDesert.mp4" -f null -
cp "$OUTPUT/DeepDesert.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Mill08.mp4"
SHORT_MILL=1 python3 Tools/mill_gallery.py
bash Tools/mobile.sh "$OUTPUT/DeepDesert.mp4" "$OUTPUT/Mill08.mp4"
ffmpeg -v error -xerror -i "$OUTPUT/Mill08.mp4" -f null -
python3 Tools/check_play.py "$OUTPUT/Mill08.mp4" 34
