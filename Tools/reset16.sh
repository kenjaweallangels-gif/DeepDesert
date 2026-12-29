#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset16.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset16.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset16.log; exit 1
}
await_log 'CONTROL t=2\.' 540
id=$(xdotool search --onlyvisible --pid "$game" |tail -1)
press(){
 test "$(xdotool getwindowpid "$id")" = "$game"
 xdotool keydown --window "$id" "$1"
 sleep .26
 xdotool keyup --window "$id" "$1"
 sleep .28
}
press 33
await_log 'TRAIL entry' 10
xdotool keydown --window "$id" 25
await_log 'BOOT .*x=6[89][0-9][0-9]' 90
xdotool keyup --window "$id" 25
sleep .35
test "$(xdotool getwindowpid "$id")" = "$game" && import -window "$id" Captures/Gorge16/interactive.png
press 27
sleep 1
press 33
sleep 1.4
press Escape
wait "$game"
python3 Tools/check_gorge16.py reset16.log
