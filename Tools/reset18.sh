#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset18.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset18.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset18.log; exit 1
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
press 42
press 43
await_log 'TRACK .*speed=0.0000 .*halt=1' 20
sleep 1.65
press 43
await_log 'TRACK .*speed=2.09.*halt=0' 30
press 26
await_log 'CONTROL .*pilot=1' 10
xdotool keydown --window "$id" 65
await_log 'CONTROL .*alt=[23][0-9]{3}' 30
xdotool keyup --window "$id" 65
# Stop thrust early and coast to a hover over the worked strip.
xdotool keydown --window "$id" 25
for ((i=0;i<800;i++)); do
 if grep -qE 'CONTROL .*craft=1[12][0-9]{3},' reset18.log;then break;fi
 sleep .05
done
xdotool keyup --window "$id" 25
sleep 2
xdotool keydown --window "$id" 37
await_log 'TRACK .*moved=[1-9].*agl=0.00' 30
xdotool keyup --window "$id" 37
sleep 1
press 26
await_log 'TRACK .*moved=[1-9].*rotor=0.000' 30
sleep 1
press 27
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_contact18.py reset18.log
