#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
WIDTH=1280 HEIGHT=720 ./run.sh -ControlLog -nosound -stdout -FullStdOutLogOutput >reset12.log 2>&1 &
game=$!
trap 'if kill -0 "$game" 2>/dev/null; then kill -TERM "$game"; fi' EXIT
await_log(){
 for ((i=0;i<$2;i++)); do
  if grep -qE "$1" reset12.log; then return; fi
  kill -0 "$game" || exit 1
  sleep 1
 done
 tail -3 reset12.log; exit 1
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
press 42
press 28
await_log 'attack=18\.' 110
press 27
await_log 'STEEL .*reset=1' 12
sleep 1
press Escape
wait "$game"
python3 - <<'PY'
from pathlib import Path
lines=Path('reset12.log').read_text(errors='replace').splitlines()
events=[dict(item.split('=',1) for item in s.split('STEEL ')[1].split()) for s in lines if 'STEEL t=' in s]
restored={s['module'] for s in events if s['reset']=='1' and float(s['shift'])==0}
print('Restored',len(restored))
assert restored and any('SHEAR t=' in l for l in lines)
assert any('CONTROL t=' in l and 'attack=-1.' in l for l in lines[-700:])
assert not any('Fatal error' in l for l in lines)
PY
