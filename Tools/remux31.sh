#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=Captures/Fault31
# Use the higher bitrate AAC track from the checked master. No video loss.
ffmpeg -v error -xerror -y -i "$dest/Fault31.mp4" -i "$dest/DeepDesert.mp4" -map 0:v:0 -map 1:a:0 -c copy -movflags +faststart "$dest/remux.mp4"
mv "$dest/remux.mp4" "$dest/Fault31.mp4"
