#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset21.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset21.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset21.log; exit 1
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
press 30
await_log 'BRINK entry' 10
xdotool keydown --window "$id" 25
await_log 'DRIFT .*steps=([9]|1[0-5]) ' 35
xdotool keyup --window "$id" 25
press 29
await_log 'BRINK breeze=1' 12
await_log 'DRIFT .*moved=[1-9][0-9]{3,}\.' 50
sleep 1
press 29
await_log 'BRINK breeze=0' 12
sleep 4
press 27
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_brink21.py reset21.log
