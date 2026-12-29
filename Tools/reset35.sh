#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >reset35.log
WIDTH=1280 HEIGHT=720 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/reset35.log" -forcelogflush >reset35.stdout 2>&1 &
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
  if [[ -f reset35.stdout ]] && grep -qE "$1" reset35.stdout; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset35.log; exit 1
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
 mkdir -p Captures/Walk35
 sleep .35
 import -window "$id" "Captures/Walk35/$1.png"
}
watch35(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'SPALL t=' reset35.stdout |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'SPALL t=' reset35.stdout|tail -1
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
sleep 3.8
release_key
hold_key 114
sleep .46
release_key
snap Cliff
press 14
await_log 'SPALL start' 30
watch35 'free=[1-7][0-9] ' 60
snap Falling
press 14
watch35 'free=77 ' 85
watch35 'rest=7[0-7] ' 80
snap Rest
press 10
await_log 'CRESCENT gust=1' 25
watch35 'wind=(1[6789]|2[0-3])\.' 65
snap Wind
press 10
await_log 'CRESCENT gust=0' 25
watch35 'wind=0\.000 ' 45
hold_key 116
sleep .99
release_key
hold_key 25
sleep 1.94
release_key
snap Toe
hold_key 39
sleep 1.4
release_key
press 15
sleep 1
watch35 'free=0 .*hits=0 ' 30
snap Restored
press 27
sleep 2
press Escape
wait "$game"
python3 Tools/check_spall35.py reset35.log
