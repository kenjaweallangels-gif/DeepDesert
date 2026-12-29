#!/bin/bash
set -eu
ffmpeg -v error -y -i "$1" -vf scale=1280:720 -c:v libx264 -preset fast -threads 6 -pix_fmt yuv420p -b:v 1380k -maxrate 1540k -bufsize 2700k -c:a aac -b:a 96k -movflags +faststart "$2"
ffprobe -v error -show_entries format=duration,size "$2"
