#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset24.log 2>&1 &
game=$!
held=""
release_key(){
 if [ -n "$held" ]; then
  xdotool keyup --window "$id" "$held" || true
  held=""
 fi
}
hold_key(){
 test "$(xdotool getwindowpid "$id")" = "$game"
 held=$1
 xdotool keydown --window "$id" "$held"
}
finish_game(){
 release_key
 if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi
}
trap finish_game EXIT
trap 'exit 143' TERM
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset24.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset24.log; exit 1
}
await_log 'CONTROL t=2\.' 540
id=$(xdotool search --onlyvisible --pid "$game" |tail -1)
press(){
 test "$(xdotool getwindowpid "$id")" = "$game"
 hold_key "$1"
 sleep .26
 release_key
 sleep .28
}
press 24
await_log 'SIROCCO arrival' 10
press 26
await_log 'CONTROL .*pilot=1' 12
hold_key 65
await_log 'CONTROL .*alt=[23][0-9]{3}' 30
release_key
hold_key 25
await_log 'CONTROL .*craft=4[0-6][0-9]{3},-32600' 30
release_key
press 55
await_log "CONTROL .*view=3" 8
press 55
sleep 1
hold_key 37
await_log 'CONTROL .*craft=[34][0-9]{4},-32600 alt=0 speed=0 .*gear=0.0' 35
release_key
sleep .5
press 26
sleep 1.5
press 52
await_log "VORTEX on=0" 10
press 52
await_log "VORTEX on=1" 10
press 27
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_sirocco24.py reset24.log
