#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
./run.sh -ControlLog -stdout -FullStdOutLogOutput >controls.log 2>&1 &
game=$!
echo "$game" > Saved/control.pid
for ((i=0;i<150;i++)); do
 if grep -q 'CONTROL t=2\.' controls.log; then break; fi
 kill -0 "$game" || exit 1
 sleep 1
done
id=$(xdotool search --onlyvisible --pid "$game" |tail -1)
test -n "$id"
echo "$id" > Saved/control.window
xdotool getwindowname "$id"
key(){
 xdotool keydown --window "$id" "$1"
 sleep "${2:-.18}"
 xdotool keyup --window "$id" "$1"
 sleep .26
}
key 75
key 25 .72
key 26
key 65 4.5
key 25 1.4
key 75
key 54
key 75
key 114 .65
key 75
key 54
key 38 .75
key 40 .75
key 39 .65
key 28
key 56
key 37 6.5
sleep 1
key 26
key 27
grep CONTROL controls.log | tail -6
wait "$game"
