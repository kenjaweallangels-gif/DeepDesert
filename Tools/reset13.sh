#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset13.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset13.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset13.log; exit 1
}
await_log 'CONTROL t=2\.' 360
id=$(xdotool search --onlyvisible --pid "$game" |tail -1)
press(){
 test "$(xdotool getwindowpid "$id")" = "$game"
 xdotool keydown --window "$id" "$1"
 sleep .26
 xdotool keyup --window "$id" "$1"
 sleep .28
}
press 44
await_log 'director=1' 9
press 44
sleep .5
press 44
await_log 'attack=19\.' 110
press 27
await_log 'STEEL .*reset=1' 12
sleep 1
press Escape
wait "$game"
python3 - <<'PY'
from pathlib import Path
lines=Path('reset13.log').read_text(errors='replace').splitlines()
events=[dict(item.split('=',1) for item in s.split('STEEL ')[1].split()) for s in lines if 'STEEL t=' in s]
restored={s['module'] for s in events if s['reset']=='1' and float(s['shift'])==0}
print('Restored',len(restored))
states=[dict(item.split('=',1) for item in l.split('CONTROL ')[1].split()) for l in lines if 'CONTROL t=' in l]
cams=[int(s['director']) for s in states]
assert sum(a!=b for a,b in zip(cams,cams[1:]))==4 and cams[-1]==0
views={float(s['fov']) for s in states if s['director']=='1'}
print('Camera fields',views)
assert len(views)>=5
assert any('REBOUND t=' in l for l in lines)
assert restored and any('SHEAR t=' in l for l in lines)
assert any('CONTROL t=' in l and 'attack=-1.' in l for l in lines[-700:])
assert not any('Fatal error' in l for l in lines)
PY
