#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >reset33.log
WIDTH=1280 HEIGHT=720 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/reset33.log" -forcelogflush >reset33.stdout 2>&1 &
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
  if [[ -f reset33.stdout ]] && grep -qE "$1" reset33.stdout; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset33.log; exit 1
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
 mkdir -p Captures/Walk33
 sleep .35
 import -window "$id" "Captures/Walk33/$1.png"
}
watch33(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'SILL t=' reset33.stdout |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'SILL t=' reset33.stdout|tail -1
 exit 1
}
press 12
await_log 'CRESCENT arrival' 30
press 11
await_log 'WINDOW entry' 30
press 23
await_log 'GUIDE open=1' 20
snap Guide
press 23
hold_key 25
watch33 ' x=-[23][0-9][0-9]\.' 65
release_key
hold_key 114
sleep .53
release_key
press 14
await_log 'WINDOW release=1' 30
watch33 'source=0\.[456789]' 80
snap Stream
press 14
await_log 'WINDOW release=0' 25
watch33 'valve=0 .*air=0\.0000000 bed=0\.[5-9]|valve=0 .*air=0\.0000000 bed=1\.' 60
snap Pile
press 10
await_log 'CRESCENT gust=1' 20
watch33 'wind=(1[6789]|2[0-3])\.' 40
press 14
watch33 'bed=1\.[6789]|bed=2\.' 100
snap Wind
watch33 'source=2\.8800000 air=0\.0000000' 140
press 10
await_log 'CRESCENT gust=0' 30
sleep 1
snap Settled
hold_key 25
watch33 'boots=1[456789]' 40
release_key
press 11
sleep 2
watch33 'boots=0 .*source=0\.0000000' 30
press 27
sleep 2
press Escape
wait "$game"
python3 Tools/check_window33.py reset33.log
