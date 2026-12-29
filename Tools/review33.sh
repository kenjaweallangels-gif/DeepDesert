#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=Captures/Window33
python3 Tools/check_window33.py
for file in "$dest"/{Window33,DeepDesert,Window33_1440p}.mp4;do
 ffmpeg -v error -xerror -threads 4 -i "$file" -f null -
 ffprobe -v error -select_streams v -of csv=p=0 -show_entries stream=codec_name,width,height,avg_frame_rate,nb_frames,duration "$file"
done
for variant in DeepDesert Window33_1440p;do
 suffix=""
 if [[ "$variant" = Window33_1440p ]];then suffix=-1440p;fi
 cmp "$dest/$variant.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Window33$suffix.mp4"
done
python3 Tools/check_play.py "$dest/Window33.mp4" 42
python3 Tools/inspect_movie.py "$dest/Window33.mp4"
python3 Tools/compare33.py
