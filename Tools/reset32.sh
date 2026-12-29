#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
: >reset32.log
WIDTH=1024 HEIGHT=576 ./run.sh -NoVSync -ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AmbientOcclusion=False -ControlLog -nosound -stdout -FullStdOutLogOutput "-abslog=$PWD/reset32.log" -forcelogflush >reset32.stdout 2>&1 &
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
  if [[ -f reset32.log ]] && grep -qE "$1" reset32.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset32.log; exit 1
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
 mkdir -p Captures/Dispatch32
 sleep .35
 import -window "$id" "Captures/Dispatch32/$1.png"
}
press 23
await_log 'GUIDE open=1' 30
snap Guide
press 19
await_log 'DECK entry' 70
snap StationGuide
press 23
await_log 'GUIDE open=0' 30
snap Station
press 15
await_log 'DECK close=1' 30
hold_key 25
await_log 'GANTRY .* x=-1[0-9]{2}\.' 50
release_key
await_log 'GANTRY .*slant=1\.[123]' 50
press 15
await_log 'DECK close=0' 30
press 14
await_log 'DECK dispatch' 45
await_log 'GANTRY .*lift=2\.' 55
press 17
await_log 'DECK view=1' 30
await_log 'GANTRY .*lift=1[89]\.' 185
snap Wind
await_log 'GANTRY .*lift=40\.' 350
# Check that a direct change of station cancels the previous scenario.
press 23
press 13
await_log 'DECK reset' 40
await_log 'HALL entry' 50
press 15
await_log 'HALL lamp=1' 25
snap HallGuide
press 16
await_log 'HALL reset' 40
await_log 'SURVEY entry' 50
snap FaultGuide
press 12
await_log 'SURVEY reset' 40
await_log 'CRESCENT arrival' 30
snap DuneGuide
press 26
await_log 'CONTROL .*pilot=1' 20
snap PilotGuide
press 26
sleep 1
press 27
sleep 1
press 23
sleep 1
press Escape
wait "$game"
python3 Tools/check_dispatch32.py reset32.log
