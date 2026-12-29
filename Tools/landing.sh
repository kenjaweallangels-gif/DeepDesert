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
bash Tools/flight.sh 26 .25 55 .25 wait 1.8 75 .18 65 3.4 wait 1 75 .17 56 .18 wait 1.55 75 .18 56 .15 wait 2.2 37 6 wait .4 75 .2 26 .24 wait 3.4 Escape .22
wait "$game"
python3 Tools/check_landing.py
