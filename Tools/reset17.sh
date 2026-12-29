#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset17.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset17.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset17.log; exit 1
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
press 56
xdotool keydown --window "$id" 25
await_log 'BOOT .*step=12 ' 60
xdotool keyup --window "$id" 25
await_log 'GALE .*gust=0\.[89]' 120
sleep 2
test "$(xdotool getwindowpid "$id")" = "$game" && import -window "$id" Captures/Wind17/interactive.png
press 56
sleep 1
press 27
sleep 1
press 33
sleep 1.4
press Escape
wait "$game"
python3 Tools/check_wind17.py reset17.log
