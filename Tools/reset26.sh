#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset26.log 2>&1 &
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
  if grep -qE "$1" reset26.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset26.log; exit 1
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
press 33
await_log 'TRAIL entry' 10
hold_key 25
await_log 'BOOT .*x=5[01][0-9][0-9]' 24
release_key
press 31
await_log 'ROCK release' 10
await_log 'ROCK .*rest=69' 28
press 31
sleep .6
test "$(xdotool getwindowpid "$id")" = "$game"
import -window "$id" Captures/Defile26/interactive.png
press 27
sleep 1
press 33
sleep 1.5
press Escape
wait "$game"
python3 Tools/check_defile26.py reset26.log
