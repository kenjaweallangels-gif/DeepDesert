#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset25.log 2>&1 &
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
  if grep -qE "$1" reset25.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset25.log; exit 1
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
press 42
press 42
press 42
await_log 'TAIL .*station=3' 9
press 43
await_log 'TRACK .*speed=0.0000 .*halt=1' 9
sleep 6
press 43
await_log 'TRACK .*speed=2.09.*halt=0' 12
sleep 4
press 27
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_tailings25.py reset25.log
