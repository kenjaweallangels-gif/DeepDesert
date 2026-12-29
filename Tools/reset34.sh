#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >reset34.log
WIDTH=1280 HEIGHT=720 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/reset34.log" -forcelogflush >reset34.stdout 2>&1 &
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
  if [[ -f reset34.stdout ]] && grep -qE "$1" reset34.stdout; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset34.log; exit 1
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
snap(){
 test "$(xdotool getwindowpid "$id")" = "$game"
 mkdir -p Captures/Walk34
 sleep .35
 import -window "$id" "Captures/Walk34/$1.png"
}
watch34(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'SHELF t=' reset34.stdout |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'SHELF t=' reset34.stdout|tail -1
 exit 1
}
press 12
await_log 'CRESCENT arrival' 30
press 15
await_log 'SHELF entry' 30
press 23
await_log 'GUIDE open=1' 20
snap Guide
press 23
hold_key 25
watch34 'steps=([89]|1[0-9]) ' 55
release_key
hold_key 116
sleep .72
release_key
snap Passage
press 10
await_log 'CRESCENT gust=1' 25
watch34 'moved=[123456789]\.' 80
snap Wind
press 10
await_log 'CRESCENT gust=0' 25
watch34 'wind=0\.000 moved=[1-9]' 45
press 15
sleep 1
watch34 'steps=0 .*moved=0\.0000000' 25
snap Restored
press 11
await_log 'WINDOW entry' 25
press 27
sleep 2
press Escape
wait "$game"
python3 Tools/check_shelf34.py reset34.log
