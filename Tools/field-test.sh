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
bash Tools/flight.sh 43 .2 42 .2 75 .18 42 .18 75 .18 42 .18 75 .18 42 .18 75 .18 41 .18 75 .18 25 1.15 43 .16 wait 2.8 27 .2 wait .6 Escape .22
wait "$game"
python3 - <<'PY'
from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('Mill ')[1].split()) for s in Path('controls.log').read_text(errors='replace').splitlines() if 'Mill t=' in s]
stopped=[l for l in lines if l['running']=='0']
assert {s['station'] for s in stopped}==set('01234')
assert len({s['x'] for s in stopped})==1
assert len({s['volume'] for s in stopped})==1
assert max(float(l['x']) for l in lines)>float(stopped[0]['x'])+300
assert float(lines[-1]['x'])<float(stopped[0]['x'])
print('OK: four observer views, pause, restart, reset')
PY
