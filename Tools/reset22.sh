#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset22.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset22.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset22.log; exit 1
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
press 32
await_log 'HOLLOW entry' 10
xdotool keydown --window "$id" 25
await_log 'CAVERN .*x=-1[34][0-9][0-9]\.' 65
xdotool keyup --window "$id" 25
xdotool keydown --window "$id" 40
await_log 'CAVERN .*clearance=15[12]\.' 40
xdotool keyup --window "$id" 40
press 32
xdotool keydown --window "$id" 50
xdotool keydown --window "$id" 25
await_log 'CAVERN .*x=2[4-9][0-9][0-9]\.' 95
xdotool keyup --window "$id" 25
xdotool keyup --window "$id" 50
press 31
await_log "FISSURE active=1" 8
await_log "POUR tick=900" 80
press 27
sleep 1.4
press Escape
wait "$game"
python3 Tools/check_fissure22.py reset22.log
