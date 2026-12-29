#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >reset36.log
WIDTH=1280 HEIGHT=720 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/reset36.log" -forcelogflush >reset36.stdout 2>&1 &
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
  if [[ -f reset36.stdout ]] && grep -qE "$1" reset36.stdout; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset36.log; exit 1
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
 mkdir -p Captures/Walk36
 sleep .35
 import -window "$id" "Captures/Walk36/$1.png"
}
watch36(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'DRIFT t=.* eye=' reset36.stdout |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'DRIFT t=.* eye=' reset36.stdout|tail -1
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
watch36 'rest=77 ' 85
snap Rest
# V lowers the eye without teleporting the pedestrian.
press 55
watch36 'low=1\.000 ' 30
hold_key 116
sleep .29
release_key
hold_key 25
sleep 1.65
release_key
snap Low
press 10
await_log 'CRESCENT gust=1' 25
watch36 'wind=(1[6789]|2[0-3])\.' 60
watch36 'stops=[1-9][0-9]{3,} ' 60
snap Gust
press 10
await_log 'CRESCENT gust=0' 30
watch36 'wind=0\.000 ' 45
snap Lee
press 55
watch36 'low=0\.000 ' 30
snap High
press 15
sleep 1
watch36 'rest=0 .*hops=0 ' 30
snap Reset
press 27
sleep 2
press Escape
wait "$game"
python3 Tools/check_drift36.py reset36.log
