#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1024 HEIGHT=576 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput >reset31.log 2>&1 &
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
  if grep -qE "$1" reset31.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset31.log; exit 1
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
press 16
await_log 'SURVEY entry' 50
sleep 1
press 17
await_log 'SURVEY trigger' 45
await_log 'FAULT t=.*clock=2\.' 55
press 18
await_log 'SURVEY watch=1' 30
await_log 'FAULT t=.*clock=35\.' 360
press 27
await_log 'SURVEY reset' 40
sleep 2
press Escape
wait "$game"
python3 Tools/check_fault31.py reset31.log
