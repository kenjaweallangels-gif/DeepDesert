#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset27.log 2>&1 &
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
  if grep -qE "$1" reset27.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset27.log; exit 1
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
press 32
await_log 'HOLLOW entry' 10
hold_key 50
xdotool keydown --window "$id" 25
await_log 'CAVERN .*x=-[567][0-9][0-9]\.' 30
xdotool keyup --window "$id" 25
release_key
press 29
await_log 'VENT switch=1' 9
await_log 'INTAKE .*rpm=24[012345]' 14
press 31
await_log 'FISSURE active=1' 10
await_log 'INTAKE .*filter=[1-9]' 24
test "$(xdotool getwindowpid "$id")" = "$game"
import -window "$id" Captures/Draft27/interactive.png
await_log 'POUR tick=900' 40
press 29
await_log 'VENT switch=0' 8
sleep 4
press 27
sleep 1.4
press 32
press 31
for ((i=0;i<38;i++)); do
 if [ "$(grep -c 'POUR tick=900' reset27.log)" -eq 2 ]; then break; fi
 sleep 1
done
test "$(grep -c 'POUR tick=900' reset27.log)" -eq 2
sleep .5
press 27
sleep 1
press Escape
wait "$game"
python3 Tools/check_draft27.py reset27.log
