#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset23.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset23.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset23.log; exit 1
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
press 53
await_log 'PASS arrival' 10
press 26
await_log 'CONTROL .*pilot=1' 12
xdotool keydown --window "$id" 65
await_log 'CONTROL .*alt=[23][0-9]{3}' 30
xdotool keyup --window "$id" 65
xdotool keydown --window "$id" 25
await_log 'CONTROL .*craft=-67200,-2[456][0-9]{3}' 30
xdotool keyup --window "$id" 25
press 55
await_log "CONTROL .*view=3" 8
press 55
sleep 1
xdotool keydown --window "$id" 37
await_log 'CONTROL .*craft=-67200,-[12][0-9]{4} alt=0 speed=0 .*gear=0.0' 35
xdotool keyup --window "$id" 37
sleep .5
press 26
sleep 1.5
press 27
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_passage23.py reset23.log
