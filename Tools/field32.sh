#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >field32.log
WIDTH=1280 HEIGHT=720 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/field32.log" -forcelogflush >field32.stdout 2>&1 &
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
  if [[ -f field32.log ]] && grep -qE "$1" field32.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 field32.log; exit 1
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
 mkdir -p Captures/Field32
 sleep .35
 import -window "$id" "Captures/Field32/$1.png"
}
watch29(){
 local pattern="$1" end=$((SECONDS+$2))
 while (( SECONDS<end )); do
  if grep 'SICKLE t=' field32.log |tail -1|grep -qE "$pattern";then return;fi
  kill -0 "$game" || exit 1
  sleep .035
 done
 grep 'SICKLE t=' field32.log|tail -1
 exit 1
}
press 23
await_log 'GUIDE open=1' 15
press 16
await_log 'SURVEY entry' 50
snap FaultGuide
press 23
await_log 'GUIDE open=0' 12
snap Face
press 17
await_log 'SURVEY trigger' 25
await_log 'FAULT t=.*clock=6\.' 70
snap Pulse
await_log 'FAULT t=.*clock=8\.' 40
press 18
await_log 'SURVEY watch=1' 15
await_log 'FAULT t=.*clock=11\.' 40
snap Approach
press 19
await_log 'SURVEY reset' 15
await_log 'DECK entry' 50
press 14
await_log 'DECK dispatch' 35
await_log 'GANTRY .*lift=2\.' 45
press 17
await_log 'DECK view=1' 18
await_log 'GANTRY .*lift=16\.' 110
snap Airborne
press 12
await_log 'DECK reset' 20
await_log 'CRESCENT arrival' 20
python3 Tools/check_field32.py

press 10
await_log 'CRESCENT gust=1' 10
press 26
await_log 'CONTROL .*pilot=1' 12
watch29 'rpm=1.000' 48
sleep 1.8
snap Launch
hold_key 65
watch29 'agl=[23][89][0-9][0-9]\.|agl=3[0-7][0-9][0-9]\.' 36
release_key
press 55
await_log 'CONTROL .*view=3' 10
snap Cockpit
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
snap Landing
press 26
watch29 'pilot=0 .*rpm=0.000 .*grains=0 pending=0' 90
press 27
watch29 ' x=0.0 .*steps=0 .*grains=0 pending=0' 50
sleep 1
press Escape
wait "$game"
python3 Tools/check_crescent29.py field32.log
python3 Tools/check_oleo29.py field32.log
