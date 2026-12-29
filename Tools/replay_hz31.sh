#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
for hz in 20 60;do
 date
 WIDTH=640 HEIGHT=360 ./run.sh -nullrhi -NoSound -benchmark "-FPS=$hz" "-FaultHz=$hz" -stdout -FullStdOutLogOutput "-abslog=$PWD/solver31-${hz}.log" >"solver31-${hz}.stdout" 2>&1 || { tail -4 "solver31-${hz}.log";exit 1; }
 grep 'SOLVER hz=' "solver31-${hz}.log"|tail -1
done
python3 Tools/check_hz31.py
