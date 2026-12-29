#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
case "$1" in
 Flight08|Mill08|Worm09) name="$1" ;;
 *) exit 2 ;;
esac
out="Captures/$name"
dest="$(xdg-user-dir VIDEOS)/DeepDesert-$name.mp4"
cp "$out/DeepDesert.mp4" "$dest"
bash Tools/mobile.sh "$dest" "$out/$name.mp4"
ffmpeg -v error -xerror -i "$out/$name.mp4" -f null -
python3 Tools/check_play.py "$out/$name.mp4"
