#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset28.log 2>&1 &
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
  if grep -qE "$1" reset28.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset28.log; exit 1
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
press 45
hold_key 25
await_log 'LEE .*steps=[89] ' 16
release_key
press 10
await_log 'LEE .*on=1 dir=1 speed=1[4567]' 12
sleep 6
test "$(xdotool getwindowpid "$id")" = "$game"
import -window "$id" Captures/Leeward28/interactive.png
press 11
await_log 'LEE .*on=1 dir=-1 speed=-1[4567]' 12
sleep 5
press 10
await_log 'LEE .*on=0 dir=-1 speed=-0\.' 12
sleep 2
press 27
sleep 1.3
press Escape
wait "$game"
python3 Tools/check_leeward28.py reset28.log
