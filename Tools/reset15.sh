#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset15.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset15.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset15.log; exit 1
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
press 45
sleep 3.2
press 46
await_log 'HOIST t=1\.' 15
test "$(xdotool getwindowpid "$id")" = "$game" && import -window "$id" Captures/Lift15/interactive.png
press 46
await_log 'HOIST .*camera=0' 15
press 46
await_log 'HOIST t=37\.' 125
press 27
sleep 1
press Escape
wait "$game"
python3 Tools/check_lift15.py reset15.log
