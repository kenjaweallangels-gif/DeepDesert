#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1024 HEIGHT=576 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput >reset29.log 2>&1 &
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
  if grep -qE "$1" reset29.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset29.log; exit 1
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
watch29(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'SICKLE t=' reset29.log |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'SICKLE t=' reset29.log|tail -1
 exit 1
}
press 12
await_log 'CRESCENT arrival' 10
press 10
await_log 'CRESCENT gust=1' 10
press 26
await_log 'CONTROL .*pilot=1' 12
watch29 'rpm=1.000' 48
sleep 1.8
hold_key 65
watch29 'agl=[23][89][0-9][0-9]\.|agl=3[0-7][0-9][0-9]\.' 36
release_key
press 55
await_log 'CONTROL .*view=3' 10
hold_key 25
watch29 ' x=-3(9[0-5]|8[0-9])[0-9]{2}\.' 140
release_key
sleep 4
press 55
press 10
await_log 'CRESCENT gust=0' 10
hold_key 37
watch29 'agl=-?0.0[0-9] pilot=1 .*rpm=1.000' 32
release_key
sleep 3
press 26
watch29 'pilot=0 .*rpm=0.000 .*grains=0 pending=0' 90
press 27
watch29 ' x=0.0 .*steps=0 .*grains=0 pending=0' 50
sleep 1
press Escape
wait "$game"
python3 Tools/check_crescent29.py reset29.log
python3 Tools/check_oleo29.py reset29.log
