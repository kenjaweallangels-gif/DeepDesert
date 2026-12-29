#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=Captures/Spall35
python3 Tools/check_spall35.py
for file in "$dest"/{Spall35,DeepDesert,Spall35_1440p}.mp4;do
 ffmpeg -v error -xerror -threads 4 -i "$file" -f null -
 ffprobe -v error -select_streams v -of csv=p=0 -show_entries stream=codec_name,width,height,avg_frame_rate,nb_frames,duration "$file"
done
for variant in DeepDesert Spall35_1440p;do
 suffix=""
 if [[ "$variant" = Spall35_1440p ]];then suffix=-1440p;fi
 cmp "$dest/$variant.mp4" "$(xdg-user-dir VIDEOS)/DeepDesert-Spall35$suffix.mp4"
done
python3 Tools/check_play.py "$dest/Spall35.mp4" 42
python3 Tools/inspect_movie.py "$dest/Spall35.mp4"
python3 Tools/compare35.py
