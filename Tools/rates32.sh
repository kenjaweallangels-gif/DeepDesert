#!/bin/bash
# Extended coverage, after the 20/60 Hz replays.
set -eu
cd "$(dirname "$0")/.."
test -s solver31-20.log
for hz in 30 120;do
 date
 WIDTH=640 HEIGHT=360 ./run.sh -nullrhi -NoSound -benchmark "-FPS=$hz" "-FaultHz=$hz" -stdout -FullStdOutLogOutput "-abslog=$PWD/solver31-${hz}.log" >"solver31-${hz}.stdout" 2>&1 || { tail -4 "solver31-${hz}.stdout";exit 1; }
 grep 'SOLVER hz=' "solver31-${hz}.log"|tail -1
 python3 Tools/verify_contacts32.py "$hz"
done
