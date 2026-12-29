#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1600 HEIGHT=900 ./run.sh -abslog="$PWD/Saved/Logs/CabinInput.log" -ControlLog -stdout -FullStdOutLogOutput >controls.log 2>&1 &
game=$!
echo "$game" > Saved/control.pid
for ((i=0;i<180;i++)); do
 if grep -q 'CONTROL t=2\.' controls.log; then break; fi
 kill -0 "$game" || exit 1
 sleep 1
done
id=$(xdotool search --onlyvisible --pid "$game" |tail -1)
test -n "$id"
echo "$id" > Saved/control.window
bash Tools/flight.sh 26 .22 wait 1.8 75 .18 55 .18 75 .15 65 4.7 114 .52 25 1.7 75 .18 58 .2 wait .6 58 .2 55 .2 75 .18 37 6.8 wait .4 75 .18 26 .2
wait "$game"
