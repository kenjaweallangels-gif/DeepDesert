#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1024 HEIGHT=576 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput >reset30.log 2>&1 &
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
  if grep -qE "$1" reset30.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset30.log; exit 1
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
wait_water(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end ));do
  if grep 'WATER t=' reset30.log|tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .08
 done
 tail -4 reset30.log; exit 1
}
press 13
await_log 'HALL entry' 50
press 15
await_log 'HALL lamp=1' 30
hold_key 25
wait_water ' x=-([89][0-9]{2}|1[01][0-9]{2})\.' 125
release_key
press 15
await_log 'HALL lamp=0' 30
press 14
await_log 'HALL gate=1' 50
wait_water 'sump=0\.[3-9]' 135
press 14
await_log 'HALL gate=0' 40
wait_water 'opening=0.00000 .*energy=0.0000[0-9]+ drops=0' 135
press 13
await_log 'HALL exit' 40
sleep 1
press 13
sleep 2
test "$(grep -c 'HALL entry' reset30.log)" = 2
press 27
await_log 'HALL reset' 30
sleep 2
press Escape
wait "$game"
python3 Tools/check_cistern30.py reset30.log
